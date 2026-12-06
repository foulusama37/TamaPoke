// ================================================================ WI-FI (leva 85)
// A tela de Wi-Fi mora DENTRO dos ajustes (clockOpen): o botao com o leque
// a esquerda do OK abre. Tres passos, e o deslizar para cima volta um:
//   1 a rede guardada, o estado do ultimo acerto, o fuso, os botoes
//   2 a lista de redes que a varredura viu (a mais forte em cima)
//   3 o teclado da senha (abc / ABC / 123 / simbolos)
// O acerto da hora em si (redeLoop) roda no loop, com ou sem esta tela.
// Toda a conversa com o radio esta em rede.cpp.

uint32_t redeProxima = 20000;    // o primeiro acerto: 20 s depois de ligar
char redeEscolhida[33] = "";     // a rede tocada na lista (passo 3)
char senhaBuf[65] = "";
uint8_t senhaLen = 0;
uint8_t senhaCamada = 0;         // 0 abc, 1 ABC, 2 123, 3 simbolos

#define REDE_DIA_MS (24UL * 3600UL * 1000UL)
#define REDE_DE_NOVO_MS (6UL * 3600UL * 1000UL)

// A hora do NTP chegou: aplica como o acerto a mao (RTC + bicho), mas sem
// mexer no dia (ver rede.h).
void redeAplica(uint32_t utc) {
  uint32_t placa = rtcEpoch();
  if (!placa) placa = pet.lastSeenEpoch;
  int16_t fz = redeFuso();
  bool ok = redeFusoConhecido(), sabia = ok;
  uint32_t e = redeAjusta(placa, utc, &fz, &ok);
  if (!e) {
    Serial.printf("[rede] hora recebida (%lu) mas nao aplicada: placa sem hora\n",
                  (unsigned long)utc);
    return;
  }
  if (!sabia) redeDefineFuso(fz);
  rtcSetEpoch(e);
  pet.setClock(e);
  redeMarcaUltima(e);
  redeProxima = millis() + REDE_DIA_MS;
  // Os ajustes abertos guardam a hora em edicao: sem isto, o OK depois de
  // um acerto pelo Wi-Fi poria de volta a hora velha.
  if (clockOpen) {
    clockH = (int)((e / 3600) % 24);
    clockM = (int)((e / 60) % 60);
    clockH0 = clockH;
    clockM0 = clockM;
  }
  Serial.printf("[rede] hora acertada: %+ld s, fuso %d min%s\n",
                (long)((int64_t)e - (int64_t)placa), (int)fz, sabia ? "" : " (aprendido agora)");
}

void redeLoop(uint32_t now) {
  redeTick(now);
  uint32_t utc;
  if (redeHoraNova(&utc)) redeAplica(utc);
  if (!redeTemRede() || redeOcupada() || (int32_t)(now - redeProxima) < 0) return;
  redeProxima = now + REDE_DE_NOVO_MS;   // se falhar, tenta de novo daqui a 6 h
  int pc = batPercent();
  if (pc >= 0 && pc < 10 && !batCharging()) return;   // bateria no fim: deixa
  if (redeSincroniza()) Serial.println("[rede] acerto automatico da hora");
}

// ---------------------------------------------------------------- desenho

// O leque do Wi-Fi: dois arcos e o ponto, ponto a ponto dentro da cunha de
// 90 graus para cima. O GFX nao tem arco, e montar com circulos cheios e
// apagados vazava o "apagado" para fora do botao.
void drawWifiLeque(int cx, int cy, int r, uint16_t cor) {
  int s = r / 4;   // espessura de cada arco e do vao
  for (int dy = -r; dy <= 0; dy++)
    for (int dx = dy; dx <= -dy; dx++) {   // |dx| <= -dy: a cunha
      int d2 = dx * dx + dy * dy;
      bool arco = (d2 <= r * r && d2 > (r - s) * (r - s)) ||
                  (d2 <= (r - 2 * s) * (r - 2 * s) && d2 > (r - 3 * s) * (r - 3 * s));
      if (arco) gfx->drawPixel(cx + dx, cy + dy, cor);
    }
  gfx->fillCircle(cx, cy - 1, s > 2 ? s - 1 : 2, cor);
}

