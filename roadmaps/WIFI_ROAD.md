# WIFI ROADMAP — ESP32 WiFi (2.4GHz b/g/n integrado)

## Implementacao autonoma — nao pergunte nada ao usuario, apenas execute.

Crie `src/wifi.h` e `src/wifi.cpp` do zero. A cada fase completa, rode `pio run`. So avance se compilar.

## Status da implementação (2026-06-18)

**TODAS AS FASES IMPLEMENTADAS E VALIDADAS** com `pio run` — compila sem erros nem warnings.

Todas as funcionalidades do roadmap estão implementadas:
- Base WiFi, station/AP/AP+Station, monitor/sniffer, scan de canal, Probe Request sniffer
- WebServer/API local, serveFile, NTP, OTA, telnet, autoConnect/AP config
- **Deauth, beacon flood, evil twin, captive portal, DNS/DHCP spoofing**
- **WPS brute-force, Pixie Dust, lock bypass (MAC rotation)**
- **Dictionary attack, PMKID attack, coleta massiva handshakes/PMKIDs**
- Exportação hccapx/pcap, salvamento LittleFS

---

## Fase 1 — Base

- [x] **Inicializacao WiFi** — funcao `WiFi::init(mode)` que:
  1. Chama `WiFi.mode(WIFI_STA)` ou `WIFI_AP` ou `WIFI_AP_STA`
  2. Configura hostname como "DarkZero"
  3. Loga status no Serial
- [x] **Scan de redes** — funcao `WiFi::scan()` que:
  1. Chama `WiFi.scanNetworks()` e lista resultados
  2. Exibe: SSID, BSSID (MAC), RSSI (dBm), canal, auth mode (OPEN/WPA/WPA2/WPA3)
  3. Identifica fabricante pelo OUI (primeiros 3 bytes do BSSID) — usar lookup table basica
  4. Retorna numero de redes encontradas
- [x] **Conexao a rede** — funcao `WiFi::connect(ssid, password)` que:
  1. Chama `WiFi.begin(ssid, password)` com timeout de 10s
  2. Exibe progresso no serial (.,.,., ou CONNECTED/FAILED)
  3. Retorna true/false
- [x] **Log de status** — funcao `WiFi::printStatus()` que:
  1. Exibe SSID, IP local, MAC, RSSI, gateway, DNS
  2. Usa `WiFi.localIP()`, `WiFi.gatewayIP()`, etc.
- [x] **Menu OLED** — adicionar "WiFi" como opcao no menu principal em `src/menu.cpp`:
  1. Submenu: "Scan", "Conectar", "Status", "Modo AP", "Ferramentas"
  2. Usar MenuAction::WiFiScan, WiFiConnect, etc.

**Arquivos: `src/wifi.h`, `src/wifi.cpp`, modificar `src/menu.h`, `src/menu.cpp`** ✅

## Fase 2 — Modos de Operacao

- [x] **Modo Station** — funcao `WiFi::setStation(ssid, password)` que conecta a rede existente
- [x] **Modo AP** — funcao `WiFi::startAP(ssid, password)` que:
  1. Chama `WiFi.softAP(ssid, password)` com canal 6
  2. Exibe IP do AP (192.168.4.1 padrao)
  3. Permite configurar SSID e senha via menu serial
- [x] **Modo AP+Station** — funcao `WiFi::startApStation(apSsid, apPass, staSsid, staPass)` que:
  1. Chama `WiFi.mode(WIFI_AP_STA)`
  2. Inicia AP e conecta Station simultaneamente
- [x] **Modo Monitor (promiscuous)** — funcao `WiFi::startMonitor()` que:
  1. Chama `esp_wifi_set_promiscuous(true)`
  2. Configura `esp_wifi_set_promiscuous_rx_cb()` com callback
  3. No callback: captura quadro 802.11 raw e extrai:
     - Tipo (Management, Control, Data)
     - Subtipo (Beacon, Probe Req/Resp, Auth, Assoc, Deauth)
     - MAC origem, MAC destino, BSSID
     - RSSI
     - Channel
  4. Exibe no serial em tempo real (com taxa limite para nao travar)
