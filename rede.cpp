// Wi-Fi da casa para acertar o relogio: ver rede.h.
#include "rede.h"

#include <Preferences.h>
#include <string.h>

#include "atualiza.h"
#include "troca_radio.h"

// ================================================================ comum
// (NVS, fuso e a conta da hora: iguais na placa e no PC)

static Preferences nv;
static char ssid[33] = "";
static char senha[65] = "";
static int16_t fuso = 0;
static bool fusoOk = false;
static uint32_t ultima = 0;

static RedeEstado estado = REDE_PARADA;
static bool missaoInstala = false;   // a conexao e para instalar, nao para a hora
static bool horaPronta = false;
static uint32_t horaUtc = 0;

static char achadas[REDE_ACHADAS_MAX][33];
static int8_t achadasRssi[REDE_ACHADAS_MAX];
static bool achadasAbertas[REDE_ACHADAS_MAX];
static int nAchadas = -1;

void redeInicia() {
  // Sem rede guardada o namespace nem existe: abrir so-leitura falha, e na
  // placa cada get de chave ausente sujaria o log do arranque.
  if (!nv.begin("rede", true)) return;
  if (nv.isKey("ssid")) nv.getString("ssid", ssid, sizeof(ssid));
  if (nv.isKey("pass")) nv.getString("pass", senha, sizeof(senha));
  fuso = nv.getShort("fuso", 0);
  fusoOk = nv.getBool("fusoOk", false);
  ultima = nv.getUInt("ultima", 0);
  nv.end();
  ssid[sizeof(ssid) - 1] = 0;
  senha[sizeof(senha) - 1] = 0;
}

static void gravaFuso() {
  nv.begin("rede", false);
  nv.putShort("fuso", fuso);
  nv.putBool("fusoOk", fusoOk);
  nv.end();
}

bool redeTemRede() { return ssid[0] != 0; }
const char *redeSsid() { return ssid; }

void redeGuarda(const char *s, const char *p) {
  strncpy(ssid, s ? s : "", sizeof(ssid) - 1);
  ssid[sizeof(ssid) - 1] = 0;
  strncpy(senha, p ? p : "", sizeof(senha) - 1);
  senha[sizeof(senha) - 1] = 0;
  nv.begin("rede", false);
  nv.putString("ssid", ssid);
  nv.putString("pass", senha);
  nv.end();
  if (estado >= REDE_OK) estado = REDE_PARADA;   // o erro era da rede velha
}

void redeEsquece() {
  redeCancela();
  ssid[0] = 0;
  memset(senha, 0, sizeof(senha));
  ultima = 0;
  nv.begin("rede", false);
  nv.remove("ssid");
  nv.remove("pass");
  nv.remove("ultima");
  nv.end();
  estado = REDE_PARADA;
}

RedeEstado redeEstado() { return estado; }
bool redeOcupada() {
  return estado == REDE_PROCURANDO || estado == REDE_CONECTANDO || estado == REDE_HORA ||
         estado == REDE_VERSAO || estado == REDE_INSTALANDO;
}

int redeAchadas() { return nAchadas; }
const char *redeAchada(int i) { return (i >= 0 && i < nAchadas) ? achadas[i] : ""; }
int8_t redeAchadaRssi(int i) { return (i >= 0 && i < nAchadas) ? achadasRssi[i] : -127; }
bool redeAchadaAberta(int i) { return (i >= 0 && i < nAchadas) && achadasAbertas[i]; }

bool redeHoraNova(uint32_t *utc) {
  if (!horaPronta) return false;
  horaPronta = false;
  if (utc) *utc = horaUtc;
  return true;
}

int16_t redeFuso() { return fuso; }
bool redeFusoConhecido() { return fusoOk; }
void redeDefineFuso(int16_t m) {
  if (m < -720) m = -720;
  if (m > 840) m = 840;
  fuso = m;
  fusoOk = true;
  gravaFuso();
}
void redeReaprendeFuso() {
  if (!fusoOk) return;
  fusoOk = false;
  gravaFuso();
}
uint32_t redeUltima() { return ultima; }
void redeMarcaUltima(uint32_t local) {
  ultima = local;
  nv.begin("rede", false);
  nv.putUInt("ultima", ultima);
  nv.end();
}

// 2025-01-01: menos que isso nao e uma resposta de NTP, e lixo
#define UTC_MINIMA 1735689600UL

