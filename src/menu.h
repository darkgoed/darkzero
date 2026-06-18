#pragma once

#include <Arduino.h>

enum class MenuAction : uint8_t {
  None,

  // IR Actions
  IrPower,
  IrVolumeUp,
  IrVolumeDown,

  // NFC - Leitura/Info
  NfcDiagnose,
  NfcScan,
  NfcReadMad,
  NfcWrite,
  NfcClone,
  NfcEmulate,

  // NFC - Escrita NDEF
  NfcWriteUri,
  NfcWriteText,
  NfcWriteSmartPoster,
  NfcWriteVcard,
  NfcWriteAar,

  // NFC - Clonagem / Dump
  NfcDumpClassic,
  NfcWriteClassicDump,
  NfcDumpNtag,
  NfcWriteNtagDump,
  NfcDetectMagicCard,
  NfcWriteUidMagic,
  NfcCrossClone,

  // NFC - Ataques de Chave (Classic)
  NfcNestedAttack,
  NfcDarksideAttack,
  NfcHardnestedAttack,
  NfcParityAttack,
  NfcReplayAuth,
  NfcLoadKeyDict,

  // NFC - Emulacao
  NfcEmulateClassic,
  NfcEmulateNtag,
  NfcEmulatePayment,
  NfcEmulateTransit,
  NfcEmulatePersistent,
  NfcSetEmulationConfig,

  // NFC - Relay
  NfcRelayProxy,
  NfcRelayRemote,
  NfcRelayLatencyCompensation,

  // NFC - FeliCa (Type 3)
  NfcFelicaReadId,
  NfcFelicaReadBlocks,
  NfcEmulateFelica,
  NfcFelicaWriteBlock,

  // NFC - DESFire / ISO14443-4
  NfcIso14443_4Init,
  NfcSendApdu,
  NfcDesfireGetAppIds,
  NfcDesfireAuth,
  NfcDesfireDowngrade,

  // NFC - Utilitarios
  NfcPrintHexDump,
  NfcSaveDump,
  NfcLoadDump,
  NfcListDumps,
  NfcCompareTags,
  NfcEditBlock,
  NfcBrowseBlocks,
  NfcFuzzApdu,
  NfcSniffNfc,

  // WiFi - Base
  WiFiScan,
  WiFiStatus,
  WiFiStation,
  WiFiAP,
  WiFiAPStation,

  // WiFi - Monitor/Sniffer
  WiFiMonitor,
  WiFiSniff,
  WiFiChannelScan,
  WiFiProbeSniff,

  // WiFi - Auditoria/ATAQUES
  WiFiBeacon,
  WiFiDeauth,
  WiFiBeaconFlood,
  WiFiEvilTwin,
  WiFiCaptureHandshake,
  WiFiCapturePmkid,

  // WiFi - Pos-Exploracao
  WiFiSaveHandshake,
  WiFiDictAttack,
  WiFiPmkidAttack,
  WiFiMassCollect,
  WiFiExportHandshake,

  // WiFi - WPS
  WiFiWpsScan,
  WiFiWpsBrute,
  WiFiWpsPixie,
  WiFiWpsBypass,

  // WiFi - Servicos HTTP
  WiFiWeb,
  WiFiFiles,
  WiFiWebSocket,
  WiFiCaptivePortal,
  WiFiDnsSpoof,
  WiFiDhcpSpoof,

  // WiFi - Automacao
  WiFiNtp,
  WiFiOta,
  WiFiAutoConnect,

  // Sistema
  SystemInfo,
};

namespace Menu {
void init();
void render();
void moveUp();
void moveDown();
MenuAction select();
void setStatus(const char *message);
const char *currentLabel();
}
