// AS ATIVIDADES (leva 96): o menu do botao do mapa, a Expedicao Mega e a
// mineracao. Aqui so a tela: o que se ganha esta em pet.cpp e a parede em
// mina.cpp. O nome do arquivo e de proposito: os .ino colam em ordem
// alfabetica e este usa avCarrega/avBicho de aventura.ino.
enum : uint8_t { AT_MENU, AT_PEDRA, AT_EQUIPE, AT_FORA, AT_VOLTA, AT_MINA, AT_FIM, AT_PESCA };
#define AT_CARD_X 58
#define AT_CARD_Y 86
#define AT_CARD_W 350
#define AT_CARD_H 60
#define AT_CARD_PASSO 68
#define AT_CARDS 4            // aventura, expedicao, mineracao, pesca (leva 101)
#define AT_BTN_X 133           // o botao de baixo, igual em todas
#define AT_BTN_Y 378
#define AT_BTN_W 200
#define AT_BTN_H 44
#define AT_MARGEM 10
#define AT_LINHAS 4
#define AT_LIN_Y 154
#define AT_LIN_PASSO 44
#define AT_SETA_Y 206
#define AT_USAR_X 262
#define AT_USAR_Y 198
#define AT_USAR_W 108
#define AT_USAR_H 34
#define MN_X 73
#define MN_Y 104
#define MN_CEL 32
#define MN_FERR_Y 398
#define MN_SAIR_MS 2500
#define AT_AZUL C565(0x62, 0x9c, 0xff)

bool atOpen = false;
uint8_t atTela = AT_MENU;
uint8_t atPedra = 0;           // o item escolhido
static uint8_t atLista[ITEM_COUNT];
static uint8_t atNLista = 0;
uint8_t atQual = 0;
static ExpCand atCand[EXP_LISTA];
uint8_t atNCand = 0, atPag = 0;
int8_t atEsc[3] = { -1, -1, -1 };
static ExpResumo atRes;
static uint32_t atEm = 0;      // quando a tela abriu
static PmdMon atMega;
static int16_t atMegaFila = -1;
static AvAtor atAtor[3];
static uint8_t atAtores = 0;   // bit k = carregado
Mina mina;
bool mnMarreta = false;
uint32_t mnSair = 0;
static uint32_t mnBateu = 0, mnFim = 0, mnBrilho[MINA_MAX_OBJ];
static int8_t mnPx = 0, mnPy = 0;
static uint8_t mnTipo = 0;
static uint8_t mnGanhos[MINA_MAX_OBJ], mnNGanhos = 0;

static void atSolta() {
  atMega.unload();
  atMegaFila = -1;
  for (AvAtor &a : atAtor) a.m.unload();
  atAtores = 0;
}

static void atAbrePesca();

static void atVai(uint8_t tela) {
  atTela = tela;
  atEm = millis();
}

void atFecha() {
  atSolta();
  atOpen = false;
}

void atAbre() {
  atOpen = true;
  atVai(AT_MENU);
}

// O relogio, lido no maximo uma vez por segundo (a casa desenha 10x por segundo).
static uint32_t atAgora() {
  static uint32_t lido = 0, e = 0;
  if (!e || millis() - lido > 1000 || millis() < lido) { e = rtcEpoch(); lido = millis(); }
  return e;
}

bool atPronta() { return pet.expAtiva() && pet.expFalta(atAgora()) == 0; }

// A tela dos tres andando, que se deixa aberta como a da aventura.
bool atPasseio() { return atOpen && atTela == AT_FORA; }

static void atMostraPedras() {
  atNLista = pet.expPedras(atLista, sizeof(atLista));
  atQual = 0;
  for (uint8_t i = 0; i < atNLista; i++) if (atLista[i] == atPedra) atQual = i;
  atPedra = atNLista ? atLista[atQual] : 0;
  atVai(AT_PEDRA);
}

static void atMostraEquipe() {
  atNCand = pet.expCandidatos(atPedra, atCand, EXP_LISTA);
  atPag = 0;
  // Ja vem com os tres melhores: quem nao quer escolher so aperta ENVIAR.
  for (uint8_t k = 0; k < 3; k++) atEsc[k] = k < atNCand ? (int8_t)k : (int8_t)-1;
  atVai(AT_EQUIPE);
}

static void atAbreExpedicao() {
  if (!pet.expAtiva()) { atMostraPedras(); return; }
  if (pet.expRecebe(rtcEpoch(), atRes)) {
    atPedra = atRes.item;
    sfxPlay(atRes.completa ? SFX_MEDAL : SFX_LEVEL);
    atVai(AT_VOLTA);
  } else {
    atVai(AT_FORA);
  }
}

static void atAbreMina() {
  if (!pet.minaComeca()) { sfxPlay(SFX_DENY); return; }
  sfxPlay(SFX_TAP);
  uint8_t f = pet.minaFragHoje();
  mina.nova((uint32_t)random(0x7FFFFFFF) + millis(), f > 2 ? 2 : f);
  mnMarreta = false;
  mnBateu = mnFim = mnSair = 0;
  memset(mnBrilho, 0, sizeof(mnBrilho));
  mnNGanhos = 0;
  atVai(AT_MINA);
}

// Fecha a conta da parede: UMA vez, no momento em que acaba e nao quando se
// fecha a tela (que pode ser so no dia seguinte, ou nunca).
static void mnAcaba() {
  if (mnFim) return;
  mnFim = millis() ? millis() : 1;
  mnNGanhos = 0;
  for (uint8_t k = 0; k < mina.nObj; k++)
    if (!mina.obj[k].ferro && mina.obj[k].achado) mnGanhos[mnNGanhos++] = MINA_TBL[mina.obj[k].q].id;
  pet.minaFim(mnGanhos, mnNGanhos);
}

static bool atEm1(int16_t x, int16_t y, int bx, int by, int w, int h, int m) {
  return x >= bx - m && x <= bx + w + m && y >= by - m && y <= by + h + m;
}
static bool atNoBotao(int16_t x, int16_t y) { return atEm1(x, y, AT_BTN_X, AT_BTN_Y, AT_BTN_W, AT_BTN_H, AT_MARGEM); }

static void atAndaPedra(int d) {
  if (atNLista < 2) return;
  atQual = (uint8_t)((atQual + atNLista + d) % atNLista);
  atPedra = atLista[atQual];
  sfxPlay(SFX_TAP);
}

static uint8_t atPaginas() { return atNCand ? (uint8_t)((atNCand + AT_LINHAS - 1) / AT_LINHAS) : 1; }
static void atAndaPag(int d) {
  const int p = atPag + d;
  if (p < 0 || p >= atPaginas()) return;
  atPag = (uint8_t)p;
  sfxPlay(SFX_TAP);
}

