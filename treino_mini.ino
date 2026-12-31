// OS MINIJOGOS DO TREINO (leva 101).
//
// Antes o saco de tipos servia para os seis EVs. Um jogador (dagonom,
// 30/12) pediu um minijogo por atributo, e o dono ja tinha pensado nisso
// para o treino da Ilha. Esta leva traz os dois primeiros; os outros
// atributos seguem no saco ate chegar a vez deles:
//
//   DEFESA     -> GUARDA:  o ataque vem de um dos 4 lados; toque o lado
//                          antes de ele chegar. Em cima da hora = perfeito.
//   VELOCIDADE -> CORRIDA: segure o dedo e solte na faixa verde para um
//                          pique; acaba quando alguem cruza a chegada.
//   ATAQUE     -> QUEBRA-PEDRA: toque rapido; 15 s, pedras cada vez mais duras.
//   PS         -> FOLEGO: notas descem em 2 pistas; toque o lado no ritmo.
//   DEF. ESP.  -> CONCENTRACAO: as 4 fatias do X acendem em ordem; repita.
//
// Guarda e Corrida nao tem relogio (pedido do dono depois de jogar na
// placa): 12 ataques; a bandeira. O Quebra-pedra TEM (marretar pede pressa). Todos usam o mesmo gymScore e o mesmo Pet::trainEV(): 2 pontos
// por EV, 12 no maximo.

// JOGO_SACO/GUARDA/CORRIDA e gymJogo moram em TamaPoke.ino (o .ino principal
// e lido primeiro e ja os usa).

uint8_t jogoDoStat(uint8_t ev) {
  if (ev == EV_DEF) return JOGO_GUARDA;
  if (ev == EV_SPE) return JOGO_CORRIDA;
  if (ev == EV_ATK) return JOGO_QUEBRA;
  if (ev == EV_HP) return JOGO_FOLEGO;
  if (ev == EV_SPD) return JOGO_CONCENTRA;
  return JOGO_SACO;
}

// Durante a Guarda e a Corrida o toque no alto e um lado do jogo, nao o
// "sair": a rodada so dura 15 s.
bool gymTopoSai() {
  return !(gymPhase == GYM_ROUND && gymJogo != JOGO_SACO);
}

static void drawGymMonAct(uint8_t act, int px, int baseY, uint32_t t) {
  if (pmd.loaded) drawPmdAct(act, px, baseY, t, true, false, 3);
  else drawGymMon(px, baseY);
}

// O bicho DENTRO de um circulo de raio `raio` em volta de (px, cy): na
// Guarda e na Concentracao ele fica no miolo do X, e um bicho grande
// (Wailord) passava por cima das fatias. Mede o tamanho que o sprite vai
// ter (as mesmas contas do drawPmdActM) e, se a diagonal nao cabe,
// encolhe tudo por igual. Os pequenos ficam como sempre.
float gymMonDiag = 0, gymMonK = 1;   // o que saiu, para os testes
void drawGymMonCabe(uint8_t act, int px, int cy, int raio, uint32_t t) {
  if (!pmd.loaded || !pmd.acts[act].frames) { drawGymMon(px, cy + 44); return; }
  const PmdAct &a = pmd.acts[act];
  const float quiere = altoPedido(-1, HOME_K);
  const uint8_t s = escalaDibujo(pmd, a, 3, quiere);
  const float talla = factorTinta(a, s, quiere, HOME_ALTO_MAX);
  const float alto = a.inkH() * s * talla;
  const int larguraTinta = a.inkR > a.inkL ? a.inkR - a.inkL : a.w;
  const float largo = larguraTinta * s * talla;
  const float diag = sqrtf(alto * alto + largo * largo);
  float k = 1.0f;
  if (diag > 2.0f * raio) k = 2.0f * raio / diag;
  gymMonDiag = diag * k;
  gymMonK = k;
  // os pes ficam a meia altura abaixo do centro: o bicho fica no meio
  const int chao = cy + (int)(alto * k / 2) + 4;
  if (k >= 1.0f) { drawPmdAct(act, px, chao, t, true, false, 3); return; }
  PetFx fx;
  fx.sx = fx.sy = k;
  drawPmdAct(act, px, chao, t, true, false, 3, &fx);
}

// O placar e a barra de tempo dos minijogos novos: o placar em cima, a
// barra embaixo, fora do caminho dos ataques e da pista.
static void gymHud(uint32_t now, int barY) {
  char hdr[24];
  snprintf(hdr, sizeof(hdr), T(S_SCORE_FMT), (unsigned)gymScore);
  // faixa escura atras: o fundo pode ser claro (a lua, a neve) e o branco sumia
  // Tamanho 2 em y=26: no topo o circulo e estreito e o tamanho 3 ja nao
  // cabia ("PONTOS: 11" virava "PONTOS: .." pelo corte do cristal).
  const int hx = centerX(hdr, 2), hw = (int)strlen(hdr) * 12;
  gfx->fillRoundRect(hx - 10, 20, hw + 20, 28, 12, C565(0x14, 0x18, 0x24));
  printOutlined(hx, 26, hdr, 2, UI_WHITE);
  if (barY < 0) return;   // a Guarda conta tentativas, nao tempo
  uint32_t left = timeLeft(gymUntil) ? gymUntil - now : 0;
  int bw = 180, fw = (int)((uint32_t)bw * left / GYM_MS);
  gfx->fillRoundRect(CX - bw / 2, barY, bw, 10, 4, UI_TRACK);
  if (fw > 2)
    gfx->fillRoundRect(CX - bw / 2, barY, fw, 10, 4,
                       left < 4000 ? UI_BAR_BAD : UI_BAR_OK);
}

// ===================================================================
// GUARDA
// ===================================================================
#define GD_CY 236         // o centro da arena (o bicho)
#define GD_R0 168         // de onde o ataque sai
#define GD_R1 92          // o escudo: chegou aqui sem bloqueio, acertou
#define GD_MORTO 40       // tocar em cima do bicho nao e lado nenhum
#define GD_PERF 0.62f     // daqui em diante do caminho, bloquear e perfeito
// Por TENTATIVAS, nao por tempo (pedido do dono na placa): contra o relogio,
// esperar o perfeito nao compensava -- a demora comia ataques.
#define GD_TENTATIVAS 12
#define GD_FIM_MS 900     // depois do ultimo, o veredicto ainda aparece

bool gdAtivo = false;     // ha um ataque a caminho
uint8_t gdDir = 0;        // 0 cima, 1 direita, 2 baixo, 3 esquerda
uint8_t gdTipo = 1;       // so a cor da bola
uint32_t gdT0 = 0, gdDur = 1500, gdProx = 0;
uint8_t gdFxDir = 0;      // o escudo que acendeu
uint32_t gdFxAte = 0;
bool gdFxBom = true;
uint32_t gdAiAte = 0;     // levou o golpe: anima a dor ate aqui
uint8_t gdRepete = 0;     // nunca tres seguidos do mesmo lado
uint8_t gdSaidos = 0;     // ataques que ja sairam
uint8_t gdFeitos = 0;     // ataques ja resolvidos
uint8_t gdRes[GD_TENTATIVAS];   // 0 falta, 1 bloqueou, 2 perfeito, 3 levou
uint32_t gdInicio = 0;
uint32_t gdFimEm = 0;     // quando a rodada fecha (0 = ainda nao)