uint32_t redeAjusta(uint32_t placa, uint32_t utc, int16_t *fz, bool *ok) {
  if (!placa || utc < UTC_MINIMA || !fz || !ok) return 0;
  int32_t hp = (int32_t)(placa % 86400), hu = (int32_t)(utc % 86400);
  if (!*ok) {
    // a diferenca de hora do dia, levada para -12h..+14h e arredondada a
    // 30 min: o relogio a mao pode estar uns minutos torto, o fuso nao (e
    // os de meia hora existem: India, Ira, Terra Nova, centro da Australia)
    int32_t d = hp - hu;
    while (d < -43200) d += 86400;
    while (d > 50400) d -= 86400;
    int32_t q = (d >= 0 ? d + 900 : d - 900) / 1800;
    *fz = (int16_t)(q * 30);
    *ok = true;
  }
  int32_t hn = (hu + (int32_t)*fz * 60) % 86400;
  if (hn < 0) hn += 86400;
  int64_t nova = (int64_t)(placa / 86400) * 86400 + hn;
  // 23:58 na placa e 00:01 de verdade: e o dia SEGUINTE, nao o mesmo
  if (nova - (int64_t)placa > 43200) nova -= 86400;
  else if ((int64_t)placa - nova > 43200) nova += 86400;
  return nova > 0 ? (uint32_t)nova : 0;
}

static void horaChegou(uint32_t utc) {
  horaUtc = utc;
  horaPronta = true;
  estado = REDE_OK;
}

// Ja conectado e com a hora: aproveita a conexao para perguntar se ha
// versao nova (true = ficou perguntando, o Wi-Fi continua ligado).
static bool perguntaVersao() {
  if (!atuTrabalhoComeca(ATU_T_CHECA)) return false;
  estado = REDE_VERSAO;
  return true;
}

#ifdef ESP_PLATFORM
// ================================================================ placa
#include <WiFi.h>
#include <WiFiUdp.h>

static WiFiUDP udp;
static uint32_t desde = 0, ultimoEnvio = 0;
static uint8_t envios = 0;
static bool viuSemRede = false;
static bool udpAberto = false;

static const char *const SERVIDORES[] = { "pool.ntp.org", "time.google.com",
                                          "time.cloudflare.com", "a.st1.ntp.br" };

static void desliga() {
  if (udpAberto) {
    udp.stop();
    udpAberto = false;
  }
  WiFi.disconnect(true);   // true = desliga o radio da estacao
  WiFi.mode(WIFI_OFF);
}

void redeCancela() {
  if (estado == REDE_PROCURANDO) WiFi.scanDelete();
  // a tarefa da atualizacao para no proximo pedaco; o que ja baixou fica
  // em /upd e nada no lugar foi tocado (atualiza.h)
  if (estado == REDE_INSTALANDO) atuProgresso()->cancelar = true;
  if (redeOcupada()) {
    desliga();
    estado = REDE_PARADA;
  }
}

static bool conecta(bool instala) {
  if (!ssid[0] || redeOcupada() || radioLigado() || atuTrabalhando()) return false;
  WiFi.persistent(false);   // a senha e nossa: o nucleo nao grava a copia dele
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);
  WiFi.begin(ssid, senha[0] ? senha : nullptr);
  missaoInstala = instala;
  estado = REDE_CONECTANDO;
  desde = millis();
  viuSemRede = false;
  return true;
}

bool redeSincroniza() { return conecta(false); }
bool redeInstala() { return conecta(true); }

void redeProcura() {
  if (redeOcupada() || radioLigado()) return;
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  WiFi.scanNetworks(true);
  estado = REDE_PROCURANDO;
  desde = millis();
}

static void enviaNtp() {
  uint8_t p[48];
  memset(p, 0, sizeof(p));
  p[0] = 0x1B;   // LI 0, versao 3, modo cliente
  const char *srv = SERVIDORES[envios % (sizeof(SERVIDORES) / sizeof(SERVIDORES[0]))];
  if (udp.beginPacket(srv, 123)) {
    udp.write(p, sizeof(p));
    udp.endPacket();
  }
  envios++;
  ultimoEnvio = millis();
}

