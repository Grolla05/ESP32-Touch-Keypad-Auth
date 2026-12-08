#include "senha.h"

VerificadorSenha::VerificadorSenha(const char* senha, const ConfigSenha& cfg) : cfg_(cfg) {
  if (cfg_.maxFalhas == 0) cfg_.maxFalhas = 1;
  if (cfg_.tamanhoMin == 0) cfg_.tamanhoMin = 1;
  if (cfg_.tamanhoMin > MAX_DIGITOS) cfg_.tamanhoMin = MAX_DIGITOS;
  while (senha && senha[tamSenha_] != '\0' && tamSenha_ < MAX_DIGITOS) {
    senha_[tamSenha_] = senha[tamSenha_];
    tamSenha_++;
  }
}

bool VerificadorSenha::bloqueado(uint32_t agora) const {
  return travado_ && agora - travadoEm_ < duracao_;
}

uint32_t VerificadorSenha::restanteBloqueioMs(uint32_t agora) const {
  if (!bloqueado(agora)) return 0;
  return duracao_ - (agora - travadoEm_);
}

bool VerificadorSenha::atualiza(uint32_t agora) {
  if (travado_ && !bloqueado(agora)) travado_ = false;
  if (n_ > 0 && agora - ultimaTecla_ >= cfg_.timeoutDigitacaoMs) {
    apagar();
    return true;
  }
  return false;
}

ResultadoSenha VerificadorSenha::digito(char d, uint32_t agora) {
  if (bloqueado(agora)) return ResultadoSenha::Bloqueado;
  if (n_ >= MAX_DIGITOS) return ResultadoSenha::Cheio;
  buf_[n_++] = d;
  ultimaTecla_ = agora;
  return ResultadoSenha::Ok;
}

void VerificadorSenha::apagar() {
  for (uint8_t i = 0; i < MAX_DIGITOS; i++) buf_[i] = 0;
  n_ = 0;
}

// Tempo constante: sempre percorre MAX_DIGITOS, sem sair no primeiro erro.
bool VerificadorSenha::confere() const {
  uint8_t dif = static_cast<uint8_t>(n_ ^ tamSenha_);
  for (uint8_t i = 0; i < MAX_DIGITOS; i++) dif |= static_cast<uint8_t>(buf_[i] ^ senha_[i]);
  return dif == 0 && tamSenha_ > 0;
}

ResultadoSenha VerificadorSenha::confirmar(uint32_t agora) {
  if (bloqueado(agora)) {
    apagar();
    return ResultadoSenha::Bloqueado;
  }
  if (n_ < cfg_.tamanhoMin) return ResultadoSenha::Incompleta;

  const bool ok = confere();
  apagar();
  if (ok) {
    falhas_ = 0;
    nivel_ = 0;
    return ResultadoSenha::Aceita;
  }
  if (++falhas_ < cfg_.maxFalhas) return ResultadoSenha::Negada;

  // Bloqueio progressivo: base * 2^nivel, limitado ao máximo.
  uint64_t dur = cfg_.bloqueioBaseMs;
  for (uint8_t i = 0; i < nivel_ && dur < cfg_.bloqueioMaxMs; i++) dur *= 2;
  if (dur > cfg_.bloqueioMaxMs) dur = cfg_.bloqueioMaxMs;
  duracao_ = static_cast<uint32_t>(dur);
  travado_ = true;
  travadoEm_ = agora;
  falhas_ = 0;
  if (nivel_ < 31) nivel_++;
  return ResultadoSenha::Bloqueou;
}