void drawWifiBtn() {
  bool tem = redeTemRede();
  uint16_t fundo = tem ? C565(0x2c, 0x4a, 0x6e) : CARD_PAPER;
  gfx->fillRoundRect(WIFI_BTN_X, WIFI_BTN_Y, WIFI_BTN_W, WIFI_BTN_H, 14, fundo);
  gfx->drawRoundRect(WIFI_BTN_X, WIFI_BTN_Y, WIFI_BTN_W, WIFI_BTN_H, 14, CARD_INK);
  drawWifiLeque(WIFI_BTN_X + WIFI_BTN_W / 2, WIFI_BTN_Y + 37, 22, tem ? CARD_INK : CARD_SOFT);
}

// O nome da rede para a fonte da placa: so ASCII (um "Cafe" com acento em
// UTF-8 sairia como dois simbolos estranhos). E corta no que cabe.
void redeNomeVisivel(const char *s, char *out, int cap, int maxChars) {
  int n = 0;
  for (; s[n] && n < cap - 1 && n < maxChars; n++)
    out[n] = ((uint8_t)s[n] < 32 || (uint8_t)s[n] > 126) ? '?' : s[n];
  out[n] = 0;
  if ((int)strlen(s) > maxChars && n >= 2) out[n - 1] = out[n - 2] = '.';
}

// Botao com o texto no maior tamanho (ate 2) que cabe.
void redeBotao(int x, int y, int w, int h, uint16_t fundo, uint16_t tinta, const char *s) {
  gfx->fillRoundRect(x, y, w, h, 12, fundo);
  gfx->drawRoundRect(x, y, w, h, 12, CARD_INK);
  uint8_t t = textW(s, 2) <= w - 14 ? 2 : 1;
  gfx->setTextColor(tinta);
  setSize(t);
  setCur(x + (w - textW(s, t)) / 2, y + (h - 8 * t) / 2);
  printT(s);
}

// Passo 1: a rede, o estado, o fuso e os botoes.
#define RD_SSID_Y 84
#define RD_FUSO_Y 186
#define RD_FUSO_MENOS_X 92
#define RD_FUSO_MAIS_X 322
#define RD_FUSO_W 52
#define RD_FUSO_H 44
#define RD_PROC_X 93
#define RD_PROC_Y 246
#define RD_PROC_W 280
#define RD_BTN_H 46
#define RD_SYNC_X 53
#define RD_ESQ_X 239
#define RD_LIN_Y 302
#define RD_LIN_W 174
#define RD_OK_X 173
#define RD_OK_Y 360
#define RD_OK_W 120
#define RD_OK_H 44

