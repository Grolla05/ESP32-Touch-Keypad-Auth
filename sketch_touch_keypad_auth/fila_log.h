#pragma once
// Fila de eventos para o log remoto (HTTP POST) em C++ puro (sem Arduino.h): testável no host.
//
// - Buffer circular de capacidade fixa: sem Wi-Fi, os eventos ficam guardados;
//   se encher, o mais antigo é descartado (contador descartados()).
// - O firmware envia o mais antigo (frente()), e só remove (remove()) após HTTP 2xx.
// - Backoff exponencial entre tentativas que falharam (1 s, 2 s, 4 s... até 60 s).
// - formataJson() monta o corpo do POST sem alocar memória.
#include <stdint.h>
#include <stddef.h>

enum class TipoLog : uint8_t {
  Boot,
  Calibrado,
  Aceita,
  Negada,
  Bloqueio,
  MultiToque,
  Recalibrado,
  Timeout,
};

const char* nomeTipoLog(TipoLog t);

struct RegistroLog {
  uint32_t ms = 0;         // millis() do evento (uptime)
  TipoLog  tipo = TipoLog::Boot;
  uint32_t valor = 0;      // extra: falhas seguidas, duração do bloqueio (ms), pad...
};

class FilaLog {
 public:
  static const uint8_t CAPACIDADE = 16;

  void adiciona(const RegistroLog& r);
  bool vazia() const { return n_ == 0; }
  uint8_t tamanho() const { return n_; }
  uint32_t descartados() const { return descartados_; }
  // Mais antigo (não remove). Retorna false se vazia.
  bool frente(RegistroLog& out) const;
  void remove();

 private:
  RegistroLog buf_[CAPACIDADE];
  uint8_t  ini_ = 0;
  uint8_t  n_ = 0;
  uint32_t descartados_ = 0;
};

class BackoffEnvio {
 public:
  explicit BackoffEnvio(uint32_t baseMs = 1000, uint32_t maxMs = 60000)
      : base_(baseMs), max_(maxMs) {}
  bool podeTentar(uint32_t agora) const { return falhas_ == 0 || agora - ultima_ >= espera(); }
  void sucesso() { falhas_ = 0; }
  void falha(uint32_t agora) {
    if (falhas_ < 31) falhas_++;
    ultima_ = agora;
  }
  uint32_t espera() const;
  uint8_t falhas() const { return falhas_; }

 private:
  uint32_t base_, max_;
  uint8_t  falhas_ = 0;
  uint32_t ultima_ = 0;
};

// Monta {"dispositivo":"...","evento":"...","uptime_ms":N,"valor":N,"pendentes":N}
// Retorna o tamanho escrito ou 0 se não coube em `cap` (ou se o nome tem aspas/barra).
size_t formataJson(const RegistroLog& r, const char* dispositivo, uint8_t pendentes, char* out,
                   size_t cap);
