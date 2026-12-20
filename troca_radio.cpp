// Radio das trocas: ver troca_radio.h.
#include "troca_radio.h"

#include <string.h>

#include "rede.h"

// ---- o codigo da sala (puro: igual na placa e no PC)
bool radioCodigoOk(const char *c) {
  if (!c || strlen(c) != 4) return false;
  for (int i = 0; i < 4; i++)
    if (!strchr(RADIO_CODIGO_ALFA, c[i]) || !c[i]) return false;
  return true;
}

void radioCodigoNovo(char out[5], uint32_t s) {
  for (int i = 0; i < 4; i++) {
    s = s * 1103515245u + 12345u;
    out[i] = RADIO_CODIGO_ALFA[(s >> 16) & 31];
  }
  out[4] = 0;
}

static bool modoOnline = false;
static volatile uint8_t onl = RO_DESLIGADO;
static char sala[5] = "";
static bool anfitria = false;

bool radioEhOnline() { return modoOnline; }
RadioOnline radioOnline() { return (RadioOnline)onl; }
const char *radioSala() { return modoOnline ? sala : ""; }

#ifdef ESP_PLATFORM
// ================================================================ placa
#include <WiFi.h>
#include <esp_crt_bundle.h>
#include <esp_mac.h>
#include <esp_now.h>
#include <esp_transport.h>
#include <esp_transport_ssl.h>
#include <esp_transport_ws.h>
#include <esp_wifi.h>

#define FILA 8
#define TAM 256
// O callback do ESP-NOW roda na tarefa do Wi-Fi: so copia para uma fila e
// o loop() le de la. Nada de mexer no protocolo fora do loop. A sala online
// usa a mesma fila de chegada (e outra de saida): a tarefa dela tambem nao
// mexe no protocolo.
struct Recebido {
  int n;
  uint8_t b[TAM];
};
static Recebido fila[FILA];
static volatile uint8_t cab = 0, cauda = 0;
static Recebido saida[FILA];
static volatile uint8_t scab = 0, scauda = 0;
static portMUX_TYPE trava = portMUX_INITIALIZER_UNLOCKED;
static bool ligado = false;

static void poeNaFila(Recebido *f, volatile uint8_t &c, volatile uint8_t &ca,
                      const uint8_t *d, int n) {
  if (n <= 0 || n > TAM) return;
  portENTER_CRITICAL(&trava);
  uint8_t prox = (uint8_t)((c + 1) % FILA);
  if (prox != ca) {   // cheia: descarta (o protocolo reenvia)
    memcpy(f[c].b, d, n);
    f[c].n = n;
    c = prox;
  }
  portEXIT_CRITICAL(&trava);
}

static int tiraDaFila(Recebido *f, volatile uint8_t &c, volatile uint8_t &ca,
                      uint8_t *buf, int cap) {
  int n = 0;
  portENTER_CRITICAL(&trava);
  if (ca != c) {
    n = f[ca].n <= cap ? f[ca].n : 0;
    if (n) memcpy(buf, f[ca].b, n);
    ca = (uint8_t)((ca + 1) % FILA);
  }
  portEXIT_CRITICAL(&trava);
  return n;
}

static void aoReceber(const esp_now_recv_info_t *, const uint8_t *d, int n) {
  poeNaFila(fila, cab, cauda, d, n);
}

static void garantePar(const uint8_t *mac) {
  if (esp_now_is_peer_exist(mac)) return;
  esp_now_peer_info_t p;
  memset(&p, 0, sizeof(p));
  memcpy(p.peer_addr, mac, 6);
  p.channel = 1;
  p.ifidx = WIFI_IF_STA;
  p.encrypt = false;
  esp_now_add_peer(&p);
}

// ---- a tarefa da sala online: TLS + WebSocket. Roda no nucleo 0, longe da
// tela. So fala com o loop() pelas duas filas e pelo `onl`.
static volatile bool parar = false;
static volatile bool tarefaViva = false;