static void mnTap(int16_t x, int16_t y) {
  if (mnFim) {
    if (millis() - mnFim > 700) atVai(AT_FIM);
    return;
  }
  if (y >= MN_FERR_Y - 36) {
    if (x < 180) { mnMarreta = false; mnSair = 0; sfxPlay(SFX_TAP); }
    else if (x < 286) { mnMarreta = true; mnSair = 0; sfxPlay(SFX_TAP); }
    else {
      // Sair pede dois toques: encostar ali sem querer acabava a parede.
      sfxPlay(SFX_TAP);
      if (mnSair && millis() - mnSair < MN_SAIR_MS) { mnAcaba(); atVai(AT_FIM); }
      else mnSair = millis();
    }
    return;
  }
  // um pouco fora do quadro conta como a cela da beira
  if (!atEm1(x, y, MN_X, MN_Y, MINA_W * MN_CEL, MINA_H * MN_CEL, 12)) return;
  if (mnBateu && millis() - mnBateu < 120) return;
  int cx = (x - MN_X) / MN_CEL, cy = (y - MN_Y) / MN_CEL;
  cx = cx < 0 || x < MN_X ? 0 : cx >= MINA_W ? MINA_W - 1 : cx;
  cy = cy < 0 || y < MN_Y ? 0 : cy >= MINA_H ? MINA_H - 1 : cy;
  uint16_t novos = 0;
  mnTipo = mina.bate(cx, cy, mnMarreta, &novos);
  mnPx = (int8_t)cx;
  mnPy = (int8_t)cy;
  mnBateu = millis();
  mnSair = 0;
  for (uint8_t k = 0; k < mina.nObj; k++) if (novos & (1u << k)) mnBrilho[k] = mnBateu;
  if (mina.acabou()) {
    mnAcaba();
    sfxPlay(mina.faltam() ? SFX_BYE : SFX_MEDAL);
  } else {
    sfxPlay(novos ? SFX_LEVEL : mnTipo == MINA_BATEU_FERRO ? SFX_HIT_WEAK : mnMarreta ? SFX_HIT_SUPER : SFX_HIT);
  }
}

void atTap(int16_t x, int16_t y) {
  switch (atTela) {
    case AT_MENU:
      for (uint8_t k = 0; k < AT_CARDS; k++) {
        if (!atEm1(x, y, AT_CARD_X, AT_CARD_Y + k * AT_CARD_PASSO, AT_CARD_W, AT_CARD_H, 4)) continue;
        if (k == 0) { sfxPlay(SFX_TAP); atFecha(); aventuraComeca(); }
        else if (k == 1) { sfxPlay(SFX_TAP); atAbreExpedicao(); }
        else if (k == 2) atAbreMina();
        else atAbrePesca();
        return;
      }
      // Entre o ultimo cartao e o "voltar" sobra uma faixa morta: errar o
      // cartao por pouco nao fecha a tela.
      if (y > AT_BTN_Y || y < 62) { sfxPlay(SFX_TAP); atFecha(); }
      return;
    case AT_PEDRA:
      if (y < 78) { sfxPlay(SFX_TAP); atSolta(); atVai(AT_MENU); return; }
      if (!atPedra) { if (atNoBotao(x, y)) { sfxPlay(SFX_TAP); atVai(AT_MENU); } return; }
      if (atNoBotao(x, y)) { sfxPlay(SFX_TAP); atMostraEquipe(); return; }
      if (pet.ativ.livres && atEm1(x, y, AT_USAR_X, AT_USAR_Y, AT_USAR_W, AT_USAR_H, 8) && x < 382) {
        const uint8_t antes = pet.fragDe(atPedra);
        bool cheia = false;
        const uint8_t n = pet.fragUsaLivres(atPedra, &cheia);
        if (!n) { sfxPlay(SFX_DENY); return; }
        sfxPlay(cheia ? SFX_MEDAL : SFX_LEVEL);
        if (cheia) {
          atRes = ExpResumo();
          atRes.item = atPedra;
          atRes.antes = antes;
          atRes.depois = atRes.meta = Pet::expMeta(atPedra);
          atRes.ganho = n;
          atRes.completa = true;
          atVai(AT_VOLTA);
        }
        return;
      }
      if (y > 150 && y < 262) {
        if (x < 90) atAndaPedra(-1);
        else if (x > 382) atAndaPedra(1);
      }
      return;
    case AT_EQUIPE: {
      if (atNoBotao(x, y)) {
        ExpCand q[3];
        for (uint8_t k = 0; k < 3; k++) if (atEsc[k] >= 0) q[k] = atCand[atEsc[k]];
        if (pet.expComeca(rtcEpoch(), atPedra, q)) { sfxPlay(SFX_PLAY); atSolta(); atVai(AT_FORA); }
        else sfxPlay(SFX_DENY);
        return;
      }
      if (y < 50) { sfxPlay(SFX_TAP); atVai(AT_PEDRA); return; }
      if (y >= 68 && y < 146) {           // os tres circulos: tocar tira
        for (uint8_t k = 0; k < 3; k++)
          if (abs(x - (133 + k * 100)) < 44 && atEsc[k] >= 0) { atEsc[k] = -1; sfxPlay(SFX_TAP); return; }
        if (x < 90) atAndaPag(-1);
        else if (x > 376) atAndaPag(1);
        return;
      }
      for (uint8_t k = 0; k < AT_LINHAS; k++) {
        const int i = atPag * AT_LINHAS + k;
        if (i >= atNCand || !atEm1(x, y, AT_CARD_X, AT_LIN_Y + k * AT_LIN_PASSO, AT_CARD_W, 40, 1)) continue;
        for (int8_t &e : atEsc) if (e == i) { e = -1; sfxPlay(SFX_TAP); return; }
        for (int8_t &e : atEsc) if (e < 0) { e = (int8_t)i; sfxPlay(SFX_TAP); return; }
        sfxPlay(SFX_DENY);                // ja sao tres
        return;
      }
      return;
    }
    case AT_FORA:
      if (atNoBotao(x, y)) { sfxPlay(SFX_TAP); atSolta(); atVai(AT_MENU); }
      return;
    case AT_VOLTA:
      if (atNoBotao(x, y) && millis() - atEm > 600) { sfxPlay(SFX_TAP); atMostraPedras(); }
      return;
    case AT_MINA: mnTap(x, y); return;
    case AT_PESCA: return;   // a pesca recebe o dedo direto (pescaToca)
    case AT_FIM:
      if (atNoBotao(x, y)) { sfxPlay(SFX_TAP); atVai(AT_MENU); }
      return;
  }
}

// Deslizar: para o lado troca de pedra ou de pagina; para cima volta um passo.
// Na mineracao nao faz nada: ali o dedo esta sempre em cima da parede.
void atSwipe(int dir) {
  if (atTela == AT_PEDRA) atAndaPedra(dir > 0 ? -1 : 1);
  else if (atTela == AT_EQUIPE) atAndaPag(dir > 0 ? -1 : 1);
}
void atSwipeV(int dir) {
  if (dir > 0) return;
  if (atTela == AT_MENU) atFecha();
  else if (atTela == AT_PEDRA || atTela == AT_FORA) { atSolta(); atVai(AT_MENU); }
  else if (atTela == AT_EQUIPE) atVai(AT_PEDRA);
}

// ------------------------------------------------------------------ desenho
// Centrado em cx, do tamanho que couber em `larg`.
static void atTxt(const char *s, int cx, int y, uint8_t tam, uint16_t cor, int larg) {
  while (tam > 1 && textW(s, tam) > larg) tam--;
  gfx->setTextColor(cor);
  setSize(tam);
  setCur(cx - textW(s, tam) / 2, y);
  printT(s);
}

