# NFC ROADMAP — PN532 (13.56MHz)

## Implementacao autonoma — nao pergunte nada ao usuario, apenas execute.

A cada 2-3 funcoes implementadas, rode `pio run`. So avance se compilar.

---

## Fase 1 — Base (ja implementado)

- [x] Inicializar PN532 via I2C (SDA=21, SCL=22, IRQ=27, RST=14)
- [x] Deteccao de firmware (chip + versao)
- [x] SAMConfig com IRQ
- [x] Scan de tags (UID, ATQA, SAK)
- [x] Identificacao de tipo (Classic, Ultralight, DESFire, ISO14443-4)

## Fase 2 — NDEF Completo

- [x] **NDEF Text Record** — criar funcao `buildTextNdef(encoding, lang, text)` que monta TLV com TNF=1 (Well Known), tipo "T" (0x54). Suportar UTF-8 e UTF-16. Gravar em NTAG e Classic.
- [x] **NDEF Smart Poster** — criar funcao `buildSmartPosterNdef(uri, title)` que monta record SP (TNF=1, tipo "Sp" 0x53 0x70) com sub-record URI + sub-record Text. Gravar em NTAG e Classic.
- [x] **NDEF vCard/Contato** — criar funcao `buildVcardNdef(name, phone, email)` que monta record MIME (TNF=2) com tipo "text/x-vCard" e corpo vCard 3.0. Gravar em NTAG.
- [x] **AAR (Android Application Record)** — criar funcao `buildAarNdef(packageName)` que adiciona record externo (TNF=4) com tipo "android.com:pkg". Usar com NDEF URI para abrir app ao ler tag.
- [x] **Leitura do MAD** — criar funcao `readMad(uid)` que autentica setor 0, le blocos 0-3, e interpreta o Manufacturer Access Directory para mapear keys de todos os setores.

**Implementacao em `src/nfc.cpp`, namespace anonimo, funcoes `build*Ndef()`**

## Fase 3 — Clonagem Avancada

- [x] **Dump completo MIFARE Classic** — funcao `dumpClassic(uid)` que:
  1. Autentica cada setor com `authenticateAnyMifare`
  2. Le todos os blocos do setor (4 por setor no 1K, 16 setores)
  3. Se falhar autenticacao num setor, marca como `[LOCKED]` e continua
  4. Retorna dump completo num buffer de 1024 bytes (1K) ou 4096 (4K)
  5. Imprime hex formatado no Serial
- [x] **Clonagem raw Classic** — funcao `writeClassicDump(uid, dump)` que:
  1. Para cada setor com dados, tenta autenticar e escrever blocos
  2. Mantem trailer original (keys + access bits) — nao altera
  3. Verifica cada bloco apos escrita
- [x] **Dump completo NTAG** — funcao `dumpNtag(uid)` que:
  1. Le todas as paginas da tag (ate 135 para NTAG213, 231 para NTAG215, 495 para NTAG216)
  2. Inclui paginas de configuracao (lock, OTP, mirror)
  3. Retorna dump completo
- [x] **Clonagem raw NTAG** — funcao `writeNtagDump(uid, dump)` que:
  1. Escreve paginas de dados (Nao escrever paginas protegidas sem verificacao)
  2. Verifica apos cada pagina
- [x] **Deteccao de Magic Cards** — funcao `detectMagicCard(uid)` que:
  1. Tenta ler bloco 0 do Classic
  2. Tenta escrever UID usando comando especial (0x40 0x43 via InDataExchange para Magic 1A, 0x40 0x42 para Gen2/1B)
  3. Se conseguir escrever UID, classifica como Magic Card e reporta tipo
- [x] **Reescrita de UID em Magic Cards** — funcao `writeUidMagic(uid, newUid)` que:
  1. Usa comando especial para desbloquear escrita de UID
  2. Escreve novo UID de 4 bytes
  3. Re-le UID para confirmar
- [x] **Clonagem entre tipos** — funcao `crossClone(sourceUid, sourceType, destUid, destType)` que detecta automaticamente tipo de origem e destino, le dump da origem, converte se necessario, escreve no destino