void renderRedeInicio() {
  gfx->setTextColor(CARD_INK);
  setSize(3);
  setCur(centerX("Wi-Fi", 3), 44);
  printT("Wi-Fi");

  gfx->fillRoundRect(83, RD_SSID_Y, 300, 40, 8, CARD_PAPER);
  gfx->drawRoundRect(83, RD_SSID_Y, 300, 40, 8, CARD_INK);
  setSize(2);
  if (redeTemRede()) {
    char v[34];
    redeNomeVisivel(redeSsid(), v, sizeof(v), 22);
    gfx->setTextColor(CARD_INK);
    setCur(CX - textW(v, 2) / 2, RD_SSID_Y + 12);
    printT(v);
  } else {
    gfx->setTextColor(CARD_SOFT);
    setCur(centerX(T(S_WIFI_NONE), 2), RD_SSID_Y + 12);
    printT(T(S_WIFI_NONE));
  }

  // o estado: o que esta acontecendo, ou como terminou a ultima tentativa
  char st[64];
  uint16_t cor = CARD_SOFT;
  switch (redeEstado()) {
    case REDE_PROCURANDO: snprintf(st, sizeof(st), "%s", T(S_WIFI_SEARCHING)); break;
    case REDE_CONECTANDO:
    case REDE_HORA: snprintf(st, sizeof(st), "%s", T(S_WIFI_CONNECTING)); break;
    case REDE_ERRO_SENHA: snprintf(st, sizeof(st), "%s", T(S_WIFI_ERR_PASS)); cor = UI_BAR_WARN; break;
    case REDE_ERRO_REDE: snprintf(st, sizeof(st), "%s", T(S_WIFI_ERR_NET)); cor = UI_BAR_WARN; break;
    case REDE_ERRO_HORA: snprintf(st, sizeof(st), "%s", T(S_WIFI_ERR_TIME)); cor = UI_BAR_WARN; break;
    default:
      if (redeUltima()) {
        uint32_t u = redeUltima();
        snprintf(st, sizeof(st), T(S_WIFI_SYNCED), (unsigned)((u / 3600) % 24),
                 (unsigned)((u / 60) % 60));
        cor = UI_BAR_OK;
      } else {
        snprintf(st, sizeof(st), "%s", T(S_WIFI_NEVER));
      }
  }
  uint8_t ts = tallaQueCabe(st, 140, 2, 0);
  gfx->setTextColor(cor);
  setSize(ts);
  setCur(centerX(st, ts), 140);
  printT(st);

  // o fuso: legenda pequena em cima, - valor +
  gfx->setTextColor(CARD_SOFT);
  setSize(1);
  setCur(centerX(T(S_WIFI_TZ), 1), RD_FUSO_Y - 12);
  printT(T(S_WIFI_TZ));
  redeBotao(RD_FUSO_MENOS_X, RD_FUSO_Y, RD_FUSO_W, RD_FUSO_H, UI_WHITE, UI_INK, "-");
  redeBotao(RD_FUSO_MAIS_X, RD_FUSO_Y, RD_FUSO_W, RD_FUSO_H, UI_WHITE, UI_INK, "+");
  char fz[16];
  if (redeFusoConhecido()) {
    int m = redeFuso(), a = m < 0 ? -m : m;
    snprintf(fz, sizeof(fz), "UTC%c%d:%02d", m < 0 ? '-' : '+', a / 60, a % 60);
  } else {
    snprintf(fz, sizeof(fz), "UTC ?");
  }
  gfx->setTextColor(CARD_INK);
  setSize(2);
  setCur(centerX(fz, 2), RD_FUSO_Y + 14);
  printT(fz);

  redeBotao(RD_PROC_X, RD_PROC_Y, RD_PROC_W, RD_BTN_H, CARD_PAPER, CARD_INK, T(S_WIFI_SCAN));
  bool pode = redeTemRede() && !redeOcupada();
  redeBotao(RD_SYNC_X, RD_LIN_Y, RD_LIN_W, RD_BTN_H, pode ? UI_BAR_OK : CARD_DIM, CARD_PAPER,
            T(S_WIFI_SYNC));
  redeBotao(RD_ESQ_X, RD_LIN_Y, RD_LIN_W, RD_BTN_H, redeTemRede() ? UI_BAR_BAD : CARD_DIM,
            CARD_PAPER, T(S_WIFI_FORGET));
  redeBotao(RD_OK_X, RD_OK_Y, RD_OK_W, RD_OK_H, UI_BAR_OK, CARD_PAPER, "OK");
}

// Passo 2: a lista.
#define RL_Y 76
#define RL_H 44
#define RL_PASSO 48
#define RL_X 73
#define RL_W 320
#define RL_MAX 6
#define RL_BAIXO_Y 372

void drawCadeado(int x, int y, uint16_t cor, uint16_t fundo) {
  gfx->fillCircle(x + 5, y + 5, 5, cor);
  gfx->fillCircle(x + 5, y + 5, 3, fundo);
  gfx->fillRoundRect(x, y + 6, 11, 9, 2, cor);
}

void renderRedeLista() {
  gfx->setTextColor(CARD_INK);
  uint8_t tt = tallaQueCabe(T(S_WIFI_SCAN), 44, 2, 0);
  setSize(tt);
  setCur(centerX(T(S_WIFI_SCAN), tt), 44);
  printT(T(S_WIFI_SCAN));
  int n = redeAchadas();
  const char *aviso = nullptr;
  if (redeEstado() == REDE_PROCURANDO || n < 0) aviso = T(S_WIFI_SEARCHING);
  else if (n == 0) aviso = T(S_WIFI_NOTHING);
  if (aviso) {
    uint8_t ta = tallaQueCabe(aviso, 200, 2, 0);
    gfx->setTextColor(CARD_SOFT);
    setSize(ta);
    setCur(centerX(aviso, ta), 200);
    printT(aviso);
  } else {
    for (int i = 0; i < n && i < RL_MAX; i++) {
      int y = RL_Y + i * RL_PASSO;
      gfx->fillRoundRect(RL_X, y, RL_W, RL_H, 10, CARD_PAPER);
      gfx->drawRoundRect(RL_X, y, RL_W, RL_H, 10, CARD_DIM);
      char v[34];
      redeNomeVisivel(redeAchada(i), v, sizeof(v), 18);
      gfx->setTextColor(CARD_INK);
      setSize(2);
      setCur(RL_X + 14, y + 14);
      printT(v);
      // tres barrinhas de sinal: -60 ou melhor = 3, -75 = 2, o resto 1
      int8_t r = redeAchadaRssi(i);
      int barras = r >= -60 ? 3 : (r >= -75 ? 2 : 1);
      for (int b = 0; b < 3; b++) {
        int h = 6 + b * 5, bx = RL_X + RL_W - 34 + b * 8;
        gfx->fillRect(bx, y + RL_H - 12 - h, 5, h, b < barras ? CARD_INK : CARD_DIM);
      }
      if (!redeAchadaAberta(i)) drawCadeado(RL_X + RL_W - 58, y + 14, CARD_SOFT, CARD_PAPER);
    }
  }
  redeBotao(RL_X + 40, RL_BAIXO_Y, 110, 40, UI_WHITE, UI_INK, "<");
  redeBotao(RL_X + RL_W - 150, RL_BAIXO_Y, 110, 40, CARD_PAPER, CARD_INK, T(S_WIFI_SCAN));
}

