// A MINERACAO (leva 96): a parede, sem tela nenhuma. Regras do minijogo do
// Anil (MiningGameScene): cada cela tem de 2 a 6 de terra, a picareta tira 2
// no meio e 1 nos lados, a marreta tira mais e racha o dobro, e o ferro nao
// deixa passar. O quadro deles e 13x10 e aguenta 49; o nosso e 10x8 e 38.
#pragma once
#include <stdint.h>

#define MINA_W 10
#define MINA_H 8
#define MINA_AGUENTA 38
#define MINA_MAX_OBJ 10

enum : uint8_t { MINA_TERRA = 0, MINA_ACHOU, MINA_BATEU_FERRO };

struct MinaObj {
  uint8_t q = 0;               // linha de MINA_TBL, ou de MINA_FERRO
  uint8_t x = 0, y = 0;
  bool ferro = false, achado = false;
};

class Mina {
public:
  uint8_t terra[MINA_H][MINA_W] = { { 0 } };
  MinaObj obj[MINA_MAX_OBJ];
  uint8_t nObj = 0;
  uint8_t golpes = 0;
  // `maxFrag`: quantos Fragmentos Mega esta parede pode ter (o limite do dia).
  void nova(uint32_t semente, uint8_t maxFrag);
  // Bate na cela. Devolve MINA_*; `novos` = mascara dos objetos que acabaram
  // de ficar inteiros a mostra.
  uint8_t bate(int x, int y, bool marreta, uint16_t *novos = nullptr);
  bool ocupa(const MinaObj &o, int x, int y) const;
  uint8_t faltam() const;
  bool caiu() const { return golpes >= MINA_AGUENTA; }
  bool acabou() const { return caiu() || !faltam(); }
private:
  uint32_t rng = 1;
  uint32_t sorteia(uint32_t n);
  bool cabe(const MinaObj &o) const;
  bool poe(uint8_t q, bool ferro);
};
