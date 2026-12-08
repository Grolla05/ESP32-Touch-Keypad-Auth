// Testes do verificador de senha + bloqueio progressivo.
#include <unity.h>

#include "senha.h"

void setUp() {}
void tearDown() {}

static ConfigSenha cfg() {
  ConfigSenha c;
  c.tamanhoMin = 4;
  c.timeoutDigitacaoMs = 10000;
  c.maxFalhas = 3;
  c.bloqueioBaseMs = 30000;
  c.bloqueioMaxMs = 100000;
  return c;
}

static ResultadoSenha digita(VerificadorSenha& v, const char* s, uint32_t t) {
  for (const char* p = s; *p; p++) v.digito(*p, t);
  return v.confirmar(t);
}

void test_senha_correta_aceita() {
  VerificadorSenha v("1342", cfg());
  TEST_ASSERT_EQUAL(ResultadoSenha::Aceita, digita(v, "1342", 0));
  TEST_ASSERT_EQUAL_UINT8(0, v.digitados());
}

void test_senha_errada_negada_e_conta_falha() {
  VerificadorSenha v("1342", cfg());
  TEST_ASSERT_EQUAL(ResultadoSenha::Negada, digita(v, "1343", 0));
  TEST_ASSERT_EQUAL_UINT8(1, v.falhas());
  TEST_ASSERT_EQUAL_UINT8(0, v.digitados());
}

void test_prefixo_ou_senha_maior_negados() {
  VerificadorSenha v("1342", cfg());
  TEST_ASSERT_EQUAL(ResultadoSenha::Negada, digita(v, "13421", 0));
  VerificadorSenha w("134211", cfg());
  TEST_ASSERT_EQUAL(ResultadoSenha::Negada, digita(w, "1342", 0));
}

void test_incompleta_nao_conta_falha_e_mantem_digitos() {
  VerificadorSenha v("1342", cfg());
  TEST_ASSERT_EQUAL(ResultadoSenha::Incompleta, digita(v, "13", 0));
  TEST_ASSERT_EQUAL_UINT8(0, v.falhas());
  TEST_ASSERT_EQUAL_UINT8(2, v.digitados());
  v.digito('4', 10);
  v.digito('2', 20);
  TEST_ASSERT_EQUAL(ResultadoSenha::Aceita, v.confirmar(30));
}

void test_apagar_limpa_digitacao() {
  VerificadorSenha v("1342", cfg());
  v.digito('9', 0);
  v.digito('9', 0);
  v.apagar();
  TEST_ASSERT_EQUAL_UINT8(0, v.digitados());
  TEST_ASSERT_EQUAL(ResultadoSenha::Aceita, digita(v, "1342", 10));
}

void test_buffer_cheio_ignora_digito() {
  VerificadorSenha v("1342", cfg());
  for (int i = 0; i < VerificadorSenha::MAX_DIGITOS; i++)
    TEST_ASSERT_EQUAL(ResultadoSenha::Ok, v.digito('1', 0));
  TEST_ASSERT_EQUAL(ResultadoSenha::Cheio, v.digito('1', 0));
  TEST_ASSERT_EQUAL_UINT8(VerificadorSenha::MAX_DIGITOS, v.digitados());
}

void test_tres_erros_bloqueiam() {
  VerificadorSenha v("1342", cfg());
  TEST_ASSERT_EQUAL(ResultadoSenha::Negada, digita(v, "1111", 0));
  TEST_ASSERT_EQUAL(ResultadoSenha::Negada, digita(v, "2222", 100));
  TEST_ASSERT_EQUAL(ResultadoSenha::Bloqueou, digita(v, "3333", 200));
  TEST_ASSERT_TRUE(v.bloqueado(200));
  TEST_ASSERT_EQUAL_UINT32(30000, v.restanteBloqueioMs(200));
  TEST_ASSERT_EQUAL_UINT32(20000, v.restanteBloqueioMs(10200));
}

void test_bloqueado_ignora_ate_senha_certa() {
  VerificadorSenha v("1342", cfg());
  for (int i = 0; i < 3; i++) digita(v, "0000", 0);
  TEST_ASSERT_EQUAL(ResultadoSenha::Bloqueado, v.digito('1', 1000));
  TEST_ASSERT_EQUAL_UINT8(0, v.digitados());
  TEST_ASSERT_EQUAL(ResultadoSenha::Bloqueado, v.confirmar(1000));
}

