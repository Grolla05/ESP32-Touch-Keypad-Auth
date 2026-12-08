#include "fila_log.h"

#include <stdio.h>

const char* nomeTipoLog(TipoLog t) {
  switch (t) {
    case TipoLog::Boot:        return "boot";
    case TipoLog::Calibrado:   return "calibrado";
    case TipoLog::Aceita:      return "acesso_liberado";
    case TipoLog::Negada:      return "senha_errada";
    case TipoLog::Bloqueio:    return "bloqueio";
    case TipoLog::MultiToque:  return "multi_toque";
    case TipoLog::Recalibrado: return "recalibrado";
    case TipoLog::Timeout:     return "timeout_digitacao";
  }
  return "desconhecido";
}

void FilaLog::adiciona(const RegistroLog& r) {
  if (n_ == CAPACIDADE) {  // cheia: descarta o mais antigo
    ini_ = static_cast<uint8_t>((ini_ + 1) % CAPACIDADE);
    n_--;
    descartados_++;
  }
  buf_[(ini_ + n_) % CAPACIDADE] = r;
  n_++;
}

bool FilaLog::frente(RegistroLog& out) const {
  if (n_ == 0) return false;
  out = buf_[ini_];
  return true;
}

void FilaLog::remove() {
  if (n_ == 0) return;
  ini_ = static_cast<uint8_t>((ini_ + 1) % CAPACIDADE);
  n_--;
}

uint32_t BackoffEnvio::espera() const {
  if (falhas_ == 0) return 0;
  uint64_t e = base_;
  for (uint8_t i = 1; i < falhas_ && e < max_; i++) e *= 2;
  return e > max_ ? max_ : static_cast<uint32_t>(e);
}

size_t formataJson(const RegistroLog& r, const char* dispositivo, uint8_t pendentes, char* out,
                   size_t cap) {
  if (!out || cap == 0) return 0;
  if (!dispositivo) dispositivo = "";
  for (const char* p = dispositivo; *p; p++)
    if (*p == '"' || *p == '\\' || static_cast<unsigned char>(*p) < 0x20) return 0;
  const int n = snprintf(out, cap,
                         "{\"dispositivo\":\"%s\",\"evento\":\"%s\",\"uptime_ms\":%lu,"
                         "\"valor\":%lu,\"pendentes\":%u}",
                         dispositivo, nomeTipoLog(r.tipo), static_cast<unsigned long>(r.ms),
                         static_cast<unsigned long>(r.valor), static_cast<unsigned>(pendentes));
  if (n < 0 || static_cast<size_t>(n) >= cap) {
    out[0] = '\0';
    return 0;
  }
  return static_cast<size_t>(n);
}
