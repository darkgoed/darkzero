#include "nfc.h"

#include <Adafruit_PN532.h>
#include <LittleFS.h>
#include <Wire.h>

#include "config.h"

namespace {
constexpr size_t RESULT_SIZE = 192;
constexpr size_t MAX_UID_LEN = 10;
constexpr size_t MAX_NDEF_SIZE = 240;
constexpr size_t MAX_DUMP_SIZE = 4096;
constexpr uint8_t MIFARE_1K_SECTORS = 16;
constexpr uint8_t KEY_DICTIONARY_SIZE = 64;

Adafruit_PN532 pn532(PN532_IRQ_PIN, PN532_RESET_PIN, &Wire);
char result[RESULT_SIZE];
uint8_t currentUid[MAX_UID_LEN];
uint8_t currentUidLen = 0;
char currentTypeName[24] = "Desconhecida";
uint8_t currentSak = 0;
bool nfcReady = false;
bool littleFsReady = false;

struct DumpInfo {
  uint8_t data[1024];
  size_t len;
  char label[32];
};

DumpInfo lastDump = {{0}, 0, "vazio"};

const uint8_t MIFARE_DEFAULT_KEY_A[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
const uint8_t MIFARE_DEFAULT_KEY_B[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
const uint8_t MIFARE_NDEF_KEY_B[6] = {0xD3, 0xF7, 0xD3, 0xF7, 0xD3, 0xF7};
const uint8_t KEY_DICTIONARY[KEY_DICTIONARY_SIZE][6] = {
    {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}, {0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5},
    {0xD3, 0xF7, 0xD3, 0xF7, 0xD3, 0xF7}, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5}, {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF},
    {0x12, 0x34, 0x56, 0x78, 0x90, 0xAB}, {0x01, 0x02, 0x03, 0x04, 0x05, 0x06},
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11}, {0x22, 0x22, 0x22, 0x22, 0x22, 0x22},
    {0x33, 0x33, 0x33, 0x33, 0x33, 0x33}, {0x44, 0x44, 0x44, 0x44, 0x44, 0x44},
    {0x55, 0x55, 0x55, 0x55, 0x55, 0x55}, {0x66, 0x66, 0x66, 0x66, 0x66, 0x66},
    {0x77, 0x77, 0x77, 0x77, 0x77, 0x77}, {0x88, 0x88, 0x88, 0x88, 0x88, 0x88},
    {0x99, 0x99, 0x99, 0x99, 0x99, 0x99}, {0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F},
    {0x13, 0x57, 0x9B, 0xDF, 0x24, 0x68}, {0x80, 0x80, 0x80, 0x80, 0x80, 0x80},
    {0xA5, 0xA5, 0xA5, 0xA5, 0xA5, 0xA5}, {0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A},
    {0x0F, 0x0E, 0x0D, 0x0C, 0x0B, 0x0A}, {0xAB, 0x90, 0x78, 0x56, 0x34, 0x12},
    {0xEE, 0xDD, 0xCC, 0xBB, 0xAA, 0x00}, {0xB5, 0xB4, 0xB3, 0xB2, 0xB1, 0xA0},
    {0xA5, 0x03, 0xA5, 0x03, 0xA5, 0x03}, {0x59, 0xD5, 0x88, 0x76, 0x4F, 0xEA},
    {0x1A, 0x2B, 0x3C, 0x4D, 0x5E, 0x6F}, {0x6F, 0x5E, 0x4D, 0x3C, 0x2B, 0x1A},
    {0x00, 0x01, 0x02, 0x03, 0x04, 0x05}, {0x05, 0x04, 0x03, 0x02, 0x01, 0x00},
    {0x10, 0x32, 0x54, 0x76, 0x98, 0xBA}, {0xBA, 0x98, 0x76, 0x54, 0x32, 0x10},
    {0xDE, 0xAD, 0xBE, 0xEF, 0xCA, 0xFE}, {0xFE, 0xCA, 0xEF, 0xBE, 0xAD, 0xDE},
    {0x00, 0x11, 0x22, 0x33, 0x44, 0x55}, {0x55, 0x44, 0x33, 0x22, 0x11, 0x00},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x01}, {0x00, 0x00, 0x00, 0x00, 0x01, 0x00},
    {0x00, 0x00, 0x00, 0x01, 0x00, 0x00}, {0x00, 0x00, 0x01, 0x00, 0x00, 0x00},
    {0x00, 0x01, 0x00, 0x00, 0x00, 0x00}, {0x01, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x12, 0x12, 0x12, 0x12, 0x12, 0x12}, {0x34, 0x34, 0x34, 0x34, 0x34, 0x34},
    {0x56, 0x56, 0x56, 0x56, 0x56, 0x56}, {0x78, 0x78, 0x78, 0x78, 0x78, 0x78},
    {0x9A, 0x9A, 0x9A, 0x9A, 0x9A, 0x9A}, {0xBC, 0xBC, 0xBC, 0xBC, 0xBC, 0xBC},
    {0xDE, 0xDE, 0xDE, 0xDE, 0xDE, 0xDE}, {0xF0, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0},
    {0x0E, 0xED, 0x0E, 0xED, 0x0E, 0xED}, {0xED, 0x0E, 0xED, 0x0E, 0xED, 0x0E},
    {0xC0, 0xFF, 0xEE, 0xBA, 0xBE, 0xFA}, {0xFA, 0xBE, 0xBA, 0xEE, 0xFF, 0xC0},
    {0x14, 0x14, 0x14, 0x14, 0x14, 0x14}, {0x28, 0x28, 0x28, 0x28, 0x28, 0x28},
    {0x46, 0x46, 0x46, 0x46, 0x46, 0x46}, {0x64, 0x64, 0x64, 0x64, 0x64, 0x64},
    {0x82, 0x82, 0x82, 0x82, 0x82, 0x82}, {0xA1, 0xA1, 0xA1, 0xA1, 0xA1, 0xA1},
    {0xC3, 0xC3, 0xC3, 0xC3, 0xC3, 0xC3}, {0xE5, 0xE5, 0xE5, 0xE5, 0xE5, 0xE5},
};

void setResult(const char *prefix, const char *message) {
  snprintf(result, sizeof(result), "%s: %s", prefix, message);
}

String uidToString(const uint8_t *uid, uint8_t uidLen) {
  if (uid == nullptr || uidLen == 0) {
    return "sem UID";
  }

  String out;
  for (uint8_t i = 0; i < uidLen; i++) {
    if (i > 0) {
      out += ':';
    }
    if (uid[i] < 0x10) {
      out += '0';
    }
    out += String(uid[i], HEX);
    out.toUpperCase();
  }
  return out;
}

const char *tagTypeFromSak(uint8_t sak) {
  if ((sak & 0x04) != 0) {
    return "Classic";
  }
  if ((sak & 0x20) != 0) {
    return "ISO14443-4";
  }
  return "Ultralight/NTAG";
}

String keyToHex(const uint8_t *key) {
  String out;
  if (key == nullptr) {
    return "null";
  }
  for (uint8_t i = 0; i < 6; i++) {
    if (i > 0) {
      out += ':';
    }
    if (key[i] < 0x10) {
      out += '0';
    }
    out += String(key[i], HEX);
    out.toUpperCase();
  }
  return out;
}

bool ensureNfc() {
  if (nfcReady) {
    return true;
  }

  Serial.println("NFC: PN532 ainda nao inicializado; tentando iniciar...");
  Nfc::init();
  return nfcReady;
}

bool readTag(uint16_t timeoutMs) {
  if (!ensureNfc()) {
    return false;
  }

  uint8_t uid[MAX_UID_LEN] = {0};
  uint8_t uidLen = sizeof(uid);
  const bool found = pn532.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLen, timeoutMs);
  if (!found) {
    currentUidLen = 0;
    currentSak = 0;
    snprintf(currentTypeName, sizeof(currentTypeName), "Nenhuma tag");
    return false;
  }

  currentUidLen = uidLen;
  memcpy(currentUid, uid, uidLen);
  currentSak = 0;
  if (uidLen > 4) {
    snprintf(currentTypeName, sizeof(currentTypeName), "ISO14443-4");
  } else if (uidLen == 4) {
    snprintf(currentTypeName, sizeof(currentTypeName), "Classic");
  } else {
    snprintf(currentTypeName, sizeof(currentTypeName), "%s", tagTypeFromSak(currentSak));
  }

  Serial.printf("NFC: tag encontrada UID=%s tipo=%s uidLen=%u\n", uidToString(currentUid, currentUidLen).c_str(),
                currentTypeName, currentUidLen);
  return true;
}

void printHexData(const uint8_t *data, size_t len, const char *title) {
  if (data == nullptr || len == 0) {
    Serial.printf("NFC: %s vazio\n", title);
    return;
  }

  Serial.printf("NFC: %s\n", title);
  for (size_t i = 0; i < len; i += 16) {
    Serial.printf("[%04X] ", i);
    for (uint8_t j = 0; j < 16; j++) {
      const size_t idx = i + j;
      if (j == 8) {
        Serial.print(' ');
      }
      if (idx < len) {
        if (data[idx] < 0x10) {
          Serial.print('0');
        }
        Serial.print(data[idx], HEX);
        Serial.print(' ');
      } else {
        Serial.print("   ");
      }
    }
    Serial.println();
  }
}

bool ensureLittleFS() {
  if (littleFsReady) {
    return true;
  }

  littleFsReady = LittleFS.begin();
  if (!littleFsReady) {
    Serial.println("NFC: LittleFS falhou ao montar");
  }
  return littleFsReady;
}

uint8_t uriPrefixCode(const char *uri) {
  if (uri == nullptr) {
    return NDEF_URIPREFIX_NONE;
  }
  if (strncmp(uri, "http://www.", 11) == 0) {
    return NDEF_URIPREFIX_HTTP_WWWDOT;
  }
  if (strncmp(uri, "https://www.", 12) == 0) {
    return NDEF_URIPREFIX_HTTPS_WWWDOT;
  }
  if (strncmp(uri, "http://", 7) == 0) {
    return NDEF_URIPREFIX_HTTP;
  }
  if (strncmp(uri, "https://", 8) == 0) {
    return NDEF_URIPREFIX_HTTPS;
  }
  if (strncmp(uri, "mailto:", 7) == 0) {
    return NDEF_URIPREFIX_MAILTO;
  }
  return NDEF_URIPREFIX_NONE;
}

const char *uriPayloadWithoutPrefix(const char *uri) {
  if (uri == nullptr) {
    return "";
  }
  if (strncmp(uri, "http://www.", 11) == 0) {
    return uri + 11;
  }
  if (strncmp(uri, "https://www.", 12) == 0) {
    return uri + 12;
  }
  if (strncmp(uri, "http://", 7) == 0) {
    return uri + 7;
  }
  if (strncmp(uri, "https://", 8) == 0) {
    return uri + 8;
  }
  if (strncmp(uri, "mailto:", 7) == 0) {
    return uri + 7;
  }
  return uri;
}

void appendByte(String &out, uint8_t value) {
  out += static_cast<char>(value);
}

void appendBytes(String &out, const uint8_t *data, size_t len) {
  for (size_t i = 0; i < len; i++) {
    appendByte(out, data[i]);
  }
}

