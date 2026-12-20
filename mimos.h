#pragma once
#include <stdint.h>

// OS MIMOS: o que o dedo faz em cima do bicho (leva 95). Pedido no Discord:
// alisar, cabeca, barriga, cocegas, pulinho e giro.
//
// Como gestos.h: aqui so se DECIDE, com numeros e um relogio. Nao toca a tela
// nem o bicho, e por isso entra na bateria de testes.

enum : uint8_t {
  MIMO_NADA = 0,
  MIMO_CABECA,     // toque na cabeca: faz que sim
  MIMO_BARRIGA,    // toque na barriga: balanca
  MIMO_ALISAR,     // vai e vem com o dedo
  MIMO_PULO,       // toque duplo
  MIMO_COCEGAS,    // muitos toques seguidos
  MIMO_IRRITADO,   // cocegas demais
  MIMO_GIRO,       // um circulo com o dedo
  MIMO_TONTO,      // chacoalhao (gestos.h)
};

// --- toques ---
#define MIMO_DUPLO_MS      400   // entre os dois toques do pulinho
#define MIMO_PAUSA_MS      900   // sem toque por isto, a conta recomeca
#define MIMO_COCEGAS_N       5   // toques seguidos para virar cocegas
#define MIMO_DEMAIS_N       14   // e para ele se irritar
#define MIMO_EMBURRADO_MS 5000   // quanto dura a birra

// --- dedo arrastando ---
#define MIMO_VOLTA_PX       18   // menos que isto nao e mudar de lado
#define MIMO_ALISAR_N        2   // quantas vezes muda de lado
#define MIMO_ALISAR_ALTO    70   // mais alto que isto ja nao e alisar
#define MIMO_PASSO_PX       12   // pedaco minimo para medir a direcao
#define MIMO_GIRO_GRAUS  300.0f
#define MIMO_GIRO_LADO      60   // o circulo tem que ter corpo nos dois eixos

uint32_t mimoDura(uint8_t m);    // ms de cada reacao

class LectorMimos {
 public:
  void reset();
  // Um toque curto. `cabeca` = caiu na parte de cima do bicho.
  uint8_t toque(bool cabeca, uint32_t ms);
  // O dedo apoiado: comeca, e cada posicao nova. Devolve o mimo UMA vez por
  // gesto; depois disso o dedo ja gastou a vez (disparou()).
  void apoia(int16_t x, int16_t y);
  uint8_t arrasta(int16_t x, int16_t y);
  bool disparou() const { return feito_; }
  bool emburrado(uint32_t ms) const { return birra_ && ms - birra_ < MIMO_EMBURRADO_MS; }

 private:
  uint32_t ult_ = 0, birra_ = 0;
  uint8_t n_ = 0;
  bool feito_ = true;
  int16_t minX_ = 0, maxX_ = 0, minY_ = 0, maxY_ = 0;
  int16_t ponta_ = 0;            // o extremo do lado para onde vai
  int8_t lado_ = 0;
  uint8_t voltas_ = 0;
  int16_t px_ = 0, py_ = 0;      // ultimo ponto da conta do giro
  float ang_ = 0, soma_ = 0;
  bool temAng_ = false;
};