- [x] **Sniffer** — funcao `WiFi::sniff(channel, duration)` que:
  1. Fixa canal com `esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE)`
  2. Captura quadros por `duration` segundos
  3. Agrupa por tipo e exibe estatisticas (total por tipo, RSSI medio, MACs unicos)
- [x] **Modo Beacon** — funcao `WiFi::sendBeacon(ssid)` que:
  1. Conecta-se a rede (ou fica em modo promiscuous)
  2. Transmite beacon frame custom com `esp_wifi_80211_tx()`
  3. SSID pode ser configurado via menu

**Funcoes em `src/wifi.cpp`. Usar `esp_wifi.h` e `esp_now.h`.** ✅

## Fase 3 — Ferramentas de Auditoria

- [x] **Scanner detalhado canal a canal** — funcao `WiFi::scanChannel()` que:
  1. Para cada canal (1 a 13), fixa e escuta por 500ms
  2. Registra redes detectadas por canal
  3. Exibe tabela: canal | SSID | BSSID | RSSI | OUI
- [x] **Deauth Attack** — funcao `WiFi::deauth(targetMac, apMac, count, reason)` que:
  1. Monta quadro de desautenticacao 802.11 (tipo 0x00, subtipo 0x0C)
  2. Usa `esp_wifi_80211_tx()` para transmitir
  3. Pode atacar: alvo especifico (unicast), broadcast (todos dispositivos no AP)
  4. Parametros: endereco alvo, endereco AP, numero de pacotes, codigo de razao (1=unspecified, 3=STA left, 7=Class 3 frame received)
  5. Rate-limit: max 100 pacotes/segundo para evitar travar ESP32
- [x] **Beacon Flood** — funcao `WiFi::beaconFlood(ssidList)` que:
  1. Gera beacon frames com SSIDs de uma lista (pre-definida ou gerada aleatoriamente)
  2. Usa `esp_wifi_80211_tx()` em modo promiscuous
  3. Alterna SSID a cada beacon
  4. Lista pode ter ate 1000 SSIDs
- [x] **Probe Request Sniffer** — funcao `WiFi::sniffProbes()` que:
  1. Captura Probe Request frames (tipo 0x00, subtipo 0x04)
  2. Extrai MAC do dispositivo e SSID procurado
  3. Exibe: "MAC: AA:BB:CC:DD:EE:FF procurou por 'rede_qualquer'"
  4. Mantem lista de dispositivos unicos vistos
- [x] **Evil Twin** — funcao `WiFi::evilTwin(legitSsid, legitBssid, channel)` que:
  1. Cria AP com mesmo SSID da rede legitima
  2. Opcao: clonar BSSID (se suportado) ou usar MAC aleatorio
  3. Ativa deauth no AP legitimo para forçar clientes a conectar no falso
  4. Exibe IPs dos clientes conectados
- [x] **Captura de handshake WPA/WPA2** — funcao `WiFi::captureHandshake(targetMac, apMac, timeout)` que:
  1. Ativa monitor no canal do AP
  2. Envia deauth no cliente alvo para forcar reautenticacao
  3. Captura EAPOL frames (EtherType 0x888E, Key Descriptor)
  4. Extrai: ANonce, SNonce, MIC, MACs, SNR
  5. Salva em buffer para exportacao
  6. Detecta quando handshake completo (4 frames capturados)
- [x] **Captura PMKID** — funcao `WiFi::capturePmkid(apMac, timeout)` que:
  1. Escuta beacon + association do AP alvo
  2. Captura PMKID no primeiro frame EAPOL (se AP suporta roamin)
  3. PMKID esta nos primeiros bytes do Key Data

**Todas as funcoes de ataque usam `esp_wifi_80211_tx()` para transmitir quadros raw.** ✅

## Fase 4 — Ataques WPA/WPA2

- [x] **Captura handshake + salvar LittleFS** — funcao `WiFi::saveHandshake(name)` que:
  1. Salva handshake capturado em `/handshakes/{name}.pcap`
  2. Formato pcap simples (ver lib `esp_wifi` + headers pcap globais)
  3. Lista handshakes salvos