// A arte da mineracao: x2, direto no canvas e recortada no cristal. Sao
// umas cem por quadro; com fillRect a cada repeticao custava o triplo.
static void mnArte(const Art &a, int x0, int y0, bool branco = false) {
  uint16_t *fb = gfx->getFramebuffer();
  if (!fb) return;
  uint32_t px = 0;
  for (uint16_t i = 0; i + 1 < a.rleLen; i += 2) {
    uint8_t n = a.rle[i];
    const uint8_t idx = a.rle[i + 1];
    if (idx == ART_TRANSP) { px += n; continue; }
    const uint16_t cor = branco ? UI_WHITE : a.pal[idx];
    while (n) {
      const int r = (int)(px / a.w), c = (int)(px % a.w);
      const uint8_t t = n < a.w - c ? n : (uint8_t)(a.w - c);
      for (int k = 0; k < 2; k++) {
        const int y = y0 + r * 2 + k, dy = y - CY;
        if (dy < -230 || dy > 230) continue;
        const int m = (int)sqrtf((float)(231 * 231 - dy * dy));
        int xa = x0 + c * 2, xb = xa + t * 2;
        if (xa < CX - m) xa = CX - m;
        if (xb > CX + m) xb = CX + m;
        for (uint16_t *p = fb + y * LCD_WIDTH + xa, *f = fb + y * LCD_WIDTH + xb; p < f; p++) *p = cor;
      }
      px += t;
      n = (uint8_t)(n - t);
    }
  }
}

// A pedra que enche de cor de baixo para cima, conforme os fragmentos.
static void atPedraCheia(uint8_t id, int cx, int base, int s, int tem, int de) {
  if (!id || id >= ITEM_COUNT || !ART_ITEM[id] || !de) return;
  const Art &a = *ART_ITEM[id];
  static const int8_t D[4][2] = { { -2, 0 }, { 2, 0 }, { 0, -2 }, { 0, 2 } };
  for (auto &d : D) drawArtSolid(a, cx + d[0], base + d[1], s, tem >= de ? UI_WHITE : CARD_DIM);
  drawArt(a, cx, base, s);
  if (tem < de) drawArtSolid(a, cx, base, s, DEX_SIL, base - a.h * s * tem / de);
}

static void atBarra(int x, int y, int w, int tem, int de) {
  gfx->fillRoundRect(x, y, w, 12, 6, CARD_DIM);
  const int l = de ? w * tem / de : 0;
  if (l >= 12) gfx->fillRoundRect(x, y, l, 12, 6, AT_AZUL);
  else if (tem) gfx->fillCircle(x + 6, y + 6, 5, AT_AZUL);
}

static void atSeta(int cx, int cy, int dir) {
  gfx->fillCircle(cx, cy, 24, CARD_PAPER);
  gfx->drawCircle(cx, cy, 24, CARD_DIM);
  gfx->fillTriangle(cx + 9 * dir, cy, cx - 6 * dir, cy - 11, cx - 6 * dir, cy + 11, CARD_INK);
}

static void atFicha(int x, int y, int w, int h, uint16_t fio) {
  gfx->fillRoundRect(x, y, w, h, 14, CARD_PAPER);
  gfx->drawRoundRect(x, y, w, h, 14, fio);
  gfx->drawRoundRect(x + 1, y + 1, w - 2, h - 2, 13, fio);
}

static void atCara(int16_t dex, int cx, int cy, int lado) {
  const uint8_t *th = thumbs.get(dex);
  if (th) drawThumbFit(th, cx, cy, lado, false);
}

static void atBotao(uint16_t cor, const char *txt) { drawBotaoCartel(AT_BTN_X, AT_BTN_Y, AT_BTN_W, AT_BTN_H, cor, txt); }

static void atDesenhaMenu() {
  drawDexSkin();
  atTxt(T(S_AT_TITULO), CX, 52, 3, CARD_INK, 280);
  static const uint16_t COR[AT_CARDS] = { C565(0x5c, 0xb8, 0x5c), C565(0x62, 0x9c, 0xff), C565(0xd8, 0x98, 0x40),
                                          C565(0x40, 0xa8, 0xd8) };
  static const StrId TIT[AT_CARDS] = { S_AVENTURA, S_AT_EXP, S_AT_MINA, S_AT_PESCA },
                     SUB[AT_CARDS] = { S_AT_AV_SUB, S_AT_EXP_SUB, S_AT_MINA_SUB, S_AT_PESCA_SUB };
  for (uint8_t k = 0; k < AT_CARDS; k++) {
    const int y = AT_CARD_Y + k * AT_CARD_PASSO;
    // sem energia para minerar: apagado, como o botao de treinar
    const bool fraco = k >= 2 && !pet.canTrain();   // mina e pesca gastam energia
    atFicha(AT_CARD_X, y, AT_CARD_W, AT_CARD_H, fraco ? CARD_DIM : COR[k]);
    gfx->fillCircle(102, y + AT_CARD_H / 2, 26, fraco ? CARD_DIM : COR[k]);
    if (k == 0) atCara(pet.speciesId, 102, y + AT_CARD_H / 2, 40);
    if (k == 1) {
      uint8_t id = pet.ativ.item;
      if (Pet::expFila(id) < 0)
        for (uint16_t i = 1; i < ITEM_COUNT && Pet::expFila(id) < 0; i++) id = (uint8_t)i;
      if (ART_ITEM[id]) drawArt(*ART_ITEM[id], 102, y + AT_CARD_H / 2 + ART_ITEM[id]->h, 2);
    }
    // a picareta pela metade: no cartao mais baixo ela passava do circulo
    if (k == 2) drawArt(*MN_FERRAM[0][0], 102 - 9, y + AT_CARD_H / 2 + 2 + MN_FERRAM[0][0]->h / 2, 1);   // -9: a arte tem folga a esquerda
    if (k == 3 && ART_ITEM[217]) drawArt(*ART_ITEM[217], 102, y + AT_CARD_H / 2 + ART_ITEM[217]->h, 2);   // a Net Ball
    gfx->setTextColor(CARD_INK);
    printNaLargura(T(TIT[k]), 146, y + 10, 250, 2);
    const char *sub = T(fraco ? S_GYM_TIRED : SUB[k]);
    char b[64];
    uint16_t cor = DEX_VISTO;
    if (k == 1 && pet.expAtiva()) {
      const uint16_t f = pet.expFalta(atAgora());
      if (f) {
        char q[12];
        avTempo(q, sizeof(q), f);
        snprintf(b, sizeof(b), T(S_AT_VOLTA_FMT), q);
      } else {
        snprintf(b, sizeof(b), "%s", T(S_AT_CHEGOU));
      }
      sub = b;
      cor = f ? AT_AZUL : UI_BAR_OK;
    }
    gfx->setTextColor(cor);
    printNaLargura(sub, 146, y + 36, 250, k == 1 && pet.expAtiva() ? 2 : 1);
  }
  atTxt(T(S_BACK), CX, 396, 1, CARD_SOFT, 240);
}

