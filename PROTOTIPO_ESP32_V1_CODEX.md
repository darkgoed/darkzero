# Protótipo ESP32 V1 — Documento para Codex

## 1. Objetivo do projeto

Criar um protótipo físico e funcional baseado em **ESP32**, com interface em **display OLED**, navegação por **botões**, suporte inicial para módulos externos e estrutura de código preparada para evolução futura.

A V1 não deve tentar ser um clone completo de Flipper Zero. O objetivo realista é criar uma base modular para estudo e testes com:

- Menu no OLED.
- Navegação por botões físicos.
- Testes básicos de GPIO.
- Estrutura preparada para NFC com PN532.
- Estrutura preparada para LED IR.
- Estrutura preparada para CC1101 no futuro.
- Alimentação inicialmente via USB.
- Código organizado para crescer sem virar bagunça.

## 2. Premissa principal

A V1 deve priorizar estabilidade, segurança elétrica e organização de código.

## 3. Stack de desenvolvimento

O projeto será desenvolvido em:

- **VS Code**
- **PlatformIO**
- **Framework Arduino para ESP32**
- Linguagem principal: **C++ / Arduino**

Não usar Arduino IDE.

### `platformio.ini` sugerido

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
upload_speed = 921600
```

Caso o upload falhe, reduzir `upload_speed` para:

```ini
upload_speed = 115200
```

## 4. Hardware disponível para V1

| Componente | Status | Entra na V1? | Observações |
|---|---:|---:|---|
| ESP32 DevKit | Disponível | Sim | Placa principal do projeto. |
| Display OLED SSD1306 I2C 128x64 | Disponível | Sim | Interface principal. Usar I2C. |
| Botões físicos | Disponível | Sim | Navegação do menu. |
| Protoboard | Disponível | Sim | Montagem provisória. |
| Jumpers | Disponível | Sim | Ligações temporárias. |
| PN532 NFC | Disponível | Parcial | Preparar estrutura. Testar só quando hardware estiver estável. |
| LED IR | Disponível | Parcial | Não ligar direto sem resistor/transistor adequado. |
| Bateria 18650 Samsung | Disponível | Depois | Não usar no primeiro boot/teste. |
| TP4056 USB-C com proteção OUT+/OUT- | Disponível | Depois | Só após validar alimentação. |
| MT3608 Step-Up | Disponível | Depois | Precisa ajustar tensão antes de ligar no ESP32. |
| Chave liga/desliga | Disponível | Depois | Usar somente na fase de bateria. |
| Resistores | Disponível | Sim | Usar em botões/LEDs quando necessário. |
| Capacitor 47uF 16V | Disponível | Talvez | Pode ajudar em estabilidade, mas não substitui capacitores maiores. |
| Capacitor 470uF ou 1000uF | Falta/Depois | Recomendado | Útil para estabilidade da alimentação. |
| Transistor/MOSFET para LED IR | Falta/Depois | Necessário | LED IR forte não deve ser ligado direto no GPIO. |
| CC1101 + antena | Comprar depois | Não na V1 inicial | Deixar arquitetura preparada, mas não implementar agora. |

## 5. O que a V1 deve fazer

### Funcionalidades obrigatórias iniciais

1. Confirmar boot do ESP32.
2. Piscar LED interno ou GPIO de teste.
3. Enviar logs via Serial Monitor.
4. Inicializar OLED SSD1306.
5. Mostrar tela inicial no OLED.
6. Ler botões físicos.
7. Navegar em menu simples.
8. Ter estrutura modular de telas/apps.
9. Ter placeholders para PN532, IR e CC1101.

### Menu inicial sugerido

```txt
ESP32 Tool V1
> GPIO Test
  OLED Test
  Buttons Test
  NFC PN532
  IR Test
  Settings
  About
```

### Apps/telas sugeridas

| Tela/App | Função na V1 |
|---|---|
| Home/Menu | Lista de opções. |
| GPIO Test | Alternar um LED ou pino seguro. |
| OLED Test | Mostrar textos, linhas e ícones simples. |
| Buttons Test | Mostrar qual botão foi pressionado. |
| NFC PN532 | Tela placeholder ou leitura básica futura. |
| IR Test | Placeholder até existir transistor/MOSFET. |
| Settings | Brilho/contraste, debug, informações. |
| About | Nome, versão, hardware. |



## 7. Ordem correta de desenvolvimento

### Fase 1 — Teste mínimo do ESP32

Criar projeto PlatformIO e subir um Blink simples.

Arquivo: `src/main.cpp`

```cpp
#include <Arduino.h>

#define LED_PIN 2

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  Serial.println("ESP32 V1 boot OK");
}

void loop() {
  digitalWrite(LED_PIN, HIGH);
  delay(500);
  digitalWrite(LED_PIN, LOW);
  delay(500);
  Serial.println("loop OK");
}
```

### Fase 2 — OLED

Adicionar biblioteca para SSD1306.

Bibliotecas recomendadas:

```ini
lib_deps =
  adafruit/Adafruit SSD1306
  adafruit/Adafruit GFX Library
