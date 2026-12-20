// AS ATIVIDADES (leva 96): a Expedicao Mega, os fragmentos e a mineracao.
// So regras; a tela esta em test_ui.cpp.
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../pet.h"
#include "../mina.h"
#include "../mina_art.h"
#include <string>
#include <string.h>
#include <filesystem>

void mockSdRoot(const char *p);
const char *mockSdRootGet();
// Uma tarjeta so nossa: as caixas que outro teste deixou entravam na lista.
struct SdLimpa {
  std::string antes = mockSdRootGet();
  SdLimpa() {
    std::error_code ec;
    std::filesystem::remove_all("build/sd_ativ", ec);
    std::filesystem::create_directories("build/sd_ativ", ec);
    mockSdRoot("build/sd_ativ");
  }
  ~SdLimpa() { mockSdRoot(antes.c_str()); }
};

#define T0 1760000000u

static uint8_t pedraDe(int16_t base, int qual = 0) {
  for (uint16_t i = 1; i < ITEM_COUNT; i++) {
    const int16_t f = Pet::expFila((uint8_t)i);
    if (f >= 0 && MEGA_TBL[f].base == base && !qual--) return (uint8_t)i;
  }
  return 0;
}
static void nasce(Pet &p, int16_t dex) {
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(dex);
  for (int i = 0; i < 3; i++) p.eggTap();
  memset(p.bag, 0, sizeof(p.bag));
}
static ExpCand cand(int16_t dex, uint8_t nivel, bool shiny = false) {
  ExpCand c;
  c.dex = dex;
  c.nivel = nivel;
  c.shiny = shiny;
  return c;
}

TEST(ativ, a_meta_e_vinte_e_trinta_nos_lendarios) {
  int normais = 0, lend = 0;
  for (uint16_t i = 1; i < ITEM_COUNT; i++) {
    const int16_t f = Pet::expFila((uint8_t)i);
    CHECK_MSG((f >= 0) == (Pet::expMeta((uint8_t)i) > 0), ITEM_TBL[i].name);
    if (f < 0) continue;
    if (Pet::expMeta((uint8_t)i) == EXP_META_LEG) lend++; else normais++;
  }
  CHECK_MSG(normais > 80, std::to_string(normais));
  CHECK_MSG(lend > 0, "nenhuma megapedra de lendario");
  CHECK_EQ((int)Pet::expMeta(pedraDe(6)), EXP_META);
  CHECK_EQ((int)Pet::expMeta(pedraDe(150)), EXP_META_LEG);
  CHECK_EQ((int)Pet::expMeta(0), 0);
  CHECK_EQ((int)Pet::expMeta(255), 0);
}

TEST(ativ, a_nota_e_um_mais_tipo_mais_nivel) {
  const uint8_t p = pedraDe(94);                 // Gengar: fantasma/veneno
  CHECK_EQ((int)Pet::expNota(25, 10, p), 1);     // Pikachu fraco
  CHECK_EQ((int)Pet::expNota(25, 60, p), 2);     // forte
  CHECK_EQ((int)Pet::expNota(23, 10, p), 2);     // Ekans: veneno
  CHECK_EQ((int)Pet::expNota(24, 45, p), 3);
  CHECK_EQ((int)Pet::expGanho(3), 1);
  CHECK_EQ((int)Pet::expGanho(5), 2);
  CHECK_EQ((int)Pet::expGanho(7), 2);
  CHECK_EQ((int)Pet::expGanho(8), 3);
  CHECK_EQ((int)Pet::expGanho(9), 3);
}