static const int8_t GD_DX[4] = { 0, 1, 0, -1 };
static const int8_t GD_DY[4] = { -1, 0, 1, 0 };

void guardaInicia() {
  gdAtivo = false;
  gdProx = millis() + 700;   // respiro para ler a dica
  gdFxAte = 0;
  gdAiAte = 0;
  gdRepete = 0;
  gdSaidos = 0;
  gdFeitos = 0;
  memset(gdRes, 0, sizeof(gdRes));
  gdInicio = millis();
  gdFimEm = 0;
  // o relogio do treino vira so um teto de seguranca: quem fecha e a 12a
  gymUntil = millis() + 90000;
}

// um ataque terminou (bloqueado ou nao)
static void guardaResolve(uint32_t now, uint8_t res) {
  gdAtivo = false;
  if (gdFeitos < GD_TENTATIVAS) gdRes[gdFeitos] = res;
  gdFeitos++;
  if (gdFeitos >= GD_TENTATIVAS) gdFimEm = now + GD_FIM_MS;
}

// quanto do caminho o ataque ja andou (0 saiu, 1 chegou)
float guardaProgresso(uint32_t now) {
  if (!gdAtivo || !gdDur) return 0;
  float p = (float)(now - gdT0) / gdDur;
  return p > 1 ? 1 : p;
}

static void guardaSolta(uint32_t now) {
  uint8_t d = (uint8_t)random(4);
  if (gdRepete >= 1 && d == gdDir) d = (uint8_t)((d + 1 + random(3)) % 4);
  gdRepete = d == gdDir ? gdRepete + 1 : 0;
  gdDir = d;
  gdTipo = (uint8_t)(1 + random(T_COUNT - 1));
  // acelera a cada ataque: 1,5 s o primeiro, 0,75 s o ultimo
  gdDur = 1500 - (uint32_t)(750UL * gdSaidos / (GD_TENTATIVAS - 1));
  gdSaidos++;
  gdT0 = now;
  gdAtivo = true;
}

void guardaTick(uint32_t now) {
  if (!gdAtivo) {
    if (gdSaidos < GD_TENTATIVAS && (int32_t)(now - gdProx) >= 0) guardaSolta(now);
    return;
  }
  if (now - gdT0 >= gdDur) {           // chegou: acertou o bicho
    guardaResolve(now, 3);
    gymChain = 0;
    gymVerdict = 0;
    gymFlash = now;
    gymShake = 14;
    gdAiAte = now + 500;
    gdProx = now + 380;
    sfxPlay(SFX_DENY);
  }
}

void guardaTap(int16_t x, int16_t y) {
  int dx = x - CX, dy = y - GD_CY;
  if (dx * dx + dy * dy < GD_MORTO * GD_MORTO) return;
  uint8_t lado = abs(dx) > abs(dy) ? (dx > 0 ? 1 : 3) : (dy < 0 ? 0 : 2);
  uint32_t now = millis();
  gdFxDir = lado;
  gdFxAte = now + 260;
  if (!gdAtivo) { gdFxBom = true; return; }   // escudo no vazio: nao custa
  if (lado == gdDir) {
    bool perf = guardaProgresso(now) >= GD_PERF;
    gymChain++;
    gymScore = (uint16_t)(gymScore + (perf ? 3 : 2) + (gymChain >= 3 ? 1 : 0));
    gymVerdict = perf ? 2 : 1;
    gdFxBom = true;
    guardaResolve(now, perf ? 2 : 1);
    gdProx = now + 260;
    sfxPlay(perf ? SFX_MEDAL : SFX_PLAY);
  } else {
    // o lado errado: gasta a tentativa e o golpe entra
    gymChain = 0;
    gymVerdict = 3;
    gdFxBom = false;
    guardaResolve(now, 3);
    gymShake = 14;
    gdAiAte = now + 500;
    gdProx = now + 380;
    sfxPlay(SFX_DENY);
  }
  gymFlash = now;
}

// um arco de escudo: bolinhas ao longo de 70 graus em volta do lado
static void guardaArco(uint8_t lado, uint16_t cor, int grosso) {
  const float base = lado == 0 ? -1.5708f : lado == 1 ? 0 : lado == 2 ? 1.5708f : 3.1416f;
  for (int k = -6; k <= 6; k++) {
    float a = base + k * 0.1f;
    int px = CX + (int)(GD_R1 * cosf(a)), py = GD_CY + (int)(GD_R1 * sinf(a));
    gfx->fillCircle(px, py, grosso, cor);
  }
}

void renderGuarda(uint32_t now, uint16_t ink) {
  guardaTick(now);
  if ((gdFimEm && (int32_t)(now - gdFimEm) >= 0) || !timeLeft(gymUntil)) { gymFinishRound(); return; }

  // os quatro escudos, apagados; o que foi tocado acende
  for (uint8_t l = 0; l < 4; l++) guardaArco(l, UI_TRACK, 3);
  if (gdFxAte && (int32_t)(gdFxAte - now) > 0)
    guardaArco(gdFxDir, gdFxBom ? UI_BAR_OK : UI_BAR_BAD, 6);

  // o bicho no meio; levou o golpe = treme e faz cara de dor
  gymShake *= 0.82f;
  int off = (int)(gymShake * sinf(now * 0.06f));
  bool ai = gdAiAte && (int32_t)(gdAiAte - now) > 0;
  drawGymMonCabe(ai ? PMD_HURT : PMD_IDLE, CX + off, GD_CY, GD_R1 - 14, now);   // dentro dos escudos

  // o ataque: uma bola da cor de um tipo, com rastro
  if (gdAtivo) {
    float p = guardaProgresso(now);
    float r = GD_R0 - (GD_R0 - GD_R1) * p;
    uint16_t cor = typeColor(gdTipo);
    for (int k = 3; k >= 1; k--) {
      float rr = r + k * 13;
      if (rr > GD_R0 + 30) continue;
      gfx->fillCircle(CX + (int)(GD_DX[gdDir] * rr), GD_CY + (int)(GD_DY[gdDir] * rr),
                      9 - k * 2, cor);
    }
    int bx = CX + (int)(GD_DX[gdDir] * r), by = GD_CY + (int)(GD_DY[gdDir] * r);
    gfx->fillCircle(bx, by, 16, cor);
    gfx->drawCircle(bx, by, 16, UI_WHITE);
    gfx->drawCircle(bx, by, 17, ink);
  }

  gymHud(now, -1);
  // as tentativas: uma bolinha por ataque, pintada com o resultado
  for (int i = 0; i < GD_TENTATIVAS; i++) {
    const int bx = CX - (GD_TENTATIVAS - 1) * 8 + i * 16, by = 440;
    const uint16_t c = gdRes[i] == 2 ? UI_BAR_WARN : gdRes[i] == 1 ? UI_BAR_OK
                     : gdRes[i] == 3 ? UI_BAR_BAD : UI_TRACK;
    gfx->fillCircle(bx, by, 6, ink);
    gfx->fillCircle(bx, by, 5, c);
  }
  // o recado: a dica no comeco, depois o veredicto do ultimo toque
  const char *msg = nullptr;
  uint16_t cor = UI_WHITE;
  if (gymFlash && now - gymFlash < 650 && gymVerdict >= 0) {
    msg = gymVerdict == 2 ? T(S_GD_PERF) : gymVerdict == 1 ? T(S_GD_BLOQ)
        : gymVerdict == 0 ? T(S_GD_AI) : T(S_GD_ERRO);
    cor = gymVerdict == 2 ? UI_BAR_WARN : gymVerdict == 1 ? UI_BAR_OK : UI_BAR_BAD;
  } else if (now - gdInicio < 2500) {
    msg = T(S_GD_HINT);
  }
  if (msg) printOutlined(centerX(msg, 2), 380, msg, 2, cor);
}

