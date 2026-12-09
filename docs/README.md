# Documentação do Teclado Touch para Autenticação

Bem-vindo à documentação do **Teclado Touch para Autenticação**, o teclado de senha com ESP32 que usa pads capacitivos no lugar de botões. Cada arquivo trata de um assunto e pode ser lido sozinho, mas a ordem numérica vai do "o que é" ao "como mexer no código".

> **Fonte da verdade:** o código em `sketch_touch_keypad_auth/`, os testes em `tests/` e o esquemático em `Esquemático/`. Se algo aqui divergir deles, o código vale, e esta documentação deve ser corrigida.

---

## Por onde começar

| Quem é você | O que quer | Leia, nesta ordem |
| --- | --- | --- |
| Quem vai montar | Montar e gravar o teclado | [01](01-visao-geral.md) → [02](02-guia-de-montagem.md) → [05](05-build-e-ambiente.md) → [07](07-solucao-de-problemas.md) |
| Estudante de eletrônica | Entender o sensor touch, o driver do buzzer e a simulação | [03](03-hardware-e-esquematico.md) |
| Desenvolvedor | Alterar o firmware e os testes | [04](04-arquitetura.md) → [06](06-testes.md) → [09](09-contribuindo.md) |

---

## Mapa dos módulos

| # | Módulo | Do que trata |
| --- | --- | --- |
| 01 | [Visão geral](01-visao-geral.md) | Objetivo, fluxo de uma tentativa de senha e diagrama |
| 02 | [Guia de montagem](02-guia-de-montagem.md) | Peças, passo a passo na protoboard, tabela de ligações e checklist |
| 03 | [Hardware e esquemático](03-hardware-e-esquematico.md) | Escolha dos pinos touch, cada bloco do esquemático, cálculos e simulação |
| 04 | [Arquitetura do firmware](04-arquitetura.md) | Detector touch, senha e bloqueio, fila de log, telas e feedback |
| 05 | [Build e ambiente](05-build-e-ambiente.md) | Arduino IDE, core, bibliotecas, `secrets.h`, log remoto, `arduino-cli` |
| 06 | [Testes](06-testes.md) | O que é testado, como rodar, CI e como adicionar teste |
| 07 | [Solução de problemas](07-solucao-de-problemas.md) | Sintoma → causa → solução |
| 09 | [Como contribuir](09-contribuindo.md) | Branch, pull request e checklist |
