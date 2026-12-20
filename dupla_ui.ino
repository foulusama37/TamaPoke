// A TELA DA BATALHA EM DUPLA (leva 92). A logica e de dupla.cpp; isto so
// conta o que ela resolveu e pergunta ao jogador.
//
// Fica ATRAS de bt.open (com bt.dupla ligado): tudo no jogo que pergunta "ha
// combate aberto?" (a fome que para, a casa que nao se desenha) continua
// certo sem saber que existe a dupla. battleTick / renderBattle / battleTap
// desviam para ca logo na primeira linha.
//
// bt.b NAO e o combate aqui (o combate e dp.d): e um ESPELHO, para o cartao
// de golpe, a caixa de frases e as fichas de campo do 1x1 servirem iguais.
// dpEspelha() poe nele o campo da dupla e, em side[], quem pega e quem leva.

DuplaUi dp;
static PmdMon dpSpr[2][2];
static int16_t dpSprDe[2][2] = { { -1, -1 }, { -1, -1 } };  // indice do time carregado
static int16_t dpCara[2][2] = { { -1, -1 }, { -1, -1 } };   // dpChaveDe() do desenho carregado

// Onde cada um pisa. Os rivais ao fundo, menores; os meus na frente. E em
// cada lado um esta mais PERTO DA CAMERA que o outro, como no Anil
// (pbBattlerPosition: 16 px): nos dois lados e o da DIREITA, que pisa mais
// abaixo e desenha-se por cima (ver DP_ORDEM). Pedido do dono, 2026-12-15;
// "atras" para ele e mais longe do INIMIGO, nao da camera.
static const int16_t DP_CX[2][2] = { { 128, 218 }, { 296, 370 } };
static const int16_t DP_CHAO[2][2] = { { 290, 306 }, { 164, 182 } };
// A mesma razao do 1x1 (0,69) entre o de costas e o de frente, encolhidos
// para caberem dois de cada lado.
#define DP_K_MEU 0.72f
#define DP_K_RIVAL 0.50f
// As plaquinhas de PS: x, y de cada uma.
#define DP_PLACA_W 150
#define DP_PLACA_H 30
static const int16_t DP_PLACA[2][2][2] = { { { 276, 222 }, { 290, 256 } },
                                           { { 82, 62 }, { 94, 96 } } };
// Onde se toca para escolher o alvo: a caixa de cada rival.
// O botao da bolsa (cura e bolas, como no 1x1), por baixo das minhas placas e a direita do cartao.
#define DP_BOLSA_X 400
#define DP_BOLSA_Y 322
#define DP_BOLSA_R 26
// O da troca: no mesmo lugar e com o mesmo desenho do 1x1.
#define DP_TROCA_X 50
#define DP_TROCA_Y 316
#define DP_TROCA_R 27
static const int16_t DP_TOQUE[2][4] = { { 236, 70, 332, 200 }, { 333, 70, 440, 200 } };
// E o parceiro de quem escolhe, quando o golpe tambem serve nele (Cede Paso,
// Pulso Cura...). So um dos dois esta em jogo de cada vez: podem cruzar-se.
static const int16_t DP_TOQUE_MEU[2][4] = { { 52, 178, 196, 330 }, { 150, 178, 272, 338 } };

// Do fundo para a frente: DU2_POS de cada um.
static const uint8_t DP_ORDEM[4] = { DU2_POS(1, 0), DU2_POS(1, 1), DU2_POS(0, 0), DU2_POS(0, 1) };

// O meu lado e o do outro, e em que metade da tela se ve o lado `l` (0 =
// embaixo). Contra a maquina sao 0, 1 e `l`.
static inline uint8_t dpEle() { return (uint8_t)(dp.eu ^ 1); }
static inline uint8_t dpT(uint8_t l) { return (uint8_t)(l ^ dp.eu); }

static const Combatant *dpVisto(uint8_t l, uint8_t p) {
  int8_t i = dp.idxVisto[l][p];
  return i < 0 ? nullptr : &dp.d.time[l][i];
}

// O espelho: o campo da dupla em bt.b, com `a` em side[lado dele] e `t` no
// outro. E so para as frases e o cartao, que leem bt.b.side[bt.acting].
static void dpEspelha(uint8_t a, uint8_t t) {
  bt.b = dp.d.b;
  bt.b.isTrainer = dp.vs;
  if (a == DU2_NINGUEM) return;
  uint8_t l = DU2_LADO(a);
  bt.acting = l;
  if (const Combatant *c = dp.d.em(l, DU2_PPOS(a))) bt.b.side[l] = *c;
  if (t != DU2_NINGUEM)
    if (const Combatant *c = dp.d.em(DU2_LADO(t), DU2_PPOS(t))) bt.b.side[l ^ 1] = *c;
}

// A especie que se VE de alguem que entra: a da Ilusion, se a traz. Nao a
// de um Ditto ja transformado (primeiro ve-se o Ditto).
static int16_t dpDexDe(const Combatant &c) {
  return c.illusion && c.ilusDex > 0 ? c.ilusDex : c.dex;
}
// E a de quem ja la esta. A logica resolve o golpe inteiro de uma vez; a
// cara falsa so cai quando a tela troca o desenho (dpCara).
static bool dpDisfarce(uint8_t l, uint8_t p) {
  return dpCara[l][p] >= 20000 && dpCara[l][p] < 30000;
}
static int16_t dpDexVisto(uint8_t l, uint8_t p, const Combatant &c) {
  if (dpDisfarce(l, p)) return (int16_t)((dpCara[l][p] - 20000) / 2);
  return dp.cru[l][p] ? dpDexDe(c) : c.pareceDex();
}

// Que cara tem agora: -1 = a sua; senao a de quem copiou (Transformacao) ou
// a da forma de combate. As mesmas contas do btSyncFoeSprite.
static int16_t dpChaveDe(const Combatant &c) {
  if (c.isMega() && !c.transformed) return (int16_t)(10000 + c.megaIdx * 2 + (c.shiny ? 1 : 0));
  return c.transformed ? c.asDex : btClaveVisual(c);
}

static void dpCarregaSprite(uint8_t l, uint8_t p) {
  int8_t i = dp.idxVisto[l][p];
  if (i < 0) { dpSpr[l][p].unload(); dpSprDe[l][p] = -1; return; }
  const Combatant &c = dp.d.time[l][i];
  // (uma mega que volta a entrar ja entra mega: nao ha o que revelar)
  const int16_t cara = dp.cru[l][p] && !c.isMega() && !c.illusion ? (int16_t)-1 : dpChaveDe(c);
  if (dpSprDe[l][p] == i && dpCara[l][p] == cara) return;
  dpSpr[l][p].unload();
  if (c.isMega() && !c.transformed) dpSpr[l][p].loadMega(c.megaIdx, c.shiny);
  else if (cara < 0) btCargaPropio(dpSpr[l][p], c);
  else if (c.transformed) {
    int16_t fr = formRow(c.asDex, c.form);
    if (fr >= 0) dpSpr[l][p].loadForm(fr);
    else dpSpr[l][p].load(c.asDex, c.shiny, c.sexo == 1);
  } else btCargaVisual(dpSpr[l][p], c);
  dpSprDe[l][p] = i;
  dpCara[l][p] = cara;
}
int16_t dpEspecieNaTela(uint8_t l, uint8_t p) {
  const Combatant *c = dpVisto(l, p);
  return c ? dpDexVisto(l, p, *c) : (int16_t)-1;
}
int16_t dpDesenhoDe(uint8_t l, uint8_t p) { return dpSpr[l][p].loaded ? dpSprDe[l][p] : (int16_t)-1; }
// Relê o sprite mesmo que o indice seja o mesmo (quem esta la mudou).
void dpRecarregaSprite(uint8_t l, uint8_t p) {
  dpSprDe[l][p] = -1;
  dpCarregaSprite(l, p);
}

// Os que mudaram de cara durante a acao que se acabou de contar.
static void dpRefazCaras() {
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++)
      if (dp.idxVisto[l][p] >= 0 && dp.hpVisto[l][p] != 0xFFFF) dpCarregaSprite(l, p);
}

// A tela passa a mostrar o que a logica tem naquela posicao.
static void dpSincroniza(uint8_t l, uint8_t p) {
  dp.idxVisto[l][p] = dp.d.campo[l][p];
  const Combatant *c = dpVisto(l, p);
  dp.hpVisto[l][p] = c ? c->hp : 0;
  dp.esc[l][p] = 0;
  dp.escSome[l][p] = false;
  dp.cru[l][p] = true;
  dpCarregaSprite(l, p);
  if (l == 1 && !dp.vs && c && c->valid()) pet.markSeen(dpDexDe(*c));
}

// ------------------------------------------------------------ o meu time

// O principal vive no Pet; os outros, no StoredMon. E o mesmo montagem do
// battleStart, que ainda o faz em linha.
static Combatant dpDoPrincipal() {
  Combatant c;
  c.geneHp = pet.geneHp; c.geneAtk = pet.geneAtk; c.geneDef = pet.geneDef;
  c.geneSpa = pet.geneSpa; c.geneSpd = pet.geneSpd; c.geneSpe = pet.geneSpe;
  c.trHp = pet.trHp; c.trAtk = pet.trAtk; c.trDef = pet.trDef;
  c.trSpa = pet.trSpa; c.trSpd = pet.trSpd; c.trSpe = pet.trSpe;
  c.bond = pet.bond;
  c.init(pet.speciesId, pet.battleLevel(), pet.shiny, pet.form);
  c.sexo = (pet.speciesId >= 1 && pet.speciesId <= DEX_COUNT &&
            DEX_TBL[pet.speciesId].femPct == 255) ? 2 : (pet.female ? 1 : 0);
  c.ability = pet.ability;
  pet.ppSync();
  btAplicaGolpes(c, pet.ppMove, pet.ppLeft, pet.movesPicked);
  pet.hpSync();
  if (pet.hpLeft > 0 && pet.hpLeft <= c.hpMax) c.hp = pet.hpLeft;
  c.item = pet.heldItem;
  return c;
}

static Combatant dpSelvagem(int16_t dex, uint16_t nv, bool shiny = false) {
  Combatant c;
  c.init(dex, nv, shiny, formForRegion(dex, pet.region, (uint8_t)random(100)));
  c.rollSexo();
  const uint16_t *a = ABIL_OF[dex];
  c.ability = (a[1] && random(2)) ? a[1] : (a[0] ? a[0] : a[1]);
  c.item = btFoeItem(dex, -1, 0);
  return c;
}

// Quantos do time estao de pe. A dupla pede dois.
uint8_t duplaMeusDePe() { return pet.teamDePe(); }

// De um treinador nao se foge.
static bool dpDeTreinador() { return dp.vs || dp.tr >= 0; }

// Mais um bicho do treinador `tr`: o mesmo sorteio do 1x1, que le bt.trainer.
static bool dpSorteiaDe(int8_t tr, int16_t &d, uint16_t &nv) {
  int8_t t0 = bt.trainer, g0 = bt.gymTr;
  bt.trainer = tr;
  bt.gymTr = -1;
  btSorteaDelCamino(d, nv);
  bt.trainer = t0;
  bt.gymTr = g0;
  return d > 0;
}

// "FULANO manda X!" / "um X selvagem!", conforme quem desafia.
static void dpFraseRival(int8_t idx) {
  if (idx < 0) { bt.msg[0] = 0; return; }
  const char *nome = dexName(dpDexDe(dp.d.time[dpEle()][idx]));   // como entra, nao como fica
  if (dp.vs)
    snprintf(bt.msg, sizeof(bt.msg), T(S_BM_FOE_SENDS), nome);
  else if (dpDeTreinador())
    snprintf(bt.msg, sizeof(bt.msg), T(S_BM_SENDS),
             trainerAt((uint8_t)dp.tr).name, nome);
  else
    snprintf(bt.msg, sizeof(bt.msg), T(S_BM_WILD_APPEARED), nome);
}

// Quem esta em pista agora viu quem esta em pista do outro lado.
static void dpMarcaQuemViu() {
  if (dp.vs) return;               // entre placas ninguem ganha EXP
  for (uint8_t r = 0; r < 2; r++) {
    if (dp.d.campo[1][r] < 0) continue;
    for (uint8_t p = 0; p < 2; p++)
      if (dp.d.campo[0][p] >= 0 && dp.d.vivo(0, p))
        dp.viu[dp.d.campo[1][r]] |= (uint8_t)(1u << dp.d.campo[0][p]);
  }
}

// Caiu um rival: EXP inteira e EV a cada um dos meus que o enfrentou e
// ainda esta de pe; aos outros, a quarta parte de sempre.
// `fora`: huecos que nao levam nem o quarto (o que se acabou de capturar).
static void dpCobraExp(uint8_t idxRival, uint8_t fora = 0) {
  const Combatant &r = dp.d.time[1][idxRival];
  const uint32_t e = Pet::expFromFoe(r.dex, r.level);
  const uint8_t ev = Pet::evYieldOf(r.dex);
  uint8_t huecos = 0;
  for (uint8_t i = 0; i < dp.d.n[0]; i++) {
    if (!(dp.viu[idxRival] & (1u << i)) || dp.d.time[0][i].fainted()) continue;
    const uint8_t s = dp.slotDe[i];
    pet.gainExpOf(s, e);
    pet.gainEVOf(s, ev, 1);
    dp.expDe[i] += e;
    huecos |= (uint8_t)(1u << s);
  }
  if (!huecos) return;      // cairam todos juntos: ninguem ficou para ganhar
  pet.teamShareExpMask(e, (uint8_t)(huecos | fora));
  dp.expResto += e / 4 ? e / 4 : 1;
}

// O premio. Selvagens: o que cada um trazia e uma tirada do combate.
// Duas pessoas (trainerDuo): uma tirada rica por cada uma, a gorjeta de bola de
// sempre e uma BOLA ESPECIAL garantida, que fora do premio diario nao se
// ganha em lado nenhum: e o que faz valer enfrentar dois ao mesmo tempo.
static void dpCobraPremio() {
  uint8_t k = 0;
  auto poe = [&](uint8_t id) { if (id && k < 4) dp.premio[k++] = id; };
  if (dpDeTreinador()) {
    poe(pet.giveBallX());
    poe(pet.giveBall(pet.badges >= 4 ? 1 : 0));
    for (uint8_t i = 0; i < 2; i++) poe(pet.rollBattleDrop(true));
  } else {
    for (uint8_t i = 0; i < dp.d.n[1]; i++) {
      const uint8_t it = dp.d.time[1][i].item;
      // so se ainda traz O SEU (um Trapicheo deixou la um dos meus)
      if (it != IT_NONE && it == dp.itemIni[1][i] && pet.bag[it] < 99) {
        pet.bag[it]++;
        poe(it);
      }
    }
    poe(pet.rollBattleDrop(false));
  }
}

static void dpDiz(uint32_t ms) {
  dp.ate = millis() + ms;
}

