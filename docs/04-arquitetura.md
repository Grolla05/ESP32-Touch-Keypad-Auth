# 04 — Arquitetura do firmware

## Módulos

A lógica fica em `.h/.cpp` em C++ puro, **sem `Arduino.h`**: o tempo entra como parâmetro (`uint32_t agora`) e as leituras entram como números. Assim tudo roda nos testes do PC. O `.ino` só lê os pads, desenha, toca o buzzer e faz o HTTP POST.

| Arquivo | Responsabilidade |
|---|---|
| `touch_detector.h/.cpp` | `DetectorTouch`: calibração, limiar, histerese, debounce, multi-toque, deriva, toque preso |
| `senha.h/.cpp` | `VerificadorSenha`: dígitos, confirmação em tempo constante, bloqueio progressivo, timeout |
| `fila_log.h/.cpp` | `FilaLog` (buffer circular), `BackoffEnvio` e `formataJson()` |
| `sketch_touch_keypad_auth.ino` | Hardware (`touchRead`, LEDC, LEDs, OLED), Wi-Fi, HTTP e telas |

## Detecção de toque (`touch_detector.h`)

| Etapa | O que faz |
|---|---|
| **Calibração no boot** | 32 amostras de cada pad sem toque; base = média. Se algum pad variar mais de 10% (dedo encostado, ruído ou curto), recomeça sozinha |
| **Limiar** | `limiar = base × 0,75` (limitado entre 0,70 e 0,80) |
| **Histerese** | Só considera solto acima de `limiar + 5% da base`, para não "tremer" na borda |
| **Debounce temporal** | O pad precisa ficar abaixo do limiar por 40 ms seguidos para virar tecla |
| **Multi-toque** | Dois pads abaixo do limiar ao mesmo tempo: nenhum dígito é aceito, a digitação é descartada e é preciso soltar tudo |
| **Deriva** | Com todos os pads ociosos há 5 s, a base segue a leitura por média móvel exponencial (`base += (leitura − base) / 64`) |
| **Toque preso** | Um pad "tocado" por 15 s seguidos (deriva forte ou objeto apoiado) tem a base refeita com a leitura atual |

Eventos devolvidos por `atualiza()`: `CalibracaoConcluida`, `Pressionou`, `Soltou`, `MultiToque`, `Recalibrou`.

## Senha e bloqueio (`senha.h`)

- Senha de 4 a 8 dígitos (`1`–`4`), definida em `secrets.h` (`SENHA_TECLADO`).
- `confirmar()` compara sempre os 8 bytes, sem sair no primeiro erro (**tempo constante**).
- **3 erros seguidos** → bloqueio de 30 s; cada novo bloqueio **dobra** (60 s, 120 s…) até 10 min. Acertar zera falhas e nível.
- Senha incompleta (menos de 4 dígitos) não conta como erro.
- Digitação parada por 10 s é descartada.
- Funciona com o estouro do `millis()` (49 dias), porque compara diferenças de tempo.

## Log remoto (`fila_log.h`)

Cada evento entra numa fila circular de 16 posições; se encher, o mais antigo sai e é contado em `descartados()`. O firmware envia **um evento por vez**, só remove da fila após resposta `2xx` e espera 1 s, 2 s, 4 s… até 60 s entre tentativas que falharam.

```json
{"dispositivo":"teclado-touch-01","evento":"bloqueio","uptime_ms":123456,"valor":30000,"pendentes":0}
```

| Evento | `valor` |
|---|---|
| `boot` | 0 |
| `calibrado` | quantas vezes a calibração recomeçou |
| `acesso_liberado` | 0 |
| `senha_errada` | falhas seguidas |
| `bloqueio` | duração do bloqueio em ms |
| `multi_toque` | 0 |
| `recalibrado` | índice do pad |
| `timeout_digitacao` | 0 |

O `HTTPClient` é bloqueante (até 2 s), então o envio só acontece quando ninguém está digitando. Em `https`, o firmware usa `setInsecure()` (tráfego cifrado, servidor não autenticado); para produção, fixe o certificado raiz com `setCACert()`.

## Laço principal

```
loop():
  garantirWiFi()             # reconecta a cada 10 s, sem bloquear
  a cada 20 ms: amostraPads() # touchRead x6 -> DetectorTouch -> eventos
  'c' no serial -> recalibra
  atualizaTela()             # volta para "digitando" quando a mensagem expira
  atualizaSom()              # sequência de notas sem delay()
  atualizaLeds()
  enviaLog()                 # no máximo 1 POST por vez
  a cada 80 ms: desenhar()
```

## Telas e feedback

| Situação | OLED | LED | Buzzer |
|---|---|---|---|
| Calibrando | "NAO toque nos pads" | Verde e vermelho alternando | — |
| Digitando | `*` por dígito + barras de leitura/limiar de cada pad | Apagados | Clique curto |
| Acesso liberado | "ACESSO LIBERADO" (3 s) | Verde | Melodia subindo |
| Senha errada | "NEGADO" + falha N de 3 | Vermelho | Dois tons graves |
| Bloqueado | "BLOQUEADO" + contagem regressiva | Vermelho piscando | Alarme |
| Dois pads juntos | "Toque um por vez" | Vermelho piscando rápido | Bip duplo |

As barras na parte de baixo da tela mostram, para cada pad, `leitura / base` (altura) e o limiar (linha). Servem para conferir a calibração na bancada.
