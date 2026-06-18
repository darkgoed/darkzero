#pragma once

#include <Arduino.h>

namespace Nfc {
  void init();
  const char *scan();
  const char *emulate();
  const char *write();
  const char *cloneTag();
  const char *diagnose();

  // Fase 2: NDEF Completo
  const char *writeTextRecord();
  const char *writeSmartPoster();
  const char *writeVcard();
  const char *writeAar();
  const char *readMad();

  // Fase 3: Clonagem Avancada
  const char *dumpClassic();
  const char *writeClassicDump();
  const char *dumpNtag();
  const char *writeNtagDump();
  const char *detectMagicCard();
  const char *writeUidMagic();
  const char *crossClone();

  // Fase 4: Quebra de Chaves
  const char *nestedAttack();
  const char *darksideAttack();
  const char *hardnestedAttack();
  const char *parityAttack();
  const char *replayAuth();
  const char *loadKeyDict();

  // Fase 5: Emulacao
  const char *emulateClassic();
  const char *emulateNtag();
  const char *emulatePayment();
  const char *emulateTransit();
  const char *emulatePersistent();
  const char *setEmulationConfig();

  // Fase 6: Relay Attack
  const char *relayProxy();
  const char *relayRemote();
  const char *relayLatencyCompensation();

  // Fase 7: FeliCa
  const char *felicaReadId();
  const char *felicaReadBlocks();
  const char *emulateFelica();
  const char *felicaWriteBlock();

  // Fase 8: DESFire / ISO14443-4
  const char *iso14443_4_init();
  const char *sendApdu();
  const char *desfireGetAppIds();
  const char *desfireAuth();
  const char *desfireDowngrade();

  // Fase 9: Utilitarios
  const char *printHexDump();
  const char *saveDump();
  const char *loadDump();
  const char *listDumps();
  const char *compareTags();
  const char *editBlock();
  const char *browseBlocks();
  const char *fuzzApdu();
  const char *sniffNfc();
}
