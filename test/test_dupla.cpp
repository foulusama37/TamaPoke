// BATALHA EM DUPLA (leva 92): o controle por cima do motor 1x1.
#include "framework.h"
#include <cstring>
#include <string>
#include "../dupla.h"




static uint16_t mvd(const char *n) {
  for (uint16_t i = 0; i < MOVE_COUNT; i++)
    if (!strcmp(MOVE_TBL[i].name, n)) return i;
  return MOVE_STRUGGLE;
}

// Um bicho liso: sem habilidade, sem objeto, obediente, com UM golpe.
static Combatant bicho(int16_t dex, uint16_t lvl, const char *golpe) {
  Combatant c;
  c.init(dex, lvl);
  c.ability = 0;
  c.item = IT_NONE;
  c.bond = 100;
  c.moves[0] = mvd(golpe);
  c.usesLeft[0] = 20;
  c.nMoves = 1;
  return c;
}

// Roda a fila inteira e devolve as acoes.
static uint8_t rodaRonda(Dupla &d, DuplaAcao *acoes, uint8_t max = 4) {
  d.iniciaRonda();
  uint8_t n = 0;
  DuplaAcao a;
  while (d.proximaAcao(a)) if (n < max) acoes[n++] = a;
  return n;
}

// 143 Snorlax (lento), 25 Pikachu (rapido), 1 Bulbasaur, 16 Pidgey, 19 Rattata
TEST(dupla, entram_os_dois_primeiros_de_cada_lado) {
  Combatant t0[3] = { bicho(1, 30, "TACKLE"), bicho(25, 30, "TACKLE"), bicho(143, 30, "TACKLE") };
  Combatant t1[2] = { bicho(16, 30, "TACKLE"), bicho(19, 30, "TACKLE") };
  Dupla d;
  d.start(t0, 3, t1, 2);
  CHECK(!d.over);
  CHECK_EQ(d.campo[0][0], 0);
  CHECK_EQ(d.campo[0][1], 1);
  CHECK_EQ(d.campo[1][0], 0);
  CHECK_EQ(d.campo[1][1], 1);
  CHECK_EQ(d.em(0, 1)->dex, 25);
  CHECK_EQ(d.em(1, 1)->dex, 19);
  CHECK_EQ(d.dePe(0), 3);
}

// Um time que ja traz o primeiro caido: entram os dois primeiros DE PE.
TEST(dupla, um_caido_no_time_nao_entra) {
  Combatant t0[3] = { bicho(1, 30, "TACKLE"), bicho(25, 30, "TACKLE"), bicho(143, 30, "TACKLE") };
  t0[0].hp = 0;
  Combatant t1[2] = { bicho(16, 30, "TACKLE"), bicho(19, 30, "TACKLE") };
  Dupla d;
  d.start(t0, 3, t1, 2);
  CHECK_EQ(d.campo[0][0], 1);
  CHECK_EQ(d.campo[0][1], 2);
}

// O golpe de um alvo so acerta QUEM se escolheu, e so ele.
TEST(dupla, o_golpe_vai_no_alvo_escolhido) {
  btRngSemente(7);
  for (uint8_t qual = 0; qual < 2; qual++) {
    Combatant t0[2] = { bicho(143, 50, "TACKLE"), bicho(143, 50, "TACKLE") };
    Combatant t1[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
    Dupla d;
    d.start(t0, 2, t1, 2);
    uint16_t cheio = d.em(1, 0)->hpMax;
    d.escolhe(0, 0, 0, DU2_POS(1, qual));
    d.escolhe(0, 1, 0, DU2_POS(1, qual));
    d.escolhe(1, 0, 0, DU2_NINGUEM);
    d.escolhe(1, 1, 0, DU2_NINGUEM);
    DuplaAcao ac[4];
    uint8_t n = rodaRonda(d, ac);
    CHECK_EQ(n, 4);
    CHECK(d.em(1, qual)->hp < cheio);
    CHECK_EQ(d.em(1, qual ^ 1)->hp, cheio);
    CHECK_EQ(d.em(0, 0)->hp, d.em(0, 0)->hpMax);
  }
  btRngDesliga();
}

// A ORDEM e pela velocidade entre os quatro, nao lado a lado.
TEST(dupla, a_ordem_e_dos_quatro_pela_velocidade) {
  btRngSemente(11);
  // Pikachu (90) > Pidgey (56) > Bulbasaur (45) > Snorlax (30), no mesmo nivel.
  Combatant t0[2] = { bicho(143, 50, "TACKLE"), bicho(25, 50, "TACKLE") };
  Combatant t1[2] = { bicho(1, 50, "TACKLE"), bicho(16, 50, "TACKLE") };
  Dupla d;
  d.start(t0, 2, t1, 2);
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) d.escolhe(l, p, 0, DU2_POS(l ^ 1, 0));
  d.iniciaRonda();
  CHECK_EQ(d.nFila, 4);
  CHECK_EQ(d.fila[0], DU2_POS(0, 1));   // Pikachu
  CHECK_EQ(d.fila[1], DU2_POS(1, 1));   // Pidgey
  CHECK_EQ(d.fila[2], DU2_POS(1, 0));   // Bulbasaur
  CHECK_EQ(d.fila[3], DU2_POS(0, 0));   // Snorlax
  btRngDesliga();
}

// ...e a prioridade passa na frente da velocidade.
TEST(dupla, a_prioridade_passa_na_frente) {
  btRngSemente(11);
  Combatant t0[2] = { bicho(143, 50, "QUICKATTACK"), bicho(25, 50, "TACKLE") };
  Combatant t1[2] = { bicho(1, 50, "TACKLE"), bicho(16, 50, "TACKLE") };
  Dupla d;
  d.start(t0, 2, t1, 2);
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) d.escolhe(l, p, 0, DU2_POS(l ^ 1, 0));
  d.iniciaRonda();
  CHECK_EQ(d.fila[0], DU2_POS(0, 0));   // o Snorlax, com Ataque Rapido
  CHECK_EQ(d.fila[1], DU2_POS(0, 1));
  btRngDesliga();
}