static void tarefaSala(void *) {
  {   // bloco: os objetos morrem ANTES do vTaskDelete (leva 86)
    esp_transport_handle_t ssl = esp_transport_ssl_init();
    esp_transport_handle_t ws = ssl ? esp_transport_ws_init(ssl) : nullptr;
    char caminho[48];
    snprintf(caminho, sizeof caminho, "/v1/sala/%s?papel=%c", sala, anfitria ? 'a' : 'c');
    bool ok = false;
    if (ws) {
      esp_transport_ssl_crt_bundle_attach(ssl, esp_crt_bundle_attach);
      esp_transport_ws_set_path(ws, caminho);
      ok = esp_transport_connect(ws, RADIO_SERVIDOR, 443, 10000) >= 0;
    }
    Serial.printf("[sala] %s %s -> %s\n", sala, anfitria ? "anfitria" : "convidada",
                  ok ? "conectou" : "falhou");
    if (!ok) onl = RO_ERRO_SERVIDOR;
    uint32_t ultimoPing = millis(), ultimaResposta = millis();
    static uint8_t buf[TAM];
    while (ok && !parar) {
      // o que o loop() mandou
      int n;
      while ((n = tiraDaFila(saida, scab, scauda, buf, sizeof buf)) > 0) {
        if (esp_transport_ws_send_raw(ws, (ws_transport_opcodes_t)(WS_TRANSPORT_OPCODES_BINARY |
                                                                  WS_TRANSPORT_OPCODES_FIN),
                                      (const char *)buf, n, 2000) < 0) {
          ok = false;
          break;
        }
      }
      if (!ok) break;
      // de 25 em 25 s um "ping": o servidor responde "pong". Sem resposta
      // em 70 s, a conexao morreu sem avisar (o roteador derrubou).
      uint32_t agora = millis();
      if (agora - ultimoPing > 25000) {
        ultimoPing = agora;
        // NUNCA um literal: o ws_send aplica a mascara NO PROPRIO buffer, e
        // "ping" mora na flash (so leitura) -> panico 25 s apos conectar
        // (o coredump da leva 88). Copia em RAM.
        char ping[4] = { 'p', 'i', 'n', 'g' };
        esp_transport_ws_send_raw(ws, (ws_transport_opcodes_t)(WS_TRANSPORT_OPCODES_TEXT |
                                                              WS_TRANSPORT_OPCODES_FIN),
                                  ping, 4, 2000);
      }
      if (agora - ultimaResposta > 70000) { ok = false; break; }
      int r = esp_transport_poll_read(ws, 20);
      if (r < 0) { ok = false; break; }
      if (r == 0) continue;
      n = esp_transport_read(ws, (char *)buf, sizeof buf - 1, 1000);
      if (n < 0) { ok = false; break; }
      int op = esp_transport_ws_get_read_opcode(ws) & 0x0F;
      if (op == WS_TRANSPORT_OPCODES_CLOSE) { ok = false; break; }
      if (n == 0) continue;   // um controle (ping do servidor) ja tratado
      ultimaResposta = agora;
      if (op == WS_TRANSPORT_OPCODES_BINARY) {
        poeNaFila(fila, cab, cauda, buf, n);
      } else if (op == WS_TRANSPORT_OPCODES_TEXT) {
        buf[n] = 0;
        const char *t = (const char *)buf;
        if (!strcmp(t, "ok")) onl = anfitria ? RO_ESPERA : onl;
        else if (!strcmp(t, "par")) onl = RO_PAR;
        else if (!strcmp(t, "saiu")) onl = RO_SAIU;
        else if (!strcmp(t, "ocupada")) { onl = RO_ERRO_OCUPADA; ok = false; }
        else if (!strcmp(t, "nao_existe")) { onl = RO_ERRO_NAO_EXISTE; ok = false; }
      }
    }
    // caiu sem ter sido um erro ja dito: e queda
    if (!parar && onl != RO_ERRO_SERVIDOR && onl != RO_ERRO_OCUPADA &&
        onl != RO_ERRO_NAO_EXISTE)
      onl = RO_CAIU;
    if (ws) {
      esp_transport_close(ws);
      esp_transport_destroy(ws);
    }
    if (ssl) esp_transport_destroy(ssl);
    Serial.printf("[sala] fim (%d)\n", (int)onl);
  }
  tarefaViva = false;
  vTaskDelete(nullptr);
}