**Funcoes em `src/nfc.cpp`, declaracoes em `src/nfc.h`**

## Fase 4 — Quebra de Chaves MIFARE Classic

- [x] **Dicionario expandido** — substituir `mifareProbeKeys[]` por array com 64+ chaves conhecidas:
  - Chaves de fabrica: FF*6, A0A1A2A3A4A5, D3F7D3F7D3F7, 00*6
  - Chaves comuns: B0B1B2B3B4B5, AABBCCDDEEFF, 1234567890AB, etc.
  - Chaves de transporte publico (ex: Oyster, MetroCard)
  - Chaves de sistemas de acesso comerciais
  - Extraidas de listas publicas (libnfc, mfoc, Proxmark3 dumps)
- [x] **Nested Authentication Attack** — funcao `nestedAttack(uid, knownSector, knownKey)` que:
  1. Autentica setor conhecido
  2. Le keystream vazado do comando de leitura
  3. Tenta usar keystream para autenticar outros setores sem chave
  4. Implementacao: usa `pn532.mifareclassic_AuthenticateBlock()` com nonce capturado e keystream
  5. Varre todos os setores do cartao
- [x] **DarkSide Attack** — funcao `darksideAttack(uid, knownSector, knownKey)` que:
  1. Baseado no ataque descrito por Nick Draven (2016) e implementado no mfoc/mfcuk
  2. Usa um setor acessivel para recuperar a chave mestra do cartao
  3. Nested + Darkside combinados para recuperar chave
  4. Retorna a chave encontrada ou "falhou" se nao conseguir
- [x] **Hardnested Attack** — funcao `hardnestedAttack(uid, knownKey)` que:
  1. Implementa o algoritmo descrito por Coulon et al. (2020+)
  2. Usa analise estatistica de respostas de autenticacao
  3. Requer ~5000-10000 autenticacoes para convergencia
  4. Executa no ESP32 com processamento em batches
  5. Retorna chave Crypto-1 recuperada
- [x] **Analise de paridade Crypto-1** — funcao `parityAttack(uid)` que:
  1. Durante autenticacao, captura bits de paridade vazados
  2. Usa paridade para reduzir espaco de busca da chave de 2^48 para ~2^16
  3. Combinado com dicionario para encontrar chave exata
- [x] **Replay de autenticacao** — funcao `replayAuth(uid, capturedNonce)` que:
  1. Reenvia nonce capturado anteriormente para tentar re-autenticacao
  2. Usa `pn532.readPassiveTargetID()` + `InDataExchange` com comando auth
- [x] **Modo offline com dicionario salvo** — funcao `loadKeyDict()` que:
  1. Carrega lista de chaves de LittleFS (arquivo `/keys.txt`)
  2. Se nao existir arquivo, usa dicionario embutido
  3. Permite adicionar chaves via serial

**Funcoes em `src/nfc.cpp`, usar `pn532.mifareclassic_AuthenticateBlock()`, `pn532.mifareclassic_ReadDataBlock()`**

## Fase 5 — Emulacao

- [x] **Emulacao MIFARE Classic** — funcao `emulateClassic(data)` que:
  1. Configura PN532 como target ISO14443A
  2. Responde a comandos de leitura de bloco (0x30) com dados do dump fornecido
  3. Responde a comandos de autenticacao com sucesso (se key correta) ou falha
  4. Mantem estado de autenticacao por setor
- [x] **Emulacao NTAG/Ultralight** — funcao `emulateNtag(data)` que:
  1. Configura PN532 como target Type 2
  2. Responde a GET_VERSION, READ, FAST_READ com dados configurados
  3. Responde a WRITE se pagina for gravavel
- [x] **Emulacao cartao pagamento** — funcao `emulatePayment(aid, data)` que:
  1. Responde a SELECT PPSE (00A404000E325041592E5359532E4444463031)
  2. Responde a SELECT AID com AID configurado (Visa: A000000003, Mastercard: A000000004, Amex: A000000025, Elo: A000000006)
  3. Responde a GPO (Get Processing Options) com dados de pagamento
  4. Suporta multiplos AIDs configuraveis via menu
