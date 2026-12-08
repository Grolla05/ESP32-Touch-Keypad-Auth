/*
 * Teclado Touch para Autenticação — ESP32 + pads capacitivos + OLED SSD1306
 * Autor: Felipe Grolla
 *
 * Pads capacitivos (fio, fita de cobre ou moeda ligados direto no GPIO):
 *   GPIO4  (T0) -> pad "1"          GPIO13 (T4) -> pad "2"
 *   GPIO14 (T6) -> pad "3"          GPIO27 (T7) -> pad "4"
 *   GPIO32 (T9) -> pad "APAGAR"     GPIO33 (T8) -> pad "OK"
 *   Pinos touch EVITADOS de propósito: GPIO0 (T1), GPIO2 (T2), GPIO15 (T3) e
 *   GPIO12 (T5) são strapping pins (boot/flash): um pad encostado no boot pode
 *   impedir a placa de ligar, e o GPIO12 em nível alto muda a tensão da flash.
 *
 *   GPIO25 -> base do NPN (1 kΩ) que aciona o buzzer passivo
 *   GPIO26 -> LED verde (220 Ω)     GPIO19 -> LED vermelho (220 Ω)
 *   GPIO21 -> SDA da OLED           GPIO22 -> SCL da OLED
 *
 * Lógica testável fica em .h/.cpp sem Arduino.h (tests/):
 *   touch_detector.h  calibração, limiar 75% da base, debounce, multi-toque, deriva
 *   senha.h           senha + bloqueio progressivo + timeout de digitação
 *   fila_log.h        fila do log remoto, backoff e JSON do POST
 * Este .ino só lê os pads, desenha, toca o buzzer e faz o HTTP POST.
 * Credenciais: copie secrets_example.h para secrets.h e preencha.
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"
#include "touch_detector.h"
#include "senha.h"
#include "fila_log.h"

#define OLED_LARGURA   128
#define OLED_ALTURA     64
#define OLED_ENDERECO 0x3C

const uint8_t PIN_SDA      = 21;
const uint8_t PIN_SCL      = 22;
const uint8_t PIN_BUZZER   = 25;
const uint8_t PIN_LED_OK   = 26;
const uint8_t PIN_LED_ERRO = 19;

// Ordem dos pads: 4 dígitos + APAGAR + OK.
const uint8_t NUM_PADS = 6;
const uint8_t PINOS_TOUCH[NUM_PADS] = {4, 13, 14, 27, 32, 33};
const char    ROTULOS[NUM_PADS]     = {'1', '2', '3', '4', '<', '#'};
const uint8_t PAD_APAGAR = 4;
const uint8_t PAD_OK     = 5;

#define AMOSTRA_MS        20UL    // leitura dos pads a cada 20 ms (50 Hz)
#define FRAME_MS          80UL
#define WIFI_RETRY_MS  10000UL
#define LIBERADO_MS     3000UL    // tempo com "ACESSO LIBERADO" na tela e LED verde
#define NEGADO_MS       1500UL
#define HTTP_TIMEOUT_MS 2000

// Tipos declarados antes de qualquer função (o Arduino gera protótipos no topo).
enum class Tela : uint8_t { Calibrando, Digitando, Liberado, Negado, Bloqueado, MultiToque };
struct Nota { uint16_t freq; uint16_t ms; };

Adafruit_SSD1306 display(OLED_LARGURA, OLED_ALTURA, &Wire, -1);

ConfigTouch cfgTouch() {
  ConfigTouch c;
  c.numPads = NUM_PADS;
  c.amostrasCalib = 32;       // 32 x 20 ms = ~0,6 s de calibração
  c.fatorLimiar = 0.75f;
  c.histerese = 0.05f;
  c.ruidoMaxCalib = 0.10f;
  c.debounceMs = 40;
  c.ociosoMs = 5000;
  c.alfaDerivaShift = 6;
  c.toquePresoMs = 15000;
  return c;
}

DetectorTouch touch(cfgTouch());
VerificadorSenha senha(SENHA_TECLADO);
FilaLog filaLog;
BackoffEnvio backoff(1000, 60000);

uint32_t leituras[NUM_PADS];
uint32_t ultimaAmostra = 0, ultimoFrame = 0, ultimaTentativaWiFi = 0;

Tela tela = Tela::Calibrando;
uint32_t telaDesde = 0;
uint8_t ultimasFalhas = 0;

void mudaTela(Tela t) {
  tela = t;
  telaDesde = millis();
}

void registra(TipoLog tipo, uint32_t valor) {
  RegistroLog r;
  r.ms = millis();
  r.tipo = tipo;
  r.valor = valor;
  filaLog.adiciona(r);
  Serial.printf("[log] %s valor=%lu (fila=%u)\n", nomeTipoLog(tipo), (unsigned long)valor,
                filaLog.tamanho());
}

// ---------- Buzzer não bloqueante (sequência de notas) ----------
const Nota SOM_TECLA[]    = {{2400, 30}};
const Nota SOM_OK[]       = {{1800, 80}, {0, 40}, {2400, 80}, {0, 40}, {3000, 160}};
const Nota SOM_ERRO[]     = {{400, 250}, {0, 60}, {300, 350}};
const Nota SOM_BLOQUEIO[] = {{300, 150}, {0, 80}, {300, 150}, {0, 80}, {300, 150}, {0, 80}, {200, 600}};
const Nota SOM_MULTI[]    = {{900, 60}, {0, 40}, {900, 60}};

const Nota* somAtual = nullptr;
uint8_t somTam = 0, somIdx = 0;
uint32_t notaDesde = 0;

#define toca(som) tocaSom(som, sizeof(som) / sizeof(som[0]))
void tocaSom(const Nota* s, uint8_t n) {
  somAtual = s;
  somTam = n;
  somIdx = 0;
  notaDesde = millis();
  ledcWriteTone(PIN_BUZZER, s[0].freq);
}

void atualizaSom() {
  if (!somAtual) return;
  if (millis() - notaDesde < somAtual[somIdx].ms) return;
  if (++somIdx >= somTam) {
    somAtual = nullptr;
    ledcWriteTone(PIN_BUZZER, 0);
    return;
  }
  notaDesde = millis();
  ledcWriteTone(PIN_BUZZER, somAtual[somIdx].freq);
}

// ---------- Wi-Fi e log remoto ----------
void garantirWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  if (ultimaTentativaWiFi != 0 && millis() - ultimaTentativaWiFi < WIFI_RETRY_MS) return;
  ultimaTentativaWiFi = millis();
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_SENHA);
}

// Envia no máximo um evento por chamada. O HTTPClient é bloqueante (até HTTP_TIMEOUT_MS),
// então só envia quando ninguém está digitando, para não perder toques.
void enviaLog() {
  if (sizeof(LOG_URL) <= 1) return;  // LOG_URL "" = log remoto desligado
  if (filaLog.vazia() || WiFi.status() != WL_CONNECTED) return;
  if (senha.digitados() > 0 || touch.tocado(PAD_OK)) return;
  if (!backoff.podeTentar(millis())) return;

  RegistroLog r;
  filaLog.frente(r);
  char corpo[192];
  if (formataJson(r, DISPOSITIVO, filaLog.tamanho() - 1, corpo, sizeof corpo) == 0) {
    filaLog.remove();  // não cabe/nome inválido: descarta para não travar a fila
    return;
  }

  HTTPClient http;
  WiFiClient cliente;
  WiFiClientSecure clienteTls;
  bool ok;
  if (strncmp(LOG_URL, "https", 5) == 0) {
    // Sem CA fixada: o tráfego é cifrado, mas o servidor não é autenticado.
    // Para produção, use clienteTls.setCACert(<certificado raiz do servidor>).
    clienteTls.setInsecure();
    ok = http.begin(clienteTls, LOG_URL);
  } else {
    ok = http.begin(cliente, LOG_URL);
  }
  if (!ok) {
    backoff.falha(millis());
    return;
  }
  http.setTimeout(HTTP_TIMEOUT_MS);
  http.addHeader("Content-Type", "application/json");
  if (sizeof(LOG_TOKEN) > 1) http.addHeader("X-Api-Key", LOG_TOKEN);
  const int codigo = http.POST(reinterpret_cast<uint8_t*>(corpo), strlen(corpo));
  http.end();

  if (codigo >= 200 && codigo < 300) {
    filaLog.remove();
    backoff.sucesso();
  } else {
    backoff.falha(millis());
    Serial.printf("[log] POST falhou (%d), nova tentativa em %lu ms\n", codigo,
                  (unsigned long)backoff.espera());
  }
}

// ---------- Feedback ----------
void leds(bool verde, bool vermelho) {
  digitalWrite(PIN_LED_OK, verde ? HIGH : LOW);
  digitalWrite(PIN_LED_ERRO, vermelho ? HIGH : LOW);
}

void atualizaLeds() {
  const uint32_t agora = millis();
  switch (tela) {
    case Tela::Calibrando: leds((agora / 250) % 2, (agora / 250) % 2 == 0); break;
    case Tela::Liberado:   leds(true, false); break;
    case Tela::Negado:     leds(false, true); break;
    case Tela::Bloqueado:  leds(false, (agora / 500) % 2); break;
    case Tela::MultiToque: leds(false, (agora / 100) % 2); break;
    case Tela::Digitando:  leds(false, false); break;
  }
}

// ---------- Tratamento dos eventos ----------
void trataPad(uint8_t pad) {
  const uint32_t agora = millis();
  if (senha.bloqueado(agora)) {
    toca(SOM_ERRO);
    return;
  }
  if (tela != Tela::Digitando) mudaTela(Tela::Digitando);

  if (pad == PAD_APAGAR) {
    senha.apagar();
    toca(SOM_TECLA);
    return;
  }
  if (pad != PAD_OK) {
    if (senha.digito(ROTULOS[pad], agora) == ResultadoSenha::Ok) toca(SOM_TECLA);
    else toca(SOM_ERRO);  // buffer cheio
    return;
  }

  switch (senha.confirmar(agora)) {
    case ResultadoSenha::Aceita:
      mudaTela(Tela::Liberado);
      toca(SOM_OK);
      registra(TipoLog::Aceita, 0);
      break;
    case ResultadoSenha::Negada:
      ultimasFalhas = senha.falhas();
      mudaTela(Tela::Negado);
      toca(SOM_ERRO);
      registra(TipoLog::Negada, ultimasFalhas);
      break;
    case ResultadoSenha::Bloqueou:
      mudaTela(Tela::Bloqueado);
      toca(SOM_BLOQUEIO);
      registra(TipoLog::Bloqueio, senha.restanteBloqueioMs(agora));
      break;
    case ResultadoSenha::Incompleta:
      toca(SOM_MULTI);
      break;
    default:
      toca(SOM_ERRO);
      break;
  }
}

void amostraPads() {
  for (uint8_t i = 0; i < NUM_PADS; i++) leituras[i] = touchRead(PINOS_TOUCH[i]);
  const EventoTouch ev = touch.atualiza(leituras, millis());
  switch (ev.tipo) {
    case TipoEventoTouch::CalibracaoConcluida:
      mudaTela(Tela::Digitando);
      toca(SOM_TECLA);
      Serial.print("[touch] calibrado. base:");
      for (uint8_t i = 0; i < NUM_PADS; i++) Serial.printf(" %lu", (unsigned long)touch.base(i));
      Serial.println();
      registra(TipoLog::Calibrado, touch.reinicios());
      break;
    case TipoEventoTouch::Pressionou:
      trataPad(static_cast<uint8_t>(ev.pad));
      break;
    case TipoEventoTouch::MultiToque:
      senha.apagar();  // crosstalk/dois dedos: descarta a digitação por segurança
      mudaTela(Tela::MultiToque);
      toca(SOM_MULTI);
      registra(TipoLog::MultiToque, 0);
      break;
    case TipoEventoTouch::Recalibrou:
      registra(TipoLog::Recalibrado, static_cast<uint32_t>(ev.pad));
      break;
    default:
      break;
  }
}

// ---------- Desenho ----------
void desenhaBarras() {
  // Uma barra por pad: altura = leitura/base. Linha = limiar. Ajuda a ver a calibração.
  const int y0 = 63, alt = 14, larg = 18;
  for (uint8_t i = 0; i < NUM_PADS; i++) {
    const int x = 2 + i * 21;
    const uint32_t base = touch.base(i) ? touch.base(i) : 1;
    int h = static_cast<int>((leituras[i] * alt) / base);
    if (h > alt) h = alt;
    if (touch.tocado(i)) display.fillRect(x, y0 - h, larg, h, WHITE);
    else display.drawRect(x, y0 - h, larg, h, WHITE);
    const int yl = y0 - static_cast<int>((touch.limiar(i) * alt) / base);
    display.drawFastHLine(x - 1, yl, larg + 2, WHITE);
  }
}

void desenhaCabecalho() {
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(F("TECLADO TOUCH"));
  display.setCursor(92, 0);
  if (WiFi.status() == WL_CONNECTED) display.print(F("WiFi"));
  else display.print(F("----"));
  if (!filaLog.vazia()) {
    display.setCursor(122, 0);
    display.print(filaLog.tamanho() > 9 ? '+' : char('0' + filaLog.tamanho()));
  }
  display.drawFastHLine(0, 10, 128, WHITE);
}

void desenhar() {
  const uint32_t agora = millis();
  display.clearDisplay();
  display.setTextColor(WHITE);
  desenhaCabecalho();
  display.setCursor(0, 16);

  switch (tela) {
    case Tela::Calibrando:
      display.println(F("Calibrando..."));
      display.println(F("NAO toque nos pads"));
      break;
    case Tela::Digitando: {
      display.print(F("Senha: "));
      display.setTextSize(2);
      for (uint8_t i = 0; i < senha.digitados(); i++) display.print('*');
      display.setTextSize(1);
      display.setCursor(0, 36);
      display.print(F("1-4 digitos <apaga #OK"));
      break;
    }
    case Tela::Liberado:
      display.setTextSize(2);
      display.println(F("ACESSO"));
      display.println(F("LIBERADO"));
      break;
    case Tela::Negado:
      display.setTextSize(2);
      display.println(F("NEGADO"));
      display.setTextSize(1);
      display.printf("falha %u de 3\n", ultimasFalhas);
      break;
    case Tela::Bloqueado:
      display.setTextSize(2);
      display.println(F("BLOQUEADO"));
      display.setTextSize(1);
      display.printf("aguarde %lus\n", (unsigned long)(senha.restanteBloqueioMs(agora) + 999) / 1000);
      break;
    case Tela::MultiToque:
      display.println(F("Dois pads juntos!"));
      display.println(F("Toque um por vez."));
      break;
  }
  if (tela != Tela::Liberado && tela != Tela::Bloqueado) desenhaBarras();
  display.display();
}

// Volta para a digitação quando a mensagem temporária expira.
void atualizaTela() {
  const uint32_t agora = millis();
  const uint32_t t = agora - telaDesde;
  if (tela == Tela::Liberado && t >= LIBERADO_MS) mudaTela(Tela::Digitando);
  if (tela == Tela::Negado && t >= NEGADO_MS) mudaTela(Tela::Digitando);
  if (tela == Tela::MultiToque && t >= NEGADO_MS) mudaTela(Tela::Digitando);
  if (tela == Tela::Bloqueado && !senha.bloqueado(agora)) mudaTela(Tela::Digitando);
  if (senha.atualiza(agora)) registra(TipoLog::Timeout, 0);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_OK, OUTPUT);
  pinMode(PIN_LED_ERRO, OUTPUT);
  ledcAttach(PIN_BUZZER, 2000, 8);
  ledcWriteTone(PIN_BUZZER, 0);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ENDERECO)) {
    Serial.println(F("OLED nao encontrada (confira fios e endereco)."));
  }
  display.clearDisplay();
  display.display();

  WiFi.mode(WIFI_STA);
  registra(TipoLog::Boot, 0);
  mudaTela(Tela::Calibrando);
  Serial.println(F("Calibrando os pads: nao encoste neles. Envie 'c' no serial para recalibrar."));
}

void loop() {
  const uint32_t agora = millis();
  garantirWiFi();

  if (agora - ultimaAmostra >= AMOSTRA_MS) {
    ultimaAmostra = agora;
    amostraPads();
  }

  if (Serial.available() && Serial.read() == 'c') {
    touch.iniciaCalibracao();
    mudaTela(Tela::Calibrando);
  }

  atualizaTela();
  atualizaSom();
  atualizaLeds();
  enviaLog();

  if (agora - ultimoFrame >= FRAME_MS) {
    ultimoFrame = agora;
    desenhar();
  }
}