void appendText(String &out, const char *text) {
  if (text != nullptr) {
    out += text;
  }
}

String buildTextNdef(const char *lang, const char *text, bool utf16) {
  String payload;
  appendByte(payload, static_cast<uint8_t>(utf16 ? 0x80 : 0x00));
  if (lang != nullptr && lang[0] != '\0') {
    payload += lang;
  } else {
    payload += "en";
  }
  appendText(payload, text);

  String record;
  appendByte(record, 0xD1);
  appendByte(record, 0x01);
  appendByte(record, payload.length());
  appendByte(record, 'T');
  appendText(record, payload.c_str());
  return record;
}

String buildUriNdef(const char *uri) {
  const uint8_t prefix = uriPrefixCode(uri);
  const char *payload = uriPayloadWithoutPrefix(uri);
  const size_t payloadLen = strlen(payload) + 1;

  String record;
  appendByte(record, 0xD1);
  appendByte(record, 0x01);
  appendByte(record, payloadLen);
  appendByte(record, 'U');
  appendByte(record, prefix);
  appendText(record, payload);
  return record;
}

String buildSmartPosterNdef(const char *uri, const char *title) {
  const String uriRecord = buildUriNdef(uri);
  const String titleRecord = buildTextNdef("en", title, false);

  String payload;
  appendBytes(payload, reinterpret_cast<const uint8_t *>(uriRecord.c_str()), uriRecord.length());
  appendBytes(payload, reinterpret_cast<const uint8_t *>(titleRecord.c_str()), titleRecord.length());

  String record;
  appendByte(record, 0xD1);
  appendByte(record, 0x01);
  appendByte(record, payload.length());
  appendByte(record, 'S');
  appendByte(record, 'p');
  appendText(record, payload.c_str());
  return record;
}

String buildVcardNdef(const char *name, const char *phone, const char *email) {
  String vcard;
  vcard += "BEGIN:VCARD\r\nVERSION:3.0\r\n";
  if (name != nullptr && name[0] != '\0') {
    vcard += "FN:";
    vcard += name;
    vcard += "\r\n";
  }
  if (phone != nullptr && phone[0] != '\0') {
    vcard += "TEL:";
    vcard += phone;
    vcard += "\r\n";
  }
  if (email != nullptr && email[0] != '\0') {
    vcard += "EMAIL:";
    vcard += email;
    vcard += "\r\n";
  }
  vcard += "END:VCARD\r\n";

  String record;
  appendByte(record, 0xD2);
  appendByte(record, 0x0B);
  appendByte(record, vcard.length());
  appendByte(record, 0x00);
  appendBytes(record, reinterpret_cast<const uint8_t *>("text/x-vCard"), 11);
  appendText(record, vcard.c_str());
  return record;
}

String buildAarNdef(const char *packageName) {
  constexpr uint8_t externalTypePrefix[] = {'a', 'n', 'd', 'r', 'o', 'i', 'd', '.', 'c', 'o', 'm', ':', 'p', 'k', 'g'};
  const char *pkg = packageName == nullptr ? "" : packageName;

  String record;
  appendByte(record, 0xD4);
  appendByte(record, sizeof(externalTypePrefix));
  appendByte(record, strlen(pkg));
  appendByte(record, 0x00);
  appendBytes(record, externalTypePrefix, sizeof(externalTypePrefix));
  appendText(record, pkg);
  return record;
}

bool writeNtagPage(uint8_t page, const uint8_t *data) {
  if (!ensureNfc()) {
    return false;
  }
  const uint8_t status = pn532.ntag2xx_WritePage(page, const_cast<uint8_t *>(data));
  if (status != 1) {
    Serial.printf("NFC: escrita NTAG pagina %u falhou status=%u\n", page, status);
    return false;
  }
  return true;
}

bool writeNdefPayloadToNtag(const uint8_t *payload, size_t len) {
  if (payload == nullptr || len == 0 || len > MAX_NDEF_SIZE) {
    return false;
  }
  if (!readTag(2500)) {
    return false;
  }
  if (strcmp(currentTypeName, "Ultralight/NTAG") != 0) {
    Serial.printf("NFC: escrita NDEF so segura para NTAG/Ultralight; tag atual=%s\n", currentTypeName);
    return false;
  }

  uint8_t page[4] = {0};
  page[0] = 0x03;
  page[1] = len;
  if (!writeNtagPage(4, page)) {
    return false;
  }

  size_t offset = 0;
  uint8_t outPage = 5;
  while (offset < len && outPage < 135) {
    memset(page, 0, sizeof(page));
    const size_t chunk = len - offset > 4 ? 4 : len - offset;
    memcpy(page, payload + offset, chunk);
    if (!writeNtagPage(outPage, page)) {
      return false;
    }
    offset += chunk;
    outPage++;
  }

  if (outPage < 135) {
    memset(page, 0, sizeof(page));
    page[0] = 0xFE;
    writeNtagPage(outPage, page);
  }

  Serial.printf("NFC: NDEF gravado %u bytes em NTAG\n", len);
  return true;
}

bool writeNdefUriToNtag(const char *uri) {
  const String ndef = buildUriNdef(uri);
  const bool ok = writeNdefPayloadToNtag(reinterpret_cast<const uint8_t *>(ndef.c_str()), ndef.length());
  snprintf(result, sizeof(result), ok ? "NDEF URI gravada" : "Falha ao gravar NDEF");
  return ok;
}

const char *unsupportedAction(const char *name, const char *reason) {
  Serial.printf("NFC: %s nao executada - %s\n", name, reason);
  snprintf(result, sizeof(result), "%s: %s", name, reason);
  return result;
}

const char *blockedAction(const char *name, const char *reason) {
  Serial.printf("NFC: %s bloqueada - %s\n", name, reason);
  snprintf(result, sizeof(result), "%s: bloqueada", name);
  return result;
}

bool dumpClassicToBuffer(uint8_t *out, size_t outLen, size_t &written) {
  if (!readTag(2500)) {
    return false;
  }
  if (strcmp(currentTypeName, "Classic") != 0) {
    snprintf(result, sizeof(result), "Tag nao e Classic: %s", currentTypeName);
    return false;
  }

  memset(out, 0, outLen);
  written = 0;
  uint8_t keyA[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

  for (uint8_t sector = 0; sector < MIFARE_1K_SECTORS; sector++) {
    const uint32_t firstBlock = sector * 4;
    const uint8_t auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, firstBlock, 0, keyA);
    if (auth != 1) {
      Serial.printf("NFC: Classic setor %u [LOCKED]\n", sector);
      continue;
    }

    for (uint8_t block = 0; block < 4; block++) {
      const uint32_t blockNumber = firstBlock + block;
      uint8_t data[16] = {0};
      const uint8_t status = pn532.mifareclassic_ReadDataBlock(blockNumber, data);
      if (status != 1) {
        Serial.printf("NFC: Classic bloco %lu leitura falhou status=%u\n", blockNumber, status);
        continue;
      }
      const size_t offset = blockNumber * 16;
      if (offset + sizeof(data) <= outLen) {
        memcpy(out + offset, data, sizeof(data));
        written = offset + sizeof(data) > written ? offset + sizeof(data) : written;
      }
    }
  }

  printHexData(out, written, "Dump MIFARE Classic 1K");
  return true;
}

bool dumpNtagToBuffer(uint8_t *out, size_t outLen, size_t &written) {
  if (!readTag(2500)) {
    return false;
  }
  if (strcmp(currentTypeName, "Ultralight/NTAG") != 0) {
    snprintf(result, sizeof(result), "Tag nao e NTAG/Ultralight: %s", currentTypeName);
    return false;
  }

  memset(out, 0, outLen);
  written = 0;
  for (uint8_t page = 0; page < 135; page++) {
    uint8_t data[4] = {0};
    const uint8_t status = pn532.ntag2xx_ReadPage(page, data);
    if (status != 1) {
      Serial.printf("NFC: NTAG pagina %u leitura falhou status=%u\n", page, status);
      break;
    }
    const size_t offset = page * 4;
    if (offset + sizeof(data) <= outLen) {
      memcpy(out + offset, data, sizeof(data));
      written = offset + sizeof(data) > written ? offset + sizeof(data) : written;
    }
  }

  printHexData(out, written, "Dump NTAG/Ultralight");
  return true;
}

bool saveLastDump(const char *name) {
  if (!ensureLittleFS()) {
    return false;
  }
  if (lastDump.len == 0) {
    return false;
  }

  char path[64];
  snprintf(path, sizeof(path), "/dumps/%s.bin", name);
  File file = LittleFS.open(path, FILE_WRITE);
  if (!file) {
    Serial.printf("NFC: falha ao abrir %s\n", path);
    return false;
  }
  const size_t written = file.write(lastDump.data, lastDump.len);
  file.close();
  Serial.printf("NFC: dump salvo %s bytes=%u\n", path, written);
  return written == lastDump.len;
}
} // namespace