TEST(ativ, vai_por_oito_horas_e_paga_uma_vez_so) {
  Pet p;
  nasce(p, 4);
  const uint8_t ped = pedraDe(94);
  const ExpCand q[3] = { cand(24, 50), cand(94, 50, true), cand(110, 50) };
  CHECK_MSG(!p.expComeca(0, ped, q), "sem relogio nao pode ir");
  CHECK_MSG(!p.expComeca(T0, 1, q), "uma pocao nao e megapedra");
  CHECK(p.expComeca(T0, ped, q));
  CHECK_EQ((int)p.ativ.brilho, 2);
  CHECK_MSG(!p.expComeca(T0, ped, q), "duas ao mesmo tempo");
  CHECK_EQ((int)p.expFalta(T0 + 60), EXP_MIN - 1);
  ExpResumo r;
  CHECK_MSG(!p.expRecebe(T0 + EXP_MIN * 60 - 1, r), "pagou antes da hora");
  // desligou e ligou no meio do caminho: segue fora
  Pet b;
  b.begin();
  CHECK(b.expAtiva());
  CHECK_EQ((int)b.ativ.item, (int)ped);
  CHECK_EQ((int)b.ativ.dex[1], 94);
  CHECK(b.expRecebe(T0 + EXP_MIN * 60, r));
  CHECK_EQ((int)r.ganho, 3);
  CHECK_EQ((int)r.antes, 0);
  CHECK_EQ((int)r.depois, 3);
  CHECK_EQ((int)r.dex[2], 110);
  CHECK_MSG(!b.expRecebe(T0 + EXP_MIN * 120, r), "pagou duas vezes");
  // e a luz cortada logo a seguir tambem nao paga de novo
  Pet c;
  c.begin();
  CHECK(!c.expAtiva());
  CHECK_EQ((int)c.fragDe(ped), 3);
}

TEST(ativ, relogio_atrasado_nao_prende_ninguem_fora) {
  Pet p;
  nasce(p, 4);
  const ExpCand q[3] = { cand(1, 5), cand(4, 5), cand(7, 5) };
  CHECK(p.expComeca(T0, pedraDe(6), q));
  const uint32_t antes = T0 - 30 * 86400;
  CHECK_EQ((int)p.expFalta(antes), EXP_MIN);
  CHECK_EQ((int)p.expFalta(antes + EXP_MIN * 60), 0);
}

TEST(ativ, conta_cheia_vira_pedra_e_a_sobra_serve_para_outra) {
  Pet p;
  nasce(p, 4);
  const uint8_t ped = pedraDe(6);
  CHECK(!p.fragPoe(ped, 19));
  CHECK_EQ((int)p.bag[ped], 0);
  CHECK(p.fragPoe(ped, 3));
  CHECK_EQ((int)p.bag[ped], 1);
  CHECK_EQ((int)p.fragDe(ped), 0);
  CHECK_EQ((int)p.ativ.livres, 2);
  // os livres completam outra, sem gastar mais do que falta
  const uint8_t outra = pedraDe(94);
  p.ativ.livres = 50;
  CHECK(!p.fragPoe(outra, 5));
  bool cheia = false;
  CHECK_EQ((int)p.fragUsaLivres(outra, &cheia), 15);
  CHECK(cheia);
  CHECK_EQ((int)p.ativ.livres, 35);
  CHECK_EQ((int)p.bag[outra], 1);
  CHECK_EQ((int)p.fragUsaLivres(1, &cheia), 0);
}

TEST(ativ, com_99_na_bolsa_nao_se_perde_fragmento) {
  Pet p;
  nasce(p, 4);
  const uint8_t ped = pedraDe(6);
  p.bag[ped] = 99;
  p.fragPoe(ped, 18);
  CHECK(!p.fragPoe(ped, 3));
  CHECK_EQ((int)p.bag[ped], 99);
  CHECK_EQ((int)p.fragDe(ped) + p.ativ.livres, 21);
  bool c;
  CHECK_EQ((int)p.fragUsaLivres(ped, &c), 0);
}