static void atDesenhaPedra(uint32_t now) {
  drawDexSkin();
  atTxt(T(S_EX_QUAL), CX, 46, 2, CARD_INK, 268);
  if (!atPedra) {
    gfx->setTextColor(DEX_VISTO);
    drawWrapped(T(S_EX_SEM_MEGA), 190, 320, 2);
    atBotao(C565(0x60, 0x68, 0x78), T(S_AT_VOLTAR));
    return;
  }
  const int16_t fila = Pet::expFila(atPedra);
  const MegaForm &f = MEGA_TBL[fila];
  if (atMegaFila != fila) {
    atMega.unload();
    atMega.loadMega(fila, false);
    atMegaFila = fila;
  }
  static const uint16_t HALO[3] = { C565(0x14, 0x22, 0x36), C565(0x1b, 0x30, 0x4e), C565(0x24, 0x40, 0x68) };
  for (int k = 0; k < 3; k++) gfx->fillCircle(160, 158, 84 - k * 18, HALO[k]);
  if (atMega.has(PMD_IDLE)) {
    const PmdAct &a = atMega.acts[PMD_IDLE];
    // cabe nos dois sentidos: um Steelix de lado passava por cima da seta
    float k = 128.0f / (a.inkH() ? a.inkH() : 64);
    const float larg = (float)(a.inkR > a.inkL ? a.inkR - a.inkL + 1 : a.w);
    if (larg * k > 168.0f) k = 168.0f / larg;
    if (k > 3) k = 3;
    PetFx fx;
    fx.sx = fx.sy = k;
    drawPmdActM(atMega, PMD_IDLE, 160, 226, now - atEm, true, false, 1, &fx, 0);
  } else {
    atCara(f.base, 160, 158, 96);
  }
  const uint8_t meta = Pet::expMeta(atPedra), tem = pet.fragDe(atPedra);
  const Art *a = ART_ITEM[atPedra];
  if (a) atPedraCheia(atPedra, 316, 138 + a->h * 2, 4, tem, meta);
  if (pet.bag[atPedra] || pet.heldItem == atPedra || pet.quemLeva(atPedra) != 0xFF)
    atTxt(T(S_EX_JA_TEM), 316, 92, 1, UI_BAR_OK, 130);
  if (pet.ativ.livres) {
    char u[40];
    const uint16_t cabe = (uint16_t)(meta - tem);
    snprintf(u, sizeof(u), T(S_EX_USAR_FMT), (unsigned)(pet.ativ.livres < cabe ? pet.ativ.livres : cabe));
    gfx->fillRoundRect(AT_USAR_X, AT_USAR_Y, AT_USAR_W, AT_USAR_H, 12, C565(0x2c, 0x5a, 0xa8));
    gfx->drawRoundRect(AT_USAR_X, AT_USAR_Y, AT_USAR_W, AT_USAR_H, 12, AT_AZUL);
    atTxt(u, AT_USAR_X + AT_USAR_W / 2, AT_USAR_Y + (textW(u, 2) > AT_USAR_W - 8 ? 13 : 10), 2, UI_WHITE, AT_USAR_W - 8);
  }
  if (atNLista > 1) { atSeta(44, AT_SETA_Y, -1); atSeta(422, AT_SETA_Y, 1); }
  char b[64];
  atTxt(itemName(atPedra), CX, 248, 3, CARD_INK, 400);
  atBarra(113, 282, 240, tem, meta);
  snprintf(b, sizeof(b), T(S_EX_FRAG_FMT), (unsigned)tem, (unsigned)meta);
  atTxt(b, CX, 300, 2, DEX_VISTO, 360);
  atTxt(T(S_EX_AJUDA), CX, 325, 1, CARD_SOFT, 300);
  if (f.type2 != T_NONE && f.type2 != f.type1) {
    drawTypeChip(128, 340, 100, 26, f.type1, 1);
    drawTypeChip(238, 340, 100, 26, f.type2, 1);
  } else {
    drawTypeChip(183, 340, 100, 26, f.type1, 1);
  }
  atBotao(C565(0x3a, 0x78, 0xd8), T(S_EX_ESCOLHER));
}

static void atDesenhaEquipe() {
  drawDexSkin();
  atTxt(T(S_EX_QUEM), CX, 36, 3, CARD_INK, 230);
  uint8_t quantos = 0, soma = 0;
  for (uint8_t k = 0; k < 3; k++) {
    const int cx = 133 + k * 100;
    const bool tem = atEsc[k] >= 0;
    gfx->fillCircle(cx, 106, 36, CARD_PAPER);
    for (int r = 35; r < 38; r++) gfx->drawCircle(cx, 106, r, tem ? AT_AZUL : CARD_DIM);
    if (tem) {
      atCara(atCand[atEsc[k]].dex, cx, 106, 54);
      quantos++;
      soma = (uint8_t)(soma + atCand[atEsc[k]].nota);
    } else {
      gfx->fillRect(cx - 10, 105, 21, 3, CARD_SOFT);
      gfx->fillRect(cx - 1, 96, 3, 21, CARD_SOFT);
    }
  }
  if (atPaginas() > 1) {
    const uint16_t ce = atPag ? CARD_INK : CARD_DIM, cd = atPag + 1 < atPaginas() ? CARD_INK : CARD_DIM;
    gfx->fillTriangle(54, 118, 70, 106, 70, 130, ce);
    gfx->fillTriangle(412, 118, 396, 106, 396, 130, cd);
  }
  for (uint8_t k = 0; k < AT_LINHAS; k++) {
    const int i = atPag * AT_LINHAS + k, y = AT_LIN_Y + k * AT_LIN_PASSO;
    if (i >= atNCand) break;
    const ExpCand &p = atCand[i];
    bool vai = false;
    for (int8_t e : atEsc) if (e == i) vai = true;
    gfx->fillRoundRect(AT_CARD_X, y, AT_CARD_W, 40, 10, vai ? C565(0x1c, 0x38, 0x60) : CARD_PAPER);
    gfx->drawRoundRect(AT_CARD_X, y, AT_CARD_W, 40, 10, vai ? AT_AZUL : CARD_DIM);
    atCara(p.dex, 84, y + 20, 34);
    gfx->setTextColor(CARD_INK);
    printNaLargura(dexName(p.dex), 110, y + 5, 164, 2);
    char b[16];
    snprintf(b, sizeof(b), "%s%u", sigla("Lv"), p.nivel);
    gfx->setTextColor(DEX_VISTO);
    printNaLargura(b, 110, y + 26, 80, 1);
    if (p.shiny) drawShinyStar(ART_SHINY_S, 160, y + 30);
    const DexEntry &d = DEX_TBL[p.dex];
    drawTypeBadge(292, y + 20, d.type1);
    if (d.type2 != T_NONE && d.type2 != d.type1) drawTypeBadge(320, y + 20, d.type2);
    for (int e = 0; e < 3; e++)
      gfx->fillTriangle(346 + e * 18, y + 26, 360 + e * 18, y + 26, 353 + e * 18, y + 13, e < p.nota ? UI_BAR_OK : CARD_DIM);
  }
  char b[64];
  if (atNCand < 3) {
    gfx->setTextColor(UI_BAR_WARN);
    drawWrapped(T(S_EX_SEM_CAIXA), atNCand ? 300 : 220, 320, 2);
  } else if (quantos < 3) {
    atTxt(T(S_EX_TRES), CX, 342, 2, UI_BAR_WARN, 320);
  } else {
    snprintf(b, sizeof(b), T(S_EX_GANHO_FMT), (unsigned)Pet::expGanho(soma));
    atTxt(b, CX, 342, 2, UI_BAR_OK, 340);
  }
  atBotao(quantos == 3 ? C565(0x3a, 0x9a, 0x50) : C565(0x60, 0x68, 0x78), T(S_EX_ENVIAR));
}

