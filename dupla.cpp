// BATALHA EM DUPLA (leva 92). Ver dupla.h para o desenho.
#include "dupla.h"
#include "items.h"
#include "moves.h"
#include "abilities.h"
#include <string.h>
#include <new>

// ------------------------------------------------------------ posicoes

Combatant *Dupla::em(uint8_t lado, uint8_t pos) {
  if (lado > 1 || pos > 1 || campo[lado][pos] < 0) return nullptr;
  return &time[lado][campo[lado][pos]];
}
const Combatant *Dupla::em(uint8_t lado, uint8_t pos) const {
  if (lado > 1 || pos > 1 || campo[lado][pos] < 0) return nullptr;
  return &time[lado][campo[lado][pos]];
}
bool Dupla::vivo(uint8_t lado, uint8_t pos) const {
  const Combatant *c = em(lado, pos);
  return c && c->valid() && !c->fainted();
}
uint8_t Dupla::dePe(uint8_t lado) const {
  uint8_t k = 0;
  for (uint8_t i = 0; i < n[lado]; i++)
    if (time[lado][i].valid() && !time[lado][i].fainted()) k++;
  return k;
}

// O motor so tem side[0] e side[1]: carregar e por o bicho da posicao no
// lugar do seu lado; guardar e devolve-lo, com tudo o que o golpe mexeu.
// Entre uma acao e outra o side[] do motor e rascunho: a verdade e o time.
void Dupla::carrega(uint8_t lado, uint8_t pos) {
  if (Combatant *c = em(lado, pos)) b.side[lado] = *c;
}
void Dupla::guarda(uint8_t lado, uint8_t pos) {
  if (Combatant *c = em(lado, pos)) *c = b.side[lado];
}

// A posicao viva do OUTRO lado, a `preferido` primeiro.
uint8_t Dupla::rivalVivo(uint8_t lado, uint8_t preferido) const {
  uint8_t o = (uint8_t)(lado ^ 1);
  if (preferido <= 1 && vivo(o, preferido)) return preferido;
  for (uint8_t p = 0; p < 2; p++) if (vivo(o, p)) return p;
  return DU2_NINGUEM;
}

void Dupla::confereFim() {
  if (over) return;
  bool sem0 = dePe(0) == 0, sem1 = dePe(1) == 0;
  if (!sem0 && !sem1) return;
  over = true;
  // Os dois caindo juntos (Explosao no ultimo de cada): ganha o rival, como
  // no 1x1 quando o jogador fica sem ninguem.
  winner = empata && sem0 && sem1 ? (uint8_t)0xFF : sem0 ? BT_FOE : BT_PLAYER;
}

// ------------------------------------------------------------ entre placas

void Dupla::assenta() {
  for (uint8_t l = 0; l < 2; l++) {
    uint8_t p = vivo(l, 0) ? 0 : vivo(l, 1) ? 1 : em(l, 0) ? 0 : 1;
    if (const Combatant *c = em(l, p)) b.side[l] = *c;
    else b.side[l] = time[l][0];
  }
}

void Dupla::limpaEscolhas() {
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      slot[l][p] = 0;
      alvo[l][p] = DU2_NINGUEM;
      escolheu[l][p] = mega[l][p] = false;
      troca[l][p] = -1;
      item[l][p] = itemEm[l][p] = 0;
    }
}

static void hMixD(uint32_t &h, uint32_t v) {
  for (uint8_t i = 0; i < 4; i++) { h ^= (v >> (8 * i)) & 0xFF; h *= 16777619u; }
}

// O que as duas placas tem de ver igual: o campo e o dado (btHash, depois de
// assenta()), o time INTEIRO dos dois lados, quem esta onde, e o que falta da
// ronda. As escolhas NAO entram: a minha ainda nao chegou a outra.
uint32_t Dupla::hash() const {
  uint32_t h = btHash(b);
  for (uint8_t l = 0; l < 2; l++) {
    hMixD(h, (uint32_t)n[l] | ((uint32_t)(uint8_t)campo[l][0] << 8) |
                 ((uint32_t)(uint8_t)campo[l][1] << 16));
    for (uint8_t i = 0; i < n[l]; i++) {
      const Combatant &c = time[l][i];
      hMixD(h, (uint32_t)c.hp | ((uint32_t)c.hpMax << 16));
      hMixD(h, (uint32_t)c.status | ((uint32_t)c.statusTurns << 8) |
                   ((uint32_t)c.item << 16) | ((uint32_t)c.megaIdx << 24));
      hMixD(h, (uint32_t)(uint16_t)c.asDex | ((uint32_t)c.ability << 16));
      for (uint8_t k = 0; k < BT_MOVES; k++)
        hMixD(h, (uint32_t)c.moves[k] | ((uint32_t)c.usesLeft[k] << 16));
      for (uint8_t k = 0; k < SG_COUNT; k++) hMixD(h, (uint8_t)c.stage[k]);
      hMixD(h, (uint32_t)c.confuseTurns | ((uint32_t)c.bindTurns << 8) |
                   ((uint32_t)c.lockTurns << 16) | ((uint32_t)c.perish << 24));
      hMixD(h, (uint32_t)c.chargingMove | ((uint32_t)c.hiding << 16) |
                   ((uint32_t)c.leechSeed << 24));
      hMixD(h, ordem[l][i]);
    }
    for (uint8_t p = 0; p < 2; p++)
      hMixD(h, (uint32_t)movido[l][p] | ((uint32_t)pede[l][p] << 1) |
                   ((uint32_t)relevoDe[l][p] << 2) | ((uint32_t)ataPor[l][p] << 8) |
                   ((uint32_t)olhoPor[l][p] << 16));
  }
  hMixD(h, (uint32_t)nFila | ((uint32_t)prox << 8) | ((uint32_t)over << 16) |
               ((uint32_t)winner << 24));
  for (uint8_t i = prox; i < nFila; i++) hMixD(h, fila[i]);
  return h;
}

// ------------------------------------------------------------ comeco

void Dupla::start(const Combatant *t0, uint8_t n0, const Combatant *t1, uint8_t n1) {
  // No sitio, e nao `*this = Dupla()`: a copia temporaria sao mais de 5 KB
  // na pilha, e a da placa tem 8.
  new (this) Dupla();
  const Combatant *t[2] = { t0, t1 };
  uint8_t nn[2] = { n0, n1 };
  for (uint8_t l = 0; l < 2; l++) {
    n[l] = nn[l] > DU2_TIME ? DU2_TIME : nn[l];
    for (uint8_t i = 0; i < n[l]; i++) time[l][i] = fresco[l][i] = t[l][i];
    // Os dois primeiros DE PE, na ordem do time.
    uint8_t k = 0;
    for (uint8_t i = 0; i < n[l] && k < 2; i++)
      if (time[l][i].valid() && !time[l][i].fainted()) campo[l][k++] = (int8_t)i;
  }
  if (campo[0][0] < 0 || campo[1][0] < 0) {
    over = true;
    winner = campo[0][0] < 0 ? BT_FOE : BT_PLAYER;
    return;
  }
  // Os da esquerda entram com o start de sempre (ele zera o campo e dispara
  // as habilidades de entrada); os da direita entram como relevo.
  for (uint8_t l = 0; l < 2; l++) poeIlusao(l, (uint8_t)campo[l][0]);
  b.start(time[0][campo[0][0]], time[1][campo[1][0]]);
  // Com banco dos dois lados: cair nao acaba o combate do motor. Quem
  // decide o fim e confereFim(), que conta o time inteiro.
  b.playerReserves = true;
  b.foeReserves = true;
  b.emDupla = true;
  guarda(0, 0);
  guarda(1, 0);
  anotaEntrada(0, 0, 0);
  // As duas posicoes da direita ficam VAZIAS antes de alguem entrar: o
  // sendOut zera o volatil de quem entra, e uma Intimidacion aplicada a
  // quem ainda nao pos o pe na pista perdia-se ali.
  int8_t dir[2] = { campo[0][1], campo[1][1] };
  campo[0][1] = campo[1][1] = -1;
  for (uint8_t l = 0; l < 2; l++)
    if (dir[l] >= 0) entra(l, 1, (uint8_t)dir[l]);
  // E cada um deve a sua Intimidacion aos rivais que entraram DEPOIS dele:
  // os da esquerda ao rival da direita, e o meu da direita ao rival da
  // direita (que entrou por ultimo).
  for (uint8_t l = 0; l < 2; l++) entradaNoOutro(l, 0, 0);
  entradaNoOutro(0, 1, 0);
}

