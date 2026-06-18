# BT ROADMAP — Bluetooth ESP32 (BLE 4.2 + BR/EDR Classic)

## Implementacao autonoma — nao pergunte nada ao usuario, apenas execute.

Crie `src/bt.h` e `src/bt.cpp` do zero. A cada fase completa, rode `pio run`. So avance se compilar.

---

## Fase 1 — Base

- [ ] **Inicializacao Bluetooth** — funcao `Bt::init()` que:
  1. Chama `BLEDevice::init("DarkZero")` para BLE
  2. Chama `esp_bt_controller_enable(ESP_BT_MODE_BTDM)` para modo dual (BLE + Classic)
  3. Verifica status de inicializacao
  4. Loga MAC address Bluetooth
- [ ] **Scan BLE** — funcao `Bt::scanBle(duration)` que:
  1. Cria `BLEScan` com scan de 30s padrao
  2. Para cada resultado: extrai nome, MAC (address), RSSI, servicos anunciados (UUIDs)
  3. Exibe no serial: "BLE: Nome | MAC | RSSI dBm | Servicos: [UUIDs]"
  4. Retorna lista de dispositivos encontrados
- [ ] **Scan Bluetooth Classic** — funcao `Bt::scanClassic(duration)` que:
  1. Usa `esp_bt_gap_start_discovery()` para descobrir dispositivos BR/EDR
  2. Registra callback `esp_bt_gap_cb_t` para receber resultados
  3. Exibe: "Classic: Nome | MAC | RSSI | COD (Class of Device)"
  4. Traduz COD para tipo (Phone, Computer, Audio, Peripheral, etc.)
- [ ] **Menu OLED Bluetooth** — adicionar "Bluetooth" como opcao no menu principal em `src/menu.cpp`:
  1. Submenu: "Scan BLE", "Scan Classic", "BLE Tools", "Ataques", "Settings"
  2. Usar MenuAction::BtScanBle, BtScanClassic, etc.

**Arquivos: `src/bt.h`, `src/bt.cpp`, modificar `src/menu.h`, `src/menu.cpp`**
**Bibliotecas: `BLEDevice.h`, `esp_bt_main.h`, `esp_bt_device.h`, `esp_gap_bt_api.h`**

## Fase 2 — BLE Avancado

- [ ] **Conexao BLE** — funcao `Bt::connectBle(mac)` que:
  1. Cria `BLEClient` e conecta ao dispositivo pelo MAC
  2. Timeout de conexao: 5s
  3. Exibe status da conexao
- [ ] **Descoberta de servicos** — funcao `Bt::discoverServices(client)` que:
  1. Apos conexao, chama `client->getServices()` 
  2. Para cada servico: listar UUID, characteristics, descriptors
  3. Para cada characteristic: ler propriedades (READ, WRITE, NOTIFY, INDICATE)
  4. Exibe arvore hierarquica no serial
- [ ] **Leitura de characteristics** — funcao `Bt::readCharacteristic(serviceUuid, charUuid)` que:
  1. Obtem characteristic pelo UUID
  2. Chama `readValue()` e exibe resultado hex + ASCII
- [ ] **Escrita em characteristics** — funcao `Bt::writeCharacteristic(serviceUuid, charUuid, data, withResponse)` que:
  1. Obtem characteristic pelo UUID
  2. Escreve dados com `writeValue(data, withResponse)`
  3. Exibe sucesso/falha
- [ ] **Subscribe/Notify** — funcao `Bt::subscribe(serviceUuid, charUuid, callback)` que:
  1. Ativa notificacoes na characteristic
  2. Registra callback para receber dados
  3. Exibe dados recebidos em tempo real
- [ ] **Emulacao de dispositivo BLE** — funcao `Bt::advertiseService(serviceUuid, data)` que:
  1. Cria `BLEServer`
  2. Cria service com UUID configurado
  3. Cria characteristic com propriedades READ/WRITE
  4. Inicia advertising com `startAdvertising()`
  5. Nome e UUIDs configurados via parametro