static void atDesenhaFora(uint32_t now) {
  if (!atAtores) {
    bgImg.load(BG_CAVE);
    for (uint8_t k = 0; k < 3; k++)
      if (avCarrega(atAtor[k], pet.ativ.dex[k], (pet.ativ.brilho >> k) & 1, false, 0)) atAtores |= (uint8_t)(1 << k);
    if (!atAtores) atAtores = 0x80;        // sem cartao: nao tentar a cada quadro
  }
  drawBattleScene(now);
  // Lado a lado sem sair do cristal, o grande abrindo espaco.
  int larg[3], total = 0;
  for (int k = 0; k < 3; k++) { larg[k] = (atAtores >> k) & 1 ? avMeiaLargura(atAtor[k]) * 2 : 60; total += larg[k]; }
  const float f = total > 390 ? 390.0f / total : 1.0f;
  const uint32_t t = now - atEm;
  for (avPasso = 1; avPasso <= 2; avPasso++) {
    float x = CX - total * f / 2;
    for (int k = 2; k >= 0; k--) {
      const float l = larg[k] * f;
      if ((atAtores >> k) & 1)
        avBicho(atAtor[k], PMD_WALKR, true, (int)(x + l / 2 + 5 * sinf(t / 600.0f + k)), t + k * 130);
      x += l;
    }
  }
  avPasso = 0;
  gfx->fillRoundRect(103, 40, 260, 74, 16, CARD_PAPER);
  gfx->drawRoundRect(103, 40, 260, 74, 16, AT_AZUL);
  const uint8_t id = pet.ativ.item;
  if (ART_ITEM[id]) atPedraCheia(id, 138, 77 + ART_ITEM[id]->h, 2, pet.fragDe(id), Pet::expMeta(id));
  gfx->setTextColor(CARD_INK);
  printNaLargura(itemName(id), 170, 52, 184, 2);
  char q[12], b[64];
  avTempo(q, sizeof(q), pet.expFalta(atAgora()));
  snprintf(b, sizeof(b), T(S_AT_VOLTA_FMT), q);
  gfx->setTextColor(DEX_VISTO);
  printNaLargura(b, 170, 80, 184, 2);
  atBotao(C565(0x60, 0x68, 0x78), T(S_AT_VOLTAR));
}

static void atDesenhaVolta(uint32_t now) {
  drawDexSkin();
  const uint32_t t = now - atEm;
  const float p = t < 1200 ? t / 1200.0f : 1.0f;
  const int agora = atRes.antes + (int)((atRes.depois - atRes.antes) * p);
  const bool cheia = atRes.completa && t >= 1200;
  if (cheia)
    for (int k = 0; k < 12; k++) {
      const float an = k * (float)PI / 6 + t / 1500.0f, a2 = an + 0.16f;
      gfx->fillTriangle(CX, 158, CX + (int)(104 * cosf(an)), 158 + (int)(82 * sinf(an)),
                        CX + (int)(104 * cosf(a2)), 158 + (int)(82 * sinf(a2)), C565(0x2a, 0x4c, 0x88));
    }
  const bool deFora = atRes.dex[0] > 0;
  atTxt(T(cheia ? S_EX_COMPLETA : deFora ? S_EX_VOLTARAM : S_MN_FRAG), CX, 50, 2, cheia ? UI_BAR_WARN : CARD_INK, 270);
  if (ART_ITEM[atRes.item]) atPedraCheia(atRes.item, CX, 158 + ART_ITEM[atRes.item]->h * 5 / 2, 5, agora, atRes.meta);
  atTxt(itemName(atRes.item), CX, 242, 3, CARD_INK, 400);
  atBarra(113, 276, 240, agora, atRes.meta);
  char b[96];
  if (cheia) snprintf(b, sizeof(b), "%s", T(S_EX_MOCHILA));
  else snprintf(b, sizeof(b), T(S_EX_MAIS_FMT), (unsigned)atRes.ganho, (unsigned)atRes.depois, (unsigned)atRes.meta);
  atTxt(b, CX, 296, 2, UI_BAR_OK, 370);
  if (deFora) for (int k = 0; k < 3; k++) atCara(atRes.dex[k], 163 + k * 70, 344, 46);
  atBotao(C565(0x3a, 0x78, 0xd8), atRes.completa ? "OK" : T(S_EX_DE_NOVO));
}

static void atDesenhaMina(uint32_t now) {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, C565(0x5a, 0x4a, 0x34));
  mnArte(MN_FAIXA, 33, 48);
  // a rachadura vem da direita; a cada seis golpes, um pedaco inteiro
  int v = mina.golpes, x = 408 - 48;
  while (v > 6) { mnArte(*MN_RACHA[0], x, 48); x -= 48; v -= 6; }
  if (v > 0) mnArte(*MN_RACHA[v], x - 48, 48);
  mnArte(MN_FUNDO, MN_X, MN_Y);
  for (uint8_t k = 0; k < mina.nObj; k++) {
    const MinaObj &o = mina.obj[k];
    const uint32_t d = now - mnBrilho[k];
    mnArte(*(o.ferro ? MINA_FERRO[o.q] : MINA_TBL[o.q]).art, MN_X + o.x * MN_CEL, MN_Y + o.y * MN_CEL,
           o.achado && d < 600 && (d / 130) % 2 == 0);
  }
  for (int j = 0; j < MINA_H; j++)
    for (int i = 0; i < MINA_W; i++)
      if (mina.terra[j][i]) mnArte(*MN_TERRA[mina.terra[j][i]], MN_X + i * MN_CEL, MN_Y + j * MN_CEL);
  for (int k = 1; k <= 2; k++)
    gfx->drawRect(MN_X - k, MN_Y - k, MINA_W * MN_CEL + k * 2, MINA_H * MN_CEL + k * 2, C565(0x38, 0x2c, 0x1c));
  const uint32_t d = now - mnBateu;
  if (mnBateu && d < 400) {
    // os quadros do Anil: bate, levanta, e balanca duas vezes
    const uint8_t q = (uint8_t)(d / 50);
    const int X = MN_X + mnPx * MN_CEL, Y = MN_Y + mnPy * MN_CEL;
    const bool bate = q < 3;
    if (q < 4) mnArte(*MN_FAISCA[mnTipo == MINA_BATEU_FERRO ? 2 : mnMarreta ? 1 : 0], X - 64, Y - 64);
    mnArte(*MN_FERRAM[mnMarreta ? 1 : 0][bate ? 1 : 0], X - (bate ? 8 : 0), Y - 64 + (bate ? 8 : 0));
  }
  static const int FX[3] = { 138, 233, 328 };
  for (int k = 0; k < 3; k++) {
    const bool on = k < 2 ? mnMarreta == (k == 1) : mnSair && now - mnSair < MN_SAIR_MS;
    static const uint16_t C[3] = { C565(0x30, 0x50, 0xd8), C565(0xd0, 0x30, 0x30), C565(0xc0, 0x30, 0x30) };
    gfx->fillCircle(FX[k], MN_FERR_Y, 32, on ? C[k] : C565(0x3a, 0x30, 0x24));
    for (int r = 31; r < 34; r++) gfx->drawCircle(FX[k], MN_FERR_Y, r, on ? UI_WHITE : C565(0x80, 0x70, 0x58));
    if (k < 2) mnArte(*MN_FERRAM[k][0], FX[k] - (k ? 69 : 64), MN_FERR_Y - 48);
    else
      for (int g = -3; g <= 3; g++)
        for (int s = -1; s <= 1; s += 2)
          gfx->drawLine(FX[k] - 11 + g, MN_FERR_Y - 11 * s, FX[k] + 11 + g, MN_FERR_Y + 11 * s, UI_WHITE);
  }
  char b[48];
  if (mnFim) {
    const char *s = T(mina.faltam() ? S_MN_CAIU : S_MN_TUDO);
    if (mina.faltam()) {
      // a terra desce e cobre o quadro
      const uint32_t f = now - mnFim;
      const int h = f > 700 ? MINA_H * MN_CEL : (int)(f * MINA_H * MN_CEL / 700);
      gfx->fillRect(MN_X, MN_Y, MINA_W * MN_CEL, h, C565(0x2a, 0x20, 0x14));
    }
    uint8_t t = textW(s, 3) > 300 ? 2 : 3;
    if (!mina.faltam()) gfx->fillRect(MN_X, 206, MINA_W * MN_CEL, 48, C565(0x2a, 0x20, 0x14));
    printOutlined(centerX(s, t), 218, s, t, mina.faltam() ? UI_WHITE : UI_BAR_WARN);
    if (now - mnFim > 2200) atVai(AT_FIM);
  } else if (mnSair && now - mnSair < MN_SAIR_MS) {
    printOutlined(centerX(T(S_MN_SAIR), 2), 24, T(S_MN_SAIR), 2, UI_WHITE);
  } else {
    snprintf(b, sizeof(b), T(S_MN_FALTAM_FMT), (unsigned)mina.faltam());
    printOutlined(centerX(b, 2), 24, b, 2, UI_WHITE);
  }
}

