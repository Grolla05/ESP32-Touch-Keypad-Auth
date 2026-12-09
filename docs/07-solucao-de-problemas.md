# 07 — Solução de problemas

| Sintoma | Causa provável | Solução |
|---|---|---|
| Fica em "Calibrando..." para sempre | Alguém encostando num pad, pad ruidoso ou fio em curto com o GND | Solte os pads, encurte os fios, confira se nenhum pad encosta no GND. O serial mostra quantas vezes recomeçou |
| A placa não liga ou não grava | Pad ligado num strapping pin (GPIO0, 2, 12 ou 15) | Use só os pinos da tabela em [03](03-hardware-e-esquematico.md) |
| Toque não registra | Limiar baixo demais para o seu pad (dedo não derruba a leitura abaixo de 75%) | Veja as barras na OLED; suba `fatorLimiar` para 0,80 ou aumente o pad |
| Teclas "fantasmas" | Fio longo, pads grandes ou perto de fonte de ruído | Desça `fatorLimiar` para 0,70, encurte os fios, cubra os pads |
| "Dois pads juntos!" com um dedo só | Pads próximos demais (crosstalk) ou fios correndo lado a lado | Afaste os pads ≥ 1 cm e separe os fios |
| Pad para de responder depois de um tempo | Deriva forte; o pad foi recalibrado como "preso" com o dedo em cima | Envie `c` no serial ou reinicie sem tocar nos pads |
| "BLOQUEADO" não sai | Bloqueio progressivo: cada bloqueio dobra o tempo (até 10 min) | Espere a contagem; acertar a senha depois zera o nível |
| OLED apagada | Fios SDA/SCL trocados ou endereço diferente de `0x3C` | Confira GPIO21/22 e o endereço do módulo |
| Buzzer mudo | Buzzer ativo no lugar de passivo, ou transistor invertido | Use buzzer passivo; confira emissor no GND e coletor no (-) do buzzer |
| Buzzer muito fraco | Buzzer ligado no 3V3 | Ligue o (+) do buzzer no 5V |
| LEDs invertidos | Verde no GPIO19 e vermelho no GPIO26 | Verde no GPIO26, vermelho no GPIO19 |
| Log não chega no servidor | `LOG_URL` vazia, Wi-Fi caído ou endpoint respondendo erro | Confira o serial: `[log] POST falhou (código)`; o evento fica na fila e tenta de novo |
| Contador de fila na OLED só sobe | Servidor fora do ar | Os eventos esperam na fila (16 no máximo, o mais antigo sai) |
| Toques perdidos durante o envio do log | `HTTPClient` bloqueia até 2 s | O envio já espera ninguém estar digitando; reduza `HTTP_TIMEOUT_MS` se precisar |