// ===================================================================
// CORRIDA
// ===================================================================
// Segurar e soltar (leva 101, 2a versao). O balanco da placa saiu: na placa
// ficou confuso e sem retorno visual. Agora: segurar o dedo enche a barra,
// soltar na faixa verde da um pique; segurar demais e ele cansa. Calmo de
// proposito -- o de marretar e o Quebra-pedra.
#define CR_CARGA_MS 1000     // a barra vai de vazia a cheia neste tempo
#define CR_VERDE0 0.62f      // a faixa verde
#define CR_VERDE1 0.86f
#define CR_PERF0 0.70f       // o miolo dela: pique perfeito
#define CR_PERF1 0.78f
#define CR_PASSOU 1.12f      // segurou ate aqui: cansou
#define CR_CANSA_MS 900      // e fica parado este tempo
#define CR_TAU 0.7f          // o pique se gasta (s): distancia = impulso x TAU
#define CR_RIVAL_PPS 1.6f    // o rival: perde para quem acerta o verde quase sempre
#define CR_PX_UNID 40.0f     // quanto a pista anda por unidade de distancia
#define CR_BONUS 5           // cruzar a chegada antes do rival
// Sem relogio (pedido do dono): a corrida acaba quando ALGUEM chega. O rival
// leva 15 s; quem acerta o verde chega antes e leva o bonus.
#define CR_META (CR_RIVAL_PPS * 15.0f)
#define CR_FIM_MS 1600       // o recado de quem ganhou, antes do placar

float crDist = 0;            // a distancia percorrida (mesma unidade do rival)
float crVel = 0;             // unidades por segundo
bool crSegura = false;       // o dedo esta segurando
uint32_t crSeguraT0 = 0;
uint32_t crCansadoAte = 0;
uint32_t crT0 = 0;
float crPista = 0;           // deslocamento da pista, em px
uint32_t crAnim = 0;         // relogio da animacao (anda com a velocidade)
uint32_t crAntes = 0;        // o quadro anterior
float crUltCarga = 0;        // onde soltou da ultima vez (o brilho da barra)
uint32_t crFxAte = 0;
uint8_t crFxTipo = 0;        // 0 fraco, 1 bom, 2 perfeito, 3 cansou
uint16_t crPiques = 0;       // solturas no verde
bool crBonusDado = false;     // chegou primeiro
uint32_t crFimEm = 0;        // alguem chegou: a rodada fecha aqui

void corridaInicia() {
  crDist = 0;
  crVel = 0;
  crSegura = false;
  crSeguraT0 = 0;
  crCansadoAte = 0;
  crT0 = millis();
  crPista = 0;
  crAnim = 0;
  crAntes = millis();
  crUltCarga = 0;
  crFxAte = 0;
  crFxTipo = 0;
  crPiques = 0;
  crBonusDado = false;
  crFimEm = 0;
  gymUntil = millis() + 90000;   // so um teto de seguranca
  corridaSorteiaRival();
}

bool corridaCansado(uint32_t now) { return crCansadoAte && (int32_t)(crCansadoAte - now) > 0; }

float corridaCarga(uint32_t now) {
  return crSegura ? (float)(now - crSeguraT0) / CR_CARGA_MS : 0;
}

// O rival de carne e osso: um Pokemon sorteado na raia de tras, no mesmo
// ritmo do fantasma da faixa de cima. Sai da memoria no fim da rodada.
PmdMon crRivalPmd;
int16_t crRivalDex = 0;

static void corridaSorteiaRival() {
  crRivalPmd.unload();
  crRivalDex = 0;
  for (int tenta = 0; tenta < 4; tenta++) {
    int16_t d = (int16_t)random(1, DEX_COUNT + 1);
    if (d == pet.speciesId) continue;
    if (crRivalPmd.load(d) && crRivalPmd.has(PMD_WALKR)) { crRivalDex = d; return; }
    crRivalPmd.unload();
  }
}

void corridaLibera() { crRivalPmd.unload(); crRivalDex = 0; }
void quebraLibera();
void treinoLibera() { corridaLibera(); quebraLibera(); }

float corridaRival(uint32_t now) {
  float d = (now - crT0) / 1000.0f * CR_RIVAL_PPS;
  return d > CR_META ? CR_META : d;
}

// o dedo desceu: comeca a encher
void corridaTap(int16_t x, int16_t y) {
  (void)x; (void)y;
  uint32_t now = millis();
  if (crFimEm || corridaCansado(now) || crSegura) return;
  crSegura = true;
  crSeguraT0 = now;
}

// o dedo subiu: o pique sai do quanto encheu
void corridaSolta() {
  if (!crSegura) return;
  uint32_t now = millis();
  float c = corridaCarga(now);
  crSegura = false;
  crUltCarga = c > 1 ? 1 : c;
  float impulso;
  if (c >= CR_PERF0 && c <= CR_PERF1) {
    impulso = 3.2f; gymScore += 3; crFxTipo = 2; crPiques++; gymChain++;
    sfxPlay(SFX_MEDAL);
  } else if (c >= CR_VERDE0 && c <= CR_VERDE1) {
    impulso = 2.6f; gymScore += 2; crFxTipo = 1; crPiques++; gymChain++;
    sfxPlay(SFX_PLAY);
  } else {
    impulso = c >= 0.3f ? 1.2f : 0.4f;
    if (c >= 0.3f) gymScore += 1;
    crFxTipo = 0; gymChain = 0;
    sfxPlay(SFX_TAP);
  }
  crVel += impulso;
  crFxAte = now + 450;
}

