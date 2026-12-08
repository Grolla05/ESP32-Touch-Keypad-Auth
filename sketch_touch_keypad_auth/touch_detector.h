#pragma once
// Calibrador + detector de pads capacitivos em C++ puro (sem Arduino.h): testável no host.
//
// No ESP32 clássico, touchRead() DIMINUI quando o dedo encosta no pad. Por isso:
//   tocado  <=> leitura < limiar,   limiar = base * fatorLimiar (0,70–0,80)
//   solto   <=> leitura > limiar + histerese (evita "tremer" na borda)
//
// Fluxo:
//   1) Calibração no boot: N amostras de todos os pads SEM toque; base = média.
//      Se algum pad oscilar demais (ruído/dedo encostado), a calibração recomeça.
//   2) Detecção com debounce temporal: o pad precisa ficar abaixo do limiar por
//      debounceMs seguidos para gerar Pressionou.
//   3) Multi-toque: se 2+ pads estiverem abaixo do limiar ao mesmo tempo, nenhum
//      dígito é aceito (evento MultiToque) e é preciso soltar tudo antes do próximo.
//   4) Deriva: com todos os pads ociosos há ociosoMs, a base acompanha lentamente
//      a leitura (média móvel exponencial), corrigindo umidade/temperatura/cabo.
//   5) Toque preso: se um pad fica "tocado" por toquePresoMs (deriva forte para baixo),
//      a base dele é refeita com a leitura atual (evento Recalibrou).
#include <stdint.h>
#include <stddef.h>

enum class TipoEventoTouch : uint8_t {
  Nenhum,
  CalibracaoConcluida,
  Pressionou,   // pad = índice do pad
  Soltou,       // pad = índice do pad
  MultiToque,   // 2+ pads ao mesmo tempo: entrada rejeitada
  Recalibrou,   // pad "preso" abaixo do limiar por muito tempo: base refeita (deriva)
};

struct EventoTouch {
  TipoEventoTouch tipo = TipoEventoTouch::Nenhum;
  int8_t pad = -1;
};

struct ConfigTouch {
  uint8_t  numPads           = 6;
  uint16_t amostrasCalib     = 32;    // amostras por pad na calibração
  float    fatorLimiar       = 0.75f; // limiar = base * fator (é limitado a 0,70–0,80)
  float    histerese         = 0.05f; // fração da base acima do limiar para considerar solto
  float    ruidoMaxCalib     = 0.10f; // desvio máx. (fração da média) aceito durante a calibração
  uint32_t debounceMs        = 30;    // tempo mínimo abaixo do limiar para valer como toque
  uint32_t ociosoMs          = 5000;  // tempo sem toque para começar a acompanhar a deriva
  uint8_t  alfaDerivaShift   = 6;     // EMA: base += (leitura - base) / 2^shift
  uint32_t toquePresoMs      = 15000; // abaixo do limiar por mais que isso = deriva, refaz a base
};

class DetectorTouch {
 public:
  static const uint8_t MAX_PADS = 10;

  explicit DetectorTouch(const ConfigTouch& cfg = ConfigTouch());

  // Recomeça a calibração (descarta bases anteriores).
  void iniciaCalibracao();
  bool calibrado() const { return calibrado_; }
  // Quantas vezes a calibração foi reiniciada por ruído (diagnóstico).
  uint16_t reinicios() const { return reinicios_; }

  // Entrega uma leitura de todos os pads (leituras[numPads]).
  // Durante a calibração acumula amostras; depois detecta toques.
  EventoTouch atualiza(const uint32_t* leituras, uint32_t agora);

  uint32_t base(uint8_t pad) const { return pad < cfg_.numPads ? base_[pad] : 0; }
  uint32_t limiar(uint8_t pad) const;
  bool tocado(uint8_t pad) const { return pad < cfg_.numPads && ativo_[pad]; }
  bool ocioso(uint32_t agora) const;
  uint8_t numPads() const { return cfg_.numPads; }
  const ConfigTouch& config() const { return cfg_; }

 private:
  EventoTouch amostraCalibracao(const uint32_t* leituras);
  void acompanhaDeriva(const uint32_t* leituras, uint32_t agora);

  ConfigTouch cfg_;
  bool     calibrado_ = false;
  uint16_t nAmostras_ = 0;
  uint16_t reinicios_ = 0;
  uint64_t soma_[MAX_PADS] = {};
  uint32_t min_[MAX_PADS] = {};
  uint32_t max_[MAX_PADS] = {};
  uint32_t base_[MAX_PADS] = {};

  bool     abaixo_[MAX_PADS] = {};     // leitura crua abaixo do limiar neste ciclo
  uint32_t abaixoDesde_[MAX_PADS] = {};
  bool     ativo_[MAX_PADS] = {};      // toque confirmado (já gerou Pressionou)
  bool     travado_ = false;           // após multi-toque: espera soltar tudo
  bool     multiAvisado_ = false;
  uint32_t ultimaAtividade_ = 0;
};
