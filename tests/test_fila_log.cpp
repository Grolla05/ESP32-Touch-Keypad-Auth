// Testes da fila de log remoto, do backoff de envio e do JSON do POST.
#include <string.h>
#include <unity.h>

#include "fila_log.h"

void setUp() {}
void tearDown() {}

static RegistroLog reg(uint32_t ms, TipoLog t, uint32_t v = 0) {
  RegistroLog r;
  r.ms = ms;
  r.tipo = t;
  r.valor = v;
  return r;
}

void test_fila_comeca_vazia() {
  FilaLog f;
  RegistroLog r;
  TEST_ASSERT_TRUE(f.vazia());
  TEST_ASSERT_FALSE(f.frente(r));
  f.remove();  // não quebra
  TEST_ASSERT_EQUAL_UINT8(0, f.tamanho());
}

void test_fila_fifo() {
  FilaLog f;
  f.adiciona(reg(1, TipoLog::Boot));
  f.adiciona(reg(2, TipoLog::Negada));
  RegistroLog r;
  TEST_ASSERT_TRUE(f.frente(r));
  TEST_ASSERT_EQUAL_UINT32(1, r.ms);
  f.remove();
  TEST_ASSERT_TRUE(f.frente(r));
  TEST_ASSERT_EQUAL_UINT32(2, r.ms);
  TEST_ASSERT_EQUAL(TipoLog::Negada, r.tipo);
}

void test_frente_nao_remove() {
  FilaLog f;
  f.adiciona(reg(7, TipoLog::Aceita));
  RegistroLog r;
  f.frente(r);
  f.frente(r);
  TEST_ASSERT_EQUAL_UINT8(1, f.tamanho());
}

void test_fila_cheia_descarta_mais_antigo() {
  FilaLog f;
  for (uint32_t i = 0; i < FilaLog::CAPACIDADE + 3; i++) f.adiciona(reg(i, TipoLog::Negada));
  TEST_ASSERT_EQUAL_UINT8(FilaLog::CAPACIDADE, f.tamanho());
  TEST_ASSERT_EQUAL_UINT32(3, f.descartados());
  RegistroLog r;
  f.frente(r);
  TEST_ASSERT_EQUAL_UINT32(3, r.ms);
}

void test_fila_da_volta_no_buffer() {
  FilaLog f;
  for (uint32_t ciclo = 0; ciclo < 50; ciclo++) {
    f.adiciona(reg(ciclo, TipoLog::Aceita));
    RegistroLog r;
    TEST_ASSERT_TRUE(f.frente(r));
    TEST_ASSERT_EQUAL_UINT32(ciclo, r.ms);
    f.remove();
  }
  TEST_ASSERT_TRUE(f.vazia());
  TEST_ASSERT_EQUAL_UINT32(0, f.descartados());
}

void test_backoff_exponencial_com_teto() {
  BackoffEnvio b(1000, 8000);
  TEST_ASSERT_TRUE(b.podeTentar(0));
  TEST_ASSERT_EQUAL_UINT32(0, b.espera());
  const uint32_t esperado[] = {1000, 2000, 4000, 8000, 8000};
  for (int i = 0; i < 5; i++) {
    b.falha(0);
    TEST_ASSERT_EQUAL_UINT32(esperado[i], b.espera());
  }
}

void test_backoff_bloqueia_ate_esperar() {
  BackoffEnvio b(1000, 60000);
  b.falha(5000);
  b.falha(5000);  // espera 2 s
  TEST_ASSERT_FALSE(b.podeTentar(6999));
  TEST_ASSERT_TRUE(b.podeTentar(7000));
  b.sucesso();
  TEST_ASSERT_TRUE(b.podeTentar(7001));
  TEST_ASSERT_EQUAL_UINT8(0, b.falhas());
}

void test_json_formatado() {
  char buf[160];
  size_t n = formataJson(reg(12345, TipoLog::Bloqueio, 30000), "porta-lab", 2, buf, sizeof buf);
  const char* esperado =
      "{\"dispositivo\":\"porta-lab\",\"evento\":\"bloqueio\",\"uptime_ms\":12345,"
      "\"valor\":30000,\"pendentes\":2}";
  TEST_ASSERT_EQUAL_STRING(esperado, buf);
  TEST_ASSERT_EQUAL_size_t(strlen(esperado), n);
}

void test_json_nao_cabe_retorna_zero() {
  char buf[20];
  TEST_ASSERT_EQUAL_size_t(0, formataJson(reg(1, TipoLog::Aceita), "x", 0, buf, sizeof buf));
  TEST_ASSERT_EQUAL_STRING("", buf);
}

void test_json_rejeita_nome_com_aspas() {
  char buf[160];
  TEST_ASSERT_EQUAL_size_t(0, formataJson(reg(1, TipoLog::Aceita), "a\"b", 0, buf, sizeof buf));
}

void test_nomes_dos_eventos() {
  TEST_ASSERT_EQUAL_STRING("acesso_liberado", nomeTipoLog(TipoLog::Aceita));
  TEST_ASSERT_EQUAL_STRING("senha_errada", nomeTipoLog(TipoLog::Negada));
  TEST_ASSERT_EQUAL_STRING("multi_toque", nomeTipoLog(TipoLog::MultiToque));
  TEST_ASSERT_EQUAL_STRING("recalibrado", nomeTipoLog(TipoLog::Recalibrado));
  TEST_ASSERT_EQUAL_STRING("timeout_digitacao", nomeTipoLog(TipoLog::Timeout));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_fila_comeca_vazia);
  RUN_TEST(test_fila_fifo);
  RUN_TEST(test_frente_nao_remove);
  RUN_TEST(test_fila_cheia_descarta_mais_antigo);
  RUN_TEST(test_fila_da_volta_no_buffer);
  RUN_TEST(test_backoff_exponencial_com_teto);
  RUN_TEST(test_backoff_bloqueia_ate_esperar);
  RUN_TEST(test_json_formatado);
  RUN_TEST(test_json_nao_cabe_retorna_zero);
  RUN_TEST(test_json_rejeita_nome_com_aspas);
  RUN_TEST(test_nomes_dos_eventos);
  return UNITY_END();
}