// Passo 3: o teclado da senha. Mesma grade do teclado do apelido (6x5),
// so que com quatro camadas: a senha de Wi-Fi tem minusculas, numeros e
// simbolos, e o do apelido e so alfabeto de proposito.
#define SK_X 40
#define SK_Y 116
#define SK_W 64
#define SK_H 52
#define SK_TECLAS 26
static const char *const SK_CAMADAS[4] = {
  "abcdefghijklmnopqrstuvwxyz",
  "ABCDEFGHIJKLMNOPQRSTUVWXYZ",
  "1234567890@#$%&*-_+=.,!?/ ",
  "()[]{}<>'\"`~^|\\;:",
};

char senhaTecla(int i) {
  const char *c = SK_CAMADAS[senhaCamada & 3];
  return i < (int)strlen(c) ? c[i] : 0;
}

void renderRedeSenha() {
  char v[34];
  redeNomeVisivel(redeEscolhida, v, sizeof(v), 20);
  gfx->setTextColor(CARD_SOFT);
  setSize(2);
  setCur(centerX(v, 2), 40);
  printT(v);
  gfx->fillRoundRect(83, 64, 300, 40, 8, CARD_PAPER);
  gfx->drawRoundRect(83, 64, 300, 40, 8, CARD_INK);
  setSize(2);
  if (senhaLen) {
    // o fim da senha, que e onde se esta escrevendo (22 letras cabem)
    const char *s = senhaBuf + (senhaLen > 22 ? senhaLen - 22 : 0);
    gfx->setTextColor(CARD_INK);
    setCur(95, 76);
    printT(s);
  } else {
    gfx->setTextColor(CARD_SOFT);
    setCur(95, 76);
    printT(T(S_WIFI_PASSWORD));
  }
  for (int i = 0; i < 30; i++) {
    int x = SK_X + (i % 6) * SK_W, y = SK_Y + (i / 6) * SK_H;
    char c = i < SK_TECLAS ? senhaTecla(i) : 1;
    if (!c) continue;   // a camada de simbolos tem menos de 26
    bool especial = i >= SK_TECLAS;
    gfx->fillRoundRect(x, y, SK_W - 6, SK_H - 6, 6,
                       i == 29 ? UI_BAR_OK : (especial ? UI_BAR_WARN : CARD_PAPER));
    gfx->drawRoundRect(x, y, SK_W - 6, SK_H - 6, 6, CARD_INK);
    gfx->setTextColor(CARD_INK);
    const char *lab = nullptr;
    if (i == 26) lab = senhaCamada == 0 ? "ABC" : "abc";
    else if (i == 27) lab = senhaCamada == 2 ? "#+=" : "123";
    else if (i == 28) lab = "<-";
    else if (i == 29) lab = "OK";
    else if (c == ' ') lab = "spc";
    if (lab) {
      uint8_t t = strlen(lab) > 2 ? 1 : 2;
      setSize(t);
      setCur(x + (SK_W - 6 - textW(lab, t)) / 2, y + (SK_H - 6 - 8 * t) / 2);
      printT(lab);
    } else {
      setSize(2);
      setCur(x + (SK_W - 6) / 2 - 6, y + (SK_H - 6) / 2 - 8);
      printT(c);
    }
  }
}

void renderRede() {
  drawDexSkin();
  if (redeTela == 2) renderRedeLista();
  else if (redeTela == 3) renderRedeSenha();
  else renderRedeInicio();
  gfx->flush();
}

// ---------------------------------------------------------------- toques

bool redeDentro(int16_t x, int16_t y, int bx, int by, int bw, int bh) {
  return x >= bx && x < bx + bw && y >= by && y < by + bh;
}

