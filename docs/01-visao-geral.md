# 01 — Visão geral

## Objetivo

Montar um teclado de senha **sem nenhum botão mecânico**. O ESP32 tem 10 canais de sensor capacitivo embutidos: um pedaço de fita de cobre, uma moeda ou um fio ligado direto no GPIO já funciona como tecla. O projeto mostra como transformar essa leitura analógica, que muda com umidade, temperatura e tamanho do fio, em teclas confiáveis.

## Como funciona

1. **Boot:** o ESP32 lê os seis pads várias vezes sem ninguém tocar e guarda a média de cada um (a *base*).
2. **Toque:** quando o dedo encosta, a leitura do pad **cai**. Abaixo de 75% da base por 40 ms seguidos, vira tecla.
3. **Senha:** os dígitos `1`–`4` entram num buffer, **APAGAR** limpa e **OK** confere.
4. **Resultado:** acerto acende o LED verde, toca uma melodia e mostra "ACESSO LIBERADO". Erro acende o vermelho. Três erros seguidos bloqueiam o teclado.
5. **Log:** cada evento entra numa fila e é enviado por HTTP POST quando há Wi-Fi e ninguém está digitando.

```mermaid
flowchart LR
    P[6 pads capacitivos] -->|touchRead a cada 20 ms| D[DetectorTouch<br>calibração, limiar,<br>debounce, multi-toque]
    D -->|Pressionou pad| S[VerificadorSenha<br>dígitos, OK, bloqueio]
    D -->|MultiToque| S
    S -->|Aceita / Negada / Bloqueou| F[Feedback<br>OLED, LEDs, buzzer]
    S --> L[FilaLog]
    D -->|Calibrado / Recalibrou| L
    L -->|HTTP POST JSON| N[(Servidor de log)]
```

## O que torna o projeto interessante

- **Recurso exclusivo do ESP32:** o sensor capacitivo é interno ao chip, sem componente extra.
- **Sinal que deriva:** a base muda com o ambiente, então o firmware recalibra sozinho quando o teclado fica parado.
- **Escolha de pinos:** 4 dos 10 canais touch são strapping pins e foram evitados (veja [03](03-hardware-e-esquematico.md)).
- **Segurança básica:** comparação de senha em tempo constante e bloqueio progressivo contra tentativa e erro.
