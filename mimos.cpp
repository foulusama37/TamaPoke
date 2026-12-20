#include "mimos.h"
#include <math.h>
#include <stdlib.h>

uint32_t mimoDura(uint8_t m) {
  switch (m) {
    case MIMO_CABECA:   return 900;
    case MIMO_BARRIGA:  return 1000;
    case MIMO_ALISAR:   return 1600;
    case MIMO_PULO:     return 620;
    case MIMO_COCEGAS:  return 1500;
    case MIMO_IRRITADO: return 2400;
    case MIMO_GIRO:     return 1120;
    case MIMO_TONTO:    return 2800;
    default:            return 0;
  }
}

void LectorMimos::reset() { *this = LectorMimos(); }

uint8_t LectorMimos::toque(bool cabeca, uint32_t ms) {
  if (emburrado(ms)) return MIMO_IRRITADO;
  const uint32_t d = ms - ult_;
  if (!n_ || d > MIMO_PAUSA_MS) n_ = 0;
  ult_ = ms;
  if (n_ < 255) n_++;
  if (n_ >= MIMO_DEMAIS_N) {
    n_ = 0;
    birra_ = ms ? ms : 1;
    return MIMO_IRRITADO;
  }
  if (n_ >= MIMO_COCEGAS_N) return MIMO_COCEGAS;
  if (n_ == 2 && d <= MIMO_DUPLO_MS) return MIMO_PULO;
  return cabeca ? MIMO_CABECA : MIMO_BARRIGA;
}

void LectorMimos::apoia(int16_t x, int16_t y) {
  feito_ = false;
  minX_ = maxX_ = ponta_ = px_ = x;
  minY_ = maxY_ = py_ = y;
  lado_ = 0;
  voltas_ = 0;
  soma_ = 0;
  temAng_ = false;
}

uint8_t LectorMimos::arrasta(int16_t x, int16_t y) {
  if (feito_) return MIMO_NADA;
  if (x < minX_) minX_ = x;
  if (x > maxX_) maxX_ = x;
  if (y < minY_) minY_ = y;
  if (y > maxY_) maxY_ = y;

  // ALISAR: mudou de lado N vezes sem sair da mesma altura. Deslizar para
  // abrir uma tela nunca muda de lado, e e isso que separa os dois.
  if (!lado_) {
    if (abs(x - ponta_) >= MIMO_VOLTA_PX) { lado_ = x > ponta_ ? 1 : -1; ponta_ = x; }
  } else if ((x - ponta_) * lado_ > 0) {
    ponta_ = x;
  } else if (abs(x - ponta_) >= MIMO_VOLTA_PX) {
    lado_ = (int8_t)-lado_;
    ponta_ = x;
    voltas_++;
  }
  if (voltas_ >= MIMO_ALISAR_N && maxY_ - minY_ < MIMO_ALISAR_ALTO) {
    feito_ = true;
    return MIMO_ALISAR;
  }

  // GIRO: quanto a DIRECAO do dedo virou, com sinal. Num circulo soma 360
  // sempre para o mesmo lado; num vai e vem o salto e de ~180 e nao conta.
  const int dx = x - px_, dy = y - py_;
  if (dx * dx + dy * dy >= MIMO_PASSO_PX * MIMO_PASSO_PX) {
    const float a = atan2f((float)dy, (float)dx) * 57.29578f;
    if (temAng_) {
      float g = a - ang_;
      if (g > 180) g -= 360;
      if (g < -180) g += 360;
      if (fabsf(g) < 120) soma_ += g;
      else soma_ = 0;
    }
    ang_ = a;
    temAng_ = true;
    px_ = x;
    py_ = y;
    if (fabsf(soma_) >= MIMO_GIRO_GRAUS && maxX_ - minX_ >= MIMO_GIRO_LADO &&
        maxY_ - minY_ >= MIMO_GIRO_LADO) {
      feito_ = true;
      return MIMO_GIRO;
    }
  }
  return MIMO_NADA;
}