void test_bloqueio_expira() {
  VerificadorSenha v("1342", cfg());
  for (int i = 0; i < 3; i++) digita(v, "0000", 0);
  TEST_ASSERT_TRUE(v.bloqueado(29999));
  TEST_ASSERT_FALSE(v.bloqueado(30000));
  v.atualiza(30000);
  TEST_ASSERT_EQUAL(ResultadoSenha::Aceita, digita(v, "1342", 30000));
}

void test_bloqueio_progressivo_dobra_e_satura() {
  VerificadorSenha v("1342", cfg());  // base 30 s, máx 100 s
  uint32_t t = 0;
  const uint32_t esperado[] = {30000, 60000, 100000, 100000};
  for (int rodada = 0; rodada < 4; rodada++) {
    for (int i = 0; i < 3; i++) digita(v, "0000", t);
    TEST_ASSERT_EQUAL_UINT32(esperado[rodada], v.restanteBloqueioMs(t));
    t += esperado[rodada];
    v.atualiza(t);
  }
  TEST_ASSERT_EQUAL_UINT8(4, v.nivelBloqueio());
}

void test_acerto_zera_falhas_e_nivel() {
  VerificadorSenha v("1342", cfg());
  for (int i = 0; i < 3; i++) digita(v, "0000", 0);
  v.atualiza(30000);
  digita(v, "0000", 30000);
  TEST_ASSERT_EQUAL_UINT8(1, v.falhas());
  TEST_ASSERT_EQUAL(ResultadoSenha::Aceita, digita(v, "1342", 30010));
  TEST_ASSERT_EQUAL_UINT8(0, v.falhas());
  TEST_ASSERT_EQUAL_UINT8(0, v.nivelBloqueio());
}

void test_timeout_descarta_digitacao() {
  VerificadorSenha v("1342", cfg());
  v.digito('1', 1000);
  v.digito('3', 2000);
  TEST_ASSERT_FALSE(v.atualiza(11999));
  TEST_ASSERT_EQUAL_UINT8(2, v.digitados());
  TEST_ASSERT_TRUE(v.atualiza(12000));
  TEST_ASSERT_EQUAL_UINT8(0, v.digitados());
  TEST_ASSERT_EQUAL_UINT8(0, v.falhas());  // timeout não é falha
}

void test_timeout_sem_digitos_nao_dispara() {
  VerificadorSenha v("1342", cfg());
  TEST_ASSERT_FALSE(v.atualiza(50000));
}

void test_relogio_dando_volta() {
  VerificadorSenha v("1342", cfg());
  const uint32_t t0 = 0xFFFFF000u;  // millis() perto de estourar
  for (int i = 0; i < 3; i++) digita(v, "0000", t0);
  TEST_ASSERT_TRUE(v.bloqueado(t0 + 20000));  // passa de 0xFFFFFFFF
  TEST_ASSERT_FALSE(v.bloqueado(t0 + 30000));
}

void test_senha_vazia_nunca_aceita() {
  ConfigSenha c = cfg();
  c.tamanhoMin = 1;
  VerificadorSenha v("", c);
  v.digito('1', 0);
  TEST_ASSERT_EQUAL(ResultadoSenha::Negada, v.confirmar(0));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_senha_correta_aceita);
  RUN_TEST(test_senha_errada_negada_e_conta_falha);
  RUN_TEST(test_prefixo_ou_senha_maior_negados);
  RUN_TEST(test_incompleta_nao_conta_falha_e_mantem_digitos);
  RUN_TEST(test_apagar_limpa_digitacao);
  RUN_TEST(test_buffer_cheio_ignora_digito);
  RUN_TEST(test_tres_erros_bloqueiam);
  RUN_TEST(test_bloqueado_ignora_ate_senha_certa);
  RUN_TEST(test_bloqueio_expira);
  RUN_TEST(test_bloqueio_progressivo_dobra_e_satura);
  RUN_TEST(test_acerto_zera_falhas_e_nivel);
  RUN_TEST(test_timeout_descarta_digitacao);
  RUN_TEST(test_timeout_sem_digitos_nao_dispara);
  RUN_TEST(test_relogio_dando_volta);
  RUN_TEST(test_senha_vazia_nunca_aceita);
  return UNITY_END();
}