// A habilidade de entrada que vai contra o rival (Intimidacion,
// Iluminacion) repete-se no rival que o sendOut nao viu. `jaFoi` = a
// posicao rival que ja a levou.
void Dupla::anota(uint8_t tipo, uint8_t quem, uint16_t arg) {
  if (nEv >= DU2_EVENTOS) return;
  // A Intimidacion nos dois rivais diz-se UMA vez.
  if (tipo == DE_ABIL)
    for (uint8_t i = 0; i < nEv; i++)
      if (ev[i].tipo == tipo && ev[i].quem == quem && ev[i].arg == arg) return;
  DuplaEvento &e = ev[nEv++];
  e.tipo = tipo;
  e.quem = quem;
  e.arg = arg;
  for (uint8_t q = 0; q < 4; q++) {
    const Combatant *c = em(DU2_LADO(q), DU2_PPOS(q));
    e.hp[q] = c ? c->hp : 0;
  }
}
// As habilidades que o motor acabou de disparar a entrada, e apaga-as. A
// Impostor nao: a tela ja conta a transformacao.
void Dupla::anotaEntrada(uint8_t lado, uint8_t pos, uint8_t op) {
  for (uint8_t i = 0; i < 2; i++) {
    const uint8_t l = i ? (uint8_t)(lado ^ 1) : lado, p = i ? op : pos;
    const uint16_t h = b.startAbil[l];
    b.startAbil[l] = 0;
    if (h && p <= 1 && abilAt(h).fx != AB_IMPOSTER) anota(DE_ABIL, DU2_POS(l, p), h);
  }
}

void Dupla::entradaNoOutro(uint8_t lado, uint8_t pos, uint8_t jaFoi) {
  uint8_t o = (uint8_t)(lado ^ 1);
  uint8_t outro = (uint8_t)(jaFoi ^ 1);
  if (!vivo(lado, pos) || !vivo(o, outro)) return;
  carrega(lado, pos);
  carrega(o, outro);
  b.startAbil[0] = b.startAbil[1] = 0;
  b.entradaContraOutro(lado);
  guarda(lado, pos);
  guarda(o, outro);
  anotaEntrada(lado, pos, outro);
}

// Pe na pista: o relevo de sempre (zera o volatil, trampas, habilidade de
// entrada contra o rival da frente) e devolve tudo ao time.
void Dupla::entra(uint8_t lado, uint8_t pos, uint8_t idx) {
  uint8_t o = (uint8_t)(lado ^ 1);
  uint8_t op = rivalVivo(lado, pos);
  if (op != DU2_NINGUEM) carrega(o, op);
  const int8_t sai = campo[lado][pos];
  if (sai >= 0) {
    carrega(lado, pos);   // o que sai: o sendOut guarda-lhe a Premonicion
    if (!b.side[lado].fainted()) {
      // Sai de pe: Regenerator, De Cero a Heroe... e volta ao banco limpo.
      b.regenOnSwitch(lado);
      time[lado][sai] = descansado(lado, (uint8_t)sai, b.side[lado]);
      fresco[lado][sai] = time[lado][sai];   // os PP ja gastos nao voltam
    }
  }
  // O sendOut solta o rival da frente, que no 1x1 so podia estar preso por
  // quem sai. Aqui pode ter sido o parceiro: repoe-se, e revisaAmarras()
  // solta quem deve.
  const uint8_t ata = b.side[o].bindTurns;
  const bool olho = b.side[o].trapped2;
  if (sai >= 0 && sai != (int8_t)idx) {
    const uint8_t t = ordem[lado][sai];
    ordem[lado][sai] = ordem[lado][idx];
    ordem[lado][idx] = t;
  }
  poeIlusao(lado, idx);
  b.startAbil[0] = b.startAbil[1] = 0;
  b.sendOut(lado, time[lado][idx], false);
  b.side[o].bindTurns = ata;
  b.side[o].trapped2 = olho;
  campo[lado][pos] = (int8_t)idx;
  ataPor[lado][pos] = olhoPor[lado][pos] = DU2_NINGUEM;
  ultAlvo[lado][pos] = DU2_NINGUEM;
  voto[lado][pos] = 0;
  guarda(lado, pos);
  if (op != DU2_NINGUEM) guarda(o, op);
  anotaEntrada(lado, pos, op);
  revisaAmarras();
  if (op != DU2_NINGUEM) entradaNoOutro(lado, pos, op);
}

// ILUSION: a cara do ultimo do time que ainda esta de pe, se nao e ele mesmo
// (pbLastInTeam). Vale para selvagens: os dois formam um time.
void Dupla::poeIlusao(uint8_t lado, uint8_t idx) {
  Combatant &c = time[lado][idx];
  c.ilusDex = 0;
  c.ilusForm = 0;
  c.ilusShiny = false;
  int8_t u = -1;
  for (uint8_t i = 0; i < n[lado]; i++)
    if (time[lado][i].valid() && !time[lado][i].fainted() &&
        (u < 0 || ordem[lado][i] > ordem[lado][u])) u = (int8_t)i;
  if (u < 0 || u == (int8_t)idx) return;
  c.ilusDex = time[lado][u].dex;
  c.ilusForm = time[lado][u].form;
  c.ilusShiny = time[lado][u].shiny;
}

// O que sobrevive a uma saida, e SO isso (ver pvpGuarda em pvp.cpp): PS,
// estado, os PP dos golpes SEUS, o objeto e as marcas que sao do bicho. As
// subidas, as Drenadoras, uma Transformacao ou um Remojo ficam na pista.
Combatant Dupla::descansado(uint8_t lado, uint8_t idx, const Combatant &c) const {
  Combatant x = fresco[lado][idx];
  for (uint8_t i = 0; i < x.nMoves && i < BT_MOVES; i++) {
    const uint8_t j = i;
    // Transformado, os PP que gastou eram dos golpes copiados.
    if (!c.transformed && j < c.nMoves && c.moves[j] == x.moves[i]) x.usesLeft[i] = c.usesLeft[j];
  }
  if (c.isMega()) x.megaEvolve(c.megaIdx);
  x.hp = c.hp > x.hpMax ? x.hpMax : c.hp;
  x.status = c.status;
  x.statusTurns = c.status == ST_BADPOISON ? 0 : c.statusTurns;
  x.item = c.item;
  x.itemComido = c.itemComido;
  x.ateBerry = c.ateBerry;
  x.lastBerry = c.lastBerry;
  x.hero = c.hero;
  x.entryDone = c.entryDone;
  return x;
}

// ------------------------------------------------------------ as amarras

bool Dupla::emPista(uint8_t quem) const {
  const uint8_t l = quem >> 3, i = quem & 7;
  for (uint8_t p = 0; p < 2; p++)
    if (l < 2 && campo[l][p] == (int8_t)i && vivo(l, p)) return true;
  return false;
}

// Quem atava saiu ou caiu: solta (pbInitEffects do Anil, que corre nos dois
// casos). Arraigo nao tem dono e nao se solta.
void Dupla::revisaAmarras() {
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      Combatant *c = em(l, p);
      if (ataPor[l][p] != DU2_NINGUEM && (!c || !c->bindTurns || !emPista(ataPor[l][p]))) {
        if (c) c->bindTurns = 0;
        ataPor[l][p] = DU2_NINGUEM;
      }
      if (olhoPor[l][p] != DU2_NINGUEM && (!c || !c->trapped2 || !emPista(olhoPor[l][p]))) {
        if (c) c->trapped2 = false;
        olhoPor[l][p] = DU2_NINGUEM;
      }
    }
}

// ------------------------------------------------------------ o alvo de verdade

static uint16_t abilPorNome(const char *nome) {
  for (uint16_t i = 1; i < ABIL_COUNT; i++)
    if (!strcmp(abilAt(i).name, nome)) return i;
  return 0;
}

