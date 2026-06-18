# Roadmap Sistema de Alimentacao — Bateria + Power Management

## AINDA NAO FAZER — componentes (bateria 18650, TP4056, MT3608) nao implementados

Aguardar fase de hardware com bateria, carregador e step-up montados e testados.

---

## Objetivo

Implementar alimentacao portatil com bateria 18650, carregamento via TP4056 e gerenciamento de energia.

---

## Hardware Pendente

| Componente | Status |
|---|---|
| Bateria 18650 Samsung | Disponivel, nao conectada |
| TP4056 USB-C | Disponivel, nao montado |
| MT3608 Step-Up | Disponivel, nao ajustado |
| Chave liga/desliga | Disponivel, nao conectada |

## Fases (quando hardware estiver montado)

- Fase 1: Validacao em bancada (medir tensoes, ajustar MT3608)
- Fase 2: Monitoramento ADC, percentual bateria no OLED
- Fase 3: Deep sleep, wake por botao, perfis de energia
- Fase 4: Deteccao de carga, protecao descarga profunda