```

Pinagem I2C sugerida:

| OLED | ESP32 |
|---|---|
| VCC | 3V3 ou VIN conforme módulo, preferir 3V3 se suportado |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |

Atenção: confirmar tensão do módulo OLED antes de alimentar.

### Fase 3 — Botões

Usar botões com `INPUT_PULLUP` para reduzir componentes externos.

Pinagem sugerida:

| Botão | GPIO sugerido | Observação |
|---|---:|---|
| UP | GPIO 32 | Seguro. |
| DOWN | GPIO 33 | Seguro. |
| SELECT/OK | GPIO 25 | Seguro. |
| BACK | GPIO 26 | Seguro. |

Ligação com `INPUT_PULLUP`:

```txt
GPIO ---- botão ---- GND
```

Quando solto: HIGH.  
Quando pressionado: LOW.

### Fase 4 — Menu

Criar sistema simples de menu com:

- Array de itens.
- Índice selecionado.
- Navegação UP/DOWN.
- SELECT entra na tela.
- BACK volta ao menu.
- Debounce simples.

### Fase 5 — PN532

O PN532 deve entrar depois que OLED e botões estiverem estáveis.

Preferir começar com I2C se o módulo permitir.

Pinagem I2C compartilhada sugerida:

| PN532 I2C | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |

Atenção:

- Confirmar DIP switches/modo I2C do PN532.
- Não assumir que o módulo aceita 5V nos sinais.

### Fase 6 — LED IR

Na V1 inicial, deixar apenas tela placeholder.

Não acionar LED IR forte direto pelo GPIO. O GPIO do ESP32 não deve alimentar LED IR de alta corrente.

Implementação correta futura:

```txt
GPIO ESP32 -> resistor base/gate -> transistor/MOSFET -> LED IR + resistor -> alimentação
```

Para teste fraco e temporário, um LED comum pode representar o IR na simulação ou bancada, sempre com resistor.

### Fase 7 — Bateria

Somente depois de tudo funcionar via USB.

Cadeia provável:

```txt
Bateria 18650 -> TP4056 com proteção -> chave liga/desliga -> conversor/regulador -> ESP32
```

Riscos:

- MT3608 pode sair com tensão alta se não for ajustado.
- Nunca ligar MT3608 no ESP32 antes de medir com multímetro.
- ESP32 normalmente precisa de 5V no VIN ou 3.3V regulado no pino 3V3.
- Não alimentar o pino 3V3 com tensão instável.

## 8. Pinagem consolidada sugerida

| Função | GPIO |
|---|---:|
| LED interno/teste | GPIO 2 |
| OLED SDA | GPIO 21 |
| OLED SCL | GPIO 22 |
| Botão UP | GPIO 32 |
| Botão DOWN | GPIO 33 |
| Botão SELECT | GPIO 25 |
| Botão BACK | GPIO 26 |
| PN532 SDA | GPIO 21 |
| PN532 SCL | GPIO 22 |
| IR futuro | GPIO 27 ou 14 |
| CC1101 futuro CS | GPIO 5 |
| CC1101 futuro SCK | GPIO 18 |
| CC1101 futuro MISO | GPIO 19 |
| CC1101 futuro MOSI | GPIO 23 |
| CC1101 futuro GDO0 | GPIO 4 ou 34 |

Evitar usar sem necessidade:

- GPIO 0
- GPIO 2 com cuidado no boot
- GPIO 12
- GPIO 15
- GPIO 6 a 11

GPIO 6 a 11 normalmente são usados pela flash interna e não devem ser usados.

## 9. Estrutura de pastas sugerida

```txt
esp32-tool-v1/
├── platformio.ini
├── README.md
├── src/
│   ├── main.cpp
│   ├── App.cpp
│   ├── App.h
│   ├── DisplayManager.cpp
│   ├── DisplayManager.h
│   ├── ButtonManager.cpp
│   ├── ButtonManager.h
│   ├── Menu.cpp
│   ├── Menu.h
│   └── screens/
│       ├── HomeScreen.cpp
│       ├── HomeScreen.h
│       ├── GpioTestScreen.cpp
│       ├── GpioTestScreen.h
│       ├── ButtonTestScreen.cpp
│       ├── ButtonTestScreen.h
│       ├── NfcScreen.cpp
│       ├── NfcScreen.h
│       ├── IrScreen.cpp
│       ├── IrScreen.h
│       ├── SettingsScreen.cpp
│       └── SettingsScreen.h
└── include/
    └── Config.h
```

Para simplificar no começo, pode ficar tudo em `main.cpp`. Porém, se o Codex for organizar o projeto, a estrutura modular acima é melhor.

## 10. Configuração central sugerida

Arquivo: `include/Config.h`

```cpp
#pragma once