void corridaTick(uint32_t now) {
  uint32_t dt = now - crAntes;
  crAntes = now;
  // segurou demais: cansa, perde o embalo e a barra esvazia
  if (crSegura && corridaCarga(now) > CR_PASSOU) {
    crSegura = false;
    crCansadoAte = now + CR_CANSA_MS;
    crVel = 0;
    crUltCarga = 1;
    crFxTipo = 3;
    crFxAte = now + 450;
    gymChain = 0;
    sfxPlay(SFX_DENY);
  }
  if (!crFimEm && crDist >= CR_META) {
    // voce cruzou a chegada primeiro
    crBonusDado = true;
    crDist = CR_META;
    gymScore = (uint16_t)(gymScore + CR_BONUS);
    gymFlash = now;
    crFimEm = now + CR_FIM_MS;
    crSegura = false;
    sfxPlay(SFX_MEDAL);
  } else if (!crFimEm && corridaRival(now) >= CR_META) {
    // o rival chegou antes
    crFimEm = now + CR_FIM_MS;
    crSegura = false;
    sfxPlay(SFX_DENY);
  }
  // o embalo se gasta: e^(-dt/TAU), aproximado por passo pequeno
  float f = 1.0f - (dt / 1000.0f) / CR_TAU;
  if (f < 0) f = 0;
  crDist += crVel * dt / 1000.0f;
  crVel *= f;
  if (crVel < 0.02f) crVel = 0;
  crPista += crVel * CR_PX_UNID * dt / 1000.0f;
  crAnim += (uint32_t)(dt * (0.3f + crVel * 0.5f));
}

void renderCorrida(uint32_t now, uint16_t ink) {
  corridaTick(now);
  if ((crFimEm && (int32_t)(now - crFimEm) >= 0) || !timeLeft(gymUntil)) { crSegura = false; gymFinishRound(); return; }

  // duas raias: a de tras (o rival, menor) e a da frente (o seu)
  const int chao = 315, chaoRival = 178;
  const uint16_t terra = C565(0x8a, 0x6a, 0x40);
  gfx->fillRect(0, chaoRival, 466, 5, terra);
  gfx->fillRect(0, chao, 466, 8, terra);
  int fase = ((int)crPista) % 60;
  for (int x = -fase; x < 466; x += 60)
    gfx->fillRect(x, chao + 16, 30, 5, C565(0xe8, 0xe0, 0xc8));
  // linhas de vento atras dele quando esta rapido
  if (crVel > 1.6f)
    for (int k = 0; k < 3; k++) {
      int ly = chao - 70 + k * 24, lx = CX - 90 - ((int)(crPista * 2) + k * 37) % 50;
      gfx->fillRect(lx, ly, 34, 3, UI_WHITE);
    }

  // o rival na raia de tras (menor = mais longe); a distancia dele na tela
  // e a diferenca, entao se ele abre vantagem some pela direita
  if (crRivalDex) {
    int rx = CX - 20 + (int)((corridaRival(now) - crDist) * 22);
    if (rx > -90 && rx < 556)
      drawPmdActM(crRivalPmd, PMD_WALKR, rx, chaoRival, now, true, false, 1, nullptr, 0);   // dex 0 = escala fixa 1: pequeno, la no fundo
  }

  // o seu: cansado faz cara de dor; parado (ou se preparando) fica em pe
  const bool cansado = corridaCansado(now);
  uint8_t act = cansado ? PMD_HURT : crVel > 0.25f ? PMD_WALKR : PMD_IDLE;
  drawGymMonAct(act, CX - 20, chao, crAnim);

  // a barra de impulso: a faixa verde, o miolo perfeito, e o quanto encheu
  const int bx = CX - 120, bw = 240, by = 346, bh = 16;
  gfx->fillRoundRect(bx - 2, by - 2, bw + 4, bh + 4, 8, ink);
  gfx->fillRoundRect(bx, by, bw, bh, 6, UI_TRACK);
  gfx->fillRect(bx + (int)(bw * CR_VERDE0), by, (int)(bw * (CR_VERDE1 - CR_VERDE0)), bh, UI_BAR_OK);
  gfx->fillRect(bx + (int)(bw * CR_PERF0), by, (int)(bw * (CR_PERF1 - CR_PERF0)), bh, C565(0xb8, 0xf0, 0x90));
  float c = crSegura ? corridaCarga(now) : 0;
  bool fx = crFxAte && (int32_t)(crFxAte - now) > 0;
  if (!crSegura && fx) c = crUltCarga;
  if (c > 1) c = 1;
  if (c > 0) {
    int nx = bx + (int)(bw * c);
    uint16_t corPonteiro = !crSegura && fx ? (crFxTipo == 2 ? UI_BAR_WARN : crFxTipo == 1 ? UI_WHITE : UI_BAR_BAD)
                                           : UI_WHITE;
    if (crSegura) gfx->fillRect(bx, by + bh / 2 - 2, nx - bx, 4, UI_WHITE);   // o enchimento
    gfx->fillRect(nx - 3, by - 6, 6, bh + 12, ink);
    gfx->fillRect(nx - 2, by - 5, 4, bh + 10, corPonteiro);
  }

  // a corrida contra o rival: dois marcadores na mesma linha
  const int ly = 98, lx0 = 128, lx1 = 338;
  // trilho grosso com borda escura, para ler em cima de qualquer fundo
  gfx->fillRoundRect(lx0 - 2, ly - 6, lx1 - lx0 + 4, 12, 6, ink);
  gfx->fillRoundRect(lx0, ly - 4, lx1 - lx0, 8, 4, UI_TRACK);
  // bandeira quadriculada na chegada
  for (int fy = 0; fy < 3; fy++)
    for (int fx2 = 0; fx2 < 2; fx2++)
      gfx->fillRect(lx1 + 4 + fx2 * 6, ly - 9 + fy * 6, 6, 6, (fx2 + fy) & 1 ? ink : UI_WHITE);
  gfx->drawRect(lx1 + 3, ly - 10, 14, 20, ink);
  const float meta = CR_META;   // a bandeira e a chegada
  auto marca = [&](float d) {
    float f = d / meta;
    if (f > 1) f = 1;
    return lx0 + (int)((lx1 - lx0) * f);
  };
  const int rx = marca(corridaRival(now)), px = marca(crDist);
  gfx->fillCircle(rx, ly, 10, C565(0x8a, 0x8a, 0xa0));
  gfx->drawCircle(rx, ly, 10, ink);
  gfx->fillCircle(px, ly, 12, UI_BAR_OK);
  gfx->drawCircle(px, ly, 12, UI_WHITE);
  gfx->drawCircle(px, ly, 13, ink);

  gymHud(now, -1);   // sem barra de tempo: o relogio e o rival
  const char *msg = nullptr;
  uint16_t cor = UI_WHITE;
  if (crFimEm && !crBonusDado) { msg = T(S_CR_PERDEU); cor = UI_BAR_BAD; }
  else if (crFimEm) { msg = T(S_CR_VENCEU); cor = UI_BAR_WARN; }
  else if (cansado) { msg = T(S_CR_CANSOU); cor = UI_BAR_BAD; }
  else if (fx && crFxTipo >= 1) { msg = T(S_CR_PIQUE); cor = crFxTipo == 2 ? UI_BAR_WARN : UI_BAR_OK; }
  else if (now - crT0 < 3500) msg = T(S_CR_HINT);
  if (msg) printOutlined(centerX(msg, 2), 380, msg, 2, cor);
}

