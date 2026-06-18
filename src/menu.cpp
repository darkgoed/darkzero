#include "menu.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>

#include "config.h"

namespace {
enum class MenuPage : uint8_t {
  Main,
  Ir,
  Nfc,
  WiFi,
};

struct MenuItem {
  const char *label;
  const char *detail;
  MenuAction action;
  MenuPage child;
  bool hasChild;
  bool goBack;
};

constexpr MenuItem MAIN_ITEMS[] = {
    {"IR", "Funcoes do IR", MenuAction::None, MenuPage::Ir, true, false},
    {"NFC", "Funcoes do NFC", MenuAction::None, MenuPage::Nfc, true, false},
    {"WiFi", "WiFi 2.4GHz", MenuAction::None, MenuPage::WiFi, true, false},
    {"Sistema", "Mostra pinos", MenuAction::SystemInfo, MenuPage::Main, false, false},
};

constexpr MenuItem IR_ITEMS[] = {
    {"Voltar", "Menu principal", MenuAction::None, MenuPage::Main, false, true},
    {"Power", "Envia NEC power", MenuAction::IrPower, MenuPage::Ir, false, false},
    {"Volume +", "Envia NEC vol+", MenuAction::IrVolumeUp, MenuPage::Ir, false, false},
    {"Volume -", "Envia NEC vol-", MenuAction::IrVolumeDown, MenuPage::Ir, false, false},
};

constexpr MenuItem NFC_ITEMS[] = {
    {"Voltar", "Menu principal", MenuAction::None, MenuPage::Main, false, true},
    {"Diagnostico", "Checa PN532/I2C", MenuAction::NfcDiagnose, MenuPage::Nfc, false, false},
    {"Ler tag", "UID/tipo", MenuAction::NfcScan, MenuPage::Nfc, false, false},
    {"URI NDEF", "Grava URI demo", MenuAction::NfcWrite, MenuPage::Nfc, false, false},
    {"Texto NDEF", "Grava Text NDEF", MenuAction::NfcWriteText, MenuPage::Nfc, false, false},
    {"Smart Poster", "SP NDEF", MenuAction::NfcWriteSmartPoster, MenuPage::Nfc, false, false},
    {"vCard", "Contato NDEF", MenuAction::NfcWriteVcard, MenuPage::Nfc, false, false},
    {"AAR", "Android App", MenuAction::NfcWriteAar, MenuPage::Nfc, false, false},
    {"NDEF Clone", "Rotulo seguro", MenuAction::NfcClone, MenuPage::Nfc, false, false},
    {"Emular", "Stub seguro", MenuAction::NfcEmulate, MenuPage::Nfc, false, false},
    {"Ler MAD", "Autorizacao", MenuAction::NfcReadMad, MenuPage::Nfc, false, false},
    {"Dump Classic", "Le Classic 1K", MenuAction::NfcDumpClassic, MenuPage::Nfc, false, false},
    {"Gravar Classic", "Stub seguro", MenuAction::NfcWriteClassicDump, MenuPage::Nfc, false, false},
    {"Dump NTAG", "Le paginas", MenuAction::NfcDumpNtag, MenuPage::Nfc, false, false},
    {"Gravar NTAG", "Stub seguro", MenuAction::NfcWriteNtagDump, MenuPage::Nfc, false, false},
    {"Magic Card", "Stub seguro", MenuAction::NfcDetectMagicCard, MenuPage::Nfc, false, false},
    {"UID Magic", "Stub seguro", MenuAction::NfcWriteUidMagic, MenuPage::Nfc, false, false},
    {"Cross Clone", "Stub seguro", MenuAction::NfcCrossClone, MenuPage::Nfc, false, false},
    {"Nested", "Bloqueado", MenuAction::NfcNestedAttack, MenuPage::Nfc, false, false},
    {"DarkSide", "Bloqueado", MenuAction::NfcDarksideAttack, MenuPage::Nfc, false, false},
    {"Hardnested", "Bloqueado", MenuAction::NfcHardnestedAttack, MenuPage::Nfc, false, false},
    {"Parity", "Bloqueado", MenuAction::NfcParityAttack, MenuPage::Nfc, false, false},
    {"Replay Auth", "Bloqueado", MenuAction::NfcReplayAuth, MenuPage::Nfc, false, false},
    {"Keys dict", "LittleFS/embed", MenuAction::NfcLoadKeyDict, MenuPage::Nfc, false, false},
    {"Emul Classic", "Stub seguro", MenuAction::NfcEmulateClassic, MenuPage::Nfc, false, false},
    {"Emul NTAG", "Stub seguro", MenuAction::NfcEmulateNtag, MenuPage::Nfc, false, false},
    {"Emul Pagto", "Bloqueado", MenuAction::NfcEmulatePayment, MenuPage::Nfc, false, false},
    {"Emul Transp", "Autorizado", MenuAction::NfcEmulateTransit, MenuPage::Nfc, false, false},
    {"Emul Persist", "Stub seguro", MenuAction::NfcEmulatePersistent, MenuPage::Nfc, false, false},
    {"Config Emul", "Stub seguro", MenuAction::NfcSetEmulationConfig, MenuPage::Nfc, false, false},
    {"Relay Proxy", "Bloqueado", MenuAction::NfcRelayProxy, MenuPage::Nfc, false, false},
    {"Relay Remoto", "Bloqueado", MenuAction::NfcRelayRemote, MenuPage::Nfc, false, false},
    {"Relay Latency", "Bloqueado", MenuAction::NfcRelayLatencyCompensation, MenuPage::Nfc, false, false},
    {"FeliCa ID", "Stub seguro", MenuAction::NfcFelicaReadId, MenuPage::Nfc, false, false},
    {"FeliCa Read", "Stub seguro", MenuAction::NfcFelicaReadBlocks, MenuPage::Nfc, false, false},
    {"Emul FeliCa", "Stub seguro", MenuAction::NfcEmulateFelica, MenuPage::Nfc, false, false},
    {"FeliCa Write", "Bloqueado", MenuAction::NfcFelicaWriteBlock, MenuPage::Nfc, false, false},
    {"ISO14443-4", "Stub seguro", MenuAction::NfcIso14443_4Init, MenuPage::Nfc, false, false},
    {"APDU", "Controlado", MenuAction::NfcSendApdu, MenuPage::Nfc, false, false},
    {"DESFire AID", "Stub seguro", MenuAction::NfcDesfireGetAppIds, MenuPage::Nfc, false, false},
    {"DESFire Auth", "Autorizado", MenuAction::NfcDesfireAuth, MenuPage::Nfc, false, false},
    {"DESFire Down", "Bloqueado", MenuAction::NfcDesfireDowngrade, MenuPage::Nfc, false, false},
    {"Hex Dump", "Ultimo dump", MenuAction::NfcPrintHexDump, MenuPage::Nfc, false, false},
    {"Salvar Dump", "LittleFS", MenuAction::NfcSaveDump, MenuPage::Nfc, false, false},
    {"Carregar Dump", "LittleFS", MenuAction::NfcLoadDump, MenuPage::Nfc, false, false},
    {"Listar Dumps", "LittleFS", MenuAction::NfcListDumps, MenuPage::Nfc, false, false},
    {"Comparar Tags", "Diffs", MenuAction::NfcCompareTags, MenuPage::Nfc, false, false},
    {"Editar Bloco", "Bloqueado", MenuAction::NfcEditBlock, MenuPage::Nfc, false, false},
    {"Browser Blocos", "Navegacao", MenuAction::NfcBrowseBlocks, MenuPage::Nfc, false, false},
    {"Fuzz APDU", "Bloqueado", MenuAction::NfcFuzzApdu, MenuPage::Nfc, false, false},
    {"Sniffer NFC", "Bloqueado", MenuAction::NfcSniffNfc, MenuPage::Nfc, false, false},
};

constexpr MenuItem WIFI_ITEMS[] = {
    {"Voltar", "Menu principal", MenuAction::None, MenuPage::Main, false, true},
    {"Scan", "Lista redes 2.4GHz", MenuAction::WiFiScan, MenuPage::WiFi, false, false},
    {"Status", "IP/MAC/RSSI", MenuAction::WiFiStatus, MenuPage::WiFi, false, false},
    {"Station", "Conecta padrao", MenuAction::WiFiStation, MenuPage::WiFi, false, false},
    {"Modo AP", "AP DarkZero", MenuAction::WiFiAP, MenuPage::WiFi, false, false},
    {"AP+Station", "AP e rede", MenuAction::WiFiAPStation, MenuPage::WiFi, false, false},
    {"Monitor", "Sniffer passivo", MenuAction::WiFiMonitor, MenuPage::WiFi, false, false},
    {"Sniffer ch1", "10s no canal 1", MenuAction::WiFiSniff, MenuPage::WiFi, false, false},
    {"Scan canal", "Canal 6 detalhado", MenuAction::WiFiChannelScan, MenuPage::WiFi, false, false},
    {"Probe Req", "Probe passivo", MenuAction::WiFiProbeSniff, MenuPage::WiFi, false, false},
    {"NTP", "Sincroniza hora", MenuAction::WiFiNtp, MenuPage::WiFi, false, false},
    {"OTA", "Servidor OTA", MenuAction::WiFiOta, MenuPage::WiFi, false, false},
    {"Web", "Dashboard HTTP", MenuAction::WiFiWeb, MenuPage::WiFi, false, false},
    {"Arquivos", "Lista LittleFS", MenuAction::WiFiFiles, MenuPage::WiFi, false, false},
    {"AutoConfig", "AP DarkZero-Config", MenuAction::WiFiAutoConnect, MenuPage::WiFi, false, false},
    {"Beacon", "Envia beacon", MenuAction::WiFiBeacon, MenuPage::WiFi, false, false},
    {"Deauth", "Ataque deauth", MenuAction::WiFiDeauth, MenuPage::WiFi, false, false},
    {"BeaconFlood", "Flood beacons", MenuAction::WiFiBeaconFlood, MenuPage::WiFi, false, false},
    {"EvilTwin", "AP falso", MenuAction::WiFiEvilTwin, MenuPage::WiFi, false, false},
    {"CapHandshk", "Captura handshake", MenuAction::WiFiCaptureHandshake, MenuPage::WiFi, false, false},
    {"CapPmkid", "Captura PMKID", MenuAction::WiFiCapturePmkid, MenuPage::WiFi, false, false},
    {"SaveHS", "Salva handshake", MenuAction::WiFiSaveHandshake, MenuPage::WiFi, false, false},
    {"DictAttack", "Ataque dicionario", MenuAction::WiFiDictAttack, MenuPage::WiFi, false, false},
    {"PmkidAtk", "Ataque PMKID", MenuAction::WiFiPmkidAttack, MenuPage::WiFi, false, false},
    {"MassColl", "Coleta massiva", MenuAction::WiFiMassCollect, MenuPage::WiFi, false, false},
    {"ExportHS", "Exporta handshake", MenuAction::WiFiExportHandshake, MenuPage::WiFi, false, false},
    {"WPSScan", "Scan WPS", MenuAction::WiFiWpsScan, MenuPage::WiFi, false, false},
    {"WPSBrute", "WPS brute PIN", MenuAction::WiFiWpsBrute, MenuPage::WiFi, false, false},
    {"WPSPixie", "WPS Pixie Dust", MenuAction::WiFiWpsPixie, MenuPage::WiFi, false, false},
    {"WPSBypass", "WPS lock bypass", MenuAction::WiFiWpsBypass, MenuPage::WiFi, false, false},
    {"WebSocket", "WS server", MenuAction::WiFiWebSocket, MenuPage::WiFi, false, false},
    {"Captive", "Captive portal", MenuAction::WiFiCaptivePortal, MenuPage::WiFi, false, false},
    {"DNSSpoof", "DNS spoof", MenuAction::WiFiDnsSpoof, MenuPage::WiFi, false, false},
    {"DHCPSpoof", "DHCP spoof", MenuAction::WiFiDhcpSpoof, MenuPage::WiFi, false, false},
};

constexpr uint8_t VISIBLE_ROWS = 5;
constexpr uint8_t ROW_TOP = 14;
constexpr uint8_t ROW_HEIGHT = 10;
constexpr uint8_t HEADER_LINE_Y = 10;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
MenuPage currentPage = MenuPage::Main;
uint8_t selectedIndex = 0;
uint8_t scrollOffset = 0;
char statusLine[24] = "Pronto";

const MenuItem *itemsForPage(MenuPage page, uint8_t &count) {
  switch (page) {
  case MenuPage::Ir:
    count = sizeof(IR_ITEMS) / sizeof(IR_ITEMS[0]);
    return IR_ITEMS;
  case MenuPage::Nfc:
    count = sizeof(NFC_ITEMS) / sizeof(NFC_ITEMS[0]);
    return NFC_ITEMS;
  case MenuPage::WiFi:
    count = sizeof(WIFI_ITEMS) / sizeof(WIFI_ITEMS[0]);
    return WIFI_ITEMS;
  case MenuPage::Main:
  default:
    count = sizeof(MAIN_ITEMS) / sizeof(MAIN_ITEMS[0]);
    return MAIN_ITEMS;
  }
}

const char *pageTitle() {
  switch (currentPage) {
  case MenuPage::Ir:
    return "IR";
  case MenuPage::Nfc:
    return "NFC";
  case MenuPage::WiFi:
    return "WiFi";
  case MenuPage::Main:
  default:
    return "DarkZero";
  }
}

const MenuItem *currentItems(uint8_t &count) {
  return itemsForPage(currentPage, count);
}

void clampScroll() {
  uint8_t itemCount = 0;
  currentItems(itemCount);

  if (selectedIndex < scrollOffset) {
    scrollOffset = selectedIndex;
  }

  if (selectedIndex >= scrollOffset + VISIBLE_ROWS) {
    scrollOffset = selectedIndex - VISIBLE_ROWS + 1;
  }
  if (scrollOffset + VISIBLE_ROWS > itemCount && itemCount > VISIBLE_ROWS) {
    scrollOffset = itemCount - VISIBLE_ROWS;
  }
}

void openPage(MenuPage page) {
  currentPage = page;
  selectedIndex = 0;
  scrollOffset = 0;
}

void goMain() {
  currentPage = MenuPage::Main;
  selectedIndex = 0;
  scrollOffset = 0;
}

const MenuItem &selectedItem() {
  uint8_t itemCount = 0;
  const MenuItem *items = currentItems(itemCount);
  return items[selectedIndex];
}

void printClipped(const char *text, uint8_t maxChars) {
  for (uint8_t i = 0; text[i] != '\0' && i < maxChars; i++) {
    display.print(text[i]);
  }
}
} // namespace