uint8_t Dupla::redireciona(uint8_t ator, uint16_t mv, uint8_t t) {
  uint8_t l = DU2_LADO(ator), p = DU2_PPOS(ator);
  const Combatant *att = em(l, p);
  if (!att || mv >= MOVE_COUNT || t == DU2_NINGUEM) return t;
  // O proprio Senuelo nao se redireciona (cannotRedirect?).
  if (MOVE_TBL[mv].fx == FX_FOLLOW_ME) return t;
  // HELIOCOLA e ACERO TEMPLADO, e o Disparo Certero (cannotRedirect?): nada
  // lhes desvia o golpe, nem o Senuelo nem o Pararrayos.
  if (att->abil() == AB_NO_REDIRECT || !strcmp(MOVE_TBL[mv].name, "SNIPESHOT")) return t;
  // SENUELO / POLVO IRA: so de um RIVAL de quem pega, e ganha o primeiro
  // que o usou. Ao Polvo Ira nao o segue quem nao respira po: planta e
  // Funda (affectedByPowder?).
  const bool semPo = att->type1() == T_GRASS || att->type2() == T_GRASS ||
                     att->abil() == AB_OVERCOAT;
  uint8_t melhor = DU2_NINGUEM, forca = 100;
  for (uint8_t q = 0; q < 2; q++) {
    const Combatant *c = em(l ^ 1, q);
    if (!c || !vivo(l ^ 1, q) || !c->senuelo || c->senuelo >= forca) continue;
    if (c->polvoIra && semPo) continue;
    melhor = DU2_POS(l ^ 1, q);
    forca = c->senuelo;
  }
  if (melhor != DU2_NINGUEM) return melhor;

  // PARARRAYOS e COLECTOR: puxam o golpe do seu tipo, venha de quem vier
  // (do parceiro tambem). Sao as duas so: Absorbe Elec nao puxa nada.
  static uint16_t idRaio = 0xFFFF, idAgua = 0xFFFF;
  if (idRaio == 0xFFFF) {
    idRaio = abilPorNome("Lightning Rod");
    idAgua = abilPorNome("Storm Drain");
  }
  carrega(l, p);
  { uint8_t q = rivalVivo(l, DU2_LADO(t) == l ? p : DU2_PPOS(t));
    if (q != DU2_NINGUEM) carrega(l ^ 1, q); }
  uint8_t tipo = b.tipoDoGolpe(l, mv);
  uint16_t quer = tipo == T_ELEC ? idRaio : tipo == T_WATER ? idAgua : 0;
  if (!quer) return t;
  const Combatant *alvo = em(DU2_LADO(t), DU2_PPOS(t));
  if (alvo && !alvo->abilOff && alvo->ability == quer) return t;
  // Na ordem da ronda (pbPriority), e depois quem nao esta na fila.
  for (uint8_t volta = 0; volta < 2; volta++)
    for (uint8_t i = 0; i < 4; i++) {
      uint8_t x = volta == 0 ? (i < nFila ? fila[i] : (uint8_t)DU2_NINGUEM) : i;
      if (x == DU2_NINGUEM || x == ator || x == t) continue;
      const Combatant *c = em(DU2_LADO(x), DU2_PPOS(x));
      if (!c || !vivo(DU2_LADO(x), DU2_PPOS(x)) || c->abilOff || c->ability != quer) continue;
      return x;
    }
  return t;
}

// ------------------------------------------------------------ escolha

bool Dupla::pedeAlvo(uint16_t mv) {
  if (mv >= MOVE_COUNT) return false;
  uint8_t a = MOVE_TBL[mv].alvo;
  return a == MA_UM || a == MA_UM_LONGE || a == MA_RIVAL;
}

bool Dupla::ajudaParceiro(uint16_t mv) {
  if (mv >= MOVE_COUNT) return false;
  const MoveEntry &m = MOVE_TBL[mv];
  return m.fx == FX_AFTER_YOU || m.fx == FX_INSTRUCT || m.sx == SX_OTHER2_ATKSPA ||
         (m.fx == FX_HEAL_HALF && m.alvo == MA_UM_LONGE) || !strcmp(m.name, "POLLENPUFF");
}

void Dupla::escolhe(uint8_t lado, uint8_t pos, uint8_t s, uint8_t a) {
  if (lado > 1 || pos > 1) return;
  slot[lado][pos] = s;
  alvo[lado][pos] = a;
  troca[lado][pos] = -1;
  item[lado][pos] = 0;
  escolheu[lado][pos] = true;
}

bool Dupla::podeSair(uint8_t lado, uint8_t pos) {
  if (over || !vivo(lado, pos)) return false;
  const uint8_t o = (uint8_t)(lado ^ 1);
  for (uint8_t q = 0; q < 2; q++) {
    if (!vivo(o, q)) continue;
    carrega(lado, pos);
    carrega(o, q);
    if (!b.canSwitchOut(lado)) return false;
  }
  return true;
}

bool Dupla::escolheTroca(uint8_t lado, uint8_t pos, uint8_t idx) {
  if (lado > 1 || pos > 1 || !podeEntrar(lado, idx)) return false;
  if (escolheu[lado][pos ^ 1] && troca[lado][pos ^ 1] == (int8_t)idx) return false;
  if (!podeSair(lado, pos)) return false;
  troca[lado][pos] = (int8_t)idx;
  mega[lado][pos] = false;
  item[lado][pos] = 0;
  escolheu[lado][pos] = true;
  return true;
}

bool Dupla::podeMega(uint8_t lado, uint8_t pos) {
  if (over || !vivo(lado, pos) || mega[lado][pos ^ 1]) return false;
  carrega(lado, pos);
  return b.canMega(lado) >= 0;
}
bool Dupla::marcaMega(uint8_t lado, uint8_t pos) {
  if (!podeMega(lado, pos)) return false;
  mega[lado][pos] = !mega[lado][pos];
  return true;
}

bool Dupla::escolheItem(uint8_t lado, uint8_t pos, uint8_t id, uint8_t idx) {
  if (lado > 1 || pos > 1 || !id || idx >= n[lado] || !vivo(lado, pos)) return false;
  item[lado][pos] = id;
  mega[lado][pos] = false;      // quem usa um objeto nao megaevolui
  itemEm[lado][pos] = idx;
  troca[lado][pos] = -1;
  escolheu[lado][pos] = true;
  return true;
}

void Dupla::escolheIA(uint8_t lado, uint8_t pos) {
  if (!vivo(lado, pos)) return;
  uint8_t o = (uint8_t)(lado ^ 1);
  // Um alvo sorteado entre os vivos do outro lado.
  uint8_t cand[2], k = 0;
  for (uint8_t p = 0; p < 2; p++) if (vivo(o, p)) cand[k++] = p;
  if (!k) return;
  uint8_t tp = cand[k == 1 ? 0 : btRand(k)];
  // pickFoeMove le o atacante em side[BT_FOE] e o alvo em side[BT_PLAYER]:
  // poe os dois ali numa copia e devolve o motor como estava.
  Combatant s0 = b.side[0], s1 = b.side[1];
  b.side[BT_FOE] = *em(lado, pos);
  b.side[BT_PLAYER] = *em(o, tp);
  b.iaParceiro = vivo(lado, pos ^ 1);
  uint8_t s = b.pickFoeMove();
  b.iaParceiro = false;
  b.side[0] = s0;
  b.side[1] = s1;
  uint8_t al = DU2_POS(o, tp);
  // Os de apoio que sao para o parceiro vao no parceiro.
  if (const Combatant *c = em(lado, pos))
    if (s < c->nMoves && ajudaParceiro(c->moves[s]) && MOVE_TBL[c->moves[s]].power == 0 &&
        vivo(lado, pos ^ 1))
      al = DU2_POS(lado, pos ^ 1);
  escolhe(lado, pos, s, al);
  if (podeMega(lado, pos)) mega[lado][pos] = true;   // quem pode, megaevolui logo (1x1)
}

// ------------------------------------------------------------ ronda

void Dupla::iniciaRonda() {
  nFila = prox = 0;
  b.senueloN = 0;
  repete = DU2_NINGUEM;
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      movido[l][p] = chamou[l][p] = entrouMeio[l][p] = vem[l][p] = false;
      atraso[l][p] = voto[l][p] = 0;
      // trocar ou jogar uma bola nao e falhar um golpe (Pataleta)
      Combatant *c = em(l, p);
      if (c && !usaGolpe(l, p)) {
        c->forcejea = c->beakBlast = c->shellTrap = false;
        c->lastFailed = false;
      }
    }
  if (over) return;
  // Forcejeo, Pico Canon e Coparazon se decidem ao escolher, par a par.
  for (uint8_t p = 0; p < 2; p++) {
    bool usa[2];
    for (uint8_t l = 0; l < 2; l++) {
      usa[l] = vivo(l, p) && usaGolpe(l, p);
      if (usa[l]) carrega(l, p);
    }
    if (!usa[0] && !usa[1]) continue;
    b.inicioDeRondaDos(usa[0], slot[0][p], usa[1], slot[1][p]);
    for (uint8_t l = 0; l < 2; l++) if (usa[l]) guarda(l, p);
  }
  // A ORDEM: escalao de prioridade, Garra Rapida dentro dele, Micofuerza
  // por ultimo no seu, e a velocidade (ao contrario com Espacio Raro). E a
  // mesma escada do movesFirst, so que para quatro. Os dados (Garra e o
  // desempate) tiram-se sempre na mesma ordem, para a batalha entre placas
  // poder vir a usar isto sem as duas divergirem.
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      if (!vivo(l, p) || !escolheu[l][p]) continue;
      const Combatant &q = *em(l, p);
      const ItemEntry &it = ITEM_TBL[q.item < ITEM_COUNT ? q.item : 0];
      garraDe[l][p] = usaGolpe(l, p) && it.fx == IT_QUICK_CLAW && (uint8_t)btRand(100) < it.arg;
      sorteDe[l][p] = (uint16_t)btRand(1000);
      fila[nFila++] = DU2_POS(l, p);
    }
  ordena(0);
}