TEST(ativ, a_pedra_numero_25_nao_apaga_fragmentos) {
  Pet p;
  nasce(p, 4);
  int postos = 0, pedras = 0;
  for (uint16_t i = 1; i < ITEM_COUNT && pedras < FRAG_PEDRAS + 6; i++) {
    if (Pet::expFila((uint8_t)i) < 0) continue;
    const uint8_t n = (uint8_t)(1 + pedras % 5);
    p.fragPoe((uint8_t)i, n);
    postos += n;
    pedras++;
    CHECK_EQ((int)p.fragDe((uint8_t)i), (int)n);
  }
  int soma = p.ativ.livres;
  for (auto &f : p.ativ.frag) soma += f.n;
  CHECK_EQ(soma, postos);
}

TEST(ativ, a_lista_de_pedras_comeca_pelo_que_ja_esta_a_meio) {
  Pet p;
  nasce(p, 4);
  static uint8_t l[ITEM_COUNT];
  for (uint8_t i = 0; i < p.expPedras(l, 255); i++)
    CHECK_MSG(p.isRegistered(MEGA_TBL[Pet::expFila(l[i])].base) || p.speciesId == MEGA_TBL[Pet::expFila(l[i])].base,
              "ofereceu a pedra de quem nunca teve");
  p.speciesId = 6;                               // as duas do Charizard
  p.fragPoe(pedraDe(94), 4);
  const uint8_t n = p.expPedras(l, 255);
  CHECK_MSG(n >= 3, std::to_string(n));
  CHECK_EQ((int)l[0], (int)pedraDe(94));
  CHECK_MSG((l[1] == pedraDe(6, 0) && l[2] == pedraDe(6, 1)) || (l[2] == pedraDe(6, 0) && l[1] == pedraDe(6, 1)),
            "as do titular vem a seguir");
  for (uint8_t i = 0; i < n; i++)
    for (uint8_t j = 0; j < i; j++) CHECK_MSG(l[i] != l[j], "pedra repetida");
}

TEST(ativ, os_candidatos_vem_por_nota_e_um_por_especie) {
  SdLimpa sd;
  Pet p;
  nasce(p, 4);
  for (uint8_t i = 0; i < BANK_SLOTS; i++) p.bank[i] = StoredMon{};
  auto poe = [&](uint8_t k, int16_t dex, uint16_t nv) {
    p.bank[k].species = dex;
    p.bank[k].exp = Pet::expForLevel(nv);
  };
  poe(0, 16, 60);
  poe(1, 23, 10);
  poe(2, 23, 50);
  poe(3, 25, 5);
  poe(4, 16, 3);
  static ExpCand l[EXP_LISTA];
  const uint8_t n = p.expCandidatos(pedraDe(94), l, EXP_LISTA);
  CHECK_EQ((int)n, 3);
  CHECK_EQ((int)l[0].dex, 23);
  CHECK_EQ((int)l[0].nivel, 50);
  CHECK_EQ((int)l[0].nota, 3);
  CHECK_EQ((int)l[1].dex, 16);
  CHECK_EQ((int)l[1].nivel, 60);
  CHECK_EQ((int)l[2].dex, 25);
  // uma lista curta fica com os melhores, e nao com os primeiros
  CHECK_EQ((int)p.expCandidatos(pedraDe(94), l, 2), 2);
  CHECK_EQ((int)l[0].dex, 23);
  CHECK_EQ((int)l[1].dex, 16);
  for (uint8_t i = 0; i < BANK_SLOTS; i++) poe(i, (int16_t)(1 + i), 20);
  CHECK_EQ((int)p.expCandidatos(pedraDe(94), l, 10), 10);
  for (int i = 1; i < 10; i++) CHECK(l[i - 1].nota >= l[i].nota);
  // e quem esta numa caixa FECHADA tambem conta
  for (uint8_t i = 0; i < BANK_SLOTS; i++) p.bank[i] = StoredMon{};
  poe(0, 24, 70);
  CHECK(p.boxGo(5));
  poe(0, 25, 70);
  CHECK_EQ((int)p.expCandidatos(pedraDe(94), l, EXP_LISTA), 2);
  CHECK_EQ((int)l[0].dex, 24);
}