// Quem entrou ja se viu como e. Se a logica o transformou ao entrar
// (Impostor), agora muda de cara e diz-se. true = ha uma frase no ar.
static bool dpMostraEntrados() {
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      const Combatant *c = dpVisto(l, p);
      if (!c || !dp.cru[l][p]) continue;
      dp.cru[l][p] = false;
      dpCarregaSprite(l, p);
      if (!c->transformed) continue;
      snprintf(bt.msg, sizeof(bt.msg), T(S_BM_TRANSFORMED_INTO), dexName(c->dex),
               dexName(c->asDex));
      dpDiz(1100);
      return true;
    }
  return false;
}

// O estado da tela ao abrir um combate (os dois: contra a maquina e entre
// placas). Antes de dp.d.start().
static void dpZeraTela() {
  dp.expResto = 0;
  dp.mira = DU2_NINGUEM;
  dp.guardado = false;
  dp.capturado = 0;
  dp.ronda = 0;
  dp.meio = false;
  dp.megaPos = DU2_NINGUEM;
  dp.anim = false;
  dp.animPend = 0;
  dp.golpeN = 0;
  dp.evI = 0;
  dp.animEv = false;
  dp.relevo = false;
  dp.forcado[0] = dp.forcado[1] = false;
  dp.cruzaLado = DU2_NINGUEM;
  memset(dp.premio, 0, sizeof(dp.premio));
  for (uint8_t l = 0; l < 2; l++) dp.vsQuem[l] = dp.vsEntra[l][0] = dp.vsEntra[l][1] = -1;
}

// E depois dele: os quatro na tela, e o resto do jogo (que so sabe de bt.open).
static void dpAbreTela(int8_t bg) {
  dp.on = true;
  dp.fase = DF_INTRO;
  dp.passo = 0;
  dp.vez = 0;
  dp.sel[0] = dp.sel[1] = 0;
  dp.caindo = dp.tremendo = DU2_NINGUEM;
  dp.abertoEm = millis();
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      dpSprDe[l][p] = -1;
      dpSincroniza(l, p);
      dp.entrouEm[l][p] = 0;
    }
  bt.dupla = true;
  bt.gym = bt.trainer = bt.gymTr = -1;
  bt.rematch = false;
  bt.caught = false;
  bt.foeInBall = false;
  bt.anim = false;
  bt.animFim = 0;
  bt.fxType = T_NONE;
  bt.fxSup = 0xFF;
  bt.fxMove = 0;
  bt.hpPend = 0;
  bt.sel = 0;
  bt.itemPick = 0;
  // BP_MSG o combate inteiro: os comandos de teste do 1x1 (THROW...) so
  // agem em BP_CHOOSE e aqui nao tem de agir.
  bt.phase = BP_MSG;
  bt.bg = bg;
  bgImg.load((uint8_t)bt.bg);
  dp.d.b.entorno = bgEntorno(bt.bg);       // Camuflaje, Poder Secreto
  dpEspelha(DU2_NINGUEM, DU2_NINGUEM);
  bt.open = true;
  bt.startedAt = millis();
}

// Dois rivais contra os dois primeiros do time: selvagens, ou de um par de
// uma classe de duas pessoas (tr). false = nao abriu (ovo, principal sem condicao,
// ou so um de pe).
bool duplaStart(int16_t dexA, uint16_t nvA, int16_t dexB, uint16_t nvB,
                int8_t tr, bool shA, bool shB) {
  if (bt.open || pet.isEgg() || !pet.canBattle()) return false;
  if (dexA < 1 || dexA > DEX_COUNT || dexB < 1 || dexB > DEX_COUNT) return false;
  if (duplaMeusDePe() < 2) return false;
  const bool deTr = tr >= 0;

  static Combatant meus[DU2_TIME], deles[DU2_TIME];
  uint8_t n = 0;
  // O principal primeiro, depois os outros na ordem dos huecos.
  meus[n] = dpDoPrincipal();
  dp.slotDe[n++] = pet.mainSlot;
  for (uint8_t i = 0; i < TEAM_SLOTS && n < DU2_TIME; i++) {
    if (btIsMain(i) || !pet.team[i].used() || pet.team[i].hpLeft == 0) continue;
    meus[n] = btFromSlot(i);
    dp.slotDe[n++] = i;
  }
  const uint8_t dePe = n;
  // Os caidos atras: nao entram, mas um Revivir levanta-os.
  for (uint8_t i = 0; i < TEAM_SLOTS && n < DU2_TIME; i++) {
    if (btIsMain(i) || !pet.team[i].used() || pet.team[i].hpLeft) continue;
    meus[n] = btFromSlot(i);
    meus[n].hp = 0;
    dp.slotDe[n++] = i;
  }
  // O bicho de um treinador e dos tipos da classe dele (ver battleStart).
  if (deTr)
    for (int16_t *x : { &dexA, &dexB }) {
      int16_t d; uint16_t v;
      if (!trainerUsa((uint8_t)tr, *x) && dpSorteiaDe(tr, d, v)) *x = d;
    }
  deles[0] = dpSelvagem(dexA, nvA, shA && !deTr);
  deles[1] = dpSelvagem(dexB, nvB, shB && !deTr);
  uint8_t nr = 2;
  // O segundo bicho de cada um so se o teu time aguenta: com dois ou tres de
  // pe e 2 contra 2; com quatro ou mais, cada pessoa traz outro (as Gemeas
  // nao: sao um cada, `duo` = 1).
  if (deTr && trainerAt((uint8_t)tr).duo > 1 && dePe >= 4)
    for (uint8_t i = 0; i < 2; i++) {
      int16_t d; uint16_t v;
      if (!dpSorteiaDe(tr, d, v)) break;
      deles[nr++] = dpSelvagem(d, v);
    }

  dp.tr = deTr ? tr : (int8_t)-1;
  for (uint8_t i = 0; i < DU2_TIME; i++) {
    dp.itemIni[0][i] = i < n ? meus[i].item : 0;
    dp.itemIni[1][i] = i < nr ? deles[i].item : 0;
    dp.viu[i] = 0;
    dp.expDe[i] = 0;
    dp.nvAntes[i] = i >= n ? 0 : btIsMain(dp.slotDe[i]) ? pet.level()
                                 : Pet::levelOf(pet.team[dp.slotDe[i]]);
  }
  dp.vs = false;
  dp.eu = 0;
  bt.pvp = false;
  dpZeraTela();
  dp.d.start(meus, n, deles, nr);
  dp.d.b.isTrainer = deTr;
  dpMarcaQuemViu();
  dpAbreTela(deTr ? (int8_t)bgPick(CITY_BGS, (uint32_t)random(1000)) : bgForWild(dexA));
  pet.travaCaido = true;
  musicPlay(deTr ? MUS_TRAINER : MUS_WILD);
  cryPlay((uint16_t)dpDexDe(dp.d.time[1][0]));
  dpFraseRival(0);
  dpDiz(1300);
  return true;
}

void encontroAbre(int16_t d, uint16_t nv, bool shiny, int8_t tr,
                  int16_t d2, uint16_t nv2, bool shiny2) {
  if (d2 > 0 && duplaStart(d, nv, d2, nv2, tr, shiny, shiny2)) return;
  battleStart(d, nv, -1, shiny, tr);
}

// Devolve ao Pet o que sobrou de cada um: PS, PP e o objeto que se comeu. A
// EXP ja entrou com cada rival que caiu, e o premio ao ganhar.
static void duplaClose() {
  if (dp.vs) return;             // entre placas fecha a pvpFecha, e nada volta ao time
  pet.travaCaido = false;
  for (uint8_t i = 0; i < dp.d.n[0]; i++) {
    const Combatant &c = dp.d.time[0][i];
    uint8_t s = dp.slotDe[i];
    const uint8_t ini = dp.itemIni[0][i];
    if (ini != IT_NONE && c.itemComido == ini && c.item != ini) {
      if (btIsMain(s)) pet.heldItem = 0;
      else pet.team[s].item = 0;
    }
    if (btIsMain(s)) {
      btGuardaGolpes(c, pet.ppMove, pet.ppLeft);
      pet.hpLeft = c.hp;
    } else {
      StoredMon &m = pet.team[s];
      uint16_t tope = hpAtLevelForm(m.species, Pet::levelOf(m), m.trHp, m.form);
      m.hpLeft = (tope && c.hp > tope) ? tope : c.hp;
      btGuardaGolpes(c, m.moves, m.ppLeft);
    }
  }
  pet.hpSync();
  pet.afterBattle(pet.hpLeft);
  pet.huntUntil = millis() + HUNT_COOLDOWN_MS;
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      dpSpr[l][p].unload();
      dpSprDe[l][p] = -1;
    }
  const int16_t capturado = dp.capturado;
  dp.capturado = 0;
  dp.on = false;
  bt.dupla = false;
  bt.open = false;
  bt.caught = false;
  bt.foeInBall = false;
  bt.bg = -1;
  bt.msg[0] = 0;
  bt.phase = BP_INTRO;
  bt.b = Battle();
  monFor = -2;
  bgImg.unload();
  musicStop();
  // Capturar abre a ficha dele, como no 1x1 (battleClose).
  if (capturado > 0) openDexEntry(capturado);
}

// Para os testes e para quem fecha tudo a forca.
void duplaAborta() {
  if (dp.on && dp.vs) pvpFecha();
  else if (dp.on) duplaClose();
}

// ------------------------------------------------------------ a ronda

static bool dpRivaisVivos(uint8_t &um) {
  uint8_t k = 0;
  for (uint8_t p = 0; p < 2; p++)
    if (dp.d.vivo(dpEle(), p)) { um = p; k++; }
  return k == 2;
}

// Os rivais escolhem e a fila arranca com quem tiver escolhido.
static void dpVsManda();
static void dpVsRepoe();
static void dpVsRepoeMeu();
static void dpVsRelevo(uint8_t l, uint8_t p);
static void dpVsRelogio();
static void dpComecaRonda() {
  if (dp.vs) { dpVsManda(); return; }      // falta a jogada da outra placa
  for (uint8_t p = 0; p < 2; p++) dp.d.escolheIA(1, p);
  dp.d.iniciaRonda();
  dp.ronda++;
  bt.phase = BP_MSG;
  dp.fase = DF_PROX;
  dp.ate = millis();
}

// Abre o cartao para o proximo dos meus que ainda nao escolheu. Sem mais
// ninguem para escolher, a ronda comeca.
static void dpAbreEscolha() {
  dpMarcaQuemViu();
  for (uint8_t p = 0; p < 2; p++) {
    if (!dp.d.vivo(dp.eu, p) || dp.d.escolheu[dp.eu][p]) continue;
    const Combatant &c = *dp.d.em(dp.eu, p);
    // A meio de um golpe nao ha menu, como no 1x1 e no Anil: nem golpe, nem
    // bolsa, nem troca. O alvo e o que ja tinha.
    dp.forcado[p] = c.lockTurns || c.recharging || c.chargingMove != 0xFFFF || c.bideTurns;
    if (dp.forcado[p]) {
      dp.d.escolhe(dp.eu, p, dp.sel[p], dp.d.alvo[dp.eu][p]);
      continue;
    }
    dp.vez = p;
    if (c.encoreTurns && c.encoreSlot < c.nMoves) dp.sel[p] = c.encoreSlot;   // Encore: ja esta decidido
    if (dp.sel[p] >= c.nMoves) dp.sel[p] = 0;
    uint8_t r = 0;
    dpRivaisVivos(r);
    dpEspelha(DU2_POS(dp.eu, p), DU2_POS(dpEle(), dp.d.vivo(dpEle(), p) ? p : r));
    bt.sel = dp.sel[p];
    bt.msg[0] = 0;
    dp.fase = DF_ESCOLHE;
    bt.phase = BP_MSG;
    return;
  }
  dpComecaRonda();
}

// ------------------------------------------------------------ a captura

// Ainda nenhum dos meus escolheu nesta ronda?
static bool dpPrimeiraEscolha() {
  for (uint8_t p = 0; p < 2; p++) if (dp.d.escolheu[dp.eu][p] && !dp.forcado[p]) return false;
  return true;
}
// A aba das bolas: so de selvagens, e antes de alguem escolher (a bola
// gasta a vez dos dois).
bool dpDuasAbas() { return !dpDeTreinador() && dpPrimeiraEscolha(); }

uint8_t dpReservado(uint8_t id) {
  uint8_t k = 0;
  for (uint8_t p = 0; p < 2; p++) if (id && dp.d.item[dp.eu][p] == id) k++;
  return k;
}
uint8_t dpItensPedidos() {
  return (uint8_t)((dp.d.item[dp.eu][0] ? 1 : 0) + (dp.d.item[dp.eu][1] ? 1 : 0));
}

static void dpAbreBolsa() {
  if (dp.vs && !pvpBolsaPode()) { sfxPlay(SFX_DENY); return; }   // "ate 3", e ja foram
  sfxPlay(SFX_TAP);
  btOpenBag();
  dp.fase = DF_BOLSA;
}

bool dpPodeMirar() {
  uint8_t um = DU2_NINGUEM;
  if (dpRivaisVivos(um)) {        // com dois de pe nao ha como mirar
    snprintf(bt.msg, sizeof(bt.msg), T(S_BM_CANT_AIM_TWO));
    sfxPlay(SFX_DENY);
    bt.phase = BP_MSG;
    dp.fase = DF_ESCOLHE;
    dpDiz(1500);
    return false;
  }
  if (um == DU2_NINGUEM) return false;
  dp.mira = um;
  // a conta da bola le side[] do espelho: quem esta na vez contra esse rival
  dpEspelha(DU2_POS(0, dp.vez), DU2_POS(1, um));
  bt.b.turn = (uint16_t)(dp.ronda * 2);    // ballMult conta dois por rodada
  bt.b.winner = 0xFF;
  bt.foeInBall = false;
  bt.caught = false;
  return true;
}

// Um objeto em time[l][i]: serve-lhe? As X, so a quem esta em pista; com
// Embargo em pista nao entra nada (pbCanUseItemOnPokemon? do Anil).
static bool dpItemServe(uint8_t l, uint8_t id, uint8_t i, bool aplicar) {
  if (id == 0 || id >= ITEM_COUNT || i >= dp.d.n[l]) return false;
  Combatant &c = dp.d.time[l][i];
  const bool pista = dp.d.campo[l][0] == (int8_t)i || dp.d.campo[l][1] == (int8_t)i;
  // (a da outra placa diz o objeto por um numero: so cura e as X, como na minha)
  if (dp.vs && (ITEM_TBL[id].pocket != BP_BATTLE ||
                (ITEM_TBL[id].use != IU_BATTLER && ITEM_TBL[id].use != IU_POKEMON))) return false;
  if (ITEM_TBL[id].use == IU_BATTLER && !pista) return false;
  if (pista && c.embargoTurns) return false;
  return btItemNoCombatente(c, id, aplicar);
}

