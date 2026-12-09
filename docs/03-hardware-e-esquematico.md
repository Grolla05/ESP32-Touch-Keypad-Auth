# 03 — Hardware e esquemático

O arquivo [`Esquemático/touch_keypad_auth.asc`](../Esquemático/touch_keypad_auth.asc) abre no **LTspice**. Os blocos vão da esquerda para a direita (fonte → pads → ESP32 → buzzer → LEDs → OLED) e se ligam por rótulos de rede (`PAD1`…`PAD6`, `BUZ`, `LED_OK`, `LED_ERR`, `SDA`, `SCL`, `V33`, `+5V`): mesmo nome = mesmo fio. O ESP32 e a OLED são símbolos próprios (`.asy`) e a simulação usa `modelos_simulacao.lib`; **mantenha todos esses arquivos na mesma pasta**.

![Esquemático](prints/esquematico.png)

## MOD 1 — Fonte

`V1` (5 V) representa o USB e só existe na simulação. Na bancada, o cabo USB alimenta o ESP32, e o regulador da placa gera os 3,3 V da OLED.

## MOD 2 — Pads touch

Cada pad é uma placa metálica ligada direto no GPIO. O sensor do ESP32 carrega e descarrega a capacitância do pad e conta os ciclos: `touchRead()` devolve um número que **cai** quando o dedo encosta (o dedo soma alguns pF ao pad). No esquema, `CP1`…`CP6` (~10 pF ao GND) representam essa capacitância. Valores típicos: ~70–90 sem toque e ~20–45 com toque, dependendo do tamanho do pad e do fio.

### Por que esses pinos de touch?

O ESP32 tem 10 canais touch, mas quatro são **strapping pins**, lidos no boot para decidir o modo de inicialização:

| Canal | GPIO | Usado? | Motivo |
|---|---|:---:|---|
| T0 | 4 | ✅ | Livre |
| T1 | 0 | ❌ | Strapping: em nível baixo no boot entra no modo de gravação |
| T2 | 2 | ❌ | Strapping (e LED onboard em muitas placas) |
| T3 | 15 | ❌ | Strapping: log do boot e timing do SDIO |
| T4 | 13 | ✅ | Livre |
| T5 | 12 | ❌ | Strapping: em nível alto no boot muda a flash para 1,8 V e a placa não liga |
| T6 | 14 | ✅ | Livre (só gera um PWM curto no boot, irrelevante para um pad) |
| T7 | 27 | ✅ | Livre |
| T8 | 33 | ✅ | Livre |
| T9 | 32 | ✅ | Livre |

Um pad é um fio solto: um dedo encostado no boot ou um ruído poderia mexer num strapping pin. Com seis canais livres, o boot fica sempre previsível.

## MOD 3 — ESP32

O símbolo mostra só os pinos usados: seis entradas touch à esquerda e as saídas à direita (`SDA`, `SCL`, `BUZ`, `LED_OK`, `LED_ERR`).

## MOD 4 — Buzzer (NPN)

O buzzer passivo precisa de uma onda quadrada (gerada pelo LEDC do ESP32 com `ledcWriteTone`) e consome mais corrente que um GPIO deve fornecer. Por isso um transistor faz o chaveamento:

- **R3 = 1 kΩ:** `I_B = (3,3 − 0,7) / 1000 ≈ 2,6 mA`. Com β ≥ 50, o 2N2222 aguenta mais de 100 mA no coletor e satura com folga (a bobina pede ~(5 − 0,2) / 42 ≈ 115 mA de pico).
- **R4 + L1:** modelam a bobina do buzzer (~42 Ω, ~10 mH).
- **D1 (1N4148):** quando o transistor corta, a bobina gera um pico de tensão; o diodo dá caminho para essa corrente e protege o transistor.

## MOD 5 — LEDs

`R = (3,3 − V_LED) / I`. Com o LED vermelho (~2 V) e 220 Ω: `(3,3 − 2,0) / 220 ≈ 6 mA`; com o verde (~2,2 V): `≈ 5 mA`. É bem visível e longe do limite do GPIO.

## MOD 6 — OLED

SSD1306 128×64 em I2C (`0x3C`), `SDA` = GPIO21, `SCL` = GPIO22, alimentada em 3,3 V. `R1`/`R2` (4,7 kΩ) são opcionais: a maioria dos módulos já traz pull-up.

## Simulação no LTspice

A folha já tem `.include modelos_simulacao.lib` e `.op` (ponto de operação). No modelo, `BUZ` e `LED_OK` estão em nível alto e `LED_ERR` em nível baixo, para conferir:

| Medida | Esperado |
|---|---|
| `V(v33)` | 3,3 V |
| `I(R3)` (base) | ~2,6 mA |
| `I(R5)` (LED verde) | ~5 mA |
| `I(R6)` (LED vermelho) | ~0 mA |

O sensor capacitivo é interno ao chip e não é simulado: `CP1`…`CP6` estão no esquema para mostrar onde ficam os pads.
