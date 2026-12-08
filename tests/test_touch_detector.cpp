// Testes do calibrador/detector touch: calibração, limiar, debounce, multi-toque e deriva.
#include <unity.h>

#include "touch_detector.h"

static const uint8_t N = 4;
static const uint32_t BASE = 80;  // leitura típica sem toque no ESP32 clássico

void setUp() {}
void tearDown() {}

static ConfigTouch cfgPadrao() {
  ConfigTouch c;
  c.numPads = N;
  c.amostrasCalib = 8;
  c.fatorLimiar = 0.75f;
  c.histerese = 0.05f;
  c.debounceMs = 30;
  c.ociosoMs = 1000;
  c.alfaDerivaShift = 2;
  c.toquePresoMs = 10000;
  return c;
}

// Leituras: todos em BASE, exceto os pads indicados (valor `toque`).
static void leituras(uint32_t* l, int padA = -1, int padB = -1, uint32_t toque = 40) {
  for (uint8_t i = 0; i < N; i++) l[i] = BASE;
  if (padA >= 0) l[padA] = toque;
  if (padB >= 0) l[padB] = toque;
}

// Calibra com leituras estáveis e devolve o tempo atual.
static uint32_t calibra(DetectorTouch& d, uint32_t t = 0) {
  uint32_t l[N];
  leituras(l);
  for (uint16_t i = 0; i < d.config().amostrasCalib; i++) {
    d.atualiza(l, t);
    t += 10;
  }
  return t;
}

void test_calibracao_media_e_evento() {
  DetectorTouch d(cfgPadrao());
  uint32_t l[N] = {80, 82, 78, 80};
  EventoTouch ev;
  for (int i = 0; i < 7; i++) {
    ev = d.atualiza(l, i * 10);
    TEST_ASSERT_EQUAL(TipoEventoTouch::Nenhum, ev.tipo);
  }
  TEST_ASSERT_FALSE(d.calibrado());
  ev = d.atualiza(l, 70);
  TEST_ASSERT_EQUAL(TipoEventoTouch::CalibracaoConcluida, ev.tipo);
  TEST_ASSERT_TRUE(d.calibrado());
  TEST_ASSERT_EQUAL_UINT32(80, d.base(0));
  TEST_ASSERT_EQUAL_UINT32(82, d.base(1));
  TEST_ASSERT_EQUAL_UINT32(78, d.base(2));
}

void test_limiar_75_por_cento_da_base() {
  DetectorTouch d(cfgPadrao());
  calibra(d);
  TEST_ASSERT_EQUAL_UINT32(60, d.limiar(0));  // 80 * 0,75
}

void test_fator_limiar_limitado_70_80() {
  ConfigTouch c = cfgPadrao();
  c.fatorLimiar = 0.95f;
  DetectorTouch alto(c);
  calibra(alto);
  TEST_ASSERT_EQUAL_UINT32(64, alto.limiar(0));  // 80 * 0,80
  c.fatorLimiar = 0.30f;
  DetectorTouch baixo(c);
  calibra(baixo);
  TEST_ASSERT_EQUAL_UINT32(56, baixo.limiar(0));  // 80 * 0,70
}

void test_calibracao_reinicia_com_ruido() {
  DetectorTouch d(cfgPadrao());
  uint32_t l[N];
  leituras(l);
  for (int i = 0; i < 8; i++) {
    l[2] = (i == 3) ? 40 : BASE;  // dedo encostou durante a calibração
    d.atualiza(l, i * 10);
  }
  TEST_ASSERT_FALSE(d.calibrado());
  TEST_ASSERT_EQUAL_UINT16(1, d.reinicios());
  calibra(d, 100);
  TEST_ASSERT_TRUE(d.calibrado());
}

void test_calibracao_reinicia_com_pad_em_curto() {
  DetectorTouch d(cfgPadrao());
  uint32_t l[N];
  leituras(l);
  l[1] = 0;
  for (int i = 0; i < 8; i++) d.atualiza(l, i * 10);
  TEST_ASSERT_FALSE(d.calibrado());
}