// Chegou a vez do objeto: gasta-se agora, e so se fizer alguma coisa.
static void dpUsaItem() {
  const uint8_t id = dp.ac.item, i = dp.ac.itemEm, l = DU2_LADO(dp.ac.ator);
  const Combatant &c = dp.d.time[l][i < dp.d.n[l] ? i : 0];
  // Entre placas as duas chegam aqui na mesma altura da fila e aplicam igual;
  // gasta-se da COPIA da bolsa, e so da minha.
  const bool tem = dp.vs ? pvpPodeUsarItem(pvpRegras, pvpL[l]) : pet.bag[id] > 0;
  if (tem && dpItemServe(l, id, i, true)) {
    if (!dp.vs) pet.spendItem(id);
    else {
      pvpL[l].itensUsados++;
      if (l == dp.eu && pvpBolsa[id]) pvpBolsa[id]--;
    }
    snprintf(bt.msg, sizeof(bt.msg), T(l == dp.eu ? S_BM_USED_ON : S_BM_FOE_USED_ON), itemName(id),
             dexName(c.pareceDex()));
    sfxPlay(SFX_EAT);
    for (uint8_t p = 0; p < 2; p++)
      if (dp.idxVisto[l][p] == (int8_t)i && dp.hpVisto[l][p] != 0xFFFF) dp.hpVisto[l][p] = c.hp;
  } else {
    snprintf(bt.msg, sizeof(bt.msg), T(S_BM_BUT_IT_FAILED));
  }
  dp.fase = DF_DIZ;
  dpDiz(1000);
}

static uint8_t dpOcupados() {
  uint8_t m = 0;
  for (uint8_t i = 0; i < TEAM_SLOTS; i++) if (pet.team[i].used()) m |= (uint8_t)(1u << i);
  return m;
}

// Ficou na bola: a EXP dele (Anil, GAIN_EXP_FOR_CAPTURE), e a batalha
// esta ganha. Se nao houve onde o guardar, foi-se embora: sem EXP dele, mas
// o outro caiu e a vitoria conta.
static void dpCapturou() {
  dp.guardado = true;
  dp.capturado = bt.b.side[BT_FOE].dex;
  const uint8_t novo = (uint8_t)(dpOcupados() & ~dp.ocupados);
  if (bt.b.winner == BT_PLAYER) dpCobraExp((uint8_t)dp.d.campo[1][dp.mira], novo);
  dp.d.over = true;
  dp.d.winner = BT_PLAYER;
  pet.winWild();
  dpCobraPremio();
}

static void dpTickBola(uint32_t now) {
  if (bt.phase == BP_CAUGHT && !dp.guardado) dpCapturou();
  if (btCaptureTick(now)) return;
  if (bt.phase == BP_END) {
    bt.phase = BP_MSG;
    bt.msg[0] = 0;
    dp.fase = DF_VITORIA;
    return;
  }
  // Falhou (soltou-se, ou estava escondido): a bola gastou a vez dos meus
  // dois, e so o rival joga a ronda.
  if ((int32_t)(now - bt.until) < 0) return;
  bt.msg[0] = 0;
  dpComecaRonda();
}

// O golpe que o cartao esta mostrando, de quem esta na vez.
static uint16_t dpGolpeMarcado() {
  const Combatant *c = dp.d.em(dp.eu, dp.vez);
  if (!c) return MOVE_STRUGGLE;
  if (bt.b.debeForcejear(dp.eu) || dp.sel[dp.vez] >= c->nMoves) return MOVE_STRUGGLE;
  return c->moves[dp.sel[dp.vez]];
}

// O golpe marcado tambem serve no parceiro, e ha parceiro?
static bool dpAlvoParceiro() {
  return Dupla::ajudaParceiro(dpGolpeMarcado()) && dp.d.vivo(dp.eu, dp.vez ^ 1);
}

static void dpConfirma(uint8_t alvo) {
  dp.d.escolhe(dp.eu, dp.vez, dp.sel[dp.vez], alvo);
  dpVsRelogio();
  sfxPlay(SFX_TAP);
  dpAbreEscolha();
}

// Ha alguem no chao que a tela ainda mostra de pe? Devolve o DU2_POS.
static uint8_t dpCaidoPorMostrar() {
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      const Combatant *c = dpVisto(l, p);
      if (c && c->fainted() && dp.hpVisto[l][p] != 0xFFFF) return DU2_POS(l, p);
    }
  return DU2_NINGUEM;
}

// Poe as barras no valor de verdade (o que ainda nao foi mostrado).
static void dpSoltaBarras() {
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      const Combatant *c = dpVisto(l, p);
      if (c && dp.hpVisto[l][p] != 0xFFFF) dp.hpVisto[l][p] = c->hp;
    }
}

// Um desmaio de cada vez; sem mais nenhum, segue para `proxima`.
static void dpDepoisDe(uint8_t proxima) {
  dpRefazCaras();
  dp.tremendo = DU2_NINGUEM;
  dpSoltaBarras();
  uint8_t c = dpCaidoPorMostrar();
  if (c != DU2_NINGUEM) {
    const Combatant *q = dpVisto(DU2_LADO(c), DU2_PPOS(c));
    dp.caindo = c;
    dp.passo = proxima;
    if (DU2_LADO(c) == 1 && !dp.vs) dpCobraExp((uint8_t)dp.idxVisto[1][DU2_PPOS(c)]);
    snprintf(bt.msg, sizeof(bt.msg), T(S_BM_FAINTED), dexName(q->pareceDex()));
    cryPlay((uint16_t)dpDexDe(*q));
    dp.fase = DF_CAI;
    dpDiz(900);
    return;
  }
  dp.caindo = DU2_NINGUEM;
  bt.msg[0] = 0;
  dp.fase = proxima;
  dp.ate = millis();
}

// Cambio de Banda: a tela troca os dois de lugar, com tudo o que cada um traz.
static void dpCruza(uint8_t l) {
  std::swap(dp.idxVisto[l][0], dp.idxVisto[l][1]);
  std::swap(dp.hpVisto[l][0], dp.hpVisto[l][1]);
  std::swap(dp.cru[l][0], dp.cru[l][1]);
  std::swap(dp.esc[l][0], dp.esc[l][1]);
  std::swap(dp.escSome[l][0], dp.escSome[l][1]);
  std::swap(dp.escAt[l][0], dp.escAt[l][1]);
  std::swap(dp.entrouEm[l][0], dp.entrouEm[l][1]);
  std::swap(dpSpr[l][0], dpSpr[l][1]);
  std::swap(dpSprDe[l][0], dpSprDe[l][1]);
  std::swap(dpCara[l][0], dpCara[l][1]);
  if (l == dp.eu) {
    std::swap(dp.sel[0], dp.sel[1]);
    std::swap(dp.forcado[0], dp.forcado[1]);
  }
  dp.ac.ator ^= 1;
  dp.animDe = dp.ac.ator;
  dp.cruzaLado = l;
  dp.cruzaAt = millis();
}

// Conta o impacto dp.impI: a barra desse alvo cai, ele treme, e a frase da
// eficacia (ou de por que nao entrou).
static void dpImpacto() {
  const DuplaImpacto &im = dp.ac.imp[dp.impI];
  const HitResult &r = im.r;
  uint8_t tl = DU2_LADO(im.alvo), tp = DU2_PPOS(im.alvo);
  const Combatant *alvo = dpVisto(tl, tp);
  const Combatant *ator = dpVisto(DU2_LADO(dp.ac.ator), DU2_PPOS(dp.ac.ator));
  bt.acting = DU2_LADO(dp.ac.ator);
  if (ator) bt.b.side[bt.acting] = *ator;
  if (alvo) bt.b.side[bt.acting ^ 1] = *alvo;
  // Um golpe de apoio no PARCEIRO (Aullido, Gota Vital): quem subiu ou se
  // curou foi ele, e as frases falam de side[bt.acting].
  if (r.noParceiro && alvo && ator && r.sideFx == 0) {
    bt.b.side[bt.acting] = *alvo;
    bt.b.side[bt.acting ^ 1] = *ator;
  }
  bt.last = r;
  bt.extraStep = 0;               // a cola de avisos corre em DF_IMPACTO
  if (dp.ac.arrastado != DU2_NINGUEM) bt.last.sideFx = 0;   // (o arrastado diz-se a entrada)
  bt.msg[0] = 0;
  dp.tremendo = DU2_NINGUEM;
  const char *nAlvo = alvo ? dexName(alvo->pareceDex()) : "";
  const char *nAtor = ator ? dexName(ator->pareceDex()) : "";
  if (r.espera) {                 // o Voto que espera pelo do parceiro
    const Combatant *par = dpVisto(DU2_LADO(dp.ac.ator), DU2_PPOS(dp.ac.ator) ^ 1);
    snprintf(bt.msg, sizeof(bt.msg), T(S_BM_WAITING_FOR), nAtor,
             par ? dexName(par->pareceDex()) : "");
    bt.last.sideFx = 0;
  } else if (dp.ac.trocou) {      // Cambio de Banda: na logica ja estao trocados
    const Combatant *par = dpVisto(DU2_LADO(dp.ac.ator), DU2_PPOS(dp.ac.ator) ^ 1);
    if (par) bt.b.side[bt.acting ^ 1] = *par;
    dpCruza(DU2_LADO(dp.ac.ator));
  } else if (btEscudoMsg()) {
  } else if (r.blockedByProtect && r.vasta) {
    snprintf(bt.msg, sizeof(bt.msg), "%s", T(S_BM_WIDE_GUARD));
  } else if (r.blockedByProtect) {
    snprintf(bt.msg, sizeof(bt.msg), T(S_BM_PROTECTED_ITSELF), nAlvo);
  } else if (r.failed) {
    snprintf(bt.msg, sizeof(bt.msg), T(S_BM_BUT_IT_FAILED));
  } else if (r.missed) {
    snprintf(bt.msg, sizeof(bt.msg), T(S_BM_MISSED), nAtor);
  } else {
    if (alvo && dp.hpVisto[tl][tp] != 0xFFFF) dp.hpVisto[tl][tp] = alvo->hp;
    if (r.damage) dp.tremendo = im.alvo;
    // o golpe desfez-lhe a Ilusion: ve-se quem e
    if (alvo && dpDisfarce(tl, tp) && !alvo->illusion) dpCarregaSprite(tl, tp);
    btEffectMsg(r, nAlvo, dp.ac.n > 1);   // pegou mais de um: diz em quem
  }
  dp.fase = DF_IMPACTO;
  dpDiz(bt.msg[0] ? 850 : (r.damage ? 420 : 0));
}

static void dpEntrou(uint8_t l, uint8_t p);
// Entrou por troca, a meio da ronda: depois dele a fila continua.
static void dpEntrouMeio(uint8_t l, uint8_t p) {
  dpMarcaQuemViu();
  dp.meio = true;
  dpEntrou(l, p);
}

// Conta o proximo evento da logica (dp.d.ev). false = nao ha mais.
static bool dpEvento() {
  if (dp.animEv) dp.anim = dp.animEv = false;
  if (dp.evI >= dp.d.nEv) {
    dp.d.limpaEventos();
    dp.evI = 0;
    return false;
  }
  const DuplaEvento &e = dp.d.ev[dp.evI++];
  for (uint8_t q = 0; q < 4; q++)
    if (dp.hpVisto[DU2_LADO(q)][DU2_PPOS(q)] != 0xFFFF) dp.hpVisto[DU2_LADO(q)][DU2_PPOS(q)] = e.hp[q];
  const Combatant *c = e.quem < 4 ? dpVisto(DU2_LADO(e.quem), DU2_PPOS(e.quem)) : nullptr;
  const char *nome = c ? dexName(c->pareceDex()) : "";
  bt.msg[0] = 0;
  uint32_t dura = 900;
  static const StrId SIGUE[] = { S_BM_SUN_GOES_ON, S_BM_RAIN_GOES_ON, S_BM_SAND_GOES_ON, S_BM_HAIL_GOES_ON };
  static const StrId FIMC[] = { S_BM_SUN_FADED, S_BM_RAIN_STOPPED, S_BM_SAND_SUBSIDED, S_BM_HAIL_STOPPED };
  static const StrId FIMS[] = { S_BM_ELEC_GONE, S_BM_GRASS_GONE, S_BM_MIST_GONE, S_BM_PSY_GONE };
  static const StrId CULPA[] = { S_BM_THE_HOLD, S_BM_THE_CURSE, S_BM_ITS_BURN, S_BM_POISON,
                                 S_BM_THE_SEED, S_BM_THE_SANDSTORM, S_BM_THE_HAIL,
                                 S_BM_THE_SEA_OF_FIRE, S_BM_THE_WEATHER };
  static const StrId FIML[] = { S_BM_RAINBOW_GONE, S_BM_SEA_GONE, S_BM_SWAMP_GONE };
  static_assert(sizeof(CULPA) / sizeof(CULPA[0]) == DC_OUTRO + 1, "falta a frase de alguma causa");
  switch (e.tipo) {
    case DE_ABIL:
      snprintf(bt.msg, sizeof(bt.msg), T(S_BM_ABILITY), nome, abilName(e.arg));
      if (const char *g = btGolpeDoCampo(e.arg)) {     // um terreno: com a animacao dele
        for (uint16_t m = 1; m < MOVE_COUNT; m++)
          if (!strcmp(MOVE_TBL[m].name, g)) {
            dp.anim = animMove.load(m, MOVE_TBL[m].name, DU2_LADO(e.quem) == dpEle());
            break;
          }
        if (dp.anim) {
          dp.animTela = dpEhMosaico();
          dp.animDe = e.quem;
          dp.animEv = true;
          dp.animAt = millis();
          if ((uint32_t)animMove.nq * 50 > dura) dura = (uint32_t)animMove.nq * 50;
        }
      }
      break;
    case DE_CLIMA: snprintf(bt.msg, sizeof(bt.msg), "%s", T(SIGUE[e.arg - 1])); break;
    case DE_CLIMAFIM: snprintf(bt.msg, sizeof(bt.msg), "%s", T(FIMC[e.arg - 1])); break;
    case DE_SUELOFIM: snprintf(bt.msg, sizeof(bt.msg), "%s", T(FIMS[e.arg - 1])); break;
    case DE_LADOFIM: snprintf(bt.msg, sizeof(bt.msg), "%s", T(FIML[e.arg])); break;
    case DE_DANO: snprintf(bt.msg, sizeof(bt.msg), T(S_BM_IS_HURT_BY), nome, T(CULPA[e.arg])); break;
    case DE_CURA:
      if (e.arg) snprintf(bt.msg, sizeof(bt.msg), T(S_BM_RESTORED_HP), nome, itemName((uint8_t)e.arg));
      else snprintf(bt.msg, sizeof(bt.msg), T(S_BM_RESTORED_HP_2), nome);
      break;
    case DE_SONO: snprintf(bt.msg, sizeof(bt.msg), T(S_BM_FELL_ASLEEP), nome); break;
    case DE_ENCORE: snprintf(bt.msg, sizeof(bt.msg), T(S_BM_ENCORE_ENDED), nome); break;
    case DE_DESEJO: snprintf(bt.msg, sizeof(bt.msg), T(S_BM_WISH_CAME_TRUE), nome); break;
    case DE_CONTA: snprintf(bt.msg, sizeof(bt.msg), T(S_BM_PERISH_COUNT_FELL_TO), nome, (unsigned)e.arg); break;
    case DE_FUTURO: snprintf(bt.msg, sizeof(bt.msg), T(S_BM_TOOK_THE_FUTURE_SIGHT), nome); break;
    default: break;
  }
  dpDiz(dura);
  return true;
}