TEST(ativ, a_mina_gasta_energia_e_da_tres_fragmentos_por_dia) {
  Pet p;
  nasce(p, 4);
  p.energy = 100;
  CHECK(p.minaComeca());
  CHECK_MSG(p.energy < 100, "minerar saiu de graca");
  p.energy = 0;
  CHECK_MSG(!p.minaComeca(), "minerou sem energia");
  const uint8_t ganhos[6] = { 0, 33, 0, 0, 0, 33 };
  CHECK_EQ((int)p.minaFragHoje(), MINA_FRAG_DIA);
  p.minaFim(ganhos, 6);
  CHECK_EQ((int)p.ativ.livres, MINA_FRAG_DIA);
  CHECK_EQ((int)p.bag[33], 2);
  CHECK_EQ((int)p.minaFragHoje(), 0);
  p.ativ.dia ^= 1;                               // outro dia
  CHECK_EQ((int)p.minaFragHoje(), MINA_FRAG_DIA);
  p.minaFim(ganhos, 1);
  CHECK_EQ((int)p.ativ.livres, MINA_FRAG_DIA + 1);
  CHECK_EQ((int)p.minaFragHoje(), MINA_FRAG_DIA - 1);
  p.bag[33] = 99;
  p.minaFim(ganhos + 1, 1);
  CHECK_EQ((int)p.bag[33], 99);
}

TEST(mina, a_tabela_aponta_para_os_itens_certos) {
  int frag = 0;
  for (const MinaCoisa &c : MINA_TBL) {
    if (!c.id) { frag++; CHECK_EQ((int)c.peso, 150); }
    CHECK_MSG(c.id < ITEM_COUNT && (!c.id || ITEM_TBL[c.id].pocket != BP_KEY), std::to_string(c.id));
    CHECK(c.pat != 0 && c.w <= MINA_W && c.h <= MINA_H);
    CHECK_MSG((c.pat >> (c.w * c.h)) == 0, "desenho maior que a caixa: " + std::to_string(c.id));
    CHECK_MSG(c.art->w == c.w * 16 && c.art->h == c.h * 16, "arte de outro tamanho: " + std::to_string(c.id));
  }
  CHECK_EQ(frag, 1);
  struct { uint8_t id; const char *nome; } N[] = { { 33, "Revive" }, { 34, "Max Revive" }, { 22, "Hard Stone" },
    { 83, "Oval Stone" }, { 11, "Everstone" }, { 60, "Fire Stone" }, { 61, "Water Stone" }, { 62, "Thunder Stone" },
    { 63, "Leaf Stone" }, { 64, "Moon Stone" }, { 65, "Sun Stone" }, { 75, "Dusk Stone" }, { 76, "Dawn Stone" },
    { 74, "Shiny Stone" }, { 77, "Ice Stone" } };
  for (auto &n : N) CHECK_MSG(!strcmp(ITEM_TBL[n.id].name, n.nome), std::string(n.nome) + " virou " + ITEM_TBL[n.id].name);
}

TEST(mina, mil_paredes_sem_nada_em_cima_de_nada) {
  int frags = 0;
  for (uint32_t s = 1; s <= 1000; s++) {
    Mina m;
    m.nova(s, 2);
    uint8_t dono[MINA_H][MINA_W] = { { 0 } };
    int coisas = 0, ferros = 0, f = 0;
    for (uint8_t k = 0; k < m.nObj; k++) {
      m.obj[k].ferro ? ferros++ : coisas++;
      if (!m.obj[k].ferro && !MINA_TBL[m.obj[k].q].id) f++;
      int celas = 0;
      for (int y = 0; y < MINA_H; y++)
        for (int x = 0; x < MINA_W; x++)
          if (m.ocupa(m.obj[k], x, y)) { dono[y][x]++; celas++; }
      const MinaCoisa &c = m.obj[k].ferro ? MINA_FERRO[m.obj[k].q] : MINA_TBL[m.obj[k].q];
      CHECK_MSG(celas == __builtin_popcount(c.pat), "objeto cortado na borda");
    }
    for (auto &l : dono) for (uint8_t d : l) CHECK_MSG(d <= 1, "dois na mesma cela");
    for (auto &l : m.terra) for (uint8_t t : l) CHECK(t >= 2 && t <= 6);
    CHECK_MSG(coisas >= 2 && coisas <= 3, std::to_string(coisas));
    CHECK_MSG(ferros <= 4, std::to_string(ferros));
    CHECK(f <= 2);
    frags += f;
    Mina z;
    z.nova(s, 0);
    for (uint8_t k = 0; k < z.nObj; k++)
      CHECK_MSG(z.obj[k].ferro || MINA_TBL[z.obj[k].q].id, "fragmento depois do limite do dia");
  }
  CHECK_MSG(frags > 300 && frags < 1200, "fragmentos em 1000 paredes: " + std::to_string(frags));
}