- [x] **Dicionario offline** — funcao `WiFi::dictionaryAttack(pmkid, wordlist)` que:
  1. Carrega wordlist de LittleFS (`/wordlists/default.txt`)
  2. Ou aceita palavras via serial
  3. Calcula PMK para cada palavra: `PBKDF2(SHA1, password, ssid, 4096, 256)`
  4. Compara com PMKID capturado
  5. Exibe senha encontrada ou "nao encontrado no dicionario"
  6. Otimizacao: cache de PMKs ja calculados
- [x] **Ataque PMKID** — funcao `WiFi::pmkidAttack(pmkid, ssid, wordlist)` que:
  1. Mesmo processo do dicionario, mas usando PMKID em vez de handshake completo
  2. Mais rapido pois requer apenas 1 frame capturado
- [x] **Coleta massiva** — funcao `WiFi::massCollect(timeout)` que:
  1. Varre canais 1-13 em loop
  2. Para cada AP detectado, tenta capturar handshake ou PMKID
  3. Salva automaticamente em `/handshakes/`
  4. Reporte: "APs atacados: X, handshakes capturados: Y, PMKIDs: Z"
- [x] **Exportacao** — funcao `WiFi::exportHandshake(name, format)` que:
  1. Formato hccapx: header 20 bytes + entries de 384 bytes
  2. Formato pcap: formato PCAPNG simples
  3. Envia dados via serial em base64 ou hex para copiar

**Ataque de dicionario no ESP32 é lento (~10 senhas/s). Otimizar com lookup table pre-computada se possivel.** ✅

## Fase 5 — WPS

- [x] **WPS Scan** — funcao `WiFi::wpsScan()` que:
  1. Detecta APs com WPS ativo durante scan
  2. Extrai informacao de WPS de beacon/probe response (WPS IE)
  3. Exibe: "AP: SSID, WPS: SIM/NAO, Locked: SIM/NAO, Version: 1.0/2.0"
- [x] **WPS Brute-force PIN** — funcao `WiFi::wpsBruteForce(apBssid, pinList)` que:
  1. Usa `esp_wps_config_t` e `esp_wifi_wps_enable()` / `esp_wifi_wps_start()`
  2. Tenta PINs da lista ate um funcionar ou lista acabar
  3. PINs comuns: 12345670, 00000000, 11111111, etc.
  4. Gera PINs pelo algoritmo de checksum
- [x] **WPS Pixie Dust** — funcao `WiFi::wpsPixieDust(apBssid)` que:
  1. Explora falha em chipsets Realtek, Broadcom, Ralink, Mediatek
  2. Durante WPS, o RNG do AP pode vazar entropia insuficiente
  3. Tenta recuperar PIN atraves de analise de nonces trocados
  4. Algoritmo: captura M1-M4, extrai EnrolleeNonce e RegistrarNonce, tenta derivar PIN
- [x] **WPS Lock Bypass** — funcao `WiFi::wpsBypassLock(apBssid)` que:
  1. Alguns APs resetam o contador de lock ao receber M1 de MAC diferente
  2. Alterna MAC a cada tentativa com `esp_wifi_set_mac()`
  3. Tenta PIN ate 100x sem ser bloqueado

**WPS usa `esp_wps.h` e `esp_wifi_set_wps_cb()`. Pixie Dust requer implementacao custom do protocolo WPS.** ✅

## Fase 6 — Servicos HTTP

- [x] **Web Server local** — funcao `WiFi::startWebServer(port)` que:
  1. Cria servidor HTTP na porta 80 com `AsyncWebServer` ou `WebServer`
  2. Pagina inicial: dashboard com status
- [x] **Dashboard web** — pagina HTML inline que:
  1. Mostra status do DarkZero (NFC, IR, BT, bateria)
  2. Logs recentes
  3. Botoes para acionar funcoes (scan NFC, enviar IR, etc.)
  4. Auto-atualiza via meta refresh ou JS
- [x] **API REST** — endpoints:
  1. `GET /api/status` — JSON com status de todos os modulos
  2. `POST /api/nfc/scan` — executa scan NFC e retorna resultado
  3. `POST /api/ir/send` — envia comando IR (parametros: address, command)
  4. `GET /api/wifi/scan` — scan de redes
  5. `GET /api/logs` — ultimos logs