// Ordena o que falta da fila, a partir de `de`.
void Dupla::ordena(uint8_t de) {
  struct Chave { uint8_t pos; uint8_t sai; int8_t tier; bool garra; bool lento; uint32_t vel; uint16_t sorte; };
  Chave ch[4];
  uint8_t k = 0;
  for (uint8_t i = de; i < nFila; i++) {
    const uint8_t l = DU2_LADO(fila[i]), p = DU2_PPOS(fila[i]);
    carrega(l, p);
    Chave c;
    c.pos = fila[i];
    // Quem troca sai ANTES de todos os golpes, seja qual for a prioridade;
    // entre dois que trocam, a velocidade (pbAttackPhaseSwitch). E entre
    // as trocas e os golpes, os objetos (pbAttackPhaseItems).
    c.sai = troca[l][p] >= 0 ? 2 : item[l][p] ? 1 : 0;
    c.tier = c.sai ? 0 : b.speedTier(l, slot[l][p]);
    c.garra = garraDe[l][p];
    c.lento = !c.sai && b.micelio(l, slot[l][p]);
    c.vel = b.velocidade(l);
    c.sorte = sorteDe[l][p];
    ch[k++] = c;
  }
  // Ordenacao por insercao: sao quatro.
  for (uint8_t i = 1; i < k; i++) {
    Chave x = ch[i];
    int8_t j = (int8_t)(i - 1);
    auto antes = [&](const Chave &a, const Chave &c) {
      if (a.sai != c.sai) return a.sai > c.sai;
      if (a.tier != c.tier) return a.tier > c.tier;
      if (a.garra != c.garra) return a.garra;
      if (a.lento != c.lento) return !a.lento;
      if (a.vel != c.vel) return b.trickRoom ? a.vel < c.vel : a.vel > c.vel;
      return a.sorte > c.sorte;
    };
    while (j >= 0 && antes(x, ch[j])) { ch[j + 1] = ch[j]; j--; }
    ch[j + 1] = x;
  }
  for (uint8_t i = 0; i < k; i++) fila[de + i] = ch[i].pos;
}

// A MEGA de quem a marcou: muda, a habilidade nova entra contra os dois
// rivais, e a ordem dos golpes que faltam refaz-se com a velocidade nova
// (RECALCULATE_TURN_ORDER_AFTER_MEGA_EVOLUTION do Anil).
void Dupla::faMega(uint8_t a, DuplaAcao &out) {
  const uint8_t l = DU2_LADO(a), p = DU2_PPOS(a), o = (uint8_t)(l ^ 1);
  mega[l][p] = false;
  carrega(l, p);
  const uint8_t op = rivalVivo(l, p);
  if (op != DU2_NINGUEM) carrega(o, op);
  b.startAbil[0] = b.startAbil[1] = 0;
  if (!b.doMega(l)) return;
  guarda(l, p);
  if (op != DU2_NINGUEM) guarda(o, op);
  anotaEntrada(l, p, op);
  if (op != DU2_NINGUEM) {
    entradaNoOutro(l, p, op);
  }
  out.ator = a;
  out.mega = true;
}

// PERSECUCION: um rival de quem sai, ainda por agir, que a escolheu e a pode
// usar (pbPursuit do Anil). Devolve o seu lugar na fila.
uint8_t Dupla::perseguidor(uint8_t quemSai) {
  const uint8_t l = DU2_LADO(quemSai), o = (uint8_t)(l ^ 1);
  for (uint8_t i = prox; i < nFila; i++) {
    const uint8_t x = fila[i], q = DU2_PPOS(x);
    if (DU2_LADO(x) != o || !vivo(o, q) || !usaGolpe(o, q)) continue;
    carrega(o, q);
    carrega(l, DU2_PPOS(quemSai));
    const Combatant &c = b.side[o];
    const uint8_t s = b.realSlot(o, slot[o][q]);
    if (c.forcejea || s >= c.nMoves || c.moves[s] >= MOVE_COUNT ||
        MOVE_TBL[c.moves[s]].fx != FX_PURSUIT) continue;
    if (!c.usesLeft[s] || b.slotBloqueado(o, s)) continue;
    if (c.status == ST_SLEEP || c.status == ST_FREEZE) continue;
    if (c.abil() == AB_TRUANT && c.loafing) continue;
    return i;
  }
  return DU2_NINGUEM;
}

bool Dupla::temBanco(uint8_t lado) const {
  for (uint8_t i = 0; i < n[lado]; i++) if (podeEntrar(lado, i)) return true;
  return false;
}
bool Dupla::pedeRelevo(uint8_t lado, uint8_t pos) const {
  return !over && lado <= 1 && pos <= 1 && pede[lado][pos] && vivo(lado, pos) && temBanco(lado);
}
// Quem entra pelo que o golpe tirou. Volta a frente da fila como uma troca.
bool Dupla::relevo(uint8_t lado, uint8_t pos, uint8_t idx) {
  if (!pedeRelevo(lado, pos) || !podeEntrar(lado, idx) || !prox) return false;
  pede[lado][pos] = false;
  relevoDe[lado][pos] = true;
  troca[lado][pos] = (int8_t)idx;
  chamou[lado][pos] = b.baton[lado];      // o Relevo nao diz "volta!"
  fila[--prox] = DU2_POS(lado, pos);
  return true;
}
// Rugido, Cola Dragon: entra um SORTEADO, ja, e nesta ronda nao faz nada.
void Dupla::arrasta(uint8_t quem, DuplaAcao &out) {
  const uint8_t l = DU2_LADO(quem), p = DU2_PPOS(quem);
  uint8_t c[DU2_TIME], k = 0;
  for (uint8_t i = 0; i < n[l]; i++) if (podeEntrar(l, i)) c[k++] = i;
  if (!k || !vivo(l, p)) return;
  for (uint8_t i = prox; i < nFila; i++)
    if (fila[i] == quem) {
      for (uint8_t j = i; j + 1 < nFila; j++) fila[j] = fila[j + 1];
      nFila--;
      break;
    }
  entra(l, p, c[k == 1 ? 0 : btRand(k)]);
  entrouMeio[l][p] = movido[l][p] = true;
  mega[l][p] = pede[l][p] = false;
  out.arrastado = quem;
}

// ---------------------------------------------------- a fila a meio da ronda

// Ainda vai usar um golpe nesta ronda? (TargetActsNext: nem quem ja se moveu,
// nem quem troca ou usa um objeto)
bool Dupla::esperaVez(uint8_t t) const {
  if (t > 3 || !vivo(DU2_LADO(t), DU2_PPOS(t))) return false;
  if (!usaGolpe(DU2_LADO(t), DU2_PPOS(t)) || movido[DU2_LADO(t)][DU2_PPOS(t)]) return false;
  for (uint8_t i = prox; i < nFila; i++) if (fila[i] == t) return true;
  return false;
}
bool Dupla::podeAtrasar(uint8_t t) const {
  if (!esperaVez(t)) return false;
  uint8_t maior = 0;
  for (uint8_t q = 0; q < 4; q++)
    if (atraso[DU2_LADO(q)][DU2_PPOS(q)] > maior) maior = atraso[DU2_LADO(q)][DU2_PPOS(q)];
  // ja e o ultimo: por Ultimo Lugar, ou por ser o mais lento
  return maior ? atraso[DU2_LADO(t)][DU2_PPOS(t)] != maior : fila[nFila - 1] != t;
}
void Dupla::vemJa(uint8_t t) {
  for (uint8_t i = prox; i < nFila; i++)
    if (fila[i] == t) {
      for (uint8_t k = i; k > prox; k--) fila[k] = fila[k - 1];
      fila[prox] = t;
      vem[DU2_LADO(t)][DU2_PPOS(t)] = true;
      atraso[DU2_LADO(t)][DU2_PPOS(t)] = 0;
      return;
    }
}
// Para o fim. Dois atrasados saem entre si pela ordem de sempre (geracao 8+).
void Dupla::atrasa(uint8_t t) {
  uint8_t maior = 0;
  for (uint8_t q = 0; q < 4; q++)
    if (atraso[DU2_LADO(q)][DU2_PPOS(q)] > maior) maior = atraso[DU2_LADO(q)][DU2_PPOS(q)];
  atraso[DU2_LADO(t)][DU2_PPOS(t)] = (uint8_t)(maior + 1);
  vem[DU2_LADO(t)][DU2_PPOS(t)] = false;
  uint8_t tmp[4], k = 0, fim;
  for (uint8_t i = prox; i < nFila; i++)
    if (!atraso[DU2_LADO(fila[i])][DU2_PPOS(fila[i])]) tmp[k++] = fila[i];
  fim = (uint8_t)(prox + k);
  for (uint8_t i = prox; i < nFila; i++)
    if (atraso[DU2_LADO(fila[i])][DU2_PPOS(fila[i])]) tmp[k++] = fila[i];
  for (uint8_t i = 0; i < k; i++) fila[prox + i] = tmp[i];
  ordena(fim);
}