TEST(mina, a_picareta_racha_um_e_a_marreta_dois) {
  Mina m;
  m.nova(3, 2);
  memset(m.terra, 6, sizeof(m.terra));
  m.nObj = 1;
  m.obj[0] = MinaObj();
  m.obj[0].q = 2;                                // 2x2 no canto
  CHECK_EQ((int)m.bate(5, 5, false), (int)MINA_TERRA);
  CHECK_EQ((int)m.golpes, 1);
  CHECK_EQ((int)m.terra[5][5], 4);
  CHECK_EQ((int)m.terra[5][4], 5);
  CHECK_EQ((int)m.terra[4][4], 6);
  m.bate(5, 5, true);
  CHECK_EQ((int)m.golpes, 3);
  CHECK_EQ((int)m.terra[5][5], 2);
  CHECK_EQ((int)m.terra[4][4], 5);
  m.bate(-1, 3, false);
  CHECK_EQ((int)m.golpes, 3);
  // o item aparece so quando a ULTIMA cela dele fica limpa
  memset(m.terra, 0, sizeof(m.terra));
  m.terra[1][1] = 4;
  uint16_t nv = 0;
  CHECK_EQ((int)m.bate(1, 1, false, &nv), (int)MINA_TERRA);
  CHECK_EQ((int)nv, 0);
  CHECK_EQ((int)m.bate(1, 1, false, &nv), (int)MINA_ACHOU);
  CHECK_EQ((int)nv, 1);
  CHECK(m.acabou() && !m.caiu());
}

TEST(mina, o_ferro_segura_o_golpe_e_a_parede_cai_com_38) {
  Mina m;
  m.nova(3, 2);
  memset(m.terra, 6, sizeof(m.terra));
  m.nObj = 2;
  m.obj[0] = MinaObj();
  m.obj[0].q = 2;
  m.obj[1] = MinaObj();
  m.obj[1].ferro = true;
  m.obj[1].q = 4;                                // 3x3 cheio
  m.obj[1].x = 5;
  m.obj[1].y = 4;
  m.terra[5][6] = 2;
  CHECK_EQ((int)m.bate(6, 5, true), (int)MINA_BATEU_FERRO);
  CHECK_EQ((int)m.terra[5][6], 0);
  CHECK_EQ((int)m.terra[5][7], 6);
  CHECK_EQ((int)m.golpes, 2);
  while (m.golpes < MINA_AGUENTA) { CHECK(!m.caiu()); m.bate(6, 5, false); }
  CHECK(m.caiu() && m.acabou());
  m.bate(6, 5, false);
  CHECK_EQ((int)m.golpes, MINA_AGUENTA);
}

