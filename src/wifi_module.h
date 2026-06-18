#pragma once

#include <Arduino.h>
#include <IPAddress.h>
#include <WiFi.h>

namespace WiFiModule {

enum class WiFiMode : uint8_t {
    Station = WIFI_STA,
    AP = WIFI_AP,
    APStation = WIFI_AP_STA,
    Monitor = WIFI_MODE_MAX,
    Off = WIFI_OFF
};

enum class AuthMode : uint8_t {
    Open = WIFI_AUTH_OPEN,
    WEP = WIFI_AUTH_WEP,
    WPA_PSK = WIFI_AUTH_WPA_PSK,
    WPA2_PSK = WIFI_AUTH_WPA2_PSK,
    WPA_WPA2_PSK = WIFI_AUTH_WPA_WPA2_PSK,
    WPA2_ENTERPRISE = WIFI_AUTH_WPA2_ENTERPRISE,
    WPA3_PSK = WIFI_AUTH_WPA3_PSK,
    WPA2_WPA3_PSK = WIFI_AUTH_WPA2_WPA3_PSK,
    WAPI_PSK = WIFI_AUTH_WAPI_PSK,
    Unknown = 0xFF
};

struct NetworkInfo {
    String ssid;
    String bssid;
    int32_t rssi;
    int32_t channel;
    AuthMode authMode;
    String oui;
};

struct WiFiStatusInfo {
    String ssid;
    String bssid;
    IPAddress localIP;
    IPAddress gatewayIP;
    IPAddress subnetMask;
    IPAddress dnsIP1;
    IPAddress dnsIP2;
    int32_t rssi;
    int32_t channel;
    WiFiMode mode;
    bool connected;
};

struct SnifferStats {
    uint32_t totalFrames;
    uint32_t managementFrames;
    uint32_t controlFrames;
    uint32_t dataFrames;
    uint32_t otherFrames;
    int32_t averageRssi;
    uint8_t uniqueMacCount;
};

class WiFi {
public:
    static void init(WiFiMode mode = WiFiMode::Station);
    static int scan();
    static bool connect(const char *ssid, const char *password, uint32_t timeoutMs = 10000);
    static bool setStation(const char *ssid, const char *password, uint32_t timeoutMs = 10000);
    static bool startAP(const char *ssid, const char *password = nullptr, int channel = 6, int maxConnections = 4);
    static bool startApStation(const char *apSsid, const char *apPass, const char *staSsid, const char *staPass,
                               uint32_t timeoutMs = 10000);
    static bool startMonitor();
    static SnifferStats sniff(uint8_t channel, uint32_t durationMs);
    static int scanChannel(uint8_t channel, uint32_t dwellMs = 500);
    static bool sniffProbes(uint32_t durationMs);

    // Fase 2: Modo Beacon
    static bool sendBeacon(const char *ssid);

    // Fase 3: Ferramentas de Auditoria
    static bool deauth(const uint8_t *targetMac, const uint8_t *apMac, uint32_t count, uint8_t reason);
    static bool beaconFlood(const char **ssidList, uint32_t count);
    static bool evilTwin(const char *legitSsid, const uint8_t *legitBssid, uint8_t channel);
    static bool captureHandshake(const uint8_t *targetMac, const uint8_t *apMac, uint32_t timeoutMs);
    static bool capturePmkid(const uint8_t *apMac, uint32_t timeoutMs);

    // Fase 4: Ataques WPA/WPA2
    static bool saveHandshake(const char *name);
    static bool dictionaryAttack(const char *pmkid, const char *wordlist);
    static bool pmkidAttack(const char *pmkid, const char *ssid, const char *wordlist);
    static bool massCollect(uint32_t timeoutMs);
    static bool exportHandshake(const char *name, const char *format);

    // Fase 5: WPS
    static bool wpsScan();
    static bool wpsBruteForce(const uint8_t *apBssid, const char **pinList, uint32_t count);
    static bool wpsPixieDust(const uint8_t *apBssid);
    static bool wpsBypassLock(const uint8_t *apBssid);

    static bool syncNtp(int timezoneHours = -3);
    static bool otaServer();
    static bool notify(const char *message);
    static bool mqttClient(const char *broker, uint16_t port, const char *topic);
    static bool telnetServer(uint16_t port = 23);
    static bool autoConnect(const char *appName = "DarkZero-Config");

    static bool startWebServer(uint16_t port = 80);
    static bool serveFile(const char *path);

    // Fase 6: Servicos HTTP adicionais
    static bool startWebSocket();
    static bool startCaptivePortal(const char *ssid, const char *html);
    static bool dnsSpoof(const char *domain, const IPAddress &redirectIp);
    static bool dhcpSpoof(const IPAddress &startIp, const IPAddress &endIp, const IPAddress &gateway, const IPAddress &dns);

    static void printStatus();
    static WiFiStatusInfo getStatus();
    static void setHostname(const char *hostname);
    static void disconnect();

    static const char *authModeToString(AuthMode auth);
    static const char *frameTypeName(uint8_t frameType);
    static String macToString(const uint8_t *mac);
    static String getOuiVendor(const uint8_t *mac);

private:
    static bool initialized;
    static WiFiMode currentMode;
    static char configuredHostname[32];
};

} // namespace WiFiModule