// MANDATO: ha um ultimo golpe seu que se possa repetir? A lista negra e a de
// TargetUsesItsLastUsedMoveAgain (014_MoveEffects_SwitchingActing.rb:568).
bool Dupla::podeRepetir(uint8_t t) const {
  if (t > 3 || !vivo(DU2_LADO(t), DU2_PPOS(t))) return false;
  const uint8_t l = DU2_LADO(t), p = DU2_PPOS(t);
  const Combatant &c = *em(l, p);
  if (c.lastMove >= MOVE_COUNT || c.lastMove == MOVE_STRUGGLE) return false;
  if (c.lockTurns || c.bideTurns || c.recharging || c.chargingMove != 0xFFFF) return false;
  uint8_t i = 0;
  while (i < c.nMoves && c.moves[i] != c.lastMove) i++;
  if (i >= c.nMoves || !c.usesLeft[i]) return false;
  auto concentra = [](uint8_t fx) {
    return fx == FX_FOCUS_PUNCH || fx == FX_SHELLTRAP || fx == FX_BEAKBLAST;
  };
  if (usaGolpe(l, p) && slot[l][p] < c.nMoves && c.moves[slot[l][p]] < MOVE_COUNT &&
      concentra(MOVE_TBL[c.moves[slot[l][p]]].fx)) return false;
  const MoveEntry &m = MOVE_TBL[c.lastMove];
  if (concentra(m.fx) || !strcmp(m.name, "KINGSSHIELD") || !strcmp(m.name, "MIRRORMOVE")) return false;
  switch (m.fx) {
    case FX_BIDE: case FX_INSTRUCT: case FX_SKETCH: case FX_TRANSFORM: case FX_COPYCAT:
    case FX_RECHARGE: case FX_CHARGE: case FX_CHARGE_DIG: case FX_CHARGE_FLY:
    case FX_CHARGE_DIVE: case FX_CHARGE_GONE:
      return false;
    default:
      return true;
  }
}

// CAMBIO DE BANDA: os dois do lado trocam de sitio, com tudo o que a ronda
// sabe de cada um. O que os RIVAIS miraram era o sitio: apanha quem la esta.
template <class T> static void vira(T (&v)[2]) { T t = v[0]; v[0] = v[1]; v[1] = t; }
void Dupla::trocaLugar(uint8_t l) {
  vira(campo[l]); vira(slot[l]); vira(alvo[l]); vira(escolheu[l]); vira(troca[l]);
  vira(item[l]); vira(itemEm[l]); vira(mega[l]); vira(garraDe[l]); vira(sorteDe[l]);
  vira(pede[l]); vira(relevoDe[l]); vira(chamou[l]); vira(entrouMeio[l]);
  vira(ataPor[l]); vira(olhoPor[l]); vira(movido[l]); vira(vem[l]); vira(atraso[l]);
  vira(voto[l]); vira(ultAlvo[l]);
  auto meu = [&](uint8_t &x) { if (x != DU2_NINGUEM && DU2_LADO(x) == l) x ^= 1; };
  for (uint8_t i = 0; i < nFila; i++) meu(fila[i]);
  for (uint8_t p = 0; p < 2; p++) { meu(alvo[l][p]); meu(ultAlvo[l][p]); }
}

bool Dupla::proximaAcao(DuplaAcao &out) {
  out = DuplaAcao();
  if (!over && repete != DU2_NINGUEM) {      // Mandato: repete antes do seguinte
    const uint8_t t = repete, l = DU2_LADO(t), p = DU2_PPOS(t);
    repete = DU2_NINGUEM;
    if (podeRepetir(t)) {
      Combatant &c = *em(l, p);
      const uint8_t s0 = slot[l][p], a0 = alvo[l][p];
      const bool m0 = movido[l][p];
      uint8_t i = 0;
      while (c.moves[i] != c.lastMove) i++;
      slot[l][p] = i;
      alvo[l][p] = ultAlvo[l][p];
      age(t, out, true);
      const uint8_t q = out.trocou ? (uint8_t)(p ^ 1) : p;     // repetiu um Cambio de Banda
      slot[l][q] = s0;
      alvo[l][q] = a0;
      movido[l][q] = m0;
      return true;
    }
  }
  while (!over && prox < nFila) {
    const uint8_t a = fila[prox];
    const uint8_t l = DU2_LADO(a), p = DU2_PPOS(a);
    if (relevoDe[l][p] && !vivo(l, p)) {     // a Persecucion derrubou-o: ja nao ha relevo
      relevoDe[l][p] = false;
      troca[l][p] = -1;
      b.baton[l] = false;
      prox++;
      continue;
    }
    if (troca[l][p] >= 0) {
      // A TROCA, aos pedacos: chama-o, quem o persegue bate-lhe, e entra o
      // outro —— mesmo que a Persecucion o tenha derrubado.
      out.ator = a;
      if (!chamou[l][p]) {
        chamou[l][p] = true;
        out.chama = true;
        return true;
      }
      const uint8_t i = vivo(l, p) ? perseguidor(a) : (uint8_t)DU2_NINGUEM;
      if (i != DU2_NINGUEM) {
        const uint8_t x = fila[i];
        if (mega[DU2_LADO(x)][DU2_PPOS(x)]) {   // primeiro megaevolui (pbPursuit)
          faMega(x, out);
          if (out.mega) return true;
        }
        for (uint8_t k = i; k > prox; k--) fila[k] = fila[k - 1];
        fila[prox++] = x;
        alvo[DU2_LADO(x)][DU2_PPOS(x)] = a;
        Combatant *quem = em(DU2_LADO(x), DU2_PPOS(x));
        em(l, p)->relieved = true;      // a dobrar...
        quem->sureHit = true;           // ...e nao falha
        age(x, out);
        quem->sureHit = false;
        em(l, p)->relieved = false;
        return true;
      }
      prox++;
      const uint8_t idx = (uint8_t)troca[l][p];
      troca[l][p] = -1;
      relevoDe[l][p] = false;
      movido[l][p] = true;
      if (!podeEntrar(l, idx)) continue;
      entra(l, p, idx);
      entrouMeio[l][p] = true;
      out.entra = (int8_t)idx;
      confereFim();
      return true;
    }
    // Antes do primeiro golpe, as megas, na ordem da fila.
    if (usaGolpe(l, p)) {
      for (uint8_t i = prox; i < nFila; i++) {
        const uint8_t x = fila[i];
        if (!mega[DU2_LADO(x)][DU2_PPOS(x)]) continue;
        if (!vivo(DU2_LADO(x), DU2_PPOS(x))) { mega[DU2_LADO(x)][DU2_PPOS(x)] = false; continue; }
        faMega(x, out);
        if (!out.mega) continue;
        ordena(prox);
        return true;
      }
    }
    prox++;
    if (!vivo(l, p)) continue;      // caiu antes da sua vez
    if (item[l][p]) {
      out.ator = a;
      out.item = item[l][p];
      out.itemEm = itemEm[l][p];
      item[l][p] = 0;
      movido[l][p] = true;
      return true;
    }
    age(a, out);
    return true;
  }
  return false;
}