static bool dpEntrouGolpe(const HitResult &r) {
  return !r.missed && !r.failed && !r.blockedByProtect && !r.charging && !r.espera;
}
// O golpe que se ve e ouve. Dois Votos juntos sao o do tipo que resultou.
static uint16_t dpMvDaVez() {
  if (dp.ac.n && dp.ac.imp[0].r.combo) {
    const uint8_t tc = dp.ac.imp[0].r.combo;
    for (uint16_t m = 1; m < MOVE_COUNT; m++)
      if (MOVE_TBL[m].fx == FX_PLEDGE && MOVE_TBL[m].type == tc) return m;
  }
  return dp.ac.mv < MOVE_COUNT ? dp.ac.mv : (uint16_t)MOVE_STRUGGLE;
}
static bool dpDoRival() { return DU2_LADO(dp.ac.ator) == dpEle(); }

// Liga a animacao `hit` do golpe da vez, se o cartao a tem. Devolve quanto
// dura em ms (0 = nao ha).
// O Surf e os seus sao um MOSAICO: pecas de 134 px ampliadas que encaixam umas
// nas outras. Deslocar cada peca abre buracos na onda; como ela cobre a tela
// inteira, fica tal e qual o 1x1.
#define DP_PECA 123              // o tamanho de uma casa cheia (pack_anim: 176 x 0,7)
static bool dpEhMosaico() {
  for (uint16_t q = 0; q < animMove.nq; q++) {
    const uint8_t *c = animMove.quadro(q);
    const uint8_t n = c[0];
    c += 9;
    for (uint8_t i = 0; i < n; i++, c += SDANIM_CEL_B) {
      const uint8_t *im = (int8_t)c[0] >= 0 ? animMove.imagem(c[0]) : nullptr;
      uint16_t zx;
      memcpy(&zx, c + 6, 2);
      if (im && im[0] >= DP_PECA && im[1] >= DP_PECA && zx >= 300) return true;
    }
  }
  return false;
}
static uint32_t dpLigaAnim(uint8_t hit) {
  const uint16_t mv = dpMvDaVez();
  dp.anim = animMove.load(mv, MOVE_TBL[mv].name, dpDoRival(), hit);
  dp.animTela = dp.anim && dpEhMosaico();
  dp.animDe = dp.ac.ator;
  dp.animEv = false;
  dp.animAt = millis();
  return dp.anim ? (uint32_t)animMove.nq * 50 : 0;
}

// O golpe sai (o impacto `golpeN` dele): animacao, som, e as barras caem JA,
// quando ela comeca, como no 1x1. Num multigolpe fica por cair o que os
// impactos seguintes ainda vao tirar.
static void dpSaiGolpe() {
  bt.msg[0] = 0;
  dp.anim = false;
  uint32_t dura = 0;
  bool entrou = false;
  for (uint8_t i = 0; i < dp.ac.n; i++) {
    const HitResult &r = dp.ac.imp[i].r;
    if (!dpEntrouGolpe(r)) continue;
    entrou = true;
    // Roubado a um SELVAGEM: vai para a bolsa, como no 1x1 (btResolve). Uma
    // vez por golpe: os multigolpes passam por aqui a cada impacto.
    if (r.itemToBag && !dp.vs && r.itemStolen != IT_NONE && !dp.golpeN && DU2_LADO(dp.ac.ator) == 0)
      pet.takeItem(r.itemStolen);
    const uint8_t tl = DU2_LADO(dp.ac.imp[i].alvo), tp = DU2_PPOS(dp.ac.imp[i].alvo);
    const Combatant *alvo = dpVisto(tl, tp);
    if (!alvo || dp.hpVisto[tl][tp] == 0xFFFF || !r.damage) continue;
    uint32_t v = alvo->hp;
    for (uint8_t k = dp.golpeN + 1; k < r.hits && k < HIT_MAX; k++) v += r.hitDmg[k];
    if (v < dp.hpVisto[tl][tp]) dp.hpVisto[tl][tp] = (uint16_t)v;
  }
  if (entrou) {
    dura = dpLigaAnim(dp.golpeN);
    if (!dura && dp.golpeN) dura = dpLigaAnim(0);
    const Combatant *a = dpVisto(DU2_LADO(dp.ac.ator), DU2_PPOS(dp.ac.ator));
    if (a) btSomDoGolpe(dpMvDaVez(), *a);
  }
  dp.fase = DF_GOLPE;
  dpDiz(dura > 320 ? dura : 320);
}

static uint8_t dpBanco(uint8_t out[DU2_TIME]);
// O golpe que se acabou de contar tirou alguem? true = a tela ja trata disso.
static bool dpRelevoDoGolpe() {
  const uint8_t q = dp.ac.arrastado;
  if (q != DU2_NINGUEM) {
    dp.ac.arrastado = DU2_NINGUEM;
    const uint8_t l = DU2_LADO(q), p = DU2_PPOS(q);
    dpEntrouMeio(l, p);
    if (const Combatant *c = dpVisto(l, p))
      snprintf(bt.msg, sizeof(bt.msg), T(S_BM_WAS_DRAGGED_OUT), dexName(dpDexDe(*c)));
    return true;
  }
  if (dp.d.relevoEmCurso()) return false;
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      if (!dp.d.pedeRelevo(l, p)) continue;
      if (dp.vs) { dpVsRelevo(l, p); return true; }   // pergunta-se ao dono dele
      if (l == 1) {                          // o rival manda o proximo
        for (uint8_t i = 0; i < dp.d.n[1]; i++) if (dp.d.relevo(1, p, i)) break;
        return false;
      }
      uint8_t b[DU2_TIME];
      if (dpBanco(b) == 1) { dp.d.relevo(0, p, b[0]); return false; }
      dp.repoe = p;
      dp.relevo = true;
      bt.msg[0] = 0;
      dp.fase = DF_REPOE;
      return true;
    }
  return false;
}

static void dpProxima() {
  // A Simbiose do golpe que acabou de sair diz-se antes de seguir.
  if (dpEvento()) { dp.fase = DF_PROX; return; }
  if (dpRelevoDoGolpe()) return;
  dp.anim = false;
  dp.animPend = 0;
  dp.golpeN = 0;
  if (!dp.d.proximaAcao(dp.ac)) {
    dp.fase = DF_FECHA;
    dp.ate = millis();
    return;
  }
  dp.impI = 0;
  uint8_t l = DU2_LADO(dp.ac.ator), p = DU2_PPOS(dp.ac.ator);
  const Combatant *att = dpVisto(l, p);
  dpEspelha(dp.ac.ator, dp.ac.n ? dp.ac.imp[0].alvo : DU2_NINGUEM);
  if (dp.ac.item) { dpUsaItem(); return; }
  if (dp.ac.mega) {                // a logica ja mudou; a tela conta-o agora
    bt.msg[0] = 0;
    dp.fase = DF_MEGA;
    dpDiz(BT_MEGA_MS);
    if (!jinglePlay(JIN_MEGA)) sfxPlay(SFX_MEDAL);
    return;
  }
  if (dp.ac.entra >= 0) {          // a troca: o que sai (se esta de pe) encolhe
    bt.msg[0] = 0;
    if (!att || dp.hpVisto[l][p] == 0xFFFF) { dpEntrouMeio(l, p); return; }
    dp.fase = DF_SAI;
    dpDiz(300);
    return;
  }
  if (!att) { dp.ate = millis(); return; }
  const char *nome = dexName(att->pareceDex());
  if (dp.ac.chama) {
    snprintf(bt.msg, sizeof(bt.msg), T(S_BM_COME_BACK), nome);
    dp.fase = DF_DIZ;
    dpDiz(800);
    return;
  }
  uint16_t mv = dp.ac.mv < MOVE_COUNT ? dp.ac.mv : (uint16_t)MOVE_STRUGGLE;
  if (dp.ac.travou) {
    uint8_t corte = dp.ac.imp[0].r.blocked;
    if (!btBlockedMsg(corte)) {
      if (corte == BLK_TAUNT) snprintf(bt.msg, sizeof(bt.msg), T(S_BM_CAN_T_USE_IT), nome);
      else if (corte == BLK_HEALBLOCK)
        snprintf(bt.msg, sizeof(bt.msg), T(S_BM_IS_PREVENTED_FROM_HEALING), nome);
      else bt.msg[0] = 0;
    }
  } else if (dp.ac.ordem == OB_IGNORE) {
    snprintf(bt.msg, sizeof(bt.msg), T(S_BM_IGNORES_YOU), nome);
  } else if (dp.ac.ordem == OB_OTHER) {
    snprintf(bt.msg, sizeof(bt.msg), T(S_BM_DID_INSTEAD), nome, moveName(mv));
  } else {
    snprintf(bt.msg, sizeof(bt.msg), T(S_BM_USED), nome, moveName(mv));
  }
  // Le-se do cartao enquanto a frase esta no ar (duplaTick).
  for (uint8_t i = 0; i < dp.ac.n && !dp.ac.travou; i++)
    if (dpEntrouGolpe(dp.ac.imp[i].r)) dp.animPend = dpMvDaVez();
  dp.animPendAt = millis();
  dp.fase = DF_DIZ;
  dpDiz(bt.msg[0] ? 850 : 0);
}

// O parceiro de quem escolhe ja pediu esse, nesta ronda?
static bool dpJaChamado(uint8_t i) {
  if (dp.vs && (dp.vsQuem[0] == (int8_t)i || dp.vsQuem[1] == (int8_t)i)) return true;
  return (dp.fase == DF_ESCOLHE || dp.fase == DF_TROCA) &&
         dp.d.troca[dp.eu][dp.vez ^ 1] == (int8_t)i;
}
// Quem dos meus pode entrar agora: os indices do time, na ordem.
static uint8_t dpBanco(uint8_t out[DU2_TIME]) {
  uint8_t k = 0;
  for (uint8_t i = 0; i < dp.d.n[dp.eu]; i++)
    if (dp.d.podeEntrar(dp.eu, i) && !dpJaChamado(i)) out[k++] = i;
  return k;
}

static void dpEntrou(uint8_t l, uint8_t p) {
  dpSincroniza(l, p);
  dp.entrouEm[l][p] = millis();
  const Combatant *c = dpVisto(l, p);
  if (!c) return;
  if (l == dp.eu) snprintf(bt.msg, sizeof(bt.msg), T(S_BM_GO), dexName(dpDexDe(*c)));
  else dpFraseRival(dp.idxVisto[l][p]);
  cryPlay((uint16_t)dpDexDe(*c));
  dp.fase = DF_ENTRA;
  dpDiz(1000);
}

// Depois do fim da ronda: primeiro o rival repoe, depois eu escolho, e so
// entao se volta a escolher golpe.
static void dpRepoe() {
  if (dp.vs) { dpVsRepoe(); return; }
  if (dp.d.fugiu) {                  // espantado: ninguem ganhou, e ja se disse
    bt.msg[0] = 0;
    dp.fase = DF_FIM;
    dp.ate = millis();
    return;
  }
  if (dp.d.over) {
    dpEspelha(DU2_NINGUEM, DU2_NINGUEM);
    snprintf(bt.msg, sizeof(bt.msg), T(dp.d.winner == BT_PLAYER ? S_BM_YOU_WON : S_BM_YOU_LOST));
    musicStop();
    if (dp.d.winner == BT_PLAYER) {
      jinglePlay(dpDeTreinador() ? JIN_WIN_TRAINER : JIN_WIN_WILD);
      pet.winWild();
      dpCobraPremio();
    }
    dp.fase = DF_FIM;
    dpDiz(2200);
    return;
  }
  for (uint8_t p = 0; p < 2; p++)
    if (dp.d.precisaSubstituto(1, p) && dp.d.substituiProximo(1, p)) {
      dpEntrou(1, p);
      return;
    }
  for (uint8_t p = 0; p < 2; p++)
    if (dp.d.precisaSubstituto(0, p)) {
      uint8_t b[DU2_TIME];
      // Um so no banco: nao ha o que escolher.
      if (dpBanco(b) == 1) {
        dp.d.substitui(0, p, b[0]);
        dpEntrou(0, p);
        return;
      }
      dp.repoe = p;
      bt.msg[0] = 0;
      dp.fase = DF_REPOE;
      return;
    }
  // As posicoes que ficaram vazias somem da tela.
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++)
      if (dp.d.campo[l][p] < 0 && dp.idxVisto[l][p] >= 0) dpSincroniza(l, p);
  dpAbreEscolha();
}

