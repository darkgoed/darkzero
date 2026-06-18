#include <Arduino.h>
#include <Wire.h>

#include "config.h"
#include "ir.h"
#include "menu.h"
#include "nfc.h"
#include "wifi_module.h"

namespace {
struct IrCommand {
  MenuAction action;
  uint8_t address;
  uint8_t command;
};

constexpr IrCommand IR_COMMANDS[] = {
    {MenuAction::IrPower, 0x00, 0x45},
    {MenuAction::IrVolumeUp, 0x00, 0x46},
    {MenuAction::IrVolumeDown, 0x00, 0x15},
};

unsigned long lastButtonEventMs = 0;

void runSelectedAction();

bool buttonPressed(uint8_t pin) {
  if (digitalRead(pin) != LOW) {
    return false;
  }

  const unsigned long now = millis();
  if (now - lastButtonEventMs <= 180) {
    return false;
  }

  lastButtonEventMs = now;
  return true;
}

bool sendIrCommand(MenuAction action) {
  for (const IrCommand &command : IR_COMMANDS) {
    if (command.action != action) {
      continue;
    }

    Serial.printf("IR: %s addr=0x%02X cmd=0x%02X GPIO=%u\n", Menu::currentLabel(),
                  command.address, command.command, IR_LED_PIN);
    Menu::setStatus("Enviando IR...");
    Menu::render();
    Ir::sendNec(command.address, command.command);
    Menu::setStatus("IR enviado");
    Menu::render();
    return true;
  }

  return false;
}

void handleSerialCommand(char command) {
  switch (command) {
  case 'w':
  case 'W':
  case 'u':
  case 'U':
    Menu::moveUp();
    break;
  case 's':
  case 'S':
  case 'd':
  case 'D':
    Menu::moveDown();
    break;
  case '\r':
  case 'o':
  case 'O':
    runSelectedAction();
    break;
  case 'c':
  case 'C':
    WiFiModule::WiFi::connect("DarkZero-Home", "mudar_senha");
    break;
  case 'a':
  case 'A':
    WiFiModule::WiFi::startAP(WIFI_AP_SSID, WIFI_AP_PASSWORD);
    break;
  case 'm':
  case 'M':
    WiFiModule::WiFi::startMonitor();
    break;
  case 'n':
  case 'N':
    WiFiModule::WiFi::syncNtp(-3);
    break;
  case '\n':
    break;
  default:
    Serial.println("Teclas: W/U=sobe, S/D=desce, Enter/O=OK, C=connect, A=AP, M=monitor, N=NTP");
    break;
  }
}

void runSelectedAction() {
  const MenuAction action = Menu::select();
  if (action == MenuAction::None) {
    return;
  }

  Serial.print("OK: ");
  Serial.println(Menu::currentLabel());

  if (sendIrCommand(action)) {
    return;
  }

  switch (action) {
  case MenuAction::NfcDiagnose:
    Menu::setStatus(Nfc::diagnose());
    break;
  case MenuAction::NfcScan:
    Menu::setStatus(Nfc::scan());
    break;
  case MenuAction::NfcWrite:
    Menu::setStatus(Nfc::write());
    break;
  case MenuAction::NfcWriteText:
    Menu::setStatus(Nfc::writeTextRecord());
    break;
  case MenuAction::NfcWriteSmartPoster:
    Menu::setStatus(Nfc::writeSmartPoster());
    break;
  case MenuAction::NfcWriteVcard:
    Menu::setStatus(Nfc::writeVcard());
    break;
  case MenuAction::NfcWriteAar:
    Menu::setStatus(Nfc::writeAar());
    break;
  case MenuAction::NfcClone:
    Menu::setStatus(Nfc::cloneTag());
    break;
  case MenuAction::NfcEmulate:
    Menu::setStatus(Nfc::emulate());
    break;
  case MenuAction::NfcReadMad:
    Menu::setStatus(Nfc::readMad());
    break;
  case MenuAction::NfcDumpClassic:
    Menu::setStatus(Nfc::dumpClassic());
    break;
  case MenuAction::NfcWriteClassicDump:
    Menu::setStatus(Nfc::writeClassicDump());
    break;
  case MenuAction::NfcDumpNtag:
    Menu::setStatus(Nfc::dumpNtag());
    break;
  case MenuAction::NfcWriteNtagDump:
    Menu::setStatus(Nfc::writeNtagDump());
    break;
  case MenuAction::NfcDetectMagicCard:
    Menu::setStatus(Nfc::detectMagicCard());
    break;
  case MenuAction::NfcWriteUidMagic:
    Menu::setStatus(Nfc::writeUidMagic());
    break;
  case MenuAction::NfcCrossClone:
    Menu::setStatus(Nfc::crossClone());
    break;
  case MenuAction::NfcNestedAttack:
    Menu::setStatus(Nfc::nestedAttack());
    break;
  case MenuAction::NfcDarksideAttack:
    Menu::setStatus(Nfc::darksideAttack());
    break;
  case MenuAction::NfcHardnestedAttack:
    Menu::setStatus(Nfc::hardnestedAttack());
    break;
  case MenuAction::NfcParityAttack:
    Menu::setStatus(Nfc::parityAttack());
    break;
  case MenuAction::NfcReplayAuth:
    Menu::setStatus(Nfc::replayAuth());
    break;
  case MenuAction::NfcLoadKeyDict:
    Menu::setStatus(Nfc::loadKeyDict());
    break;
  case MenuAction::NfcEmulateClassic:
    Menu::setStatus(Nfc::emulateClassic());
    break;
  case MenuAction::NfcEmulateNtag:
    Menu::setStatus(Nfc::emulateNtag());
    break;
  case MenuAction::NfcEmulatePayment:
    Menu::setStatus(Nfc::emulatePayment());
    break;
  case MenuAction::NfcEmulateTransit:
    Menu::setStatus(Nfc::emulateTransit());
    break;
  case MenuAction::NfcEmulatePersistent:
    Menu::setStatus(Nfc::emulatePersistent());
    break;
  case MenuAction::NfcSetEmulationConfig:
    Menu::setStatus(Nfc::setEmulationConfig());
    break;
  case MenuAction::NfcRelayProxy:
    Menu::setStatus(Nfc::relayProxy());
    break;
  case MenuAction::NfcRelayRemote:
    Menu::setStatus(Nfc::relayRemote());
    break;
  case MenuAction::NfcRelayLatencyCompensation:
    Menu::setStatus(Nfc::relayLatencyCompensation());
    break;
  case MenuAction::NfcFelicaReadId:
    Menu::setStatus(Nfc::felicaReadId());
    break;
  case MenuAction::NfcFelicaReadBlocks:
    Menu::setStatus(Nfc::felicaReadBlocks());
    break;
  case MenuAction::NfcEmulateFelica:
    Menu::setStatus(Nfc::emulateFelica());
    break;
  case MenuAction::NfcFelicaWriteBlock:
    Menu::setStatus(Nfc::felicaWriteBlock());
    break;
  case MenuAction::NfcIso14443_4Init:
    Menu::setStatus(Nfc::iso14443_4_init());
    break;
  case MenuAction::NfcSendApdu:
    Menu::setStatus(Nfc::sendApdu());
    break;
  case MenuAction::NfcDesfireGetAppIds:
    Menu::setStatus(Nfc::desfireGetAppIds());
    break;
  case MenuAction::NfcDesfireAuth:
    Menu::setStatus(Nfc::desfireAuth());
    break;
  case MenuAction::NfcDesfireDowngrade:
    Menu::setStatus(Nfc::desfireDowngrade());
    break;
  case MenuAction::NfcPrintHexDump:
    Menu::setStatus(Nfc::printHexDump());
    break;
  case MenuAction::NfcSaveDump:
    Menu::setStatus(Nfc::saveDump());
    break;
  case MenuAction::NfcLoadDump:
    Menu::setStatus(Nfc::loadDump());
    break;
  case MenuAction::NfcListDumps:
    Menu::setStatus(Nfc::listDumps());
    break;
  case MenuAction::NfcCompareTags:
    Menu::setStatus(Nfc::compareTags());
    break;
  case MenuAction::NfcEditBlock:
    Menu::setStatus(Nfc::editBlock());
    break;
  case MenuAction::NfcBrowseBlocks:
    Menu::setStatus(Nfc::browseBlocks());
    break;
  case MenuAction::NfcFuzzApdu:
    Menu::setStatus(Nfc::fuzzApdu());
    break;
  case MenuAction::NfcSniffNfc:
    Menu::setStatus(Nfc::sniffNfc());
    break;
  case MenuAction::WiFiScan:
    WiFiModule::WiFi::scan();
    Menu::setStatus("Scan no Serial");
    break;
  case MenuAction::WiFiStatus:
    WiFiModule::WiFi::printStatus();
    Menu::setStatus("Status no Serial");
    break;
  case MenuAction::WiFiStation:
    Menu::setStatus(WiFiModule::WiFi::connect("DarkZero-Home", "mudar_senha") ? "WiFi conectado"
                                                                              : "Falha WiFi");
    break;
  case MenuAction::WiFiAP:
    Menu::setStatus(WiFiModule::WiFi::startAP(WIFI_AP_SSID, WIFI_AP_PASSWORD) ? "AP iniciado" : "Falha AP");
    break;
  case MenuAction::WiFiAPStation:
    Menu::setStatus(WiFiModule::WiFi::startApStation(WIFI_AP_SSID, WIFI_AP_PASSWORD, "DarkZero-Home",
                                                     "mudar_senha")
                        ? "AP+Station"
                        : "Falha AP+STA");
    break;
  case MenuAction::WiFiMonitor:
    Menu::setStatus(WiFiModule::WiFi::startMonitor() ? "Monitor iniciado" : "Falha Monitor");
    break;
  case MenuAction::WiFiSniff:
    WiFiModule::WiFi::sniff(1, 10000);
    Menu::setStatus("Sniffer ch1");
    break;
  case MenuAction::WiFiChannelScan:
    WiFiModule::WiFi::scanChannel(6, 500);
    Menu::setStatus("Scan ch6");
    break;
  case MenuAction::WiFiProbeSniff:
    Menu::setStatus(WiFiModule::WiFi::sniffProbes(10000) ? "Probe sniffer" : "Falha Probe");
    break;
  case MenuAction::WiFiNtp:
    Menu::setStatus(WiFiModule::WiFi::syncNtp(-3) ? "NTP OK" : "NTP falhou");
    break;
  case MenuAction::WiFiOta:
    Menu::setStatus(WiFiModule::WiFi::otaServer() ? "OTA iniciado" : "Falha OTA");
    break;
  case MenuAction::WiFiWeb:
    Menu::setStatus(WiFiModule::WiFi::startWebServer(80) ? "Web iniciado" : "Falha Web");
    break;
  case MenuAction::WiFiFiles:
    Menu::setStatus(WiFiModule::WiFi::serveFile("/config.txt") ? "Arquivo no Serial" : "Arquivo ausente");
    break;
  case MenuAction::WiFiAutoConnect:
    Menu::setStatus(WiFiModule::WiFi::autoConnect() ? "AP config" : "Falha config");
    break;
  case MenuAction::WiFiBeacon:
    Menu::setStatus(WiFiModule::WiFi::sendBeacon("DarkZero-Beacon") ? "Beacon enviado" : "Falha Beacon");
    break;
  case MenuAction::WiFiDeauth:
    Menu::setStatus(WiFiModule::WiFi::deauth(nullptr, nullptr, 10, 1) ? "Deauth" : "Falha Deauth");
    break;
  case MenuAction::WiFiBeaconFlood:
    Menu::setStatus(WiFiModule::WiFi::beaconFlood(nullptr, 0) ? "BeaconFlood" : "Falha BeaconFlood");
    break;
  case MenuAction::WiFiEvilTwin:
    Menu::setStatus(WiFiModule::WiFi::evilTwin("TestAP", nullptr, 6) ? "EvilTwin" : "Falha EvilTwin");
    break;
  case MenuAction::WiFiCaptureHandshake:
    Menu::setStatus(WiFiModule::WiFi::captureHandshake(nullptr, nullptr, 10000) ? "CapHandshake" : "Falha CapHandshake");
    break;
  case MenuAction::WiFiCapturePmkid:
    Menu::setStatus(WiFiModule::WiFi::capturePmkid(nullptr, 10000) ? "CapPmkid" : "Falha CapPmkid");
    break;
  case MenuAction::WiFiSaveHandshake:
    Menu::setStatus(WiFiModule::WiFi::saveHandshake("test") ? "SaveHS" : "Falha SaveHS");
    break;
  case MenuAction::WiFiDictAttack:
    Menu::setStatus(WiFiModule::WiFi::dictionaryAttack("test", "wordlist") ? "DictAttack" : "Falha DictAttack");
    break;
  case MenuAction::WiFiPmkidAttack:
    Menu::setStatus(WiFiModule::WiFi::pmkidAttack("test", "ssid", "wordlist") ? "PmkidAtk" : "Falha PmkidAtk");
    break;
  case MenuAction::WiFiMassCollect:
    Menu::setStatus(WiFiModule::WiFi::massCollect(10000) ? "MassColl" : "Falha MassColl");
    break;
  case MenuAction::WiFiExportHandshake:
    Menu::setStatus(WiFiModule::WiFi::exportHandshake("test", "hccapx") ? "ExportHS" : "Falha ExportHS");
    break;
  case MenuAction::WiFiWpsScan:
    Menu::setStatus(WiFiModule::WiFi::wpsScan() ? "WPSScan" : "Falha WPSScan");
    break;
  case MenuAction::WiFiWpsBrute:
    Menu::setStatus(WiFiModule::WiFi::wpsBruteForce(nullptr, nullptr, 0) ? "WPSBrute" : "Falha WPSBrute");
    break;
  case MenuAction::WiFiWpsPixie:
    Menu::setStatus(WiFiModule::WiFi::wpsPixieDust(nullptr) ? "WPSPixie" : "Falha WPSPixie");
    break;
  case MenuAction::WiFiWpsBypass:
    Menu::setStatus(WiFiModule::WiFi::wpsBypassLock(nullptr) ? "WPSBypass" : "Falha WPSBypass");
    break;
  case MenuAction::WiFiWebSocket:
    Menu::setStatus(WiFiModule::WiFi::startWebSocket() ? "WebSocket" : "Falha WebSocket");
    break;
  case MenuAction::WiFiCaptivePortal:
    Menu::setStatus(WiFiModule::WiFi::startCaptivePortal("Captive", nullptr) ? "Captive" : "Falha Captive");
    break;
  case MenuAction::WiFiDnsSpoof:
    Menu::setStatus(WiFiModule::WiFi::dnsSpoof("example.com", WiFiModule::WiFi::getStatus().localIP) ? "DNSSpoof" : "Falha DNSSpoof");
    break;
  case MenuAction::WiFiDhcpSpoof:
    Menu::setStatus(WiFiModule::WiFi::dhcpSpoof(IPAddress(192,168,4,10), IPAddress(192,168,4,20), IPAddress(192,168,4,1), IPAddress(8,8,8,8)) ? "DHCPSpoof" : "Falha DHCPSpoof");
    break;
  case MenuAction::SystemInfo:
    Serial.printf("Botoes: UP=%u DOWN=%u OK=%u\n", BUTTON_UP_PIN, BUTTON_DOWN_PIN, BUTTON_OK_PIN);
    Serial.printf("IR: GPIO%u, carrier %luHz, NEC\n", IR_LED_PIN, IR_CARRIER_HZ);
    Serial.printf("WiFi: hostname=%s, AP=%s, OTA protegido\n", WIFI_HOSTNAME, WIFI_AP_SSID);
    Serial.printf("NFC: SDA=%u SCL=%u IRQ=%u RST=%u\n", I2C_SDA_PIN, I2C_SCL_PIN, PN532_IRQ_PIN,
                  PN532_RESET_PIN);
    Menu::setStatus("Infos no Serial");
    break;
  default:
    Menu::setStatus("Acao invalida");
    break;
  }

  Menu::render();
}
} // namespace

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println("DarkZero boot");

  pinMode(BUTTON_UP_PIN, INPUT_PULLUP);
  pinMode(BUTTON_DOWN_PIN, INPUT_PULLUP);
  pinMode(BUTTON_OK_PIN, INPUT_PULLUP);

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setClock(100000);
  Wire.setTimeOut(50);
  Ir::init();
  WiFiModule::WiFi::init();
  Menu::init();
  Nfc::init();

  Serial.println("Botoes: GPIO32=UP, GPIO33=DOWN, GPIO25=OK");
  Serial.println("IR: GPIO26, carrier 38kHz, protocolo NEC");
  Serial.printf("WiFi: hostname=%s AP=%s\n", WIFI_HOSTNAME, WIFI_AP_SSID);