// Um golpe inteiro de quem esta na posicao `a`, contra cada um dos alvos.
void Dupla::age(uint8_t a, DuplaAcao &out, bool mandado) {
  {
    const uint8_t l = DU2_LADO(a), p = DU2_PPOS(a), o = (uint8_t)(l ^ 1);
    out.ator = a;

    // O golpe que vai sair: o motor decide (Outrage, Encore, Choice) e a
    // obediencia tira o seu dado uma vez, antes de tudo.
    carrega(l, p);
    uint8_t s = mandado ? slot[l][p] : b.realSlot(l, slot[l][p]);
    Order ord;
    ord.slot = s;
    if (!mandado) {                  // quem repete a mando nao desobedece
      ord = b.giveOrder(l, s);
      ultAlvo[l][p] = alvo[l][p];
    }
    s = ord.slot;
    out.ordem = ord.kind;
    guarda(l, p);
    const Combatant &att = *em(l, p);
    uint16_t mv = (!att.forcejea && s < att.nMoves && att.usesLeft[s] > 0)
                      ? att.moves[s] : (uint16_t)MOVE_STRUGGLE;
    out.mv = mv;

    // OS VOTOS (PledgeMove, 005_Move_BaseEffects.rb:557): se o parceiro ja
    // deixou outro a espera, saem juntos; se ainda vai usar outro, espera-se.
    b.votoCombo = 0;
    b.votoEspera = false;
    const uint8_t meuVoto = mv < MOVE_COUNT && MOVE_TBL[mv].fx == FX_PLEDGE ? MOVE_TBL[mv].type : 0;
    if (meuVoto) {
      const uint8_t v = voto[l][p];
      if (v && v != meuVoto) {
        const bool fogo = v == T_FIRE || meuVoto == T_FIRE, agua = v == T_WATER || meuVoto == T_WATER;
        b.votoCombo = !fogo ? T_GRASS : agua ? T_WATER : T_FIRE;
      } else if (esperaVez(DU2_POS(l, p ^ 1))) {
        const Combatant &c = *em(l, p ^ 1);
        const uint8_t q = slot[l][p ^ 1];
        if (q < c.nMoves && c.moves[q] < MOVE_COUNT && MOVE_TBL[c.moves[q]].fx == FX_PLEDGE &&
            MOVE_TBL[c.moves[q]].type != meuVoto) b.votoEspera = true;
      }
    }

    // OS ALVOS. Cada um vai ser uma chamada ao golpe de sempre.
    uint8_t alvos[DU2_IMPACTOS], na = 0;
    uint8_t tipo = mv < MOVE_COUNT ? MOVE_TBL[mv].alvo : (uint8_t)MA_UM;
    uint8_t parceiro = DU2_POS(l, p ^ 1);
    switch (tipo) {
      case MA_UM: case MA_UM_LONGE: case MA_RIVAL: {
        uint8_t t = alvo[l][p];
        bool noParceiro = t != DU2_NINGUEM && DU2_LADO(t) == l && DU2_PPOS(t) != p &&
                          tipo != MA_RIVAL;
        if (noParceiro && vivo(l, DU2_PPOS(t))) { alvos[na++] = t; break; }
        // O alvo caiu (ou nao havia): vai no outro rival, como no jogo.
        uint8_t pref = (t != DU2_NINGUEM && DU2_LADO(t) == o) ? DU2_PPOS(t) : p;
        uint8_t q = rivalVivo(l, pref);
        if (q != DU2_NINGUEM) alvos[na++] = DU2_POS(o, q);
        break;
      }
      case MA_RIVAL_SORTE: {
        uint8_t cand[2], k = 0;
        for (uint8_t q = 0; q < 2; q++) if (vivo(o, q)) cand[k++] = q;
        if (k) alvos[na++] = DU2_POS(o, cand[k == 1 ? 0 : btRand(k)]);
        break;
      }
      case MA_RIVAIS:
        for (uint8_t q = 0; q < 2; q++) if (vivo(o, q)) alvos[na++] = DU2_POS(o, q);
        break;
      case MA_PARCEIRO: case MA_PARCEIROS:
        // So no parceiro (Refuerzo): sem ele, nao ha em quem.
        if (vivo(l, p ^ 1)) alvos[na++] = parceiro;
        break;
      case MA_TODOS:
        for (uint8_t q = 0; q < 2; q++) if (vivo(o, q)) alvos[na++] = DU2_POS(o, q);
        if (vivo(l, p ^ 1)) alvos[na++] = parceiro;
        break;
      case MA_MEU_TIME: {
        // Aullido, Gota Vital, Cura Selvatica: ele, e depois o parceiro. O
        // rival da frente so esta ali porque o motor precisa de alguem.
        // (A Campana cura o time inteiro de uma vez: tocaATodos.)
        uint8_t q = rivalVivo(l, p);
        if (q != DU2_NINGUEM) alvos[na++] = DU2_POS(o, q);
        if (q != DU2_NINGUEM && vivo(l, p ^ 1) && MOVE_TBL[mv].fx != FX_HEAL_BELL)
          alvos[na++] = parceiro;
        break;
      }
      default: {
        // Sem alvo a escolher (ele mesmo, o lado, o campo). O motor precisa
        // de ALGUEM em side[o]: vai o rival da frente.
        uint8_t q = rivalVivo(l, p);
        if (q != DU2_NINGUEM) alvos[na++] = DU2_POS(o, q);
        break;
      }
    }
    // Um golpe de UM alvo pode acabar em outro: Senuelo, Pararrayos.
    if (na == 1 && (tipo == MA_UM || tipo == MA_UM_LONGE || tipo == MA_RIVAL ||
                    tipo == MA_RIVAL_SORTE)) {
      alvos[0] = redireciona(a, mv, alvos[0]);
      guarda(l, p);   // redireciona() carregou; nada mudou, mas fica igual
    }
    if (!na) { movido[l][p] = true; b.votoCombo = 0; b.votoEspera = false; return; }

    uint8_t levado = DU2_NINGUEM;
    b.espalhado = na > 1 && tipo != MA_MEU_TIME;
    uint8_t objetos[2][2];
    int8_t donos[2][2];
    fotoDosObjetos(objetos, donos);
    em(l, p)->alliesFallen = caidos(l);      // Ultimo Adios conta os do time
    if (mv < MOVE_COUNT && MOVE_TBL[mv].fx == FX_BEATUP) {   // Paliza: um impacto por cada um do time
      uint8_t atk[DU2_TIME], k = 0;
      const Combatant &eu = *em(l, p);
      if (eu.status == ST_NONE) atk[k++] = DEX_TBL[eu.asDex].bAtk;
      for (uint8_t i = 0; i < n[l]; i++) {
        const Combatant &c = time[l][i];
        if (&c != &eu && c.valid() && !c.fainted() && c.status == ST_NONE)
          atk[k++] = DEX_TBL[c.asDex].bAtk;
      }
      b.ponEquipo(l, atk, k);
    }
    for (uint8_t k = 0; k < na; k++) {
      uint8_t t = alvos[k];
      bool aliado = DU2_LADO(t) == l;
      if (!vivo(l, p)) break;                       // caiu no meio (Casco Rugoso...)
      if (!vivo(DU2_LADO(t), DU2_PPOS(t))) continue;  // ja caiu com outro impacto
      carrega(l, p);
      // O alvo vai SEMPRE para side[o]: e o unico lugar onde o motor
      // procura quem leva. Se e o parceiro, entra la emprestado.
      if (aliado) b.side[o] = *em(l, DU2_PPOS(t));
      else carrega(o, DU2_PPOS(t));
      b.movedThisTurn[o] = movido[DU2_LADO(t)][DU2_PPOS(t)];
      uint8_t vingaAntes = b.vengefulSide[o];
      b.outroAlvo = k > 0;
      b.alvoAliado = aliado;
      // COMPIESCOLTA: o parceiro DO ALVO (que pode ser quem pega, num
      // Terremoto) tira-lhe um quarto do dano.
      {
        const Combatant *pa = em(DU2_LADO(t), DU2_PPOS(t) ^ 1);
        b.amigoGuarda = pa && vivo(DU2_LADO(t), DU2_PPOS(t) ^ 1) &&
                        pa->abil() == AB_FRIEND_GUARD;
      }
      const bool preso0 = b.side[o].bindTurns > 0, olho0 = b.side[o].trapped2;
      const bool meuOlho0 = b.side[l].trapped2;
      const uint8_t euSou = (uint8_t)(l * 8 + campo[l][p]);
      const uint8_t eleE = (uint8_t)(DU2_LADO(t) * 8 + campo[DU2_LADO(t)][DU2_PPOS(t)]);
      const uint8_t lt = DU2_LADO(t);
      b.amigo[0] = vivo(l, p ^ 1) ? em(l, p ^ 1) : nullptr;
      b.amigo[1] = vivo(DU2_LADO(t), DU2_PPOS(t) ^ 1) ? em(DU2_LADO(t), DU2_PPOS(t) ^ 1) : nullptr;
      b.semBanco[l] = !temBanco(l);
      b.semBanco[o] = !temBanco(lt);
      b.alvoSozinho = !vivo(lt, DU2_PPOS(t) ^ 1);
      const uint8_t fxv = mv < MOVE_COUNT ? MOVE_TBL[mv].fx : (uint8_t)FX_NONE;
      b.podeVez = fxv == FX_AFTER_YOU     ? esperaVez(t) && !vem[lt][DU2_PPOS(t)]
                  : fxv == FX_QUASH       ? podeAtrasar(t)
                  : fxv == FX_INSTRUCT    ? podeRepetir(t)
                  : fxv == FX_ALLY_SWITCH ? vivo(l, p ^ 1)
                                          : false;
      b.ultimoAgir = true;
      for (uint8_t q = 0; q < 4; q++) if (q != a && esperaVez(q)) b.ultimoAgir = false;
      HitResult r = b.useMove(l, s);
      if (b.votoCombo) {
        r.combo = b.votoCombo;
        if (!r.missed && !r.failed && !r.blockedByProtect && r.blocked == BLK_NONE && r.effect > 0) {
          uint8_t &campoV = r.combo == T_FIRE ? b.marFogo[o] : r.combo == T_WATER ? b.arcoIris[l] : b.pantano[o];
          if (!campoV) {
            campoV = 4;
            r.sideFx = FX_PLEDGE;
          }
        }
      }
      if (r.blocked == BLK_NONE) voto[l][p] = 0;
      if (r.espera) {
        voto[l][p ^ 1] = meuVoto;
        vemJa(DU2_POS(l, p ^ 1));
      }
      if (!r.failed && r.sideFx == fxv) {
        if (fxv == FX_AFTER_YOU) vemJa(t);
        else if (fxv == FX_QUASH) atraso[lt][DU2_PPOS(t)] = 0xFF;   // ja a seguir, com todos guardados
        else if (fxv == FX_INSTRUCT) repete = t;
        else if (fxv == FX_ALLY_SWITCH) out.trocou = true;
      }
      // Quem ficou preso, e por quem.
      if (b.side[o].bindTurns && !preso0) ataPor[DU2_LADO(t)][DU2_PPOS(t)] = euSou;
      if (b.side[o].trapped2 && !olho0) olhoPor[DU2_LADO(t)][DU2_PPOS(t)] = euSou;
      if (b.side[l].trapped2 && !meuOlho0)   // a Presa Maxilar ata os dois; Arraigo, ninguem
        olhoPor[l][p] = mv < MOVE_COUNT && MOVE_TBL[mv].fx == FX_TRAP_BOTH ? eleE
                                                                           : (uint8_t)DU2_NINGUEM;
      b.outroAlvo = false;
      b.alvoAliado = false;
      b.amigoGuarda = false;
      b.amigo[0] = b.amigo[1] = nullptr;
      r.noParceiro = aliado && (tipo == MA_PARCEIRO || tipo == MA_MEU_TIME || tipo == MA_PARCEIROS);
      // Pulso Cura e a Bola de Polen num aliado: quem se curou foi o alvo.
      if (r.healed && r.noDamage && ajudaParceiro(mv)) r.noParceiro = true;
      guarda(l, p);
      if (aliado) {
        *em(l, DU2_PPOS(t)) = b.side[o];
        // knockOut marcou a Represalia no lado ERRADO (o do motor, o[...]).
        if (b.side[o].fainted()) {
          b.vengefulSide[o] = vingaAntes;
          b.vengefulSide[l] = 2;
        }
      } else {
        guarda(o, DU2_PPOS(t));
      }
      if (atraso[lt][DU2_PPOS(t)] == 0xFF) {
        atraso[lt][DU2_PPOS(t)] = 0;
        atrasa(t);
      }
      // COPARAZON: pisaram a trampa, e quem a pos age ja (AfterMove:62).
      if (r.damage && !r.subHit && mv < MOVE_COUNT && MOVE_TBL[mv].phys && esperaVez(t) &&
          em(lt, DU2_PPOS(t))->shellTrap && em(lt, DU2_PPOS(t))->tookPhys) vemJa(t);
      // O que o golpe pediu: relevo (Ida e Volta, Huida), arrastar (Rugido), ou
      // o ultimo selvagem foi-se embora.
      if (b.querTrocar[l]) pede[l][p] = true;
      if (b.querTrocar[o]) pede[lt][DU2_PPOS(t)] = true;
      if (b.arrastado[o]) levado = t;
      if (b.over && b.fled) { over = fugiu = true; winner = 0xFF; }
      b.wantsSwitch = false;
      b.querTrocar[0] = b.querTrocar[1] = false;
      b.arrastado[0] = b.arrastado[1] = false;
      if (k == 0 && r.blocked == BLK_NONE) tocaATodos(a, mv, r);
      // Num golpe para os dois, um que ja nao precisava nao e falhar: conta-se
      // so o do outro. Falham os dois, diz-se uma vez.
      if (k > 0 && r.noParceiro && out.n) {
        if (r.failed) break;
        if (out.imp[0].r.failed) {
          out.n = 0;
          em(l, p)->lastFailed = false;
        }
      }
      if (out.n < DU2_IMPACTOS) {
        out.imp[out.n].alvo = t;
        out.imp[out.n].r = r;
        out.n++;
      }
      if (k == 0 && r.blocked != BLK_NONE) { out.travou = true; break; }
    }
    b.espalhado = false;
    b.votoCombo = 0;
    b.votoEspera = false;
    movido[l][p] = true;
    simbiose(objetos, donos);
    if (levado != DU2_NINGUEM) arrasta(levado, out);
    if (out.trocou) trocaLugar(l);
    revisaAmarras();
    confereFim();
  }
}