#define FW_NAME "ESP32 Tool V1"
#define FW_VERSION "0.1.0"

#define PIN_LED_TEST 2

#define PIN_BTN_UP 32
#define PIN_BTN_DOWN 33
#define PIN_BTN_SELECT 25
#define PIN_BTN_BACK 26

#define PIN_I2C_SDA 21
#define PIN_I2C_SCL 22

#define OLED_WIDTH 128
#define OLED_HEIGHT 64
#define OLED_ADDR 0x3C
```

## 11. Regras para o Codex

O Codex deve seguir estas regras:

1. Não inventar hardware que não foi listado.
2. Não alterar pinagem sem justificar.
3. Não usar bibliotecas pesadas sem necessidade.
4. Não misturar tudo sem organização.
5. Não mexer com bateria, TP4056 ou MT3608 em código; isso é fase de hardware.
6. Não assumir que PN532 já está conectado.
7. Implementar primeiro o mínimo funcional.
8. Testar cada módulo separadamente.
9. Manter logs via Serial.
10. Deixar comentários objetivos, não comentários enormes.

## 12. Primeira tarefa recomendada para o Codex

Criar um projeto PlatformIO com:

- `platformio.ini` configurado para `esp32dev`.
- `src/main.cpp` com boot, Serial e Blink.
- `include/Config.h` com pinos principais.
- Estrutura inicial de menu, mesmo que simples.
- Placeholder de OLED se a biblioteca ainda não estiver instalada.

Critério de sucesso:

- Compilar sem erro.
- Subir para o ESP32.
- LED piscar.
- Serial Monitor mostrar logs.

## 13. Segunda tarefa recomendada para o Codex

Adicionar OLED SSD1306.

Critério de sucesso:

- OLED inicializa em `0x3C`.
- Tela mostra:

```txt
ESP32 Tool V1
Boot OK
```

Caso falhe:

- Testar endereço `0x3D`.
- Verificar SDA/SCL.
- Verificar alimentação.
- Rodar scanner I2C.

## 14. Terceira tarefa recomendada para o Codex

Adicionar botões com debounce.

Critério de sucesso:

- Serial mostra botão pressionado.
- OLED atualiza seleção no menu.
- UP/DOWN mudam item.
- SELECT entra.
- BACK volta.

## 15. Roadmap V1

### Etapa A — Base

- [ ] Criar projeto PlatformIO.
- [ ] Configurar ESP32 Dev Module.
- [ ] Testar upload.
- [ ] Testar Serial.
- [ ] Testar LED interno.

### Etapa B — Interface

- [ ] Instalar libs OLED.
- [ ] Inicializar OLED.
- [ ] Criar tela de boot.
- [ ] Criar menu simples.
- [ ] Criar sistema de navegação.

### Etapa C — Entrada

- [ ] Configurar botões com `INPUT_PULLUP`.
- [ ] Implementar debounce.
- [ ] Mostrar eventos no Serial.
- [ ] Integrar botões ao menu.

### Etapa D — Módulos

- [ ] Criar tela placeholder PN532.
- [ ] Criar tela placeholder IR.
- [ ] Criar tela placeholder CC1101 futuro.
- [ ] Preparar arquivos separados para cada módulo.

### Etapa E — Hardware real futuro

- [ ] Testar PN532 com tag própria.
- [ ] Montar driver correto para LED IR.
- [ ] Ajustar MT3608 com multímetro.
- [ ] Testar alimentação com bateria.
- [ ] Migrar de protoboard para placa ilhada na V2.

## 16. Prompt sugerido para usar com Codex

```txt
Leia o arquivo PROTOTIPO_ESP32_V1_CODEX.md inteiro antes de alterar qualquer código.

Crie ou ajuste um projeto PlatformIO para ESP32 seguindo exatamente o escopo da V1.
Implemente somente tarefas objetivas, seguras e independentes de decisão externa.

Prioridade:
1. Projeto compilar.
2. Serial funcionar.
3. Blink funcionar.
4. Config.h com pinagem.
5. Estrutura inicial de menu.
6. OLED somente se as bibliotecas estiverem configuradas corretamente.
7. Botões com INPUT_PULLUP e debounce.

PN532, IR e CC1101 devem começar como telas placeholder.

Ao finalizar, explique:
- quais arquivos foram criados/alterados;
- como compilar;
- como fazer upload;
- como abrir Serial Monitor;
- quais partes ainda estão pendentes;
- quais riscos de hardware precisam ser validados manualmente.
```

## 17. Observações finais

A V1 deve ser tratada como bancada de aprendizado e validação. O projeto só deve avançar para bateria, IR forte, PN532 real e CC1101 depois que a base estiver comprovadamente estável via USB.

O caminho correto é:

```txt
ESP32 via USB -> Blink -> Serial -> OLED -> Botões -> Menu -> PN532 -> IR -> Bateria -> V2 compacta
```