- [ ] **BLE Beacon** — funcao `Bt::startBeacon(type, data)` que:
  1. **iBeacon**: formato Apple (UUID major minor TX power)
  2. **Eddystone**: formato Google (UID ou URL)
  3. **AltBeacon**: formato Radius Networks
  4. Usa advertising payload customizado
  5. Configura UUID, major, minor via menu
- [ ] **BLE Spam** — funcao `Bt::bleSpam(mode)` que:
  1. **Modo SwiftPair (Apple)**: anuncia dispositivo Apple com nome falso, gerando popup "Configure Accessory" em iPhones proximos. Formato: advertising Apple Inc. (0x004C) com tipo 0x07 + nome
  2. **Modo FastPair (Android/Google)**: anuncia dispositivo FastPair, gerando notificacao em Androids. Formato: advertising Google (0x004C) com FastPair data
  3. **Modo Miracast**: anuncia como dispositivo Miracast/Chromecast
  4. **Modo AirDrop**: anuncia como Apple AirDrop
  5. Alterna entre varios modos para inundar area de popups
  6. Rate: troca anuncio a cada 100ms

**Funcoes BLE em `src/bt.cpp`. Usar `BLEDevice`, `BLEServer`, `BLEAdvertising`, `BLEBeacon`.**

## Fase 3 — Bluetooth Classic

- [ ] **Descoberta de servicos SDP** — funcao `Bt::sdpDiscover(mac)` que:
  1. Apos conexao, usa `esp_bt_sdp_discover_record()` para listar servicos
  2. Exibe UUIDs de servicos (SerialPort, A2DP, HFP, PAN, etc.)
- [ ] **Conexao SPP** — funcao `Bt::connectSpp(mac)` que:
  1. Inicia servico SPP (`esp_spp_start_srv()`)
  2. Ou conecta a SPP remota (`esp_spp_connect()`)
  3. Registra callback para dados recebidos
- [ ] **Terminal SPP** — funcao `Bt::sppTerminal()` que:
  1. Cria terminal serial sobre SPP
  2. Dados do SPP aparecem no Serial Monitor
  3. Dados digitados no Serial sao enviados via SPP
  4. Similar a um "serial over Bluetooth"
- [ ] **Pareamento (bonding)** — funcao `Bt::pair(mac)` que:
  1. Inicia processo de pareamento com `esp_bt_gap_security_req()`
  2. Suporta: Just Works, Passkey Entry, Numeric Comparison
  3. Exibe: "Pareamento com MAC: resultado: SUCESSO/FALHA"
- [ ] **Emulacao HID Keyboard** — funcao `Bt::hidKeyboardStart()` que:
  1. Cria servico HID (Human Interface Device) sobre BR/EDR
  2. Registra como teclado Bluetooth
  3. Funcao `Bt::hidKeyboardType(text)`: envia teclas digitadas
  4. Funcao `Bt::hidKeyboardPress(modifiers, key)`: envia combinacao de teclas (ex: Ctrl+Alt+Del)
  5. Permite injecao de texto via serial
- [ ] **Emulacao HID Mouse** — funcao `Bt::hidMouseStart()` que:
  1. Cria servico HID Mouse sobre BR/EDR
  2. Funcao `Bt::hidMouseMove(dx, dy)`: movimento relativo
  3. Funcao `Bt::hidMouseClick(button)`: clique (left, right, middle)
- [ ] **Emulacao A2DP / HFP** — funcao `Bt::emulateHeadset()` que:
  1. Registra como dispositivo de audio Bluetooth (headset)
  2. A2DP: streaming de audio (simulado)
  3. HFP: chamadas telefonicas (simulado)
  4. Usa `esp_a2d_*` e `esp_hf_*` APIs

**Bluetooth Classic usa `esp_spp_api.h`, `esp_hid_api.h`, `esp_a2dp_api.h`, `esp_hf_api.h`.**

## Fase 4 — Ataques

- [ ] **BT Address Spoofing** — funcao `Bt::setMac(mac)` que:
  1. Altera MAC Bluetooth antes de iniciar
  2. Usa `esp_base_mac_addr_set(newMac)` ou `esp_bt_dev_set_device_name()`
  3. Requer reinicializacao do Bluetooth
  4. MAC pode ser gerado aleatoriamente ou especificado