// Os golpes que tocam em TODOS os que estao em pista, e que o motor so faz ao
// par da frente: Canto Mortal e Niebla. E a Campana, que cura o time inteiro
// (no 1x1 quem cura o banco e a tela, por sideFx).
void Dupla::tocaATodos(uint8_t a, uint16_t mv, HitResult &r) {
  if (mv >= MOVE_COUNT || r.missed || r.blockedByProtect) return;
  const uint8_t fx = MOVE_TBL[mv].fx, l = DU2_LADO(a);
  if (fx == FX_HEAL_BELL && !r.failed) {
    b.side[l].status = ST_NONE;
    for (uint8_t i = 0; i < n[l]; i++) {
      time[l][i].status = ST_NONE;
      time[l][i].statusTurns = 0;
    }
  }
  if (fx != FX_PERISH && fx != FX_HAZE) return;
  // Falhou por outra coisa (Cerca...): senao, quem canta ja estaria marcado.
  if (r.failed && (fx == FX_HAZE || em(l, DU2_PPOS(a))->perish == 0xFF)) return;
  for (uint8_t q = 0; q < 4; q++) {
    Combatant *c = em(DU2_LADO(q), DU2_PPOS(q));
    if (!c || !vivo(DU2_LADO(q), DU2_PPOS(q))) continue;
    if (fx == FX_HAZE) {
      for (uint8_t i = 0; i < SG_COUNT; i++) c->stage[i] = 0;
    } else if (c->perish == 0xFF && (q == a || c->abil() != AB_SOUNDPROOF)) {
      c->perish = 3;
      r.failed = false;          // com um por marcar ja nao falha
      r.sideFx = fx;
    }
  }
}

uint8_t Dupla::caidos(uint8_t lado) const {
  uint8_t k = 0;
  for (uint8_t i = 0; i < n[lado]; i++) if (time[lado][i].valid() && time[lado][i].fainted()) k++;
  return k;
}

// SIMBIOSIS: ao que GASTOU o seu objeto, o parceiro que a tem da-lhe o dele
// (pbSymbiosis, 007_Battler_AbilityAndItem.rb:248). Um objeto roubado ou tirado
// nao conta: so o consumido.
void Dupla::fotoDosObjetos(uint8_t antes[2][2], int8_t quem[2][2]) const {
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      const Combatant *c = em(l, p);
      quem[l][p] = campo[l][p];
      antes[l][p] = c ? c->item : (uint8_t)IT_NONE;
    }
}
void Dupla::simbiose(const uint8_t antes[2][2], const int8_t quem[2][2]) {
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      Combatant *c = em(l, p), *d = em(l, p ^ 1);
      if (!c || !d || quem[l][p] != campo[l][p] || !vivo(l, p) || !vivo(l, p ^ 1)) continue;
      if (antes[l][p] == IT_NONE || c->item != IT_NONE || c->itemComido != antes[l][p]) continue;
      if (d->abil() != AB_SYMBIOSIS || d->item == IT_NONE || objetoIntocable(*d, d->item) ||
          objetoIntocable(*c, d->item)) continue;
      c->item = d->item;
      d->item = IT_NONE;
      anota(DE_ABIL, DU2_POS(l, p ^ 1), d->ability);
    }
}