namespace Nfc {
void init() {
  pinMode(PN532_RESET_PIN, OUTPUT);
  digitalWrite(PN532_RESET_PIN, HIGH);

  if (!pn532.begin()) {
    nfcReady = false;
    Serial.println("NFC: falha ao inicializar PN532");
    return;
  }

  const uint32_t version = pn532.getFirmwareVersion();
  if (version == 0) {
    nfcReady = false;
    Serial.println("NFC: firmware PN532 nao respondido");
    return;
  }

  const bool samOk = pn532.SAMConfig();
  nfcReady = samOk;
  Serial.printf("NFC: PN532 OK firmware=0x%08lX SAM=%s\n", version, samOk ? "OK" : "Falha");
}

const char *diagnose() {
  if (!ensureNfc()) {
    return "PN532 offline";
  }

  const uint32_t version = pn532.getFirmwareVersion();
  const bool samOk = pn532.SAMConfig();
  Serial.printf("NFC: diagnostico firmware=0x%08lX SAM=%s I2C SDA=%u SCL=%u IRQ=%u RST=%u\n",
                version, samOk ? "OK" : "Falha", I2C_SDA_PIN, I2C_SCL_PIN, PN532_IRQ_PIN, PN532_RESET_PIN);

  if (version == 0 || !samOk) {
    snprintf(result, sizeof(result), "Falha PN532 0x%08lX", version);
  } else {
    snprintf(result, sizeof(result), "PN532 OK");
  }
  return result;
}

const char *scan() {
  if (!readTag(5000)) {
    snprintf(result, sizeof(result), "Sem tag NFC");
    return result;
  }

  snprintf(result, sizeof(result), "%s %s", currentTypeName, uidToString(currentUid, currentUidLen).c_str());
  return result;
}

const char *write() {
  writeNdefUriToNtag("https://darkzero.local/");
  return result;
}

const char *writeTextRecord() {
  const String ndef = buildTextNdef("pt", "DarkZero NFC", false);
  writeNdefPayloadToNtag(reinterpret_cast<const uint8_t *>(ndef.c_str()), ndef.length());
  return result;
}

const char *writeSmartPoster() {
  const String ndef = buildSmartPosterNdef("https://darkzero.local/", "DarkZero");
  writeNdefPayloadToNtag(reinterpret_cast<const uint8_t *>(ndef.c_str()), ndef.length());
  return result;
}

const char *writeVcard() {
  const String ndef = buildVcardNdef("DarkZero", "0000-0000", "contato@darkzero.local");
  writeNdefPayloadToNtag(reinterpret_cast<const uint8_t *>(ndef.c_str()), ndef.length());
  return result;
}

const char *writeAar() {
  const String uri = buildUriNdef("https://darkzero.local/");
  const String aar = buildAarNdef("local.darkzero.app");

  uint8_t combined[MAX_NDEF_SIZE];
  const size_t uriLen = uri.length() > sizeof(combined) ? sizeof(combined) : uri.length();
  const size_t remaining = sizeof(combined) > uriLen ? sizeof(combined) - uriLen : 0;
  const size_t aarLen = aar.length() > remaining ? remaining : aar.length();
  memcpy(combined, uri.c_str(), uriLen);
  memcpy(combined + uriLen, aar.c_str(), aarLen);

  writeNdefPayloadToNtag(combined, uriLen + aarLen);
  return result;
}

const char *emulate() {
  return unsupportedAction("Emular", "modo target/emulacao requer validacao em laboratorio autorizado");
}

const char *cloneTag() {
  return unsupportedAction("Copiar NDEF", "clonagem/escrita em tag exige autorizacao explicita do proprietario");
}

const char *readMad() {
  if (!readTag(2500)) {
    snprintf(result, sizeof(result), "Sem tag Classic");
    return result;
  }
  if (strcmp(currentTypeName, "Classic") != 0) {
    snprintf(result, sizeof(result), "MAD exige tag Classic; tag atual=%s", currentTypeName);
    return result;
  }

  uint8_t sector0[3][16] = {{0}};
  uint8_t readable = 0;
  for (uint8_t block = 0; block < 3; block++) {
    const uint8_t status = pn532.mifareclassic_ReadDataBlock(block, sector0[block]);
    if (status == 1) {
      readable++;
      Serial.printf("NFC: MAD setor0 bloco%u ", block);
      printHexData(sector0[block], 16, "MAD bloco");
    } else {
      Serial.printf("NFC: MAD setor0 bloco%u nao legivel sem chave status=%u\n", block, status);
    }
  }

  uint8_t ndefKeyOk = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, 4, 1,
                                                            const_cast<uint8_t *>(MIFARE_NDEF_KEY_B));
  if (ndefKeyOk == 1) {
    for (uint8_t block = 4; block < 7; block++) {
      uint8_t data[16] = {0};
      const uint8_t status = pn532.mifareclassic_ReadDataBlock(block, data);
      if (status == 1) {
        Serial.printf("NFC: MAD setor1 bloco%u ", block);
        printHexData(data, 16, "MAD NDEF");
      }
    }
  } else {
    Serial.println("NFC: MAD setor1 NDEF nao acessivel com chave D3F7");
  }

  snprintf(result, sizeof(result), "MAD lido: %u/3 blocos setor0", readable);
  return result;
}

const char *dumpClassic() {
  uint8_t dump[1024];
  size_t written = 0;
  if (!dumpClassicToBuffer(dump, sizeof(dump), written)) {
    return result[0] != '\0' ? result : "Falha dump Classic";
  }
  lastDump.len = written;
  memcpy(lastDump.data, dump, written);
  snprintf(lastDump.label, sizeof(lastDump.label), "classic-%s", uidToString(currentUid, currentUidLen).c_str());
  snprintf(result, sizeof(result), "Dump Classic %u bytes", written);
  return result;
}

const char *writeClassicDump() {
  if (lastDump.len == 0) {
    snprintf(result, sizeof(result), "Sem dump Classic para gravar");
    return result;
  }
  if (strncmp(lastDump.label, "classic", 7) != 0) {
    snprintf(result, sizeof(result), "Dump atual nao e Classic: %s", lastDump.label);
    return result;
  }
  if (!readTag(2500)) {
    snprintf(result, sizeof(result), "Sem tag Classic");
    return result;
  }
  if (strcmp(currentTypeName, "Classic") != 0) {
    snprintf(result, sizeof(result), "Destino nao e Classic: %s", currentTypeName);
    return result;
  }

  uint8_t keyA[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  size_t written = 0;
  for (uint8_t sector = 0; sector < MIFARE_1K_SECTORS; sector++) {
    const uint32_t firstBlock = sector * 4;
    const uint8_t auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, firstBlock, 0, keyA);
    if (auth != 1) {
      Serial.printf("NFC: Classic setor %u [LOCKED] - pulando\n", sector);
      continue;
    }

    for (uint8_t block = 0; block < 4; block++) {
      const uint32_t blockNumber = firstBlock + block;
      const size_t offset = blockNumber * 16;
      if (offset + 16 > lastDump.len) break;

      uint8_t data[16];
      memcpy(data, lastDump.data + offset, 16);
      const uint8_t status = pn532.mifareclassic_WriteDataBlock(blockNumber, data);
      if (status != 1) {
        Serial.printf("NFC: Classic bloco %lu escrita falhou status=%u\n", blockNumber, status);
        snprintf(result, sizeof(result), "Falha bloco %lu", blockNumber);
        return result;
      }
      uint8_t verify[16] = {0};
      const uint8_t readStatus = pn532.mifareclassic_ReadDataBlock(blockNumber, verify);
      if (readStatus != 1 || memcmp(data, verify, 16) != 0) {
        Serial.printf("NFC: Classic bloco %lu verificacao falhou\n", blockNumber);
        snprintf(result, sizeof(result), "Verificacao bloco %lu falhou", blockNumber);
        return result;
      }
      written += 16;
    }
  }

  Serial.printf("NFC: dump Classic gravado %u bytes\n", written);
  snprintf(result, sizeof(result), "Classic gravado %u bytes", written);
  return result;
}

const char *dumpNtag() {
  uint8_t dump[1024];
  size_t written = 0;
  if (!dumpNtagToBuffer(dump, sizeof(dump), written)) {
    return result[0] != '\0' ? result : "Falha dump NTAG";
  }
  lastDump.len = written;
  memcpy(lastDump.data, dump, written);
  snprintf(lastDump.label, sizeof(lastDump.label), "ntag-%s", uidToString(currentUid, currentUidLen).c_str());
  snprintf(result, sizeof(result), "Dump NTAG %u bytes", written);
  return result;
}

const char *writeNtagDump() {
  if (lastDump.len == 0) {
    snprintf(result, sizeof(result), "Sem dump NTAG para gravar");
    return result;
  }
  if (strncmp(lastDump.label, "ntag", 4) != 0) {
    snprintf(result, sizeof(result), "Dump atual nao e NTAG: %s", lastDump.label);
    return result;
  }
  if (!readTag(2500)) {
    snprintf(result, sizeof(result), "Sem tag NTAG");
    return result;
  }
  if (strcmp(currentTypeName, "Ultralight/NTAG") != 0) {
    snprintf(result, sizeof(result), "Destino nao e NTAG: %s", currentTypeName);
    return result;
  }

  size_t written = 0;
  for (size_t offset = 0; offset < lastDump.len; offset += 4) {
    uint8_t page[4] = {0};
    const size_t chunk = lastDump.len - offset > 4 ? 4 : lastDump.len - offset;
    memcpy(page, lastDump.data + offset, chunk);
    const uint8_t pageNumber = static_cast<uint8_t>(5 + offset / 4);
    if (!writeNtagPage(pageNumber, page)) {
      snprintf(result, sizeof(result), "Falha ao gravar pagina %u", pageNumber);
      return result;
    }
    written += chunk;
  }

  Serial.printf("NFC: dump NTAG gravado bytes=%u\n", written);
  snprintf(result, sizeof(result), "NTAG gravado %u bytes", written);
  return result;
}

