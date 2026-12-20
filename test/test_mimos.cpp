// Os mimos (leva 95): o que o dedo faz em cima do bicho, e os dois gestos
// novos do acelerometro. So logica: numeros a mao, sem tela nem sensor.
#include <math.h>
#include "framework.h"
#include "shim/Arduino.h"
#include "../mimos.h"
#include "../gestos.h"
#include "imu_real.h"

TEST(mimos, cabeca_barriga_e_pulo) {
  LectorMimos m;
  CHECK(m.toque(true, 1000) == MIMO_CABECA);
  CHECK(m.toque(false, 5000) == MIMO_BARRIGA);
  CHECK_MSG(m.toque(false, 5300) == MIMO_PULO, "dois toques seguidos = pulinho");
  CHECK_MSG(m.toque(true, 9000) == MIMO_CABECA, "depois da pausa, comeca de novo");
  CHECK_MSG(m.toque(true, 9700) != MIMO_PULO, "0,7 s ja nao e toque duplo");
}

TEST(mimos, cocegas_e_depois_birra) {
  LectorMimos m;
  uint32_t ms = 1000;
  uint8_t r = 0;
  for (int i = 1; i < MIMO_DEMAIS_N; i++, ms += 250) {
    r = m.toque(false, ms);
    if (i >= MIMO_COCEGAS_N) CHECK_MSG(r == MIMO_COCEGAS, "toque " + std::to_string(i));
  }
  CHECK(m.toque(false, ms) == MIMO_IRRITADO);
  CHECK_MSG(m.toque(true, ms + 2000) == MIMO_IRRITADO, "segue emburrado");
  CHECK_MSG(m.toque(true, ms + MIMO_EMBURRADO_MS + 100) == MIMO_CABECA, "e passa");
}

static uint8_t traco(LectorMimos &m, int x0, int x1, int y0, int y1, int n) {
  uint8_t r = 0;
  for (int i = 0; i <= n; i++) {
    uint8_t v = m.arrasta((int16_t)(x0 + (x1 - x0) * i / n), (int16_t)(y0 + (y1 - y0) * i / n));
    if (v) r = v;
  }
  return r;
}

TEST(mimos, alisar_e_vai_e_vem_e_deslizar_nao) {
  LectorMimos m;
  m.apoia(300, 200);
  CHECK_MSG(traco(m, 300, 130, 200, 215, 12) == 0, "deslizar para o lado abre tela");
  m.apoia(230, 290);
  CHECK_MSG(traco(m, 230, 238, 290, 120, 12) == 0, "deslizar para cima abre a ficha");
  m.apoia(200, 200);
  uint8_t r = traco(m, 200, 260, 200, 205, 6);
  r |= traco(m, 260, 200, 205, 200, 6);
  CHECK_MSG(r == 0, "uma volta so ainda nao e alisar");
  r = traco(m, 200, 260, 200, 205, 6);
  CHECK(r == MIMO_ALISAR);
  CHECK_MSG(m.disparou() && traco(m, 260, 200, 200, 200, 6) == 0, "uma vez por dedo");
}

TEST(mimos, circulo_gira_nos_dois_sentidos) {
  for (int s = -1; s <= 1; s += 2)
    for (int ini = 0; ini < 360; ini += 45) {
      LectorMimos m;
      uint8_t r = 0;
      for (int i = 0; i <= 36; i++) {
        float a = (ini + s * i * 10.5f) * 0.0174533f;
        int16_t x = (int16_t)(233 + 70 * cosf(a)), y = (int16_t)(210 + 70 * sinf(a));
        if (!i) m.apoia(x, y);
        uint8_t v = m.arrasta(x, y);
        if (v) r = v;
      }
      CHECK_MSG(r == MIMO_GIRO, "comecando em " + std::to_string(ini) + " saiu " + std::to_string(r));
    }
}

TEST(mimos, dedo_tremendo_parado_nao_e_nada) {
  LectorMimos m;
  m.apoia(233, 200);
  for (int i = 0; i < 200; i++)
    CHECK(m.arrasta((int16_t)(233 + (i % 3) * 4 - 4), (int16_t)(200 + (i % 5) * 3)) == 0);
}

// ---- o movimento

static void parado(LectorGestos &g, uint32_t &ms, float x, int n) {
  for (int i = 0; i < n; i++, ms += 20) g.muestra(x, 0, sqrtf(1 - x * x), ms);
}

TEST(mimos, um_baque_nao_deixa_tonto) {
  LectorGestos g;
  g.reset();
  uint32_t ms = 1000;
  for (int k = 0; k < 10; k++) {           // dez baques, um por segundo
    parado(g, ms, 0, 50);
    g.muestra(0, 0, 5.0f, ms);
    ms += 100;
  }
  CHECK(!g.leer().tonto);
}

// A gravacao de verdade, pelos eixos de verdade.
TEST(mimos, a_gravacao_da_placa_da_os_gestos_certos) {
  LectorGestos g;
  g.reset();
  int esq = 0, dir = 0, ladMesa = 0, tontoSim = 0, tontoNao = 0, bruSim = 0, bruNao = 0;
  for (auto &a : IMU_REAL) {
    float x, y, z;
    ejesDePantalla(a.x, a.y, a.z, &x, &y, &z);
    g.muestra(x, y, z, a.ms + 1000);
    Gestos r = g.leer();
    if (a.ms < 7000 && r.ladeira == -1) esq++;
    if (a.ms > 8000 && a.ms < 14000 && r.ladeira == 1) dir++;
    if (a.ms > 38000 && r.ladeira) ladMesa++;
    if (r.tonto) (a.ms > 26000 && a.ms < 31000 ? tontoSim : tontoNao)++;
    if (r.bocabajo) (a.ms > 15000 && a.ms < 24500 ? bruSim : bruNao)++;
  }
  CHECK_MSG(esq > 30, "esquerda: " + std::to_string(esq));
  CHECK_MSG(dir > 30, "direita: " + std::to_string(dir));
  CHECK_MSG(ladMesa == 0, "na mesa nao ha ladeira: " + std::to_string(ladMesa));
  CHECK_MSG(tontoSim >= 1, "chacoalhou e nao ficou tonto");
  CHECK_MSG(tontoNao == 0, "ficou tonto sem chacoalhar: " + std::to_string(tontoNao));
  CHECK_MSG(bruSim == 1, "virada para baixo: " + std::to_string(bruSim));
  CHECK_MSG(bruNao == 0, "se achou de brucos sem estar: " + std::to_string(bruNao));
}

TEST(mimos, ladeira_espera_filtra_e_solta) {
  LectorGestos g;
  g.reset();
  uint32_t ms = 1000;
  parado(g, ms, 0.25f, 200);
  CHECK_MSG(g.leer().ladeira == 0, "a mao nunca esta reta: pouco nao conta");
  parado(g, ms, 0.6f, 15);
  CHECK_MSG(g.leer().ladeira == 0, "0,3 s ainda e mexer a mao");
  parado(g, ms, 0.6f, 60);
  CHECK(g.leer().ladeira == 1);
  CHECK_MSG(g.leer().ladeira == 1, "e postura: nao se gasta ao ler");
  parado(g, ms, 0.30f, 60);
  CHECK_MSG(g.leer().ladeira == 1, "no limite nao pode ficar tremendo");
  parado(g, ms, 0, 60);
  CHECK(g.leer().ladeira == 0);
  parado(g, ms, -0.6f, 90);
  CHECK(g.leer().ladeira == -1);
}