// O que o endTurn deste bicho deixou dito, e apaga-o: o motor so limpa os
// avisos no primeiro da ronda, e o segundo repetia-os.
void Dupla::anotaFecho(uint8_t l, uint8_t p, uint8_t op, uint16_t d, uint8_t causa, bool curou) {
  const uint8_t eu = DU2_POS(l, p), o = (uint8_t)(l ^ 1);
  const uint8_t outro = op <= 1 ? DU2_POS(o, op) : (uint8_t)DU2_NINGUEM;
  if (d && curou) anota(DE_CURA, eu, 0);           // Cura Veneno: o veneno faz-lhe bem
  else if (d) anota(DE_DANO, eu, causa);
  if (b.endHeal) anota(DE_CURA, eu, b.endHealItem);
  if (b.endAbil) anota(DE_ABIL, eu, b.endAbil);
  b.endHeal = 0;
  b.endHealItem = 0;
  b.endAbil = 0;
  if (b.wishHealOn == l && b.wishHealAmt) anota(DE_DESEJO, eu, 0);
  b.wishHealAmt = 0;
  if (b.perishTick == l && vivo(l, p)) anota(DE_CONTA, eu, (uint16_t)(em(l, p)->perish + 1));   // o Anil conta 3, 2, 1
  b.perishTick = 0xFF;
  if (b.futureHitOn <= 1 && b.futureHitDmg) anota(DE_FUTURO, b.futureHitOn == l ? eu : outro, 0);
  b.futureHitOn = 0xFF;
  b.futureHitDmg = 0;
  if (b.yawnDurmio <= 1) anota(DE_SONO, b.yawnDurmio == l ? eu : outro, 0);
  b.yawnDurmio = 0xFF;
  if (b.encoreFin <= 1) anota(DE_ENCORE, b.encoreFin == l ? eu : outro, 0);
  b.encoreFin = 0xFF;
}

// O MAR DE CHAMAS cobra um oitavo a cada um desse lado que nao e de fogo. O
// Anil desconta-o DUAS vezes por ronda (pbEORSeaOfFireDamage:138 e outra no
// EndSideEffects:471), por isso dura duas rondas e nao quatro. Fica igual.
void Dupla::marDeChamas() {
  for (uint8_t l = 0; l < 2; l++) {
    if (!b.marFogo[l] || --b.marFogo[l] == 0) continue;
    for (uint8_t p = 0; p < 2; p++) {
      if (!vivo(l, p)) continue;
      Combatant &c = *em(l, p);
      if (c.abil() == AB_MAGIC_GUARD || c.type1() == T_FIRE || c.type2() == T_FIRE) continue;
      const uint16_t d = c.hpMax / 8 ? c.hpMax / 8 : 1;
      c.hp = d >= c.hp ? 0 : (uint16_t)(c.hp - d);
      anota(DE_DANO, DU2_POS(l, p), DC_MAR);
      if (!c.hp) b.vengefulSide[l] = 2;
    }
  }
}

void Dupla::fechaRonda() {
  if (over) return;
  // "Continua a chover": so se nao acaba neste fecho.
  if (b.weather != WE_NONE && b.weatherTurns != 1) anota(DE_CLIMA, DU2_NINGUEM, b.weather);
  marDeChamas();
  // ALMA CURA: 30% de tirar o estado ao parceiro, antes de ele o pagar.
  for (uint8_t q = 0; q < 4; q++) {
    const uint8_t l = DU2_LADO(q), p = DU2_PPOS(q);
    if (!vivo(l, p) || !vivo(l, p ^ 1) || em(l, p)->abil() != AB_RELAY_CURE) continue;
    Combatant &c = *em(l, p ^ 1);
    if (c.status == ST_NONE || btRand(100) >= 30) continue;
    c.status = ST_NONE;
    c.statusTurns = 0;
    anota(DE_ABIL, q, em(l, p)->ability);
  }
  uint8_t objetos[2][2];
  int8_t donos[2][2];
  fotoDosObjetos(objetos, donos);
  for (uint8_t l = 0; l < 2; l++) {
    uint8_t o = (uint8_t)(l ^ 1);
    uint8_t ps[2], k = 0;
    for (uint8_t p = 0; p < 2; p++) if (vivo(l, p)) ps[k++] = p;
    // Quem FECHA o lado (soBicho = false) e o primeiro no lado 0 e o ultimo
    // no lado 1: o endTurn(0) zera os avisos do campo e o endTurn(1)
    // desconta o clima, e os dois tem de acontecer uma vez, nas pontas.
    for (uint8_t i = 0; i < k; i++) {
      uint8_t p = ps[i];
      bool fecha = (l == 0) ? (i == 0) : (i == k - 1);
      uint8_t op = rivalVivo(l, p);
      carrega(l, p);
      if (op != DU2_NINGUEM) carrega(o, op);
      b.soBicho = !fecha;
      // O aviso do motor e por LADO; aqui cada posicao tem o seu.
      b.entrouMeio[l] = entrouMeio[l][p];
      const Combatant &q = b.side[l];
      const bool preso = q.bindTurns > 0;
      const uint8_t ceu = b.weather;
      const uint16_t antes = q.hp;
      const uint16_t d = b.endTurn(l);
      const uint8_t causa = preso ? DC_LACO : q.cursed ? DC_MALDICAO
                          : q.status == ST_BURN ? DC_FOGO
                          : (q.status == ST_POISON || q.status == ST_BADPOISON) ? DC_VENENO
                          : q.leechSeed ? DC_SEMENTE
                          : ceu == WE_SAND ? DC_AREIA : ceu == WE_HAIL ? DC_GRANIZO : DC_OUTRO;
      const bool curou = q.abil() == AB_POISON_HEAL && q.hp > antes;
      b.soBicho = false;
      guarda(l, p);
      if (op != DU2_NINGUEM) guarda(o, op);
      anotaFecho(l, p, op, d, causa, curou);
    }
  }
  if (b.climaFim != WE_NONE) anota(DE_CLIMAFIM, DU2_NINGUEM, b.climaFim);
  if (b.sueloFim != TR_NONE) anota(DE_SUELOFIM, DU2_NINGUEM, b.sueloFim);
  b.climaFim = WE_NONE;
  b.sueloFim = TR_NONE;
  for (uint8_t l = 0; l < 2; l++) {
    uint8_t *v[3] = { &b.arcoIris[l], &b.marFogo[l], &b.pantano[l] };
    for (uint8_t i = 0; i < 3; i++)
      if (*v[i] && --*v[i] == 0) anota(DE_LADOFIM, DU2_NINGUEM, i);
    // (com o lado inteiro no chao o endTurn dele nao corre)
    b.vastaGuarda[l] = b.trucoGuarda[l] = b.tatame[l] = false;
  }
  simbiose(objetos, donos);
  revisaAmarras();
  arrumaCampo();
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      escolheu[l][p] = false;
      troca[l][p] = -1;
      item[l][p] = 0;
      mega[l][p] = false;
      pede[l][p] = relevoDe[l][p] = false;
      vem[l][p] = false;
      atraso[l][p] = voto[l][p] = 0;
    }
  b.baton[0] = b.baton[1] = false;
  confereFim();
}

// ------------------------------------------------------------ substituicao

// Posicao caida SEM ninguem no banco para ela: fica vazia. Chama-se ao
// fechar a ronda e depois de cada substituicao —— com dois caidos e um so
// no banco, a segunda posicao so fica sem dono depois de a primeira ser
// preenchida (os mil combates ao acaso acharam isto: 224 caidos em pista).
void Dupla::arrumaCampo() {
  for (uint8_t l = 0; l < 2; l++) {
    bool banco = false;
    for (uint8_t i = 0; i < n[l]; i++) if (podeEntrar(l, i)) banco = true;
    if (banco) continue;
    for (uint8_t p = 0; p < 2; p++) {
      const Combatant *c = em(l, p);
      if (c && c->fainted()) campo[l][p] = -1;
    }
  }
}

bool Dupla::podeEntrar(uint8_t lado, uint8_t idx) const {
  if (lado > 1 || idx >= n[lado]) return false;
  const Combatant &c = time[lado][idx];
  if (!c.valid() || c.fainted()) return false;
  return campo[lado][0] != (int8_t)idx && campo[lado][1] != (int8_t)idx;
}

bool Dupla::precisaSubstituto(uint8_t lado, uint8_t pos) const {
  if (over) return false;
  // Vazia tambem pede: um Revivir pode ter posto alguem no banco.
  const Combatant *c = em(lado, pos);
  if (c && !c->fainted()) return false;
  for (uint8_t i = 0; i < n[lado]; i++) if (podeEntrar(lado, i)) return true;
  return false;
}

bool Dupla::substitui(uint8_t lado, uint8_t pos, uint8_t idx) {
  if (lado > 1 || pos > 1 || !podeEntrar(lado, idx)) return false;
  entra(lado, pos, idx);
  arrumaCampo();
  return true;
}

bool Dupla::substituiProximo(uint8_t lado, uint8_t pos) {
  for (uint8_t i = 0; i < n[lado]; i++)
    if (podeEntrar(lado, i)) return substitui(lado, pos, i);
  return false;
}