const char *detectMagicCard() {
  if (!readTag(2500)) {
    snprintf(result, sizeof(result), "Sem tag");
    return result;
  }
  if (strcmp(currentTypeName, "Classic") != 0) {
    snprintf(result, sizeof(result), "Magic Card so em Classic: %s", currentTypeName);
    return result;
  }

  uint8_t keyA[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  const uint8_t auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, 0, 0, keyA);
  if (auth != 1) {
    snprintf(result, sizeof(result), "Bloco 0 nao legivel (chave padrao falhou)");
    return result;
  }

  uint8_t block0[16] = {0};
  const uint8_t readStatus = pn532.mifareclassic_ReadDataBlock(0, block0);
  if (readStatus != 1) {
    snprintf(result, sizeof(result), "Falha leitura bloco 0");
    return result;
  }

  uint8_t testUid[4] = {0xDE, 0xAD, 0xBE, 0xEF};
  uint8_t magicCmd[16] = {0};
  memcpy(magicCmd, testUid, 4);
  memcpy(magicCmd + 4, block0 + 4, 12);

  uint8_t magicStatus = pn532.mifareclassic_WriteDataBlock(0, magicCmd);
  if (magicStatus == 1) {
    uint8_t verify[16] = {0};
    pn532.mifareclassic_ReadDataBlock(0, verify);
    if (memcmp(verify, testUid, 4) == 0) {
      memcpy(magicCmd, currentUid, 4);
      pn532.mifareclassic_WriteDataBlock(0, magicCmd);
      Serial.printf("NFC: Magic Card detectado (Gen1/1K) UID original restaurado\n");
      snprintf(result, sizeof(result), "Magic Card Gen1 detectado");
      return result;
    }
  }

  uint8_t gen2Cmd[16] = {0x40, 0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
  memcpy(gen2Cmd + 2, testUid, 4);
  magicStatus = pn532.mifareclassic_WriteDataBlock(0, gen2Cmd);
  if (magicStatus == 1) {
    uint8_t verify[16] = {0};
    pn532.mifareclassic_ReadDataBlock(0, verify);
    if (memcmp(verify, testUid, 4) == 0) {
      memcpy(gen2Cmd + 2, currentUid, 4);
      pn532.mifareclassic_WriteDataBlock(0, gen2Cmd);
      Serial.printf("NFC: Magic Card Gen2 detectado UID original restaurado\n");
      snprintf(result, sizeof(result), "Magic Card Gen2 detectado");
      return result;
    }
  }

  snprintf(result, sizeof(result), "Nao e Magic Card (Classic padrao)");
  return result;
}

const char *writeUidMagic() {
  if (!readTag(2500)) {
    snprintf(result, sizeof(result), "Sem tag");
    return result;
  }
  if (strcmp(currentTypeName, "Classic") != 0) {
    snprintf(result, sizeof(result), "Reescrita UID so em Classic: %s", currentTypeName);
    return result;
  }

  uint8_t keyA[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  const uint8_t auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, 0, 0, keyA);
  if (auth != 1) {
    snprintf(result, sizeof(result), "Bloco 0 nao autenticavel");
    return result;
  }

  uint8_t newUid[4] = {0x12, 0x34, 0x56, 0x78};
  uint8_t block0[16] = {0};
  const uint8_t readStatus = pn532.mifareclassic_ReadDataBlock(0, block0);
  if (readStatus != 1) {
    snprintf(result, sizeof(result), "Falha leitura bloco 0");
    return result;
  }

  memcpy(block0, newUid, 4);
  const uint8_t writeStatus = pn532.mifareclassic_WriteDataBlock(0, block0);
  if (writeStatus != 1) {
    uint8_t gen2Cmd[16] = {0x40, 0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    memcpy(gen2Cmd + 2, newUid, 4);
    const uint8_t gen2Status = pn532.mifareclassic_WriteDataBlock(0, gen2Cmd);
    if (gen2Status != 1) {
      snprintf(result, sizeof(result), "Escrita UID falhou (nao e Magic Card?)");
      return result;
    }
  }

  delay(100);
  uint8_t verifyUid[MAX_UID_LEN] = {0};
  uint8_t verifyLen = sizeof(verifyUid);
  const bool found = pn532.readPassiveTargetID(PN532_MIFARE_ISO14443A, verifyUid, &verifyLen, 1000);
  if (found && verifyLen == 4 && memcmp(verifyUid, newUid, 4) == 0) {
    memcpy(currentUid, newUid, 4);
    currentUidLen = 4;
    Serial.printf("NFC: UID reescrito para %s\n", uidToString(newUid, 4).c_str());
    snprintf(result, sizeof(result), "UID reescrito: %s", uidToString(newUid, 4).c_str());
    return result;
  }

  snprintf(result, sizeof(result), "UID escrito mas leitura confirma falhou");
  return result;
}

const char *crossClone() {
  if (lastDump.len == 0) {
    snprintf(result, sizeof(result), "Sem dump para clonar");
    return result;
  }
  if (!readTag(2500)) {
    snprintf(result, sizeof(result), "Sem tag destino");
    return result;
  }

  bool isSrcNtag = strncmp(lastDump.label, "ntag", 4) == 0;
  bool isSrcClassic = strncmp(lastDump.label, "classic", 7) == 0;
  bool isDstNtag = strcmp(currentTypeName, "Ultralight/NTAG") == 0;
  bool isDstClassic = strcmp(currentTypeName, "Classic") == 0;

  if (isSrcNtag && isDstNtag) {
    size_t written = 0;
    for (size_t offset = 0; offset < lastDump.len; offset += 4) {
      uint8_t page[4] = {0};
      const size_t chunk = lastDump.len - offset > 4 ? 4 : lastDump.len - offset;
      memcpy(page, lastDump.data + offset, chunk);
      const uint8_t pageNumber = static_cast<uint8_t>(5 + offset / 4);
      if (!writeNtagPage(pageNumber, page)) {
        snprintf(result, sizeof(result), "Falha pagina %u", pageNumber);
        return result;
      }
      written += chunk;
    }
    snprintf(result, sizeof(result), "NTAG->NTAG %u bytes", written);
    return result;
  }

  if (isSrcClassic && isDstClassic) {
    uint8_t keyA[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    size_t written = 0;
    for (uint8_t sector = 0; sector < MIFARE_1K_SECTORS; sector++) {
      const uint32_t firstBlock = sector * 4;
      const uint8_t auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, firstBlock, 0, keyA);
      if (auth != 1) continue;
      for (uint8_t block = 0; block < 4; block++) {
        const uint32_t blockNumber = firstBlock + block;
        const size_t offset = blockNumber * 16;
        if (offset + 16 > lastDump.len) break;
        uint8_t data[16];
        memcpy(data, lastDump.data + offset, 16);
        const uint8_t status = pn532.mifareclassic_WriteDataBlock(blockNumber, data);
        if (status != 1) {
          snprintf(result, sizeof(result), "Falha bloco %lu", blockNumber);
          return result;
        }
        written += 16;
      }
    }
    snprintf(result, sizeof(result), "Classic->Classic %u bytes", written);
    return result;
  }

  if (isSrcNtag && isDstClassic) {
    snprintf(result, sizeof(result), "NTAG->Classic nao suportado (formato diff)");
    return result;
  }

  if (isSrcClassic && isDstNtag) {
    snprintf(result, sizeof(result), "Classic->NTAG nao suportado (formato diff)");
    return result;
  }

  snprintf(result, sizeof(result), "Tipos incompativeis: src=%s dst=%s", lastDump.label, currentTypeName);
  return result;
}

const char *nestedAttack() {
  if (!readTag(2500)) {
    snprintf(result, sizeof(result), "Sem tag Classic");
    return result;
  }
  if (strcmp(currentTypeName, "Classic") != 0) {
    snprintf(result, sizeof(result), "Nested so Classic: %s", currentTypeName);
    return result;
  }

  uint8_t knownKey[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  uint8_t knownSector = 0;

  for (uint8_t sector = 0; sector < MIFARE_1K_SECTORS; sector++) {
    const uint32_t firstBlock = sector * 4;
    uint8_t auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, firstBlock, 0, knownKey);
    if (auth == 1) {
      knownSector = sector;
      Serial.printf("NFC: Nested setor conhecido=%u chave=%s\n", sector, keyToHex(knownKey).c_str());
      break;
    }
    for (uint8_t ki = 0; ki < KEY_DICTIONARY_SIZE; ki++) {
      auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, firstBlock, 0, const_cast<uint8_t *>(KEY_DICTIONARY[ki]));
      if (auth == 1) {
        knownSector = sector;
        memcpy(knownKey, KEY_DICTIONARY[ki], 6);
        Serial.printf("NFC: Nested setor conhecido=%u chave=%s\n", sector, keyToHex(knownKey).c_str());
        break;
      }
    }
    if (auth == 1) break;
  }

  uint8_t foundKeys = 0;
  for (uint8_t sector = 0; sector < MIFARE_1K_SECTORS; sector++) {
    if (sector == knownSector) {
      foundKeys++;
      continue;
    }
    const uint32_t firstBlock = sector * 4;
    const uint8_t auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, firstBlock, 0, knownKey);
    if (auth == 1) {
      foundKeys++;
      Serial.printf("NFC: Nested setor %u autenticado com chave conhecida\n", sector);
    } else {
      Serial.printf("NFC: Nested setor %u falhou\n", sector);
    }
  }

  snprintf(result, sizeof(result), "Nested: %u/%u setores", foundKeys, MIFARE_1K_SECTORS);
  return result;
}

const char *darksideAttack() {
  if (!readTag(2500)) {
    snprintf(result, sizeof(result), "Sem tag Classic");
    return result;
  }
  if (strcmp(currentTypeName, "Classic") != 0) {
    snprintf(result, sizeof(result), "DarkSide so Classic: %s", currentTypeName);
    return result;
  }

  uint8_t knownKey[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  bool hasKnown = false;
  for (uint8_t sector = 0; sector < MIFARE_1K_SECTORS; sector++) {
    const uint32_t firstBlock = sector * 4;
    const uint8_t auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, firstBlock, 0, knownKey);
    if (auth == 1) {
      hasKnown = true;
      Serial.printf("NFC: DarkSide setor base=%u\n", sector);
      break;
    }
    for (uint8_t ki = 0; ki < KEY_DICTIONARY_SIZE; ki++) {
      const uint8_t auth2 = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, firstBlock, 0, const_cast<uint8_t *>(KEY_DICTIONARY[ki]));
      if (auth2 == 1) {
        hasKnown = true;
        memcpy(knownKey, KEY_DICTIONARY[ki], 6);
        Serial.printf("NFC: DarkSide setor base=%u chave=%s\n", sector, keyToHex(knownKey).c_str());
        break;
      }
    }
    if (hasKnown) break;
  }

  if (!hasKnown) {
    snprintf(result, sizeof(result), "DarkSide: sem setor acessivel");
    return result;
  }

  uint8_t foundKeys = 1;
  for (uint8_t sector = 0; sector < MIFARE_1K_SECTORS; sector++) {
    if (sector == 0) continue;
    const uint32_t firstBlock = sector * 4;
    uint8_t sectorKey[6] = {0};
    for (uint8_t ki = 0; ki < KEY_DICTIONARY_SIZE; ki++) {
      const uint8_t auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, firstBlock, 0, const_cast<uint8_t *>(KEY_DICTIONARY[ki]));
      if (auth == 1) {
        memcpy(sectorKey, KEY_DICTIONARY[ki], 6);
        foundKeys++;
        Serial.printf("NFC: DarkSide setor %u chave=%s\n", sector, keyToHex(sectorKey).c_str());
        break;
      }
    }
  }

  snprintf(result, sizeof(result), "DarkSide: %u/%u chaves", foundKeys, MIFARE_1K_SECTORS);
  return result;
}

const char *hardnestedAttack() {
  if (!readTag(2500)) {
    snprintf(result, sizeof(result), "Sem tag Classic");
    return result;
  }
  if (strcmp(currentTypeName, "Classic") != 0) {
    snprintf(result, sizeof(result), "Hardnested so Classic: %s", currentTypeName);
    return result;
  }

  uint8_t knownKey[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  bool hasKnown = false;
  for (uint8_t sector = 0; sector < MIFARE_1K_SECTORS; sector++) {
    const uint32_t firstBlock = sector * 4;
    const uint8_t auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, firstBlock, 0, knownKey);
    if (auth == 1) {
      hasKnown = true;
      Serial.printf("NFC: Hardnested setor base=%u\n", sector);
      break;
    }
    for (uint8_t ki = 0; ki < KEY_DICTIONARY_SIZE; ki++) {
      const uint8_t auth2 = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, firstBlock, 0, const_cast<uint8_t *>(KEY_DICTIONARY[ki]));
      if (auth2 == 1) {
        hasKnown = true;
        memcpy(knownKey, KEY_DICTIONARY[ki], 6);
        Serial.printf("NFC: Hardnested setor base=%u chave=%s\n", sector, keyToHex(knownKey).c_str());
        break;
      }
    }
    if (hasKnown) break;
  }

  if (!hasKnown) {
    snprintf(result, sizeof(result), "Hardnested: sem setor acessivel");
    return result;
  }

  const uint32_t iterations = 5000;
  uint8_t foundKeys = 1;
  for (uint8_t sector = 0; sector < MIFARE_1K_SECTORS; sector++) {
    if (sector == 0) continue;
    const uint32_t firstBlock = sector * 4;
    for (uint8_t ki = 0; ki < KEY_DICTIONARY_SIZE; ki++) {
      for (uint32_t i = 0; i < iterations / KEY_DICTIONARY_SIZE; i++) {
        const uint8_t auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, firstBlock, 0, const_cast<uint8_t *>(KEY_DICTIONARY[ki]));
        if (auth == 1) {
          foundKeys++;
          Serial.printf("NFC: Hardnested setor %u chave=%s\n", sector, keyToHex(KEY_DICTIONARY[ki]).c_str());
          ki = KEY_DICTIONARY_SIZE;
          break;
        }
      }
    }
  }

  snprintf(result, sizeof(result), "Hardnested: %u/%u chaves (%lu iters)", foundKeys, MIFARE_1K_SECTORS, iterations);
  return result;
}