void test_sem_eventos_antes_de_calibrar() {
  DetectorTouch d(cfgPadrao());
  uint32_t l[N];
  leituras(l, 0);
  EventoTouch ev = d.atualiza(l, 0);
  TEST_ASSERT_EQUAL(TipoEventoTouch::Nenhum, ev.tipo);
}

void test_toque_respeita_debounce() {
  DetectorTouch d(cfgPadrao());
  uint32_t t = calibra(d);
  uint32_t l[N];
  leituras(l, 1);
  TEST_ASSERT_EQUAL(TipoEventoTouch::Nenhum, d.atualiza(l, t).tipo);
  TEST_ASSERT_EQUAL(TipoEventoTouch::Nenhum, d.atualiza(l, t + 29).tipo);
  EventoTouch ev = d.atualiza(l, t + 30);
  TEST_ASSERT_EQUAL(TipoEventoTouch::Pressionou, ev.tipo);
  TEST_ASSERT_EQUAL_INT8(1, ev.pad);
  TEST_ASSERT_TRUE(d.tocado(1));
  // Segurando: não repete
  TEST_ASSERT_EQUAL(TipoEventoTouch::Nenhum, d.atualiza(l, t + 500).tipo);
}

void test_pulso_curto_eh_ignorado() {
  DetectorTouch d(cfgPadrao());
  uint32_t t = calibra(d);
  uint32_t l[N];
  leituras(l, 2);
  d.atualiza(l, t);
  leituras(l);
  TEST_ASSERT_EQUAL(TipoEventoTouch::Nenhum, d.atualiza(l, t + 10).tipo);
  leituras(l, 2);
  d.atualiza(l, t + 20);
  TEST_ASSERT_EQUAL(TipoEventoTouch::Nenhum, d.atualiza(l, t + 40).tipo);  // contagem reiniciou
  TEST_ASSERT_EQUAL(TipoEventoTouch::Pressionou, d.atualiza(l, t + 50).tipo);
}

void test_soltar_gera_evento() {
  DetectorTouch d(cfgPadrao());
  uint32_t t = calibra(d);
  uint32_t l[N];
  leituras(l, 3);
  d.atualiza(l, t);
  d.atualiza(l, t + 30);
  leituras(l);
  EventoTouch ev = d.atualiza(l, t + 60);
  TEST_ASSERT_EQUAL(TipoEventoTouch::Soltou, ev.tipo);
  TEST_ASSERT_EQUAL_INT8(3, ev.pad);
  TEST_ASSERT_FALSE(d.tocado(3));
}

void test_histerese_mantem_toque_na_borda() {
  DetectorTouch d(cfgPadrao());  // limiar 60, solto > 64
  uint32_t t = calibra(d);
  uint32_t l[N];
  leituras(l, 0, -1, 55);
  d.atualiza(l, t);
  TEST_ASSERT_EQUAL(TipoEventoTouch::Pressionou, d.atualiza(l, t + 30).tipo);
  leituras(l, 0, -1, 63);  // entre limiar e limiar+histerese: continua tocado
  TEST_ASSERT_EQUAL(TipoEventoTouch::Nenhum, d.atualiza(l, t + 40).tipo);
  TEST_ASSERT_TRUE(d.tocado(0));
  leituras(l, 0, -1, 66);
  TEST_ASSERT_EQUAL(TipoEventoTouch::Soltou, d.atualiza(l, t + 50).tipo);
}

void test_zona_histerese_nao_dispara_toque_novo() {
  DetectorTouch d(cfgPadrao());
  uint32_t t = calibra(d);
  uint32_t l[N];
  leituras(l, 0, -1, 62);  // abaixo de "solto" mas acima do limiar
  d.atualiza(l, t);
  TEST_ASSERT_EQUAL(TipoEventoTouch::Nenhum, d.atualiza(l, t + 100).tipo);
  TEST_ASSERT_FALSE(d.tocado(0));
}