// o dedo subiu (handleTouch): so a Corrida usa o soltar
void gymSolta() {
  if (gymOpen && gymPhase == GYM_ROUND && gymJogo == JOGO_CORRIDA) corridaSolta();
}

// ===================================================================
// QUEBRA-PEDRA (Ataque)
// ===================================================================
// Toque rapido: cada toque e um soco, a pedra racha e, zerada, se despedaca.
// A arte e a do proprio golpe Rock Smash (/fx/fx.bin): quadro 0 a pedra
// inteira, 4 o punho em cima dela, 6..11 os pedacos voando. Sem a tarjeta,
// cai numa pedra de circulos -- feia, mas joga.
// Com RELOGIO (15 s e a barra embaixo), ao contrario da Guarda e da Corrida:
// marretar pede pressa. Pedras sem fim, cada uma mais dura; a pedra NAO se
// recupera (o dono achou que parecia regenerar). Pontos: 1 a cada 3 socos e
// +2 por pedra quebrada -- uns 5 socos/s ja dao os 12 EV (no toque de
// verdade ninguem chega aos 7/s que a 1a versao pedia).
#define QP_SOCOS_PONTO 3
#define QP_BONUS_PEDRA 2
#define QP_RAPIDA_MS 2500    // quebrou nesse tempo: "Esmagou!"
#define QP_TROCA_MS 520      // os pedacos voando, antes da proxima
#define QP_ESCALA 4
// a pedra dentro do quadro do Rock Smash, em pixels DA ARTE (medido):
#define QP_PE 51      // o pe dela acima da base do quadro
#define QP_DX 4       // o meio dela a direita do centro do quadro
#define QP_LARG 23    // largura
#define QP_ALT 22     // altura
// 12, 16, 20... ate 40 socos
static uint8_t qpHpDe(uint8_t pedra) { return pedra >= 7 ? 40 : 12 + 4 * pedra; }

SdFx qpFx;                    // so a do Rock Smash; o combate usa o fxMove
bool qpFxOk = false;
uint8_t qpPedra = 0;          // a pedra da vez (= quantas ja quebrou)
float qpHp = 0;
uint32_t qpT0 = 0;            // quando esta pedra apareceu
uint32_t qpTrocaEm = 0;       // quebrou: os pedacos voam a partir daqui
uint32_t qpSocoAte = 0;       // o punho aparece ate aqui
bool qpRapida = false;        // a ultima quebrou depressa
uint32_t qpMsgAte = 0;
uint16_t qpSocos = 0;

static uint16_t qpMoveRockSmash() {
  for (uint16_t m = 0; m < MOVE_COUNT; m++)
    if (!strcmp(MOVE_TBL[m].name, "ROCKSMASH")) return m;
  return 0xFFFF;
}

void quebraInicia() {
  qpPedra = 0;
  qpHp = qpHpDe(0);
  qpT0 = millis();
  qpTrocaEm = 0;
  qpSocoAte = 0;
  qpRapida = false;
  qpMsgAte = 0;
  qpSocos = 0;
  uint16_t mv = qpMoveRockSmash();
  qpFxOk = mv != 0xFFFF && qpFx.load(mv) && qpFx.n >= 7 && qpFx.has[0];
}

void quebraLibera() { qpFx.unload(); qpFxOk = false; }

void quebraTap(int16_t x, int16_t y) {
  (void)x; (void)y;
  uint32_t now = millis();
  if (qpTrocaEm) return;                  // os pedacos ainda voando
  qpHp -= 1;
  qpSocos++;
  qpSocoAte = now + 110;
  gymShake = 6;
  if (qpHp <= 0) {
    qpHp = 0;
    qpRapida = now - qpT0 < QP_RAPIDA_MS;
    qpTrocaEm = now;
    qpMsgAte = now + 800;
    sfxPlay(qpRapida ? SFX_MEDAL : SFX_PLAY);
    qpPedra++;
  } else if (qpSocos % 2 == 0) {
    sfxPlay(SFX_TAP);
  }
  gymScore = (uint16_t)(qpSocos / QP_SOCOS_PONTO + qpPedra * QP_BONUS_PEDRA);
}

void quebraTick(uint32_t now) {
  if (qpTrocaEm && now - qpTrocaEm >= QP_TROCA_MS) {
    qpTrocaEm = 0;
    qpHp = qpHpDe(qpPedra);
    qpT0 = now;
  }
}

// as rachaduras, PIXELADAS: blocos do tamanho do pixel da arte (QP_ESCALA)
// que andam do meio para fora em zigue-zague, cada vez mais longas com o
// dano. Ficam dentro da pedra (uma elipse) e a semente e a pedra, entao a
// mesma pedra racha sempre do mesmo jeito.
static void quebraRachas(int cx, int cy, float dano, uint16_t escuro, uint16_t claro) {
  const int px = QP_ESCALA;
  const int rxE = QP_LARG * px / 2 - px, ryE = QP_ALT * px / 2 - px;
  const int n = dano > 0.05f ? 2 + (int)(dano * 5) : 0;
  uint32_t sem = 2654435761UL * (qpPedra + 1);
  for (int i = 0; i < n; i++) {
    sem = sem * 1103515245UL + 12345;
    float a = (i * 6.2832f / n) + ((sem >> 9) % 100) / 160.0f;
    int passos = 2 + (int)(dano * 9);
    float x = 0, y = 0;
    for (int k = 0; k < passos; k++) {
      sem = sem * 1103515245UL + 12345;
      float desvio = (((sem >> 16) % 3) - 1) * 0.6f;   // o zigue-zague
      x += cosf(a + desvio);
      y += sinf(a + desvio);
      int bx = (int)roundf(x) * px, by = (int)roundf(y) * px;
      if ((float)bx * bx / (rxE * rxE) + (float)by * by / (ryE * ryE) > 1.0f) break;
      gfx->fillRect(cx + bx, cy + by, px, px, escuro);
      if (k % 2) gfx->fillRect(cx + bx + px, cy + by + px, px, px, claro);   // a borda que pega luz
    }
  }
}