// O dano medio de `golpe` do (0,0) no (1,0), com `nRivais` rivais em campo.
static uint32_t danoMedioDupla(const char *golpe, uint8_t nRivais, bool comParceiro) {
  uint32_t soma = 0;
  const int N = 300;
  for (int i = 0; i < N; i++) {
    Combatant t0[2] = { bicho(143, 50, golpe), bicho(143, 50, "SPLASH") };
    Combatant t1[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
    Dupla d;
    d.start(t0, comParceiro ? 2 : 1, t1, nRivais);
    uint16_t cheio = d.em(1, 0)->hpMax;
    d.escolhe(0, 0, 0, DU2_POS(1, 0));
    if (comParceiro) d.escolhe(0, 1, 0, DU2_NINGUEM);
    d.escolhe(1, 0, 0, DU2_NINGUEM);
    if (nRivais > 1) d.escolhe(1, 1, 0, DU2_NINGUEM);
    DuplaAcao ac[4];
    rodaRonda(d, ac);
    soma += (uint32_t)(cheio - d.em(1, 0)->hp);
  }
  return soma / N;
}

// O golpe que pega nos DOIS rivais sai a 3/4; com um rival so, inteiro.
TEST(dupla, o_golpe_espalhado_pega_nos_dois_a_tres_quartos) {
  btRngSemente(3);
  // Avalancha (ROCKSLIDE) e AllNearFoes.
  uint32_t um = danoMedioDupla("ROCKSLIDE", 1, false);
  uint32_t dois = danoMedioDupla("ROCKSLIDE", 2, false);
  CHECK(um > 20);
  // 3/4 com folga para o dado e os criticos
  CHECK(dois * 100 >= um * 68);
  CHECK(dois * 100 <= um * 82);
  // ...e um golpe de UM alvo nao perde nada por haver dois rivais.
  uint32_t t1 = danoMedioDupla("TACKLE", 1, false);
  uint32_t t2 = danoMedioDupla("TACKLE", 2, false);
  CHECK(t2 * 100 >= t1 * 93);
  CHECK(t2 * 100 <= t1 * 107);
  btRngDesliga();
}

TEST(dupla, o_espalhado_acerta_os_dois_rivais_e_nao_o_parceiro) {
  btRngSemente(5);
  Combatant t0[2] = { bicho(143, 50, "ROCKSLIDE"), bicho(143, 50, "SPLASH") };
  Combatant t1[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  int acertouOsDois = 0;
  for (int i = 0; i < 40; i++) {
    Dupla d;
    d.start(t0, 2, t1, 2);
    uint16_t cheio = d.em(1, 0)->hpMax;
    for (uint8_t l = 0; l < 2; l++)
      for (uint8_t p = 0; p < 2; p++) d.escolhe(l, p, 0, DU2_NINGUEM);
    DuplaAcao ac[4];
    rodaRonda(d, ac);
    if (d.em(1, 0)->hp < cheio && d.em(1, 1)->hp < cheio) acertouOsDois++;
    CHECK_EQ(d.em(0, 1)->hp, d.em(0, 1)->hpMax);   // o parceiro, nunca
    // um PP so, mesmo com dois alvos
    CHECK_EQ(d.em(0, 0)->usesLeft[0], 19);
  }
  CHECK(acertouOsDois >= 25);   // Avalancha tem 90 de precisao por alvo
  btRngDesliga();
}

// TERREMOTO pega nos dois rivais E no parceiro.
TEST(dupla, o_terremoto_acerta_o_parceiro_tambem) {
  btRngSemente(5);
  Combatant t0[2] = { bicho(143, 50, "EARTHQUAKE"), bicho(143, 50, "SPLASH") };
  Combatant t1[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  Dupla d;
  d.start(t0, 2, t1, 2);
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) d.escolhe(l, p, 0, DU2_NINGUEM);
  DuplaAcao ac[4];
  uint8_t n = rodaRonda(d, ac);
  CHECK_EQ(n, 4);
  CHECK(d.em(1, 0)->hp < d.em(1, 0)->hpMax);
  CHECK(d.em(1, 1)->hp < d.em(1, 1)->hpMax);
  CHECK(d.em(0, 1)->hp < d.em(0, 1)->hpMax);     // o parceiro levou
  CHECK_EQ(d.em(0, 0)->hp, d.em(0, 0)->hpMax);   // ele mesmo, nao
  CHECK_EQ(d.em(0, 0)->usesLeft[0], 19);
  // a acao do Terremoto traz os tres impactos
  for (uint8_t i = 0; i < n; i++)
    if (ac[i].ator == DU2_POS(0, 0)) CHECK_EQ(ac[i].n, 3);
  btRngDesliga();
}

// ...e o parceiro VOADOR nao leva (a imunidade e a do motor de sempre).
TEST(dupla, o_terremoto_nao_pega_no_parceiro_voador) {
  btRngSemente(5);
  Combatant t0[2] = { bicho(143, 50, "EARTHQUAKE"), bicho(16, 50, "SPLASH") };
  Combatant t1[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  Dupla d;
  d.start(t0, 2, t1, 2);
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) d.escolhe(l, p, 0, DU2_NINGUEM);
  DuplaAcao ac[4];
  rodaRonda(d, ac);
  CHECK_EQ(d.em(0, 1)->hp, d.em(0, 1)->hpMax);
  CHECK(d.em(1, 0)->hp < d.em(1, 0)->hpMax);
  btRngDesliga();
}

// O alvo caiu antes da vez: o golpe vai no OUTRO rival, nao se perde.
TEST(dupla, se_o_alvo_caiu_o_golpe_vai_no_outro) {
  btRngSemente(9);
  Combatant t0[2] = { bicho(25, 80, "TACKLE"), bicho(143, 80, "TACKLE") };
  Combatant t1[2] = { bicho(19, 3, "SPLASH"), bicho(143, 50, "SPLASH") };
  Dupla d;
  d.start(t0, 2, t1, 2);
  uint16_t cheio = d.em(1, 1)->hpMax;
  d.escolhe(0, 0, 0, DU2_POS(1, 0));
  d.escolhe(0, 1, 0, DU2_POS(1, 0));   // os dois no Rattata de nivel 3
  d.escolhe(1, 0, 0, DU2_NINGUEM);
  d.escolhe(1, 1, 0, DU2_NINGUEM);
  DuplaAcao ac[4];
  rodaRonda(d, ac);
  CHECK(d.em(1, 0)->fainted());
  CHECK(d.em(1, 1)->hp < cheio);      // o segundo golpe foi redirecionado
  CHECK(!d.over);                     // ainda ha um rival de pe
  btRngDesliga();
}

// Quem caiu NAO age, mesmo estando na fila.
TEST(dupla, quem_caiu_antes_da_vez_nao_age) {
  btRngSemente(9);
  Combatant t0[2] = { bicho(25, 80, "TACKLE"), bicho(143, 80, "SPLASH") };
  Combatant t1[2] = { bicho(143, 3, "TACKLE"), bicho(143, 50, "SPLASH") };
  Dupla d;
  d.start(t0, 2, t1, 2);
  d.escolhe(0, 0, 0, DU2_POS(1, 0));
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  d.escolhe(1, 0, 0, DU2_POS(0, 0));
  d.escolhe(1, 1, 0, DU2_NINGUEM);
  DuplaAcao ac[4];
  uint8_t n = rodaRonda(d, ac);
  CHECK_EQ(n, 3);
  for (uint8_t i = 0; i < n; i++) CHECK(ac[i].ator != DU2_POS(1, 0));
  CHECK_EQ(d.em(0, 0)->hp, d.em(0, 0)->hpMax);
  btRngDesliga();
}

// SUBSTITUICAO: quem cai e trocado pelo que se escolhe; o rival, o proximo.
TEST(dupla, quem_cai_e_substituido_ate_acabar_o_time) {
  btRngSemente(9);
  Combatant t0[2] = { bicho(25, 80, "TACKLE"), bicho(143, 80, "SPLASH") };
  Combatant t1[4] = { bicho(19, 3, "SPLASH"), bicho(143, 50, "SPLASH"),
                      bicho(16, 3, "SPLASH"), bicho(1, 3, "SPLASH") };
  Dupla d;
  d.start(t0, 2, t1, 4);
  d.escolhe(0, 0, 0, DU2_POS(1, 0));
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  d.escolhe(1, 0, 0, DU2_NINGUEM);
  d.escolhe(1, 1, 0, DU2_NINGUEM);
  DuplaAcao ac[4];
  rodaRonda(d, ac);
  d.fechaRonda();
  CHECK(d.precisaSubstituto(1, 0));
  CHECK(!d.precisaSubstituto(1, 1));
  CHECK(!d.precisaSubstituto(0, 0));
  // nao entra quem ja esta em campo, nem quem caiu
  CHECK(!d.podeEntrar(1, 0));
  CHECK(!d.podeEntrar(1, 1));
  CHECK(d.podeEntrar(1, 2));
  // a escolha vale: pede o 3 (Bulbasaur), nao o proximo
  CHECK(d.substitui(1, 0, 3));
  CHECK_EQ(d.em(1, 0)->dex, 1);
  CHECK(!d.precisaSubstituto(1, 0));
  CHECK(!d.over);
}

// Sem banco, a posicao fica VAZIA e o combate segue ate cair o ultimo.
TEST(dupla, sem_banco_segue_um_contra_dois_e_acaba_quando_caem_todos) {
  btRngSemente(9);
  Combatant t0[2] = { bicho(25, 80, "TACKLE"), bicho(143, 80, "TACKLE") };
  Combatant t1[2] = { bicho(19, 3, "SPLASH"), bicho(16, 3, "SPLASH") };
  Dupla d;
  d.start(t0, 2, t1, 2);
  d.escolhe(0, 0, 0, DU2_POS(1, 0));
  d.escolhe(0, 1, 0, DU2_POS(1, 1));
  d.escolhe(1, 0, 0, DU2_NINGUEM);
  d.escolhe(1, 1, 0, DU2_NINGUEM);
  DuplaAcao ac[4];
  rodaRonda(d, ac);
  CHECK(d.over);
  CHECK_EQ(d.winner, BT_PLAYER);
  btRngDesliga();
}

TEST(dupla, a_posicao_sem_substituto_fica_vazia) {
  btRngSemente(9);
  Combatant t0[2] = { bicho(25, 80, "TACKLE"), bicho(143, 80, "SPLASH") };
  Combatant t1[2] = { bicho(19, 3, "SPLASH"), bicho(143, 50, "TACKLE") };
  Dupla d;
  d.start(t0, 2, t1, 2);
  d.escolhe(0, 0, 0, DU2_POS(1, 0));
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  d.escolhe(1, 0, 0, DU2_NINGUEM);
  d.escolhe(1, 1, 0, DU2_POS(0, 0));
  DuplaAcao ac[4];
  rodaRonda(d, ac);
  d.fechaRonda();
  CHECK(!d.over);
  CHECK(!d.precisaSubstituto(1, 0));
  CHECK(d.em(1, 0) == nullptr);
  // a ronda seguinte tem so tres na fila e o golpe no vazio vai no outro
  uint16_t antes = d.em(1, 1)->hp;
  d.escolhe(0, 0, 0, DU2_POS(1, 0));
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  d.escolhe(1, 1, 0, DU2_POS(0, 0));
  uint8_t n = rodaRonda(d, ac);
  CHECK_EQ(n, 3);
  CHECK(d.em(1, 1)->hp < antes);
  btRngDesliga();
}

// O FIM DA RONDA cobra de CADA bicho o que e dele, e o que e do campo uma vez.
TEST(dupla, o_fim_da_ronda_cobra_de_cada_um_e_o_clima_uma_vez) {
  btRngSemente(13);
  Combatant t0[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  Combatant t1[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  t0[1].status = ST_POISON;
  t1[0].status = ST_POISON;
  Dupla d;
  d.start(t0, 2, t1, 2);
  d.b.weather = WE_RAIN;
  d.b.weatherTurns = 5;
  d.b.tailwind[0] = 4;
  d.b.pantalla[1][Battle::PA_REFLECT] = 5;
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) d.escolhe(l, p, 0, DU2_NINGUEM);
  DuplaAcao ac[4];
  rodaRonda(d, ac);
  d.fechaRonda();
  // (neste motor o veneno tira um DEZESSEIS avos: endOfTurnDamage)
  uint16_t oitavo = (uint16_t)(d.em(0, 1)->hpMax / 16);
  CHECK_EQ(d.em(0, 1)->hp, d.em(0, 1)->hpMax - oitavo);   // o envenenado
  CHECK_EQ(d.em(1, 0)->hp, d.em(1, 0)->hpMax - oitavo);
  CHECK_EQ(d.em(0, 0)->hp, d.em(0, 0)->hpMax);            // o parceiro, nao
  CHECK_EQ(d.em(1, 1)->hp, d.em(1, 1)->hpMax);
  // o que e do campo e do lado desconta UMA vez, com dois bichos por lado
  CHECK_EQ(d.b.weatherTurns, 4);
  CHECK_EQ(d.b.tailwind[0], 3);
  CHECK_EQ(d.b.pantalla[1][Battle::PA_REFLECT], 4);
  btRngDesliga();
}

// O que o golpe faz ao BICHO fica no bicho, nao no vizinho de posicao.
TEST(dupla, a_subida_de_um_nao_passa_para_o_parceiro) {
  btRngSemente(13);
  Combatant t0[2] = { bicho(143, 50, "SWORDSDANCE"), bicho(143, 50, "SPLASH") };
  Combatant t1[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  Dupla d;
  d.start(t0, 2, t1, 2);
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) d.escolhe(l, p, 0, DU2_NINGUEM);
  DuplaAcao ac[4];
  rodaRonda(d, ac);
  d.fechaRonda();
  CHECK_EQ(d.em(0, 0)->stage[SG_ATK], 2);
  CHECK_EQ(d.em(0, 1)->stage[SG_ATK], 0);
  CHECK_EQ(d.em(1, 0)->stage[SG_ATK], 0);
  btRngDesliga();
}

// MIL COMBATES ao acaso, 6 contra 6: tem de ACABAR, sem estado impossivel.
TEST(dupla, mil_combates_ao_acaso_acabam_sem_estado_impossivel) {
  btRngSemente(20261214);
  int acabaram = 0, rondasMax = 0;
  for (int c = 0; c < 1000; c++) {
    Combatant t[2][6];
    for (uint8_t l = 0; l < 2; l++)
      for (uint8_t i = 0; i < 6; i++)
        t[l][i].init((int16_t)(1 + btRand(DEX_COUNT)), (uint16_t)(20 + btRand(60)));
    Dupla d;
    d.start(t[0], 6, t[1], 6);
    int r = 0;
    for (; r < 400 && !d.over; r++) {
      for (uint8_t l = 0; l < 2; l++)
        for (uint8_t p = 0; p < 2; p++) d.escolheIA(l, p);
      d.iniciaRonda();
      DuplaAcao a;
      while (d.proximaAcao(a)) {
        CHECK(a.ator != DU2_NINGUEM);
        CHECK(a.n <= DU2_IMPACTOS);
      }
      d.fechaRonda();
      for (uint8_t l = 0; l < 2 && !d.over; l++)
        for (uint8_t p = 0; p < 2; p++)
          if (d.precisaSubstituto(l, p)) CHECK(d.substituiProximo(l, p));
      // invariantes: ninguem em duas posicoes, ninguem com mais PS que o maximo,
      // ninguem caido em campo depois das substituicoes
      for (uint8_t l = 0; l < 2 && !d.over; l++) {
        CHECK(d.campo[l][0] < 0 || d.campo[l][0] != d.campo[l][1]);
        for (uint8_t p = 0; p < 2; p++) {
          const Combatant *q = d.em(l, p);
          if (!q) continue;
          CHECK(q->hp <= q->hpMax);
          CHECK(!q->fainted());
        }
        CHECK(d.em(l, 0) || d.em(l, 1));
      }
    }
    if (d.over) {
      acabaram++;
      if (d.fugiu) {               // o ultimo selvagem espantado: ninguem ganhou
        CHECK_EQ((int)d.winner, 0xFF);
        CHECK_EQ((int)d.dePe(1), 1);
        CHECK(d.dePe(0) > 0);
        continue;
      }
      CHECK(d.winner <= 1);
      CHECK_EQ(d.dePe(d.winner ^ 1), 0);
    }
    if (r > rondasMax) rondasMax = r;
  }
  // Quase todos acabam; um empate eterno (dois que nao se fazem nada) e raro.
  CHECK(acabaram >= 980);
  btRngDesliga();
}

// ============================================== golpes e habilidades de dupla
#include "../abilities.h"

static uint16_t abd(const char *n) {
  for (uint16_t i = 1; i < ABIL_COUNT; i++)
    if (!strcmp(abilAt(i).name, n)) return i;
  return 0;
}

// O dano do Tackle do Snorlax da esquerda no rival da esquerda, numa ronda
// em que o parceiro usa `doParceiro` e o parceiro do ALVO tem `abilAlvo2`.
// 0xFFFF = saiu critico (a premissa da comparacao caiu).
static uint16_t danoDoTackle(const char *doParceiro, uint16_t abilAlvo2, uint32_t semente) {
  btRngSemente(semente);
  Combatant t0[2] = { bicho(143, 50, "TACKLE"), bicho(143, 50, doParceiro) };
  Combatant t1[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  t1[1].ability = abilAlvo2;
  Dupla d;
  d.start(t0, 2, t1, 2);
  d.escolhe(0, 0, 0, DU2_POS(1, 0));
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  d.escolhe(1, 0, 0, DU2_NINGUEM);
  d.escolhe(1, 1, 0, DU2_NINGUEM);
  DuplaAcao ac[4];
  uint8_t n = rodaRonda(d, ac);
  uint16_t dano = 0;
  for (uint8_t i = 0; i < n; i++)
    if (ac[i].ator == DU2_POS(0, 0) && ac[i].n) {
      if (ac[i].imp[0].r.crit) dano = 0xFFFF;
      else dano = ac[i].imp[0].r.damage;
    }
  btRngDesliga();
  return dano;
}

// REFUERZO: o golpe do parceiro sai x1,5. O dado do dano vai de 85 a 100,
// entao o pior ajudado (1,5 x 0,85) ainda passa do melhor sem ajuda.
TEST(dupla, o_refuerzo_sobe_o_golpe_do_parceiro_so_nessa_ronda) {
  CHECK_MSG(mvd("HELPINGHAND") != MOVE_STRUGGLE, "premissa: REFUERZO esta na tabela");
  CHECK_EQ(MOVE_TBL[mvd("HELPINGHAND")].alvo, MA_PARCEIRO);
  for (uint32_t s = 1; s <= 6; s++) {
    uint16_t sem = danoDoTackle("SPLASH", 0, s), com = danoDoTackle("HELPINGHAND", 0, s);
    if (sem == 0xFFFF || com == 0xFFFF) continue;
    CHECK_MSG(sem > 0, "premissa: o Tackle tira vida");
    CHECK_MSG((uint32_t)com * 100 >= (uint32_t)sem * 125, "o Refuerzo nao subiu o golpe do parceiro");
    CHECK_MSG((uint32_t)com * 100 <= (uint32_t)sem * 180, "o Refuerzo subiu demais");
  }
  // e apaga-se ao fechar a ronda
  Combatant t0[2] = { bicho(143, 50, "TACKLE"), bicho(143, 50, "HELPINGHAND") };
  Combatant t1[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  Dupla d;
  d.start(t0, 2, t1, 2);
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) d.escolhe(l, p, 0, DU2_POS(1, 0));
  d.iniciaRonda();
  DuplaAcao a;
  CHECK(d.proximaAcao(a));
  CHECK_MSG(a.ator == DU2_POS(0, 1), "o Refuerzo (prioridade +5) nao saiu primeiro");
  CHECK_MSG(a.n == 1 && a.imp[0].alvo == DU2_POS(0, 0), "o Refuerzo nao foi no parceiro");
  CHECK_MSG(d.em(0, 0)->refuerzo, "o parceiro nao ficou ajudado");
  CHECK_MSG(!d.em(1, 0)->refuerzo && !d.em(1, 1)->refuerzo, "o Refuerzo foi parar num rival");
  while (d.proximaAcao(a)) {}
  d.fechaRonda();
  CHECK_MSG(!d.em(0, 0)->refuerzo, "o Refuerzo passou para a ronda seguinte");
}

TEST(dupla, o_refuerzo_sem_parceiro_falha) {
  // no 1x1 de sempre
  Battle b;
  b.start(bicho(143, 50, "HELPINGHAND"), bicho(143, 50, "SPLASH"));
  HitResult r = b.useMove(0, 0);
  CHECK_MSG(r.failed, "no 1x1 o Refuerzo nao falhou");
  CHECK_MSG(!b.side[1].refuerzo, "no 1x1 o Refuerzo ajudou o RIVAL");
  // e na dupla com o parceiro caido
  Combatant t0[2] = { bicho(143, 50, "HELPINGHAND"), bicho(143, 50, "SPLASH") };
  t0[1].hp = 0;
  Combatant t1[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  Dupla d;
  d.start(t0, 2, t1, 2);
  d.escolhe(0, 0, 0, DU2_NINGUEM);
  d.escolhe(1, 0, 0, DU2_NINGUEM);
  d.escolhe(1, 1, 0, DU2_NINGUEM);
  DuplaAcao ac[4];
  uint8_t n = rodaRonda(d, ac);
  for (uint8_t i = 0; i < n; i++)
    if (ac[i].ator == DU2_POS(0, 0)) CHECK_MSG(ac[i].n == 0, "o Refuerzo achou um alvo sem ter parceiro");
  CHECK(!d.em(1, 0)->refuerzo && !d.em(1, 1)->refuerzo);
}

// SENUELO: os golpes de UM alvo dos rivais vem para quem o usou.
TEST(dupla, o_senuelo_puxa_os_golpes_de_um_alvo_dos_rivais) {
  btRngSemente(3);
  Combatant t0[2] = { bicho(143, 50, "FOLLOWME"), bicho(25, 50, "TACKLE") };
  Combatant t1[2] = { bicho(143, 50, "TACKLE"), bicho(143, 50, "ROCKSLIDE") };
  Dupla d;
  d.start(t0, 2, t1, 2);
  d.escolhe(0, 0, 0, DU2_NINGUEM);
  d.escolhe(0, 1, 0, DU2_POS(1, 1));      // o meu Tackle: no rival da direita
  d.escolhe(1, 0, 0, DU2_POS(0, 1));      // o Tackle dele: no meu Pikachu
  d.escolhe(1, 1, 0, DU2_NINGUEM);
  DuplaAcao ac[4];
  uint8_t n = rodaRonda(d, ac);
  CHECK_EQ(n, 4);
  bool viuTackle = false, viuAvalancha = false, viuMeu = false;
  for (uint8_t i = 0; i < n; i++) {
    if (ac[i].ator == DU2_POS(1, 0)) {
      viuTackle = true;
      CHECK_MSG(ac[i].n == 1 && ac[i].imp[0].alvo == DU2_POS(0, 0), "o Senuelo nao puxou o Tackle do rival");
    }
    if (ac[i].ator == DU2_POS(1, 1)) {
      viuAvalancha = true;
      CHECK_MSG(ac[i].n == 2, "o Senuelo mexeu num golpe de dois alvos");
    }
    if (ac[i].ator == DU2_POS(0, 1)) {
      viuMeu = true;
      CHECK_MSG(ac[i].n == 1 && ac[i].imp[0].alvo == DU2_POS(1, 1), "o Senuelo puxou o golpe do proprio parceiro");
    }
  }
  CHECK(viuTackle && viuAvalancha && viuMeu);
  d.fechaRonda();
  CHECK_MSG(d.em(0, 0)->senuelo == 0, "o Senuelo passou para a ronda seguinte");
  btRngDesliga();
}

// POLVO IRA e de po: quem e de planta nao o segue.
TEST(dupla, o_polvo_ira_nao_puxa_o_golpe_de_um_planta) {
  btRngSemente(4);
  CHECK_MSG(moveHas(mvd("RAGEPOWDER"), MV_POWDER), "premissa: Polvo Ira e golpe de po");
  Combatant t0[2] = { bicho(143, 50, "RAGEPOWDER"), bicho(143, 50, "SPLASH") };
  Combatant t1[2] = { bicho(1, 50, "TACKLE"), bicho(19, 50, "TACKLE") };   // Bulbasaur (planta) e Rattata
  Dupla d;
  d.start(t0, 2, t1, 2);
  d.escolhe(0, 0, 0, DU2_NINGUEM);
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  d.escolhe(1, 0, 0, DU2_POS(0, 1));
  d.escolhe(1, 1, 0, DU2_POS(0, 1));
  DuplaAcao ac[4];
  uint8_t n = rodaRonda(d, ac);
  for (uint8_t i = 0; i < n; i++) {
    if (ac[i].ator == DU2_POS(1, 0))
      CHECK_MSG(ac[i].n == 1 && ac[i].imp[0].alvo == DU2_POS(0, 1), "o Polvo Ira puxou o golpe de um tipo planta");
    if (ac[i].ator == DU2_POS(1, 1))
      CHECK_MSG(ac[i].n == 1 && ac[i].imp[0].alvo == DU2_POS(0, 0), "o Polvo Ira nao puxou o golpe do Rattata");
  }
  btRngDesliga();
}

// VASTAGUARDIA: para o que pega em mais de um; o de um alvo passa.
// (Rapidez e nao Avalancha: nao falha, e um erro de pontaria sairia como
// "nao foi parado".)
TEST(dupla, a_vastaguardia_para_o_golpe_espalhado_e_so_nessa_ronda) {
  btRngSemente(6);
  Combatant t0[2] = { bicho(143, 50, "WIDEGUARD"), bicho(143, 50, "SPLASH") };
  Combatant t1[2] = { bicho(143, 50, "SWIFT"), bicho(143, 50, "TACKLE") };
  t1[0].usesLeft[0] = 10;
  Dupla d;
  d.start(t0, 2, t1, 2);
  d.escolhe(0, 0, 0, DU2_NINGUEM);
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  d.escolhe(1, 0, 0, DU2_NINGUEM);
  d.escolhe(1, 1, 0, DU2_POS(0, 1));
  DuplaAcao ac[4];
  uint8_t n = rodaRonda(d, ac);
  bool viu = false, tackle = false;
  for (uint8_t i = 0; i < n; i++) {
    if (ac[i].ator == DU2_POS(1, 0)) {
      viu = true;
      CHECK_MSG(ac[i].n >= 1 && ac[i].imp[0].r.blockedByProtect, "a Vastaguardia nao parou a Rapidez");
      for (uint8_t k = 0; k < ac[i].n; k++) CHECK_EQ(ac[i].imp[k].r.damage, 0);
    }
    if (ac[i].ator == DU2_POS(1, 1)) {
      tackle = true;
      CHECK_MSG(ac[i].n == 1 && ac[i].imp[0].r.damage > 0, "a Vastaguardia parou um golpe de um alvo so");
    }
  }
  CHECK(viu && tackle);
  CHECK_EQ(d.em(0, 0)->hp, d.em(0, 0)->hpMax);
  d.fechaRonda();
  CHECK_MSG(!d.b.vastaGuarda[0], "a Vastaguardia passou para a ronda seguinte");
  // na ronda seguinte, sem ela, a Rapidez entra
  d.em(0, 0)->moves[0] = mvd("SPLASH");
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) d.escolhe(l, p, 0, DU2_POS(0, 1));
  n = rodaRonda(d, ac);
  CHECK_MSG(d.em(0, 0)->hp < d.em(0, 0)->hpMax, "premissa: sem a Vastaguardia a Rapidez pega");
  btRngDesliga();
}

// INTIMIDACION: baixa o ataque dos DOIS rivais, uma vez cada.
TEST(dupla, a_intimidacion_baixa_o_ataque_dos_dois_rivais) {
  const uint16_t inti = abd("Intimidate");
  CHECK_MSG(inti && abilAt(inti).fx == AB_INTIMIDATE, "premissa: Intimidate esta na tabela");
  for (uint8_t onde = 0; onde < 2; onde++) {       // na esquerda e na direita
    Combatant t0[2] = { bicho(143, 50, "TACKLE"), bicho(143, 50, "TACKLE") };
    t0[onde].ability = inti;
    Combatant t1[2] = { bicho(143, 50, "TACKLE"), bicho(143, 50, "TACKLE") };
    Dupla d;
    d.start(t0, 2, t1, 2);
    CHECK_EQ(d.em(1, 0)->stage[SG_ATK], -1);
    CHECK_EQ(d.em(1, 1)->stage[SG_ATK], -1);
    CHECK_EQ(d.em(0, 0)->stage[SG_ATK], 0);
    CHECK_EQ(d.em(0, 1)->stage[SG_ATK], 0);
  }
  // e quem entra no meio do combate tambem
  Combatant t0[3] = { bicho(143, 50, "TACKLE"), bicho(143, 50, "TACKLE"), bicho(143, 50, "TACKLE") };
  t0[2].ability = inti;
  Combatant t1[2] = { bicho(143, 50, "TACKLE"), bicho(143, 50, "TACKLE") };
  Dupla d;
  d.start(t0, 3, t1, 2);
  CHECK_EQ(d.em(1, 0)->stage[SG_ATK], 0);
  d.em(0, 1)->hp = 0;
  CHECK(d.substitui(0, 1, 2));
  CHECK_EQ(d.em(1, 0)->stage[SG_ATK], -1);
  CHECK_EQ(d.em(1, 1)->stage[SG_ATK], -1);
}

// PARARRAYOS: puxa o golpe eletrico de um alvo, venha de quem vier.
TEST(dupla, o_pararrayos_puxa_o_golpe_eletrico) {
  btRngSemente(8);
  const uint16_t raio = abd("Lightning Rod");
  CHECK_MSG(raio != 0, "premissa: Lightning Rod esta na tabela");
  {
    // o do rival puxa o meu
    Combatant t0[2] = { bicho(25, 50, "THUNDERSHOCK"), bicho(143, 50, "TACKLE") };
    Combatant t1[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
    t1[1].ability = raio;
    Dupla d;
    d.start(t0, 2, t1, 2);
    d.escolhe(0, 0, 0, DU2_POS(1, 0));
    d.escolhe(0, 1, 0, DU2_POS(1, 0));
    d.escolhe(1, 0, 0, DU2_NINGUEM);
    d.escolhe(1, 1, 0, DU2_NINGUEM);
    DuplaAcao ac[4];
    uint8_t n = rodaRonda(d, ac);
    for (uint8_t i = 0; i < n; i++) {
      if (ac[i].ator == DU2_POS(0, 0))
        CHECK_MSG(ac[i].n == 1 && ac[i].imp[0].alvo == DU2_POS(1, 1), "o Pararrayos nao puxou o golpe eletrico");
      if (ac[i].ator == DU2_POS(0, 1))
        CHECK_MSG(ac[i].n == 1 && ac[i].imp[0].alvo == DU2_POS(1, 0), "o Pararrayos puxou um golpe normal");
    }
    CHECK_MSG(d.em(1, 1)->hp == d.em(1, 1)->hpMax, "o Pararrayos levou dano do golpe que absorve");
  }
  {
    // e o do meu PARCEIRO puxa o meu tambem
    Combatant t0[2] = { bicho(25, 50, "THUNDERSHOCK"), bicho(143, 50, "SPLASH") };
    t0[1].ability = raio;
    Combatant t1[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
    Dupla d;
    d.start(t0, 2, t1, 2);
    d.escolhe(0, 0, 0, DU2_POS(1, 0));
    for (uint8_t p = 0; p < 2; p++) d.escolhe(1, p, 0, DU2_NINGUEM);
    d.escolhe(0, 1, 0, DU2_NINGUEM);
    DuplaAcao ac[4];
    uint8_t n = rodaRonda(d, ac);
    for (uint8_t i = 0; i < n; i++)
      if (ac[i].ator == DU2_POS(0, 0))
        CHECK_MSG(ac[i].n == 1 && ac[i].imp[0].alvo == DU2_POS(0, 1), "o Pararrayos do parceiro nao puxou o golpe");
    CHECK_EQ(d.em(1, 0)->hp, d.em(1, 0)->hpMax);
  }
  btRngDesliga();
}

// COMPIESCOLTA: o parceiro de quem a tem leva 3/4. O melhor golpe com ela
// (0,75 x 1,00) fica abaixo do pior sem ela (0,85).
TEST(dupla, a_compiescolta_tira_um_quarto_do_dano_no_parceiro) {
  const uint16_t fg = abd("Friend Guard");
  CHECK_MSG(fg && abilAt(fg).fx == AB_FRIEND_GUARD, "premissa: Friend Guard tem mecanica");
  uint8_t comparados = 0;
  for (uint32_t s = 1; s <= 6; s++) {
    uint16_t sem = danoDoTackle("SPLASH", 0, s), com = danoDoTackle("SPLASH", fg, s);
    if (sem == 0xFFFF || com == 0xFFFF) continue;
    comparados++;
    CHECK_MSG(com < sem, "a Compiescolta nao baixou o dano no parceiro");
    CHECK_MSG((uint32_t)com * 100 >= (uint32_t)sem * 60, "a Compiescolta baixou demais");
  }
  CHECK_MSG(comparados >= 3, "premissa: houve golpes sem critico para comparar");
}

// ============================================== a troca por gosto
// Regras do Anil: 006_Battle_ActionSwitching.rb, 011_Battle_AttackPhase.rb.

static Dupla montaTroca(const char *meu, const char *dele, uint16_t abilRival2 = 0) {
  Combatant t0[4] = { bicho(143, 50, meu), bicho(143, 50, "SPLASH"),
                      bicho(25, 50, "SPLASH"), bicho(1, 50, "SPLASH") };
  Combatant t1[2] = { bicho(19, 50, dele), bicho(16, 50, "SPLASH") };
  t1[1].ability = abilRival2;
  Dupla d;
  d.start(t0, 4, t1, 2);
  return d;
}
static void rivaisEscolhem(Dupla &d, uint8_t alvoDo0) {
  d.escolhe(1, 0, 0, alvoDo0);
  d.escolhe(1, 1, 0, DU2_NINGUEM);
}

// O Snorlax lento sai antes do golpe RAPIDO do rival, e quem entra leva-o.
TEST(dupla_troca, sai_antes_de_todos_os_golpes_e_quem_entra_leva) {
  btRngSemente(7);
  Dupla d = montaTroca("SPLASH", "FAKEOUT");        // prioridade 3
  CHECK(d.escolheTroca(0, 0, 2));
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  rivaisEscolhem(d, DU2_POS(0, 0));
  DuplaAcao ac[8];
  const uint8_t n = rodaRonda(d, ac, 8);
  CHECK_EQ((int)n, 5);                              // volta + entra + tres golpes
  CHECK(ac[0].chama && ac[0].ator == DU2_POS(0, 0) && ac[0].entra < 0);
  CHECK_EQ((int)ac[1].entra, 2);
  CHECK_EQ((int)ac[2].ator, (int)DU2_POS(1, 0));
  CHECK_EQ((int)d.campo[0][0], 2);
  CHECK_EQ((int)d.time[0][0].hp, (int)d.time[0][0].hpMax);
  CHECK_MSG(d.time[0][2].hp < d.time[0][2].hpMax, "quem entrou nao levou o golpe");
  d.fechaRonda();
  CHECK_MSG(d.troca[0][0] < 0 && !d.escolheu[0][0], "a troca ficou para a ronda seguinte");
  CHECK_MSG(d.em(0, 0)->turnsOut == 0, "a primeira ronda de quem entrou e a seguinte");
  CHECK(d.em(0, 1)->turnsOut == 1);
  btRngDesliga();
}

TEST(dupla_troca, os_dois_nao_podem_chamar_o_mesmo) {
  Dupla d = montaTroca("SPLASH", "SPLASH");
  CHECK_MSG(!d.escolheTroca(0, 0, 1), "chamou quem ja esta em pista");
  CHECK(d.escolheTroca(0, 0, 2));
  CHECK_MSG(!d.escolheTroca(0, 1, 2), "os dois chamaram o mesmo");
  CHECK(d.escolheTroca(0, 1, 3));
  rivaisEscolhem(d, DU2_NINGUEM);
  DuplaAcao ac[8];
  CHECK_EQ((int)rodaRonda(d, ac, 8), 6);
  CHECK(d.campo[0][0] == 2 && d.campo[0][1] == 3);
  d.fechaRonda();
  // mudou de ideia: escolher um golpe desfaz a troca
  CHECK(d.escolheTroca(0, 0, 0));
  d.escolhe(0, 0, 0, DU2_NINGUEM);
  CHECK(d.troca[0][0] < 0);
}

// Volta ao banco com os PS e o estado, e sem as subidas.
TEST(dupla_troca, o_que_fica_e_o_que_se_perde_ao_sair) {
  btRngSemente(3);
  Dupla d = montaTroca("SWORDSDANCE", "SPLASH");
  const int16_t pokemon = d.em(0, 0)->dex;
  Combatant &c = *d.em(0, 0);
  c.stage[SG_ATK] = 2;
  c.leechSeed = true;
  c.tauntTurns = 3;
  c.status = ST_BURN;
  c.hp = 60;
  c.usesLeft[0] = 5;
  CHECK(d.escolheTroca(0, 0, 2));
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  rivaisEscolhem(d, DU2_NINGUEM);
  DuplaAcao ac[8];
  rodaRonda(d, ac, 8);
  const Combatant &x = d.time[0][0];
  CHECK_EQ((int)x.dex, (int)pokemon);
  CHECK_EQ((int)x.hp, 60);
  CHECK_EQ((int)x.status, (int)ST_BURN);
  CHECK_EQ((int)x.usesLeft[0], 5);
  CHECK_MSG(x.stage[SG_ATK] == 0 && !x.leechSeed && !x.tauntTurns, "levou para o banco o que era da pista");
  btRngDesliga();
}

TEST(dupla_troca, regenerator_cura_um_terco_ao_sair) {
  Dupla d = montaTroca("SPLASH", "SPLASH");
  d.em(0, 0)->ability = abd("Regenerator");
  CHECK(abilAt(d.em(0, 0)->ability).fx == AB_REGENERATOR);
  d.em(0, 0)->hp = 10;
  const uint16_t quer = (uint16_t)(10 + d.em(0, 0)->hpMax / 3);
  CHECK(d.escolheTroca(0, 0, 2));
  DuplaAcao ac[8];
  rodaRonda(d, ac, 8);
  CHECK_EQ((int)d.time[0][0].hp, (int)quer);
}

// A habilidade que prende vale venha de QUALQUER dos dois rivais.
TEST(dupla_troca, o_segundo_rival_tambem_prende) {
  const uint16_t st = abd("Shadow Tag");
  CHECK_MSG(st && abilAt(st).fx == AB_TRAP_TYPE, "premissa: Shadow Tag");
  Dupla d = montaTroca("SPLASH", "SPLASH", st);
  CHECK_MSG(!d.podeSair(0, 0) && !d.podeSair(0, 1), "a Shadow Tag do rival da direita nao prendeu");
  CHECK(!d.escolheTroca(0, 0, 2));
  d.em(1, 1)->hp = 0;
  CHECK_MSG(d.podeSair(0, 0), "caido continua a prender");
}

// Persecucion: bate em quem SAI, a dobrar, antes de ele sair; e so uma vez.
static int danoPursuit(bool sai, uint32_t semente, uint8_t sono = ST_NONE) {
  btRngSemente(semente);
  CHECK(MOVE_TBL[mvd("PURSUIT")].fx == FX_PURSUIT);
  Dupla d = montaTroca("SPLASH", "PURSUIT");
  if (sono) { d.em(1, 0)->status = sono; d.em(1, 0)->statusTurns = 3; }
  if (sai) CHECK(d.escolheTroca(0, 0, 2));
  else d.escolhe(0, 0, 0, DU2_NINGUEM);
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  rivaisEscolhem(d, DU2_POS(0, 1));                 // mirava o PARCEIRO
  if (!sai) d.escolhe(1, 0, 0, DU2_POS(0, 0));
  DuplaAcao ac[8];
  const uint8_t n = rodaRonda(d, ac, 8);
  int vezes = 0;
  bool crit = false;
  for (uint8_t i = 0; i < n; i++)
    if (ac[i].ator == DU2_POS(1, 0) && ac[i].n) { vezes++; crit |= ac[i].imp[0].r.crit; }
  CHECK_EQ(vezes, 1);
  if (sono) CHECK_MSG(ac[0].chama && ac[1].entra == 2, "a dormir, gastou a vez antes da troca");
  if (sai && !sono) {
    CHECK_MSG(ac[0].chama && ac[1].ator == DU2_POS(1, 0) && ac[2].entra == 2, "a ordem: volta, Pursuit, entra");
    CHECK_MSG(d.time[0][2].hp == d.time[0][2].hpMax, "o Pursuit bateu em quem entrou");
    CHECK_EQ((int)d.time[0][1].hp, (int)d.time[0][1].hpMax);
  }
  btRngDesliga();
  return crit ? -1 : d.time[0][0].hpMax - d.time[0][0].hp;
}
TEST(dupla_troca, o_pursuit_apanha_quem_sai_a_dobrar) {
  int minSai = 9999, maxFica = 0;
  for (uint32_t s = 1; s <= 40; s++) {
    const int a = danoPursuit(true, s), b = danoPursuit(false, s);
    if (a >= 0 && a < minSai) minSai = a;
    if (b > maxFica) maxFica = b;
  }
  CHECK(maxFica > 0 && minSai < 9999);
  CHECK_MSG(minSai > maxFica * 3 / 2, "o Pursuit nao dobrou em quem saia");
  CHECK_MSG(danoPursuit(true, 5, ST_SLEEP) == 0, "um a dormir perseguiu");
}
TEST(dupla_troca, derrubado_pelo_pursuit_o_outro_entra_na_mesma) {
  btRngSemente(9);
  Dupla d = montaTroca("SPLASH", "PURSUIT");
  d.em(0, 0)->hp = 1;
  CHECK(d.escolheTroca(0, 0, 2));
  rivaisEscolhem(d, DU2_POS(0, 1));
  DuplaAcao ac[8];
  rodaRonda(d, ac, 8);
  CHECK(d.time[0][0].fainted());
  CHECK_EQ((int)d.campo[0][0], 2);
  CHECK(!d.precisaSubstituto(0, 0));
  btRngDesliga();
}

// Quem atava sai (ou cai): solta. O PARCEIRO dele sair nao solta nada.
TEST(dupla_troca, o_preso_solta_se_so_quando_sai_quem_o_prendeu) {
  for (int como = 0; como < 3; como++) {
    btRngSemente(11);
    Combatant t0[4] = { bicho(143, 50, "MEANLOOK"), bicho(143, 50, "SPLASH"),
                        bicho(25, 50, "SPLASH"), bicho(1, 50, "SPLASH") };
    Combatant t1[3] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH"), bicho(16, 50, "SPLASH") };
    Dupla d;
    d.start(t0, 4, t1, 3);
    // o da DIREITA, em frente do parceiro: e quem o sendOut soltaria
    d.escolhe(0, 0, 0, DU2_POS(1, 1));
    d.escolhe(0, 1, 0, DU2_NINGUEM);
    DuplaAcao ac[8];
    rodaRonda(d, ac, 8);
    d.fechaRonda();
    CHECK_MSG(d.em(1, 1)->trapped2 && !d.podeSair(1, 1), "premissa: o Mean Look prendeu");
    CHECK(d.podeSair(1, 0));
    d.em(1, 1)->bindTurns = 4;                      // e o agarre, do mesmo dono
    d.ataPor[1][1] = 0;
    if (como == 0) {
      CHECK(d.escolheTroca(0, 1, 2));               // sai o parceiro
      rodaRonda(d, ac, 8);
      CHECK_MSG(d.em(1, 1)->trapped2 && d.em(1, 1)->bindTurns, "soltou-se por sair o parceiro");
    } else if (como == 1) {
      CHECK(d.escolheTroca(0, 0, 2));
      rodaRonda(d, ac, 8);
      CHECK_MSG(!d.em(1, 1)->trapped2 && !d.em(1, 1)->bindTurns, "quem prendia saiu e ele continua preso");
    } else {
      d.em(0, 0)->hp = 0;
      d.escolhe(0, 1, 0, DU2_NINGUEM);
      rodaRonda(d, ac, 8);
      CHECK_MSG(!d.em(1, 1)->trapped2, "quem prendia caiu e ele continua preso");
    }
    btRngDesliga();
  }
}

// Transformado, os golpes e os PP copiados ficam na pista.
TEST(dupla_troca, o_transformado_volta_a_ser_ele) {
  btRngSemente(4);
  Dupla d = montaTroca("TRANSFORM", "SPLASH");
  d.escolhe(0, 0, 0, DU2_POS(1, 0));
  DuplaAcao ac[8];
  rodaRonda(d, ac, 8);
  d.fechaRonda();
  CHECK_MSG(d.em(0, 0)->transformed, "premissa: transformou-se");
  CHECK(d.escolheTroca(0, 0, 2));
  rodaRonda(d, ac, 8);
  const Combatant &x = d.time[0][0];
  CHECK(!x.transformed && x.asDex == 143 && x.moves[0] == mvd("TRANSFORM"));
  btRngDesliga();
}

// Ao acaso, com trocas dos dois lados no meio.
TEST(dupla_troca, quinhentos_combates_com_trocas_sem_estado_impossivel) {
  btRngSemente(20261216);
  int acabaram = 0, trocas = 0, pursuits = 0;
  const uint16_t pu = mvd("PURSUIT");
  for (int c = 0; c < 500; c++) {
    Combatant t[2][6];
    for (uint8_t l = 0; l < 2; l++)
      for (uint8_t i = 0; i < 6; i++) {
        t[l][i].init((int16_t)(1 + btRand(DEX_COUNT)), (uint16_t)(20 + btRand(60)));
        if (btRand(4) == 0) { t[l][i].moves[0] = pu; t[l][i].usesLeft[0] = 20; }
      }
    Dupla d;
    d.start(t[0], 6, t[1], 6);
    for (int r = 0; r < 400 && !d.over; r++) {
      for (uint8_t l = 0; l < 2; l++)
        for (uint8_t p = 0; p < 2; p++) {
          d.escolheIA(l, p);
          if (r < 60 && btRand(5) == 0 && d.vivo(l, p)) d.escolheTroca(l, p, (uint8_t)btRand(6));
        }
      const uint8_t pe[2] = { d.dePe(0), d.dePe(1) };
      d.iniciaRonda();
      DuplaAcao a;
      int chamados = 0, entraram = 0;
      bool aberta = false;
      while (d.proximaAcao(a)) {
        if (a.chama) { chamados++; aberta = true; }
        else if (a.entra >= 0) { entraram++; aberta = false; }
        else if (aberta) pursuits++;
      }
      if (!d.over) CHECK_EQ(chamados, entraram);
      trocas += entraram;
      CHECK(d.dePe(0) <= pe[0] && d.dePe(1) <= pe[1]);
      d.fechaRonda();
      for (uint8_t l = 0; l < 2 && !d.over; l++)
        for (uint8_t p = 0; p < 2; p++)
          if (d.precisaSubstituto(l, p)) CHECK(d.substituiProximo(l, p));
      for (uint8_t l = 0; l < 2 && !d.over; l++) {
        CHECK(d.campo[l][0] < 0 || d.campo[l][0] != d.campo[l][1]);
        for (uint8_t i = 0; i < 6; i++) {
          const Combatant &q = d.time[l][i];
          CHECK(q.hp <= q.hpMax && !q.relieved);
          if (d.campo[l][0] != i && d.campo[l][1] != i && !q.fainted())
            CHECK(!q.transformed && !q.leechSeed && q.stage[SG_ATK] == 0);
        }
      }
    }
    if (d.over) acabaram++;
  }
  CHECK_MSG(trocas > 1000, "premissa: houve trocas");
  CHECK_MSG(pursuits > 20, "premissa: houve perseguicoes");
  CHECK(acabaram >= 490);
  btRngDesliga();
}

// Impulso: quem entrou a meio nao sobe nessa ronda; o parceiro, sim.
TEST(dupla_troca, o_impulso_de_quem_entrou_espera_uma_ronda) {
  const uint16_t sb = abd("Speed Boost");
  Dupla d = montaTroca("SPLASH", "SPLASH");
  d.time[0][2].ability = d.fresco[0][2].ability = sb;
  d.em(0, 1)->ability = sb;
  CHECK(d.escolheTroca(0, 0, 2));
  DuplaAcao ac[8];
  rodaRonda(d, ac, 8);
  d.fechaRonda();
  CHECK_EQ((int)d.em(0, 0)->stage[SG_SPE], 0);
  CHECK_EQ((int)d.em(0, 1)->stage[SG_SPE], 1);
  rodaRonda(d, ac, 8);
  d.fechaRonda();
  CHECK_EQ((int)d.em(0, 0)->stage[SG_SPE], 1);
  CHECK_EQ((int)d.em(0, 1)->stage[SG_SPE], 2);
}

// ============================================== a mega na dupla
// Regras do Anil: 011_Battle_AttackPhase.rb (pbAttackPhaseMegaEvolution).
static uint8_t pedraDe(int16_t dex) {
  for (uint8_t f = 0; f < MEGA_COUNT; f++) {
    if (MEGA_TBL[f].base != dex) continue;
    for (uint8_t i = 1; i < ITEM_COUNT; i++)
      if (ITEM_TBL[i].fx == IT_MEGA && megaFormOf(dex, ITEM_TBL[i].arg, 0) == f) return i;
  }
  return 0;
}
// Beedrill (95 no Anil -> 145) e Lopunny (105 -> 135) com pedra; em frente, um
// Pikachu (90) e um Snorlax.
static Dupla montaMega(const char *dele = "SPLASH") {
  Combatant t0[4] = { bicho(15, 50, "SPLASH"), bicho(428, 50, "SPLASH"),
                      bicho(143, 50, "SPLASH"), bicho(1, 50, "SPLASH") };
  Combatant t1[2] = { bicho(25, 50, dele), bicho(143, 50, "SPLASH") };
  t0[0].item = pedraDe(15);
  t0[1].item = pedraDe(428);
  CHECK(t0[0].item && t0[1].item);
  Dupla d;
  d.start(t0, 4, t1, 2);
  return d;
}

TEST(dupla_mega, uma_por_lado_e_marca_e_desmarca) {
  Dupla d = montaMega();
  CHECK(d.podeMega(0, 0) && d.podeMega(0, 1) && !d.podeMega(1, 0));
  CHECK(d.marcaMega(0, 0) && d.mega[0][0]);
  CHECK_MSG(!d.marcaMega(0, 1) && !d.mega[0][1], "os dois marcaram a mega");
  CHECK(d.marcaMega(0, 0) && !d.mega[0][0]);
  CHECK(d.marcaMega(0, 1));
  d.escolhe(0, 0, 0, DU2_NINGUEM);
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  rivaisEscolhem(d, DU2_NINGUEM);
  DuplaAcao ac[8];
  CHECK_EQ((int)rodaRonda(d, ac, 8), 5);
  CHECK(ac[0].mega && ac[0].ator == DU2_POS(0, 1) && !ac[1].mega);
  CHECK(d.em(0, 1)->isMega() && !d.em(0, 0)->isMega());
  d.fechaRonda();
  CHECK(!d.mega[0][1]);
  CHECK_MSG(!d.podeMega(0, 0), "uma segunda mega no mesmo combate");
}

// So muda a velocidade DEPOIS de marcar: a ordem refaz-se.
TEST(dupla_mega, a_ordem_refaz_se_com_a_velocidade_nova) {
  for (uint8_t com = 0; com < 2; com++) {
    btRngSemente(5);
    Dupla d = montaMega();
    if (com) CHECK(d.marcaMega(0, 0));
    d.escolhe(0, 0, 0, DU2_NINGUEM);
    d.escolhe(0, 1, 0, DU2_NINGUEM);
    rivaisEscolhem(d, DU2_NINGUEM);
    DuplaAcao ac[8];
    const uint8_t n = rodaRonda(d, ac, 8);
    CHECK_EQ((int)n, 4 + com);
    CHECK_EQ((int)ac[com].ator, (int)(com ? DU2_POS(0, 0) : DU2_POS(0, 1)));
    if (!com) CHECK_EQ((int)ac[1].ator, (int)DU2_POS(0, 0));   // atras da Lopunny
    btRngDesliga();
  }
}

// Depois das trocas e dos objetos, antes de qualquer golpe.
TEST(dupla_mega, vem_depois_da_troca_e_do_objeto) {
  for (uint8_t caso = 0; caso < 2; caso++) {
    Dupla d = montaMega();
    CHECK(d.marcaMega(0, 0));
    d.escolhe(0, 0, 0, DU2_NINGUEM);
    uint8_t po = 0;
    for (uint8_t i = 1; i < ITEM_COUNT && !po; i++) if (ITEM_TBL[i].fx == IT_POTION) po = i;
    if (caso) CHECK(d.escolheItem(0, 1, po, 1));
    else CHECK(d.escolheTroca(0, 1, 2));
    d.escolhe(1, 0, 0, DU2_NINGUEM);
    d.escolhe(1, 1, 0, DU2_NINGUEM);
    DuplaAcao ac[8];
    const uint8_t n = rodaRonda(d, ac, 8);
    const uint8_t k = caso ? 1 : 2;
    CHECK_EQ((int)n, k + 4);
    CHECK_MSG(caso ? ac[0].item == po : (ac[0].chama && ac[1].entra == 2), "a troca ou o objeto nao foi primeiro");
    CHECK_MSG(ac[k].mega, "a mega nao veio logo a seguir");
  }
}

// Quem marcou e depois preferiu sair ou usar um objeto, nao megaevolui.
TEST(dupla_mega, mudar_de_ideia_desmarca) {
  Dupla d = montaMega();
  CHECK(d.marcaMega(0, 0));
  CHECK(d.escolheTroca(0, 0, 2));
  CHECK_MSG(!d.mega[0][0] && d.podeMega(0, 1), "a troca guardou a marca");
  Dupla e = montaMega();
  CHECK(e.marcaMega(0, 0));
  CHECK(e.escolheItem(0, 0, 1, 0));
  CHECK_MSG(!e.mega[0][0], "o objeto guardou a marca");
}

// A habilidade nova entra contra OS DOIS: a Intimidacao do Mega Manectric.
TEST(dupla_mega, a_habilidade_nova_apanha_os_dois_rivais) {
  Combatant t0[2] = { bicho(310, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  Combatant t1[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  t0[0].item = pedraDe(310);
  Dupla d;
  d.start(t0, 2, t1, 2);
  CHECK(d.marcaMega(0, 0));
  d.escolhe(0, 0, 0, DU2_NINGUEM);
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  rivaisEscolhem(d, DU2_NINGUEM);
  DuplaAcao ac[8];
  rodaRonda(d, ac, 8);
  CHECK(abilAt(d.em(0, 0)->ability).fx == AB_INTIMIDATE);
  CHECK_EQ((int)d.em(1, 0)->stage[SG_ATK], -1);
  CHECK_EQ((int)d.em(1, 1)->stage[SG_ATK], -1);
}

// Quem persegue com a mega marcada, megaevolui ANTES de bater.
TEST(dupla_mega, quem_persegue_megaevolui_primeiro) {
  Dupla d = montaMega();
  d.em(0, 0)->moves[0] = mvd("PURSUIT");
  CHECK(d.marcaMega(0, 0));
  d.escolhe(0, 0, 0, DU2_POS(1, 0));
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  Combatant banco = bicho(1, 50, "SPLASH");
  d.time[1][2] = banco;
  d.n[1] = 3;
  CHECK(d.escolheTroca(1, 0, 2));
  d.escolhe(1, 1, 0, DU2_NINGUEM);
  DuplaAcao ac[8];
  const uint8_t n = rodaRonda(d, ac, 8);
  CHECK_EQ((int)n, 6);
  CHECK(ac[0].chama);
  CHECK_MSG(ac[1].mega && ac[1].ator == DU2_POS(0, 0), "perseguiu sem megaevoluir");
  CHECK(!ac[2].mega && ac[2].ator == DU2_POS(0, 0) && ac[2].n);
  CHECK_EQ((int)ac[3].entra, 2);
}

// O rival com pedra usa-a logo; e a mega que sai volta mega.
TEST(dupla_mega, o_rival_tambem_e_a_mega_fica_ao_sair) {
  Dupla d = montaMega();
  d.em(1, 1)->init(15, 50);
  d.em(1, 1)->item = pedraDe(15);
  CHECK(d.marcaMega(0, 0));
  d.escolhe(0, 0, 0, DU2_NINGUEM);
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  d.escolheIA(1, 0);
  d.escolheIA(1, 1);
  CHECK_MSG(d.mega[1][1] && !d.mega[1][0], "o rival nao marcou a dele");
  DuplaAcao ac[8];
  rodaRonda(d, ac, 8);
  CHECK(ac[0].mega && ac[1].mega);
  CHECK(d.time[0][0].isMega() && d.time[1][1].isMega());
  d.em(0, 0)->hp = d.em(0, 0)->hpMax;
  d.over = false;
  d.fechaRonda();
  CHECK(d.escolheTroca(0, 0, 2));
  rodaRonda(d, ac, 8);
  CHECK_MSG(d.time[0][0].isMega(), "a mega perdeu-se no banco");
}

// O objeto sai antes dos golpes mesmo de um LENTO, e contra prioridade.
TEST(dupla_mega, o_objeto_de_um_lento_sai_antes_da_prioridade) {
  Dupla d = montaTroca("SPLASH", "FAKEOUT");
  CHECK(d.escolheItem(0, 0, 1, 0));
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  rivaisEscolhem(d, DU2_POS(0, 0));
  DuplaAcao ac[8];
  CHECK_EQ((int)rodaRonda(d, ac, 8), 4);
  CHECK_MSG(ac[0].item == 1 && ac[0].ator == DU2_POS(0, 0), "o objeto esperou pelos golpes");
}

// Uma posicao VAZIA pede gente se um Revivir pos alguem no banco.
TEST(dupla_mega, a_posicao_vazia_pede_gente_se_ha_banco) {
  Combatant t0[3] = { bicho(143, 50, "SPLASH"), bicho(25, 50, "SPLASH"), bicho(1, 50, "SPLASH") };
  Combatant t1[2] = { bicho(19, 50, "SPLASH"), bicho(16, 50, "SPLASH") };
  Dupla d;
  d.start(t0, 3, t1, 2);
  d.time[0][1].hp = d.time[0][2].hp = 0;
  d.campo[0][1] = -1;
  CHECK(!d.precisaSubstituto(0, 1));
  d.time[0][2].hp = 10;
  CHECK_MSG(d.precisaSubstituto(0, 1), "a posicao vazia nao pediu o levantado");
  CHECK(d.substitui(0, 1, 2));
}

// ============================================== o que a ronda conta
static Dupla montaFecho() {
  Combatant t0[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  Combatant t1[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  Dupla d;
  d.start(t0, 2, t1, 2);
  return d;
}
static int conta(const Dupla &d, uint8_t tipo, uint8_t quem, int arg = -1) {
  int n = 0;
  for (uint8_t i = 0; i < d.nEv; i++)
    if (d.ev[i].tipo == tipo && d.ev[i].quem == quem && (arg < 0 || d.ev[i].arg == arg)) n++;
  return n;
}

TEST(dupla_frases, cada_mordida_e_de_quem_a_leva_e_a_barra_desce_com_ela) {
  Dupla d = montaFecho();
  CHECK_EQ((int)d.nEv, 0);
  const uint16_t cheio = d.em(0, 0)->hpMax;
  d.em(0, 0)->status = ST_BURN;
  d.em(0, 1)->status = ST_POISON;
  d.em(1, 1)->hp -= 40;
  for (uint8_t i = 1; i < ITEM_COUNT; i++) if (ITEM_TBL[i].fx == IT_LEFTOVERS) d.em(1, 1)->item = i;
  d.fechaRonda();
  CHECK_EQ((int)d.nEv, 3);
  CHECK(d.ev[0].tipo == DE_DANO && d.ev[0].quem == DU2_POS(0, 0) && d.ev[0].arg == DC_FOGO);
  CHECK(d.ev[1].tipo == DE_DANO && d.ev[1].quem == DU2_POS(0, 1) && d.ev[1].arg == DC_VENENO);
  CHECK(d.ev[2].tipo == DE_CURA && d.ev[2].quem == DU2_POS(1, 1) && d.ev[2].arg == d.em(1, 1)->item);
  CHECK_MSG(d.ev[0].hp[0] < cheio && d.ev[0].hp[1] == cheio, "a barra do segundo desceu com a frase do primeiro");
  CHECK_EQ((int)d.ev[1].hp[1], (int)d.em(0, 1)->hp);
}

TEST(dupla_frases, o_paralisado_na_areia_magoa_se_na_areia) {
  Dupla d = montaFecho();
  d.b.weather = WE_SAND;
  d.b.weatherTurns = 3;
  d.em(1, 0)->status = ST_PARALYSIS;
  d.fechaRonda();
  CHECK_EQ(conta(d, DE_CLIMA, DU2_NINGUEM, WE_SAND), 1);
  for (uint8_t q = 0; q < 4; q++) CHECK_EQ(conta(d, DE_DANO, q, DC_AREIA), 1);
  CHECK_EQ(conta(d, DE_CLIMAFIM, DU2_NINGUEM), 0);
  d.limpaEventos();
  d.b.weatherTurns = 1;
  d.fechaRonda();
  CHECK_MSG(conta(d, DE_CLIMA, DU2_NINGUEM) == 0 && conta(d, DE_CLIMAFIM, DU2_NINGUEM, WE_SAND) == 1,
            "acabou e disse que continuava");
}

// O aviso do motor e por LADO: o do primeiro nao se repete no segundo.
TEST(dupla_frases, a_conta_do_primeiro_nao_se_repete_no_parceiro) {
  Dupla d = montaFecho();
  d.em(0, 0)->perish = 3;
  d.em(1, 1)->perish = 2;
  d.fechaRonda();
  CHECK_EQ(conta(d, DE_CONTA, DU2_POS(0, 0), 3), 1);
  CHECK_EQ(conta(d, DE_CONTA, DU2_POS(1, 1), 2), 1);
  CHECK_EQ((int)d.nEv, 2);
}

TEST(dupla_frases, a_cura_veneno_cura) {
  Dupla d = montaFecho();
  const uint16_t h = abd("Poison Heal");
  CHECK(abilAt(h).fx == AB_POISON_HEAL);
  d.em(0, 1)->ability = h;
  d.em(0, 1)->status = ST_POISON;
  d.em(0, 1)->hp -= 60;
  d.fechaRonda();
  CHECK(conta(d, DE_CURA, DU2_POS(0, 1)) == 1 && conta(d, DE_DANO, DU2_POS(0, 1)) == 0);
}

// A Intimidacion apanha os dois e diz-se uma vez por dono.
TEST(dupla_frases, a_habilidade_de_entrada_diz_se_uma_vez) {
  Combatant t0[3] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  Combatant t1[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  const uint16_t in = abd("Intimidate"), dr = abd("Drought");
  t0[2].ability = in;
  t1[0].ability = in;
  t1[1].ability = dr;
  Dupla d;
  d.start(t0, 3, t1, 2);
  CHECK_EQ((int)d.nEv, 2);
  CHECK(conta(d, DE_ABIL, DU2_POS(1, 0), in) == 1 && conta(d, DE_ABIL, DU2_POS(1, 1), dr) == 1);
  d.limpaEventos();
  CHECK(d.escolheTroca(0, 1, 2));
  d.escolhe(0, 0, 0, DU2_NINGUEM);
  rivaisEscolhem(d, DU2_NINGUEM);
  DuplaAcao ac[8];
  rodaRonda(d, ac, 8);
  CHECK(d.nEv == 1 && conta(d, DE_ABIL, DU2_POS(0, 1), in) == 1);
}
TEST(dupla_frases, a_habilidade_da_mega_diz_se) {
  Combatant t0[2] = { bicho(310, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  Combatant t1[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  t0[0].item = pedraDe(310);
  Dupla d;
  d.start(t0, 2, t1, 2);
  CHECK(d.marcaMega(0, 0));
  d.escolhe(0, 0, 0, DU2_NINGUEM);
  d.iniciaRonda();
  DuplaAcao a;
  CHECK(d.proximaAcao(a) && a.mega);
  CHECK(d.nEv == 1 && d.ev[0].tipo == DE_ABIL && d.ev[0].quem == DU2_POS(0, 0));
}

// ============================================== os golpes que trocam
// Anil: 014_MoveEffects_SwitchingActing.rb.
TEST(dupla_relevo, ida_e_volta_bate_sai_e_a_ronda_segue) {
  btRngSemente(7);
  Dupla d = montaTroca("UTURN", "SPLASH");
  d.em(0, 0)->stage[SG_SPE] = 6;                   // age primeiro
  d.escolhe(0, 0, 0, DU2_POS(1, 0));
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  rivaisEscolhem(d, DU2_NINGUEM);
  d.iniciaRonda();
  DuplaAcao a;
  CHECK(d.proximaAcao(a) && a.ator == DU2_POS(0, 0) && a.imp[0].r.damage);
  CHECK(d.pedeRelevo(0, 0) && !d.pedeRelevo(0, 1) && !d.pedeRelevo(1, 0));
  CHECK_MSG(!d.relevo(0, 0, 1), "entrou quem ja la esta");
  CHECK(d.relevo(0, 0, 3) && d.relevoEmCurso());
  CHECK(d.proximaAcao(a) && a.chama);
  CHECK(d.proximaAcao(a) && a.entra == 3 && !d.relevoEmCurso());
  CHECK_EQ((int)d.campo[0][0], 3);
  int n = 0;
  while (d.proximaAcao(a)) { n++; CHECK_MSG(a.ator != DU2_POS(0, 0), "quem entrou agiu"); }
  CHECK_EQ(n, 3);
  d.fechaRonda();
  CHECK(d.em(0, 0)->turnsOut == 0 && !d.pede[0][0]);
  btRngDesliga();
}

// Se ninguem respondeu ao pedido, ele morre com a ronda.
TEST(dupla_relevo, o_pedido_sem_resposta_nao_passa_da_ronda) {
  Dupla d = montaTroca("UTURN", "SPLASH");
  d.em(0, 0)->stage[SG_SPE] = d.em(0, 0)->stage[SG_ACC] = 6;
  d.em(1, 0)->hpMax = d.em(1, 0)->hp = 4000;
  d.escolhe(0, 0, 0, DU2_POS(1, 0));
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  rivaisEscolhem(d, DU2_NINGUEM);
  d.iniciaRonda();
  DuplaAcao a;
  while (d.proximaAcao(a)) {}
  CHECK(d.pedeRelevo(0, 0));
  d.fechaRonda();
  CHECK(!d.pedeRelevo(0, 0));
}

TEST(dupla_relevo, sem_banco_ida_e_volta_so_bate_e_o_relevo_falha) {
  for (int q = 0; q < 2; q++) {
    Combatant t0[2] = { bicho(143, 50, q ? "BATONPASS" : "UTURN"), bicho(143, 50, "SPLASH") };
    Combatant t1[2] = { bicho(19, 50, "SPLASH"), bicho(16, 50, "SPLASH") };
    Dupla d;
    d.start(t0, 2, t1, 2);
    d.escolhe(0, 0, 0, DU2_POS(1, 0));
    d.iniciaRonda();
    DuplaAcao a;
    CHECK(d.proximaAcao(a));
    CHECK(q ? a.imp[0].r.failed : a.imp[0].r.damage > 0);
    CHECK(!d.pede[0][0] && !d.pedeRelevo(0, 0));
  }
}

TEST(dupla_relevo, o_relevo_passa_as_subidas_sem_dizer_volta) {
  Dupla d = montaTroca("BATONPASS", "SPLASH");
  d.em(0, 0)->stage[SG_ATK] = 4;
  d.em(0, 1)->stage[SG_DEF] = 2;
  d.escolhe(0, 0, 0, DU2_NINGUEM);
  d.iniciaRonda();
  DuplaAcao a;
  CHECK(d.proximaAcao(a) && d.pedeRelevo(0, 0));
  CHECK(d.relevo(0, 0, 2));
  CHECK(d.proximaAcao(a) && !a.chama && a.entra == 2);
  CHECK_EQ((int)d.em(0, 0)->stage[SG_ATK], 4);
  CHECK_EQ((int)d.em(0, 1)->stage[SG_DEF], 2);
  CHECK_EQ((int)d.time[0][0].stage[SG_ATK], 0);
}

// A Persecucion apanha quem sai pelo golpe; se o derruba, ja nao ha relevo.
TEST(dupla_relevo, o_pursuit_apanha_quem_da_ida_e_volta) {
  for (int cai = 0; cai < 2; cai++) {
    btRngSemente(9);
    Dupla d = montaTroca("UTURN", "PURSUIT");
    d.em(0, 0)->stage[SG_SPE] = 6;
    if (cai) d.em(0, 0)->hp = 1;
    d.escolhe(0, 0, 0, DU2_POS(1, 1));
    d.escolhe(0, 1, 0, DU2_NINGUEM);
    rivaisEscolhem(d, DU2_POS(0, 1));
    d.iniciaRonda();
    DuplaAcao a;
    CHECK(d.proximaAcao(a) && d.relevo(0, 0, 2));
    CHECK(d.proximaAcao(a) && a.chama);
    CHECK(d.proximaAcao(a) && a.ator == DU2_POS(1, 0) && a.n == 1 && a.imp[0].alvo == DU2_POS(0, 0));
    int entrou = 0;
    while (d.proximaAcao(a)) if (a.entra >= 0) entrou++;
    CHECK_EQ(entrou, cai ? 0 : 1);
    CHECK(!d.relevoEmCurso());
    CHECK_EQ((int)d.campo[0][0], cai ? 0 : 2);
    CHECK(d.precisaSubstituto(0, 0) == (cai != 0));
    btRngDesliga();
  }
}

// O Rugido de um rival arrasta o meu: entra um do banco, e quem ainda nao
// tinha agido perde a vez.
TEST(dupla_relevo, o_rugido_arrasta_e_quem_entra_nao_faz_nada) {
  btRngSemente(3);
  Dupla d = montaTroca("TRICKROOM", "ROAR");       // prioridades -7 e -6
  d.escolhe(0, 0, 0, DU2_NINGUEM);
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  rivaisEscolhem(d, DU2_POS(0, 0));
  DuplaAcao ac[8];
  const uint8_t n = rodaRonda(d, ac, 8);
  CHECK_EQ((int)n, 3);
  CHECK(ac[2].ator == DU2_POS(1, 0) && ac[2].arrastado == DU2_POS(0, 0));
  CHECK(d.campo[0][0] == 2 || d.campo[0][0] == 3);
  CHECK_MSG(!d.b.trickRoom, "o arrastado ainda agiu");
  btRngDesliga();
}
// Agarrado, ou sem ninguem no banco: falha.
TEST(dupla_relevo, o_rugido_falha_em_quem_se_agarra_e_sem_banco) {
  for (int q = 0; q < 2; q++) {
    Dupla d = montaTroca("SPLASH", "ROAR");
    if (q) d.em(0, 0)->ingrained = true;
    else d.time[0][2].hp = d.time[0][3].hp = 0;
    rivaisEscolhem(d, DU2_POS(0, 0));
    DuplaAcao ac[8];
    const uint8_t n = rodaRonda(d, ac, 8);
    CHECK(n == 2 && ac[1].imp[0].r.failed && ac[1].arrastado == DU2_NINGUEM);
    CHECK_EQ((int)d.campo[0][0], 0);
  }
}
// Um selvagem so foge se esta SOZINHO, e nao e de nivel maior.
TEST(dupla_relevo, o_selvagem_so_foge_se_esta_sozinho) {
  for (int q = 0; q < 3; q++) {
    for (const char *g : { "ROAR", "DRAGONTAIL" }) {
      btRngSemente(2);
      Dupla d = montaTroca(g, "SPLASH");
      for (uint8_t p = 0; p < 2; p++) d.em(1, p)->hpMax = d.em(1, p)->hp = 900;
      if (q) d.em(1, 1)->hp = 0;
      if (q == 2) d.em(1, 0)->level = 51;
      if (q) d.campo[1][1] = -1;
      d.em(0, 0)->sureHit = true;
      d.escolhe(0, 0, 0, DU2_POS(1, 0));
      DuplaAcao ac[8];
      rodaRonda(d, ac, 8);
      CHECK_MSG(d.fugiu == (q == 1) && d.over == (q == 1), std::string(g) + " caso " + std::to_string(q));
      if (q == 1) CHECK_EQ((int)d.winner, 0xFF);
      btRngDesliga();
    }
  }
}
// Contra um treinador sai um dos dois e entra o do banco dele.
TEST(dupla_relevo, a_cola_dragon_arrasta_o_do_treinador) {
  btRngSemente(2);
  Combatant t0[2] = { bicho(143, 50, "DRAGONTAIL"), bicho(143, 50, "SPLASH") };
  Combatant t1[3] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH"), bicho(25, 50, "SPLASH") };
  Dupla d;
  d.start(t0, 2, t1, 3);
  d.b.isTrainer = true;
  d.em(0, 0)->sureHit = true;
  d.escolhe(0, 0, 0, DU2_POS(1, 1));
  DuplaAcao ac[8];
  rodaRonda(d, ac, 8);
  CHECK(ac[0].imp[0].r.damage && ac[0].arrastado == DU2_POS(1, 1));
  CHECK(d.campo[1][1] == 2 && d.campo[1][0] == 0 && !d.over);
  btRngDesliga();
}
TEST(dupla_relevo, a_huida_do_rival_da_direita_pede_o_dele) {
  btRngSemente(2);
  Combatant t0[2] = { bicho(143, 50, "TACKLE"), bicho(143, 50, "SPLASH") };
  Combatant t1[3] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH"), bicho(25, 50, "SPLASH") };
  t1[1].ability = abd("Wimp Out");
  CHECK(abilAt(t1[1].ability).fx == AB_WIMP_OUT);
  Dupla d;
  d.start(t0, 2, t1, 3);
  d.em(1, 1)->hp = d.em(1, 1)->hpMax / 2 + 1;
  d.em(0, 0)->sureHit = true;
  d.escolhe(0, 0, 0, DU2_POS(1, 1));
  d.iniciaRonda();
  DuplaAcao a;
  CHECK(d.proximaAcao(a));
  CHECK(d.pedeRelevo(1, 1) && !d.pedeRelevo(1, 0) && !d.pedeRelevo(0, 0));
  btRngDesliga();
}

TEST(dupla_relevo, quinhentos_combates_com_golpes_de_troca) {
  static const char *const G[] = { "UTURN", "ROAR", "DRAGONTAIL", "BATONPASS", "VOLTSWITCH", "PURSUIT",
                                   "EARTHQUAKE", "SWORDSDANCE" };
  btRngSemente(77);
  int acabou = 0, arr = 0, rel = 0;
  for (int c = 0; c < 500; c++) {
    Combatant t[2][5];
    for (uint8_t l = 0; l < 2; l++)
      for (uint8_t i = 0; i < 5; i++) {
        t[l][i] = bicho((int16_t)(1 + btRand(400)), 50, G[btRand(8)]);
        t[l][i].moves[1] = mvd(G[btRand(8)]); t[l][i].usesLeft[1] = 10; t[l][i].nMoves = 2;
        if (!btRand(5)) t[l][i].ability = abd("Wimp Out");
      }
    static Dupla d;
    d.start(t[0], 5, t[1], 5);
    d.b.isTrainer = true;
    for (int r = 0; r < 200 && !d.over; r++) {
      for (uint8_t l = 0; l < 2; l++)
        for (uint8_t p = 0; p < 2; p++)
          if (d.vivo(l, p)) d.escolhe(l, p, (uint8_t)btRand(2), DU2_POS(l ^ 1, btRand(2)));
      d.iniciaRonda();
      DuplaAcao a;
      int passos = 0;
      while (d.proximaAcao(a)) {
        CHECK_MSG(++passos < 40, "a ronda nao acaba");
        if (passos >= 40) break;
        if (a.arrastado != DU2_NINGUEM) arr++;
        for (uint8_t l = 0; l < 2 && !d.relevoEmCurso(); l++)
          for (uint8_t p = 0; p < 2; p++)
            if (d.pedeRelevo(l, p) && !d.relevoEmCurso())
              for (uint8_t i = 0; i < 5; i++) if (d.relevo(l, p, i)) { rel++; break; }
        CHECK(d.prox <= d.nFila && d.nFila <= 4);
        for (uint8_t l = 0; l < 2; l++)
          CHECK(d.campo[l][0] < 0 || d.campo[l][0] != d.campo[l][1]);
      }
      d.fechaRonda();
      d.limpaEventos();
      for (uint8_t l = 0; l < 2; l++)
        for (uint8_t p = 0; p < 2; p++) if (d.precisaSubstituto(l, p)) d.substituiProximo(l, p);
    }
    if (d.over) acabou++;
  }
  CHECK_EQ(acabou, 500);
  CHECK_MSG(arr > 50 && rel > 200, "montaje: quase nao houve trocas");
  btRngDesliga();
}

// A habilidade da mega que NAO toca nos rivais (o clima) tambem se diz: a
// Intimidacao de cima ja era anotada ao passar pelo segundo rival.
TEST(dupla_frases, a_mega_que_traz_o_clima_diz_se) {
  Combatant t0[2] = { bicho(460, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  Combatant t1[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  t0[0].ability = 0;
  t0[0].item = pedraDe(460);
  Dupla d;
  d.start(t0, 2, t1, 2);
  CHECK_MSG(d.b.weather == WE_NONE, "premissa: ceu limpo antes da mega");
  d.limpaEventos();
  CHECK(d.marcaMega(0, 0));
  d.escolhe(0, 0, 0, DU2_NINGUEM);
  d.iniciaRonda();
  DuplaAcao a;
  CHECK(d.proximaAcao(a) && a.mega);
  CHECK_EQ((int)d.b.weather, (int)WE_HAIL);
  CHECK(d.nEv == 1 && d.ev[0].tipo == DE_ABIL && d.ev[0].quem == DU2_POS(0, 0));
}

TEST(dupla_relevo, ultima_palabra_e_fria_acogida_tambem_saem) {
  for (int q = 0; q < 2; q++) {
    Dupla d = montaTroca(q ? "CHILLYRECEPTION" : "PARTINGSHOT", "SPLASH");
    d.em(0, 0)->stage[SG_SPE] = 6;
    d.escolhe(0, 0, 0, q ? (uint8_t)DU2_NINGUEM : (uint8_t)DU2_POS(1, 0));
    d.escolhe(0, 1, 0, DU2_NINGUEM);
    rivaisEscolhem(d, DU2_NINGUEM);
    d.iniciaRonda();
    DuplaAcao a;
    CHECK(d.proximaAcao(a) && a.ator == DU2_POS(0, 0));
    if (q) CHECK_EQ((int)d.b.weather, (int)WE_HAIL);
    else CHECK_EQ((int)d.em(1, 0)->stage[SG_SPA], -1);
    CHECK(d.pedeRelevo(0, 0) && !d.pedeRelevo(1, 0));
  }
}

// ============================================== o que chega ao PARCEIRO
// (leva 92, segunda rodada). Anil: Target UserAndAllies / NearAlly e
// DamageCalcFromAlly em 009_Battle_AbilityEffects.rb.
static uint16_t habDe(const char *nome) {
  for (uint16_t i = 1; i < ABIL_COUNT; i++) if (!strcmp(abilAt(i).name, nome)) return i;
  CHECK_MSG(false, std::string("nao ha a habilidade ") + nome);
  return 0;
}
static bool agePrimeiroT(Dupla &d, uint8_t alvo, DuplaAcao &a) {
  d.em(0, 0)->stage[SG_SPE] = 6;
  d.escolhe(0, 0, 0, alvo);
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  rivaisEscolhem(d, DU2_NINGUEM);
  d.iniciaRonda();
  return d.proximaAcao(a) && a.ator == DU2_POS(0, 0);
}

TEST(dupla_parceiro, aullido_sobe_os_dois_e_niebla_aromatica_so_o_parceiro) {
  for (int q = 0; q < 2; q++) {
    Dupla d = montaTroca(q ? "AROMATICMIST" : "HOWL", "SPLASH");
    const uint8_t pp = d.em(0, 0)->usesLeft[0];
    DuplaAcao a;
    CHECK(agePrimeiroT(d, DU2_NINGUEM, a));
    const uint8_t s = q ? SG_SPD : SG_ATK;
    CHECK_EQ((int)d.em(0, 0)->stage[s], q ? 0 : 1);
    CHECK_EQ((int)d.em(0, 1)->stage[s], 1);
    CHECK_EQ((int)d.em(1, 0)->stage[s], 0);
    CHECK_EQ((int)a.n, q ? 1 : 2);
    CHECK(a.imp[a.n - 1].alvo == DU2_POS(0, 1) && a.imp[a.n - 1].r.noParceiro);
    CHECK_EQ((int)d.em(0, 0)->usesLeft[0], pp - 1);     // um PP, e nao dois
  }
}

TEST(dupla_parceiro, gota_vital_e_cura_selvatica_curam_os_dois) {
  for (int q = 0; q < 2; q++) {
    Dupla d = montaTroca(q ? "JUNGLEHEALING" : "LIFEDEW", "SPLASH");
    Combatant &eu = *d.em(0, 0), &ele = *d.em(0, 1);
    ele.hp = ele.hpMax / 2;                 // eu estou inteiro: so ele precisa
    ele.status = ST_BURN;
    const uint16_t antes = ele.hp;
    DuplaAcao a;
    CHECK(agePrimeiroT(d, DU2_NINGUEM, a));
    CHECK_EQ((int)ele.hp, antes + ele.hpMax / 4);
    CHECK_EQ((int)eu.hp, (int)eu.hpMax);
    CHECK_EQ((int)ele.status, (int)(q ? ST_NONE : ST_BURN));
    // conta-se SO o do parceiro: o meu "falhou" nao e falhar
    CHECK(a.n == 1 && a.imp[0].alvo == DU2_POS(0, 1) && !a.imp[0].r.failed);
    CHECK_EQ((int)a.imp[0].r.healed, ele.hpMax / 4);
    CHECK(!eu.lastFailed);
  }
  Dupla d = montaTroca("LIFEDEW", "SPLASH");  // inteiros os dois: falha, uma vez
  DuplaAcao a;
  CHECK(agePrimeiroT(d, DU2_NINGUEM, a));
  CHECK(a.n == 1 && a.imp[0].r.failed);
}

TEST(dupla_parceiro, campana_cura_o_time_inteiro) {
  Dupla d = montaTroca("HEALBELL", "SPLASH");
  for (uint8_t i = 0; i < 4; i++) d.time[0][i].status = ST_POISON;
  d.em(1, 0)->status = ST_POISON;
  DuplaAcao a;
  CHECK(agePrimeiroT(d, DU2_NINGUEM, a));
  for (uint8_t i = 0; i < 4; i++) CHECK_EQ((int)d.time[0][i].status, (int)ST_NONE);
  CHECK_EQ((int)d.em(1, 0)->status, (int)ST_POISON);
}

TEST(dupla_parceiro, canto_mortal_e_niebla_tocam_nos_quatro) {
  Dupla d = montaTroca("PERISHSONG", "SPLASH");
  d.em(1, 1)->ability = habDe("Soundproof");
  DuplaAcao a;
  CHECK(agePrimeiroT(d, DU2_NINGUEM, a));
  CHECK(d.em(0, 0)->perish == 3 && d.em(0, 1)->perish == 3 && d.em(1, 0)->perish == 3);
  CHECK_EQ((int)d.em(1, 1)->perish, 0xFF);
  // os da frente ja marcados: ainda falta o outro rival, e por isso nao falha
  Dupla e = montaTroca("PERISHSONG", "SPLASH");
  e.em(0, 0)->perish = e.em(1, 0)->perish = 2;
  CHECK(agePrimeiroT(e, DU2_NINGUEM, a));
  CHECK(!a.imp[0].r.failed && e.em(1, 1)->perish == 3 && e.em(1, 0)->perish == 2);
  CHECK(agePrimeiroT(e, DU2_NINGUEM, a) && a.imp[0].r.failed);   // todos marcados

  Dupla f = montaTroca("HAZE", "SPLASH");
  for (uint8_t q = 0; q < 4; q++) f.em(DU2_LADO(q), DU2_PPOS(q))->stage[SG_ATK] = 2;
  CHECK(agePrimeiroT(f, DU2_NINGUEM, a));
  for (uint8_t q = 0; q < 4; q++) CHECK_EQ((int)f.em(DU2_LADO(q), DU2_PPOS(q))->stage[SG_ATK], 0);
}

// O dano medio de um golpe com uma habilidade no parceiro e outra em quem bate.
static uint32_t danoComT(const char *golpe, const char *minha, const char *doParceiro,
                         const char *doOutroRival = nullptr, uint8_t clima = WE_NONE) {
  uint32_t soma = 0;
  btRngSemente(99);
  for (int i = 0; i < 40; i++) {
    Dupla d = montaTroca(golpe, "SPLASH");
    d.b.weather = clima;
    d.em(0, 0)->ability = minha ? habDe(minha) : 0;
    d.em(0, 1)->ability = doParceiro ? habDe(doParceiro) : 0;
    d.em(1, 0)->ability = 0;
    d.em(1, 1)->ability = doOutroRival ? habDe(doOutroRival) : 0;
    d.em(1, 0)->hpMax = d.em(1, 0)->hp = 5000;
    d.em(0, 0)->stage[SG_ACC] = 6;
    DuplaAcao a;
    CHECK(agePrimeiroT(d, DU2_POS(1, 0), a));
    if (!a.imp[0].r.crit) soma += a.imp[0].r.damage;
    else soma += a.imp[0].r.damage * 2 / 3;
  }
  btRngDesliga();
  return soma;
}
static int porCentoT(uint32_t a, uint32_t b) { return (int)((a * 100 + b / 2) / b); }

TEST(dupla_parceiro, as_habilidades_que_ajudam_o_golpe_do_outro) {
  struct { const char *golpe, *minha, *dele; uint8_t clima; int espera; } T[] = {
    { "SWIFT", nullptr, "Battery", WE_NONE, 130 },
    { "TACKLE", nullptr, "Battery", WE_NONE, 100 },
    { "TACKLE", nullptr, "Power Spot", WE_NONE, 130 },
    { "IRONHEAD", nullptr, "Steely Spirit", WE_NONE, 150 },
    { "TACKLE", nullptr, "Steely Spirit", WE_NONE, 100 },
    { "SWIFT", "Plus", "Minus", WE_NONE, 150 },
    { "SWIFT", "Plus", "Plus", WE_NONE, 150 },
    { "TACKLE", "Plus", "Minus", WE_NONE, 100 },
    { "SWIFT", nullptr, "Minus", WE_NONE, 100 },
    { "TACKLE", nullptr, "Flower Gift", WE_SUN, 150 },
    { "TACKLE", nullptr, "Flower Gift", WE_NONE, 100 },
    { "MOONBLAST", nullptr, "Fairy Aura", WE_NONE, 133 },
    { "TACKLE", nullptr, "Fairy Aura", WE_NONE, 100 },
    { "TACKLE", nullptr, "Sword of Ruin", WE_NONE, 133 },
    { "TACKLE", nullptr, "Tablets of Ruin", WE_NONE, 75 },
  };
  for (auto &x : T) {
    const uint32_t sem = danoComT(x.golpe, x.minha, nullptr, nullptr, x.clima);
    const int p = porCentoT(danoComT(x.golpe, x.minha, x.dele, nullptr, x.clima), sem);
    CHECK_MSG(p >= x.espera - 4 && p <= x.espera + 4,
              std::string(x.golpe) + " + " + x.dele + ": " + std::to_string(p) + "%");
  }
  // a aura nao se soma com a minha, nem a do outro rival a falta
  const uint32_t uma = danoComT("MOONBLAST", "Fairy Aura", nullptr);
  CHECK_EQ(porCentoT(danoComT("MOONBLAST", "Fairy Aura", "Fairy Aura"), uma), 100);
  const uint32_t nada = danoComT("MOONBLAST", nullptr, nullptr);
  const int r = porCentoT(danoComT("MOONBLAST", nullptr, nullptr, "Fairy Aura"), nada);
  CHECK(r >= 129 && r <= 137);
}

TEST(dupla_parceiro, telepatia_nao_leva_o_terremoto_do_parceiro) {
  for (int q = 0; q < 2; q++) {
    Dupla d = montaTroca("EARTHQUAKE", "SPLASH");
    d.em(0, 1)->ability = q ? habDe("Telepathy") : 0;
    DuplaAcao a;
    CHECK(agePrimeiroT(d, DU2_NINGUEM, a));
    CHECK_EQ(d.em(0, 1)->hp == d.em(0, 1)->hpMax, q == 1);
    CHECK(d.em(1, 0)->hp < d.em(1, 0)->hpMax);
  }
  // e na dupla entrar com ela nao protege do rival
  Combatant t0[2] = { bicho(143, 50, "SPLASH"), bicho(143, 50, "SPLASH") };
  Combatant t1[2] = { bicho(19, 50, "SPLASH"), bicho(16, 50, "SPLASH") };
  t0[0].ability = t0[1].ability = habDe("Telepathy");
  Dupla d;
  d.start(t0, 2, t1, 2);
  CHECK(!d.em(0, 1)->protecting);
}

TEST(dupla_parceiro, a_majestade_cobre_o_lado_todo) {
  for (int q = 0; q < 3; q++) {
    Dupla d = montaTroca("QUICKATTACK", "SPLASH");
    d.em(1, 1)->ability = q == 1 ? habDe("Dazzling") : q == 2 ? habDe("Armor Tail") : 0;
    DuplaAcao a;
    CHECK(agePrimeiroT(d, DU2_POS(1, 0), a));
    CHECK_EQ(a.imp[0].r.failed, q > 0);
  }
  Dupla d = montaTroca("QUICKATTACK", "SPLASH");   // a do MEU parceiro nao me trava
  d.em(0, 1)->ability = habDe("Queenly Majesty");
  DuplaAcao a;
  CHECK(agePrimeiroT(d, DU2_POS(1, 0), a));
  CHECK(a.imp[0].r.damage > 0);
}

TEST(dupla_parceiro, a_bateria_nao_passa_a_quem_entra) {
  Dupla d = montaTroca("SPLASH", "SPLASH");
  d.em(0, 0)->ability = habDe("Battery");
  CHECK(d.escolheTroca(0, 0, 2));
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  rivaisEscolhem(d, DU2_NINGUEM);
  DuplaAcao ac[8];
  rodaRonda(d, ac, 8);
  CHECK_EQ((int)d.campo[0][0], 2);
  CHECK_EQ((int)d.em(0, 0)->charged, 0);
}

TEST(dupla_parceiro, alma_cura_tira_o_estado_ao_outro) {
  int curou = 0;
  btRngSemente(3);
  for (int i = 0; i < 400; i++) {
    Dupla d = montaTroca("SPLASH", "SPLASH");
    d.em(0, 0)->ability = habDe("Healer");
    d.em(0, 0)->status = ST_PARALYSIS;
    d.em(0, 1)->status = ST_PARALYSIS;
    d.limpaEventos();
    d.fechaRonda();
    CHECK_EQ((int)d.em(0, 0)->status, (int)ST_PARALYSIS);   // a si mesmo nao
    if (d.em(0, 1)->status == ST_NONE) {
      curou++;
      CHECK(d.nEv && d.ev[0].tipo == DE_ABIL && d.ev[0].quem == DU2_POS(0, 0));
    }
  }
  btRngDesliga();
  CHECK_MSG(curou > 90 && curou < 150, std::to_string(curou) + " de 400, e sao 30%");
}

static uint8_t objPorFxT(uint8_t fx) {
  for (uint8_t i = 1; i < ITEM_COUNT; i++) if (ITEM_TBL[i].fx == fx) return i;
  return 0;
}
TEST(dupla_parceiro, simbiose_da_o_objeto_a_quem_gastou_o_seu) {
  const uint8_t baya = objPorFxT(IT_BERRY_HEAL), restos = objPorFxT(IT_LEFTOVERS);
  CHECK(baya && restos);
  for (int q = 0; q < 3; q++) {
    btRngSemente(11);
    Dupla d = montaTroca("SPLASH", q == 2 ? "KNOCKOFF" : "TACKLE");
    Combatant &eu = *d.em(0, 0), &ele = *d.em(0, 1);
    eu.ability = 0;
    ele.ability = q == 1 ? 0 : habDe("Symbiosis");
    eu.item = baya;
    ele.item = restos;
    eu.hp = eu.hpMax / 2 + 1;                  // o golpe fa-lo comer a baya
    if (q == 2) eu.hp = eu.hpMax;              // aqui tiram-lha: nao a gastou
    d.em(1, 0)->stage[SG_SPE] = 6;
    d.em(1, 0)->stage[SG_ACC] = 6;
    d.escolhe(0, 0, 0, DU2_NINGUEM);
    d.escolhe(0, 1, 0, DU2_NINGUEM);
    rivaisEscolhem(d, DU2_POS(0, 0));
    d.iniciaRonda();
    d.limpaEventos();
    DuplaAcao a;
    d.b.isTrainer = true;                      // um selvagem nao tira nada
    CHECK(d.proximaAcao(a) && a.ator == DU2_POS(1, 0));
    if (q != 2) { while (d.proximaAcao(a)) {} d.fechaRonda(); }   // a baya come-se no fim
    CHECK_MSG(q == 2 || eu.itemComido == baya, "premissa: nao comeu a baya");
    CHECK_EQ((int)eu.item, (int)(q ? IT_NONE : restos));
    CHECK_EQ((int)ele.item, (int)(q ? restos : IT_NONE));
    int disse = 0;
    for (uint8_t i = 0; i < d.nEv; i++)
      if (d.ev[i].tipo == DE_ABIL && d.ev[i].quem == DU2_POS(0, 1)) disse++;
    CHECK_EQ(disse, q ? 0 : 1);
    btRngDesliga();
  }
}

TEST(dupla_parceiro, heliocola_acerta_em_quem_escolheu) {
  for (int q = 0; q < 2; q++) {
    Dupla d = montaTroca("TACKLE", "FOLLOWME");
    d.em(0, 0)->ability = q ? habDe("Propeller Tail") : 0;
    d.em(1, 0)->stage[SG_SPE] = 6;
    d.escolhe(0, 0, 0, DU2_POS(1, 1));
    d.escolhe(0, 1, 0, DU2_NINGUEM);
    rivaisEscolhem(d, DU2_NINGUEM);
    d.iniciaRonda();
    DuplaAcao a;
    CHECK(d.proximaAcao(a) && a.ator == DU2_POS(1, 0));
    while (d.proximaAcao(a) && a.ator != DU2_POS(0, 0)) {}
    CHECK_EQ((int)a.imp[0].alvo, (int)DU2_POS(1, q));
  }
}

TEST(dupla_parceiro, ultimo_adios_conta_os_caidos_do_time) {
  uint32_t dano[2];
  for (int q = 0; q < 2; q++) {
    btRngSemente(21);
    Dupla d = montaTroca("LASTRESPECTS", "SPLASH");
    d.em(1, 0)->hpMax = d.em(1, 0)->hp = 9000;
    d.em(1, 0)->typeSet = T_WATER;             // (a um Normal o Fantasma nao toca)
    if (q) d.time[0][2].hp = d.time[0][3].hp = 0;
    DuplaAcao a;
    CHECK(agePrimeiroT(d, DU2_POS(1, 0), a));
    dano[q] = a.imp[0].r.damage;
    CHECK_EQ((int)d.em(0, 0)->alliesFallen, q ? 2 : 0);
    btRngDesliga();
  }
  const int p = porCentoT(dano[1], dano[0]);
  CHECK_MSG(p > 285 && p < 315, std::to_string(p) + "%");
}

// E a meio da ronda, com o que se gasta ao levar o golpe.
TEST(dupla_parceiro, simbiose_a_meio_da_ronda_com_a_banda) {
  const uint8_t banda = objPorFxT(IT_FOCUS_SASH), restos = objPorFxT(IT_LEFTOVERS);
  btRngSemente(11);
  Dupla d = montaTroca("SPLASH", "TACKLE");
  Combatant &eu = *d.em(0, 0), &ele = *d.em(0, 1);
  eu.ability = 0;
  ele.ability = habDe("Symbiosis");
  eu.item = banda;
  ele.item = restos;
  eu.hpMax = eu.hp = 5;
  d.em(1, 0)->stage[SG_SPE] = d.em(1, 0)->stage[SG_ACC] = 6;
  d.escolhe(0, 0, 0, DU2_NINGUEM);
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  rivaisEscolhem(d, DU2_POS(0, 0));
  d.iniciaRonda();
  d.limpaEventos();
  DuplaAcao a;
  CHECK(d.proximaAcao(a) && eu.hp == 1);
  CHECK(eu.item == restos && ele.item == IT_NONE);
  CHECK(d.nEv == 1 && d.ev[0].tipo == DE_ABIL && d.ev[0].quem == DU2_POS(0, 1));
  btRngDesliga();
}

// ================================================ leva 92: os golpes novos

// Todos escolhem o golpe que trazem; o meu da esquerda aponta a `meu`, o meu
// da direita a `par`, o rival da esquerda a `riv`. A fila fica pronta.
static void comecaT(Dupla &d, uint8_t meu, uint8_t par = DU2_POS(1, 0), uint8_t riv = DU2_POS(0, 0)) {
  d.escolhe(0, 0, 0, meu);
  d.escolhe(0, 1, 0, par);
  rivaisEscolhem(d, riv);
  d.iniciaRonda();
}
static void poeGolpeT(Dupla &d, uint8_t q, const char *g) {
  Combatant &c = *d.em(DU2_LADO(q), DU2_PPOS(q));
  c.moves[0] = mvd(g);
  c.usesLeft[0] = 20;
}

TEST(dupla_novos, motivacao_e_animo_dragao_so_no_parceiro) {
  Dupla d = montaTroca("COACHING", "SPLASH");
  DuplaAcao a;
  CHECK(agePrimeiroT(d, DU2_NINGUEM, a));
  CHECK(a.n == 1 && a.imp[0].alvo == DU2_POS(0, 1) && !a.imp[0].r.failed);
  CHECK(d.em(0, 1)->stage[SG_ATK] == 1 && d.em(0, 1)->stage[SG_DEF] == 1);
  CHECK(d.em(0, 0)->stage[SG_ATK] == 0 && d.em(0, 0)->stage[SG_DEF] == 0);
  CHECK(d.em(1, 0)->stage[SG_ATK] == 0 && d.em(1, 1)->stage[SG_ATK] == 0);

  for (int q = 0; q < 2; q++) {
    Dupla e = montaTroca("DRAGONCHEER", "SPLASH");
    if (q) e.em(0, 1)->typeSet = T_DRAGON;
    CHECK(agePrimeiroT(e, DU2_NINGUEM, a));
    CHECK_EQ((int)a.imp[0].r.sideFx, (int)FX_DRAGON_CHEER);
    CHECK_EQ((int)e.em(0, 1)->critStage, q ? 2 : 1);
    CHECK_EQ((int)e.em(0, 0)->critStage, 0);
    CHECK(agePrimeiroT(e, DU2_NINGUEM, a) && a.imp[0].r.failed);      // ja o tinha
  }
  // sem parceiro, falham os dois
  for (const char *g : { "COACHING", "DRAGONCHEER" }) {
    Dupla f = montaTroca(g, "SPLASH");
    f.em(0, 1)->hp = 0;
    CHECK(agePrimeiroT(f, DU2_NINGUEM, a));
    CHECK(!a.n || a.imp[0].r.failed);
    CHECK(f.em(0, 0)->stage[SG_ATK] == 0 && f.em(0, 0)->critStage == 0);
  }
}

TEST(dupla_novos, decoracao_no_parceiro_e_no_rival) {
  for (uint8_t al : { (uint8_t)DU2_POS(0, 1), (uint8_t)DU2_POS(1, 1) }) {
    Dupla d = montaTroca("DECORATE", "SPLASH");
    DuplaAcao a;
    CHECK(agePrimeiroT(d, al, a) && !a.imp[0].r.failed);
    for (uint8_t q = 0; q < 4; q++) {
      CHECK_EQ((int)d.em(DU2_LADO(q), DU2_PPOS(q))->stage[SG_ATK], q == al ? 2 : 0);
      CHECK_EQ((int)d.em(DU2_LADO(q), DU2_PPOS(q))->stage[SG_SPA], q == al ? 2 : 0);
    }
  }
}

TEST(dupla_novos, pinhao_e_fluxo_so_em_quem_tem_mais_ou_menos) {
  struct { const char *g; uint8_t s1, s2; } G[] = { { "GEARUP", SG_ATK, SG_SPA }, { "MAGNETICFLUX", SG_DEF, SG_SPD } };
  for (auto &g : G)
    for (int q = 0; q < 4; q++) {
      Dupla d = montaTroca(g.g, "SPLASH");
      d.em(0, 0)->ability = q & 1 ? habDe("Plus") : 0;
      d.em(0, 1)->ability = q & 2 ? habDe("Minus") : 0;
      DuplaAcao a;
      CHECK(agePrimeiroT(d, DU2_NINGUEM, a));
      for (uint8_t s : { g.s1, g.s2 }) {
        CHECK_EQ((int)d.em(0, 0)->stage[s], q & 1 ? 1 : 0);
        CHECK_EQ((int)d.em(0, 1)->stage[s], q & 2 ? 1 : 0);
        CHECK_EQ((int)d.em(1, 0)->stage[s], 0);
      }
      bool algum = false;
      for (uint8_t i = 0; i < a.n; i++) if (!a.imp[i].r.failed) algum = true;
      CHECK_EQ(algum, q > 0);
    }
}

TEST(dupla_novos, truco_defesa_para_o_apoio_e_so_nesta_ronda) {
  for (int q = 0; q < 2; q++) {
    Dupla d = montaTroca("CRAFTYSHIELD", q ? "TACKLE" : "GROWL");
    d.em(1, 0)->stage[SG_ACC] = 6;
    comecaT(d, DU2_NINGUEM, DU2_NINGUEM);
    DuplaAcao a;
    while (d.proximaAcao(a) && a.ator != DU2_POS(1, 0)) {}
    CHECK_EQ((int)a.n, q ? 1 : 2);
    for (uint8_t i = 0; i < a.n; i++) CHECK_EQ((int)a.imp[i].r.escudo, q ? 0 : 1);
    CHECK_EQ((int)d.em(0, 0)->stage[SG_ATK], 0);
    CHECK_EQ((int)d.em(0, 1)->stage[SG_ATK], 0);
    if (q) CHECK(a.imp[0].r.damage > 0);
    while (d.proximaAcao(a)) {}
    d.fechaRonda();
    CHECK(!d.b.trucoGuarda[0]);
    if (q) continue;
    poeGolpeT(d, DU2_POS(0, 0), "SPLASH");
    comecaT(d, DU2_NINGUEM, DU2_NINGUEM);
    while (d.proximaAcao(a)) {}
    CHECK_EQ((int)d.em(0, 1)->stage[SG_ATK], -1);
  }
}

TEST(dupla_novos, o_tatame_para_o_dano_e_so_ao_entrar) {
  Dupla d = montaTroca("MATBLOCK", "RAZORLEAF");
  d.em(0, 0)->stage[SG_SPE] = 6;
  d.em(1, 0)->stage[SG_ACC] = 6;
  comecaT(d, DU2_NINGUEM, DU2_NINGUEM);
  DuplaAcao a;
  CHECK(d.proximaAcao(a) && a.ator == DU2_POS(0, 0) && a.imp[0].r.sideFx == FX_MAT_BLOCK);
  while (d.proximaAcao(a) && a.ator != DU2_POS(1, 0)) {}
  CHECK_EQ((int)a.n, 2);
  for (uint8_t i = 0; i < a.n; i++) CHECK_EQ((int)a.imp[i].r.escudo, 2);
  for (uint8_t p = 0; p < 2; p++) CHECK_EQ((int)d.em(0, p)->hp, (int)d.em(0, p)->hpMax);
  while (d.proximaAcao(a)) {}
  d.fechaRonda();
  comecaT(d, DU2_NINGUEM, DU2_NINGUEM);             // na segunda ronda ja nao da
  CHECK(d.proximaAcao(a) && a.ator == DU2_POS(0, 0) && a.imp[0].r.failed);
}

TEST(dupla_novos, cede_a_vez_e_o_parceiro_vem_ja) {
  Dupla d = montaTroca("AFTERYOU", "SPLASH");
  d.em(0, 0)->stage[SG_SPE] = 6;
  d.em(0, 1)->stage[SG_SPE] = -6;                   // o mais lento dos quatro
  comecaT(d, DU2_POS(0, 1));
  DuplaAcao a;
  CHECK(d.proximaAcao(a) && a.ator == DU2_POS(0, 0));
  CHECK(!a.imp[0].r.failed && a.imp[0].alvo == DU2_POS(0, 1));
  uint8_t ordem[3], n = 0;
  while (d.proximaAcao(a) && n < 3) ordem[n++] = a.ator;
  CHECK_EQ((int)n, 3);
  CHECK_EQ((int)ordem[0], (int)DU2_POS(0, 1));
  // a quem ja agiu nao se cede nada
  Dupla e = montaTroca("AFTERYOU", "SPLASH");
  e.em(0, 0)->stage[SG_SPE] = -6;
  comecaT(e, DU2_POS(0, 1));
  while (e.proximaAcao(a) && a.ator != DU2_POS(0, 0)) {}
  CHECK(a.n && a.imp[0].r.failed);
}

TEST(dupla_novos, ultimo_lugar_manda_o_rival_para_o_fim) {
  Dupla d = montaTroca("QUASH", "SPLASH");
  d.em(0, 0)->stage[SG_SPE] = 6;
  d.em(1, 0)->stage[SG_SPE] = 1;                    // depois de mim, antes dos outros
  comecaT(d, DU2_POS(1, 0));
  DuplaAcao a;
  CHECK(d.proximaAcao(a) && a.ator == DU2_POS(0, 0) && !a.imp[0].r.failed);
  uint8_t ordem[3] = { 9, 9, 9 }, n = 0;
  while (d.proximaAcao(a) && n < 3) ordem[n++] = a.ator;
  CHECK_EQ((int)n, 3);
  CHECK_EQ((int)ordem[2], (int)DU2_POS(1, 0));
  // quem ja ia ser o ultimo: falha
  Dupla e = montaTroca("QUASH", "SPLASH");
  e.em(0, 0)->stage[SG_SPE] = 6;
  e.em(1, 0)->stage[SG_SPE] = -6;
  comecaT(e, DU2_POS(1, 0));
  CHECK(e.proximaAcao(a) && a.imp[0].r.failed);
}

TEST(dupla_novos, mandato_repete_o_ultimo_golpe_do_parceiro) {
  Dupla d = montaTroca("INSTRUCT", "SPLASH");
  poeGolpeT(d, DU2_POS(0, 1), "TACKLE");
  d.em(0, 0)->stage[SG_SPE] = -6;
  d.em(0, 1)->stage[SG_SPE] = d.em(0, 1)->stage[SG_ACC] = 6;
  d.em(1, 1)->hpMax = d.em(1, 1)->hp = 2000;
  comecaT(d, DU2_POS(0, 1), DU2_POS(1, 1));
  DuplaAcao a;
  CHECK(d.proximaAcao(a) && a.ator == DU2_POS(0, 1) && a.imp[0].r.damage);
  const uint16_t hp1 = d.em(1, 1)->hp;
  while (d.proximaAcao(a) && a.ator != DU2_POS(0, 0)) {}
  CHECK(!a.imp[0].r.failed);
  CHECK(d.proximaAcao(a));                          // e ele outra vez, no mesmo
  CHECK(a.ator == DU2_POS(0, 1) && a.mv == mvd("TACKLE") && a.imp[0].alvo == DU2_POS(1, 1));
  CHECK(d.em(1, 1)->hp < hp1);
  CHECK_EQ((int)d.em(0, 1)->usesLeft[0], 18);
  CHECK(!d.proximaAcao(a));
  // sem ultimo golpe nao ha o que repetir
  Dupla e = montaTroca("INSTRUCT", "SPLASH");
  CHECK(agePrimeiroT(e, DU2_POS(0, 1), a) && a.imp[0].r.failed);
  // e se o ultimo ja nao tem PP, tambem nao
  for (int pp = 0; pp < 2; pp++) {
    Dupla f = montaTroca("INSTRUCT", "SPLASH");
    poeGolpeT(f, DU2_POS(0, 1), "TACKLE");
    f.em(0, 1)->lastMove = mvd("TACKLE");
    f.em(0, 1)->usesLeft[0] = (uint8_t)pp;
    CHECK(agePrimeiroT(f, DU2_POS(0, 1), a) && a.imp[0].r.failed == !pp);
  }
}

TEST(dupla_novos, cambio_de_banda_troca_os_dois_de_lugar) {
  Dupla d = montaTroca("ALLYSWITCH", "TACKLE");
  d.em(1, 0)->stage[SG_ACC] = 6;
  comecaT(d, DU2_NINGUEM, DU2_NINGUEM);             // o rival aponta a esquerda
  DuplaAcao a;
  CHECK(d.proximaAcao(a) && a.trocou && a.imp[0].r.sideFx == FX_ALLY_SWITCH);
  CHECK(d.campo[0][0] == 1 && d.campo[0][1] == 0);
  uint8_t vezes[4] = { 0 };
  while (d.proximaAcao(a)) vezes[a.ator]++;
  CHECK(vezes[DU2_POS(0, 0)] == 1 && vezes[DU2_POS(0, 1)] == 0);   // o parceiro age; quem usou, nao
  CHECK(d.time[0][1].hp < d.time[0][1].hpMax);      // levou quem esta agora a esquerda
  CHECK_EQ((int)d.time[0][0].hp, (int)d.time[0][0].hpMax);
  // sem parceiro falha
  Dupla e = montaTroca("ALLYSWITCH", "SPLASH");
  e.em(0, 1)->hp = 0;
  CHECK(agePrimeiroT(e, DU2_NINGUEM, a) && a.imp[0].r.failed && !a.trocou);
  // encadeado, um em tres
  int deu = 0;
  btRngSemente(8);
  for (int i = 0; i < 600; i++) {
    Dupla f = montaTroca("ALLYSWITCH", "SPLASH");
    f.em(0, 0)->protectRun = 1;
    f.em(0, 0)->lastMove = mvd("ALLYSWITCH");
    if (agePrimeiroT(f, DU2_NINGUEM, a) && a.trocou) deu++;
  }
  btRngDesliga();
  CHECK_MSG(deu > 160 && deu < 240, std::to_string(deu) + " de 600, e sao um terco");
}

// Os tres pares de Votos: o primeiro espera, o segundo sai ja, com o tipo
// que resulta, a dobrar, e deixa o campo certo do lado certo.
TEST(dupla_novos, dois_votos_juntos) {
  struct { const char *um, *outro; uint8_t tipo; } V[] = {
    { "FIREPLEDGE", "WATERPLEDGE", T_WATER },
    { "FIREPLEDGE", "GRASSPLEDGE", T_FIRE },
    { "GRASSPLEDGE", "WATERPLEDGE", T_GRASS },
  };
  for (auto &v : V)
    for (int vira = 0; vira < 2; vira++) {
      btRngSemente(31);
      Dupla d = montaTroca(vira ? v.outro : v.um, "SPLASH");
      poeGolpeT(d, DU2_POS(0, 1), vira ? v.um : v.outro);
      for (uint8_t p = 0; p < 2; p++) d.em(1, p)->hpMax = d.em(1, p)->hp = 4000;
      d.em(0, 0)->stage[SG_SPE] = 6;
      d.em(0, 1)->stage[SG_SPE] = -6;
      comecaT(d, DU2_POS(1, 0), DU2_POS(1, 0));
      DuplaAcao a;
      CHECK(d.proximaAcao(a) && a.ator == DU2_POS(0, 0) && a.n == 1 && a.imp[0].r.espera);
      CHECK_EQ((int)d.em(1, 0)->hp, 4000);
      CHECK_EQ((int)d.em(0, 0)->usesLeft[0], 19);
      CHECK(d.proximaAcao(a) && a.ator == DU2_POS(0, 1));       // vem ja, apesar de lento
      CHECK_EQ((int)a.imp[0].r.combo, (int)v.tipo);
      CHECK(a.imp[0].r.damage > 0);
      CHECK_EQ((int)a.imp[0].r.sideFx, (int)FX_PLEDGE);
      CHECK_EQ((int)d.b.arcoIris[0], v.tipo == T_WATER ? 4 : 0);
      CHECK_EQ((int)d.b.marFogo[1], v.tipo == T_FIRE ? 4 : 0);
      CHECK_EQ((int)d.b.pantano[1], v.tipo == T_GRASS ? 4 : 0);
      CHECK(!d.b.arcoIris[1] && !d.b.marFogo[0] && !d.b.pantano[0]);
      while (d.proximaAcao(a)) {}
      // quatro fechos, e so no quarto (no segundo, o fogo) se diz que acabou
      const int dura = v.tipo == T_FIRE ? 2 : 4;
      for (int r = 1; r <= 4; r++) {
        const uint16_t antes = d.em(1, 0)->hp;
        d.limpaEventos();
        d.fechaRonda();
        int fim = 0, mar = 0;
        for (uint8_t i = 0; i < d.nEv; i++) {
          if (d.ev[i].tipo == DE_LADOFIM) {
            fim++;
            CHECK_EQ((int)d.ev[i].arg, v.tipo == T_WATER ? 0 : v.tipo == T_FIRE ? 1 : 2);
          }
          if (d.ev[i].tipo == DE_DANO && d.ev[i].arg == DC_MAR) mar++;
        }
        CHECK_EQ(fim, r == dura ? 1 : 0);
        CHECK_EQ(mar, v.tipo == T_FIRE && r <= 2 ? 2 : 0);
        if (v.tipo == T_FIRE && r == 1) CHECK_EQ((int)(antes - d.em(1, 0)->hp), 500);
      }
      btRngDesliga();
    }
}

// Sozinho, ou com dois iguais, o Voto e um golpe de 80 como outro qualquer.
TEST(dupla_novos, votos_iguais_nao_esperam) {
  for (const char *outro : { "FIREPLEDGE", "SPLASH" }) {
    Dupla d = montaTroca("FIREPLEDGE", "SPLASH");
    poeGolpeT(d, DU2_POS(0, 1), outro);
    d.em(1, 0)->hpMax = d.em(1, 0)->hp = 4000;
    d.em(0, 0)->stage[SG_SPE] = 6;
    comecaT(d, DU2_POS(1, 0));
    DuplaAcao a;
    CHECK(d.proximaAcao(a) && !a.imp[0].r.espera && a.imp[0].r.damage > 0 && !a.imp[0].r.combo);
  }
}

TEST(dupla_novos, o_voto_combinado_bate_o_dobro_e_o_pantano_trava) {
  uint32_t soma[2] = { 0, 0 };
  for (int q = 0; q < 2; q++) {
    btRngSemente(77);
    for (int i = 0; i < 60; i++) {
      // fogo + agua = agua; contra um normal, agua e fogo valem o mesmo
      Dupla d = montaTroca(q ? "FIREPLEDGE" : "SPLASH", "SPLASH");
      poeGolpeT(d, DU2_POS(0, 1), "WATERPLEDGE");
      d.em(1, 0)->hpMax = d.em(1, 0)->hp = 4000;
      d.em(0, 0)->stage[SG_SPE] = 6;
      comecaT(d, DU2_POS(1, 0), DU2_POS(1, 0));
      DuplaAcao a;
      while (d.proximaAcao(a) && a.ator != DU2_POS(0, 1)) {}
      soma[q] += a.imp[0].r.crit ? a.imp[0].r.damage * 2 / 3 : a.imp[0].r.damage;
    }
    btRngDesliga();
  }
  const int p = porCentoT(soma[1], soma[0]);
  CHECK_MSG(p > 188 && p < 212, std::to_string(p) + "%");

  // o tipo e o do PAR, nao o de quem bate: agua + fogo contra um de fogo
  uint8_t ef[3] = { 0, 0, 0 };
  const char *golpes[3][2] = { { "WATERPLEDGE", "FIREPLEDGE" },
                               { "SPLASH", "WATERPLEDGE" }, { "SPLASH", "FIREPLEDGE" } };
  for (int q = 0; q < 3; q++) {
    Dupla t = montaTroca(golpes[q][0], "SPLASH");
    poeGolpeT(t, DU2_POS(0, 1), golpes[q][1]);
    t.em(1, 0)->hpMax = t.em(1, 0)->hp = 4000;
    t.em(1, 0)->typeSet = T_FIRE;
    t.em(0, 0)->stage[SG_SPE] = 6;
    t.em(0, 1)->stage[SG_ACC] = 6;
    comecaT(t, DU2_POS(1, 0), DU2_POS(1, 0));
    DuplaAcao a;
    while (t.proximaAcao(a) && a.ator != DU2_POS(0, 1)) {}
    ef[q] = (uint8_t)a.imp[0].r.effect;
  }
  CHECK(ef[1] != ef[2]);
  CHECK_EQ((int)ef[0], (int)ef[1]);

  Dupla d = montaTroca("SPLASH", "SPLASH");
  d.b.side[1] = *d.em(1, 0);
  const uint32_t v0 = d.b.velocidade(1);
  d.b.pantano[1] = 3;
  CHECK_EQ((int)d.b.velocidade(1), (int)(v0 / 2));
}

TEST(dupla_novos, o_arco_iris_dobra_os_efeitos) {
  int deu[2] = { 0, 0 };
  for (int q = 0; q < 2; q++) {
    btRngSemente(13);
    for (int i = 0; i < 500; i++) {
      Dupla d = montaTroca("BODYSLAM", "SPLASH");       // 30% de paralisar
      d.em(1, 0)->hpMax = d.em(1, 0)->hp = 4000;
      d.em(1, 0)->typeSet = T_WATER;
      d.b.arcoIris[0] = q ? 4 : 0;
      DuplaAcao a;
      CHECK(agePrimeiroT(d, DU2_POS(1, 0), a));
      if (d.em(1, 0)->status == ST_PARALYSIS) deu[q]++;
    }
    btRngDesliga();
  }
  CHECK_MSG(deu[0] > 110 && deu[0] < 190, std::to_string(deu[0]));
  CHECK_MSG(deu[1] > 250 && deu[1] < 350, std::to_string(deu[1]));
}

// Os dois que tiram o seu dado a parte: as presas (o amedrentar) e o Poder Secreto.
TEST(dupla_novos, o_arco_iris_dobra_as_presas_e_o_poder_secreto) {
  for (const char *golpe : { "FIREFANG", "SECRETPOWER" }) {
    const bool presa = !strcmp(golpe, "FIREFANG");
    int deu[2] = { 0, 0 };
    for (int q = 0; q < 2; q++) {
      btRngSemente(29);
      for (int i = 0; i < 1500; i++) {
        Dupla d = montaTroca(golpe, "SPLASH");
        d.em(1, 0)->hpMax = d.em(1, 0)->hp = 4000;
        d.em(0, 0)->stage[SG_SPE] = d.em(0, 0)->stage[SG_ACC] = 6;
        if (!presa) d.b.terrain = TR_GRASS;
        d.b.arcoIris[0] = q ? 4 : 0;
        DuplaAcao a;
        CHECK(agePrimeiroT(d, DU2_POS(1, 0), a));
        if (presa ? d.em(1, 0)->flinched : d.em(1, 0)->status != ST_NONE) deu[q]++;
      }
      btRngDesliga();
    }
    const std::string s = std::string(golpe) + " " + std::to_string(deu[0]) + " " + std::to_string(deu[1]);
    CHECK_MSG(deu[0] > (presa ? 100 : 350), s);
    const int p = porCentoT((uint32_t)deu[1], (uint32_t)deu[0]);
    CHECK_MSG(p > 160 && p < 245, s);
  }
}

TEST(dupla_novos, pulso_cura_e_bola_de_polen_curam_o_parceiro) {
  for (const char *g : { "HEALPULSE", "POLLENPUFF" }) {
    Dupla d = montaTroca(g, "SPLASH");
    d.em(0, 1)->hp = 10;
    DuplaAcao a;
    CHECK(agePrimeiroT(d, DU2_POS(0, 1), a));
    CHECK(!a.imp[0].r.failed && a.imp[0].r.noParceiro && a.imp[0].r.healed);
    CHECK_EQ((int)d.em(0, 1)->hp, 10 + d.em(0, 1)->hpMax / 2);
    CHECK_EQ((int)d.em(0, 0)->hp, (int)d.em(0, 0)->hpMax);
    Dupla e = montaTroca(g, "SPLASH");                  // cheio: falha
    CHECK(agePrimeiroT(e, DU2_POS(0, 1), a) && a.imp[0].r.failed);
    Dupla f = montaTroca("POLLENPUFF", "SPLASH");       // no rival, bate
    CHECK(agePrimeiroT(f, DU2_POS(1, 0), a) && a.imp[0].r.damage > 0);
  }
}

// Espelho Magico devolvia ate a Danca de Espadas de quem a usava em si mesmo,
// e o Corpo de Ouro fazia-a falhar. Os dois so olham para golpes apontados a eles.
TEST(dupla_novos, espelho_magico_e_corpo_de_ouro_so_no_que_lhes_apontam) {
  struct { const char *hab, *golpe; int meu, dele; bool falha; uint8_t s; } T[] = {
    { "Magic Bounce", "SWORDSDANCE", 2, 0, false, SG_ATK },
    { "Magic Bounce", "LEER", -1, 0, true, SG_DEF },      // (quem o lancou falhou)
    { "Good as Gold", "SWORDSDANCE", 2, 0, false, SG_ATK },
    { "Good as Gold", "LEER", 0, 0, true, SG_DEF },
  };
  for (auto &t : T)
    {
      Combatant x = bicho(143, 50, t.golpe), y = bicho(19, 50, "SPLASH");
      x.stage[SG_ACC] = 6;
      y.ability = habDe(t.hab);
      Battle b;
      b.side[0] = x;
      b.side[1] = y;
      const HitResult r = b.useMove(0, 0);
      CHECK_MSG(b.side[0].stage[t.s] == t.meu && b.side[1].stage[t.s] == t.dele && r.failed == t.falha,
                std::string(t.hab) + " / " + t.golpe);
    }
  CHECK(moveHas(mvd("WHIRLWIND"), MV_MAGIC) && moveHas(mvd("ROAR"), MV_MAGIC));
  CHECK(!moveHas(mvd("SWORDSDANCE"), MV_MAGIC) && !moveHas(mvd("TACKLE"), MV_MAGIC));
}

// A IA: os de ajuda vao no parceiro, e sem parceiro nao se escolhem.
TEST(dupla_novos, a_ia_aponta_a_ajuda_ao_parceiro) {
  Dupla d = montaTroca("SPLASH", "DECORATE");
  d.escolheIA(1, 0);
  CHECK_EQ((int)d.alvo[1][0], (int)DU2_POS(1, 1));
  CHECK(Dupla::ajudaParceiro(mvd("AFTERYOU")) && Dupla::ajudaParceiro(mvd("INSTRUCT")));
  CHECK(!Dupla::ajudaParceiro(mvd("TACKLE")) && !Dupla::ajudaParceiro(mvd("QUASH")));
}

// Duas mil rondas em que todos trazem os golpes que mexem na fila.
TEST(dupla_novos, quinhentos_combates_com_os_golpes_da_fila) {
  static const char *G[] = { "AFTERYOU", "QUASH", "INSTRUCT", "ALLYSWITCH", "FIREPLEDGE", "WATERPLEDGE",
                             "GRASSPLEDGE", "SHELLTRAP", "UTURN", "ROAR", "TACKLE", "EARTHQUAKE", "PURSUIT" };
  const int nG = sizeof(G) / sizeof(G[0]);
  btRngSemente(92);
  for (int c = 0; c < 500; c++) {
    Combatant t[2][4];
    for (uint8_t l = 0; l < 2; l++)
      for (uint8_t i = 0; i < 4; i++) {
        t[l][i] = bicho((int16_t)(1 + btRand(DEX_COUNT)), 50, G[btRand(nG)]);
        t[l][i].moves[1] = mvd(G[btRand(nG)]);
        t[l][i].usesLeft[1] = 20;
        t[l][i].nMoves = 2;
      }
    Dupla d;
    d.start(t[0], 4, t[1], 4);
    d.b.isTrainer = true;
    for (int r = 0; r < 60 && !d.over; r++) {
      for (uint8_t q = 0; q < 4; q++)
        if (d.vivo(DU2_LADO(q), DU2_PPOS(q)))
          d.escolhe(DU2_LADO(q), DU2_PPOS(q), (uint8_t)btRand(2), (uint8_t)btRand(4));
      d.iniciaRonda();
      DuplaAcao a;
      int n = 0;
      while (n < 40 && d.proximaAcao(a)) {
        n++;
        CHECK(a.ator < 4 && a.n <= DU2_IMPACTOS);
        for (uint8_t l = 0; l < 2; l++)
          for (uint8_t p = 0; p < 2; p++)
            if (d.pedeRelevo(l, p))
              for (uint8_t i = 0; i < 4; i++) if (d.relevo(l, p, i)) break;
        CHECK(d.nFila <= 4 && d.prox <= d.nFila);
        for (uint8_t l = 0; l < 2; l++)
          CHECK(d.campo[l][0] < 0 || d.campo[l][0] != d.campo[l][1]);
      }
      CHECK_MSG(n < 40, "a fila nao acaba");
      d.fechaRonda();
      for (uint8_t l = 0; l < 2 && !d.over; l++)
        for (uint8_t p = 0; p < 2; p++)
          if (d.precisaSubstituto(l, p)) CHECK(d.substituiProximo(l, p));
    }
  }
  btRngDesliga();
}

// A ILUSAO na dupla: a cara do ultimo do time de pe, com a ordem que as
// trocas mexem (pbLastInTeam); cai com o primeiro golpe que tira vida.
TEST(dupla_novos, a_ilusao_imita_o_ultimo_de_pe) {
  auto monta = [](uint8_t onde) {
    Combatant t0[4] = { bicho(143, 50, "SPLASH"), bicho(25, 50, "SPLASH"),
                        bicho(1, 50, "SPLASH"), bicho(4, 50, "SPLASH") };
    t0[onde] = bicho(571, 50, "SPLASH");
    t0[onde].ability = habDe("Illusion");
    Combatant t1[2] = { bicho(19, 50, "TACKLE"), bicho(16, 50, "SPLASH") };
    Dupla d;
    d.start(t0, 4, t1, 2);
    return d;
  };
  for (uint8_t p = 0; p < 2; p++) {
    Dupla d = monta(p);
    CHECK(d.em(0, p)->illusion && d.em(0, p)->pareceDex() == 4);
    d.em(1, 0)->stage[SG_ACC] = 6;
    for (uint8_t q = 0; q < 4; q++)
      d.escolhe(DU2_LADO(q), DU2_PPOS(q), 0, q == 2 ? DU2_POS(0, p) : DU2_NINGUEM);
    DuplaAcao ac[4];
    rodaRonda(d, ac, 4);
    CHECK(d.em(0, p)->hp < d.em(0, p)->hpMax);
    CHECK(!d.em(0, p)->illusion && d.em(0, p)->pareceDex() == 571);
  }
  // o ultimo, a entrar por troca: passa a frente, e imita quem saiu
  Dupla d = monta(3);
  CHECK(d.escolheTroca(0, 0, 3));
  d.escolhe(0, 1, 0, DU2_NINGUEM);
  d.escolhe(1, 0, 0, DU2_POS(0, 1));
  d.escolhe(1, 1, 0, DU2_NINGUEM);
  DuplaAcao ac[8];
  rodaRonda(d, ac, 8);
  CHECK(d.em(0, 0)->dex == 571 && d.em(0, 0)->pareceDex() == 143);
  // os caidos nao se imitam
  Dupla e = monta(3);
  e.time[0][0].hp = 0;
  CHECK(e.substitui(0, 0, 3));
  CHECK_EQ((int)e.em(0, 0)->pareceDex(), 1);
  // dois selvagens sao um time: o da esquerda imita o da direita, e so ele
  Combatant t0[2] = { bicho(143, 50, "SPLASH"), bicho(25, 50, "SPLASH") };
  for (uint8_t p = 0; p < 2; p++) {
    Combatant t1[2] = { bicho(16, 50, "SPLASH"), bicho(16, 50, "SPLASH") };
    t1[p] = bicho(571, 50, "SPLASH");
    t1[p].ability = habDe("Illusion");
    Dupla f;
    f.start(t0, 2, t1, 2);
    CHECK_EQ((int)f.em(1, p)->pareceDex(), p ? 571 : 16);
  }
}

// ================================================ ENTRE PLACAS (leva 94)
//
// Duas placas, o mesmo combate. Aqui so o motor: as jogadas vem de um guiao
// que le SO o que as duas veem, e a "placa" com ruido faz pelo meio tudo o que
// a tela faz enquanto eu penso (posso sair? posso megaevoluir? marca e
// desmarca) e gasta random(). Nada disso pode mudar a impressao digital.
namespace {

struct ResumoVsD {
  std::vector<uint32_t> h;
  int rondas = 0, relevos = 0, repoe = 0, trocas = 0, megas = 0;
  uint8_t venceu = 0xFE;
};

void timeVsD(Combatant t[DU2_TIME], uint32_t s, int16_t primeiro) {
  static const char *const GS[] = { "UTURN", "EARTHQUAKE", "THUNDERBOLT", "SURF", "ROAR", "PROTECT",
                                    "ICEBEAM", "SHADOWBALL", "FAKEOUT", "TAILWIND", "HELPINGHAND",
                                    "FOLLOWME", "BATONPASS", "MEANLOOK", "SECRETPOWER", "TOXIC",
                                    "RAINDANCE", "SUNNYDAY", "ALLYSWITCH", "OUTRAGE", "CONFUSERAY",
                                    "ROCKSLIDE", "DRAGONTAIL", "SOLARBEAM" };
  static const int16_t ES[] = { 6, 9, 3, 25, 94, 65, 130, 149, 143, 59, 131, 248, 282, 212, 130, 115 };
  const int ng = (int)(sizeof(GS) / sizeof(GS[0]));
  for (uint8_t i = 0; i < DU2_TIME; i++) {
    s = s * 1103515245u + 12345u;
    t[i] = Combatant();
    t[i].init(i ? ES[(s >> 16) % 16] : primeiro, 50);
    for (uint8_t k = 0; k < BT_MOVES; k++) {
      s = s * 1103515245u + 12345u;
      uint16_t mv = 0;
      const char *quer = GS[(s >> 16) % ng];
      for (uint16_t m = 1; m < MOVE_COUNT && !mv; m++)
        if (!strcmp(MOVE_TBL[m].name, quer)) mv = m;
      CHECK_MSG(mv, std::string("golpe com nome errado: ") + quer);
      t[i].moves[k] = mv;
      t[i].usesLeft[k] = movePP(mv);
    }
    t[i].nMoves = BT_MOVES;
    const uint16_t *a = ABIL_OF[t[i].dex];
    t[i].ability = a[0] ? a[0] : a[1];
    s = s * 1103515245u + 12345u;
    t[i].item = (uint8_t)(1 + (s >> 16) % (ITEM_COUNT - 1));
  }
}

// O que a tela pergunta enquanto o dono pensa.
void ruidoDeTelaD(Dupla &d, uint8_t lado) {
  random(1000);
  for (uint8_t p = 0; p < 2; p++) {
    d.podeSair(lado, p);
    d.podeMega(lado, p);
    if (d.marcaMega(lado, p)) d.marcaMega(lado, p);
    for (uint8_t i = 0; i < d.n[lado]; i++) d.escolheTroca(lado, p, i);
    d.escolhe(lado, p, 3, DU2_POS(lado ^ 1, 1));
    d.redireciona(DU2_POS(lado, p), d.em(lado, p) ? d.em(lado, p)->moves[0] : 1, DU2_POS(lado ^ 1, 0));
  }
  random(77);
}

void combateVsD(uint32_t semente, int8_t placa, bool assenta, ResumoVsD &r) {
  static Dupla d;
  Combatant a[DU2_TIME], b[DU2_TIME];
  timeVsD(a, semente * 3 + 1, 6);
  timeVsD(b, semente * 7 + 5, 130);
  // alguem tem de poder megaevoluir: a pedra que serve ao Charizard
  static int pedra = -1;
  for (int i = 1; i < (int)ITEM_COUNT && pedra < 0; i++) {
    if (ITEM_TBL[i].fx != IT_MEGA) continue;
    a[0].item = (uint8_t)i;
    Battle x;
    x.start(a[0], b[0]);
    if (x.canMega(0) >= 0) pedra = i;
  }
  CHECK_MSG(pedra > 0, "nenhuma pedra serve ao Charizard");
  a[0].item = (uint8_t)pedra;
  btRngSemente(semente);
  d.start(a, 4, b, 4);
  d.empata = true;
  d.b.isTrainer = d.b.strictOrders = true;
  r = ResumoVsD();
  uint32_t g = semente ^ 0xA5A5u;
  auto dado = [&](uint32_t n) { g = g * 1103515245u + 12345u; return (g >> 16) % n; };
  auto ponto = [&]() {
    if (placa >= 0 && placa < 2) ruidoDeTelaD(d, (uint8_t)placa);
    if (assenta) d.assenta();
    r.h.push_back(d.hash());
  };
  while (!d.over && r.rondas < 150) {
    ponto();
    struct Q { uint8_t tipo, arg, alvo; bool mega; } q[2][2];
    for (uint8_t l = 0; l < 2; l++)
      for (uint8_t p = 0; p < 2; p++) {
        const uint32_t x = dado(10);
        q[l][p] = { (uint8_t)(x < 2 ? 1 : 0), (uint8_t)dado(4), (uint8_t)DU2_POS(l ^ 1, dado(2)), dado(2) == 0 };
      }
    // (a tela da placa volta a mexer entre a minha escolha e a chegada da outra)
    if (placa >= 0 && placa < 2) ruidoDeTelaD(d, (uint8_t)placa);
    d.limpaEscolhas();
    for (uint8_t l = 0; l < 2; l++)
      for (uint8_t p = 0; p < 2; p++) {
        if (!d.vivo(l, p)) continue;
        if (q[l][p].tipo == 1 && d.escolheTroca(l, p, q[l][p].arg)) { r.trocas++; continue; }
        d.escolhe(l, p, q[l][p].arg, q[l][p].alvo);
        if (q[l][p].mega && d.marcaMega(l, p)) r.megas++;
      }
    if (assenta) d.assenta();
    d.iniciaRonda();
    DuplaAcao ac;
    while (d.proximaAcao(ac)) {
      d.limpaEventos();
      if (d.relevoEmCurso()) continue;
      for (uint8_t l = 0; l < 2; l++)
        for (uint8_t p = 0; p < 2; p++) {
          if (!d.pedeRelevo(l, p)) continue;
          if (assenta) d.assenta();
          r.h.push_back(d.hash());
          r.relevos++;
          for (uint8_t i = 0; i < d.n[l]; i++) if (d.relevo(l, p, i)) break;
          l = 2;
          break;
        }
    }
    d.fechaRonda();
    d.limpaEventos();
    r.rondas++;
    for (int volta = 0; volta < 6 && !d.over; volta++) {
      bool pede = false;
      for (uint8_t l = 0; l < 2; l++)
        for (uint8_t p = 0; p < 2; p++) pede = pede || d.precisaSubstituto(l, p);
      if (!pede) break;
      ponto();
      r.repoe++;
      if (assenta) d.assenta();
      for (uint8_t l = 0; l < 2; l++)
        for (uint8_t p = 0; p < 2; p++)
          if (d.precisaSubstituto(l, p)) d.substituiProximo(l, p);
      d.limpaEventos();
    }
  }
  if (assenta) d.assenta();
  r.h.push_back(d.hash());
  r.venceu = d.over ? d.winner : 0xFE;
  btRngDesliga();
}

}  // namespace

TEST(dupla_vs, o_combate_e_o_mesmo_nas_duas_placas_faca_a_tela_o_que_fizer) {
  int divergiu = 0, acabaram = 0, rondas = 0, relevos = 0, repoe = 0, trocas = 0, megas = 0;
  static ResumoVsD r0, r1, r2;
  for (uint32_t s = 1; s <= 250; s++) {
    randomSeed(s);
    combateVsD(s, -1, true, r0);       // ninguem mexe
    randomSeed(s * 31 + 7);
    combateVsD(s, 0, true, r1);        // a placa do anfitriao
    randomSeed(s * 91 + 3);
    combateVsD(s, 1, true, r2);        // a da convidada
    if (r0.h != r1.h || r0.h != r2.h || r0.venceu != r2.venceu) divergiu++;
    acabaram += r0.venceu != 0xFE;
    rondas += r0.rondas;
    relevos += r0.relevos;
    repoe += r0.repoe;
    trocas += r0.trocas;
    megas += r0.megas;
  }
  printf("    [dupla vs] 250 combates, %d acabaram, %d rondas, %d relevos a meio, %d repoe, %d trocas, %d megas, %d divergiram\n",
         acabaram, rondas, relevos, repoe, trocas, megas, divergiu);
  CHECK_EQ(divergiu, 0);
  CHECK_MSG(acabaram > 200, "quase nenhum combate acabou");
  CHECK_MSG(relevos > 20 && repoe > 200 && trocas > 100, "o guiao quase nao passou pelos pontos");
  CHECK_MSG(megas > 20, "quase nenhuma mega");
}

// PREMISSA do teste de cima: sem assenta(), as perguntas da tela entram no
// combate. Se um dia isto der 0, assenta() deixou de ser precisa, ou o ruido
// deixou de fazer o que a tela faz.
TEST(dupla_vs, sem_assentar_a_tela_de_uma_placa_muda_o_hash) {
  int divergiu = 0;
  static ResumoVsD r1, r2;
  for (uint32_t s = 1; s <= 40; s++) {
    combateVsD(s, 0, false, r1);
    combateVsD(s, 1, false, r2);
    divergiu += r1.h != r2.h;
  }
  printf("    [dupla vs] sem assentar divergem %d de 40\n", divergiu);
  CHECK_MSG(divergiu > 0, "o ruido da tela nao chega a lado nenhum: o teste de cima nao prova nada");
}

TEST(dupla_vs, os_dois_lados_no_chao_juntos_e_empate_so_entre_placas) {
  for (int vs = 0; vs < 2; vs++) {
    Combatant a[2], b[2];
    for (int i = 0; i < 2; i++) {
      a[i].init(76, 50);
      b[i].init(129, 50);
    }
    Dupla d;
    d.start(a, 2, b, 2);
    d.empata = vs != 0;
    for (int i = 0; i < 2; i++) d.time[0][i].hp = d.time[1][i].hp = 0;
    for (uint8_t l = 0; l < 2; l++)
      for (uint8_t p = 0; p < 2; p++) d.escolhe(l, p, 0, DU2_POS(l ^ 1, p));
    d.iniciaRonda();
    d.fechaRonda();
    CHECK(d.over);
    CHECK_EQ((int)d.winner, vs ? 0xFF : (int)BT_FOE);
  }
}

// PALIZA em dupla: um impacto por cada um do time que esta bem, como no 1x1.
TEST(dupla_vs, a_paliza_conta_o_time_inteiro) {
  uint16_t mv = 0;
  for (uint16_t m = 1; m < MOVE_COUNT && !mv; m++) if (!strcmp(MOVE_TBL[m].name, "BEATUP")) mv = m;
  CHECK(mv);
  Combatant a[4], b[2];
  for (int i = 0; i < 4; i++) a[i].init(68, 50);
  for (int i = 0; i < 2; i++) b[i].init(143, 50);
  a[0].moves[0] = mv;
  a[0].usesLeft[0] = 10;
  a[0].nMoves = 1;
  a[2].status = ST_BURN;            // este nao conta
  Dupla d;
  d.start(a, 4, b, 2);
  int hits = 0;
  for (int r = 0; r < 20 && !hits && !d.over; r++) {       // (a precisao e 100, mas o dado e o dado)
    d.escolhe(0, 0, 0, DU2_POS(1, 0));
    d.iniciaRonda();
    DuplaAcao ac;
    while (d.proximaAcao(ac))
      if (ac.ator == DU2_POS(0, 0) && ac.n && !ac.imp[0].r.missed) hits = ac.imp[0].r.hits;
    d.fechaRonda();
  }
  CHECK_EQ(hits, 3);
}