void test_multitoque_rejeita_e_avisa_uma_vez() {
  DetectorTouch d(cfgPadrao());
  uint32_t t = calibra(d);
  uint32_t l[N];
  leituras(l, 0, 2);
  EventoTouch ev = d.atualiza(l, t);
  TEST_ASSERT_EQUAL(TipoEventoTouch::MultiToque, ev.tipo);
  TEST_ASSERT_EQUAL(TipoEventoTouch::Nenhum, d.atualiza(l, t + 50).tipo);
  TEST_ASSERT_FALSE(d.tocado(0));
  TEST_ASSERT_FALSE(d.tocado(2));
}

void test_multitoque_exige_soltar_tudo() {
  DetectorTouch d(cfgPadrao());
  uint32_t t = calibra(d);
  uint32_t l[N];
  leituras(l, 0, 2);
  d.atualiza(l, t);
  leituras(l, 0);  // tirou um dedo só: ainda travado
  d.atualiza(l, t + 10);
  TEST_ASSERT_EQUAL(TipoEventoTouch::Nenhum, d.atualiza(l, t + 100).tipo);
  leituras(l);  // soltou tudo
  d.atualiza(l, t + 110);
  leituras(l, 0);
  d.atualiza(l, t + 120);
  TEST_ASSERT_EQUAL(TipoEventoTouch::Pressionou, d.atualiza(l, t + 150).tipo);
}

void test_multitoque_cancela_toque_ja_confirmado() {
  DetectorTouch d(cfgPadrao());
  uint32_t t = calibra(d);
  uint32_t l[N];
  leituras(l, 1);
  d.atualiza(l, t);
  d.atualiza(l, t + 30);
  TEST_ASSERT_TRUE(d.tocado(1));
  leituras(l, 1, 3);
  TEST_ASSERT_EQUAL(TipoEventoTouch::MultiToque, d.atualiza(l, t + 40).tipo);
  TEST_ASSERT_FALSE(d.tocado(1));
}

void test_deslizar_para_outro_pad_solta_o_anterior() {
  DetectorTouch d(cfgPadrao());
  uint32_t t = calibra(d);
  uint32_t l[N];
  leituras(l, 0);
  d.atualiza(l, t);
  d.atualiza(l, t + 30);
  leituras(l, 1);
  EventoTouch ev = d.atualiza(l, t + 40);
  TEST_ASSERT_EQUAL(TipoEventoTouch::Soltou, ev.tipo);
  TEST_ASSERT_EQUAL_INT8(0, ev.pad);
  ev = d.atualiza(l, t + 70);
  TEST_ASSERT_EQUAL(TipoEventoTouch::Pressionou, ev.tipo);
  TEST_ASSERT_EQUAL_INT8(1, ev.pad);
}

void test_deriva_acompanhada_quando_ocioso() {
  DetectorTouch d(cfgPadrao());  // ociosoMs = 1000
  uint32_t t = calibra(d);
  uint32_t l[N];
  for (uint8_t i = 0; i < N; i++) l[i] = 100;  // umidade mudou a leitura base
  d.atualiza(l, t + 500);
  TEST_ASSERT_EQUAL_UINT32(BASE, d.base(0));  // ainda não ocioso: não mexe
  for (int k = 0; k < 40; k++) d.atualiza(l, t + 1000 + k * 20);
  TEST_ASSERT_EQUAL_UINT32(100, d.base(0));
  TEST_ASSERT_EQUAL_UINT32(75, d.limiar(0));
}

void test_deriva_para_baixo_lenta_eh_acompanhada() {
  DetectorTouch d(cfgPadrao());
  uint32_t t = calibra(d) + 2000;
  uint32_t l[N];
  // Base cai 1 por passo, sempre acima do limiar: nunca vira toque.
  for (uint32_t v = BASE; v >= 50; v--) {
    for (uint8_t i = 0; i < N; i++) l[i] = v;
    for (int k = 0; k < 5; k++) {
      EventoTouch ev = d.atualiza(l, t);
      TEST_ASSERT_NOT_EQUAL(TipoEventoTouch::Pressionou, ev.tipo);
      t += 20;
    }
  }
  TEST_ASSERT_UINT32_WITHIN(1, 50, d.base(0));
}