static void atDesenhaFim() {
  drawDexSkin();
  atTxt(T(S_MN_ACHOU), CX, 54, 2, CARD_INK, 270);
  if (!mnNGanhos) atTxt(T(S_MN_NADA), CX, 210, 2, DEX_VISTO, 380);
  for (uint8_t k = 0; k < mnNGanhos && k < 3; k++) {
    const int y = 92 + k * 92;
    const uint8_t id = mnGanhos[k];
    atFicha(AT_CARD_X, y, AT_CARD_W, 82, id ? CARD_DIM : AT_AZUL);
    const Art *a = id ? ART_ITEM[id] : nullptr;
    if (a) drawArt(*a, 102, y + 41 + a->h, 2);
    if (!id) {
      for (const MinaCoisa &c : MINA_TBL)
        if (!c.id) { mnArte(*c.art, 102 - 48, y + 41 - 48); break; }
    }
    gfx->setTextColor(CARD_INK);
    printNaLargura(id ? itemName(id) : T(S_MN_FRAG), 152, y + 20, 244, 2);
    gfx->setTextColor(DEX_VISTO);
    printNaLargura(T(id ? S_EX_MOCHILA : S_MN_QUALQUER), 152, y + 50, 244, 1);
  }
  atBotao(C565(0x3a, 0x78, 0xd8), T(S_AT_VOLTAR));
}

// ------------------------------------------------------------------ PESCA
// (leva 101, pedido do dono: "la no modo aventura, pescar pokebolas e outros
// itens", sem Pokemon.) Tres lances por partida, a mesma energia da
// mineracao. Cada lance:
//   LANCA  toque na agua: a boia cai ali.
//   ESPERA uma sombra vem ate a boia, belisca de mentira 0-2 vezes e morde
//          de verdade ("!"). Tocar antes espanta a sombra (vem outra, nao
//          gasta o lance); nao tocar na janela da mordida = escapou.
//   PUXA   o arco da direita: segurar sobe a faixa verde, soltar desce. Com o
//          peixe dentro da faixa a barra da esquerda enche. FACIL de proposito
//          (pedido: "mais facil que na corrida"): faixa larga, peixe lento,
//          controle direto, sem inercia.
// O titular de tipo Agua fisga com mais folga e acha mais sombra grande.
enum : uint8_t { PE_LANCA, PE_ESPERA, PE_PUXA, PE_RESULTADO };
#define PE_LANCES 3
#define PE_AGUA_R 205         // a agua: o circulo menos a margem
#define PE_MARGEM_Y 372       // abaixo disto e a areia
#define PE_ARCO_R 196         // o arco do puxar
#define PE_ARCO_A 0.82f       // meia abertura do arco (rad)
#define PE_FAIXA 0.36f        // tamanho da faixa (0..1 do arco)
#define PE_SOBE 0.62f         // por segundo, segurando
#define PE_DESCE 0.50f        // por segundo, solto
#define PE_ENCHE 0.42f        // a barra, com o peixe na faixa
#define PE_ESVAZIA 0.16f      // e fora
#define PE_PUXA_MAX_MS 25000

// o que sai de cada tamanho de sombra (id do item, peso)
struct PeItem { uint8_t id, peso; };
static const PeItem PE_PEQ[] = { { 56, 40 }, { 28, 22 }, { 3, 18 }, { 29, 12 }, { 41, 8 } };
static const PeItem PE_MED[] = { { 57, 26 }, { 217, 18 }, { 2, 14 }, { 4, 10 }, { 30, 10 }, { 33, 12 }, { 13, 10 } };
static const PeItem PE_GRD[] = { { 58, 20 }, { 61, 14 }, { 228, 12 }, { 67, 8 }, { 68, 6 }, { 71, 6 },
                                 { 72, 6 }, { 73, 6 }, { 42, 6 }, { 1, 4 }, { 51, 4 }, { 53, 4 }, { 55, 4 } };

uint8_t peFase = PE_LANCA;
uint8_t peLance = 0;          // quantos lances ja foram
uint8_t peTam = 0;            // 0 pequena, 1 media, 2 grande
uint8_t peItem = 0;           // o que a sombra da vez carrega
bool pePegou = false;
uint32_t peT0 = 0;            // inicio da fase
int16_t peBx = CX, peBy = 200;          // a boia
float peSx = 0, peSy = 0, peSx0 = 0, peSy0 = 0;   // a sombra (e de onde saiu)
uint32_t peChega = 0;         // quando a sombra chega na boia
uint8_t peBeliscos = 0;       // os de mentira que faltam
uint32_t peProxBelisco = 0, peBeliscoAte = 0;
uint32_t peMorde = 0;         // a mordida de verdade (0 = ainda nao)
uint32_t peJanela = 700;
float peFaixa = 0.3f, pePeixe = 0.5f, peAlvo = 0.5f, peBarra = 0.35f, peVel = 0.2f;
uint32_t peTrocaAlvo = 0, peUlt = 0;
bool peSegura = false;
uint8_t peMsg = 0;            // 1 cedo, 2 escapou, 3 pegou
uint32_t peMsgAte = 0;
uint32_t peSair = 0;
int8_t peFundoFixo = -1;      // o teste escolhe o fundo
uint8_t peFundo = 9;          // o cenario: a agua da Misty (9) ou o mar fundo (24)

bool atPescando() { return atOpen && atTela == AT_PESCA; }

// onde a agua comeca, de cima: abaixo das pedras da Misty (bg 9) e do
// penhasco (bg 24); sem cartao, a agua desenhada vai ate o alto
static int peTopo() { return peFundo == 24 ? 190 : peFundo == 9 ? 140 : 90; }

static bool peAgua() {
  const DexEntry &d = DEX_TBL[pet.speciesId];
  return d.type1 == T_WATER || d.type2 == T_WATER;
}

// o sorteio de um tamanho de sombra (a tabela vai por numero e nao por
// ponteiro: o prototipo automatico do .ino sai antes da struct)
static uint8_t peSorteia(uint8_t tam) {
  const PeItem *t = tam == 2 ? PE_GRD : tam == 1 ? PE_MED : PE_PEQ;
  const uint8_t n = tam == 2 ? sizeof(PE_GRD) / sizeof(PE_GRD[0])
                  : tam == 1 ? sizeof(PE_MED) / sizeof(PE_MED[0]) : sizeof(PE_PEQ) / sizeof(PE_PEQ[0]);
  uint16_t tot = 0;
  for (uint8_t i = 0; i < n; i++) tot += t[i].peso;
  int r = (int)random(tot);
  for (uint8_t i = 0; i < n; i++) {
    r -= t[i].peso;
    if (r < 0) return t[i].id;
  }
  return t[0].id;
}