namespace Menu {
void init() {
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("Falha ao inicializar OLED SSD1306");
    return;
  }

  Serial.println("OLED SSD1306 OK");
  render();
}

void render() {
  uint8_t itemCount = 0;
  const MenuItem *items = currentItems(itemCount);

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  printClipped(pageTitle(), 12);
  display.setCursor(98, 0);
  display.printf("%u/%u", selectedIndex + 1, itemCount);
  display.drawLine(0, HEADER_LINE_Y, SCREEN_WIDTH - 1, HEADER_LINE_Y, SSD1306_WHITE);

  for (uint8_t row = 0; row < VISIBLE_ROWS; row++) {
    const uint8_t itemIndex = scrollOffset + row;
    if (itemIndex >= itemCount) {
      break;
    }

    const uint8_t y = ROW_TOP + (row * ROW_HEIGHT);
    const bool selected = itemIndex == selectedIndex;

    if (selected) {
      display.fillRect(0, y - 1, SCREEN_WIDTH, ROW_HEIGHT, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    } else {
      display.setTextColor(SSD1306_WHITE);
    }

    display.setCursor(2, y);
    display.print(selected ? "> " : "  ");
    printClipped(items[itemIndex].label, 18);
  }

  display.display();
}

void moveUp() {
  uint8_t itemCount = 0;
  const MenuItem *items = currentItems(itemCount);

  selectedIndex = (selectedIndex + itemCount - 1) % itemCount;
  clampScroll();
  setStatus(items[selectedIndex].detail);
  render();
}

void moveDown() {
  uint8_t itemCount = 0;
  const MenuItem *items = currentItems(itemCount);

  selectedIndex = (selectedIndex + 1) % itemCount;
  clampScroll();
  setStatus(items[selectedIndex].detail);
  render();
}

MenuAction select() {
  const MenuItem &item = selectedItem();

  if (item.goBack) {
    goMain();
    setStatus("Menu principal");
    render();
    return MenuAction::None;
  }

  if (item.hasChild) {
    openPage(item.child);
    setStatus(selectedItem().detail);
    render();
    return MenuAction::None;
  }

  return item.action;
}

void setStatus(const char *message) {
  snprintf(statusLine, sizeof(statusLine), "%s", message);
}

const char *currentLabel() {
  return selectedItem().label;
}
} // namespace Menu