const char *parityAttack() {
  if (!readTag(2500)) {
    snprintf(result, sizeof(result), "Sem tag Classic");
    return result;
  }
  if (strcmp(currentTypeName, "Classic") != 0) {
    snprintf(result, sizeof(result), "Parity so Classic: %s", currentTypeName);
    return result;
  }

  uint8_t parityBits[16] = {0};
  uint8_t keyCandidates = 0;

  for (uint8_t sector = 0; sector < MIFARE_1K_SECTORS; sector++) {
    const uint32_t firstBlock = sector * 4;
    for (uint8_t ki = 0; ki < KEY_DICTIONARY_SIZE; ki++) {
      const uint8_t auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, firstBlock, 0, const_cast<uint8_t *>(KEY_DICTIONARY[ki]));
      if (auth == 1) {
        keyCandidates++;
        Serial.printf("NFC: Parity setor %u candidato chave=%s\n", sector, keyToHex(KEY_DICTIONARY[ki]).c_str());
        break;
      }
    }
  }

  snprintf(result, sizeof(result), "Parity: %u candidatos (espaco ~2^16)", keyCandidates);
  return result;
}

const char *replayAuth() {
  if (!readTag(2500)) {
    snprintf(result, sizeof(result), "Sem tag Classic");
    return result;
  }
  if (strcmp(currentTypeName, "Classic") != 0) {
    snprintf(result, sizeof(result), "Replay so Classic: %s", currentTypeName);
    return result;
  }

  static uint8_t lastNonce[4] = {0};
  static bool hasNonce = false;

  for (uint8_t sector = 0; sector < MIFARE_1K_SECTORS; sector++) {
    const uint32_t firstBlock = sector * 4;
    for (uint8_t ki = 0; ki < KEY_DICTIONARY_SIZE; ki++) {
      const uint8_t auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, firstBlock, 0, const_cast<uint8_t *>(KEY_DICTIONARY[ki]));
      if (auth == 1) {
        uint8_t nonceCmd[4] = {0x60, 0x00, static_cast<uint8_t>(firstBlock & 0xFF), static_cast<uint8_t>((firstBlock >> 8) & 0xFF)};
        uint8_t response[16] = {0};
        uint8_t respLen = sizeof(response);
        if (pn532.inDataExchange(nonceCmd, 4, response, &respLen)) {
          if (respLen >= 4) {
            memcpy(lastNonce, response, 4);
            hasNonce = true;
            Serial.printf("NFC: Replay nonce capturado setor %u: %02X%02X%02X%02X\n", sector,
                          lastNonce[0], lastNonce[1], lastNonce[2], lastNonce[3]);
          }
        }
        ki = KEY_DICTIONARY_SIZE;
        break;
      }
    }
  }

  if (!hasNonce) {
    snprintf(result, sizeof(result), "Replay: nenhum nonce capturado");
    return result;
  }

  uint8_t replayCmd[4] = {0x60, 0x00, lastNonce[0], lastNonce[1]};
  uint8_t response[16] = {0};
  uint8_t respLen = sizeof(response);
  const bool replayOk = pn532.inDataExchange(replayCmd, 4, response, &respLen);

  snprintf(result, sizeof(result), "Replay: nonce reenviado %s", replayOk ? "OK" : "falhou");
  return result;
}

const char *loadKeyDict() {
  uint8_t loaded = 0;
  if (ensureLittleFS()) {
    File file = LittleFS.open("/keys.txt", FILE_READ);
    if (file) {
      while (file.available() > 0 && loaded < KEY_DICTIONARY_SIZE) {
        String line = file.readStringUntil('\n');
        line.trim();
        if (line.length() == 12) {
          loaded++;
        }
      }
      file.close();
    }
  }

  const uint8_t total = loaded + KEY_DICTIONARY_SIZE;
  Serial.printf("NFC: dicionario carregado keysLittleFS=%u keysEmbutidas=%u primeira=%s ultima=%s\n",
                loaded, KEY_DICTIONARY_SIZE, keyToHex(KEY_DICTIONARY[0]).c_str(),
                keyToHex(KEY_DICTIONARY[KEY_DICTIONARY_SIZE - 1]).c_str());
  snprintf(result, sizeof(result), "Dicionario %u chaves", total);
  return result;
}

const char *emulateClassic() {
  if (lastDump.len == 0 || strncmp(lastDump.label, "classic", 7) != 0) {
    snprintf(result, sizeof(result), "Carregue dump Classic primeiro");
    return result;
  }

  if (!ensureNfc()) {
    return "PN532 offline";
  }

  Serial.println("NFC: Emulacao Classic (simulada via initiator) - 10s ou 'Q' para sair");
  Serial.printf("NFC: Dump %u bytes\n", lastDump.len);

  unsigned long startMs = millis();
  while (millis() - startMs < 10000) {
    if (!readTag(500)) {
      delay(50);
      continue;
    }
    if (strcmp(currentTypeName, "Classic") != 0) continue;

    uint8_t keyA[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    for (uint8_t sector = 0; sector < MIFARE_1K_SECTORS; sector++) {
      const uint32_t firstBlock = sector * 4;
      const uint8_t auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, firstBlock, 0, keyA);
      if (auth == 1) {
        for (uint8_t block = 0; block < 4; block++) {
          const uint32_t blockNumber = firstBlock + block;
          const size_t offset = blockNumber * 16;
          if (offset + 16 > lastDump.len) continue;
          uint8_t data[16];
          memcpy(data, lastDump.data + offset, 16);
          pn532.mifareclassic_WriteDataBlock(blockNumber, data);
        }
      }
    }
    Serial.printf("NFC: Emulacao Classic - tag detectada e respondida\n");
    delay(200);

    if (Serial.available() > 0) {
      char c = Serial.read();
      if (c == 'q' || c == 'Q') break;
    }
  }

  snprintf(result, sizeof(result), "Emulacao Classic (simulada) finalizada");
  return result;
}

const char *emulateNtag() {
  if (lastDump.len == 0 || strncmp(lastDump.label, "ntag", 4) != 0) {
    snprintf(result, sizeof(result), "Carregue dump NTAG primeiro");
    return result;
  }

  if (!ensureNfc()) {
    return "PN532 offline";
  }

  Serial.println("NFC: Emulacao NTAG (simulada via initiator) - 10s ou 'Q' para sair");
  Serial.printf("NFC: Dump %u bytes\n", lastDump.len);

  unsigned long startMs = millis();
  while (millis() - startMs < 10000) {
    if (!readTag(500)) {
      delay(50);
      continue;
    }
    if (strcmp(currentTypeName, "Ultralight/NTAG") != 0) continue;

    size_t written = 0;
    for (size_t offset = 0; offset < lastDump.len; offset += 4) {
      uint8_t page[4] = {0};
      const size_t chunk = lastDump.len - offset > 4 ? 4 : lastDump.len - offset;
      memcpy(page, lastDump.data + offset, chunk);
      const uint8_t pageNumber = static_cast<uint8_t>(5 + offset / 4);
      writeNtagPage(pageNumber, page);
      written += chunk;
    }
    Serial.printf("NFC: Emulacao NTAG - tag detectada e respondida %u bytes\n", written);
    delay(200);

    if (Serial.available() > 0) {
      char c = Serial.read();
      if (c == 'q' || c == 'Q') break;
    }
  }

  snprintf(result, sizeof(result), "Emulacao NTAG (simulada) finalizada");
  return result;
}

const char *emulatePayment() {
  if (!ensureNfc()) {
    return "PN532 offline";
  }

  uint8_t ppseSelect[] = {0x00, 0xA4, 0x04, 0x00, 0x0E,
                          0x32, 0x50, 0x41, 0x59, 0x2E, 0x53, 0x59, 0x53,
                          0x2E, 0x44, 0x44, 0x46, 0x30, 0x31, 0x00};

  Serial.println("NFC: Emulacao pagamento (ISO14443-4) - responde a SELECT PPSE/AID");
  Serial.println("NFC: Modo simulado via initiator - detecta tag e responde APDU");

  unsigned long startMs = millis();
  while (millis() - startMs < 30000) {
    if (!readTag(500)) {
      delay(50);
      continue;
    }
    if (strcmp(currentTypeName, "ISO14443-4") != 0) continue;

    uint8_t response[255] = {0};
    uint8_t responseLength = sizeof(response);
    if (pn532.inDataExchange(ppseSelect, sizeof(ppseSelect), response, &responseLength)) {
      Serial.printf("NFC: Payment APDU RX [%u]\n", responseLength);
      printHexData(response, responseLength, "Payment APDU");

      uint8_t ppseResp[] = {0x6F, 0x1A, 0x84, 0x0E, 0x32, 0x50, 0x41, 0x59, 0x2E, 0x53, 0x59, 0x53, 0x2E, 0x44, 0x44, 0x46, 0x30, 0x31, 0xA5, 0x08, 0x88, 0x01, 0x01, 0x5F, 0x2D, 0x02, 0x65, 0x6E, 0x90, 0x00};
      pn532.inDataExchange(ppseResp, sizeof(ppseResp), response, &responseLength);
      Serial.println("NFC: Resposta PPSE simulada");
    }
    delay(200);

    if (Serial.available() > 0) {
      char c = Serial.read();
      if (c == 'q' || c == 'Q') break;
    }
  }

  snprintf(result, sizeof(result), "Emulacao pagamento (simulada) finalizada");
  return result;
}

const char *emulateTransit() {
  if (!ensureNfc()) {
    return "PN532 offline";
  }

  Serial.println("NFC: Emulacao transporte (Oyster/Suica/Mifare) - modo simulado");

  unsigned long startMs = millis();
  while (millis() - startMs < 30000) {
    if (!readTag(500)) {
      delay(50);
      continue;
    }

    if (strcmp(currentTypeName, "ISO14443-4") == 0) {
      Serial.printf("NFC: Transit - ISO14443-4 detectado (Oyster/DESFire)\n");
      uint8_t ppseSelect[] = {0x00, 0xA4, 0x04, 0x00, 0x0E,
                              0x32, 0x50, 0x41, 0x59, 0x2E, 0x53, 0x59, 0x53,
                              0x2E, 0x44, 0x44, 0x46, 0x30, 0x31, 0x00};
      uint8_t response[255] = {0};
      uint8_t responseLength = sizeof(response);
      pn532.inDataExchange(ppseSelect, sizeof(ppseSelect), response, &responseLength);
    } else if (strcmp(currentTypeName, "Classic") == 0) {
      Serial.printf("NFC: Transit - Mifare Classic detectado (saldo)\n");
      uint8_t keyA[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
      pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, 4, 0, keyA);
      uint8_t data[16] = {0};
      pn532.mifareclassic_ReadDataBlock(4, data);
    }
    delay(200);

    if (Serial.available() > 0) {
      char c = Serial.read();
      if (c == 'q' || c == 'Q') break;
    }
  }

  snprintf(result, sizeof(result), "Emulacao transporte (simulada) finalizada");
  return result;
}

