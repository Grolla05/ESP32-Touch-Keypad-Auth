# 05 — Build e ambiente

## Arduino IDE

1. Em *Preferências → URLs adicionais*, adicione `https://espressif.github.io/arduino-esp32/package_esp32_index.json`.
2. Em *Gerenciador de Placas*, instale **esp32 by Espressif Systems**, versão **3.1.1** (qualquer 3.x deve funcionar).
3. Placa: **ESP32 Dev Module**. Partição padrão (o firmware usa ~72% da flash).
4. Instale as bibliotecas abaixo pelo *Gerenciador de Bibliotecas*.

## Bibliotecas (de `sketch_touch_keypad_auth/sketch.yaml`)

| Biblioteca | Versão |
|---|---|
| Adafruit GFX Library | 1.11.11 |
| Adafruit SSD1306 | 2.5.13 |
| Adafruit BusIO | 1.16.2 |

`WiFi`, `HTTPClient`, `WiFiClientSecure` e `Wire` vêm com o core ESP32. O sensor touch usa `touchRead()`, também do core.

## `secrets.h`

Copie `secrets_example.h` para `secrets.h` (ignorado pelo Git) e preencha:

| Define | Para quê |
|---|---|
| `WIFI_SSID`, `WIFI_SENHA` | Rede 2,4 GHz |
| `SENHA_TECLADO` | Senha do teclado: só dígitos `1`–`4`, de 4 a 8 dígitos |
| `LOG_URL` | Endpoint do HTTP POST; `""` desliga o log remoto |
| `LOG_TOKEN` | Opcional, enviado no cabeçalho `X-Api-Key` |
| `DISPOSITIVO` | Nome do teclado no JSON (sem aspas nem barras) |

Para testar o log, use um endpoint de teste (ex.: webhook.site) ou um servidor na rede local, como `python -m http.server` atrás de um pequeno script que aceite POST.

## Upload

1. Conecte o USB, escolha a porta e clique em *Carregar*.
2. **Não encoste nos pads** enquanto a placa reinicia: a calibração leva ~1 s (LEDs alternando).
3. Abra o *Monitor Serial* em 115200 baud: aparecem as bases de cada pad e cada evento do log. Envie `c` para recalibrar.

## Linha de comando (igual ao CI)

```bash
cp sketch_touch_keypad_auth/secrets_example.h sketch_touch_keypad_auth/secrets.h
arduino-cli compile --profile ci sketch_touch_keypad_auth
```

O perfil `ci` do `sketch.yaml` fixa o core e as bibliotecas, e o `arduino-cli` instala tudo sozinho.

## Ajustes no `.ino`

| Constante | Padrão | Quando mexer |
|---|---|---|
| `fatorLimiar` | 0,75 | Toques falhando (suba para 0,80) ou falsos toques (desça para 0,70) |
| `debounceMs` | 40 ms | Toques rápidos perdidos (desça) ou ruído (suba) |
| `ociosoMs` | 5 s | Tempo parado antes de acompanhar a deriva |
| `toquePresoMs` | 15 s | Tempo para refazer a base de um pad "preso" |
| `PINOS_TOUCH` | 4, 13, 14, 27, 32, 33 | Só troque por outros canais touch que não sejam strapping |
