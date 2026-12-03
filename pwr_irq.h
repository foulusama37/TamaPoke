// pwr_irq.h — decodifica o INTSTS2 do AXP2101 (botao PWR), lido a mao.
//
// Por que nao pmu.getIrqStatus(): a XPowersLib 0.3.3 guarda uma leitura I2C
// que falhou (-1) como 0xFF no statusRegister, e 0xFF tem ligados o bit do
// toque curto E os dos dois flancos. Uma falha de barramento virava um toque
// no PWR: a tela acendia/apagava sozinha (socquique/TamaPoke#47, Mu-Muu).
// Aqui -1 e "sem leitura" e nao mexe em nada.
//
// Header so com logica pura para a bateria do PC testar sem a biblioteca;
// rtcbat.cpp confere com static_assert que os bits batem com a XPowersLib.
#pragma once
#include <stdint.h>

// bits do INTSTS2 (= bits 8..15 do mapa de IRQ da XPowersLib, >> 8)
static const uint8_t PWR_BIT_SOBE  = 0x01;  // PKEY_POSITIVE_IRQ, _BV(8): soltar
static const uint8_t PWR_BIT_DESCE = 0x02;  // PKEY_NEGATIVE_IRQ, _BV(9): apertar
static const uint8_t PWR_BIT_CURTO = 0x08;  // PKEY_SHORT_IRQ,   _BV(11)

struct PwrIrq {
  bool ok;     // a leitura veio; sem isto, nao limpar nem concluir nada
  bool curto;  // toque curto
  bool desce;  // flanco negativo (PWRON e ativo em BAIXO): apertou
  bool sobe;   // flanco positivo: soltou
};

inline PwrIrq pwrDecodifica(int st) {
  PwrIrq e = {false, false, false, false};
  if (st < 0) return e;
  e.ok = true;
  e.curto = (st & PWR_BIT_CURTO) != 0;
  e.desce = (st & PWR_BIT_DESCE) != 0;
  e.sobe = (st & PWR_BIT_SOBE) != 0;
  return e;
}
