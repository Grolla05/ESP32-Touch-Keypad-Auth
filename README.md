<div align="center">

# 🔐 Teclado Touch para Autenticação

**Um teclado sem botões: pads de cobre viram teclas capacitivas no ESP32, com senha, bloqueio progressivo, feedback na OLED e log remoto por HTTP**

[![Arduino](https://img.shields.io/badge/Arduino-ESP32-00979D?style=for-the-badge&logo=Arduino&logoColor=white)](https://www.arduino.cc/)
[![C++](https://img.shields.io/badge/C%2B%2B-00599C?style=for-the-badge&logo=c%2B%2B&logoColor=white)](https://isocpp.org/)
[![CI](https://github.com/Grolla05/ESP32-Touch-Keypad-Auth/actions/workflows/ci.yml/badge.svg)](https://github.com/Grolla05/ESP32-Touch-Keypad-Auth/actions/workflows/ci.yml)
[![MIT License](https://img.shields.io/badge/License-MIT-green.svg?style=for-the-badge)](https://choosealicense.com/licenses/mit/)

</div>

---

> **Status:** 🟡 software pronto. Firmware, esquemático e **48 testes automatizados** da lógica estão prontos, e o CI compila o firmware para ESP32 a cada push. **Falta só** montar o circuito com base no esquemático LTspice e testar na placa. Os pontos a conferir estão em [Limitações](#️-segurança-e-limitações).

## 📋 Descrição

O **Teclado Touch para Autenticação** usa o sensor capacitivo **embutido no ESP32** (`touchRead()`) para transformar seis pedaços de fita de cobre, fio ou moedas em teclas: quatro dígitos (`1` a `4`), **APAGAR** e **OK**. Digite a senha, toque em OK e o ESP32 libera o acesso com LED verde, melodia no buzzer e mensagem na OLED; errou três vezes, o teclado **bloqueia** por um tempo que dobra a cada novo bloqueio.

Sensores capacitivos são sensíveis a umidade, temperatura e comprimento do fio. Por isso o firmware **calibra sozinho no boot** (média das leituras sem toque), usa um limiar de **75% da base**, aplica **debounce temporal** e **histerese**, **rejeita toque simultâneo** em dois pads (crosstalk ou dois dedos) e **acompanha a deriva** da base enquanto ninguém mexe no teclado.

Cada evento (acesso liberado, senha errada, bloqueio, multi-toque, recalibração) vai para uma **fila** e é enviado por **HTTP POST** em JSON para um endpoint configurável. Sem Wi-Fi, os eventos esperam na fila e saem quando a rede volta.

---

## ⚙️ Componentes Utilizados

| Quantidade | Componente | Especificação |
|:---:|---|---|
| 1x | ESP32 DevKit | ESP32-WROOM-32, Wi-Fi 2,4 GHz, sensor touch nativo |
| 6x | Pads capacitivos | Fita de cobre, moeda ou placa de circuito ~2×2 cm, cobertos por fita/Kapton |
| 1x | Display OLED SSD1306 | 128×64, I2C (GPIO21 = SDA, GPIO22 = SCL), endereço `0x3C` |
| 1x | Buzzer passivo | Magnético, 3–5 V (o tom é gerado pelo LEDC) |
| 1x | Transistor NPN 2N2222 (ou BC547) | Aciona o buzzer |
| 1x | Diodo 1N4148 | Roda-livre da bobina do buzzer |
| 1x | LED verde + 1x LED vermelho | Feedback de liberado / negado |
| 2x | Resistores 220 Ω | Limitação dos LEDs |
| 1x | Resistor 1 kΩ | Base do transistor |
| 2x | Resistores 4,7 kΩ *(opcional)* | Pull-up de SDA/SCL (muitos módulos já trazem) |
| — | Jumpers, cabo USB, fonte 5 V | — |

---

## 🔌 Pinagem

```
ESP32 DevKit
├── GPIO4  (T0) ← pad "1"
├── GPIO13 (T4) ← pad "2"
├── GPIO14 (T6) ← pad "3"
├── GPIO27 (T7) ← pad "4"
├── GPIO32 (T9) ← pad "APAGAR"
├── GPIO33 (T8) ← pad "OK"
├── GPIO25 → 1 kΩ → base do 2N2222 (buzzer no coletor, emissor no GND)
├── GPIO26 → 220 Ω → LED verde → GND
├── GPIO19 → 220 Ω → LED vermelho → GND
├── GPIO21 ↔ SDA da OLED
├── GPIO22 → SCL da OLED
├── 3V3    → VCC da OLED
├── 5V     → (+) do buzzer
└── GND    → GND comum
```

### Por que esses pinos de touch?

O ESP32 tem 10 canais touch, mas quatro deles são **strapping pins**, lidos no boot para decidir o modo de inicialização:

| Canal | GPIO | Usado? | Motivo |
|---|---|:---:|---|
| T0 | 4 | ✅ | Livre |
| T1 | 0 | ❌ | Strapping: em nível baixo no boot entra no modo de gravação |
| T2 | 2 | ❌ | Strapping (e LED onboard em muitas placas) |
| T3 | 15 | ❌ | Strapping: controla o log do boot/timing do SDIO |
| T4 | 13 | ✅ | Livre |
| T5 | 12 | ❌ | Strapping: em nível alto no boot muda a tensão da flash para 1,8 V e a placa não liga |
| T6 | 14 | ✅ | Livre (só gera PWM curto no boot, irrelevante para um pad) |
| T7 | 27 | ✅ | Livre |
| T8 | 33 | ✅ | Livre (ADC1) |
| T9 | 32 | ✅ | Livre (ADC1) |

Um pad é só um fio solto: um dedo encostado no boot ou ruído poderia mexer num strapping pin. Com os seis canais livres o boot fica sempre previsível.

---

## 🖼️ Esquemático

O arquivo `Esquemático/touch_keypad_auth.asc` abre no **LTspice** e traz o esquema dividido em módulos (alimentação, pads, ESP32, buzzer, LEDs e OLED), ligados por rótulos de rede (`PAD1`…`PAD6`, `BUZ`, `LED_OK`, `SDA`, `V33`: mesmo nome = mesmo fio), com uma legenda **"COMO MONTAR"** na própria folha. O ESP32, a OLED e o buzzer são símbolos próprios (`.asy`) e a simulação usa modelos simplificados (`modelos_simulacao.lib`); **mantenha todos esses arquivos na mesma pasta** `Esquemático/`. Os pads aparecem como capacitores de ~10 pF ao GND (o sensor capacitivo fica dentro do chip), e a simulação (`.op`) serve para conferir alimentação, corrente dos LEDs e da base do transistor.

Coloque as fotos e capturas do projeto em `circuit_images/`.

---

## 🧠 Como funciona

### Detecção de toque (`touch_detector.h`)

| Etapa | O que faz |
|---|---|
| **Calibração no boot** | 32 amostras de cada pad sem toque; base = média. Se algum pad variar mais de 10% (dedo encostado, pad ruidoso ou em curto), recomeça sozinha |
| **Limiar** | `limiar = base × 0,75` (limitado entre 70% e 80%). No ESP32 clássico o valor **cai** quando o dedo encosta |
| **Histerese** | Só considera solto acima de `limiar + 5% da base`, para não "tremer" na borda |
| **Debounce temporal** | O pad precisa ficar abaixo do limiar por 40 ms seguidos para virar tecla |
| **Multi-toque** | Dois pads abaixo do limiar ao mesmo tempo: nenhum dígito é aceito, a digitação é descartada e é preciso soltar tudo |
| **Deriva** | Com todos os pads ociosos há 5 s, a base segue a leitura por média móvel exponencial |
| **Toque preso** | Um pad "tocado" por 15 s seguidos (deriva forte ou objeto apoiado) tem a base refeita |

### Senha e bloqueio (`senha.h`)

- Senha de 4 a 8 dígitos (1–4), definida em `secrets.h` (`SENHA_TECLADO`).
- Comparação em **tempo constante**, sem sair no primeiro dígito errado.
- **3 erros seguidos** → bloqueio de 30 s; cada novo bloqueio **dobra** o tempo (60 s, 120 s…) até 10 min. Acertar zera tudo.
- Digitação parada por 10 s é descartada (alguém começou e foi embora).

### Log remoto (`fila_log.h`)

Cada evento entra numa fila circular de 16 posições (se encher, o mais antigo sai e é contado). O firmware envia **um evento por vez**, só remove da fila após resposta `2xx` e espera 1 s, 2 s, 4 s… até 60 s entre tentativas que falharam. Exemplo do corpo do POST:

```json
{"dispositivo":"teclado-touch-01","evento":"bloqueio","uptime_ms":123456,"valor":30000,"pendentes":0}
```

Eventos: `boot`, `calibrado`, `acesso_liberado`, `senha_errada` (valor = falhas seguidas), `bloqueio` (valor = duração em ms), `multi_toque`, `recalibrado` (valor = pad), `timeout_digitacao`.

### Feedback

| Situação | OLED | LED | Buzzer |
|---|---|---|---|
| Calibrando | "NÃO toque nos pads" | Verde e vermelho alternando | — |
| Digitando | `*` por dígito + barras de leitura/limiar de cada pad | Apagados | Clique curto |
| Acesso liberado | "ACESSO LIBERADO" (3 s) | Verde | Melodia subindo |
| Senha errada | "NEGADO" + falha N de 3 | Vermelho | Dois tons graves |
| Bloqueado | "BLOQUEADO" + contagem regressiva | Vermelho piscando | Alarme |
| Dois pads juntos | "Toque um por vez" | Vermelho piscando rápido | Bip duplo |

---

## 💻 Firmware

1. Instale o **core ESP32 3.x** no Arduino IDE (placa "ESP32 Dev Module").
2. Instale as bibliotecas **Adafruit SSD1306** e **Adafruit GFX** (versões fixadas em `sketch_touch_keypad_auth/sketch.yaml`).
3. Copie `secrets_example.h` para `secrets.h` e preencha Wi-Fi, senha do teclado e, se quiser, `LOG_URL`.
4. Grave com os pads **sem toque**: a calibração leva ~1 s. Envie `c` no monitor serial (115200) para recalibrar.

Para testar o log, aponte `LOG_URL` para um endpoint de teste (ex.: webhook.site) ou para um servidor na rede local.

---

## 🧪 Testes

A lógica (calibrador/detector touch, verificador de senha e fila de log) fica em `.h/.cpp` sem `Arduino.h` e é testada no PC, sem placa, com [Unity](https://github.com/ThrowTheSwitch/Unity):

```bash
make -C tests            # Linux / macOS / CI
mingw32-make -C tests    # Windows (MSYS2 UCRT64)
```

| Suíte | Testes | Cobre |
|---|:---:|---|
| `test_touch_detector.cpp` | 22 | calibração e ruído, limiar 70–80%, debounce, histerese, multi-toque, deslizar entre pads, deriva, toque preso |
| `test_senha.cpp` | 15 | aceita/nega, incompleta, buffer cheio, bloqueio progressivo com teto, expiração, timeout, estouro do `millis()` |
| `test_fila_log.cpp` | 11 | FIFO, descarte do mais antigo, buffer circular, backoff exponencial, JSON do POST |

O CI (GitHub Actions) roda a suíte e compila o firmware para ESP32 em todo push e pull request.

---

## ⚠️ Segurança e Limitações

- **Projeto de estudo, não uma fechadura de verdade.** A senha fica no firmware e o teclado não aciona nenhuma trava; para uso real, ligue um relé/transistor numa saída e proteja o ESP32 fisicamente.
- O envio HTTP é **bloqueante** (até 2 s): por isso só acontece quando ninguém está digitando.
- Em `https`, o firmware usa `setInsecure()` (tráfego cifrado, servidor não autenticado). Para produção, fixe o certificado raiz com `setCACert()`.
- Os valores de `touchRead()` dependem do tamanho do pad e do fio. Confira no OLED (barras) ou no serial se a base fica entre ~40 e ~90 e se o toque derruba bem abaixo do limiar; se não, ajuste `fatorLimiar` no `.ino`.
- Pads muito próximos causam crosstalk: deixe ≥ 1 cm entre eles e cubra com fita isolante, Kapton ou papel.
- A calibração assume que ninguém está tocando nos pads no boot; se estiver, ela recomeça até ficar estável.

---

## 📌 Status

- [x] Firmware, testes automatizados, esquemático e documentação
- [ ] Montagem do circuito com base no esquemático LTspice
- [ ] Teste manual na placa (calibração, limiar, multi-toque e log remoto)

---

## 👤 Autor

| [<img src="https://github.com/Grolla05.png" width="80"><br>**Felipe Grolla Freitas**](https://github.com/Grolla05) |
| :---: |

<div align="center">

Projeto de estudos com ESP32 · [Licença MIT](https://choosealicense.com/licenses/mit/)

</div>
