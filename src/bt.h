#pragma once

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <BLEServer.h>
#include <BLEService.h>
#include <BLECharacteristic.h>
#include <BLEBeacon.h>
#include <esp_bt_main.h>
#include <esp_bt_device.h>
#include <esp_gap_bt_api.h>
#include <esp_bt.h>
#include <esp_spp_api.h>
#include <esp_hidh.h>
#include <vector>
#include <string>

namespace Bt {

// Estrutura para dispositivos BLE encontrados
struct BleDeviceInfo {
    std::string name;
    std::string address;
    int rssi;
    std::vector<std::string> serviceUuids;
};

// Estrutura para dispositivos Classic Bluetooth encontrados
struct ClassicDeviceInfo {
    std::string name;
    std::string address;
    int rssi;
    uint32_t cod;  // Class of Device
    std::string codType;
};

// Fase 1: Base
void init();
void deinit();

std::vector<BleDeviceInfo> scanBle(uint32_t duration = 30000);
std::vector<ClassicDeviceInfo> scanClassic(uint32_t duration = 30000);
String getMacAddress();

// Fase 2: BLE Avançado
bool connectBle(const String &mac);
void discoverServices(BLEClient *client);
String readCharacteristic(const String &serviceUuid, const String &charUuid);
bool writeCharacteristic(const String &serviceUuid, const String &charUuid, const String &data, bool withResponse = true);
void subscribe(const String &serviceUuid, const String &charUuid);
void advertiseService(const String &serviceUuid, const String &data);
void startBeacon(uint8_t type, const String &data);
void bleSpam(uint8_t mode);

// Fase 3: Bluetooth Classic
void sdpDiscover(const String &mac);
bool connectSpp(const String &mac);
void sppTerminal();
bool pair(const String &mac);
void hidKeyboardStart();
void hidKeyboardType(const String &text);
void hidKeyboardPress(uint8_t modifiers, uint8_t key);
void hidMouseStart();
void hidMouseMove(int8_t dx, int8_t dy);
void hidMouseClick(uint8_t button);
void emulateHeadset();

// Fase 4: Ataques
bool setMac(const uint8_t *newMac);
void floodAttack(const String &targetMac);
void stealthScan();
void blueborneScan();
bool knobAttack(const String &targetMac);
void sniffPairing(const String &targetMac);

// Fase 5: Automação
void triggerOnNfc(const String &tagUid);
void startBleControl();
void otaBle();
void monitorBeacon(const String &uuid);
void proximityLog();

// Helpers
const char *codToString(uint32_t cod);
String macToString(const uint8_t *mac);
String uuidToString(const BLEUUID &uuid);

// Callbacks
void onBleScanResult(const BLEAdvertisedDevice &device);
void gapCallback(esp_bt_gap_cb_event_t event, esp_bt_gap_cb_param_t *param);

} // namespace Bt