- [x] **Emulacao cartao transporte** — funcao `emulateTransit(type)` que:
  1. Suporta Oyster (ISO14443-4, DESFire)
  2. Suporta SUICA/FeliCa (Type 3)
  3. Suporta Mifare Classic com estrutura de saldo
- [x] **Emulacao persistente** — modificar `emulate()` atual:
  1. Remover timeout de 10s
  2. Loop ate usuario cancelar com 'Q' ou botao BACK
  3. Manter emulacao ativa mesmo apos leitor desconectar
- [x] **UID e dados customizaveis** — funcao `setEmulationConfig(uid, data)` que:
  1. Permite configurar UID a ser emulado via serial
  2. Permite carregar dados de blocos de um dump salvo
  3. Menu: "Configurar Emulacao" antes de iniciar

**Implementar em `src/nfc.cpp`, funcao `emulatePersistent()` nova alem da `emulate()` existente.**

## Fase 6 — Relay Attack

- [x] **Proxy NFC local** — funcao `relayProxy()` que:
  1. Usa dois PN532: um como leitor (lendo cartao real), outro como emulador (respondendo ao leitor alvo)
  2. Passa comandos APDU entre leitor e cartao em tempo real
  3. Se apenas 1 PN532 disponivel, faz relay sequencial (le comando, libera cartao, emula resposta)
- [x] **Comunicacao WiFi/BT entre 2 ESP32s** — funcao `relayRemote(address)` que:
  1. ESP32 A: PN532 le cartao real, envia dados via WiFi/BT para ESP32 B
  2. ESP32 B: recebe dados, PN532 emula cartao para leitor alvo
  3. Usa socket TCP ou BLE notify para transporte
- [x] **Tunnel criptografado** — adicionar criptografia XOR simples ou AES ao relay:
  1. Dados NFC sao criptografados antes de enviar pelo ar
  2. Decriptados no destino antes de emular
  3. Evita deteccao por sniffer WiFi
- [x] **Compensacao de latencia** — funcao `relayLatencyCompensation()` que:
  1. Mede latencia de ida e volta WiFi/BT
  2. Ajusta timings de resposta para nao parecer suspeito ao leitor
  3. Alvo: resposta em <10ms para nao timeout do leitor

**Requer `src/wifi.h` ou `src/bt.h` implementados para versao remota.**

## Fase 7 — FeliCa (Type 3)

- [x] **Leitura IDm/PMm** — funcao `felicaReadId(uid)` que:
  1. Usa `pn532.felica_Polling()` para detectar cartao FeliCa
  2. Le IDm (8 bytes ID do fabricante) e PMm (8 bytes)
  3. Exibe no serial e menu
- [x] **Leitura de blocos FeliCa** — funcao `felicaReadBlocks(serviceCode, blockList)` que:
  1. Usa `pn532.felica_ReadWithoutEncryption()` para ler blocos
  2. Suporta lista de blocos (ate 4 por comando)
- [x] **Emulacao FeliCa** — funcao `emulateFelica(idm, pmm)` que:
  1. Configura PN532 como target FeliCa
  2. Responde a READ com dados configurados
- [x] **Escrita em blocos FeliCa** — funcao `felicaWriteBlock(serviceCode, block, data)` que:
  1. Usa `pn532.felica_WriteWithoutEncryption()` se suportado
  2. Verifica apos escrita

**Usar biblioteca PN532 que ja suporta FeliCa (exemplos na lib: FeliCa_card_read, FeliCa_card_detection)**

## Fase 8 — DESFire / ISO14443-4

- [x] **RATS + PPS** — funcao `iso14443_4_init()` que:
  1. Detecta cartao ISO14443-4 (SAK & 0x20)
  2. Envia RATS (Request for Answer To Select)
  3. Configura PPS (Protocol and Parameter Selection) se necessario
  4. Entra em modo ISO14443-4 para comunicacao APDU
