# 06 — Testes

A lógica do teclado (detector touch, senha e fila de log) é testada no PC, sem placa, com [Unity](https://github.com/ThrowTheSwitch/Unity) vendorizado em `tests/vendor/unity/`.

## Como rodar

```bash
make -C tests            # Linux / macOS / CI
mingw32-make -C tests    # Windows (MSYS2 UCRT64)
```

O `Makefile` compila cada `tests/test_*.cpp` junto com todos os `.cpp` de `sketch_touch_keypad_auth/` (com `-Wall -Wextra -Werror`) e roda os binários. Qualquer falha interrompe com erro.

## O que é testado

| Suíte | Testes | Cobre |
|---|:---:|---|
| `test_touch_detector.cpp` | 22 | média da calibração, reinício por ruído e por pad em curto, limiar 75% e limites 70–80%, debounce, pulso curto ignorado, soltar, histerese na borda, multi-toque (aviso único, exige soltar tudo, cancela toque confirmado), deslizar entre pads, deriva para cima e para baixo, deriva não aprende durante toque, ociosidade, toque preso, recalibrar, limite de pads |
| `test_senha.cpp` | 15 | aceita, nega, prefixo e senha maior, incompleta não conta falha, apagar, buffer cheio, 3 erros bloqueiam, entrada ignorada no bloqueio, expiração, bloqueio progressivo com teto, acerto zera tudo, timeout de digitação, estouro do `millis()`, senha vazia |
| `test_fila_log.cpp` | 11 | fila vazia, FIFO, `frente()` não remove, descarte do mais antigo, volta do buffer circular, backoff exponencial com teto, espera entre tentativas, JSON exato, buffer pequeno, nome com aspas, nomes dos eventos |
| **Total** | **48** | |

Rede, OLED, buzzer e o `touchRead()` real ficam fora: são testados à mão na placa.

## CI

`.github/workflows/ci.yml` roda em todo push e pull request:

1. **Testes unitários (host):** `make -C tests` no Ubuntu.
2. **Compilar firmware (ESP32):** copia `secrets_example.h` para `secrets.h` e roda `arduino-cli compile --profile ci`.

## Como adicionar um teste

1. Abra (ou crie) `tests/test_<modulo>.cpp`.
2. Escreva uma função `void test_algo()` usando `TEST_ASSERT_*`.
3. Registre com `RUN_TEST(test_algo);` no `main()`.
4. Rode `mingw32-make -C tests`. Arquivo novo `test_*.cpp` é descoberto sozinho pelo `Makefile`.

Exemplo, no detector touch:

```cpp
void test_toque_respeita_debounce() {
  DetectorTouch d(cfgPadrao());
  uint32_t t = calibra(d);
  uint32_t l[N];
  leituras(l, 1);                       // pad 1 com toque
  TEST_ASSERT_EQUAL(TipoEventoTouch::Nenhum, d.atualiza(l, t).tipo);
  TEST_ASSERT_EQUAL(TipoEventoTouch::Pressionou, d.atualiza(l, t + 30).tipo);
}
```