// Quem joga direito (bate onde falta terra por cima de um item) tem de tirar
// quase tudo quase sempre; e bater ao calhas, nao.
// Quem joga como gente: abre buracos espalhados e, ao ver uma ponta, limpa a
// volta dela. Nao sabe onde nada esta.
TEST(mina, explorando_como_gente_da_mais_de_metade) {
  int tirou = 0, total = 0, nada = 0;
  for (uint32_t s = 1; s <= 500; s++) {
    Mina m;
    m.nova(s, 2);
    const int tinha = m.faltam();
    static const uint8_t BUR[12][2] = { { 2, 2 }, { 7, 5 }, { 7, 2 }, { 2, 5 }, { 5, 4 }, { 4, 1 }, { 8, 7 }, { 0, 4 }, { 4, 6 }, { 9, 3 }, { 1, 7 }, { 6, 0 } };
    uint8_t b = 0;
    while (!m.acabou()) {
      int bx = -1, by = 0, melhor = 0;
      for (int y = 0; y < MINA_H; y++)
        for (int x = 0; x < MINA_W; x++) {
          if (!m.terra[y][x]) continue;
          int v = 0;                             // quantas pontas de item a vista encostam
          for (int d = 0; d < 4; d++) {
            const int X = x + (d == 0) - (d == 1), Y = y + (d == 2) - (d == 3);
            if (X < 0 || Y < 0 || X >= MINA_W || Y >= MINA_H || m.terra[Y][X]) continue;
            for (uint8_t k = 0; k < m.nObj; k++)
              if (!m.obj[k].ferro && !m.obj[k].achado && m.ocupa(m.obj[k], X, Y)) v += 10;
          }
          if (v) v += 7 - m.terra[y][x];
          if (v > melhor) { melhor = v; bx = x; by = y; }
        }
      if (bx < 0) {
        while (b < 12 && !m.terra[BUR[b][1]][BUR[b][0]]) b++;
        if (b >= 12) break;
        bx = BUR[b][0];
        by = BUR[b][1];
      }
      m.bate(bx, by, false);
    }
    total += tinha;
    tirou += tinha - m.faltam();
    if (tinha == m.faltam()) nada++;
  }
  printf("    mina: como gente %d%%, saindo sem nada %d%%\n", tirou * 100 / total, nada / 5);
  CHECK_MSG(tirou * 100 > total * 40, std::to_string(tirou * 100 / total) + "%");
  CHECK_MSG(tirou * 100 < total * 95, "sem risco nenhum");
}

TEST(mina, jogando_bem_da_quase_tudo_e_ao_acaso_nao) {
  int bem = 0, acaso = 0, total = 0;
  uint32_t r = 12345;
  for (uint32_t s = 1; s <= 400; s++) {
    for (int modo = 0; modo < 2; modo++) {
      Mina m;
      m.nova(s, 2);
      if (!modo) total += m.faltam();
      const int tinha = m.faltam();
      while (!m.acabou()) {
        int bx = -1, by = 0, melhor = 0;
        if (!modo)
          for (int y = 0; y < MINA_H; y++)
            for (int x = 0; x < MINA_W; x++) {
              int v = 0;
              for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++) {
                  const int X = x + dx, Y = y + dy;
                  if (X < 0 || Y < 0 || X >= MINA_W || Y >= MINA_H || !m.terra[Y][X] || (dx && dy)) continue;
                  for (uint8_t k = 0; k < m.nObj; k++)
                    if (!m.obj[k].ferro && !m.obj[k].achado && m.ocupa(m.obj[k], X, Y)) v += dx || dy ? 2 : 3;
                }
              if (v > melhor) { melhor = v; bx = x; by = y; }
            }
        if (bx < 0) { r = r * 1103515245u + 12345; bx = (r >> 16) % MINA_W; by = (r >> 24) % MINA_H; }
        m.bate(bx, by, false);
      }
      (modo ? acaso : bem) += tinha - m.faltam();
    }
  }
  CHECK_MSG(bem * 100 > total * 70, "sabendo onde estao: " + std::to_string(bem * 100 / total) + "%");
  CHECK_MSG(acaso * 100 < total * 40, "ao acaso: " + std::to_string(acaso * 100 / total) + "%");
  printf("    mina: sabendo %d%%, ao acaso %d%%\n", bem * 100 / total, acaso * 100 / total);
}
