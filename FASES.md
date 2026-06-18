# Fases do Prototipo ESP32 Tool V1

## Estado atual

Data do checkpoint: 2026-06-15

Estamos na fase de base e interface inicial do prototipo V1.

O ESP32 foi reconhecido no PC como `COM3`:

```txt
USB-Enhanced-SERIAL CH9102 (COM3)
```

O firmware atual compila, grava no ESP32 e executa:

- Blink no LED da placa usando `GPIO 2`.
- Logs via Serial em `115200`.
- OLED SSD1306 I2C inicializado em `0x3C`.
- Menu no OLED.
- Navegacao temporaria por Serial, porque os botoes fisicos ainda nao estao disponiveis.
- Telas placeholder para PN532 e IR.

## Checkpoints concluidos

- [x] Ler `PROTOTIPO_ESP32_V1_CODEX.md`.
- [x] Criar projeto PlatformIO.
- [x] Configurar placa `esp32dev`.
- [x] Fixar porta de upload/monitor em `COM3`.
- [x] Criar `platformio.ini`.
- [x] Criar `include/Config.h` com pinagem principal.
- [x] Criar `src/main.cpp`.
- [x] Compilar firmware base.
- [x] Fazer upload para o ESP32.
- [x] Confirmar LED piscando.
- [x] Confirmar Serial Monitor com logs.
- [x] Conectar OLED via jumpers.
- [x] Validar OLED em `0x3C`.
- [x] Mostrar menu no OLED.
- [x] Adicionar controle temporario por Serial.
- [x] Adicionar telas basicas/placeholder por item do menu.

## Ligacoes validadas

### OLED SSD1306 I2C

```txt
OLED GND      -> ESP32 GND
OLED VDD/VCC  -> ESP32 3V3
OLED SDA      -> ESP32 D21 / GPIO21
OLED SCK/SCL  -> ESP32 D22 / GPIO22
```

Resultado validado na Serial:

```txt
OLED initialized at 0x3C
```

## Comandos uteis

Compilar:

```powershell
pio run
```

Gravar no ESP32:

```powershell
pio run --target upload
```

Abrir monitor serial:

```powershell
pio device monitor --port COM3 --baud 115200
```

Controles temporarios pelo Serial Monitor:

```txt
u = sobe
d = desce
s = seleciona
b = volta
```

## Fase atual

### Fase A - Base

- [x] ESP32 via USB.
- [x] Blink.
- [x] Serial.
- [x] Upload PlatformIO.

Status: concluida.

### Fase B - Interface OLED

- [x] Instalar bibliotecas OLED.
- [x] Inicializar OLED SSD1306.
- [x] Validar endereco `0x3C`.
- [x] Criar tela/menu inicial.
- [x] Navegar menu por Serial temporariamente.

Status: concluida para prototipo inicial.

### Fase C - Entrada por botoes

- [ ] Comprar/separar 4 botoes fisicos.
- [ ] Ligar botoes com `INPUT_PULLUP`.
- [ ] Implementar leitura fisica dos botoes.
- [ ] Implementar debounce.
- [ ] Integrar botoes reais ao mesmo menu usado pelo Serial.

Pinagem planejada:

```txt
UP     -> D32 / GPIO32 -> botao -> GND
DOWN   -> D33 / GPIO33 -> botao -> GND
SELECT -> D25 / GPIO25 -> botao -> GND
BACK   -> D26 / GPIO26 -> botao -> GND
```

Status: pendente por falta de botoes.

## Proximos checkpoints

### Checkpoint 1 - Botoes fisicos

- [ ] Conectar um botao primeiro em `D32`.
- [ ] Confirmar no Serial quando o botao UP for pressionado.
- [ ] Conectar os outros botoes.
- [ ] Testar navegacao completa sem usar Serial.

### Checkpoint 2 - Organizar codigo

- [ ] Separar codigo em arquivos menores.
- [ ] Criar gerenciador de display.
- [ ] Criar gerenciador de botoes.
- [ ] Criar estrutura de telas/apps.

Essa organizacao deve ser feita depois que a navegacao com botoes estiver validada.

### Checkpoint 3 - PN532

- [ ] Confirmar modulo PN532 disponivel.
- [ ] Confirmar modo I2C no modulo.
- [ ] Confirmar tensao segura do modulo.
- [ ] Ligar PN532 no mesmo barramento I2C do OLED.
- [ ] Testar leitura de tag.

Ligacao planejada:

```txt
PN532 VCC -> 3V3
PN532 GND -> GND
PN532 SDA -> GPIO21
PN532 SCL -> GPIO22
```

### Checkpoint 4 - IR seguro

- [ ] Nao ligar LED IR forte direto no GPIO.
- [ ] Comprar/separar transistor ou MOSFET adequado.
- [ ] Usar resistor correto no LED.
- [ ] Testar primeiro com LED comum e resistor, se necessario.

Status atual: apenas placeholder no menu.

### Checkpoint 5 - Alimentacao por bateria

- [ ] Nao usar bateria ainda.
- [ ] Medir saida do MT3608 com multimetro antes de ligar no ESP32.
- [ ] Validar TP4056 com protecao.
- [ ] Testar alimentacao so depois da base estar estavel.

Status atual: somente USB.

## Riscos e cuidados

- Nao ligar `VDD/VCC` do OLED em `VIN/5V` nesta fase; usar `3V3`.
- Nao usar GPIO 6 a 11.
- Evitar GPIO 0, 12 e 15 sem necessidade.
- Nao ligar LED IR de alta corrente direto em GPIO.
- Nao alimentar ESP32 por bateria/MT3608 sem medir tensao antes.
- Manter PN532 e IR como placeholders ate validar hardware.
- Projeto sem restricoes de implementacao.

## Retomada rapida

Quando voltar:

1. Conectar ESP32 no USB.
2. Confirmar que aparece como `COM3`.
3. Rodar:

```powershell
pio device monitor --port COM3 --baud 115200
```

4. Testar menu por Serial com `u`, `d`, `s`, `b`.
5. Se houver botoes fisicos, iniciar pelo botao `UP` em `D32 -> botao -> GND`.



