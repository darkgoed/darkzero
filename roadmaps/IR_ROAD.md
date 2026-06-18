# Roadmap IR — LED Infravermelho (38kHz)

## AINDA NAO FAZER — componente (LED IR + transistor/MOSFET) nao implementado

Aguardar montagem do circuito com transistor/MOSFET para LED IR de alta potencia.

---

## Objetivo

Implementar funcoes de transmissao IR para controle de dispositivos via protocolo NEC e expansao para outros protocolos.

---

## Fase 1 — Base (parcial)

- [x] PWM no GPIO26 com carrier 38kHz
- [x] Envio de pulsos NEC
- [x] Comandos fixos: Power, Vol+, Vol-
- [ ] Driver com transistor/MOSFET para LED IR de alta potencia

## Fase 2 — Expansao

- [ ] Dicionario NEC para TVs, AC, som, projetor
- [ ] Brute-force IR (varrer 256x256 codigos)
- [ ] Circuito receptor TSOP38238
- [ ] Captura e replay
- [ ] Protocolos Sony SIRC, RC5, RC6, Samsung

## Fase 3 — Automacao

- [ ] Cenas programaveis
- [ ] Gatilhos NFC (ao ler tag, disparar IR)
- [ ] Jamming IR (carrier continua)
