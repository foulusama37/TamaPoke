#pragma once
// SHA-256 portatil (FIPS 180-4), o MESMO codigo na placa e no PC: e com ele
// que a atualizacao pelo Wi-Fi confere cada arquivo baixado contra a lista
// da release. Usar o mbedtls na placa e outra coisa no PC deixaria os
// testes provando um codigo que a placa nao roda.
#include <stddef.h>
#include <stdint.h>

struct Sha256 {
  uint32_t h[8];
  uint8_t buf[64];
  uint64_t total;
  uint8_t nbuf;

  void inicia();
  void soma(const uint8_t *d, size_t n);
  void fim(uint8_t out[32]);
};

// 64 caracteres hex minusculos + o 0
void sha256Hex(const uint8_t dig[32], char out[65]);