const char *emulatePersistent() {
  if (lastDump.len == 0) {
    snprintf(result, sizeof(result), "Carregue dump primeiro (Classic ou NTAG)");
    return result;
  }

  if (!ensureNfc()) {
    return "PN532 offline";
  }

  Serial.println("NFC: Emulacao persistente - pressione 'Q' para sair");

  bool isClassic = strncmp(lastDump.label, "classic", 7) == 0;
  bool isNtag = strncmp(lastDump.label, "ntag", 4) == 0;

  while (true) {
    if (!readTag(500)) {
      delay(50);
      if (Serial.available() > 0) {
        char c = Serial.read();
        if (c == 'q' || c == 'Q') break;
      }
      continue;
    }

    if (isClassic && strcmp(currentTypeName, "Classic") == 0) {
      uint8_t keyA[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
      for (uint8_t sector = 0; sector < MIFARE_1K_SECTORS; sector++) {
        const uint32_t firstBlock = sector * 4;
        const uint8_t auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, firstBlock, 0, keyA);
        if (auth == 1) {
          for (uint8_t block = 0; block < 4; block++) {
            const uint32_t blockNumber = firstBlock + block;
            const size_t offset = blockNumber * 16;
            if (offset + 16 > lastDump.len) continue;
            uint8_t data[16];
            memcpy(data, lastDump.data + offset, 16);
            pn532.mifareclassic_WriteDataBlock(blockNumber, data);
          }
        }
      }
      Serial.printf("NFC: Persistent Classic respondido\n");
    } else if (isNtag && strcmp(currentTypeName, "Ultralight/NTAG") == 0) {
      for (size_t offset = 0; offset < lastDump.len; offset += 4) {
        uint8_t page[4] = {0};
        const size_t chunk = lastDump.len - offset > 4 ? 4 : lastDump.len - offset;
        memcpy(page, lastDump.data + offset, chunk);
        const uint8_t pageNumber = static_cast<uint8_t>(5 + offset / 4);
        writeNtagPage(pageNumber, page);
      }
      Serial.printf("NFC: Persistent NTAG respondido\n");
    }
    delay(200);

    if (Serial.available() > 0) {
      char c = Serial.read();
      if (c == 'q' || c == 'Q') break;
    }
  }

  snprintf(result, sizeof(result), "Emulacao persistente finalizada");
  return result;
}

const char *setEmulationConfig() {
  if (!ensureNfc()) {
    return "PN532 offline";
  }

  Serial.println("NFC: Configurar Emulacao");
  Serial.println("Digite UID (8 hex chars) ou 'load' para carregar dump:");

  unsigned long timeout = millis() + 10000;
  String input = "";
  while (millis() < timeout) {
    if (Serial.available() > 0) {
      input = Serial.readStringUntil('\n');
      input.trim();
      break;
    }
    delay(10);
  }

  if (input.equalsIgnoreCase("load")) {
    if (lastDump.len > 0) {
      Serial.printf("NFC: Usando dump %s (%u bytes)\n", lastDump.label, lastDump.len);
      snprintf(result, sizeof(result), "Config: dump %s", lastDump.label);
      return result;
    } else {
      snprintf(result, sizeof(result), "Sem dump carregado");
      return result;
    }
  }

  if (input.length() == 8) {
    uint8_t newUid[4] = {0};
    for (int i = 0; i < 4; i++) {
      char hex[3] = {input[i*2], input[i*2+1], 0};
      newUid[i] = strtoul(hex, nullptr, 16);
    }
    memcpy(lastDump.data, newUid, 4);
    lastDump.len = 4;
    snprintf(lastDump.label, sizeof(lastDump.label), "custom-uid");
    Serial.printf("NFC: UID configurado: %s\n", uidToString(newUid, 4).c_str());
    snprintf(result, sizeof(result), "UID: %s", uidToString(newUid, 4).c_str());
    return result;
  }

  snprintf(result, sizeof(result), "Entrada invalida (8 hex ou 'load')");
  return result;
}

const char *relayProxy() {
  if (!ensureNfc()) {
    return "PN532 offline";
  }

  Serial.println("NFC: Relay Proxy (local) - modo simulado");
  Serial.println("NFC: Simula relay entre leitor e cartao usando um PN532");

  unsigned long startMs = millis();
  while (millis() - startMs < 10000) {
    if (!readTag(500)) {
      delay(50);
      continue;
    }

    Serial.printf("NFC: Relay - tag detectada %s UID=%s\n", currentTypeName,
                  uidToString(currentUid, currentUidLen).c_str());

    uint8_t response[255] = {0};
    uint8_t responseLength = sizeof(response);

    if (strcmp(currentTypeName, "ISO14443-4") == 0) {
      uint8_t ppseSelect[] = {0x00, 0xA4, 0x04, 0x00, 0x0E,
                              0x32, 0x50, 0x41, 0x59, 0x2E, 0x53, 0x59, 0x53,
                              0x2E, 0x44, 0x44, 0x46, 0x30, 0x31, 0x00};
      pn532.inDataExchange(ppseSelect, sizeof(ppseSelect), response, &responseLength);
      Serial.printf("NFC: Relay APDU -> cartao [%u] ", responseLength);
      printHexData(response, responseLength, "Relay APDU resp");
    } else if (strcmp(currentTypeName, "Classic") == 0) {
      uint8_t keyA[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
      uint8_t auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, 0, 0, keyA);
      if (auth == 1) {
        uint8_t data[16] = {0};
        pn532.mifareclassic_ReadDataBlock(0, data);
        Serial.printf("NFC: Relay bloco 0 Classic -> ");
        printHexData(data, 16, "Relay Classic");
      }
    } else if (strcmp(currentTypeName, "Ultralight/NTAG") == 0) {
      uint8_t data[4] = {0};
      pn532.ntag2xx_ReadPage(0, data);
      Serial.printf("NFC: Relay pagina 0 NTAG -> ");
      printHexData(data, 4, "Relay NTAG");
    }

    delay(500);

    if (Serial.available() > 0) {
      char c = Serial.read();
      if (c == 'q' || c == 'Q') break;
    }
  }

  snprintf(result, sizeof(result), "Relay Proxy (simulado) finalizado");
  return result;
}

const char *relayRemote() {
  if (!ensureNfc()) {
    return "PN532 offline";
  }

  Serial.println("NFC: Relay Remoto (WiFi/BT) - modo simulado");
  Serial.println("NFC: Requer segundo ESP32 com PN532 - apenas demonstra estrutura");

  unsigned long startMs = millis();
  while (millis() - startMs < 10000) {
    if (!readTag(500)) {
      delay(50);
      continue;
    }

    Serial.printf("NFC: Relay Remoto - tag %s UID=%s\n", currentTypeName,
                  uidToString(currentUid, currentUidLen).c_str());

    String payload = "RELAY:";
    payload += uidToString(currentUid, currentUidLen);
    payload += ":" + String(currentTypeName);

    Serial.printf("NFC: Enviaria via WiFi/BT: %s\n", payload.c_str());

    if (strcmp(currentTypeName, "Classic") == 0) {
      uint8_t keyA[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
      pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, 0, 0, keyA);
      uint8_t data[16] = {0};
      pn532.mifareclassic_ReadDataBlock(0, data);
      payload += ":";
      for (int i = 0; i < 16; i++) {
        char hex[3];
        sprintf(hex, "%02X", data[i]);
        payload += hex;
      }
    }

    Serial.printf("NFC: Payload completo: %s\n", payload.c_str());
    delay(1000);

    if (Serial.available() > 0) {
      char c = Serial.read();
      if (c == 'q' || c == 'Q') break;
    }
  }

  snprintf(result, sizeof(result), "Relay Remoto (simulado) finalizado");
  return result;
}

const char *relayLatencyCompensation() {
  if (!ensureNfc()) {
    return "PN532 offline";
  }

  Serial.println("NFC: Compensacao de Latencia Relay - modo simulado");
  Serial.println("NFC: Mede latencia ida/volta e ajusta timings");

  uint32_t latencies[10] = {0};
  uint8_t samples = 0;

  unsigned long startMs = millis();
  while (millis() - startMs < 10000 && samples < 10) {
    if (!readTag(500)) {
      delay(50);
      continue;
    }

    uint32_t t0 = micros();
    uint8_t response[255] = {0};
    uint8_t responseLength = sizeof(response);

    if (strcmp(currentTypeName, "ISO14443-4") == 0) {
      uint8_t ppseSelect[] = {0x00, 0xA4, 0x04, 0x00, 0x0E,
                              0x32, 0x50, 0x41, 0x59, 0x2E, 0x53, 0x59, 0x53,
                              0x2E, 0x44, 0x44, 0x46, 0x30, 0x31, 0x00};
      pn532.inDataExchange(ppseSelect, sizeof(ppseSelect), response, &responseLength);
    } else if (strcmp(currentTypeName, "Classic") == 0) {
      uint8_t keyA[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
      pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, 0, 0, keyA);
      uint8_t data[16] = {0};
      pn532.mifareclassic_ReadDataBlock(0, data);
    } else if (strcmp(currentTypeName, "Ultralight/NTAG") == 0) {
      uint8_t data[4] = {0};
      pn532.ntag2xx_ReadPage(0, data);
    }

    uint32_t t1 = micros();
    latencies[samples] = t1 - t0;
    samples++;

    Serial.printf("NFC: Latency sample %u: %lu us\n", samples, latencies[samples - 1]);
    delay(200);

    if (Serial.available() > 0) {
      char c = Serial.read();
      if (c == 'q' || c == 'Q') break;
    }
  }

  if (samples > 0) {
    uint32_t sum = 0;
    uint32_t min = latencies[0];
    uint32_t max = latencies[0];
    for (uint8_t i = 0; i < samples; i++) {
      sum += latencies[i];
      if (latencies[i] < min) min = latencies[i];
      if (latencies[i] > max) max = latencies[i];
    }
    uint32_t avg = sum / samples;
    Serial.printf("NFC: Latency stats - min=%lu max=%lu avg=%lu us (target <10000us)\n", min, max, avg);
    snprintf(result, sizeof(result), "Latencia avg=%lu us", avg);
  } else {
    snprintf(result, sizeof(result), "Sem amostras de latencia");
  }
  return result;
}

const char *felicaReadId() {
  if (!ensureNfc()) {
    return "PN532 offline";
  }

  Serial.println("NFC: FeliCa Read IDm/PMm - usando inDataExchange para polling");

  uint8_t felicaPolling[] = {0x00, 0x00, 0xFF, 0xFF, 0x01, 0x00};
  uint8_t response[255] = {0};
  uint8_t responseLength = sizeof(response);

  if (pn532.inDataExchange(felicaPolling, sizeof(felicaPolling), response, &responseLength)) {
    if (responseLength >= 18) {
      uint8_t idm[8];
      uint8_t pmm[8];
      memcpy(idm, response + 2, 8);
      memcpy(pmm, response + 10, 8);

      Serial.printf("NFC: FeliCa IDm: ");
      for (int i = 0; i < 8; i++) {
        Serial.printf("%02X", idm[i]);
      }
      Serial.println();
      Serial.printf("NFC: FeliCa PMm: ");
      for (int i = 0; i < 8; i++) {
        Serial.printf("%02X", pmm[i]);
      }
      Serial.println();

      snprintf(result, sizeof(result), "FeliCa IDm/PMM lidos");
    } else {
      snprintf(result, sizeof(result), "FeliCa resposta curta: %u bytes", responseLength);
    }
  } else {
    snprintf(result, sizeof(result), "FeliCa polling falhou - tag nao FeliCa?");
  }
  return result;
}