#if PN532_TRANSPORT == PN532_TRANSPORT_HSU
  Serial.printf("PN532 HSU: RX=GPIO%u TX=GPIO%u baud=115200\n", PN532_HSU_RX_PIN,
                PN532_HSU_TX_PIN);
#elif PN532_TRANSPORT == PN532_TRANSPORT_SPI
  Serial.printf("PN532 SPI: SCK=GPIO18 MISO=GPIO19 MOSI=GPIO23 SS=GPIO%u\n",
                PN532_SPI_SS_PIN);
#else
  Serial.printf("PN532 I2C: SDA=GPIO%u SCL=GPIO%u IRQ=GPIO%u RST=GPIO%u\n", I2C_SDA_PIN,
                I2C_SCL_PIN, PN532_IRQ_PIN, PN532_RESET_PIN);
#endif
  Serial.println("Teclado Serial: W/U=sobe, S/D=desce, Enter/O=OK");
}

void loop() {
  while (Serial.available() > 0) {
    handleSerialCommand(static_cast<char>(Serial.read()));
  }

  if (buttonPressed(BUTTON_UP_PIN)) {
    Menu::moveUp();
  }

  if (buttonPressed(BUTTON_DOWN_PIN)) {
    Menu::moveDown();
  }

  if (buttonPressed(BUTTON_OK_PIN)) {
    runSelectedAction();
  }
}