void test_deriva_nao_aprende_durante_toque() {
  DetectorTouch d(cfgPadrao());
  uint32_t t = calibra(d) + 2000;
  uint32_t l[N];
  leituras(l, 0);
  for (int k = 0; k < 20; k++) d.atualiza(l, t + k * 20);
  TEST_ASSERT_EQUAL_UINT32(BASE, d.base(0));
  TEST_ASSERT_EQUAL_UINT32(BASE, d.base(1));
}

void test_ocioso_so_apos_tempo_sem_toque() {
  DetectorTouch d(cfgPadrao());
  uint32_t t = calibra(d);
  uint32_t l[N];
  leituras(l, 0);
  d.atualiza(l, t);
  TEST_ASSERT_FALSE(d.ocioso(t + 5000));  // ainda tocando
  leituras(l);
  d.atualiza(l, t + 100);
  TEST_ASSERT_FALSE(d.ocioso(t + 500));
  TEST_ASSERT_TRUE(d.ocioso(t + 1100));
}

void test_toque_preso_recalibra_pad() {
  DetectorTouch d(cfgPadrao());  // toquePresoMs = 10000
  uint32_t t = calibra(d);
  uint32_t l[N];
  leituras(l, 2, -1, 50);
  d.atualiza(l, t);
  d.atualiza(l, t + 30);
  EventoTouch ev = d.atualiza(l, t + 10000);
  TEST_ASSERT_EQUAL(TipoEventoTouch::Recalibrou, ev.tipo);
  TEST_ASSERT_EQUAL_INT8(2, ev.pad);
  TEST_ASSERT_EQUAL_UINT32(50, d.base(2));
  TEST_ASSERT_FALSE(d.tocado(2));
  // Com a base nova, a mesma leitura não é mais toque.
  TEST_ASSERT_EQUAL(TipoEventoTouch::Nenhum, d.atualiza(l, t + 10100).tipo);
}

void test_reiniciar_calibracao() {
  DetectorTouch d(cfgPadrao());
  uint32_t t = calibra(d);
  d.iniciaCalibracao();
  TEST_ASSERT_FALSE(d.calibrado());
  calibra(d, t);
  TEST_ASSERT_TRUE(d.calibrado());
}

void test_numpads_limitado() {
  ConfigTouch c = cfgPadrao();
  c.numPads = 50;
  DetectorTouch d(c);
  TEST_ASSERT_EQUAL_UINT8(DetectorTouch::MAX_PADS, d.numPads());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_calibracao_media_e_evento);
  RUN_TEST(test_limiar_75_por_cento_da_base);
  RUN_TEST(test_fator_limiar_limitado_70_80);
  RUN_TEST(test_calibracao_reinicia_com_ruido);
  RUN_TEST(test_calibracao_reinicia_com_pad_em_curto);
  RUN_TEST(test_sem_eventos_antes_de_calibrar);
  RUN_TEST(test_toque_respeita_debounce);
  RUN_TEST(test_pulso_curto_eh_ignorado);
  RUN_TEST(test_soltar_gera_evento);
  RUN_TEST(test_histerese_mantem_toque_na_borda);
  RUN_TEST(test_zona_histerese_nao_dispara_toque_novo);
  RUN_TEST(test_multitoque_rejeita_e_avisa_uma_vez);
  RUN_TEST(test_multitoque_exige_soltar_tudo);
  RUN_TEST(test_multitoque_cancela_toque_ja_confirmado);
  RUN_TEST(test_deslizar_para_outro_pad_solta_o_anterior);
  RUN_TEST(test_deriva_acompanhada_quando_ocioso);
  RUN_TEST(test_deriva_para_baixo_lenta_eh_acompanhada);
  RUN_TEST(test_deriva_nao_aprende_durante_toque);
  RUN_TEST(test_ocioso_so_apos_tempo_sem_toque);
  RUN_TEST(test_toque_preso_recalibra_pad);
  RUN_TEST(test_reiniciar_calibracao);
  RUN_TEST(test_numpads_limitado);
  return UNITY_END();
}