void renderQuebra(uint32_t now, uint16_t ink) {
  quebraTick(now);
  if (!timeLeft(gymUntil)) { gymFinishRound(); return; }

  const int chao = 300, rx = CX + 70;
  // a pedra em cima do chao: o quadro e maior que ela (ver QP_PE/QP_DX)
  const int pedraBase = chao + 4 + QP_PE * QP_ESCALA;
  const int pedraCy = chao + 4 - QP_ALT * QP_ESCALA / 2, artX = rx - QP_DX * QP_ESCALA;
  gymShake *= 0.7f;
  const int tremeX = (int)(gymShake * sinf(now * 0.09f));
  gfx->fillRect(0, chao, 466, 6, C565(0x8a, 0x6a, 0x40));

  // o bicho, de lado para a pedra; da um passo a frente a cada soco
  const bool soco = qpSocoAte && (int32_t)(qpSocoAte - now) > 0;
  drawGymMonAct(PMD_IDLE, CX - 92 + (soco ? 14 : 0), chao, now);

  {
    const float hpMax = qpHpDe(qpPedra);
    if (qpTrocaEm) {
      // os pedacos voando: os quadros 6..11 do Rock Smash
      uint32_t f = 6 + (now - qpTrocaEm) * 6 / QP_TROCA_MS;
      if (qpFxOk && f < qpFx.n && qpFx.has[f])
        drawArt(qpFx.frames[f], artX, pedraBase, QP_ESCALA);
    } else if (!qpTrocaEm) {
      if (qpFxOk) {
        drawArt(qpFx.frames[0], artX + tremeX, pedraBase, QP_ESCALA);
      } else {
        gfx->fillCircle(rx + tremeX, pedraCy, QP_ALT * QP_ESCALA / 2, C565(0xb0, 0x8c, 0x50));
        gfx->drawCircle(rx + tremeX, pedraCy, QP_ALT * QP_ESCALA / 2, ink);
      }
      quebraRachas(rx + tremeX, pedraCy, 1.0f - qpHp / hpMax, C565(0x3a, 0x22, 0x0c), C565(0xf0, 0xd8, 0x90));
      if (soco && qpFxOk && qpFx.n > 4 && qpFx.has[4])
        drawArt(qpFx.frames[4], artX, pedraBase, QP_ESCALA);
      // quanto falta: uma barrinha embaixo da pedra
      const int bw = 110, bx = rx - bw / 2, by = chao + 20;
      gfx->fillRoundRect(bx - 2, by - 2, bw + 4, 12, 5, ink);
      gfx->fillRoundRect(bx, by, bw, 8, 4, UI_TRACK);
      int fw = (int)(bw * qpHp / hpMax);
      if (fw > 2) gfx->fillRoundRect(bx, by, fw, 8, 4, UI_BAR_BAD);
    }
  }

  gymHud(now, 440);
  // quantas ja quebrou: um pedacinho de pedra por cada, em cima da barra
  for (int i = 0; i < qpPedra && i < 10; i++) {
    const int bx = CX - 9 * 9 + i * 18, by = 418;
    gfx->fillRect(bx - 6, by - 5, 12, 10, ink);
    gfx->fillRect(bx - 5, by - 4, 10, 8, C565(0xc8, 0x9c, 0x50));
    gfx->fillRect(bx - 5, by - 4, 4, 3, C565(0xf0, 0xd8, 0x90));
  }
  const char *msg = nullptr;
  uint16_t cor = UI_WHITE;
  if (qpMsgAte && (int32_t)(qpMsgAte - now) > 0) {
    msg = qpRapida ? T(S_QP_RAPIDO) : T(S_QP_QUEBROU);
    cor = qpRapida ? UI_BAR_WARN : UI_BAR_OK;
  } else if (qpSocos == 0) {
    msg = T(S_QP_HINT);
  }
  if (msg) printOutlined(centerX(msg, 2), 380, msg, 2, cor);
}

// ===================================================================
// FOLEGO (PS)
// ===================================================================
// Ritmo: as notas descem em duas pistas, uma de cada lado do bicho; quando
// a nota chega no anel, toque AQUELA metade da tela. 16 notas, sem relogio
// (como a Guarda), e o compasso aperta aos poucos.
#define FO_NOTAS 16
#define FO_QUEDA_MS 1400     // do alto ate o anel
#define FO_PERF_MS 70        // a janela do perfeito (+-)
#define FO_BOM_MS 150        // a do bom
#define FO_Y0 70             // onde a nota aparece
#define FO_YH 352            // o anel
#define FO_DX 112            // as pistas, a esquerda e a direita do meio
#define FO_FIM_MS 900

struct FoNota { uint32_t t; uint8_t lado, res; };   // res 0 falta, 1 bom, 2 perfeito, 3 perdeu
FoNota foN[FO_NOTAS];
uint32_t foT0 = 0;
uint8_t foFeitas = 0;
uint32_t foFimEm = 0;
uint8_t foMsg = 0;
uint32_t foMsgAte = 0;
uint32_t foPulaAte = 0;      // o bicho da um pulinho no acerto
uint32_t foFxAte[2] = { 0, 0 };   // o anel que acendeu
bool foFxBom[2] = { true, true };

void folegoInicia() {
  foT0 = millis();
  // a 1a nota chega no anel em 1,8 s (da tempo de ler a dica); o intervalo
  // vai de 650 a 420 ms; nunca 3 seguidas do mesmo lado
  uint32_t t = 1800;
  uint8_t rep = 0, ult = 9;
  for (int i = 0; i < FO_NOTAS; i++) {
    uint8_t l = (uint8_t)random(2);
    if (rep >= 1 && l == ult) l ^= 1;
    rep = l == ult ? rep + 1 : 0;
    ult = l;
    foN[i] = { t, l, 0 };
    t += 650 - (uint32_t)(230UL * i / (FO_NOTAS - 1));
  }
  foFeitas = 0;
  foFimEm = 0;
  foMsg = 0;
  foMsgAte = 0;
  foPulaAte = 0;
  foFxAte[0] = foFxAte[1] = 0;
  gymUntil = millis() + 60000;   // so um teto de seguranca
}

static void folegoResolve(uint8_t i, uint8_t res, uint32_t now) {
  foN[i].res = res;
  foFeitas++;
  foMsg = res;
  foMsgAte = now + 500;
  if (res == 3) { gymChain = 0; sfxPlay(SFX_DENY); }
  else {
    gymChain++;
    gymScore = (uint16_t)(gymScore + (res == 2 ? 2 : 1) + (gymChain % 5 == 0 ? 2 : 0));
    foPulaAte = now + 180;
    sfxPlay(res == 2 ? SFX_MEDAL : SFX_PLAY);
  }
  if (foFeitas >= FO_NOTAS) foFimEm = now + FO_FIM_MS;
}

void folegoTap(int16_t x, int16_t y) {
  (void)y;
  uint32_t now = millis();
  const uint8_t lado = x < CX ? 0 : 1;
  const int32_t agora = (int32_t)(now - foT0);
  // a nota pendente desse lado mais perto do anel
  int melhor = -1;
  int32_t dist = 1 << 30;
  for (int i = 0; i < FO_NOTAS; i++) {
    if (foN[i].res || foN[i].lado != lado) continue;
    int32_t d = agora - (int32_t)foN[i].t;
    if (d < -FO_BOM_MS) break;   // as outras ainda estao longe
    if (abs(d) < abs(dist)) { dist = d; melhor = i; }
  }
  foFxAte[lado] = now + 200;
  if (melhor < 0 || abs(dist) > FO_BOM_MS) { foFxBom[lado] = false; return; }   // toque no vazio: nao custa
  foFxBom[lado] = true;
  folegoResolve((uint8_t)melhor, abs(dist) <= FO_PERF_MS ? 2 : 1, now);
}

void folegoTick(uint32_t now) {
  const int32_t agora = (int32_t)(now - foT0);
  for (int i = 0; i < FO_NOTAS; i++)
    if (!foN[i].res && agora - (int32_t)foN[i].t > FO_BOM_MS) folegoResolve((uint8_t)i, 3, now);
}