static void paraTarefa() {
  if (!tarefaViva) return;
  parar = true;
  for (int i = 0; i < 300 && tarefaViva; i++) delay(10);   // ate 3 s
}

bool radioLigaOnline(const char *codigo, bool anf) {
  if (!radioCodigoOk(codigo)) return false;
  radioDesliga();
  if (!redeLigaSta()) return false;
  memcpy(sala, codigo, 5);
  anfitria = anf;
  modoOnline = true;
  ligado = true;
  onl = RO_WIFI;
  cab = cauda = 0;
  scab = scauda = 0;
  parar = false;
  return true;
}

bool radioLiga() {
  if (ligado) return true;
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  if (esp_now_init() != ESP_OK) {
    WiFi.mode(WIFI_OFF);
    return false;
  }
  esp_now_register_recv_cb(aoReceber);
  static const uint8_t TODOS[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
  garantePar(TODOS);
  cab = cauda = 0;
  ligado = true;
  return true;
}

void radioDesliga() {
  if (!ligado) return;
  if (modoOnline) {
    paraTarefa();
    redeDesligaSta();
    modoOnline = false;
    onl = RO_DESLIGADO;
    sala[0] = 0;
    ligado = false;
    return;
  }
  esp_now_deinit();
  WiFi.mode(WIFI_OFF);
  ligado = false;
}

bool radioLigado() { return ligado; }

void radioMac(uint8_t mac[6]) { esp_read_mac(mac, ESP_MAC_WIFI_STA); }

void radioEnvia(const uint8_t *mac, const uint8_t *buf, int n) {
  if (!ligado) return;
  if (modoOnline) {
    // so com as duas na sala: antes disso nao ha a quem (o protocolo reenvia)
    if (onl == RO_PAR) poeNaFila(saida, scab, scauda, buf, n);
    return;
  }
  garantePar(mac);
  esp_now_send(mac, buf, (size_t)n);
}

int radioRecebe(uint8_t *buf, int cap) { return tiraDaFila(fila, cab, cauda, buf, cap); }

void radioTick(uint32_t) {
  if (!modoOnline || onl != RO_WIFI) return;
  int8_t e = redeStaEstado();
  if (e < 0) { onl = RO_ERRO_WIFI; return; }
  if (e == 0) return;
  onl = RO_SERVIDOR;
  tarefaViva = true;
  if (xTaskCreatePinnedToCore(tarefaSala, "sala", 12288, nullptr, 1, nullptr, 0) != pdPASS) {
    tarefaViva = false;
    onl = RO_ERRO_SERVIDOR;
  }
}

void radioFantasmaOnline(RadioOnline) {}

#else
// ================================================================ PC
// A placa fantasma: um segundo protocolo inteiro, com ganchos que so
// fingem gravar. Responde ao convite e oferece um Kadabra nv25.
//
// Leva 88: na sala online ela e a amiga do outro lado. O "servidor
// fantasma" segue os mesmos passos (Wi-Fi, servidor, sala) e so deixa os
// pacotes passarem com as duas na sala (RO_PAR), como o de verdade.
#include <deque>
#include <vector>

#include "duelo.h"
#include "troca.h"

static const uint8_t EU[6] = { 0x02, 0x00, 0x00, 0x00, 0x00, 0x01 };
static const uint8_t ELA[6] = { 0x02, 0x00, 0x00, 0x00, 0x00, 0x02 };
static bool ligado = false;
static std::deque<std::vector<uint8_t>> paraMim;
static Troca fantasma;
static Duelo fduelo;   // a batalha: aceita e manda o time dela
static TrocaDiario fdiario;
static uint32_t relogio = 0;
static bool fCala = false;        // testes: a fantasma some (nao manda nada)
static bool fHashErrado = false;  // testes: ela ve outro combate
static RadioOnline fOnline = RO_PAR;   // o que o servidor fantasma responde
static uint32_t fPasso = 0;            // quando o passo online atual comecou

// O combate e o da tela (o mesmo processo): ela le o ponto aberto la.
bool pvpFantasmaJoga(uint8_t lado, uint16_t k, DueloDecisao d[2], uint32_t &hash);

void radioFantasmaCala(bool s) { fCala = s; }
void radioFantasmaHashErrado(bool s) { fHashErrado = s; }
// Ela convida para batalhar (e anfitria): a tela daqui e a convidada.
void radioFantasmaConvida(uint8_t regras) {
  if (!ligado) return;
  static uint32_t s = 0x7A11u;
  s = s * 1103515245u + 12345u;
  fantasma.convidar(EU, s | 1u, regras);
}

// No meio da sala (RO_PAR): RO_SAIU/RO_CAIU acontecem na hora. Antes de
// entrar, e a resposta que o servidor vai dar.
void radioFantasmaOnline(RadioOnline r) {
  fOnline = r;
  if (modoOnline && onl == RO_PAR && (r == RO_SAIU || r == RO_CAIU)) onl = r;
}

// so entre as duas na sala, quando online
static bool passa() { return !modoOnline || onl == RO_PAR; }

static void fEnvia(void *, const uint8_t *, const uint8_t *b, int n) {
  if (ligado && !fCala && passa()) paraMim.emplace_back(b, b + n);
}
static bool fPrepara(void *, TrocaDiario &d) {
  trocaSelaDiario(d);
  fdiario = d;
  return true;
}
static bool fAplica(void *, const TrocaDiario &) { return true; }

static void fantasmaNova() {
  paraMim.clear();
  fantasma = Troca();
  fantasma.g.enviar = fEnvia;
  fantasma.g.preparar = fPrepara;
  fantasma.g.aplicar = fAplica;
  fantasma.titular = 64;   // Kadabra
  fantasma.nivel = 25;
  fantasma.comeca(ELA);
  fduelo = Duelo();
  fduelo.g.enviar = fEnvia;
  fCala = false;
  fHashErrado = false;
  fantasma.tick(relogio);
}

bool radioLiga() {
  ligado = true;
  fantasmaNova();
  return true;
}

bool radioLigaOnline(const char *codigo, bool anf) {
  if (!radioCodigoOk(codigo)) return false;
  radioDesliga();
  if (!redeLigaSta()) return false;
  memcpy(sala, codigo, 5);
  anfitria = anf;
  modoOnline = true;
  onl = RO_WIFI;
  fPasso = 0xFFFFFFFFu;   // o relogio dela pode estar parado: comeca no 1o tick
  ligado = true;
  fantasmaNova();
  return true;
}

void radioDesliga() {
  ligado = false;
  paraMim.clear();
  if (modoOnline) {
    redeDesligaSta();
    modoOnline = false;
    onl = RO_DESLIGADO;
    sala[0] = 0;
  }
}

bool radioLigado() { return ligado; }

void radioMac(uint8_t mac[6]) { memcpy(mac, EU, 6); }

void radioEnvia(const uint8_t *, const uint8_t *buf, int n) {
  if (!ligado || !passa()) return;
  fantasma.recebe(buf, n, relogio);
  fduelo.recebe(buf, n, relogio);
}

int radioRecebe(uint8_t *buf, int cap) {
  if (paraMim.empty()) return 0;
  std::vector<uint8_t> p = paraMim.front();
  paraMim.pop_front();
  if ((int)p.size() > cap) return 0;
  memcpy(buf, p.data(), p.size());
  return (int)p.size();
}

// Os passos da sala fantasma, cada um com um respiro (a tela tem de ser
// vista em cada um nos testes): Wi-Fi -> servidor -> sala -> par.
static void tickOnline(uint32_t agora) {
  if (fPasso == 0xFFFFFFFFu) fPasso = agora;
  if (agora - fPasso < 400) return;
  switch (onl) {
    case RO_WIFI: {
      int8_t e = redeStaEstado();
      if (e < 0) { onl = RO_ERRO_WIFI; return; }
      if (e == 0) return;
      onl = RO_SERVIDOR;
      break;
    }
    case RO_SERVIDOR:
      if (fOnline == RO_ERRO_SERVIDOR || fOnline == RO_ERRO_OCUPADA ||
          fOnline == RO_ERRO_NAO_EXISTE) {
        onl = fOnline;
        return;
      }
      onl = anfitria ? RO_ESPERA : RO_PAR;   // a convidada ja encontra a anfitria
      break;
    case RO_ESPERA:
      if (fOnline == RO_ESPERA) return;     // testes: ninguem entra
      onl = RO_PAR;
      break;
    default:
      return;
  }
  fPasso = agora;
}

void radioTick(uint32_t agora) {
  if (!ligado) return;
  relogio = agora;
  if (modoOnline) {
    tickOnline(agora);
    if (onl != RO_PAR) return;   // a amiga so existe com as duas na sala
  }
  fantasma.tick(agora);
  // a fantasma e boazinha: aceita o convite, oferece e aceita o par
  if (fantasma.estado == TE_CONVIDADO) fantasma.aceitarConvite();
  // Convite para batalhar: passa ao Duelo e manda o time dela (Kadabra,
  // Machoke, Graveler, Haunter, Golem, Alakazam: os seis do PC).
  if (fantasma.podeDuelar()) {
    fantasma.entregaDuelo();
    fduelo.comeca(ELA, fantasma.outro, fantasma.sessao, fantasma.anfitriao, fantasma.modo);
    static const int16_t ESP[6] = { 64, 67, 75, 93, 76, 65 };
    uint8_t regs[DUELO_MAX][TROCA_MON];
    for (uint8_t i = 0; i < fduelo.n; i++) {
      StoredMon m;
      m.species = ESP[i];
      m.exp = 15625;
      m.hpLeft = 60;
      memcpy(regs[i], &m, TROCA_MON);
    }
    fduelo.meuTime(regs, fduelo.n);
  }
  fduelo.tick(agora);
  // No combate: joga pelo lado dela quando o ponto aberto na tela e o dela.
  if (fduelo.estado == DU_BATALHA) {
    DueloDecisao d[2];
    uint32_t h = 0;
    if (!fduelo.jaDecidi() && pvpFantasmaJoga(fduelo.meuLado(), fduelo.ponto(), d, h))
      fduelo.decidePar(d, fHashErrado ? (h ^ 0x5A5A5A5Au) : h);
    if (fduelo.temAsDuas()) fduelo.avanca();
  }
  // acabou (o outro saiu ou sumiu): volta a procurar, como o OK da tela
  if (fantasma.estado == TE_DUELO && fduelo.estado == DU_FIM) {
    fantasma.estado = TE_PROCURA;
    fantasma.comeca(ELA);
  }
  if (fantasma.estado == TE_ESCOLHA && !fantasma.tenhoMeu && !fantasma.modo) {
    StoredMon m;
    m.species = 64;
    m.exp = 15625;   // nv25 no crescimento medio
    m.hpLeft = 60;
    m.moves[0] = 93;
    m.ppLeft[0] = 25;
    fantasma.oferecer(1, (const uint8_t *)&m);
  }
  if (fantasma.podeAceitar()) fantasma.aceitar();
}
#endif
