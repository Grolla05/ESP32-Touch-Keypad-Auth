<div align="center">

<img src="docs/prints/esquematico.png" alt="Esquemático do Teclado Touch para Autenticação" width="720">

# Teclado Touch para Autenticação

**Teclado de senha sem botões: pads de cobre viram teclas no sensor capacitivo nativo do ESP32, com bloqueio, OLED e log remoto.**

[![CI](https://github.com/Grolla05/ESP32-Touch-Keypad-Auth/actions/workflows/ci.yml/badge.svg)](https://github.com/Grolla05/ESP32-Touch-Keypad-Auth/actions/workflows/ci.yml)
![ESP32](https://img.shields.io/badge/placa-ESP32-red)
![Arduino](https://img.shields.io/badge/framework-Arduino%20(C%2B%2B)-teal)
![LTspice](https://img.shields.io/badge/esquem%C3%A1tico-LTspice-blue)
[![Licença MIT](https://img.shields.io/badge/licen%C3%A7a-MIT-green)](LICENSE)

[**🔌 Esquemático**](Esquemático/touch_keypad_auth.asc) · [**📖 Documentação**](docs/README.md) · [**🛠️ Guia de montagem**](docs/02-guia-de-montagem.md)

</div>

---

## 👋 Bem-vindo

O **Teclado Touch para Autenticação** troca botões físicos por seis pads capacitivos (dígitos `1`–`4`, **APAGAR** e **OK**) lidos com `touchRead()`, um recurso que o ESP32 tem e o Arduino UNO não. Digite a senha e o ESP32 libera o acesso com LED, buzzer e OLED. Errou três vezes, o teclado bloqueia, e cada evento vai para um servidor por HTTP POST. É o projeto #12 do roadmap **ESP32 Projects**.

## 📸 Telas

| Esquemático (LTspice) | Digitando a senha |
| :---: | :---: |
| ![Esquemático](docs/prints/esquematico.png) | ![Tela de digitação](docs/prints/oled_digitando.png) |
| **Acesso liberado** | **Bloqueado após 3 erros** |
| ![Acesso liberado](docs/prints/oled_liberado.png) | ![Teclado bloqueado](docs/prints/oled_bloqueado.png) |
| **Dois pads ao mesmo tempo** | |
| ![Multi-toque rejeitado](docs/prints/oled_multitoque.png) | |

> Todos os prints estão em [docs/prints/](docs/prints/). As telas da OLED são ilustrativas (geradas por `tools/oled_preview.py`). Fotos da montagem real ficam em [circuit_images/](circuit_images/) (pendente).

## ✨ Destaques

- **Calibração automática** no boot e limiar em `75%` da base, com histerese e debounce de `40 ms`
- **Rejeita toque em dois pads** ao mesmo tempo (crosstalk ou dois dedos)
- **Acompanha a deriva** de umidade e temperatura enquanto ninguém usa o teclado
- **Bloqueio progressivo**: 3 erros bloqueiam por `30 s`, e o tempo dobra a cada novo bloqueio (até 10 min)
- **Log remoto** por `HTTP POST` em JSON, com fila e nova tentativa quando o Wi-Fi cai
- Lógica separada do hardware, com **48 testes** automatizados (Unity) e CI que compila o firmware

## 🚀 Começar

**Montar:** siga o esquemático e o passo a passo em [docs/02-guia-de-montagem.md](docs/02-guia-de-montagem.md).

**Gravar:** copie `sketch_touch_keypad_auth/secrets_example.h` para `secrets.h`, abra `sketch_touch_keypad_auth/sketch_touch_keypad_auth.ino` no Arduino IDE (placa *ESP32 Dev Module*, core 3.x) e envie, sem encostar nos pads. Bibliotecas e versões em [docs/05-build-e-ambiente.md](docs/05-build-e-ambiente.md).

**Testar no PC:** `make -C tests` (Linux/CI) ou `mingw32-make -C tests` (Windows/MSYS2).

## 📚 Documentação

Toda a parte técnica está em [**docs/**](docs/README.md): [visão geral](docs/01-visao-geral.md), [guia de montagem](docs/02-guia-de-montagem.md), [hardware e esquemático](docs/03-hardware-e-esquematico.md), [arquitetura do firmware](docs/04-arquitetura.md), [build e ambiente](docs/05-build-e-ambiente.md), [testes](docs/06-testes.md), [solução de problemas](docs/07-solucao-de-problemas.md) e [como contribuir](docs/09-contribuindo.md).

## 👥 Autor

| [<img src="https://github.com/Grolla05.png" width="80"><br>**Felipe Grolla Freitas**](https://github.com/Grolla05) |
| :---: |

<div align="center">

Parte do portfólio **ESP32 Projects** · [Licença MIT](LICENSE)

</div>