static void terminaVarredura(int n) {
  nAchadas = 0;
  for (int i = 0; i < n && nAchadas < REDE_ACHADAS_MAX; i++) {
    String s = WiFi.SSID(i);
    if (!s.length()) continue;   // rede oculta: sem nome nao da para escolher
    bool repetida = false;
    for (int j = 0; j < nAchadas; j++)
      if (strcmp(achadas[j], s.c_str()) == 0) repetida = true;   // mesh/2,4+5 GHz
    if (repetida) continue;
    strncpy(achadas[nAchadas], s.c_str(), 32);
    achadas[nAchadas][32] = 0;
    int32_t r = WiFi.RSSI(i);
    achadasRssi[nAchadas] = (int8_t)(r < -127 ? -127 : (r > 0 ? 0 : r));
    achadasAbertas[nAchadas] = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
    nAchadas++;
  }
  // a mais forte primeiro (insercao: sao no maximo 12)
  for (int i = 1; i < nAchadas; i++)
    for (int j = i; j > 0 && achadasRssi[j] > achadasRssi[j - 1]; j--) {
      char t[33];
      memcpy(t, achadas[j], 33);
      memcpy(achadas[j], achadas[j - 1], 33);
      memcpy(achadas[j - 1], t, 33);
      int8_t r = achadasRssi[j];
      achadasRssi[j] = achadasRssi[j - 1];
      achadasRssi[j - 1] = r;
      bool a = achadasAbertas[j];
      achadasAbertas[j] = achadasAbertas[j - 1];
      achadasAbertas[j - 1] = a;
    }
}

void redeTick(uint32_t agora) {
  if (!redeOcupada()) return;
  if (radioLigado()) {   // a troca pegou o radio: desiste sem brigar
    if (estado == REDE_INSTALANDO) atuProgresso()->cancelar = true;
    estado = REDE_PARADA;
    return;
  }
  uint32_t passou = agora - desde;
  if (estado == REDE_VERSAO || estado == REDE_INSTALANDO) {
    AtuRes r;
    bool acabou = atuTrabalhoAcabou(&r);
    // a checagem e um arquivinho: se em 90 s nao veio, desliga (sem Wi-Fi a
    // tarefa termina sozinha). A instalacao leva o tempo que levar.
    if (acabou || (estado == REDE_VERSAO && passou > 90000)) {
      desliga();
      estado = estado == REDE_VERSAO ? REDE_OK : REDE_PARADA;
    }
    return;
  }
  if (estado == REDE_PROCURANDO) {
    int16_t n = WiFi.scanComplete();
    if (n == WIFI_SCAN_RUNNING && passou < 15000) return;
    terminaVarredura(n > 0 ? n : 0);
    WiFi.scanDelete();
    desliga();
    estado = REDE_PARADA;
    return;
  }
  if (estado == REDE_CONECTANDO) {
    wl_status_t st = WiFi.status();
    if (st == WL_NO_SSID_AVAIL) viuSemRede = true;
    if (st == WL_CONNECTED && missaoInstala) {
      desde = agora;
      if (atuTrabalhoComeca(ATU_T_INSTALA)) {
        estado = REDE_INSTALANDO;
      } else {
        desliga();
        estado = REDE_PARADA;
      }
      return;
    }
    if (st == WL_CONNECTED) {
      udpAberto = udp.begin(2390) != 0;
      envios = 0;
      enviaNtp();
      estado = REDE_HORA;
      desde = agora;
      return;
    }
    if (st == WL_CONNECT_FAILED || passou > 15000) {
      desliga();
      estado = viuSemRede ? REDE_ERRO_REDE : REDE_ERRO_SENHA;
    }
    return;
  }
  // REDE_HORA
  if (udp.parsePacket() >= 48) {
    uint8_t p[48];
    udp.read(p, sizeof(p));
    uint32_t s = ((uint32_t)p[40] << 24) | ((uint32_t)p[41] << 16) |
                 ((uint32_t)p[42] << 8) | p[43];
    uint32_t utc = s - 2208988800UL;   // 1900 -> 1970
    if (udpAberto) {
      udp.stop();
      udpAberto = false;
    }
    if (utc >= UTC_MINIMA) {
      horaChegou(utc);
      desde = agora;
      if (perguntaVersao()) return;   // o Wi-Fi fica ligado mais um pouco
    } else {
      estado = REDE_ERRO_HORA;
    }
    desliga();
    return;
  }
  if (agora - ultimoEnvio > 2000) {
    if (envios >= 4) {
      desliga();
      estado = REDE_ERRO_HORA;
      return;
    }
    enviaNtp();
  }
}