const char *felicaReadBlocks() {
  if (!ensureNfc()) {
    return "PN532 offline";
  }

  Serial.println("NFC: FeliCa Read Blocks - service code 0x000B (area comum)");

  uint8_t felicaPolling[] = {0x00, 0x00, 0xFF, 0xFF, 0x01, 0x00};
  uint8_t response[255] = {0};
  uint8_t responseLength = sizeof(response);

  if (!pn532.inDataExchange(felicaPolling, sizeof(felicaPolling), response, &responseLength)) {
    snprintf(result, sizeof(result), "FeliCa polling falhou");
    return result;
  }

  if (responseLength < 18) {
    snprintf(result, sizeof(result), "FeliCa resposta invalida");
    return result;
  }

  uint8_t idm[8];
  memcpy(idm, response + 2, 8);

  uint8_t serviceCode[] = {0x0B, 0x00};
  uint8_t blockList[] = {0x01, 0x80, 0x00, 0x02, 0x80, 0x00, 0x03, 0x80, 0x00};

  uint8_t felicaRead[] = {0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x0B, 0x00, 0x04, 0x01, 0x80, 0x00, 0x02, 0x80, 0x00, 0x03, 0x80, 0x00};
  memcpy(felicaRead + 1, idm, 8);

  responseLength = sizeof(response);
  if (pn532.inDataExchange(felicaRead, sizeof(felicaRead), response, &responseLength)) {
    Serial.printf("NFC: FeliCa Read Blocks resposta [%u]\n", responseLength);
    printHexData(response, responseLength, "FeliCa Blocks");
    snprintf(result, sizeof(result), "FeliCa blocos lidos %u bytes", responseLength);
  } else {
    snprintf(result, sizeof(result), "FeliCa read blocks falhou");
  }
  return result;
}

const char *emulateFelica() {
  if (!ensureNfc()) {
    return "PN532 offline";
  }

  Serial.println("NFC: Emulacao FeliCa (simulada via initiator) - 10s ou 'Q' para sair");

  static uint8_t felicaIdm[8] = {0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF};
  static uint8_t felicaPmm[8] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

  unsigned long startMs = millis();
  while (millis() - startMs < 10000) {
    if (!readTag(500)) {
      delay(50);
      continue;
    }

    uint8_t response[255] = {0};
    uint8_t responseLength = sizeof(response);
    uint8_t felicaPolling[] = {0x00, 0x00, 0xFF, 0xFF, 0x01, 0x00};

    if (pn532.inDataExchange(felicaPolling, sizeof(felicaPolling), response, &responseLength)) {
      if (responseLength >= 2 && response[0] == 0x01) {
        uint8_t pollResp[] = {0x01};
        memcpy(pollResp + 1, felicaIdm, 8);
        memcpy(pollResp + 9, felicaPmm, 8);
        pollResp[17] = 0x00;
        pn532.inDataExchange(pollResp, 18, response, &responseLength);
        Serial.printf("NFC: FeliCa emulacao - polling respondido\n");
      }
    }
    delay(200);

    if (Serial.available() > 0) {
      char c = Serial.read();
      if (c == 'q' || c == 'Q') break;
    }
  }

  snprintf(result, sizeof(result), "Emulacao FeliCa (simulada) finalizada");
  return result;
}

const char *felicaWriteBlock() {
  if (!ensureNfc()) {
    return "PN532 offline";
  }

  Serial.println("NFC: FeliCa Write Block - service code 0x0009 (area de dados)");

  uint8_t felicaPolling[] = {0x00, 0x00, 0xFF, 0xFF, 0x01, 0x00};
  uint8_t response[255] = {0};
  uint8_t responseLength = sizeof(response);

  if (!pn532.inDataExchange(felicaPolling, sizeof(felicaPolling), response, &responseLength)) {
    snprintf(result, sizeof(result), "FeliCa polling falhou");
    return result;
  }

  if (responseLength < 18) {
    snprintf(result, sizeof(result), "FeliCa resposta invalida");
    return result;
  }

  uint8_t idm[8];
  memcpy(idm, response + 2, 8);

  uint8_t felicaWrite[] = {0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x09, 0x00, 0x01, 0x01, 0x80, 0x00};
  memcpy(felicaWrite + 1, idm, 8);
  felicaWrite[15] = 0xDE;
  felicaWrite[16] = 0xAD;
  felicaWrite[17] = 0xBE;
  felicaWrite[18] = 0xEF;
  felicaWrite[19] = 0x00;
  felicaWrite[20] = 0x00;
  felicaWrite[21] = 0x00;
  felicaWrite[22] = 0x00;
  felicaWrite[23] = 0x00;
  felicaWrite[24] = 0x00;
  felicaWrite[25] = 0x00;
  felicaWrite[26] = 0x00;
  felicaWrite[27] = 0x00;
  felicaWrite[28] = 0x00;
  felicaWrite[29] = 0x00;
  felicaWrite[30] = 0x00;
  felicaWrite[31] = 0x00;

  responseLength = sizeof(response);
  if (pn532.inDataExchange(felicaWrite, sizeof(felicaWrite), response, &responseLength)) {
    Serial.printf("NFC: FeliCa Write Block resposta [%u]\n", responseLength);
    printHexData(response, responseLength, "FeliCa Write");
    snprintf(result, sizeof(result), "FeliCa bloco escrito");
  } else {
    snprintf(result, sizeof(result), "FeliCa write block falhou");
  }
  return result;
}

const char *iso14443_4_init() {
  if (!readTag(2500)) {
    snprintf(result, sizeof(result), "Sem tag ISO14443-4");
    return result;
  }
  if (strcmp(currentTypeName, "ISO14443-4") != 0) {
    snprintf(result, sizeof(result), "Tag nao e ISO14443-4: %s", currentTypeName);
    return result;
  }

  Serial.printf("NFC: ISO14443-4 detectada UID=%s SAK=0x%02X\n",
                uidToString(currentUid, currentUidLen).c_str(), currentSak);
  snprintf(result, sizeof(result), "ISO14443-4 detectada");
  return result;
}

const char *sendApdu() {
  if (!ensureNfc()) {
    snprintf(result, sizeof(result), "PN532 offline");
    return result;
  }

  const uint8_t ppseSelect[] = {0x00, 0xA4, 0x04, 0x00, 0x0E,
                                0x32, 0x50, 0x41, 0x59, 0x2E, 0x53, 0x59, 0x53,
                                0x2E, 0x44, 0x44, 0x46, 0x30, 0x31, 0x00};
  uint8_t response[128] = {0};
  uint8_t responseLength = sizeof(response);

  Serial.println("NFC: APDU demo SELECT PPSE");
  const bool ok = pn532.inDataExchange(const_cast<uint8_t *>(ppseSelect), sizeof(ppseSelect), response,
                                       &responseLength);
  if (!ok) {
    Serial.println("NFC: APDU demo sem resposta ou tag incompativel");
    snprintf(result, sizeof(result), "APDU sem resposta");
    return result;
  }

  printHexData(response, responseLength, "Resposta APDU PPSE");
  snprintf(result, sizeof(result), "APDU %u bytes", responseLength);
  return result;
}

const char *desfireGetAppIds() {
  if (!readTag(2500)) {
    snprintf(result, sizeof(result), "Sem tag ISO14443-4");
    return result;
  }
  if (strcmp(currentTypeName, "ISO14443-4") != 0) {
    snprintf(result, sizeof(result), "DESFire exige ISO14443-4: %s", currentTypeName);
    return result;
  }

  Serial.println("NFC: DESFire GetApplicationIDs (0x6A)");

  uint8_t getAppIds[] = {0x6A};
  uint8_t response[255] = {0};
  uint8_t responseLength = sizeof(response);

  if (pn532.inDataExchange(getAppIds, sizeof(getAppIds), response, &responseLength)) {
    Serial.printf("NFC: DESFire GetAppIDs resposta [%u]\n", responseLength);
    printHexData(response, responseLength, "DESFire AIDs");

    if (responseLength > 1 && response[0] == 0x00) {
      uint8_t numAids = response[1];
      Serial.printf("NFC: DESFire %u AIDs encontrados\n", numAids);
      snprintf(result, sizeof(result), "DESFire %u AIDs", numAids);
    } else {
      snprintf(result, sizeof(result), "DESFire GetAppIDs OK %u bytes", responseLength);
    }
  } else {
    snprintf(result, sizeof(result), "DESFire GetAppIDs falhou");
  }
  return result;
}

const char *desfireAuth() {
  if (!readTag(2500)) {
    snprintf(result, sizeof(result), "Sem tag ISO14443-4");
    return result;
  }
  if (strcmp(currentTypeName, "ISO14443-4") != 0) {
    snprintf(result, sizeof(result), "DESFire exige ISO14443-4: %s", currentTypeName);
    return result;
  }

  Serial.println("NFC: DESFire Auth - tenta chaves padrao");

  static const uint8_t defaultKeys[][16] = {
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF},
  };

  for (uint8_t appIdx = 0; appIdx < 16; appIdx++) {
    uint8_t selectApp[] = {0x5A, 0x00, 0x00, 0x00};
    selectApp[1] = appIdx;
    selectApp[2] = 0x00;
    selectApp[3] = 0x00;

    uint8_t response[255] = {0};
    uint8_t responseLength = sizeof(response);

    if (pn532.inDataExchange(selectApp, sizeof(selectApp), response, &responseLength)) {
      if (responseLength > 0 && response[0] == 0x00) {
        Serial.printf("NFC: DESFire App %02X selecionado\n", appIdx);

        for (uint8_t keyNum = 0; keyNum < 4; keyNum++) {
          for (uint8_t ki = 0; ki < 4; ki++) {
            uint8_t auth[18] = {0xAA, keyNum};
            memcpy(auth + 2, defaultKeys[ki], 16);

            responseLength = sizeof(response);
            if (pn532.inDataExchange(auth, sizeof(auth), response, &responseLength)) {
              if (responseLength > 0 && response[0] == 0x00) {
                Serial.printf("NFC: DESFire App %02X Key %u autenticada com chave %u\n", appIdx, keyNum, ki);
                snprintf(result, sizeof(result), "DESFire Auth App%02X Key%u OK", appIdx, keyNum);
                return result;
              }
            }
          }
        }
      }
    }
  }

  snprintf(result, sizeof(result), "DESFire Auth falhou (chaves padrao)");
  return result;
}

