#pragma once
// Verificador de senha + bloqueio progressivo em C++ puro (sem Arduino.h): testável no host.
//
// - Dígitos chegam um a um (digito()), apagar() limpa a digitação, confirmar() testa.
// - Comparação em tempo constante (não "vaza" quantos dígitos estavam certos).
// - Após maxFalhas erros seguidos, bloqueia por bloqueioBaseMs; cada novo bloqueio
//   dobra o tempo (até bloqueioMaxMs). Acerto zera falhas e nível de bloqueio.
// - Digitação parada por mais que timeoutDigitacaoMs é descartada (atualiza()).
#include <stdint.h>
#include <stddef.h>

enum class ResultadoSenha : uint8_t {
  Ok,           // dígito aceito / nada a relatar
  Cheio,        // buffer cheio: dígito ignorado
  Incompleta,   // confirmar() com menos dígitos que o mínimo (não conta como falha)
  Aceita,       // senha correta
  Negada,       // senha errada (conta falha)
  Bloqueou,     // senha errada que disparou o bloqueio
  Bloqueado,    // entrada ignorada: teclado bloqueado
};

struct ConfigSenha {
  uint8_t  tamanhoMin          = 4;
  uint32_t timeoutDigitacaoMs  = 10000;
  uint8_t  maxFalhas           = 3;
  uint32_t bloqueioBaseMs      = 30000;
  uint32_t bloqueioMaxMs       = 600000;  // 10 min
};

class VerificadorSenha {
 public:
  static const uint8_t MAX_DIGITOS = 8;

  // senha: string de caracteres (ex. "1342"); truncada em MAX_DIGITOS.
  explicit VerificadorSenha(const char* senha, const ConfigSenha& cfg = ConfigSenha());

  ResultadoSenha digito(char d, uint32_t agora);
  void apagar();
  ResultadoSenha confirmar(uint32_t agora);

  // Chame todo loop: expira a digitação parada e libera o bloqueio vencido.
  // Retorna true se descartou uma digitação por timeout.
  bool atualiza(uint32_t agora);

  bool bloqueado(uint32_t agora) const;
  uint32_t restanteBloqueioMs(uint32_t agora) const;
  uint8_t digitados() const { return n_; }
  uint8_t falhas() const { return falhas_; }
  uint8_t nivelBloqueio() const { return nivel_; }
  uint8_t tamanhoSenha() const { return tamSenha_; }

 private:
  bool confere() const;

  ConfigSenha cfg_;
  char     senha_[MAX_DIGITOS] = {};
  uint8_t  tamSenha_ = 0;
  char     buf_[MAX_DIGITOS] = {};
  uint8_t  n_ = 0;
  uint32_t ultimaTecla_ = 0;
  uint8_t  falhas_ = 0;
  uint8_t  nivel_ = 0;        // quantos bloqueios seguidos (dobra o tempo)
  bool     travado_ = false;
  uint32_t travadoEm_ = 0;
  uint32_t duracao_ = 0;
};