void duplaTick() {
  if (!dp.on) return;
  uint32_t now = millis();
  if (dp.vs) {
    if (dp.fase == DF_VSFIM) {
      pvpEsperaTick(now);
      if (bt.phase == BP_END) pvpFecha();
      return;
    }
    pvpRelogioTick(now);
    if (dp.fase == DF_ESPERA || dp.fase == DF_VSFIM) return;
  }
  if (dp.fase == DF_BOLA) { dpTickBola(now); return; }
  // o recado de "nao da para mirar" tapa o cartao so um instante
  if (dp.fase == DF_ESCOLHE && bt.msg[0] && !(dp.vs && pvpDesistirAte) && (int32_t)(now - dp.ate) >= 0) bt.msg[0] = 0;
  if (dp.fase == DF_BOLSA || dp.fase == DF_ESCOLHE || dp.fase == DF_ALVO || dp.fase == DF_REPOE ||
      dp.fase == DF_VITORIA || dp.fase == DF_TROCA || dp.fase == DF_ITEM) return;
  // 150 ms de frase primeiro: a leitura para a tela um instante.
  if (dp.animPend && dp.fase == DF_DIZ && now - dp.animPendAt >= 150) {
    const uint16_t mv = dp.animPend;
    dp.animPend = 0;
    animMove.load(mv, MOVE_TBL[mv].name, dpDoRival());
  }
  if ((int32_t)(now - dp.ate) < 0) return;
  switch (dp.fase) {
    case DF_INTRO:
      if (dp.passo == 0 && dpVisto(dpEle(), 1)) {
        dp.passo = 1;
        cryPlay((uint16_t)dpDexDe(*dpVisto(dpEle(), 1)));
        dpFraseRival(dp.idxVisto[dpEle()][1]);
        dpDiz(1300);
        break;
      }
      if (dpMostraEntrados() || dpEvento()) break;
      if (dp.vs) dpVsRepoe();      // (abre o primeiro ponto)
      else dpAbreEscolha();
      break;
    case DF_PROX:
      dpProxima();
      break;
    case DF_MEGA: {
      const uint8_t l = DU2_LADO(dp.ac.ator), p = DU2_PPOS(dp.ac.ator);
      const Combatant *c = dpVisto(l, p);
      dp.megaPos = dp.ac.ator;
      dp.megaAt = now;
      dpCarregaSprite(l, p);
      dp.fase = DF_DIZ;
      if (!c) { dp.ate = now; break; }
      dp.hpVisto[l][p] = c->hp;
      if (!dp.vs) pet.registerMega(c->megaIdx);
      snprintf(bt.msg, sizeof(bt.msg), T(dpT(l) ? S_BM_FOE_MEGA_EVOLVED : S_BM_MEGA_EVOLVED),
               dexName(c->dex));
      dpDiz(1100);
      break;
    }
    case DF_SAI:
      dpEntrouMeio(DU2_LADO(dp.ac.ator), DU2_PPOS(dp.ac.ator));
      break;
    case DF_DIZ:
      if (dp.ac.mega && dpEvento()) break;       // a habilidade que a mega trouxe
      if (dp.ac.item || dp.ac.mega) { dpDepoisDe(DF_PROX); break; }
      if (dp.ac.chama) {           // "volta, X!": agora quem o persegue, ou a troca
        dp.fase = DF_PROX;
        dp.ate = now;
        break;
      }
      if (dp.ac.travou) {
        // A confusao bate nele mesmo: a barra cai e diz-se.
        const Combatant *a = dpVisto(DU2_LADO(dp.ac.ator), DU2_PPOS(dp.ac.ator));
        if (dp.ac.imp[0].r.blocked == BLK_CONFUSED && a) {
          snprintf(bt.msg, sizeof(bt.msg), T(S_BM_HURT_ITSELF), dexName(a->pareceDex()));
          dpSoltaBarras();
          dp.tremendo = dp.ac.ator;
          dp.impI = dp.ac.n;
          dp.fase = DF_EFEITO;
          dpDiz(850);
          break;
        }
        dpDepoisDe(DF_PROX);
        break;
      }
      if (!dp.ac.n) {
        snprintf(bt.msg, sizeof(bt.msg), T(S_BM_BUT_IT_FAILED));
        dp.impI = 0;
        dp.fase = DF_EFEITO;
        dpDiz(850);
        break;
      }
      {
        // A carga (Voo, Rayo Solar, mesmo ao sol) e a Magnitud dizem-se
        // antes, com a animacao da carga.
        const HitResult &r = dp.ac.imp[0].r;
        const Combatant *a = dpVisto(DU2_LADO(dp.ac.ator), DU2_PPOS(dp.ac.ator));
        if (a && (r.charging || r.cargaRapida || r.magnitud)) {
          uint32_t dura = 0;
          if (r.magnitud) {
            snprintf(bt.msg, sizeof(bt.msg), T(S_BM_MAGNITUDE), (unsigned)r.magnitud);
          } else {
            const char *f = r.bideStore ? nullptr : btFraseCarga(dpMvDaVez());
            snprintf(bt.msg, sizeof(bt.msg), f ? f : T(S_BM_IS_CHARGING_UP), dexName(a->pareceDex()));
            if (!r.bideStore) dura = dpLigaAnim(1);
          }
          dp.fase = DF_CARGA;
          dpDiz(dura > 900 ? dura : 900);
          break;
        }
        if (r.combo) {             // "os dois golpes viraram um!"
          snprintf(bt.msg, sizeof(bt.msg), "%s", T(S_BM_COMBINED_MOVE));
          dp.fase = DF_CARGA;
          dpDiz(1100);
          break;
        }
      }
      dpSaiGolpe();
      break;
    case DF_CARGA:
      if (!dp.ac.imp[0].r.charging) { dpSaiGolpe(); break; }
      // So carregou: ja se disse tudo, menos o que a carga sobe.
      bt.msg[0] = 0;
      bt.last = dp.ac.imp[0].r;
      bt.extraStep = 0;
      dp.impI = 0;
      dp.fase = DF_IMPACTO;
      dp.ate = now;
      break;
    case DF_GOLPE:
      // Dupla Patada e companhia: cada impacto com a sua animacao.
      if (dp.ac.n == 1 && dpEntrouGolpe(dp.ac.imp[0].r) && dp.golpeN + 1 < dp.ac.imp[0].r.hits) {
        dp.golpeN++;
        dpSaiGolpe();
        break;
      }
      dp.anim = false;
      dp.impI = 0;
      dpImpacto();
      break;
    case DF_IMPACTO: {
      // O resto do mesmo impacto, frase a frase, como no 1x1: a habilidade que
      // saltou, o clima, a cura, o objeto, o recuo, o estado, a subida.
      dp.tremendo = DU2_NINGUEM;
      if (btProximoAviso()) {
        dpDiz(850);
        break;
      }
      dp.fase = DF_EFEITO;
      dp.ate = now;
      break;
    }
    case DF_EFEITO:
      dp.tremendo = DU2_NINGUEM;
      dp.impI++;
      if (dp.impI < dp.ac.n) { dpImpacto(); break; }
      dpDepoisDe(DF_PROX);
      break;
    case DF_CAI: {
      // Afundou: a tela deixa de o mostrar (0xFFFF = ja contado).
      uint8_t l = DU2_LADO(dp.caindo), p = DU2_PPOS(dp.caindo);
      dp.hpVisto[l][p] = 0xFFFF;
      dpDepoisDe(dp.passo);
      break;
    }
    case DF_FECHA:
      dp.d.fechaRonda();
      dpEspelha(DU2_NINGUEM, DU2_NINGUEM);
      dp.fase = DF_EVENTO;
      dp.ate = now;
      break;
    case DF_EVENTO:
      if (dpEvento()) break;
      dpDepoisDe(DF_ENTRA);
      break;
    case DF_ENTRA:
      if (dpMostraEntrados() || dpEvento()) break;
      bt.msg[0] = 0;
      if (dp.meio) {               // entrou por troca: a ronda continua
        dp.meio = false;
        dpDepoisDe(DF_PROX);       // (as Puas podem te-lo derrubado)
        break;
      }
      dpRepoe();
      break;
    case DF_FIM:
      if (dp.d.over && dp.d.winner == BT_PLAYER) {
        bt.msg[0] = 0;
        dp.fase = DF_VITORIA;    // espera o dedo, como a do 1x1
        break;
      }
      duplaClose();
      break;
    default:
      break;
  }
}

// ------------------------------------------------------------ o desenho

static void dpPlaca(uint8_t l, uint8_t p, bool naVez) {
  const Combatant *c = dpVisto(l, p);
  if (!c) return;
  int x = DP_PLACA[dpT(l)][p][0], y = DP_PLACA[dpT(l)][p][1];
  const int w = DP_PLACA_W;
  gfx->fillRoundRect(x - 3, y - 3, w + 6, DP_PLACA_H + 6, 8, naVez ? C565(0xff, 0xc8, 0x28) : INK_K);
  gfx->fillRoundRect(x, y, w, DP_PLACA_H, 6, UI_WHITE);
  gfx->setTextColor(INK_K);
  gfx->setTextSize(1);
  char lv[10];
  snprintf(lv, sizeof(lv), "%s%u", sigla("Lv"), (unsigned)c->level);
  int lvW = (int)strlen(lv) * LATIN_ADV;
  // a estrela do shiny e a bolinha de "este ja tens", como na chapa do 1x1
  int nx = x + 7;
  const bool falso = dpDisfarce(l, p);
  if (falso ? c->ilusShiny : c->shiny && c->asDex == c->dex) {
    drawShinyStar(ART_SHINY_S, nx + ART_SHINY_S.w / 2, y + 8);
    nx += ART_SHINY_S.w + 2;
  }
  if (l == 1 && !dpDeTreinador() && pet.isRegistered(falso ? c->ilusDex : c->dex)) {
    btMarcaCazado(nx + 5, y + 8);
    nx += 13;
  }
  const bool porRevelar = dp.fase == DF_MEGA && dp.ac.ator == DU2_POS(l, p);
  printNaLargura(c->isMega() && !porRevelar ? MEGA_TBL[c->megaIdx].name
                             : dexNameForm(dpDexVisto(l, p, *c), falso ? c->ilusForm : c->pareceForm()),
                 nx, y + 4, x + w - 7 - lvW - 48 - nx, 1);
  gfx->setCursor(x + w - 7 - lvW, y + 4);
  printCru(lv);
  btStatusChip(x + w - 7 - lvW - 44, y + 2, *c);
  uint32_t hp = dp.hpVisto[l][p] == 0xFFFF ? 0 : dp.hpVisto[l][p];
  if (hp > c->hpMax) hp = c->hpMax;
  gfx->fillRect(x + 7, y + 18, w - 14, 7, UI_TRACK);
  int cheio = c->hpMax ? (int)((uint32_t)(w - 14) * hp / c->hpMax) : 0;
  if (hp && cheio < 1) cheio = 1;
  uint16_t cor = (hp * 2 > c->hpMax) ? UI_BAR_OK : (hp * 5 > c->hpMax) ? UI_BAR_WARN : UI_BAR_BAD;
  if (cheio > 0) gfx->fillRect(x + 7, y + 18, cheio, 7, cor);
}

// Ha por quem trocar o da vez?
static bool dpBotaoTroca() {
  uint8_t b[DU2_TIME];
  return dp.fase == DF_ESCOLHE && dpBanco(b) > 0;
}

// De onde ate onde foi a tinta do ultimo bicho pintado (para a seta e a
// moldura do alvo): topo e meia largura.
static int16_t dpTopo[2][2] = { { 0, 0 }, { 0, 0 } };
static int16_t dpMeia[2][2] = { { 0, 0 }, { 0, 0 } };

// ---- a animacao do Anil nas quatro posicoes
//
// Os ficheiros trazem a geometria do 1x1 ja resolvida (tools/pack_anim.py:
// TP_JOGADOR e TP_RIVAL). Aqui leva-se cada ponto da linha de la para a
// linha entre QUEM usa e QUEM leva: junto de cada um o desenho fica
// rigido, encolhido como os bichos da dupla; no meio do caminho, desliza.
static const float DP_A1[2][2] = { { 145, 242 }, { 325, 128 } };
#define DP_K_ANIM (DP_K_MEU / BT_BACK_K)
static float dpA2[2][2];         // as pontas na dupla: [0] a de baixo, [1] a de cima
static const uint8_t *dpQuadro = nullptr;

static void dpCentro(uint8_t pos, float &x, float &y) {
  const uint8_t l = DU2_LADO(pos), p = DU2_PPOS(pos);
  x = DP_CX[dpT(l)][p];
  y = DP_CHAO[dpT(l)][p] - (dpT(l) ? 40 : 52);
}

// Quem mais leva este golpe (nao falhou nele)? Para o desenho de cada um.
static bool dpLeva(uint8_t pos) {
  if (dp.animEv || pos == dp.ac.ator) return false;
  for (uint8_t i = 0; i < dp.ac.n; i++)
    if (dp.ac.imp[i].alvo == pos && dpEntrouGolpe(dp.ac.imp[i].r)) return true;
  return false;
}

// Prepara o quadro de agora: as duas pontas e o blob.
static void dpAnimPrepara(uint32_t now) {
  dpQuadro = nullptr;
  if (!dp.anim || !animMove.blob || (!dp.animEv && dp.fase != DF_GOLPE && dp.fase != DF_CARGA)) return;
  const uint32_t q = (now - dp.animAt) / 50;
  if (q >= animMove.nq) return;
  dpQuadro = animMove.quadro((uint16_t)q);
  const uint8_t meu = animMove.rival ? 1 : 0, dele = meu ^ 1;   // as pontas do FICHEIRO
  dpCentro(dp.animDe, dpA2[meu][0], dpA2[meu][1]);
  // A outra ponta: o meio dos rivais que levam; so o parceiro, ele; ninguem
  // (um golpe em si mesmo), o meio do outro lado.
  const uint8_t o = DU2_LADO(dp.animDe) ^ 1;
  const uint8_t par = dp.animDe ^ 1;
  float sx = 0, sy = 0, x, y;
  int k = 0;
  for (uint8_t p = 0; p < 2; p++)
    if (dpLeva(DU2_POS(o, p))) { dpCentro(DU2_POS(o, p), x, y); sx += x; sy += y; k++; }
  if (!k && dpLeva(par)) { dpCentro(par, sx, sy); k = 1; }
  if (!k)
    for (uint8_t p = 0; p < 2; p++) { dpCentro(DU2_POS(o, p), x, y); sx += x; sy += y; k++; }
  dpA2[dele][0] = sx / k;
  dpA2[dele][1] = sy / k;
}

static float dpLeva1(float v, uint8_t e) {
  const float a1 = DP_A1[0][e], b1 = DP_A1[1][e];
  float t = (v - a1) / (b1 - a1);
  t = t < 0 ? 0 : t > 1 ? 1 : t;
  t = t * t * (3.0f - 2.0f * t);
  return dpA2[0][e] + (dpA2[1][e] - dpA2[0][e]) * t + (v - (a1 + (b1 - a1) * t)) * DP_K_ANIM;
}

static void dpAnimCamada(uint8_t camada) {
  if (!dpQuadro) return;
  const uint8_t *c = dpQuadro + 9;
  for (uint8_t i = 0; i < dpQuadro[0]; i++, c += SDANIM_CEL_B) {
    if ((int8_t)c[0] < 0 || c[1] != camada) continue;
    const uint8_t *im = animMove.imagem(c[0]);
    if (!im) continue;
    uint8_t m[SDANIM_CEL_B];
    memcpy(m, c, sizeof(m));
    int16_t x, y;
    uint16_t zx, zy;
    memcpy(&x, c + 2, 2);
    memcpy(&y, c + 4, 2);
    memcpy(&zx, c + 6, 2);
    memcpy(&zy, c + 8, 2);
    // Um PAINEL de fundo (o espaco, as linhas de velocidade) nao e de
    // ninguem: fica onde esta. O pack_anim da-lhes sempre 176% (S_TELA / K).
    const bool painel = im[0] >= DP_PECA && im[1] >= DP_PECA && zx == 176 && zy == 176;
    if (!dp.animTela && !painel) {
      x = (int16_t)lroundf(dpLeva1(x, 0));
      y = (int16_t)lroundf(dpLeva1(y, 1));
      zx = (uint16_t)(zx * DP_K_ANIM + 0.5f);
      zy = (uint16_t)(zy * DP_K_ANIM + 0.5f);
      memcpy(m + 2, &x, 2);
      memcpy(m + 4, &y, 2);
      memcpy(m + 6, &zx, 2);
      memcpy(m + 8, &zy, 2);
    }
    btAnimCelDe(m, im);
  }
}