void renderFolego(uint32_t now, uint16_t ink) {
  folegoTick(now);
  if ((foFimEm && (int32_t)(now - foFimEm) >= 0) || !timeLeft(gymUntil)) { gymFinishRound(); return; }

  static const uint16_t COR[2] = { C565(0x58, 0xa8, 0xf0), C565(0xf0, 0x88, 0x58) };
  // as pistas e os aneis
  for (int l = 0; l < 2; l++) {
    const int lx = CX + (l ? FO_DX : -FO_DX);
    for (int y = FO_Y0; y < FO_YH - 20; y += 18) gfx->fillRect(lx - 2, y, 4, 8, UI_TRACK);
    const bool acende = foFxAte[l] && (int32_t)(foFxAte[l] - now) > 0;
    const uint16_t anel = acende ? (foFxBom[l] ? UI_WHITE : UI_BAR_BAD) : COR[l];
    gfx->drawCircle(lx, FO_YH, 27, ink);
    gfx->drawCircle(lx, FO_YH, 25, anel);
    gfx->drawCircle(lx, FO_YH, 24, anel);
    gfx->drawCircle(lx, FO_YH, 23, ink);
  }
  // as notas: uma bolinha com uma seta para o lado dela
  const int32_t agora = (int32_t)(now - foT0);
  for (int i = 0; i < FO_NOTAS; i++) {
    if (foN[i].res) continue;
    const int32_t falta = (int32_t)foN[i].t - agora;
    if (falta > FO_QUEDA_MS) break;
    const int y = FO_YH - (int)((int64_t)(FO_YH - FO_Y0) * falta / FO_QUEDA_MS);
    const int lx = CX + (foN[i].lado ? FO_DX : -FO_DX);
    gfx->fillCircle(lx, y, 19, ink);
    gfx->fillCircle(lx, y, 17, COR[foN[i].lado]);
    const int sx = foN[i].lado ? 1 : -1;
    gfx->fillTriangle(lx + sx * 9, y, lx - sx * 5, y - 8, lx - sx * 5, y + 8, UI_WHITE);
  }
  // o bicho no meio, respirando no ritmo; pula no acerto
  const bool pula = foPulaAte && (int32_t)(foPulaAte - now) > 0;
  drawGymMonAct(PMD_IDLE, CX, 330 - (pula ? 12 : 0), now);

  gymHud(now, -1);
  for (int i = 0; i < FO_NOTAS; i++) {
    // 16 cabem no circulo so um pouco acima e mais juntas que as 12 da Guarda
    const int bx = CX - (FO_NOTAS - 1) * 6 + i * 12, by = 430;
    const uint16_t c = foN[i].res == 2 ? UI_BAR_WARN : foN[i].res == 1 ? UI_BAR_OK
                     : foN[i].res == 3 ? UI_BAR_BAD : UI_TRACK;
    gfx->fillCircle(bx, by, 5, ink);
    gfx->fillCircle(bx, by, 4, c);
  }
  const char *msg = nullptr;
  uint16_t cor = UI_WHITE;
  if (foMsgAte && (int32_t)(foMsgAte - now) > 0) {
    msg = foMsg == 2 ? T(S_GD_PERF) : foMsg == 1 ? T(S_FO_BOM) : T(S_FO_ERROU);
    cor = foMsg == 2 ? UI_BAR_WARN : foMsg == 1 ? UI_BAR_OK : UI_BAR_BAD;
  } else if (agora < 1800) {
    msg = T(S_FO_HINT);
  }
  if (msg) printOutlined(centerX(msg, 2), 392, msg, 2, cor);
}

// ===================================================================
// CONCENTRACAO (Def. Esp.)
// ===================================================================
// Memoria: as 4 fatias do X (as mesmas da Guarda: cima, direita, baixo,
// esquerda) acendem numa sequencia; depois o jogador repete. Toque em
// qualquer ponto da fatia conta, para errar menos (pedido do dono). A
// sequencia comeca com 3 e cresce 1 a cada acerto ate 8. Errar a ordem
// (ou ficar parado demais) gasta uma das 3 chances e a MESMA sequencia
// e mostrada de novo. Sem relogio, como a Guarda e o Folego.
#define CO_MIN 3
#define CO_MAX 8
#define CO_CHANCES 3
#define CO_R0 96          // a fatia: do raio de dentro...
#define CO_R1 150         // ...ao de fora
#define CO_ABRE 0.66f     // meia abertura (rad, ~38 graus); sobra um vao entre elas
#define CO_PARADO_MS 6000 // na vez dele, sem tocar isto: conta como erro
#define CO_FIM_MS 1100

uint8_t coSeq[CO_MAX];
uint8_t coLen = CO_MIN;   // o tamanho da sequencia da vez
uint8_t coPos = 0;        // quantos ja repetiu certo nesta
uint8_t coFase = 0;       // 0 mostrando, 1 vez dele, 2 pausa, 3 fim
uint8_t coChances = CO_CHANCES;
uint8_t coFeitas = 0;     // sequencias completas
uint32_t coT0 = 0;        // inicio da fase
uint32_t coUltToque = 0;
uint32_t coFimEm = 0;
uint32_t coInicio = 0;
int8_t coLit = -1;        // a fatia acesa pelo toque
uint32_t coLitAte = 0;
bool coLitBom = true;
uint8_t coMsg = 0;        // 1 isso, 2 errou, 3 sua vez
uint32_t coMsgAte = 0;
uint32_t coAiAte = 0, coPulaAte = 0;

// quanto dura cada passo da mostra: aperta conforme a sequencia cresce
uint32_t coPasso() {
  int p = 620 - 45 * (coLen - CO_MIN);
  return (uint32_t)(p < 400 ? 400 : p);
}
#define CO_ANTES_MS 650   // antes do 1o passo da mostra

void concentraInicia() {
  uint8_t rep = 0, ult = 9;
  for (int i = 0; i < CO_MAX; i++) {
    uint8_t l = (uint8_t)random(4);
    if (rep >= 1 && l == ult) l = (uint8_t)((l + 1 + random(3)) % 4);   // nunca 3 iguais seguidas
    rep = l == ult ? rep + 1 : 0;
    ult = l;
    coSeq[i] = l;
  }
  coLen = CO_MIN;
  coPos = 0;
  coFase = 0;
  coChances = CO_CHANCES;
  coFeitas = 0;
  coInicio = coT0 = millis();
  coFimEm = 0;
  coLit = -1;
  coLitAte = coMsgAte = coAiAte = coPulaAte = 0;
  coMsg = 0;
  gymUntil = millis() + 180000;   // so um teto de seguranca
}

// a fatia acesa pela mostra agora (-1 nenhuma)
int8_t concentraMostra(uint32_t now) {
  if (coFase != 0) return -1;
  int32_t d = (int32_t)(now - coT0) - CO_ANTES_MS;
  if (d < 0) return -1;
  const uint32_t passo = coPasso();
  const uint32_t i = (uint32_t)d / passo;
  if (i >= coLen) return -1;
  return ((uint32_t)d % passo) < passo * 7 / 10 ? (int8_t)coSeq[i] : -1;
}