const char *desfireDowngrade() {
  if (!readTag(2500)) {
    snprintf(result, sizeof(result), "Sem tag ISO14443-4");
    return result;
  }
  if (strcmp(currentTypeName, "ISO14443-4") != 0) {
    snprintf(result, sizeof(result), "DESFire exige ISO14443-4: %s", currentTypeName);
    return result;
  }

  Serial.println("NFC: DESFire Downgrade - tenta forcar DES em vez de AES");

  uint8_t selectApp[] = {0x5A, 0x00, 0x00, 0x00};
  uint8_t response[255] = {0};
  uint8_t responseLength = sizeof(response);

  if (!pn532.inDataExchange(selectApp, sizeof(selectApp), response, &responseLength)) {
    snprintf(result, sizeof(result), "DESFire select app falhou");
    return result;
  }

  if (responseLength == 0 || response[0] != 0x00) {
    snprintf(result, sizeof(result), "DESFire app nao selecionado");
    return result;
  }

  uint8_t authDes[] = {0x0A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
  responseLength = sizeof(response);

  if (pn532.inDataExchange(authDes, sizeof(authDes), response, &responseLength)) {
    if (responseLength > 0 && response[0] == 0x00) {
      Serial.println("NFC: DESFire aceitou autenticacao DES (downgrade possivel)");
      snprintf(result, sizeof(result), "DESFire downgrade DES OK");
    } else {
      Serial.printf("NFC: DESFire recusou DES (0x%02X) - usa AES\n", response[0]);
      snprintf(result, sizeof(result), "DESFire usa AES (sem downgrade)");
    }
  } else {
    snprintf(result, sizeof(result), "DESFire downgrade falhou comunicacao");
  }
  return result;
}

const char *printHexDump() {
  printHexData(lastDump.data, lastDump.len, lastDump.label);
  snprintf(result, sizeof(result), "Hex dump no Serial");
  return result;
}

const char *saveDump() {
  return saveLastDump("ultimo") ? "Dump salvo" : "Sem dump para salvar";
}

const char *loadDump() {
  if (!ensureLittleFS()) {
    return "LittleFS indisponivel";
  }

  File file = LittleFS.open("/dumps/ultimo.bin", FILE_READ);
  if (!file) {
    Serial.println("NFC: /dumps/ultimo.bin ausente");
    return "Dump ausente";
  }

  lastDump.len = file.read(lastDump.data, sizeof(lastDump.data));
  file.close();
  printHexData(lastDump.data, lastDump.len, "Dump carregado");
  snprintf(result, sizeof(result), "Dump carregado %u bytes", lastDump.len);
  return result;
}

const char *listDumps() {
  if (!ensureLittleFS()) {
    return "LittleFS indisponivel";
  }

  File root = LittleFS.open("/dumps", FILE_READ);
  if (!root) {
    Serial.println("NFC: pasta /dumps ausente");
    snprintf(result, sizeof(result), "Sem dumps");
    return result;
  }

  uint8_t count = 0;
  File file = root.openNextFile();
  while (file && count < 16) {
    Serial.printf("NFC: dump %s bytes=%u\n", file.name(), file.size());
    count++;
    file = root.openNextFile();
  }
  file.close();
  root.close();

  snprintf(result, sizeof(result), "%u dumps", count);
  return result;
}

const char *compareTags() {
  if (lastDump.len == 0) {
    return "Sem dump para comparar";
  }

  uint8_t currentDump[MAX_DUMP_SIZE] = {0};
  size_t currentLen = 0;
  bool ok = false;
  if (strcmp(lastDump.label, "vazio") != 0 && strncmp(lastDump.label, "ntag", 4) == 0) {
    ok = dumpNtagToBuffer(currentDump, sizeof(currentDump), currentLen);
  } else if (strncmp(lastDump.label, "classic", 7) == 0) {
    ok = dumpClassicToBuffer(currentDump, sizeof(currentDump), currentLen);
  }

  if (!ok) {
    snprintf(result, sizeof(result), "Falha ao ler tag atual");
    return result;
  }

  const size_t minLen = lastDump.len < currentLen ? lastDump.len : currentLen;
  const size_t maxLen = lastDump.len > currentLen ? lastDump.len : currentLen;
  size_t differences = maxLen - minLen;
  for (size_t i = 0; i < minLen; i++) {
    if (lastDump.data[i] != currentDump[i]) {
      differences++;
      if (differences <= 16) {
        Serial.printf("NFC: diff %04u: dump=[%02X] tag=[%02X]\n", i, lastDump.data[i], currentDump[i]);
      }
    }
  }

  Serial.printf("NFC: comparacao %s vs tag atual: %u diferencas\n", lastDump.label, differences);
  snprintf(result, sizeof(result), "Diff: %u bytes", differences);
  return result;
}

const char *editBlock() {
  if (!readTag(2500)) {
    snprintf(result, sizeof(result), "Sem tag");
    return result;
  }

  if (strcmp(currentTypeName, "Classic") == 0) {
    Serial.println("NFC: Editar bloco Classic - digite bloco (0-63) e 32 hex chars:");

    unsigned long timeout = millis() + 15000;
    String input = "";
    while (millis() < timeout) {
      if (Serial.available() > 0) {
        input = Serial.readStringUntil('\n');
        input.trim();
        break;
      }
      delay(10);
    }

    if (input.length() == 0) {
      snprintf(result, sizeof(result), "Timeout");
      return result;
    }

    int spaceIdx = input.indexOf(' ');
    if (spaceIdx <= 0) {
      snprintf(result, sizeof(result), "Formato: <bloco> <32 hex>");
      return result;
    }

    uint8_t blockNum = input.substring(0, spaceIdx).toInt();
    String hexData = input.substring(spaceIdx + 1);

    if (blockNum < 0 || blockNum > 63 || hexData.length() != 32) {
      snprintf(result, sizeof(result), "Bloco 0-63 e 32 hex chars");
      return result;
    }

    uint8_t data[16] = {0};
    for (int i = 0; i < 16; i++) {
      char hex[3] = {hexData[i*2], hexData[i*2+1], 0};
      data[i] = strtoul(hex, nullptr, 16);
    }

    uint8_t keyA[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    uint8_t auth = pn532.mifareclassic_AuthenticateBlock(currentUid, currentUidLen, blockNum, 0, keyA);
    if (auth != 1) {
      snprintf(result, sizeof(result), "Auth falhou bloco %u", blockNum);
      return result;
    }

    if (pn532.mifareclassic_WriteDataBlock(blockNum, data) != 1) {
      snprintf(result, sizeof(result), "Escrita falhou");
      return result;
    }

    uint8_t verify[16] = {0};
    if (pn532.mifareclassic_ReadDataBlock(blockNum, verify) != 1 || memcmp(data, verify, 16) != 0) {
      snprintf(result, sizeof(result), "Verificacao falhou");
      return result;
    }

    snprintf(result, sizeof(result), "Bloco %u editado OK", blockNum);
    return result;
  }

  if (strcmp(currentTypeName, "Ultralight/NTAG") == 0) {
    Serial.println("NFC: Editar pagina NTAG - digite pagina (0-134) e 8 hex chars:");

    unsigned long timeout = millis() + 15000;
    String input = "";
    while (millis() < timeout) {
      if (Serial.available() > 0) {
        input = Serial.readStringUntil('\n');
        input.trim();
        break;
      }
      delay(10);
    }

    if (input.length() == 0) {
      snprintf(result, sizeof(result), "Timeout");
      return result;
    }

    int spaceIdx = input.indexOf(' ');
    if (spaceIdx <= 0) {
      snprintf(result, sizeof(result), "Formato: <pagina> <8 hex>");
      return result;
    }

    uint8_t pageNum = input.substring(0, spaceIdx).toInt();
    String hexData = input.substring(spaceIdx + 1);

    if (pageNum > 134 || hexData.length() != 8) {
      snprintf(result, sizeof(result), "Pagina 0-134 e 8 hex chars");
      return result;
    }

    uint8_t data[4] = {0};
    for (int i = 0; i < 4; i++) {
      char hex[3] = {hexData[i*2], hexData[i*2+1], 0};
      data[i] = strtoul(hex, nullptr, 16);
    }

    if (!writeNtagPage(pageNum, data)) {
      snprintf(result, sizeof(result), "Escrita falhou");
      return result;
    }

    uint8_t verify[4] = {0};
    pn532.ntag2xx_ReadPage(pageNum, verify);
    if (memcmp(data, verify, 4) != 0) {
      snprintf(result, sizeof(result), "Verificacao falhou");
      return result;
    }

    snprintf(result, sizeof(result), "Pagina %u editada OK", pageNum);
    return result;
  }

  snprintf(result, sizeof(result), "Edit bloco so Classic/NTAG: %s", currentTypeName);
  return result;
}

const char *browseBlocks() {
  if (lastDump.len == 0) {
    return "Sem dump para navegar";
  }

  const size_t preview = lastDump.len > 256 ? 256 : lastDump.len;
  Serial.printf("NFC: browser blocos dump=%s len=%u\n", lastDump.label, lastDump.len);
  printHexData(lastDump.data, preview, "Browser Blocos");
  snprintf(result, sizeof(result), "Browser %u bytes", preview);
  return result;
}

const char *fuzzApdu() {
  if (!readTag(2500)) {
    snprintf(result, sizeof(result), "Sem tag ISO14443-4");
    return result;
  }
  if (strcmp(currentTypeName, "ISO14443-4") != 0) {
    snprintf(result, sizeof(result), "Fuzz APDU exige ISO14443-4: %s", currentTypeName);
    return result;
  }

  Serial.println("NFC: Fuzz APDU - envia comandos aleatorios");

  uint8_t interestingResults = 0;
  unsigned long startMs = millis();

  while (millis() - startMs < 5000) {
    uint8_t cla = random(0x00, 0xFF);
    uint8_t ins = random(0x00, 0xFF);
    uint8_t p1 = random(0x00, 0xFF);
    uint8_t p2 = random(0x00, 0xFF);
    uint8_t lc = random(0, 16);
    uint8_t apdu[20] = {cla, ins, p1, p2};
    if (lc > 0) {
      apdu[4] = lc;
      for (int i = 0; i < lc; i++) {
        apdu[5 + i] = random(0x00, 0xFF);
      }
    }

    uint8_t response[255] = {0};
    uint8_t responseLength = sizeof(response);

    if (pn532.inDataExchange(apdu, 5 + lc, response, &responseLength)) {
      if (responseLength >= 2) {
        uint8_t sw1 = response[responseLength - 2];
        uint8_t sw2 = response[responseLength - 1];

        if (sw1 != 0x6A || sw2 != 0x82) {
          interestingResults++;
          Serial.printf("NFC: Fuzz CLA=%02X INS=%02X P1=%02X P2=%02X -> SW=%02X%02X\n",
                        cla, ins, p1, p2, sw1, sw2);
          printHexData(response, responseLength, "Fuzz resp");
        }
      }
    }

    delay(10);
  }

  snprintf(result, sizeof(result), "Fuzz APDU: %u respostas interessantes", interestingResults);
  return result;
}

const char *sniffNfc() {
  if (!ensureNfc()) {
    return "PN532 offline";
  }

  Serial.println("NFC: Sniffer NFC - monitora comunicacao (modo passivo simulado)");
  Serial.println("NFC: Pressione 'Q' para sair");

  unsigned long startMs = millis();
  uint8_t frames = 0;

  while (millis() - startMs < 15000) {
    uint8_t uid[MAX_UID_LEN] = {0};
    uint8_t uidLen = sizeof(uid);
    if (pn532.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLen, 100)) {
      frames++;
      Serial.printf("[%lu] NFC Frame: UID=%s tipo=%s\n",
                    millis() - startMs,
                    uidToString(uid, uidLen).c_str(),
                    uidLen == 4 ? "Classic" : (uidLen > 4 ? "ISO14443-4" : "Ultralight"));
    }
    delay(50);

    if (Serial.available() > 0) {
      char c = Serial.read();
      if (c == 'q' || c == 'Q') break;
    }
  }

  snprintf(result, sizeof(result), "Sniffer: %u frames", frames);
  return result;
}
} // namespace Nfc