// O que a animacao faz a ESTE bicho. false = neste quadro ele nao se ve.
static bool dpAnimBicho(uint8_t pos, PetFx &fx) {
  if (!dpQuadro) return true;
  const bool ator = pos == dp.animDe;
  if (!ator && !dpLeva(pos)) return true;          // nao e com ele
  // a ponta do FICHEIRO que lhe cabe: a de quem usa ou a de quem leva
  const uint8_t ponta = (uint8_t)((animMove.rival ? 1 : 0) ^ (ator ? 0 : 1));
  if (animMove.livre & (1 << ponta)) return true;
  const uint8_t *ce = btAnimBicho(dpQuadro, ponta ? BT_FOE : BT_PLAYER);
  if (!ce) return false;
  int16_t dx, dy, tom[4];
  uint16_t zx, zy;
  memcpy(&dx, ce + 2, 2);
  memcpy(&dy, ce + 4, 2);
  memcpy(&zx, ce + 6, 2);
  memcpy(&zy, ce + 8, 2);
  memcpy(tom, ce + 18, 8);
  if (!ce[12] || !zx || !zy) return false;
  fx.dx += dpLeva1(DP_A1[ponta][0] + dx, 0) - dpA2[ponta][0];
  fx.dy += dpLeva1(DP_A1[ponta][1] + dy, 1) - dpA2[ponta][1];
  fx.sx *= zx / 100.0f;
  fx.sy *= zy / 100.0f;
  gTinta.op = ce[12];
  memcpy(gTinta.cor, ce + 14, 4);
  memcpy(gTinta.tom, tom, 8);
  gTinta.on = gTinta.op < 255 || gTinta.cor[3] || tom[0] || tom[1] || tom[2] || tom[3];
  return true;
}

// Quem esta debaixo da terra ou no ar deixa de se ver, como no 1x1. So
// quando a tela acabou de contar a carga.
static void dpEsconderijos(uint32_t now) {
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      const Combatant *c = dpVisto(l, p);
      const uint8_t h = c ? c->hiding : 0;
      if (h && !dp.escSome[l][p] && dp.ac.ator == DU2_POS(l, p) &&
          (dp.fase == DF_DIZ || dp.fase == DF_CARGA))
        continue;
      if ((h != 0) != dp.escSome[l][p]) {
        dp.escSome[l][p] = h != 0;
        dp.escAt[l][p] = now;
        if (h) dp.esc[l][p] = h;
        // a animacao da carga ja o levou
        if (h && dp.anim && dp.ac.ator == DU2_POS(l, p)) dp.escAt[l][p] = now - BT_HIDE_MS;
      }
      if (!h && dp.esc[l][p] && now - dp.escAt[l][p] >= BT_HIDE_MS) dp.esc[l][p] = 0;
    }
}

static void dpBicho(uint8_t l, uint8_t p, uint32_t now) {
  const Combatant *c = dpVisto(l, p);
  PmdMon &m = dpSpr[l][p];
  dpTopo[l][p] = 0;
  if (!c || !m.loaded) return;
  if (dp.hpVisto[l][p] == 0xFFFF) return;          // ja afundou
  const uint8_t t = dpT(l);
  const bool costas = (t == 0);
  const int cx = DP_CX[t][p], chao = DP_CHAO[t][p];
  uint8_t act = costas ? PMD_SLEEP : PMD_IDLE;     // a vista de costas vive em SLEEP
  if (!m.has(act)) act = PMD_IDLE;
  const PmdAct &ac = m.acts[act];
  float quer = DEX_TBL[dpDexVisto(l, p, *c)].screenSz * (costas ? DP_K_MEU : DP_K_RIVAL);
  uint8_t s = escalaDibujo(m, ac, 5, quer);
  float k = factorTinta(ac, s, quer, costas ? 150 : 100);

  // Dentro da bola (ou a entrar): encolhe para o meio do corpo.
  const float tragado = (l == 1 && p == dp.mira) ? btSuckProgress(now) : 0.0f;
  if (tragado >= 1.0f) return;

  PetFx fx;
  fx.sx = fx.sy = k;
  float r = sinf(cyclePhase(now, 3000));
  fx.sy *= 1.0f - 0.02f * r;
  fx.sx *= 1.0f + 0.015f * r;

  const uint8_t eu = DU2_POS(l, p);
  if (dp.cruzaLado == l && now - dp.cruzaAt < 450) {   // vem do lugar do outro
    float u = 1.0f - (float)(now - dp.cruzaAt) / 450.0f;
    u = u * u * (3.0f - 2.0f * u);
    fx.dx += (DP_CX[t][p ^ 1] - cx) * u;
    fx.dy += (DP_CHAO[t][p ^ 1] - chao) * u;
  }
  // quem pega avanca; quem leva treme
  if (dp.fase == DF_GOLPE && dp.ac.ator == eu && !dp.anim) {
    float u = 1.0f - (float)((int32_t)dp.ate - (int32_t)now) / 320.0f;
    float est = sinf(u * (float)PI) * 14.0f;
    fx.dx += costas ? est : -est;
    fx.dy += costas ? -est * 0.4f : est * 0.4f;
  }
  if (dp.fase == DF_MEGA && dp.ac.ator == eu) fx.dx += ((now / 40) % 2) ? 3.0f : -3.0f;
  if (dp.tremendo == eu) fx.dx += ((now / 60) % 2) ? 4.0f : -4.0f;
  if (dp.fase == DF_SAI && dp.ac.ator == eu) {     // volta para a bola
    float u = (float)((int32_t)dp.ate - (int32_t)now) / 300.0f;
    if (u < 0.05f) return;
    if (u > 1) u = 1;
    fx.sx *= u;
    fx.sy *= u;
    fx.dy -= (1.0f - u) * 30.0f;
  }
  if (tragado > 0) {
    fx.sx *= 1.0f - tragado;
    fx.sy *= 1.0f - tragado;
    fx.dy -= tragado * dp.miraAlto / 2;
  }

  float afunda = 0;
  if (dp.fase == DF_CAI && dp.caindo == eu) {
    afunda = 1.0f - (float)((int32_t)dp.ate - (int32_t)now) / 900.0f;
    if (afunda < 0) afunda = 0;
    if (afunda > 1) afunda = 1;
  }
  // quem entra sobe do chao, o contrario de quem cai
  if (dp.entrouEm[l][p] && now - dp.entrouEm[l][p] < 500)
    afunda = 1.0f - (float)(now - dp.entrouEm[l][p]) / 500.0f;
  if (dp.esc[l][p]) {
    float u = (float)(now - dp.escAt[l][p]) / (float)BT_HIDE_MS;
    if (u > 1) u = 1;
    if (!dp.escSome[l][p]) u = 1.0f - u;
    if (u >= 1.0f) return;
    if (dp.esc[l][p] == HID_SKY) {
      fx.dy -= u * 190.0f;
      fx.sx *= 1.0f - 0.70f * u;
      fx.sy *= 1.0f - 0.70f * u;
    } else if (u > afunda) afunda = u;
  }
  if (afunda >= 1.0f) return;
  if (afunda > 0) {
    fx.dy += afunda * (ac.inkH() * s * k + 16);
    fx.sy *= 1.0f - 0.25f * afunda;
    fx.clipY = (int16_t)chao;
  }

  if (!dpAnimBicho(eu, fx)) { gTinta.on = false; return; }
  const bool tingido = gTinta.on;
  gTinta.on = false;               // a sombra nao se tinge
  if (afunda < 0.5f && !gSombra.desligada) {
    gSombra.on = true;
    gSombra.num = 5;
    gSombra.den = 10;
    drawPmdActM(m, act, cx, chao, now, true, false, s, &fx, 0);
    gSombra.on = false;
  }
  // A mega, branca: sobe com a escena e volta ja com o desenho novo. As
  // mesmas contas do btMegaBlanco.
  float branco = 0;
  if (dp.fase == DF_MEGA && dp.ac.ator == eu) {
    const float v = 1.0f - (float)((int32_t)dp.ate - (int32_t)now) / (float)BT_MEGA_MS;
    branco = v <= 0.15f ? 0 : v >= 0.70f ? 1 : (v - 0.15f) / 0.55f;
  } else if (dp.megaPos == eu && now - dp.megaAt < BT_MEGA_REVELA_MS) {
    branco = 1.0f - (float)(now - dp.megaAt) / BT_MEGA_REVELA_MS;
  }
  gTinta.on = tingido;
  if (branco > 0) {
    gTinta.on = true;
    gTinta.op = 255;
    gTinta.cor[0] = gTinta.cor[1] = gTinta.cor[2] = 255;
    gTinta.cor[3] = (uint8_t)(branco * 255.0f + 0.5f);
    for (int q = 0; q < 4; q++) gTinta.tom[q] = 0;
  }
  drawPmdActM(m, act, cx, chao, now, true, false, s, &fx, 0);
  gTinta.on = false;
  dpTopo[l][p] = (int16_t)(chao - ultimoAltoPintado);
  dpMeia[l][p] = (int16_t)((ac.inkR - ac.inkL + 1) * s * k / 2);
}

// "TACKLE  >  ?": a pergunta do alvo sem uma palavra a traduzir.
static void dpCaixaAlvo() {
  const int w = 250, h = 46, x = 233 - w / 2, y = 352;
  drawWindow(x, y, w, h, 13);
  char s[40];
  snprintf(s, sizeof(s), "%s  >  ?", moveName(dpGolpeMarcado()));
  gfx->setTextColor(INK_K);
  uint8_t tz = (int)textW(s, 2) <= w - 24 ? 2 : 1;
  setSize(tz);
  setCur(centerX(s, tz), y + (tz == 2 ? 15 : 19));
  printT(s);
}

// A lista de quem entra fica EMBAIXO, onde vai o cartao: com dois no banco
// nao tapa ninguem; com quatro sobe por cima dos meus, nunca dos rivais.
#define DP_REPOE_LIN 40
#define DP_REPOE_FIM 404
static int dpRepoeY0(uint8_t n) { return DP_REPOE_FIM - n * DP_REPOE_LIN; }

// Na escolha do objeto, o time inteiro; senao, so quem pode entrar.
static uint8_t dpLista(uint8_t b[DU2_TIME]) {
  if (dp.fase != DF_ITEM) return dpBanco(b);
  for (uint8_t i = 0; i < dp.d.n[dp.eu]; i++) b[i] = i;
  return dp.d.n[dp.eu];
}

static void dpListaBanco() {
  uint8_t b[DU2_TIME];
  uint8_t n = dpLista(b);
  const int w = 250, x = 233 - w / 2;
  const int y0 = dpRepoeY0(n);
  drawWindow(x, y0 - 12, w, n * DP_REPOE_LIN + 18, 13);
  for (uint8_t i = 0; i < n; i++) {
    const Combatant &c = dp.d.time[dp.eu][b[i]];
    int y = y0 + i * DP_REPOE_LIN;
    const bool serve = dp.fase != DF_ITEM || dpItemServe(dp.eu, bt.itemPick, b[i], false);
    gfx->setTextColor(serve ? INK_K : UI_TRACK);
    setSize(2);
    printNaLargura(dexNameForm(c.pareceDex(), c.pareceForm()), x + 16, y, w - 96, 2);
    char lv[10];
    snprintf(lv, sizeof(lv), "%s%u", sigla("Lv"), (unsigned)c.level);
    gfx->setTextSize(1);
    gfx->setCursor(x + w - 16 - (int)strlen(lv) * LATIN_ADV, y + 5);
    printCru(lv);
    gfx->fillRect(x + 16, y + 22, w - 32, 6, UI_TRACK);
    int cheio = c.hpMax ? (int)((uint32_t)(w - 32) * c.hp / c.hpMax) : 0;
    uint16_t cor = ((uint32_t)c.hp * 2 > c.hpMax) ? UI_BAR_OK
                 : ((uint32_t)c.hp * 5 > c.hpMax) ? UI_BAR_WARN : UI_BAR_BAD;
    if (cheio > 0) gfx->fillRect(x + 16, y + 22, cheio, 6, cor);
  }
}

// O que se ganhou: uma linha por cada um que lutou (cara, nome, EXP, nivel),
// o que tocou aos do banco, e os premios em duas colunas.
static void dpJanelaVitoria() {
  drawWindow(50, 84, 366, 300, 16);
  gfx->setTextColor(UI_INK);
  setSize(3);
  const char *t = T(S_VITORIA);
  setCur(centerX(t, 3), 98);
  printT(t);

  uint8_t quem[DU2_TIME], n = 0;
  for (uint8_t i = 0; i < dp.d.n[0]; i++) if (dp.expDe[i]) quem[n++] = i;
  const int alto = n <= 2 ? 50 : n <= 4 ? 36 : 25;
  int y = 130;
  char l[48];
  for (uint8_t k = 0; k < n; k++, y += alto) {
    const uint8_t i = quem[k], s = dp.slotDe[i];
    const Combatant &c = dp.d.time[0][i];
    const uint8_t caja = (uint8_t)(alto - 4 > 40 ? 40 : alto - 4);
    const uint8_t *th = thumbs.get(c.dex);
    if (th) drawThumbFit(th, 88, y + alto / 2 - 2, caja, false);
    const uint8_t tz = alto >= 36 ? 2 : 1;
    snprintf(l, sizeof(l), "+%lu %s", (unsigned long)dp.expDe[i], sigla("EXP"));
    const int w = textW(l, tz);
    gfx->setTextColor(C565(0x3c, 0xa8, 0xe0));
    setSize(tz);
    setCur(396 - w, y + 2);
    printT(l);
    gfx->setTextColor(UI_INK);
    printNaLargura(dexNameForm(c.dex, c.form), 116, y + 2, 270 - w, tz);
    // a barra ate ao proximo nivel, com o nivel (ou a subida) dentro
    const uint16_t nv = btIsMain(s) ? pet.level() : Pet::levelOf(pet.team[s]);
    const int by = y + (tz == 2 ? 20 : 11), bh = tz == 2 ? 13 : 11;
    gfx->fillRoundRect(116, by, 280, bh, 5, UI_TRACK);
    const int fw = (int)(278 * btExpProgressDe(s));
    if (fw > 0) gfx->fillRoundRect(117, by + 1, fw, bh - 2, 4, C565(0x3c, 0xa8, 0xe0));
    if (nv > dp.nvAntes[i])
      snprintf(l, sizeof(l), "%s.%u -> %s.%u !", sigla("Lv"), (unsigned)dp.nvAntes[i],
               sigla("Lv"), (unsigned)nv);
    else
      snprintf(l, sizeof(l), "%s.%u", sigla("Lv"), (unsigned)nv);
    gfx->setTextColor(UI_INK);
    setSize(1);
    setCur(124, by + (bh - 7) / 2);
    printT(l);
  }
  if (dp.expResto && pet.teamCount() > n) {
    snprintf(l, sizeof(l), T(S_OUTROS_EXP_FMT), (unsigned long)dp.expResto);
    gfx->setTextColor(UI_TRACK);
    setSize(1);
    setCur(116, y + 2);
    printT(l);
    y += 16;
  }
  y += 8;
  for (uint8_t k = 0; k < 4; k++) {
    const uint8_t id = dp.premio[k];
    if (!id) continue;
    const int x = 70 + (k & 1) * 168, py = y + (k >> 1) * 26;
    if (ART_ITEM[id]) drawArt(*ART_ITEM[id], x + 12, py + 4 + ART_ITEM[id]->h / 2, 1);
    gfx->setTextColor(UI_INK);
    printNaLargura(itemName(id), x + 30, py, 134, 1);
  }
  gfx->setTextColor(UI_TRACK);
  setSize(1);
  const char *pie = T(S_INTRO_TAP);
  setCur(centerX(pie, 1), 362);
  printT(pie);
}