- [ ] **Flood de conexao (DoS)** — funcao `Bt::floodAttack(targetMac)` que:
  1. Tenta conectar/disconectar repetidamente do alvo
  2. Pausa de 50ms entre tentativas
  3. Objetivo: consumir recursos do alvo ate negar servico legitimo
  4. Para apos timeout ou comando de cancelamento
- [ ] **Scan evasivo** — funcao `Bt::stealthScan()` que:
  1. Altera MAC aleatoriamente a cada scan
  2. Usa endereco aleatorio para BLE (`BLEAddress("random")`)
  3. Evita rastreamento por sistemas de monitoramento Bluetooth
- [ ] **BlueBorne Scan** — funcao `Bt::blueborneScan()` que:
  1. Escaneia dispositivos e verifica versao Bluetooth
  2. Cruza com CVE conhecidas:
     - CVE-2017-0781 (Android - RCE)
     - CVE-2017-0782 (Android - RCE)
     - CVE-2017-8628 (Windows - RCE)
     - CVE-2017-14315 (iOS - RCE)
     - CVE-2017-1000251 (Linux - RCE)
  3. Classifica vulnerabilidade: CRITICAL / HIGH / MEDIUM / LOW / PATCHED
- [ ] **KNOB Attack** — funcao `Bt::knobAttack(targetMac)` que:
  1. Durante negociacao de criptografia, forca entropy minima (1 byte = 7 bits)
  2. Envia pacote LMP com tamanho de chave reduzido
  3. Se aceito, quebra da chave fica trivial (forca bruta de 7 bits)
  4. Detecta se ataque funcionou (chave fraca negociada)
- [ ] **Captura de pareamento** — funcao `Bt::sniffPairing(targetMac)` que:
  1. Escuta processo de pareamento entre dois dispositivos
  2. Captura: LMP packets, P-192/P-256 public keys, confirm values
  3. Exibe valores capturados para analise externa

**Ataques usam `esp_bt_api.h`, `esp_hidd_api.h`, `esp_l2cap_api.h`.**

## Fase 5 — Automacao

- [ ] **Gatilhos NFC/WiFi** — funcao `Bt::triggerOnNfc(tagUid)` que:
  1. Ao ler tag NFC especifica, executa acao Bluetooth pre-configurada
  2. Ex: ao ler cartao "casa", liga Bluetooth e conecta na caixa de som
- [ ] **Controle remoto via BLE** — funcao `Bt::startBleControl()` que:
  1. Cria servico BLE com characteristics de controle
  2. App smartphone pode ler/escrever para controlar DarkZero
  3. Comandos: scan NFC, enviar IR, scan WiFi, etc.
  4. Respostas em JSON
- [ ] **OTA por BLE** — funcao `Bt::otaBle()` que:
  1. Cria servico BLE com characteristic para upload de firmware
  2. Recebe binario em chunks de 512 bytes
  3. Escreve na flash e reinicia
  4. Progresso reportado via notify
- [ ] **Beacon detector** — funcao `Bt::monitorBeacon(uuid, callback)` que:
  1. Escuta constantemente por BLE beacons com UUID especifico
  2. Quando detecta: executa callback (ex: aciona IR, mostra alerta no OLED)
  3. Mantem log de deteccoes com timestamp
- [ ] **Log de proximidade** — funcao `Bt::proximityLog()` que:
  1. Escaneia periodicamente (a cada 30s)
  2. Registra dispositivos conhecidos que entram/saem do alcance
  3. Log: "12:34:56 - Dispositivo 'Joao iPhone' entrou em alcance (RSSI: -45 dBm)"
  4. Salva log em LittleFS

---

## Comando de validacao: `pio run`

Nenhuma fase é considerada completa ate `pio run` compilar sem erros.

## Arquivos envolvidos

- `src/bt.h` — declaracoes
- `src/bt.cpp` — implementacao completa
- `src/menu.h` — adicionar MenuAction::Bt*
- `src/menu.cpp` — adicionar submenu Bluetooth
- `src/main.cpp` — chamar Bt::init() e integrar