// uma sombra nova vem de longe ate a boia
static void peNovaSombra(uint32_t now) {
  const bool agua = peAgua();
  const int r = (int)random(100);
  peTam = r < (agua ? 17 : 12) ? 2 : r < (agua ? 55 : 45) ? 1 : 0;
  peItem = peSorteia(peTam);
  const float a = random(628) / 100.0f;
  peSx0 = peBx + 130 * cosf(a);
  peSy0 = peBy + 130 * sinf(a);
  // a sombra nasce DENTRO da agua: nem na areia, nem na paisagem de cima
  // (pedras, penhasco), nem fora do circulo da tela
  if (peSy0 > PE_MARGEM_Y - 24) peSy0 = PE_MARGEM_Y - 24;
  if (peSy0 < peTopo() + 12) peSy0 = peTopo() + 12;
  if (peSx0 < CX - 170) peSx0 = CX - 170;
  if (peSx0 > CX + 170) peSx0 = CX + 170;
  peSx = peSx0;
  peSy = peSy0;
  peT0 = now;
  peChega = now + 1500 + (uint32_t)random(1500);
  peBeliscos = (uint8_t)random(3);
  peProxBelisco = peChega + 500 + (uint32_t)random(500);
  peBeliscoAte = 0;
  peMorde = 0;
  peJanela = agua ? 950 : 750;
}

static void peLanca(int16_t x, int16_t y, uint32_t now) {
  // a boia fica na agua, longe da beira e da areia
  int dx = x - CX, dy = y - CY;
  float d = sqrtf((float)(dx * dx + dy * dy));
  if (d > PE_AGUA_R - 40) { x = (int16_t)(CX + dx * (PE_AGUA_R - 40) / d); y = (int16_t)(CY + dy * (PE_AGUA_R - 40) / d); }
  if (y > PE_MARGEM_Y - 50) y = PE_MARGEM_Y - 50;
  if (y < peTopo() + 30) y = (int16_t)(peTopo() + 30);
  peBx = x;
  peBy = y;
  peFase = PE_ESPERA;
  sfxPlay(SFX_TAP);
  peNovaSombra(now);
}

static void peResultado(bool pegou, uint32_t now) {
  pePegou = pegou;
  peFase = PE_RESULTADO;
  peT0 = now;
  peMsg = pegou ? 3 : 2;
  peMsgAte = now + 1600;
  peLance++;
  if (pegou && mnNGanhos < PE_LANCES) mnGanhos[mnNGanhos++] = peItem;
  sfxPlay(pegou ? SFX_MEDAL : SFX_BYE);
}

static void peAcaba() {
  // a mochila recebe na hora em que acaba, como a mineracao
  pet.minaFim(mnGanhos, mnNGanhos);
  atVai(AT_FIM);
}

static void atAbrePesca() {
  if (!pet.minaComeca()) { sfxPlay(SFX_DENY); return; }
  sfxPlay(SFX_TAP);
  peFase = PE_LANCA;
  peLance = 0;
  mnNGanhos = 0;
  peMsg = 0;
  peMsgAte = peSair = 0;
  peSegura = false;
  peFundo = peFundoFixo >= 0 ? (uint8_t)peFundoFixo : (random(2) ? 9 : 24);
  atVai(AT_PESCA);
}

// o dedo encostou (vem direto do handleTouch, sem esperar soltar)
void pescaToca(int16_t x, int16_t y) {
  const uint32_t now = millis();
  peSegura = true;
  if (y < 64) {   // sair pede dois toques, como na mineracao
    if (peSair && now - peSair < MN_SAIR_MS) { peAcaba(); return; }
    peSair = now;
    sfxPlay(SFX_TAP);
    return;
  }
  peSair = 0;
  if (peFase == PE_LANCA) { peLanca(x, y, now); return; }
  if (peFase == PE_ESPERA) {
    if (peMorde && now - peMorde <= peJanela) {
      // fisgou: comeca a puxar
      peFase = PE_PUXA;
      peT0 = peUlt = now;
      peFaixa = 0.32f;
      pePeixe = 0.6f;
      peAlvo = 0.6f;
      peBarra = 0.35f;
      peVel = peTam == 2 ? 0.30f : peTam == 1 ? 0.22f : 0.15f;
      peTrocaAlvo = now + 900;
      sfxPlay(SFX_PLAY);
      return;
    }
    // cedo demais: espanta, vem outra (o lance nao se perde)
    peMsg = 1;
    peMsgAte = now + 900;
    sfxPlay(SFX_DENY);
    peNovaSombra(now + 700);
    return;
  }
}
void pescaSolta() { peSegura = false; }

static void pescaTick(uint32_t now) {
  if (peFase == PE_ESPERA) {
    if ((int32_t)(now - peT0) < 0) return;   // a nova sombra ainda vai sair
    const float k = peChega > peT0 ? (float)(now - peT0) / (float)(peChega - peT0) : 1.0f;
    const float q = k > 1 ? 1 : k;
    peSx = peSx0 + (peBx - peSx0) * q;
    peSy = peSy0 + (peBy + 14 - peSy0) * q;
    if (k < 1) return;
    if (!peMorde) {
      if (peBeliscos && (int32_t)(now - peProxBelisco) >= 0) {
        peBeliscos--;
        peBeliscoAte = now + 160;
        peProxBelisco = now + 650 + (uint32_t)random(500);
        sfxPlay(SFX_HIT_WEAK);
      } else if (!peBeliscos && (int32_t)(now - peProxBelisco) >= 0) {
        peMorde = now;
        sfxPlay(SFX_HIT_SUPER);
      }
    } else if (now - peMorde > peJanela) {
      peResultado(false, now);
    }
  } else if (peFase == PE_PUXA) {
    const float dt = (now - peUlt) / 1000.0f;
    peUlt = now;
    const float faixa = PE_FAIXA + (peAgua() ? 0.06f : 0);
    peFaixa += (peSegura ? PE_SOBE : -PE_DESCE) * dt;
    if (peFaixa < 0) peFaixa = 0;
    if (peFaixa > 1 - faixa) peFaixa = 1 - faixa;
    // o peixe vai devagar ate um alvo e troca de ideia de vez em quando
    if ((int32_t)(now - peTrocaAlvo) >= 0 || fabsf(peAlvo - pePeixe) < 0.02f) {
      // nada do meio para cima: a faixa parada no fundo nao pega ele sozinha
      peAlvo = 0.30f + random(64) / 100.0f;
      peTrocaAlvo = now + 1100 + (uint32_t)random(1300);
    }
    const float passo = peVel * dt;
    if (peAlvo > pePeixe) pePeixe = pePeixe + passo > peAlvo ? peAlvo : pePeixe + passo;
    else pePeixe = pePeixe - passo < peAlvo ? peAlvo : pePeixe - passo;
    const bool dentro = pePeixe >= peFaixa && pePeixe <= peFaixa + faixa;
    peBarra += (dentro ? PE_ENCHE : -PE_ESVAZIA) * dt;
    if (peBarra >= 1) { peBarra = 1; peResultado(true, now); }
    else if (peBarra <= 0 || now - peT0 > PE_PUXA_MAX_MS) { peBarra = 0; peResultado(false, now); }
  } else if (peFase == PE_RESULTADO) {
    if (now - peT0 > 1600) {
      if (peLance >= PE_LANCES) peAcaba();
      else peFase = PE_LANCA;
    }
  }
}

// um ponto do arco: u = 0 embaixo, 1 em cima; lado +1 direita, -1 esquerda
static void peArcoPt(float u, int lado, int r, int *x, int *y) {
  const float a = PE_ARCO_A - 2 * PE_ARCO_A * u;
  *x = CX + lado * (int)(r * cosf(a));
  *y = CY + (int)(r * sinf(a));
}