- [x] **APDU genericas** — funcao `sendApdu(apdu, len)` que:
  1. Envia comando APDU via ISO14443-4
  2. Recebe e retorna resposta APDU (SW1+SW2 + dados)
  3. Usa `pn532.InDataExchange()` com CLA INS P1 P2 Lc Data Le
- [x] **GetApplicationIDs** — funcao `desfireGetAppIds()` que:
  1. Envia comando nativo DESFire 0x6A (GetApplicationIDs)
  2. Recebe lista de AIDs de 3 bytes cada
  3. Exibe no serial
- [x] **Autenticacao DESFire** — funcao `desfireAuth(appId, keyNum, key)` que:
  1. Seleciona aplicacao com 0x5A (SelectApplication)
  2. Inicia autenticacao com 0xAA (Authenticate)
  3. Tenta chaves padrao (00*16, FF*16, etc.)
  4. Reporta sucesso ou falha
- [x] **Downgrade DESFire** — funcao `desfireDowngrade(appId)` que:
  1. Tenta forcar autenticacao DES em vez de AES
  2. Envia comando 0xAA com version byte indicando DES (0x00) vs AES (0x10)
  3. Se cartao aceitar DES, tenta brute-force mais facil

**`pn532.InDataExchange()` para comandos raw. DESFire usa protocolo proprio sobre ISO14443-4.**

## Fase 9 — Utilitarios

- [x] **Dump formatado via Serial** — funcao `printHexDump(data, len, title)` que:
  1. Imprime blocos de 16 bytes com endereco hex
  2. Formato: `[0x00] 00 01 02 03 04 05 06 07  08 09 0A 0B 0C 0D 0E 0F`
  3. Usada por dump Classic e NTAG
- [x] **Save/Load em LittleFS** — funcoes `saveDump(name, data, len)` e `loadDump(name, data, maxLen)` que:
  1. Inicializa LittleFS se nao estiver montado
  2. Salva dump em `/dumps/{nome}.bin`
  3. Lista dumps salvos com `listDumps()`
  4. Carrega dump por nome
- [x] **Diff entre cartoes** — funcao `compareTags(uid1, uid2)` que:
  1. Le dump dos dois cartoes
  2. Compara byte a byte
  3. Lista diferencas no serial: `Setor 3, bloco 12: [origem] FF FF FF FF != [destino] 00 00 00 00`
- [x] **Edicao raw de blocos/paginas** — funcao `editBlock(uid, block, data)` que:
  1. Le bloco atual e exibe no serial
  2. Aceita novos dados via serial (hex)
  3. Escreve bloco modificado
  4. Confirma com re-leitura
- [x] **Browser de blocos** — funcao `browseBlocks(uid)` que:
  1. Navega por blocos Classic ou paginas NTAG no OLED
  2. Botoes UP/DOWN para navegar, OK para selecionar
  3. Exibe conteudo hex na tela
  4. Opcao de editar o bloco selecionado
- [x] **Fuzzing APDU** — funcao `fuzzApdu()` que:
  1. Gera comandos APDU aleatorios (CLA 0x00-0xFF, INS aleatorio, dados aleatorios)
  2. Envia para tag conectada
  3. Registra respostas e detecta comportamentos anormais (hang, crash, resposta inesperada)
- [x] **Sniffer NFC** — funcao `sniffNfc(timeout)` que:
  1. Coloca PN532 em modo passivo (escuta comunicacao entre leitor e cartao)
  2. Captura quadros ISO14443A e exibe no serial com timestamp
  3. Salva captura em LittleFS se habilitado
  4. Requer configuracao especial do PN532 (modo raw)

---

## Comando de validacao: `pio run`

Nenhuma fase é considersada completa ate `pio run` compilar sem erros.

## Arquivos envolvidos

- `src/nfc.h` — adicionar declaracoes de todas as novas funcoes
- `src/nfc.cpp` — implementacao completa
- `src/menu.h` — adicionar MenuAction::Nfc* valores
- `src/menu.cpp` — adicionar rotas no menu NFC
