#pragma once
// Copie para secrets.h (ignorado pelo Git) e preencha.
#define WIFI_SSID  "sua-rede-2.4GHz"
#define WIFI_SENHA "sua-senha"

// Senha do teclado: só dígitos 1–4 (pads 1, 2, 3 e 4), de 4 a 8 dígitos.
#define SENHA_TECLADO "1342"

// Log remoto: URL que recebe um HTTP POST com JSON a cada evento.
// Deixe "" para desligar. Para testar, um endpoint de webhook.site ou um servidor local
// (ex.: "http://192.168.0.10:8000/log") serve.
#define LOG_URL    ""
#define LOG_TOKEN  ""                 // opcional: vai no cabeçalho X-Api-Key
#define DISPOSITIVO "teclado-touch-01" // nome do dispositivo no JSON (sem aspas/barras)
