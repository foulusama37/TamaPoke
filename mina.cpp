#include "mina.h"
#include "mina_art.h"

static const MinaCoisa &coisa(const MinaObj &o) { return o.ferro ? MINA_FERRO[o.q] : MINA_TBL[o.q]; }

uint32_t Mina::sorteia(uint32_t n) {
  rng ^= rng << 13;
  rng ^= rng >> 17;
  rng ^= rng << 5;
  return n ? rng % n : 0;
}

bool Mina::ocupa(const MinaObj &o, int x, int y) const {
  const MinaCoisa &c = coisa(o);
  x -= o.x;
  y -= o.y;
  if (x < 0 || y < 0 || x >= c.w || y >= c.h) return false;
  return (c.pat >> (y * c.w + x)) & 1;
}

bool Mina::cabe(const MinaObj &o) const {
  for (int y = 0; y < MINA_H; y++)
    for (int x = 0; x < MINA_W; x++) {
      if (!ocupa(o, x, y)) continue;
      for (uint8_t k = 0; k < nObj; k++)
        if (ocupa(obj[k], x, y)) return false;
    }
  return true;
}

bool Mina::poe(uint8_t q, bool ferro) {
  if (nObj >= MINA_MAX_OBJ) return false;
  MinaObj o;
  o.q = q;
  o.ferro = ferro;
  const MinaCoisa &c = coisa(o);
  for (uint8_t t = 0; t < 60; t++) {
    o.x = (uint8_t)sorteia(MINA_W - c.w + 1);
    o.y = (uint8_t)sorteia(MINA_H - c.h + 1);
    if (cabe(o)) {
      obj[nObj++] = o;
      return true;
    }
  }
  return false;
}

void Mina::nova(uint32_t semente, uint8_t maxFrag) {
  rng = semente * 2654435761u ^ 0x9E3779B9u;
  if (!rng) rng = 1;
  for (uint8_t k = 0; k < 8; k++) sorteia(1);
  nObj = golpes = 0;
  for (auto &linha : terra)
    for (uint8_t &c : linha) {
      const uint32_t r = sorteia(100);
      c = r < 10 ? 2 : r < 25 ? 3 : r < 60 ? 4 : r < 85 ? 5 : 6;
    }
  uint8_t faltaPor = (uint8_t)(2 + sorteia(2)), frag = 0;      // 2 ou 3 coisas
  for (uint16_t t = 0; t < 300 && faltaPor; t++) {
    uint32_t total = 0;
    for (const MinaCoisa &c : MINA_TBL) total += c.peso;
    uint32_t r = sorteia(total);
    uint8_t q = 0;
    while (r >= MINA_TBL[q].peso) r -= MINA_TBL[q++].peso;
    if (!MINA_TBL[q].id) {
      if (frag >= maxFrag) continue;
    } else {
      bool ja = false;
      for (uint8_t k = 0; k < nObj; k++) if (MINA_TBL[obj[k].q].id == MINA_TBL[q].id) ja = true;
      if (ja) continue;
    }
    if (!poe(q, false)) continue;
    if (!MINA_TBL[q].id) frag++;
    faltaPor--;
  }
  for (uint8_t k = (uint8_t)(2 + sorteia(3)); k; k--) poe((uint8_t)sorteia(MINA_FERROS), true);
}

uint8_t Mina::faltam() const {
  uint8_t n = 0;
  for (uint8_t k = 0; k < nObj; k++) if (!obj[k].ferro && !obj[k].achado) n++;
  return n;
}

uint8_t Mina::bate(int x, int y, bool marreta, uint16_t *novos) {
  static const uint8_t TIRA[2][9] = { { 0, 1, 0, 1, 2, 1, 0, 1, 0 }, { 1, 2, 1, 2, 2, 2, 1, 2, 1 } };
  if (novos) *novos = 0;
  if (x < 0 || y < 0 || x >= MINA_W || y >= MINA_H || acabou()) return MINA_TERRA;
  golpes = (uint8_t)(golpes + (marreta ? 2 : 1));
  bool ferro = false;
  for (uint8_t k = 0; k < nObj; k++) if (obj[k].ferro && ocupa(obj[k], x, y)) ferro = true;
  if (ferro && terra[y][x] <= 2) {          // bateu no ferro: so limpa a cela dele
    terra[y][x] = 0;
    return MINA_BATEU_FERRO;
  }
  for (int k = 0; k < 9; k++) {
    const int xx = x + k % 3 - 1, yy = y + k / 3 - 1;
    if (xx < 0 || yy < 0 || xx >= MINA_W || yy >= MINA_H) continue;
    const uint8_t t = TIRA[marreta ? 1 : 0][k];
    terra[yy][xx] = terra[yy][xx] > t ? (uint8_t)(terra[yy][xx] - t) : 0;
  }
  uint8_t r = MINA_TERRA;
  for (uint8_t k = 0; k < nObj; k++) {
    MinaObj &o = obj[k];
    if (o.ferro || o.achado) continue;
    bool tudo = true;
    for (int yy = 0; yy < MINA_H; yy++)
      for (int xx = 0; xx < MINA_W; xx++)
        if (terra[yy][xx] && ocupa(o, xx, yy)) tudo = false;
    if (tudo) {
      o.achado = true;
      r = MINA_ACHOU;
      if (novos) *novos |= (uint16_t)(1u << k);
    }
  }
  return r;
}
