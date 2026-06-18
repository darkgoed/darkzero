# Roadmap Sub-GHz — CC1101 (315/433/868/915 MHz)

## AINDA NAO FAZER — componente (CC1101 + antena) nao comprado/implementado

Aguardar aquisicao do modulo CC1101 e antena.

---

## Objetivo

Implementar comunicacao Sub-GHz via modulo CC1101 para transmissao, recepcao, captura e replay de sinais RF.

---

## Hardware Pendente

| Componente | Status |
|---|---|
| Modulo CC1101 | Nao comprado |
| Antena 433MHz | Nao comprada |
| Fonte 3.3V para CC1101 | Nao testada |

## Fases (quando hardware estiver disponivel)

- Fase 1: Inicializacao SPI, RX/TX basico
- Fase 2: Captura OOK/FSK, decodificacao PT2262
- Fase 3: Replay, dicionario, brute-force
- Fase 4: Protocolos (Somfy, Keeloq, sensores)
- Fase 5: Jamming, sweep de frequencia