void redeAbre() {
  redeTela = 1;
  sfxPlay(SFX_TAP);
}

void redeLimpaSenha() {
  memset(senhaBuf, 0, sizeof(senhaBuf));
  senhaLen = 0;
}

void redeVolta() {
  if (redeTela == 3) {
    redeLimpaSenha();
    redeTela = 2;
  } else if (redeTela == 2) {
    redeTela = 1;
  } else {
    redeTela = 0;
  }
}

void redeVaiLista() {
  redeTela = 2;
  redeProcura();
  sfxPlay(SFX_TAP);
}

void redeTapInicio(int16_t x, int16_t y) {
  if (redeDentro(x, y, 83, RD_SSID_Y, 300, 40) ||
      redeDentro(x, y, RD_PROC_X, RD_PROC_Y, RD_PROC_W, RD_BTN_H)) {
    redeVaiLista();
    return;
  }
  bool menos = redeDentro(x, y, RD_FUSO_MENOS_X, RD_FUSO_Y, RD_FUSO_W, RD_FUSO_H);
  bool mais = redeDentro(x, y, RD_FUSO_MAIS_X, RD_FUSO_Y, RD_FUSO_W, RD_FUSO_H);
  if (menos || mais) {
    // de meia em meia hora: os fusos de 45 min (Nepal) vao pelo USB
    int m = redeFusoConhecido() ? redeFuso() : 0;
    redeDefineFuso((int16_t)(m + (mais ? 30 : -30)));
    sfxPlay(SFX_TAP);
    return;
  }
  if (redeDentro(x, y, RD_SYNC_X, RD_LIN_Y, RD_LIN_W, RD_BTN_H)) {
    if (redeSincroniza()) sfxPlay(SFX_TAP);
    else sfxPlay(SFX_DENY);
    return;
  }
  if (redeDentro(x, y, RD_ESQ_X, RD_LIN_Y, RD_LIN_W, RD_BTN_H)) {
    if (!redeTemRede()) return;
    redeEsquece();
    sfxPlay(SFX_DENY);
    return;
  }
  if (redeDentro(x, y, RD_OK_X, RD_OK_Y, RD_OK_W, RD_OK_H)) {
    redeTela = 0;
    sfxPlay(SFX_TAP);
  }
}

void redeTapLista(int16_t x, int16_t y) {
  if (redeDentro(x, y, RL_X + 40, RL_BAIXO_Y, 110, 40)) { redeTela = 1; return; }
  if (redeDentro(x, y, RL_X + RL_W - 150, RL_BAIXO_Y, 110, 40)) { redeVaiLista(); return; }
  int n = redeAchadas();
  if (redeEstado() == REDE_PROCURANDO || n <= 0) return;
  if (x < RL_X || x >= RL_X + RL_W || y < RL_Y) return;
  int i = (y - RL_Y) / RL_PASSO;
  if (i >= n || i >= RL_MAX || y - RL_Y - i * RL_PASSO >= RL_H) return;   // no vao: nada
  strncpy(redeEscolhida, redeAchada(i), sizeof(redeEscolhida) - 1);
  redeEscolhida[sizeof(redeEscolhida) - 1] = 0;
  sfxPlay(SFX_TAP);
  if (redeAchadaAberta(i)) {   // rede aberta: nem pergunta senha
    redeGuarda(redeEscolhida, "");
    redeSincroniza();
    redeTela = 1;
    return;
  }
  redeLimpaSenha();
  senhaCamada = 0;
  redeTela = 3;
}

void redeTapSenha(int16_t x, int16_t y) {
  if (x < SK_X || y < SK_Y) return;   // ver keyboardTap: filtra antes de dividir
  int col = (x - SK_X) / SK_W, row = (y - SK_Y) / SK_H;
  if (col >= 6 || row >= 5) return;
  int i = row * 6 + col;
  if (i == 26) { senhaCamada = senhaCamada == 0 ? 1 : 0; return; }
  if (i == 27) { senhaCamada = senhaCamada == 2 ? 3 : 2; return; }
  if (i == 28) {
    if (senhaLen) senhaBuf[--senhaLen] = 0;
    return;
  }
  if (i == 29) {
    redeGuarda(redeEscolhida, senhaBuf);
    redeLimpaSenha();
    redeSincroniza();
    redeTela = 1;
    sfxPlay(SFX_TAP);
    return;
  }
  char c = senhaTecla(i);
  if (!c || senhaLen >= sizeof(senhaBuf) - 1) return;
  senhaBuf[senhaLen++] = c;
  senhaBuf[senhaLen] = 0;
  if (senhaCamada == 1) senhaCamada = 0;   // como no celular: o ABC vale uma letra
}

