#include "touch_detector.h"

namespace {
float limita(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
}  // namespace

DetectorTouch::DetectorTouch(const ConfigTouch& cfg) : cfg_(cfg) {
  if (cfg_.numPads == 0) cfg_.numPads = 1;
  if (cfg_.numPads > MAX_PADS) cfg_.numPads = MAX_PADS;
  if (cfg_.amostrasCalib == 0) cfg_.amostrasCalib = 1;
  cfg_.fatorLimiar = limita(cfg_.fatorLimiar, 0.70f, 0.80f);
  if (cfg_.alfaDerivaShift > 16) cfg_.alfaDerivaShift = 16;
  iniciaCalibracao();
}

void DetectorTouch::iniciaCalibracao() {
  calibrado_ = false;
  nAmostras_ = 0;
  travado_ = false;
  multiAvisado_ = false;
  for (uint8_t i = 0; i < MAX_PADS; i++) {
    soma_[i] = 0;
    min_[i] = UINT32_MAX;
    max_[i] = 0;
    abaixo_[i] = false;
    ativo_[i] = false;
    abaixoDesde_[i] = 0;
  }
}

uint32_t DetectorTouch::limiar(uint8_t pad) const {
  if (pad >= cfg_.numPads) return 0;
  return static_cast<uint32_t>(static_cast<float>(base_[pad]) * cfg_.fatorLimiar);
}

bool DetectorTouch::ocioso(uint32_t agora) const {
  if (!calibrado_) return false;
  for (uint8_t i = 0; i < cfg_.numPads; i++)
    if (abaixo_[i]) return false;
  return agora - ultimaAtividade_ >= cfg_.ociosoMs;
}

EventoTouch DetectorTouch::amostraCalibracao(const uint32_t* leituras) {
  EventoTouch ev;
  for (uint8_t i = 0; i < cfg_.numPads; i++) {
    soma_[i] += leituras[i];
    if (leituras[i] < min_[i]) min_[i] = leituras[i];
    if (leituras[i] > max_[i]) max_[i] = leituras[i];
  }
  if (++nAmostras_ < cfg_.amostrasCalib) return ev;

  // Fecha a calibração: média por pad e checagem de ruído.
  for (uint8_t i = 0; i < cfg_.numPads; i++) {
    const uint32_t media = static_cast<uint32_t>(soma_[i] / nAmostras_);
    const float faixa = static_cast<float>(max_[i] - min_[i]);
    if (media == 0 || faixa > cfg_.ruidoMaxCalib * static_cast<float>(media)) {
      reinicios_++;
      iniciaCalibracao();  // alguém encostou ou o pad está ruidoso: tenta de novo
      return ev;
    }
    base_[i] = media;
  }
  calibrado_ = true;
  ev.tipo = TipoEventoTouch::CalibracaoConcluida;
  return ev;
}

void DetectorTouch::acompanhaDeriva(const uint32_t* leituras, uint32_t agora) {
  if (agora - ultimaAtividade_ < cfg_.ociosoMs) return;
  for (uint8_t i = 0; i < cfg_.numPads; i++) {
    const int64_t delta = static_cast<int64_t>(leituras[i]) - static_cast<int64_t>(base_[i]);
    int64_t passo = delta / (int64_t(1) << cfg_.alfaDerivaShift);
    if (passo == 0 && delta != 0) passo = delta > 0 ? 1 : -1;  // não estaciona por arredondamento
    base_[i] = static_cast<uint32_t>(static_cast<int64_t>(base_[i]) + passo);
  }
}

EventoTouch DetectorTouch::atualiza(const uint32_t* leituras, uint32_t agora) {
  if (!calibrado_) {
    EventoTouch ev = amostraCalibracao(leituras);
    if (ev.tipo == TipoEventoTouch::CalibracaoConcluida) ultimaAtividade_ = agora;
    return ev;
  }

  // 1) Classifica cada pad com histerese.
  uint8_t nAbaixo = 0;
  int8_t unico = -1;
  for (uint8_t i = 0; i < cfg_.numPads; i++) {
    const uint32_t lim = limiar(i);
    const uint32_t solto = lim + static_cast<uint32_t>(static_cast<float>(base_[i]) * cfg_.histerese);
    bool agoraAbaixo;
    if (leituras[i] < lim)
      agoraAbaixo = true;
    else if (leituras[i] > solto)
      agoraAbaixo = false;
    else
      agoraAbaixo = abaixo_[i];  // zona de histerese: mantém
    if (agoraAbaixo && !abaixo_[i]) abaixoDesde_[i] = agora;
    abaixo_[i] = agoraAbaixo;
    if (agoraAbaixo) {
      nAbaixo++;
      unico = static_cast<int8_t>(i);
    }
  }

  EventoTouch ev;
  if (nAbaixo > 0) ultimaAtividade_ = agora;

  // Toque preso (deriva forte ou objeto apoiado no pad): refaz a base desse pad.
  for (uint8_t i = 0; i < cfg_.numPads; i++) {
    if (abaixo_[i] && agora - abaixoDesde_[i] >= cfg_.toquePresoMs) {
      base_[i] = leituras[i];
      abaixo_[i] = false;
      ativo_[i] = false;
      ev.tipo = TipoEventoTouch::Recalibrou;
      ev.pad = static_cast<int8_t>(i);
      return ev;
    }
  }

  // 2) Multi-toque: rejeita e trava até soltar tudo.
  if (nAbaixo >= 2) {
    travado_ = true;
    for (uint8_t i = 0; i < cfg_.numPads; i++) ativo_[i] = false;
    if (!multiAvisado_) {
      multiAvisado_ = true;
      ev.tipo = TipoEventoTouch::MultiToque;
    }
    return ev;
  }

  // 3) Nada tocado: solta o que estava ativo, destrava e acompanha a deriva.
  if (nAbaixo == 0) {
    travado_ = false;
    multiAvisado_ = false;
    for (uint8_t i = 0; i < cfg_.numPads; i++) {
      if (ativo_[i]) {
        ativo_[i] = false;
        ev.tipo = TipoEventoTouch::Soltou;
        ev.pad = static_cast<int8_t>(i);
        return ev;
      }
    }
    acompanhaDeriva(leituras, agora);
    return ev;
  }

  // 4) Exatamente um pad abaixo do limiar.
  if (travado_) return ev;
  for (uint8_t j = 0; j < cfg_.numPads; j++) {
    if (j != unico && ativo_[j]) {  // deslizou de um pad para outro
      ativo_[j] = false;
      ev.tipo = TipoEventoTouch::Soltou;
      ev.pad = static_cast<int8_t>(j);
      return ev;
    }
  }
  const uint8_t u = static_cast<uint8_t>(unico);
  if (!ativo_[u] && agora - abaixoDesde_[u] >= cfg_.debounceMs) {
    ativo_[u] = true;
    ev.tipo = TipoEventoTouch::Pressionou;
    ev.pad = unico;
  }
  return ev;
}