static void peArco(float u0, float u1, int lado, int grosso, uint16_t cor) {
  const int n = (int)((u1 - u0) * 40) + 1;
  for (int i = 0; i <= n; i++) {
    int x, y;
    peArcoPt(u0 + (u1 - u0) * i / n, lado, PE_ARCO_R, &x, &y);
    gfx->fillCircle(x, y, grosso, cor);
  }
}

// texto com contorno, do tamanho que couber (o fundo do cartao e cheio de detalhe)
static void peTxt(const char *t, int y, uint8_t tam, uint16_t cor, int larg) {
  while (tam > 1 && textW(t, tam) > larg) tam--;
  printOutlined(centerX(t, tam), y, t, tam, cor);
}

static void atDesenhaPesca(uint32_t now) {
  pescaTick(now);
  if (atTela != AT_PESCA) return;   // acabou dentro do tick
  // a agua, com ondinhas que andam, e a areia embaixo
  // o fundo de agua do cartao; sem cartao, a agua desenhada
  if (!drawSceneBg(peFundo)) {
    gfx->fillScreen(RGB565_BLACK);
    gfx->fillCircle(CX, CY, 232, C565(0x2a, 0x6c, 0xb8));
    gfx->fillCircle(CX, CY - 40, 150, C565(0x30, 0x78, 0xc4));
    for (int k = 0; k < 9; k++) {
      const int y = 80 + k * 34;
      const int x = CX - 150 + (int)((now / 40 + k * 53) % 300);
      gfx->drawFastHLine(x - 14, y, 28, C565(0x6c, 0xa8, 0xe8));
    }
  }
  gfx->fillRect(0, PE_MARGEM_Y, 466, 466 - PE_MARGEM_Y, C565(0xd8, 0xc0, 0x80));
  gfx->drawFastHLine(0, PE_MARGEM_Y, 466, C565(0xf0, 0xe8, 0xc8));
  gfx->drawFastHLine(0, PE_MARGEM_Y + 1, 466, C565(0xf0, 0xe8, 0xc8));

  // o bicho na areia, pequeno, e a linha ate a boia
  const int px = CX, py = PE_MARGEM_Y + 36;
  const bool linha = peFase == PE_ESPERA || peFase == PE_PUXA;
  if (linha) {
    int by = peBy;
    if (peBeliscoAte && (int32_t)(peBeliscoAte - now) > 0) by += 4;
    if (peMorde || peFase == PE_PUXA) by += 8 + (int)(3 * sinf(now * 0.05f));
    gfx->drawLine(px + 30, py - 40, peBx, by, UI_WHITE);
    // a sombra (embaixo da boia)
    if ((int32_t)(now - peT0) >= 0 || peFase == PE_PUXA) {
      const int rx = peTam == 2 ? 30 : peTam == 1 ? 21 : 14;
      const int sx = peFase == PE_PUXA ? peBx + (int)(6 * sinf(now * 0.03f)) : (int)peSx;
      const int sy = peFase == PE_PUXA ? peBy + 14 : (int)peSy;
      gfx->fillEllipse(sx, sy, rx, rx * 6 / 10, C565(0x0c, 0x1c, 0x34));
    }
    // a boia
    // a boia: metade de cima vermelha, so dentro do circulo (um retangulo
    // deixava os cantos de fora, a "marquinha quadrada" que o dono viu)
    gfx->fillCircle(peBx, by, 9, UI_WHITE);
    for (int dy = -9; dy < 0; dy++) {
      const int m = (int)sqrtf((float)(81 - dy * dy));
      gfx->drawFastHLine(peBx - m, by + dy, 2 * m + 1, UI_BAR_BAD);
    }
    gfx->drawCircle(peBx, by, 10, RGB565_BLACK);
    if (peMorde && peFase == PE_ESPERA) {
      for (int r = 16; r < 30; r += 6) gfx->drawCircle(peBx, by, r + (int)((now - peMorde) / 40) % 10, UI_WHITE);
      printOutlined(peBx - 10, by - 72, "!", 4, UI_BAR_WARN);   // depois dos aneis: o ponto nao some
    }
  }
  drawGymMonCabe(PMD_IDLE, px, py - 34, 44, now);

  // o puxar: o arco da direita (faixa + peixe) e a barra da esquerda
  if (peFase == PE_PUXA) {
    const float faixa = PE_FAIXA + (peAgua() ? 0.06f : 0);
    peArco(0, 1, 1, 9, RGB565_BLACK);
    peArco(0, 1, 1, 7, C565(0x1a, 0x30, 0x50));
    peArco(peFaixa, peFaixa + faixa, 1, 7, UI_BAR_OK);
    int fx, fy;
    peArcoPt(pePeixe, 1, PE_ARCO_R, &fx, &fy);
    gfx->fillEllipse(fx, fy, 11, 7, RGB565_BLACK);
    gfx->fillEllipse(fx, fy, 9, 5, C565(0xf8, 0xa0, 0x40));
    gfx->fillTriangle(fx + 7, fy, fx + 15, fy - 6, fx + 15, fy + 6, C565(0xf8, 0xa0, 0x40));
    peArco(0, 1, -1, 9, RGB565_BLACK);
    peArco(0, 1, -1, 7, UI_TRACK);
    if (peBarra > 0.01f) peArco(0, peBarra, -1, 7, peBarra < 0.25f ? UI_BAR_BAD : UI_BAR_WARN);
  }

  // o recado de cima e os lances
  const char *msg = nullptr;
  uint16_t cor = UI_WHITE;
  char b[64];
  if (peSair && now - peSair < MN_SAIR_MS) msg = T(S_MN_SAIR);
  else if (peMsgAte && (int32_t)(peMsgAte - now) > 0) {
    msg = peMsg == 1 ? T(S_PE_CEDO) : peMsg == 2 ? T(S_PE_ESCAPOU) : T(S_PE_PEGOU);
    cor = peMsg == 3 ? UI_BAR_OK : peMsg == 2 ? UI_BAR_BAD : UI_BAR_WARN;
  } else if (peFase == PE_PUXA) msg = T(S_PE_PUXA);
  if (msg) peTxt(msg, 64, 2, cor, 300);
  // a dica de lancar vai no meio da agua, onde cabe grande
  if (peFase == PE_LANCA && !(peMsgAte && (int32_t)(peMsgAte - now) > 0) && !(peSair && now - peSair < MN_SAIR_MS))
    peTxt(T(S_PE_LANCA), 200, 2, UI_WHITE, 380);
  if (peFase == PE_RESULTADO && pePegou && ART_ITEM[peItem]) {
    gfx->fillCircle(CX, 200, 52, C565(0xf0, 0xf0, 0xf0));
    drawArt(*ART_ITEM[peItem], CX, 200 + ART_ITEM[peItem]->h, 3);
    peTxt(itemName(peItem), 266, 2, UI_WHITE, 320);
  }
  snprintf(b, sizeof(b), T(S_PE_LANCES_FMT), (unsigned)(PE_LANCES - peLance));
  peTxt(b, 40, 1, UI_WHITE, 200);
}

void renderAtividades() {
  const uint32_t now = millis();
  if (atTela == AT_FORA && atPronta()) atAbreExpedicao();
  switch (atTela) {
    case AT_MENU: atDesenhaMenu(); break;
    case AT_PEDRA: atDesenhaPedra(now); break;
    case AT_EQUIPE: atDesenhaEquipe(); break;
    case AT_FORA: atDesenhaFora(now); break;
    case AT_VOLTA: atDesenhaVolta(now); break;
    case AT_MINA: atDesenhaMina(now); break;
    case AT_PESCA: atDesenhaPesca(now); break;
    default: atDesenhaFim(); break;
  }
  avisoDeSave();
}
