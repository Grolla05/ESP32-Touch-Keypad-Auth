# 02 — Guia de montagem

## Peças

| Qtd | Componente | Especificação |
|:---:|---|---|
| 1 | ESP32 DevKit | ESP32-WROOM-32, Wi-Fi 2,4 GHz |
| 6 | Pads capacitivos | Fita de cobre, moeda ou placa de circuito de ~2×2 cm |
| 1 | Display OLED SSD1306 | 128×64, I2C, endereço `0x3C` |
| 1 | Buzzer passivo | Magnético, 3–5 V |
| 1 | Transistor NPN | 2N2222 ou BC547 |
| 1 | Diodo 1N4148 | Roda-livre da bobina do buzzer |
| 1 | LED verde | 3 ou 5 mm |
| 1 | LED vermelho | 3 ou 5 mm |
| 2 | Resistor 220 Ω | LEDs |
| 1 | Resistor 1 kΩ | Base do transistor |
| 2 | Resistor 4,7 kΩ *(opcional)* | Pull-up de SDA/SCL |
| — | Protoboard, jumpers, fita isolante ou Kapton, cabo USB | — |

## Passo a passo

Siga o esquemático [`Esquemático/touch_keypad_auth.asc`](../Esquemático/touch_keypad_auth.asc) (print em [prints/esquematico.png](prints/esquematico.png)).

1. **ESP32 na protoboard**, deixando uma fileira livre de cada lado.
2. **Trilhos:** ligue o `GND` do ESP32 no trilho azul e o `5V`/`VIN` no trilho vermelho.
3. **OLED:** `VCC` no `3V3`, `GND` no `GND`, `SDA` no `GPIO21`, `SCL` no `GPIO22`.
4. **LED verde:** `GPIO26` → resistor 220 Ω → anodo (perna longa) do LED → catodo no `GND`.
5. **LED vermelho:** `GPIO19` → resistor 220 Ω → anodo → catodo no `GND`.
6. **Transistor:** emissor no `GND`; `GPIO25` → resistor 1 kΩ → base.
7. **Buzzer:** `(+)` no `5V`, `(-)` no coletor do transistor.
8. **Diodo 1N4148:** catodo (faixa) no `5V`, anodo no coletor (em paralelo com o buzzer).
9. **Pads:** cole os seis pads numa base isolante (papelão, acrílico, MDF) com **pelo menos 1 cm** entre eles. Ligue cada um com um fio **curto** (< 20 cm) direto no GPIO, sem resistor:
   - `GPIO4` → pad **1**, `GPIO13` → pad **2**, `GPIO14` → pad **3**, `GPIO27` → pad **4**
   - `GPIO32` → pad **APAGAR**, `GPIO33` → pad **OK**
10. **Cubra os pads** com fita isolante, Kapton ou papel: o toque funciona através da fita e evita choque eletrostático direto no pino.

## Tabela de ligações

| ESP32 | Componente |
|---|---|
| GPIO4 (T0) | Pad "1" |
| GPIO13 (T4) | Pad "2" |
| GPIO14 (T6) | Pad "3" |
| GPIO27 (T7) | Pad "4" |
| GPIO32 (T9) | Pad "APAGAR" |
| GPIO33 (T8) | Pad "OK" |
| GPIO25 | 1 kΩ → base do 2N2222 |
| GPIO26 | 220 Ω → LED verde |
| GPIO19 | 220 Ω → LED vermelho |
| GPIO21 | SDA da OLED |
| GPIO22 | SCL da OLED |
| 3V3 | VCC da OLED |
| 5V / VIN | (+) do buzzer, catodo do 1N4148 |
| GND | GND comum |

## Checklist antes de ligar

- [ ] Nenhum pad ligado em GPIO0, 2, 12 ou 15
- [ ] Polaridade dos LEDs (perna longa no lado do resistor)
- [ ] Faixa do diodo voltada para o 5V
- [ ] Emissor do transistor no GND
- [ ] OLED no 3V3, **não** no 5V
- [ ] Pads separados e cobertos
- [ ] Ninguém encostando nos pads quando ligar (a calibração leva ~1 s)