void renderDupla() {
  const uint32_t now = millis();
  drawBattleScene(now);
  const uint8_t *cq = btClimaQuadro(now);
  if (cq) {
    btAnimPlano(cq + 1);
    btClimaCamada(cq, 0);
  }
  dpEsconderijos(now);
  dpAnimPrepara(now);
  // A ordem do 1x1: plano de fundo, as de tras, os rivais, as do meio, os
  // meus, as da frente, plano da frente.
  if (dpQuadro) {
    btAnimPlano(dpQuadro + 1);
    dpAnimCamada(0);
  }
  for (uint8_t i = 0; i < 4; i++) {
    if (i == 2) dpAnimCamada(1);
    dpBicho(dpT(DU2_LADO(DP_ORDEM[i])), DU2_PPOS(DP_ORDEM[i]), now);
  }
  if (dpQuadro) {
    dpAnimCamada(2);
    btAnimPlano(dpQuadro + 5);
  }
  if (cq) {
    btClimaCamada(cq, 2);
    btClimaFigura(cq);
    btAnimPlano(cq + 5);
  }

  // o destello do shiny: ao abrir, e outra vez em quem entra depois
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      const Combatant *c = dpVisto(l, p);
      const uint32_t desde = now - (dp.entrouEm[l][p] ? dp.entrouEm[l][p] : dp.abertoEm);
      if (c && (dpDisfarce(l, p) ? c->ilusShiny : c->shiny) && desde < SPARK_TOTAL_MS)
        btShinySpark(desde, DP_CX[dpT(l)][p], DP_CHAO[dpT(l)][p] - (dpT(l) ? 40 : 56));
    }

  if (dp.fase == DF_MEGA) {
    const uint8_t l = DU2_LADO(dp.ac.ator), p = DU2_PPOS(dp.ac.ator);
    float u = 1.0f - (float)((int32_t)dp.ate - (int32_t)now) / (float)BT_MEGA_MS;
    u = u < 0 ? 0 : u > 1 ? 1 : u;
    btMegaAneis(u, DP_CX[dpT(l)][p], DP_CHAO[dpT(l)][p] - (dpT(l) ? 40 : 52));
  }

  const bool escolhendo = dp.fase == DF_ESCOLHE || dp.fase == DF_ALVO || dp.fase == DF_TROCA ||
                          dp.fase == DF_ITEM;
  for (uint8_t l = 0; l < 2 && dp.fase != DF_VITORIA; l++)
    for (uint8_t p = 0; p < 2; p++)
      dpPlaca(l, p, escolhendo && l == dp.eu && p == dp.vez);
  btFieldChips();

  if (escolhendo && dpTopo[dp.eu][dp.vez] > 0) {
    // a seta amarela em cima de quem esta escolhendo
    int cx = DP_CX[0][dp.vez], y = dpTopo[dp.eu][dp.vez] - 6;
    if (y < 150) y = 150;
    int sobe = (int)(sinf(cyclePhase(now, 900)) * 3.0f);
    gfx->fillTriangle(cx - 10, y - 13 + sobe, cx + 10, y - 13 + sobe, cx, y + sobe, INK_K);
    gfx->fillTriangle(cx - 7, y - 12 + sobe, cx + 7, y - 12 + sobe, cx, y - 3 + sobe,
                      C565(0xff, 0xc8, 0x28));
  }

  if (dp.fase == DF_ALVO) {
    // as molduras de quem se pode tocar: os rivais, e as vezes o parceiro
    for (uint8_t q = 0; q < 3; q++) {
      const uint8_t t = q < 2 ? 1 : 0, l = dpT(t), p = q < 2 ? q : (uint8_t)(dp.vez ^ 1);
      if (q == 2 && !dpAlvoParceiro()) continue;
      const int16_t *tq = t ? DP_TOQUE[p] : DP_TOQUE_MEU[p];
      if (!dp.d.vivo(l, p) || dpTopo[l][p] <= 0) continue;
      int m = dpMeia[l][p] + 8;
      if (m < 26) m = 26;
      int x0 = DP_CX[t][p] - m, y0 = dpTopo[l][p] - 8;
      // cada uma dentro da sua area de toque: com dois grandes cruzavam-se no
      // meio, e a da esquerda tapava o nivel na placa
      int x1 = DP_CX[t][p] + m;
      if (x0 < tq[0] + 4) x0 = tq[0] + 4;
      if (x1 > tq[2]) x1 = tq[2];
      int hh = DP_CHAO[t][p] + 8 - y0;
      uint16_t cor = ((now / 300) % 2) ? C565(0xff, 0xc8, 0x28) : UI_WHITE;
      for (int k = 0; k < 3; k++)
        gfx->drawRoundRect(x0 + k, y0 + k, x1 - x0 - k * 2, hh - k * 2, 8, cor);
    }
    dpCaixaAlvo();
  } else if (bt.msg[0]) {
    btTextBox(bt.msg);
  } else if (dp.fase == DF_ESCOLHE) {
    btMoveCard();
    if (dp.vs || !dpDeTreinador()) btDrawRunButton();   // entre placas: desistir
    if (dp.d.podeMega(dp.eu, dp.vez)) {
      // marcada, acesa; a mega vem antes dos golpes desta ronda
      gfx->fillCircle(BMEG_BTN_X, BMEG_BTN_Y, BMEG_BTN_R,
                      dp.d.mega[dp.eu][dp.vez] ? C565(0xf8, 0xd8, 0x68) : UI_WHITE);
      gfx->drawCircle(BMEG_BTN_X, BMEG_BTN_Y, BMEG_BTN_R, INK_K);
      drawArt(ART_MEGA, BMEG_BTN_X, BMEG_BTN_Y + ART_MEGA.h / 2, 1);
    }
    if (dpBotaoTroca()) {
      gfx->fillCircle(DP_TROCA_X, DP_TROCA_Y, DP_TROCA_R, UI_WHITE);
      gfx->drawCircle(DP_TROCA_X, DP_TROCA_Y, DP_TROCA_R, INK_K);
      drawArt(ART_SWAP, DP_TROCA_X, DP_TROCA_Y + ART_SWAP.h / 2, 1);
    }
    if (!dp.vs || pvpBolsaNaRegra()) {
      gfx->fillCircle(DP_BOLSA_X, DP_BOLSA_Y, DP_BOLSA_R, dp.vs && !pvpBolsaPode() ? UI_TRACK : UI_WHITE);
      gfx->drawCircle(DP_BOLSA_X, DP_BOLSA_Y, DP_BOLSA_R, INK_K);
      drawArt(ART_BAG, DP_BOLSA_X, DP_BOLSA_Y + ART_BAG.h / 2, 1);
    }
  }
  if (dp.fase == DF_BOLA && dp.mira <= 1 &&
      (bt.phase == BP_THROW || bt.phase == BP_SUCK || bt.phase == BP_WOBBLE || bt.phase == BP_CAUGHT))
    btDrawBallEm(now, DP_CX[1][dp.mira], DP_CHAO[1][dp.mira], dp.miraAlto);
  if (dp.fase == DF_BOLSA) btRenderBag();
  if (dp.fase == DF_REPOE) dpListaBanco();
  if (dp.fase == DF_TROCA || dp.fase == DF_ITEM) {
    dpListaBanco();
    const char *pie = T(dp.fase == DF_ITEM ? S_FORA_BOLSA : S_FORA_VOLTAR);
    printOutlined(centerX(pie, 1), 420, pie, 1, UI_WHITE);
  }
  if (dp.fase == DF_VITORIA) dpJanelaVitoria();
  if (dp.vs) btDrawRelogioPvp();
}

// ------------------------------------------------------------ os toques

// Que linha da lista do banco se tocou? -1 = nenhuma.
static int dpLinhaDoBanco(int16_t x, int16_t y, uint8_t b[DU2_TIME]) {
  const uint8_t n = dpLista(b);
  const int y0 = dpRepoeY0(n) - 6;
  if (x < 108 || x > 358 || y < y0) return -1;
  const int i = (y - y0) / DP_REPOE_LIN;
  return i < n ? i : -1;
}

static void dpTocaTroca() {
  if (!dp.d.podeSair(dp.eu, dp.vez)) {
    snprintf(bt.msg, sizeof(bt.msg), T(S_BM_CAN_T_GET_AWAY),
             dexName(dp.d.em(dp.eu, dp.vez)->pareceDex()));
    sfxPlay(SFX_DENY);
    dpDiz(1500);
    return;
  }
  sfxPlay(SFX_TAP);
  dp.fase = DF_TROCA;
}

void duplaTap(int16_t x, int16_t y) {
  if (!dp.on) return;
  if (dp.fase == DF_VITORIA) {
    sfxPlay(SFX_TAP);
    duplaClose();
    return;
  }
  if (dp.fase == DF_BOLA) {        // empurrar a bola; no resto nao ha o que tocar
    if (bt.phase == BP_WOBBLE) btCaptureTap(x, y);
    return;
  }
  if (dp.fase == DF_BOLSA) {
    btCaptureTap(x, y);
    if (dp.fase != DF_BOLSA) return;                 // dpPodeMirar() disse que nao
    if (bt.phase == BP_PARTY) {                      // ha um objeto na mao: em quem?
      bt.phase = BP_BAG;
      dp.fase = DF_ITEM;
      return;
    }
    if (bt.phase == BP_CHOOSE) dpAbreEscolha();      // tocou fora: volta ao cartao
    else if (bt.phase == BP_THROW) {
      dp.miraAlto = dpTopo[1][dp.mira] > 0 ? DP_CHAO[1][dp.mira] - dpTopo[1][dp.mira] : 60;
      dp.ocupados = dpOcupados();
      dp.guardado = false;
      dp.fase = DF_BOLA;
    }
    return;
  }
  if (dp.vs && pvpDesistirTap(x, y)) return;         // a bandeira (2 toques)
  if (dp.fase == DF_ESCOLHE) {
    if (bt.msg[0]) { bt.msg[0] = 0; return; }        // o recado: primeiro tira-se
    if (!dp.vs || pvpBolsaNaRegra()) {
      const int bx = x - DP_BOLSA_X, by = y - DP_BOLSA_Y;
      if (bx * bx + by * by <= (DP_BOLSA_R + 8) * (DP_BOLSA_R + 8)) { dpAbreBolsa(); return; }
    }
    if (dp.d.podeMega(dp.eu, dp.vez)) {
      const int mx = x - BMEG_BTN_X, my = y - BMEG_BTN_Y;
      if (mx * mx + my * my <= (BMEG_BTN_R + 4) * (BMEG_BTN_R + 4)) {
        dp.d.marcaMega(dp.eu, dp.vez);
        sfxPlay(SFX_TAP);
        return;
      }
    }
    if (dpBotaoTroca()) {
      const int tx = x - DP_TROCA_X, ty = y - DP_TROCA_Y;
      if (tx * tx + ty * ty <= (DP_TROCA_R + 6) * (DP_TROCA_R + 6)) { dpTocaTroca(); return; }
    }
    // a bandeira: de um selvagem foge-se; de um treinador, nao
    int dx = x - BRUN_BTN_X, dy = y - BRUN_BTN_Y;
    // (preso, o botao nao se desenha, e onde nao ha botao nao se foge)
    if (!dpDeTreinador() && bt.b.canFlee() && dx * dx + dy * dy <= (BRUN_BTN_R + 6) * (BRUN_BTN_R + 6)) {
      sfxPlay(SFX_TAP);
      snprintf(bt.msg, sizeof(bt.msg), T(S_BM_GOT_AWAY_SAFELY));
      dp.fase = DF_FIM;
      dpDiz(1200);
      return;
    }
    if (y < BT_CARD_Y0 || y > BT_CARD_Y1) return;
    const Combatant *c = dp.d.em(dp.eu, dp.vez);
    if (!c) return;
    int w = btBandW(BT_CARD_Y0, BT_CARD_Y1);
    if (w > 272) w = 272;
    int x0 = 233 - w / 2;
    uint8_t &s = dp.sel[dp.vez];
    if (x < x0 + 52) {
      if (s > 0) { s--; bt.sel = s; sfxPlay(SFX_TAP); }
      return;
    }
    if (x > x0 + w - 52) {
      if (s + 1 < c->nMoves) { s++; bt.sel = s; sfxPlay(SFX_TAP); }
      return;
    }
    // o meio: usar. Sem PP ou travado, nao sai (a nao ser que so reste forcejar).
    const bool forceja = bt.b.debeForcejear(dp.eu);
    if (!forceja && (c->usesLeft[s] == 0 || bt.b.slotBloqueado(dp.eu, s))) return;
    uint16_t mv = dpGolpeMarcado();
    uint8_t um = 0;
    bool dois = dpRivaisVivos(um);
    if (Dupla::pedeAlvo(mv) && (dois || dpAlvoParceiro())) {
      sfxPlay(SFX_TAP);
      dp.fase = DF_ALVO;
      return;
    }
    dpConfirma(DU2_POS(dpEle(), um));
    return;
  }
  if (dp.fase == DF_ALVO) {
    for (uint8_t p = 0; p < 2; p++) {
      const int16_t *q = DP_TOQUE[p];
      if (dp.d.vivo(dpEle(), p) && x >= q[0] && x <= q[2] && y >= q[1] && y <= q[3]) {
        dpConfirma(DU2_POS(dpEle(), p));
        return;
      }
    }
    const int16_t *m = DP_TOQUE_MEU[dp.vez ^ 1];
    if (dpAlvoParceiro()) {
      if (x >= m[0] && x <= m[2] && y >= m[1] && y <= m[3]) {
        dpConfirma(DU2_POS(dp.eu, dp.vez ^ 1));
        return;
      }
      if (!lejosDe(x, y, m[0], m[1], m[2], m[3])) return;   // errou por pouco
    }
    // longe dos dois: volta ao cartao
    if (lejosDe(x, y, DP_TOQUE[0][0], DP_TOQUE[0][1], DP_TOQUE[1][2], DP_TOQUE[1][3])) {
      sfxPlay(SFX_TAP);
      dp.fase = DF_ESCOLHE;
    }
    return;
  }
  if (dp.fase == DF_ITEM) {
    uint8_t b[DU2_TIME];
    const int i = dpLinhaDoBanco(x, y, b);
    if (i >= 0) {
      if (!dpItemServe(dp.eu, bt.itemPick, b[i], false) ||
          !dp.d.escolheItem(dp.eu, dp.vez, bt.itemPick, b[i])) { sfxPlay(SFX_DENY); return; }
      sfxPlay(SFX_TAP);
      bt.itemPick = 0;
      dpVsRelogio();
      dpAbreEscolha();
    } else if (lejosDe(x, y, 108, dpRepoeY0(dp.d.n[dp.eu]) - 12, 358, DP_REPOE_FIM + 6)) {
      sfxPlay(SFX_TAP);
      bt.itemPick = 0;
      dp.fase = DF_BOLSA;
    }
    return;
  }
  if (dp.fase == DF_TROCA) {
    uint8_t b[DU2_TIME];
    const int i = dpLinhaDoBanco(x, y, b);
    if (i >= 0) {
      if (!dp.d.escolheTroca(dp.eu, dp.vez, b[i])) { sfxPlay(SFX_DENY); return; }
      sfxPlay(SFX_TAP);
      dpVsRelogio();
      dpAbreEscolha();
    } else if (lejosDe(x, y, 108, dpRepoeY0(dpBanco(b)) - 12, 358, DP_REPOE_FIM + 6)) {
      sfxPlay(SFX_TAP);
      dp.fase = DF_ESCOLHE;
    }
    return;
  }
  if (dp.fase == DF_REPOE) {
    uint8_t b[DU2_TIME];
    const int i = dpLinhaDoBanco(x, y, b);
    if (i < 0) return;
    sfxPlay(SFX_TAP);
    if (dp.vs) {                   // vai na jogada; quem entra, entra nas duas placas
      dp.vsQuem[dp.repoe] = (int8_t)b[i];
      dpVsRelogio();
      dpVsRepoeMeu();
      return;
    }
    if (dp.relevo) {                                 // o golpe tirou-o: a ronda segue
      if (!dp.d.relevo(0, dp.repoe, b[i])) return;
      dp.relevo = false;
      dp.fase = DF_PROX;
      dp.ate = millis();
      return;
    }
    if (dp.d.substitui(0, dp.repoe, b[i])) dpEntrou(0, dp.repoe);
    return;
  }
  // o resto: um toque apressa a frase
  if (dp.fase == DF_FIM || dp.fase == DF_INTRO) dp.ate = millis();
}