// ---- leva 88: o Wi-Fi da casa para a sala online
static uint32_t staDesde = 0;
static bool staSemRede = false;

bool redeLigaSta() {
  if (!ssid[0]) return false;
  redeCancela();
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);
  WiFi.begin(ssid, senha[0] ? senha : nullptr);
  staDesde = millis();
  staSemRede = false;
  return true;
}

int8_t redeStaEstado() {
  wl_status_t st = WiFi.status();
  if (st == WL_CONNECTED) return 1;
  if (st == WL_NO_SSID_AVAIL) staSemRede = true;
  if (st == WL_CONNECT_FAILED) return -1;
  if (millis() - staDesde > 15000) return staSemRede ? -2 : -1;
  return 0;
}

void redeDesligaSta() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

void redeFantasma(uint32_t, RedeEstado) {}
void redeFantasmaEstado(RedeEstado) {}

#else
// ================================================================ PC
// A "rede fantasma": tres redes na volta, e o acerto da hora termina em
// ~1,5 s com o que o teste mandar (por padrao, a hora do PC).
#include <time.h>

static uint32_t fUtc = 0;
static RedeEstado fRes = REDE_OK;
static uint32_t fDesde = 0, fAgora = 0;
static bool fComecou = false;

// leva 88: no PC o Wi-Fi da sala "conecta" na hora (o resultado da rede
// fantasma vale aqui tambem: REDE_ERRO_SENHA/REDE_ERRO_REDE fazem falhar)
static bool fSta = false;
bool redeLigaSta() {
  if (!ssid[0]) return false;
  redeCancela();
  fSta = true;
  return true;
}
int8_t redeStaEstado() {
  if (!fSta) return 0;
  return fRes == REDE_ERRO_SENHA ? -1 : fRes == REDE_ERRO_REDE ? -2 : 1;
}
void redeDesligaSta() { fSta = false; }

void redeFantasma(uint32_t utc, RedeEstado r) {
  fUtc = utc;
  fRes = r;
}
// so a previa da tela de "baixando": no PC a instalacao termina na hora
void redeFantasmaEstado(RedeEstado e) { estado = e; }

void redeCancela() {
  if (estado == REDE_INSTALANDO) atuProgresso()->cancelar = true;
  if (redeOcupada()) estado = REDE_PARADA;
}

static bool conecta(bool instala) {
  if (!ssid[0] || redeOcupada() || radioLigado() || atuTrabalhando()) return false;
  missaoInstala = instala;
  estado = REDE_CONECTANDO;
  fComecou = false;
  return true;
}

bool redeSincroniza() { return conecta(false); }
bool redeInstala() { return conecta(true); }

void redeProcura() {
  if (redeOcupada() || radioLigado()) return;
  estado = REDE_PROCURANDO;
  fComecou = false;
}

void redeTick(uint32_t agora) {
  fAgora = agora;
  if (!redeOcupada()) return;
  if (!fComecou) {
    fComecou = true;
    fDesde = agora;
  }
  if (agora - fDesde < 1500) return;
  if (estado == REDE_PROCURANDO) {
    static const char *const NOMES[] = { "CasaDoAsh", "Pokecenter_5G", "Cafe livre", "Vizinho" };
    static const int8_t RSSI[] = { -48, -61, -72, -80 };
    nAchadas = 0;
    for (int i = 0; i < 4; i++) {
      strncpy(achadas[i], NOMES[i], 32);
      achadas[i][32] = 0;
      achadasRssi[i] = RSSI[i];
      achadasAbertas[i] = (i == 2);
      nAchadas++;
    }
    estado = REDE_PARADA;
    return;
  }
  if (estado == REDE_VERSAO || estado == REDE_INSTALANDO) {
    // o trabalho fantasma roda inteiro no atuTrabalhoComeca: aqui so colhe
    AtuRes r;
    atuTrabalhoAcabou(&r);
    estado = estado == REDE_VERSAO ? REDE_OK : REDE_PARADA;
    return;
  }
  if (fRes != REDE_OK) {
    estado = fRes;
    return;
  }
  if (missaoInstala) {
    estado = atuTrabalhoComeca(ATU_T_INSTALA) ? REDE_INSTALANDO : REDE_PARADA;
    return;
  }
  horaChegou(fUtc ? fUtc : (uint32_t)time(nullptr));
  perguntaVersao();
}
#endif