void redeTap(int16_t x, int16_t y) {
  if (redeTela == 2) redeTapLista(x, y);
  else if (redeTela == 3) redeTapSenha(x, y);
  else redeTapInicio(x, y);
}

// ---------------------------------------------------------------- serial
// WIFI                          estado (a senha NUNCA sai: so "senha=sim")
// WIFI SET <ssid hex> <senha hex | ->   guarda e ja acerta a hora
// WIFI FUSO <minutos>           poe o fuso (o que a pagina tira do navegador)
// WIFI SYNC | ESQUECE | SCAN | LISTA
// Em hexadecimal porque o SSID e a senha podem ter espacos e qualquer
// simbolo, e a linha do serial corta no fim e apara as pontas.

int hexDigito(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

// decodifica `n` caracteres hex de `h` em out (com o 0 no fim)
bool deHex(const char *h, int n, char *out, int cap) {
  if (n % 2 || n / 2 >= cap) return false;
  for (int i = 0; i < n; i += 2) {
    int a = hexDigito(h[i]), b = hexDigito(h[i + 1]);
    if (a < 0 || b < 0 || (a == 0 && b == 0)) return false;
    out[i / 2] = (char)(a * 16 + b);
  }
  out[n / 2] = 0;
  return true;
}

void redeSerialEstado() {
  char fz[8];
  if (redeFusoConhecido()) snprintf(fz, sizeof(fz), "%d", (int)redeFuso());
  else snprintf(fz, sizeof(fz), "?");
  Serial.printf("wifi rede=%s senha=%s estado=%d fuso=%s ultima=%lu\n",
                redeTemRede() ? redeSsid() : "-", redeTemRede() ? "guardada" : "nao",
                (int)redeEstado(), fz, (unsigned long)redeUltima());
}

void redeSerial(const String &line) {
  const char *r = line.c_str() + 4;
  while (*r == ' ') r++;
  if (!*r) {
    redeSerialEstado();
  } else if (strncmp(r, "SET ", 4) == 0) {
    const char *a = r + 4;
    while (*a == ' ') a++;
    const char *esp = strchr(a, ' ');
    const char *b = esp ? esp + 1 : nullptr;
    while (b && *b == ' ') b++;
    char s[33], p[65];
    bool ok = esp && b && *b && deHex(a, (int)(esp - a), s, sizeof(s));
    if (ok) {
      if (strcmp(b, "-") == 0) p[0] = 0;   // rede aberta
      else ok = deHex(b, (int)strlen(b), p, sizeof(p));
    }
    if (!ok) {
      Serial.println("ERRO: WIFI SET <ssid hex> <senha hex | ->");
    } else {
      redeGuarda(s, p);
      memset(p, 0, sizeof(p));
      Serial.printf("rede guardada: %s; acertando a hora%s\n", s,
                    redeSincroniza() ? "" : " (agora nao: radio ocupado)");
    }
  } else if (strncmp(r, "FUSO ", 5) == 0) {
    int m = atoi(r + 5);
    if (m < -720 || m > 840) {
      Serial.println("ERRO: fuso em minutos, de -720 a 840");
    } else {
      redeDefineFuso((int16_t)m);
      redeSerialEstado();
    }
  } else if (strcmp(r, "SYNC") == 0) {
    Serial.println(redeSincroniza() ? "acertando a hora" : "ERRO: sem rede guardada ou radio ocupado");
  } else if (strcmp(r, "ESQUECE") == 0) {
    redeEsquece();
    Serial.println("rede esquecida");
  } else if (strcmp(r, "SCAN") == 0) {
    redeProcura();
    Serial.println("procurando: WIFI LISTA daqui a uns 5 s");
  } else if (strcmp(r, "LISTA") == 0) {
    int n = redeAchadas();
    for (int i = 0; i < n; i++)
      Serial.printf("%2d %4d %s %s\n", i, (int)redeAchadaRssi(i),
                    redeAchadaAberta(i) ? "aberta " : "senha  ", redeAchada(i));
    Serial.printf("%d redes\n", n < 0 ? 0 : n);
  } else {
    Serial.println("ERRO: WIFI [SET|FUSO|SYNC|ESQUECE|SCAN|LISTA]");
  }
  Serial.println("DONE");
}