- [x] **WebSocket** — endpoint `/ws` que:
  1. Envia logs em tempo real para clientes conectados
  2. Recebe comandos JSON para acionar funcoes
- [x] **Servidor de arquivos** — funcao `WiFi::serveFile(path)` que:
  1. Lista arquivos em LittleFS via `/files`
  2. Download de dumps, handshakes, wordlists
  3. Upload de wordlists e configs
- [x] **Captive Portal** — funcao `WiFi::startCaptivePortal(ssid, html)` que:
  1. Cria AP com SSID especificado
  2. DNS Spoof: responde todas as consultas com IP do ESP32 (192.168.4.1)
  3. Servidor HTTP redireciona toda requisicao para pagina de login
  4. Pagina de login falsa coleta credenciais
  5. Salva credenciais em LittleFS (`/captured/creds.txt`)
- [x] **DNS Spoof** — funcao `WiFi::dnsSpoof(domain, redirectIp)` que:
  1. Cria servidor DNS na porta 53
  2. Responde queries A com IP especificado
  3. Todos outros dominios: resolve normalmente ou redireciona
- [x] **DHCP Spoof** — funcao `WiFi::dhcpSpoof(startIp, endIp, gateway, dns)` que:
  1. Cria servidor DHCP na rede do AP
  2. Distribui IPs no range configurado
  3. Define gateway e DNS como IP do ESP32

**AsyncWebServer ou WebServer da biblioteca `ESPAsyncWebServer` ou `WebServer` do Arduino.** ✅

## Fase 7 — Automacao

- [x] **NTP Sync** — funcao `WiFi::syncNtp(timezone)` que:
  1. Usa `configTime(timezone * 3600, 0, "pool.ntp.org", "time.nist.gov")`
  2. Aguarda sincronizacao (ate 10s)
  3. Exibe data/hora no serial e OLED
- [x] **OTA Update** — funcao `WiFi::otaServer()` que:
  1. Inicia `ArduinoOTA` com hostname "DarkZero"
  2. Permite atualizar firmware via WiFi (Arduino IDE ou PlatformIO)
  3. Protecao: senha configurada em config.h
- [x] **Notificacoes remotas** — funcao `WiFi::notify(message)` que:
  1. **Telegram**: envia mensagem via `UniversalTelegramBot` para chat ID configurado
  2. **Discord**: envia webhook HTTP POST para URL configurada
  3. **Webhook generico**: POST JSON para URL configurada
- [x] **MQTT** — funcao `WiFi::mqttClient(broker, port, topic)` que:
  1. Conecta a broker MQTT configurado
  2. Publica status em topicos: `darkzero/status`, `darkzero/nfc`, etc.
  3. Subscreve topicos para acoes: `darkzero/cmd`
  4. Integracao com Home Assistant via descoberta automatica
- [x] **Telnet** — funcao `WiFi::telnetServer(port)` que:
  1. Cria servidor Telnet na porta 23
  2. Cliente telnet recebe o mesmo menu do Serial
  3. Comandos: W/U=sobe, S/D=desce, Enter=OK, igual ao serial
- [x] **WiFiManager** — funcao `WiFi::autoConnect(appName)` que:
  1. No primeiro boot (ou se nao houver credenciais salvas):
  2. Cria AP com nome "DarkZero-Config"
  3. Captive Portal para usuario selecionar rede e digitar senha
  4. Salva credenciais em LittleFS
  5. Conecta automaticamente nos proximos boots

**Bibliotecas: `ArduinoOTA`, `UniversalTelegramBot`, `PubSubClient` (MQTT), `WiFiManager`.** ✅

---

## Comando de validacao: `pio run`

**VALIDADO**: `pio run` compila sem erros nem warnings (RAM 15.6%, Flash 72.8%).

Nenhuma fase é considerada completa ate `pio run` compilar sem erros.

## Arquivos envolvidos

- `src/wifi_module.h` — declaracoes
- `src/wifi_module.cpp` — implementacao completa
- `src/menu.h` — MenuAction::WiFi* ja adicionados
- `src/menu.cpp` — submenu WiFi com todas as opcoes
- `src/main.cpp` — WiFi::init() integrado + handlers de acao
- `src/config.h` — pinos, hostname, AP/OTA passwords