// ================================================== ENTRE PLACAS (leva 94)
//
// O controle e o do 1x1 (battle_ui: pvpAbre, pvpDecidePar, pvpChegou, o
// relogio, a bandeira): um PONTO de decisao abre, cada lado manda a sua
// jogada, e com as duas na mesa executa-se. Aqui esta so o que muda com dois
// por lado: a jogada sao DUAS decisoes, uma por posicao, e quem repoe pode
// ser um ou os dois.
//
// Tres pontos possiveis:
//   PT_TURNO            golpe, troca ou objeto de cada um dos meus
//   PT_REPOE            caiu gente: os dois lados escolhem AO MESMO TEMPO
//   PT_REPOE (relevo)   Ida e Volta a meio da ronda: so o dono dele escolhe
//
// O que eu vou marcando na tela fica em dp.d (escolheu, mega, troca...) como
// rascunho. Ao executar, limpaEscolhas() apaga-o e as QUATRO decisoes
// aplicam-se a partir do que viajou, na mesma ordem nas duas placas. Aplicar
// a minha do rascunho e a dela do radio era pedir que um dia divergissem.

uint32_t dpVsHash() {
  uint32_t h = dp.d.hash();
  for (uint8_t l = 0; l < 2; l++) h = (h ^ pvpL[l].itensUsados) * 16777619u;
  return h;
}

// Uma das minhas escolhas entrou: os 60 s sao por escolha, e ha duas.
static void dpVsRelogio() {
  if (dp.vs) pvpAbertoEm = millis();
}

void dpVsEspera() {
  dp.fase = DF_ESPERA;
  bt.phase = BP_MSG;
  snprintf(bt.msg, sizeof(bt.msg), T(S_BM_WAITING_FOR_THE_OTHER));
}

static void dpVsAbre(uint8_t ponto, uint8_t precisa) {
  dpVsEspera();
  if (precisa & (1u << dp.eu)) bt.msg[0] = 0;
  dp.vsQuem[0] = dp.vsQuem[1] = -1;
  dp.d.assenta();                  // antes do hash, que le b.side[]
  pvpAbre(ponto, precisa);
}

// A minha jogada do turno, do rascunho para o ar.
static void dpVsManda() {
  DueloDecisao d[2];
  const uint8_t l = dp.eu;
  for (uint8_t p = 0; p < 2; p++) {
    if (!dp.d.vivo(l, p) || !dp.d.escolheu[l][p]) continue;      // NADA
    if (dp.d.troca[l][p] >= 0) {
      d[p].tipo = DD_TROCA;
      d[p].arg = (uint8_t)dp.d.troca[l][p];
    } else if (dp.d.item[l][p]) {
      d[p].tipo = DD_ITEM;
      d[p].arg = dp.d.item[l][p];
      d[p].extra = dp.d.itemEm[l][p];
    } else {
      d[p].tipo = DD_GOLPE;
      d[p].arg = dp.d.slot[l][p];
      d[p].extra = dp.d.mega[l][p] ? 1 : 0;
      d[p].alvo = dp.d.alvo[l][p];
    }
  }
  pvpDecidePar(l, d);
}

// Quem mando entrar: pergunta por cada posicao minha que falta. Sem mais
// nenhuma, envia.
static void dpVsRepoeMeu() {
  uint8_t b[DU2_TIME];
  for (uint8_t p = 0; p < 2; p++) {
    const bool falta = dp.relevo ? (p == dp.repoe) : dp.d.precisaSubstituto(dp.eu, p);
    if (!falta || dp.vsQuem[p] >= 0) continue;
    const uint8_t n = dpBanco(b);
    if (!n) continue;                                  // um so para os dois lugares
    if (n == 1) { dp.vsQuem[p] = (int8_t)b[0]; continue; }
    dp.repoe = p;
    bt.msg[0] = 0;
    dp.fase = DF_REPOE;
    return;
  }
  DueloDecisao d[2];
  for (uint8_t p = 0; p < 2; p++)
    if (dp.vsQuem[p] >= 0) {
      d[p].tipo = DD_TROCA;
      d[p].arg = (uint8_t)dp.vsQuem[p];
    }
  dp.vsQuem[0] = dp.vsQuem[1] = -1;
  pvpDecidePar(dp.eu, d);
}

// Ida e Volta, Relevo, Huida: o dono dele escolhe, a outra espera.
static void dpVsRelevo(uint8_t l, uint8_t p) {
  dp.relevo = true;
  dp.vsLado = l;
  dp.repoe = p;
  dpVsAbre(PT_REPOE, (uint8_t)(1u << l));
  if (l == dp.eu) dpVsRepoeMeu();
}

// Entre rondas: entra quem falta entrar, um de cada vez; depois acaba, ou
// pergunta-se quem repoe, ou comeca a ronda seguinte.
static void dpVsRepoe() {
  if (dp.d.over) {
    dpEspelha(DU2_NINGUEM, DU2_NINGUEM);
    bt.msg[0] = 0;
    pvpFim(dp.d.winner);
    return;
  }
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      const int8_t i = dp.vsEntra[l][p];
      dp.vsEntra[l][p] = -1;
      if (i < 0 || !dp.d.precisaSubstituto(l, p)) continue;
      if (dp.d.substitui(l, p, (uint8_t)i) || dp.d.substituiProximo(l, p)) {
        dpEntrou(l, p);
        return;
      }
    }
  uint8_t precisa = 0;
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      if (dp.d.campo[l][p] < 0 && dp.idxVisto[l][p] >= 0) dpSincroniza(l, p);
      if (dp.d.precisaSubstituto(l, p)) precisa |= (uint8_t)(1u << l);
    }
  dp.relevo = false;
  if (precisa) {
    dpVsAbre(PT_REPOE, precisa);
    if (precisa & (1u << dp.eu)) dpVsRepoeMeu();
    return;
  }
  dpVsAbre(PT_TURNO, 3);
  dpAbreEscolha();
}

// As duas jogadas estao na mesa. Daqui ate ao proximo ponto so ha simulacao:
// nada do que a tela fizer pode mexer em dp.d.
void dpVsExecuta(uint8_t ponto) {
  const DueloDecisao *q[2][2] = { { &pvpQuer[0], &pvpQuerB[0] }, { &pvpQuer[1], &pvpQuerB[1] } };
  bt.phase = BP_MSG;
  bt.msg[0] = 0;
  dp.ate = millis();
  if (ponto == PT_REPOE && dp.relevo) {
    const uint8_t l = dp.vsLado, p = dp.repoe;
    dp.relevo = false;
    dp.d.assenta();
    if (q[l][p]->tipo != DD_TROCA || !dp.d.relevo(l, p, q[l][p]->arg))
      for (uint8_t i = 0; i < dp.d.n[l]; i++) if (dp.d.relevo(l, p, i)) break;
    dp.fase = DF_PROX;
    return;
  }
  if (ponto == PT_REPOE) {
    for (uint8_t l = 0; l < 2; l++)
      for (uint8_t p = 0; p < 2; p++)
        dp.vsEntra[l][p] = q[l][p]->tipo == DD_TROCA && q[l][p]->arg < DU2_TIME
                               ? (int8_t)q[l][p]->arg : (int8_t)-1;
    dp.d.assenta();
    dpVsRepoe();
    return;
  }
  dp.d.limpaEscolhas();
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      const DueloDecisao &x = *q[l][p];
      const Combatant *c = dp.d.em(l, p);
      if (!c || !dp.d.vivo(l, p)) continue;
      // Uma escolha que ja nao vale fica por fazer (as duas placas decidem
      // isso com o mesmo combate a frente): esse nao age nesta ronda.
      if (x.tipo == DD_TROCA) {
        dp.d.escolheTroca(l, p, x.arg);
      } else if (x.tipo == DD_ITEM) {
        if (x.extra < dp.d.n[l]) dp.d.escolheItem(l, p, x.arg, x.extra);
      } else if (x.tipo == DD_GOLPE) {
        const uint8_t al = x.alvo < 4 && x.alvo != DU2_POS(l, p) ? x.alvo : (uint8_t)DU2_NINGUEM;
        dp.d.escolhe(l, p, x.arg < c->nMoves ? x.arg : 0, al);
        if (x.extra & 1) dp.d.marcaMega(l, p);
      }
    }
  dp.d.assenta();
  dp.d.iniciaRonda();
  dp.ronda++;
  dp.fase = DF_PROX;
}

// Acabou o tempo: o que eu ja marquei fica, e a placa escolhe o resto.
void dpVsTempo() {
  bt.itemPick = 0;
  bt.phase = BP_MSG;
  bt.msg[0] = 0;
  uint8_t b[DU2_TIME];
  if (pvpPonto == PT_REPOE) {
    for (uint8_t p = 0; p < 2; p++) {
      const bool falta = dp.relevo ? (p == dp.repoe) : dp.d.precisaSubstituto(dp.eu, p);
      if (falta && dp.vsQuem[p] < 0 && dpBanco(b)) dp.vsQuem[p] = (int8_t)b[0];
    }
    dpVsRepoeMeu();
    return;
  }
  for (uint8_t p = 0; p < 2; p++) {
    if (!dp.d.vivo(dp.eu, p) || dp.d.escolheu[dp.eu][p]) continue;
    const Combatant &c = *dp.d.em(dp.eu, p);
    const uint8_t q = dp.d.vivo(dpEle(), p) ? p : (uint8_t)(p ^ 1);
    dpEspelha(DU2_POS(dp.eu, p), DU2_POS(dpEle(), q));
    uint8_t s = dp.sel[p] < c.nMoves ? dp.sel[p] : 0;
    if (c.nMoves && (!c.usesLeft[s] || bt.b.slotBloqueado(dp.eu, s)))
      for (uint8_t i = 0; i < c.nMoves; i++)
        if (c.usesLeft[i] && !bt.b.slotBloqueado(dp.eu, i)) { s = i; break; }
    dp.d.escolhe(dp.eu, p, s, DU2_POS(dpEle(), q));
  }
  dpVsManda();
}

// A placa fantasma do PC (troca_radio.cpp) joga pelo outro lado.
void dpVsFantasma(uint8_t lado, DueloDecisao d[2]) {
  if (pvpPonto == PT_REPOE) {
    int8_t ja = -1;
    for (uint8_t p = 0; p < 2; p++) {
      if (dp.relevo ? p != dp.repoe : !dp.d.precisaSubstituto(lado, p)) continue;
      for (uint8_t i = 0; i < dp.d.n[lado]; i++)
        if (dp.d.podeEntrar(lado, i) && (int8_t)i != ja) {
          d[p].tipo = DD_TROCA;
          d[p].arg = i;
          ja = (int8_t)i;
          break;
        }
    }
    return;
  }
  for (uint8_t p = 0; p < 2; p++) {
    if (!dp.d.vivo(lado, p)) continue;
    const uint8_t nm = dp.d.em(lado, p)->nMoves;
    d[p].tipo = DD_GOLPE;
    d[p].arg = nm ? (uint8_t)random(nm) : 0;
    d[p].alvo = DU2_POS(lado ^ 1, random(2));
  }
}

// battleStartPvp ja montou os dois times em pvpL e semeou o dado.
bool dpVsComeca(uint8_t n) {
  dp.vs = true;
  dp.eu = pvpEu;
  dp.tr = -1;
  dpZeraTela();
  dp.d.start(pvpL[0].mon, n, pvpL[1].mon, n);
  dp.d.empata = true;              // os dois lados juntos no chao: ninguem ganha
  dp.d.b.isTrainer = true;         // sem fuga nem captura
  dp.d.b.strictOrders = true;      // entre placas ninguem desobedece
  dpAbreTela(bt.bg);
  const uint8_t o = dpEle();
  musicPlay(MUS_TRAINER);
  cryPlay((uint16_t)dpDexDe(dp.d.time[o][dp.d.campo[o][0]]));
  dpFraseRival(dp.d.campo[o][0]);
  sfxPlay(SFX_TAP);
  dpDiz(1300);
  return true;
}

void dpVsSolta() {
  for (uint8_t l = 0; l < 2; l++)
    for (uint8_t p = 0; p < 2; p++) {
      dpSpr[l][p].unload();
      dpSprDe[l][p] = -1;
    }
  dp.on = dp.vs = false;
  dp.eu = 0;
  dp.anim = false;
  bt.dupla = false;
  bt.msg[0] = 0;
  bt.phase = BP_INTRO;
  bt.b = Battle();
}
