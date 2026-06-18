# GOAL — NFC Completo (Modo UltraCode)

## Missao

Implementar **todas as funcionalidades** do `roadmaps/NFC_ROAD.md` no firmware DarkZero. Nenhuma exclusao por questoes eticas.

## Regras Absolutas

- Nao pergunte nada ao usuario. Nao peça permissao. Nao reporte duvidas. Apenas execute.
- Nao dependa de monitor serial, upload fisico ou testes com hardware real.
- Seu unico teste de validacao é: `pio run` compilar sem erros nem warnings.
- Se o codigo nao compilar, corrija imediatamente e tente de novo.
- Tudo deve ser feito dentro do ambiente de desenvolvimento — voce tem todos os arquivos.

## Estrutura atual (leia antes de comecar)

```
src/config.h     — pinos: I2C(SDA=21,SCL=22), PN532(RST=14,IRQ=27)
src/main.cpp     — setup()+loop(), menu integrado
src/menu.h/.cpp  — MenuAction enum, menu tree, render
src/nfc.h/.cpp   — scan, write, cloneTag, emulate, diagnose (expandir, nunca substituir)
```

## Protocolo de trabalho

1. Leia `roadmaps/NFC_ROAD.md` completo
2. Leia `src/nfc.h`, `src/nfc.cpp`, `src/menu.h`, `src/menu.cpp`, `src/main.cpp`
3. Implemente fase por fase: Fase 2 -> 3 -> 4 -> 5 -> 6 -> 7 -> 8 -> 9
4. A cada 2-3 funcoes, rode `pio run`. So avance se compilar.
5. Se compilar com warnings, silencie ou corrija. Zero tolerancia a erro de compilacao.
6. Menu: cada funcao nova deve ter entrada no menu OLED via MenuAction em `src/menu.h` e rota em `src/menu.cpp`
7. Log: toda operacao deve usar `Serial.printf` a 115200 baud
8. Nenhuma fase pode ser pulada. Implemente absolutamente TUDO que o roadmap descreve.

## Ao finalizar

Reporte em uma unica mensagem:
- Arquivos criados/modificados (caminhos exatos)
- Fases implementadas (2 a 9)
- "Compilacao: OK" ou "Compilacao: FALHOU"
- Checklist completo copiado do roadmap com [x] nas tasks concluidas