static void concentraErra(uint32_t now) {
  gymChain = 0;
  if (coChances) coChances--;
  coMsg = 2;
  coMsgAte = now + 900;
  coAiAte = now + 500;
  gymShake = 14;
  sfxPlay(SFX_DENY);
  if (!coChances) { coFase = 3; coFimEm = now + CO_FIM_MS; return; }
  coFase = 2;      // pausa e mostra a MESMA de novo
  coPos = 0;
  coT0 = now;
}

void concentraTap(int16_t x, int16_t y) {
  int dx = x - CX, dy = y - GD_CY;
  if (dx * dx + dy * dy < GD_MORTO * GD_MORTO) return;
  const uint8_t lado = abs(dx) > abs(dy) ? (dx > 0 ? 1 : 3) : (dy < 0 ? 0 : 2);
  const uint32_t now = millis();
  if (coFase != 1) return;   // mostrando ou na pausa: o toque nao conta nem custa
  coLit = (int8_t)lado;
  coLitAte = now + 240;
  coUltToque = now;
  if (lado != coSeq[coPos]) {
    coLitBom = false;
    concentraErra(now);
    return;
  }
  coLitBom = true;
  coPos++;
  gymChain++;
  gymScore = (uint16_t)(gymScore + 1);
  sfxPlay(SFX_PLAY);
  if (coPos < coLen) return;
  // completou a sequencia
  coFeitas++;
  gymScore = (uint16_t)(gymScore + 2);
  coMsg = 1;
  coMsgAte = now + 700;
  coPulaAte = now + 220;
  sfxPlay(SFX_MEDAL);
  if (coLen >= CO_MAX) { coFase = 3; coFimEm = now + CO_FIM_MS; return; }
  coLen++;
  coPos = 0;
  coFase = 2;
  coT0 = now;
}

void concentraTick(uint32_t now) {
  if (coFase == 0) {
    if ((int32_t)(now - coT0) >= (int32_t)(CO_ANTES_MS + coPasso() * coLen)) {
      coFase = 1;
      coT0 = coUltToque = now;
      coMsg = 3;
      coMsgAte = now + 800;
    }
  } else if (coFase == 2) {
    if ((int32_t)(now - coT0) >= 750) { coFase = 0; coT0 = now; }
  } else if (coFase == 1) {
    if ((int32_t)(now - coUltToque) >= CO_PARADO_MS) concentraErra(now);
  }
}

// uma fatia do X: um pedaco de anel em volta do lado `l`
static void concentraFatia(uint8_t l, int r0, int r1, float abre, uint16_t cor) {
  const float base = l == 0 ? -1.5708f : l == 1 ? 0 : l == 2 ? 1.5708f : 3.1416f;
  const int N = 10;
  for (int k = 0; k < N; k++) {
    const float a = base - abre + 2 * abre * k / N, b = base - abre + 2 * abre * (k + 1) / N;
    const int ax0 = CX + (int)(r0 * cosf(a)), ay0 = GD_CY + (int)(r0 * sinf(a));
    const int ax1 = CX + (int)(r1 * cosf(a)), ay1 = GD_CY + (int)(r1 * sinf(a));
    const int bx0 = CX + (int)(r0 * cosf(b)), by0 = GD_CY + (int)(r0 * sinf(b));
    const int bx1 = CX + (int)(r1 * cosf(b)), by1 = GD_CY + (int)(r1 * sinf(b));
    gfx->fillTriangle(ax0, ay0, ax1, ay1, bx1, by1, cor);
    gfx->fillTriangle(ax0, ay0, bx1, by1, bx0, by0, cor);
  }
}

void renderConcentra(uint32_t now, uint16_t ink) {
  concentraTick(now);
  if ((coFimEm && (int32_t)(now - coFimEm) >= 0) || !timeLeft(gymUntil)) { gymFinishRound(); return; }

  // azul em cima, vermelho a direita, verde embaixo, amarelo a esquerda
  static const uint8_t RGB[4][3] = { { 0x48, 0x98, 0xf8 }, { 0xf0, 0x50, 0x50 },
                                     { 0x50, 0xd0, 0x70 }, { 0xf8, 0xd0, 0x40 } };
  const int8_t mostra = concentraMostra(now);
  const bool toque = coLit >= 0 && coLitAte && (int32_t)(coLitAte - now) > 0;
  for (uint8_t l = 0; l < 4; l++) {
    const bool aceso = l == mostra || (toque && l == coLit);
    const bool ruim = toque && l == coLit && !coLitBom;
    uint16_t cor;
    if (ruim) cor = UI_BAR_BAD;
    else if (aceso) cor = C565(RGB[l][0], RGB[l][1], RGB[l][2]);
    else cor = C565(RGB[l][0] / 3, RGB[l][1] / 3, RGB[l][2] / 3);
    concentraFatia(l, CO_R0 - 3, CO_R1 + 3, CO_ABRE + 0.03f, ink);
    concentraFatia(l, CO_R0, CO_R1, CO_ABRE, cor);
    if (aceso && !ruim) concentraFatia(l, CO_R1 - 8, CO_R1, CO_ABRE, UI_WHITE);
  }

  gymShake *= 0.82f;
  const int off = (int)(gymShake * sinf(now * 0.06f));
  const bool ai = coAiAte && (int32_t)(coAiAte - now) > 0;
  const bool pula = coPulaAte && (int32_t)(coPulaAte - now) > 0;
  drawGymMonCabe(ai ? PMD_HURT : PMD_IDLE, CX + off, GD_CY - (pula ? 10 : 0), CO_R0 - 12, now);

  gymHud(now, -1);
  // o andamento da sequencia da vez: uma bolinha por passo
  for (int i = 0; i < coLen; i++) {
    const int bx = CX - (coLen - 1) * 8 + i * 16, by = 432;
    const uint16_t c = (coFase == 1 || coFase == 2 || coFase == 3) && i < coPos ? UI_BAR_OK : UI_TRACK;
    gfx->fillCircle(bx, by, 6, ink);
    gfx->fillCircle(bx, by, 5, c);
  }
  // as chances que sobram
  for (int i = 0; i < CO_CHANCES; i++) {
    const int bx = CX - 16 + i * 16, by = 452;
    gfx->fillCircle(bx, by, 5, ink);
    gfx->fillCircle(bx, by, 4, i < coChances ? UI_BAR_WARN : UI_TRACK);
  }
  const char *msg = nullptr;
  uint16_t cor = UI_WHITE;
  if (coMsgAte && (int32_t)(coMsgAte - now) > 0) {
    msg = coMsg == 1 ? T(S_CO_ISSO) : coMsg == 2 ? T(S_CO_ERROU) : T(S_CO_SUA);
    cor = coMsg == 1 ? UI_BAR_OK : coMsg == 2 ? UI_BAR_BAD : UI_WHITE;
  } else if (now - coInicio < 2600 && coFase == 0) {
    msg = T(S_CO_HINT);
  }
  if (msg) printOutlined(centerX(msg, 2), 400, msg, 2, cor);
}
