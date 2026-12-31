// Atualizar pelo Wi-Fi sem ficar pela metade: ver atualiza.h.
#include "atualiza.h"

#include <Arduino.h>
#include <FS.h>
#include <Preferences.h>
#include <SD_MMC.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sha256.h"

#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
static void *grande(size_t n) {
  // as listas sao dezenas de KB: na PSRAM, que a RAM interna e do jogo
  void *p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p ? p : malloc(n);
}
#else
static void *grande(size_t n) { return malloc(n); }
#endif

static uint8_t gBuf[4096];

// ================================================================ puras

static void partesVersao(const char *s, long v[3]) {
  v[0] = v[1] = v[2] = 0;
  for (int i = 0; i < 3 && s && *s; i++) {
    char *fim;
    v[i] = strtol(s, &fim, 10);
    if (*fim != '.') break;
    s = fim + 1;
  }
}

int atuComparaVersao(const char *a, const char *b) {
  long x[3], y[3];
  partesVersao(a, x);
  partesVersao(b, y);
  for (int i = 0; i < 3; i++)
    if (x[i] != y[i]) return x[i] < y[i] ? -1 : 1;
  return 0;
}

static bool versaoOk(const char *v) {
  size_t n = strlen(v);
  if (n < 1 || n > 11 || v[0] < '0' || v[0] > '9') return false;
  for (size_t i = 0; i < n; i++)
    if (!((v[i] >= '0' && v[i] <= '9') || v[i] == '.')) return false;
  return true;
}

static bool letraNome(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
         c == '_' || c == '.' || c == '-';
}

static bool nomeOk(const char *s, size_t cap) {
  size_t n = strlen(s);
  if (n < 1 || n >= cap || strstr(s, "..")) return false;
  for (size_t i = 0; i < n; i++)
    if (!letraNome(s[i])) return false;
  return true;
}

// So as pastas de recursos do cartao: o save (/save, /boxes, /troca) e o
// proprio /upd nunca podem ser tocados por uma lista vinda de fora.
static const char *const PASTAS_OK[] = { "mons", "por", "snd", "av", "fx", "anim", "map", "bg" };

bool atuCaminhoOk(const char *p) {
  size_t n = strlen(p);
  if (n < 4 || n >= 64 || p[0] != '/' || p[n - 1] == '/') return false;
  if (strstr(p, "..") || strstr(p, "//")) return false;
  for (size_t i = 1; i < n; i++)
    if (!letraNome(p[i]) && p[i] != '/') return false;
  const char *barra = strchr(p + 1, '/');
  if (!barra) return false;   // arquivo solto na raiz: nao e nosso
  size_t k = (size_t)(barra - (p + 1));
  for (const char *ok : PASTAS_OK)
    if (strlen(ok) == k && strncmp(p + 1, ok, k) == 0) return true;
  return false;
}

static int hexv(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

static bool leSha(const char *s, uint8_t out[32]) {
  if (strlen(s) != 64) return false;
  for (int i = 0; i < 32; i++) {
    int a = hexv(s[i * 2]), b = hexv(s[i * 2 + 1]);
    if (a < 0 || b < 0) return false;
    out[i] = (uint8_t)(a * 16 + b);
  }
  return true;
}

static bool leU32(const char *s, uint32_t *v) {
  if (!*s || strlen(s) > 10) return false;
  uint64_t x = 0;
  for (; *s; s++) {
    if (*s < '0' || *s > '9') return false;
    x = x * 10 + (uint64_t)(*s - '0');
  }
  if (x > 0xFFFFFFFFULL) return false;
  *v = (uint32_t)x;
  return true;
}

// Percorre as linhas de um texto, partindo cada uma em ate 6 palavras.
// Devolve false se uma linha passa de 255 caracteres (lista estragada).
struct Linhas {
  const char *t;
  size_t n, i = 0;
  char linha[256];
  char *pal[6];
  int np = 0;
  Linhas(const char *txt, size_t len) : t(txt), n(len) {}
  // 1 = linha, 0 = acabou, -1 = linha comprida demais
  int proxima() {
    while (i < n) {
      size_t k = 0;
      while (i < n && t[i] != '\n') {
        if (k >= sizeof(linha) - 1) return -1;
        linha[k++] = t[i++];
      }
      if (i < n) i++;   // o \n
      while (k && (linha[k - 1] == '\r' || linha[k - 1] == ' ')) k--;
      linha[k] = 0;
      np = 0;
      char *c = linha;
      while (*c && np < 6) {
        while (*c == ' ') *c++ = 0;
        if (!*c) break;
        pal[np++] = c;
        while (*c && *c != ' ') c++;
      }
      if (np) return 1;
    }
    return 0;
  }
};

bool atuLeLista(const char *txt, size_t n, AtuLista *m) {
  memset(m, 0, sizeof(*m));
  Linhas L(txt, n);
  bool cab = false, fim = false, fw = false;
  int r;
  while ((r = L.proxima()) == 1) {
    if (fim) return false;   // nada depois do fim
    const char *k = L.pal[0];
    if (!cab) {
      if (L.np != 2 || strcmp(k, "TPOTA") != 0 || strcmp(L.pal[1], "1") != 0) return false;
      cab = true;
    } else if (strcmp(k, "versao") == 0 && L.np == 2) {
      if (!versaoOk(L.pal[1])) return false;
      strcpy(m->versao, L.pal[1]);
    } else if (strcmp(k, "tag") == 0 && L.np == 2) {
      if (!nomeOk(L.pal[1], sizeof(m->tag))) return false;
      strcpy(m->tag, L.pal[1]);
    } else if (strcmp(k, "fw") == 0 && L.np == 4) {
      if (fw || !nomeOk(L.pal[1], sizeof(m->fwAsset)) || !leU32(L.pal[2], &m->fwTam) ||
          !m->fwTam || m->fwTam > ATU_FW_MAX || !leSha(L.pal[3], m->fwSha))
        return false;
      strcpy(m->fwAsset, L.pal[1]);
      fw = true;
    } else if ((strcmp(k, "sd") == 0 && L.np == 5) || (strcmp(k, "del") == 0 && L.np == 2)) {
      if (m->n >= ATU_SD_MAX) return false;
      AtuArquivo &a = m->arq[m->n];
      const char *cam = k[0] == 's' ? L.pal[2] : L.pal[1];
      if (!atuCaminhoOk(cam)) return false;
      for (int j = 0; j < m->n; j++)
        if (strcmp(m->arq[j].caminho, cam) == 0) return false;   // o mesmo arquivo duas vezes
      strcpy(a.caminho, cam);
      if (k[0] == 's') {
        if (!nomeOk(L.pal[1], sizeof(a.asset)) || !leU32(L.pal[3], &a.tam) || !a.tam ||
            a.tam > ATU_GRANDE || !leSha(L.pal[4], a.sha))
          return false;
        strcpy(a.asset, L.pal[1]);
      }
      m->n++;
    } else if (strcmp(k, "fim") == 0 && L.np == 1) {
      fim = true;
    } else if (!strcmp(k, "versao") || !strcmp(k, "tag") || !strcmp(k, "fw") ||
               !strcmp(k, "sd") || !strcmp(k, "del") || !strcmp(k, "fim")) {
      return false;   // palavra conhecida com o numero errado de campos
    }
    // palavra desconhecida: de uma versao futura da lista, ignora
  }
  return r == 0 && cab && fim && fw && m->versao[0] && m->tag[0];
}

// ================================================================ cartao

static void nomeUpd(int i, char *o) { snprintf(o, 24, "/upd/%03d.bin", i); }
static void nomeTmp(int i, char *o) { snprintf(o, 24, "/upd/%03d.tmp", i); }
static void nomeVelho(int i, char *o) { snprintf(o, 28, "/upd/velho/%03d.bin", i); }
static void nomeNovo(int i, char *o) { snprintf(o, 28, "/upd/velho/%03d.nov", i); }

#define UPD_PENDENTE "/upd/pendente.txt"
#define UPD_PENDENTE_TMP "/upd/pendente.tmp"
#define UPD_APLICADA "/upd/aplicada.txt"

static bool existe(const char *p) { return SD_MMC.exists(p); }

static void criaPais(const char *p) {
  char d[64];
  for (const char *b = strchr(p + 1, '/'); b; b = strchr(b + 1, '/')) {
    size_t k = (size_t)(b - p);
    if (k >= sizeof(d)) return;
    memcpy(d, p, k);
    d[k] = 0;
    if (!existe(d)) SD_MMC.mkdir(d);
  }
}

static void trocaPor(const char *de, const char *para) {
  if (existe(para)) SD_MMC.remove(para);
  SD_MMC.rename(de, para);
}

static bool arquivoBate(const char *p, uint32_t tam, const uint8_t sha[32]) {
  if (!existe(p)) return false;
  File f = SD_MMC.open(p, FILE_READ);
  if (!f) return false;
  if (f.isDirectory() || f.size() != tam) {
    f.close();
    return false;
  }
  Sha256 s;
  s.inicia();
  size_t k;
  while ((k = f.read(gBuf, sizeof(gBuf))) > 0) s.soma(gBuf, k);
  f.close();
  uint8_t d[32];
  s.fim(d);
  return memcmp(d, sha, 32) == 0;
}

// Le um arquivo pequeno do cartao inteiro (as listas do /upd).
static bool leArquivo(const char *p, char *buf, size_t cap, size_t *n) {
  if (!existe(p)) return false;
  File f = SD_MMC.open(p, FILE_READ);
  if (!f) return false;
  size_t sz = f.size();
  if (sz >= cap) {
    f.close();
    return false;
  }
  size_t k = f.read((uint8_t *)buf, sz);
  f.close();
  buf[k] = 0;
  *n = k;
  return k == sz;
}

// Apaga /upd inteiro (os velhos, os baixados, as listas).
static void limpaPasta(const char *dir) {
  for (int volta = 0; volta < 1200; volta++) {
    File d = SD_MMC.open(dir, FILE_READ);
    if (!d) return;
    char nome[80] = "";
    bool sub = false;
    for (File f = d.openNextFile(); f; f = d.openNextFile()) {
      const char *b = strrchr(f.name(), '/');
      snprintf(nome, sizeof(nome), "%s/%s", dir, b ? b + 1 : f.name());
      sub = f.isDirectory();
      f.close();
      break;
    }
    d.close();
    if (!nome[0]) break;
    if (sub) {
      limpaPasta(nome);
    } else if (!SD_MMC.remove(nome)) {
      break;   // nao deu para apagar: nao fica rodando em circulo
    }
  }
  SD_MMC.rmdir(dir);
}

static void limpaUpd() {
  if (existe("/upd/velho")) limpaPasta("/upd/velho");
  if (existe("/upd")) limpaPasta("/upd");
}

// ================================================================ rede

static char *gTxt = nullptr;   // o ota.txt / as listas do /upd (ATU_LISTA_MAX)
static AtuLista *gLista = nullptr;

static bool memoria() {
  if (!gTxt) gTxt = (char *)grande(ATU_LISTA_MAX);
  if (!gLista) gLista = (AtuLista *)grande(sizeof(AtuLista));
  return gTxt && gLista;
}

static bool baixaTexto(AtuFonte &net, const char *url, char *buf, size_t cap, size_t *n) {
  int32_t tam;
  if (!net.abre(url, &tam)) return false;
  if (tam >= (int32_t)cap) {
    net.fecha();
    return false;
  }
  size_t k = 0;
  for (;;) {
    if (k >= cap - 1) {   // maior que cabe: lista estragada (ou nao e a lista)
      net.fecha();
      return false;
    }
    int r = net.le((uint8_t *)buf + k, (int)(cap - 1 - k));
    if (r == 0) break;
    if (r < 0) {
      net.fecha();
      return false;
    }
    k += (size_t)r;
  }
  net.fecha();
  if (tam >= 0 && (int32_t)k != tam) return false;
  buf[k] = 0;
  *n = k;
  return true;
}

// So para testar na placa sem publicar release: `ATUALIZA SERVIDOR <url>`
// (na RAM, some ao reiniciar). Com ele, a lista e <url>ota.txt e cada
// arquivo e <url><nome>, sem a tag.
static char gServidor[96] = "";
void atuDefineServidor(const char *url) {
  snprintf(gServidor, sizeof(gServidor), "%s", url ? url : "");
}
const char *atuServidor() { return gServidor; }

AtuRes atuChecaVersao(AtuFonte &net, const char *atual, AtuLista *m) {
  if (!memoria()) return ATU_ERRO_LISTA;
  size_t n;
  char lista[128];
  if (gServidor[0]) snprintf(lista, sizeof(lista), "%sota.txt", gServidor);
  else snprintf(lista, sizeof(lista), "%s", ATU_URL_LISTA);
  if (!baixaTexto(net, lista, gTxt, ATU_LISTA_MAX, &n)) return ATU_ERRO_REDE;
  if (!atuLeLista(gTxt, n, m)) return ATU_ERRO_LISTA;
  return atuComparaVersao(m->versao, atual) > 0 ? ATU_OK : ATU_EM_DIA;
}

static void urlDe(const AtuLista *m, const char *asset, char *url, size_t cap) {
  if (gServidor[0]) snprintf(url, cap, "%s%s", gServidor, asset);
  else snprintf(url, cap, "%s%s/%s", ATU_URL_BASE, m->tag, asset);
}

// Baixa um arquivo do SD para /upd/NNN.tmp e, se bateu, renomeia para .bin.
static AtuRes baixaArquivo(AtuFonte &net, const char *url, int i, uint32_t tam,
                           const uint8_t sha[32], AtuProgresso *p) {
  char tmp[24], fin[24];
  nomeTmp(i, tmp);
  nomeUpd(i, fin);
  if (existe(tmp)) SD_MMC.remove(tmp);
  File f = SD_MMC.open(tmp, FILE_WRITE);
  if (!f) return ATU_ERRO_SD;
  int32_t t;
  if (!net.abre(url, &t)) {
    f.close();
    SD_MMC.remove(tmp);
    return ATU_ERRO_REDE;
  }
  AtuRes res = ATU_OK;
  if (t >= 0 && (uint32_t)t != tam) res = ATU_ERRO_ARQUIVO;
  Sha256 s;
  s.inicia();
  uint32_t got = 0;
  while (res == ATU_OK) {
    if (p->cancelar) {
      res = ATU_CANCELADA;
      break;
    }
    int r = net.le(gBuf, sizeof(gBuf));
    if (r == 0) break;
    if (r < 0) {
      res = ATU_ERRO_REDE;
      break;
    }
    got += (uint32_t)r;
    if (got > tam) {
      res = ATU_ERRO_ARQUIVO;
      break;
    }
    s.soma(gBuf, (size_t)r);
    if (f.write(gBuf, (size_t)r) != (size_t)r) {
      res = ATU_ERRO_ESPACO;
      break;
    }
    p->feitos += (uint32_t)r;
  }
  net.fecha();
  f.close();
  if (res == ATU_OK) {
    uint8_t d[32];
    s.fim(d);
    if (got != tam || memcmp(d, sha, 32) != 0) res = ATU_ERRO_ARQUIVO;
  }
  if (res != ATU_OK) {
    SD_MMC.remove(tmp);
    return res;
  }
  trocaPor(tmp, fin);
  return existe(fin) ? ATU_OK : ATU_ERRO_SD;
}

static AtuRes gravaFw(AtuFonte &net, AtuFw &fw, const char *url, uint32_t tam,
                      const uint8_t sha[32], AtuProgresso *p) {
  int32_t t;
  if (!net.abre(url, &t)) return ATU_ERRO_REDE;
  if (t >= 0 && (uint32_t)t != tam) {
    net.fecha();
    return ATU_ERRO_ARQUIVO;
  }
  if (!fw.comeca(tam)) {
    net.fecha();
    return ATU_ERRO_FW;
  }
  Sha256 s;
  s.inicia();
  uint32_t got = 0;
  AtuRes res = ATU_OK;
  for (;;) {
    if (p->cancelar) {
      res = ATU_CANCELADA;
      break;
    }
    int r = net.le(gBuf, sizeof(gBuf));
    if (r == 0) break;
    if (r < 0) {
      res = ATU_ERRO_REDE;
      break;
    }
    got += (uint32_t)r;
    if (got > tam) {
      res = ATU_ERRO_ARQUIVO;
      break;
    }
    s.soma(gBuf, (size_t)r);
    if (!fw.escreve(gBuf, (size_t)r)) {
      res = ATU_ERRO_FW;
      break;
    }
    p->feitos += (uint32_t)r;
  }
  net.fecha();
  if (res == ATU_OK) {
    uint8_t d[32];
    s.fim(d);
    if (got != tam || memcmp(d, sha, 32) != 0) res = ATU_ERRO_ARQUIVO;
  }
  if (res != ATU_OK) fw.aborta();
  return res;
}

// acao de cada arquivo da lista na instalacao
enum : uint8_t { AC_NADA = 0, AC_MOVE, AC_BAIXA, AC_APAGA };

static bool escrevePendente(const AtuLista *m, const uint8_t *acao) {
  if (existe(UPD_PENDENTE_TMP)) SD_MMC.remove(UPD_PENDENTE_TMP);
  File f = SD_MMC.open(UPD_PENDENTE_TMP, FILE_WRITE);
  if (!f) return false;
  char l[96];
  size_t ok = 0, total = 0;
  auto poe = [&](const char *s) {
    size_t k = strlen(s);
    total += k;
    ok += f.write((const uint8_t *)s, k);
  };
  snprintf(l, sizeof(l), "TPUPD 1\nversao %s\n", m->versao);
  poe(l);
  for (int i = 0; i < m->n; i++) {
    if (acao[i] == AC_NADA) continue;
    snprintf(l, sizeof(l), "%s %d %s\n", acao[i] == AC_APAGA ? "del" : "mv", i, m->arq[i].caminho);
    poe(l);
  }
  poe("fim\n");
  f.close();
  if (ok != total) {
    SD_MMC.remove(UPD_PENDENTE_TMP);
    return false;
  }
  trocaPor(UPD_PENDENTE_TMP, UPD_PENDENTE);
  return existe(UPD_PENDENTE);
}

AtuRes atuInstala(AtuFonte &net, AtuFw &fw, const char *atual, AtuProgresso *p, bool temSd) {
  p->etapa = ATU_E_LISTA;
  p->arq = p->narq = 0;
  p->feitos = p->total = 0;
  if (!memoria()) return ATU_ERRO_LISTA;
  AtuLista *m = gLista;
  AtuRes r = atuChecaVersao(net, atual, m);
  if (r != ATU_OK) return r;

  p->etapa = ATU_E_CONFERE;
  static uint8_t acao[ATU_SD_MAX];
  uint64_t baixar = 0;
  int nb = 0;
  bool precisaSd = false;
  for (int i = 0; i < m->n; i++) {
    const AtuArquivo &a = m->arq[i];
    acao[i] = AC_NADA;
    if (!a.asset[0]) {   // del
      if (temSd && existe(a.caminho)) acao[i] = AC_APAGA;
      continue;
    }
    precisaSd = true;
    if (!temSd) continue;
    char u[24];
    nomeUpd(i, u);
    if (arquivoBate(a.caminho, a.tam, a.sha)) continue;   // ja esta igual
    if (arquivoBate(u, a.tam, a.sha)) {                     // baixado numa tentativa anterior
      acao[i] = AC_MOVE;
      continue;
    }
    acao[i] = AC_BAIXA;
    baixar += a.tam;
    nb++;
  }
  if (precisaSd && !temSd) return ATU_ERRO_SD;
  if (baixar > ATU_GRANDE) return ATU_GRANDE_DEMAIS;
  if (baixar) {
    uint64_t tot = SD_MMC.totalBytes(), usado = SD_MMC.usedBytes();
    uint64_t livre = tot > usado ? tot - usado : 0;
    if (livre < baixar + baixar / 16 + 1024ULL * 1024ULL) return ATU_ERRO_ESPACO;
  }
  if (nb > 0 && !existe("/upd")) SD_MMC.mkdir("/upd");   // so se ha o que baixar

  p->narq = (uint16_t)(nb + 1);
  p->total = (uint32_t)baixar + m->fwTam;
  p->etapa = ATU_E_SD;
  char url[200];
  for (int i = 0; i < m->n; i++) {
    if (acao[i] != AC_BAIXA) continue;
    p->arq++;
    urlDe(m, m->arq[i].asset, url, sizeof(url));
    r = baixaArquivo(net, url, i, m->arq[i].tam, m->arq[i].sha, p);
    if (r != ATU_OK) return r;
    acao[i] = AC_MOVE;
  }

  p->etapa = ATU_E_FW;
  p->arq++;
  urlDe(m, m->fwAsset, url, sizeof(url));
  r = gravaFw(net, fw, url, m->fwTam, m->fwSha, p);
  if (r != ATU_OK) return r;

  // Tudo chegou. A lista do que mover vai para o cartao ANTES de trocar o
  // arranque: se a luz cair entre as duas coisas, a versao velha acha uma
  // lista que nao e dela e a descarta (atuAoLigar).
  p->etapa = ATU_E_FIM;
  bool temAcao = false;
  for (int i = 0; i < m->n; i++)
    if (acao[i] != AC_NADA) temAcao = true;
  if (temAcao) {
    if (!escrevePendente(m, acao)) {
      fw.aborta();
      return ATU_ERRO_SD;
    }
  } else if (temSd && existe(UPD_PENDENTE)) {
    SD_MMC.remove(UPD_PENDENTE);
  }
  if (!fw.termina()) {
    if (temSd && existe(UPD_PENDENTE)) SD_MMC.remove(UPD_PENDENTE);
    return ATU_ERRO_FW;
  }
  return ATU_OK;
}

// ================================================================ arranque

struct AtuMov {
  uint8_t apaga;
  uint16_t idx;
  char caminho[64];
};
static AtuMov *gMov = nullptr;

// Le /upd/pendente.txt ou aplicada.txt: versao + os movimentos.
static bool leMovs(const char *arq, char *versao, int *nm) {
  if (!memoria()) return false;
  if (!gMov) gMov = (AtuMov *)grande(sizeof(AtuMov) * ATU_SD_MAX);
  if (!gMov) return false;
  size_t n;
  if (!leArquivo(arq, gTxt, ATU_LISTA_MAX, &n)) return false;
  Linhas L(gTxt, n);
  bool cab = false, fim = false;
  versao[0] = 0;
  *nm = 0;
  int r;
  while ((r = L.proxima()) == 1) {
    if (fim) return false;
    const char *k = L.pal[0];
    if (!cab) {
      if (L.np != 2 || strcmp(k, "TPUPD") != 0 || strcmp(L.pal[1], "1") != 0) return false;
      cab = true;
    } else if (strcmp(k, "versao") == 0 && L.np == 2 && versaoOk(L.pal[1])) {
      strcpy(versao, L.pal[1]);
    } else if ((strcmp(k, "mv") == 0 || strcmp(k, "del") == 0) && L.np == 3) {
      uint32_t i;
      if (*nm >= ATU_SD_MAX || !leU32(L.pal[1], &i) || i >= ATU_SD_MAX || !atuCaminhoOk(L.pal[2]))
        return false;
      AtuMov &mv = gMov[(*nm)++];
      mv.apaga = k[0] == 'd';
      mv.idx = (uint16_t)i;
      strcpy(mv.caminho, L.pal[2]);
    } else if (strcmp(k, "fim") == 0 && L.np == 1) {
      fim = true;
    } else {
      return false;
    }
  }
  return r == 0 && cab && fim && versao[0];
}

// So os testes: "a luz cai" depois de N passos da arrumacao (-1 = nunca).
static int gCorte = -1;
void atuFantasmaCorte(int passos) { gCorte = passos; }

// Poe os arquivos novos no lugar. Pode ser interrompida em qualquer ponto
// e rodada de novo: cada passo olha o que ja foi feito.
static bool aplica(int nm) {
  if (!existe("/upd/velho")) SD_MMC.mkdir("/upd/velho");
  for (int k = 0; k < nm; k++) {
    if (k == gCorte) return false;
    const AtuMov &e = gMov[k];
    char src[24], velho[28], novo[28];
    nomeUpd(e.idx, src);
    nomeVelho(e.idx, velho);
    nomeNovo(e.idx, novo);
    if (e.apaga) {
      if (existe(e.caminho)) {
        if (!existe(velho)) SD_MMC.rename(e.caminho, velho);
        else SD_MMC.remove(e.caminho);
      }
      continue;
    }
    if (!existe(src)) continue;   // ja foi movido
    if (existe(e.caminho)) {
      if (!existe(velho)) SD_MMC.rename(e.caminho, velho);
      else SD_MMC.remove(e.caminho);
    } else if (!existe(velho) && !existe(novo)) {
      // nao havia arquivo: a marca diz ao desfazer que e so apagar
      File f = SD_MMC.open(novo, FILE_WRITE);
      if (f) f.close();
    }
    criaPais(e.caminho);
    SD_MMC.rename(src, e.caminho);
  }
  return true;
}

// O contrario: a versao nova nao pegou e o bootloader voltou para esta.
// Tambem pode ser interrompida e repetida.
static bool desfaz(int nm) {
  bool algo = false;
  for (int k = nm - 1; k >= 0; k--) {
    const AtuMov &e = gMov[k];
    char velho[28], novo[28];
    nomeVelho(e.idx, velho);
    nomeNovo(e.idx, novo);
    if (existe(velho)) {
      if (existe(e.caminho)) SD_MMC.remove(e.caminho);
      criaPais(e.caminho);
      SD_MMC.rename(velho, e.caminho);
      algo = true;
    } else if (existe(novo)) {
      if (existe(e.caminho)) SD_MMC.remove(e.caminho);
      SD_MMC.remove(novo);
      algo = true;
    }
  }
  return algo;
}

int atuAoLigar(const char *atual) {
  int feito = 0;
  char v[12];
  int nm;
  if (existe(UPD_PENDENTE)) {
    if (!leMovs(UPD_PENDENTE, v, &nm)) {
      SD_MMC.remove(UPD_PENDENTE);   // estragada: ninguem a gravou inteira
      feito = 3;
    } else {
      int c = atuComparaVersao(v, atual);
      if (c == 0) {
        if (!aplica(nm)) return 1;   // (so nos testes: a luz caiu aqui)
        trocaPor(UPD_PENDENTE, UPD_APLICADA);
        feito = 1;
      } else if (c > 0) {
        // De uma versao que nao chegou a pegar (a luz caiu antes da troca,
        // ou ela reiniciou no meio da arrumacao): o que foi movido volta.
        feito = desfaz(nm) ? 2 : 3;
        SD_MMC.remove(UPD_PENDENTE);
      } else {
        limpaUpd();   // gravaram uma versao mais nova pelo cabo
        feito = 3;
      }
    }
  }
  if (existe(UPD_APLICADA)) {
    if (!leMovs(UPD_APLICADA, v, &nm)) {
      limpaUpd();
      return 3;
    }
    int c = atuComparaVersao(v, atual);
    if (c > 0) {
      desfaz(nm);
      limpaUpd();
      feito = 2;
    } else if (c < 0) {
      limpaUpd();
      feito = 3;
    }
    // c == 0: a versao nova esta rodando; atuConfirma limpa depois
  }
  return feito;
}

void atuConfirma(const char *atual) {
  char v[12];
  int nm;
  if (!existe(UPD_APLICADA)) return;
  if (leMovs(UPD_APLICADA, v, &nm) && atuComparaVersao(v, atual) != 0) return;
  limpaUpd();
}

// ================================================================ o jogo

static const char *gAtual = "0";
static bool gTemSd = false;
static char gNova[12] = "";
static uint32_t gBytesNova = 0;
static bool gConfirmado = false;

static volatile bool gRodando = false, gAcabou = false;
static volatile AtuRes gRes = ATU_OK;
static AtuTrabalho gTipo = ATU_T_CHECA;
static AtuProgresso gProg;
static AtuRes gUltimo = ATU_OK;
static bool gTemUltimo = false;
static bool gInstalada = false;

const char *atuVersaoAtual() { return gAtual; }
bool atuDisponivel() { return gNova[0] && atuComparaVersao(gNova, gAtual) > 0; }
const char *atuVersaoNova() { return gNova; }
uint32_t atuBytesNova() { return gBytesNova; }
bool atuTrabalhando() { return gRodando; }
AtuTrabalho atuTrabalhoTipo() { return gTipo; }
AtuProgresso *atuProgresso() { return &gProg; }
AtuRes atuUltimoResultado() { return gTemUltimo ? gUltimo : ATU_OK; }
void atuZeraResultado() { gTemUltimo = false; }
bool atuInstalada() { return gInstalada; }

static void guardaNova(const char *v, uint32_t bytes) {
  strncpy(gNova, v, sizeof(gNova) - 1);
  gNova[sizeof(gNova) - 1] = 0;
  gBytesNova = bytes;
  Preferences p;
  p.begin("atu", false);
  if (v[0]) {
    p.putString("nova", gNova);
    p.putUInt("bytes", bytes);
  } else {
    p.remove("nova");
    p.remove("bytes");
  }
  p.end();
}

static void registraChecagem(AtuRes r) {
  if (r == ATU_OK) {
    uint64_t b = gLista->fwTam;
    for (int i = 0; i < gLista->n; i++) b += gLista->arq[i].tam;
    guardaNova(gLista->versao, b > 0xFFFFFFFFULL ? 0xFFFFFFFFUL : (uint32_t)b);
  } else if (r == ATU_EM_DIA) {
    if (gNova[0]) guardaNova("", 0);
    // sobras de uma tentativa que nao vingou, sem nada pendente
    if (gTemSd && !existe(UPD_PENDENTE) && !existe(UPD_APLICADA) && existe("/upd")) limpaUpd();
  }
}

static void registraInstalacao(AtuRes r) {
  gUltimo = r;
  gTemUltimo = true;
  if (r == ATU_OK) gInstalada = true;
  if (r == ATU_EM_DIA && gNova[0]) guardaNova("", 0);
}

bool atuTrabalhoAcabou(AtuRes *r) {
  if (!gAcabou) return false;
  gAcabou = false;
  if (r) *r = gRes;
  return true;
}

#ifdef ESP_PLATFORM
// ================================================================ placa
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <mbedtls/platform.h>

// Os certificados raiz que o nucleo ja traz (o pacote "full" do IDF):
// conferimos de verdade o github.com, sem guardar certificado nosso que
// venceria um dia.
extern const uint8_t crtIni[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t crtFim[] asm("_binary_x509_crt_bundle_end");

class FonteHttps : public AtuFonte {
  NetworkClientSecure cli;
  NetworkClient plano;   // so o servidor de teste (ATUALIZA SERVIDOR http://...)
  HTTPClient http;
  NetworkClient *st = nullptr;
  int32_t resta = -1;
  bool aberto = false;

 public:
  FonteHttps() { cli.setCACertBundle(crtIni, (size_t)(crtFim - crtIni)); }
  bool abre(const char *url, int32_t *tam) override {
    fecha();
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.setTimeout(15000);
    http.setConnectTimeout(15000);
    http.setUserAgent("TamaPoke");
    // Sem isto o http.end() deixa o socket (e a sessao TLS, ~40 KB) aberto
    // "para reusar". Visto na placa em 2026-12-06: cada checagem prendia um
    // e, depois da primeira, toda conexao falhava com HTTP -1.
    http.setReuse(false);
    bool seguro = strncmp(url, "https://", 8) == 0;
    if (!http.begin(seguro ? (NetworkClient &)cli : plano, url)) return false;
    int c = http.GET();
    if (c != 200) {
      char tls[96] = "";
      if (seguro) cli.lastError(tls, sizeof(tls));
      Serial.printf("[atu] %s -> HTTP %d (%s) tls=[%s] wifi=%d ip=%s heap=%u maior=%u\n", url, c,
                    HTTPClient::errorToString(c).c_str(), tls, (int)WiFi.status(),
                    WiFi.localIP().toString().c_str(), (unsigned)ESP.getFreeHeap(),
                    (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL));
      http.end();
      cli.stop();
      plano.stop();
      return false;
    }
    aberto = true;
    resta = http.getSize();
    *tam = resta;
    st = http.getStreamPtr();
    return st != nullptr;
  }
  int le(uint8_t *b, int n) override {
    if (!aberto || !st) return -1;
    if (resta == 0) return 0;
    uint32_t t0 = millis();
    for (;;) {
      int a = st->available();
      if (a > 0) {
        if (a > n) a = n;
        if (resta > 0 && a > resta) a = resta;
        int k = st->read(b, (size_t)a);
        if (k <= 0) return -1;
        if (resta > 0) resta -= k;
        return k;
      }
      if (!st->connected()) return resta < 0 ? 0 : -1;   // sem tamanho: fechou = acabou
      if (millis() - t0 > 15000) return -1;
      if (gProg.cancelar) return -1;
      delay(5);
    }
  }
  void fecha() override {
    if (aberto) http.end();
    cli.stop();     // garante: socket fechado e TLS solto, mesmo se o
    plano.stop();   // HTTPClient tiver achado que devia guardar
    aberto = false;
    st = nullptr;
  }
  ~FonteHttps() { fecha(); }
};

static void hexSha(const uint8_t *d, char *o) { sha256Hex(d, o); }

class FwUpdate : public AtuFw {
 public:
  bool comeca(uint32_t tam) override { return Update.begin(tam, U_FLASH); }
  bool escreve(const uint8_t *d, size_t n) override {
    return Update.write((uint8_t *)d, n) == n;
  }
  bool termina() override {
    // Quem esta rodando agora vira "o outro" depois da troca. Guarda a
    // impressao dele: se um dia ela mudar, foi gravacao pelo cabo
    // (atuChecaCabo).
    const esp_partition_t *rod = esp_ota_get_running_partition();
    esp_app_desc_t d;
    bool temDesc = rod && esp_ota_get_partition_description(rod, &d) == ESP_OK;
    if (!Update.end(false)) {
      Serial.printf("[atu] Update.end: %s\n", Update.errorString());
      return false;
    }
    if (temDesc) {
      char h[65];
      hexSha(d.app_elf_sha256, h);
      Preferences p;
      p.begin("atu", false);
      p.putString("oLbl", rod->label);
      p.putString("oSha", h);
      p.remove("oApag");   // o espaco de antes esta inteiro de novo (e o de voltar)
      p.end();
    }
    return true;
  }
  void aborta() override { Update.abort(); }
};

// A atualizacao vem pelo Wi-Fi para o espaco de app que nao esta rodando,
// e o arranque passa a ser dele. Quem depois grava pelo cabo escreve em
// 0x10000 (app0) -- que pode ser justamente o espaco que NAO esta mais
// arrancando. Sem isto, a gravacao "funcionaria" e a placa continuaria na
// versao de antes. A impressao do outro espaco mudou desde a ultima
// atualizacao = alguem gravou ali: passa a arrancar dele.
static void atuChecaCabo() {
  Preferences p;
  if (!p.begin("atu", true)) return;
  char lbl[17] = "", sha[65] = "";
  if (p.isKey("oLbl")) p.getString("oLbl", lbl, sizeof(lbl));
  if (p.isKey("oSha")) p.getString("oSha", sha, sizeof(sha));
  bool apagado = p.getBool("oApag", false);
  p.end();
  if (!lbl[0]) return;
  const esp_partition_t *outro = esp_ota_get_next_update_partition(nullptr);
  if (!outro || strcmp(outro->label, lbl) != 0) return;
  esp_app_desc_t d;
  if (esp_ota_get_partition_description(outro, &d) != ESP_OK) return;   // vazio/apagado
  char h[65];
  hexSha(d.app_elf_sha256, h);
  // apagado = qualquer app ali veio pelo cabo; senao, so se a impressao mudou
  if (!apagado && strcmp(h, sha) == 0) return;
  p.begin("atu", false);
  p.remove("oLbl");
  p.remove("oSha");
  p.remove("oApag");
  p.end();
  if (esp_ota_set_boot_partition(outro) == ESP_OK) {
    Serial.printf("[atu] gravaram pelo cabo em %s: arrancando dele\n", outro->label);
    Serial.flush();
    delay(100);
    esp_restart();
  }
}

// O nucleo daria a versao por boa logo no arranque, e a volta automatica
// nunca aconteceria. Quem decide e atuTick, depois de uns segundos rodando.
extern "C" bool verifyRollbackLater() { return true; }

static void tarefa(void *) {
  AtuRes r;
  {
    // Num bloco proprio: o vTaskDelete la embaixo nao volta, entao sem este
    // bloco os destrutores (socket, sessao TLS, HTTPClient) nunca rodavam.
    FonteHttps net;
    if (gTipo == ATU_T_CHECA) {
      r = atuChecaVersao(net, gAtual, gLista);
      registraChecagem(r);
    } else {
      FwUpdate fw;
      r = atuInstala(net, fw, gAtual, &gProg, gTemSd);
      registraInstalacao(r);
    }
  }
  Serial.printf("[atu] %s: resultado %d\n", gTipo == ATU_T_CHECA ? "checagem" : "instalacao", (int)r);
  gRes = r;
  gRodando = false;
  gAcabou = true;
  vTaskDelete(nullptr);
}

bool atuTrabalhoComeca(AtuTrabalho t) {
  if (gRodando || !memoria()) return false;
  gTipo = t;
  memset((void *)&gProg, 0, sizeof(gProg));
  gAcabou = false;
  gRodando = true;
  // pilha folgada: o TLS sozinho come uns 8 KB
  if (xTaskCreatePinnedToCore(tarefa, "atu", 16384, nullptr, 1, nullptr, 0) != pdPASS) {
    gRodando = false;
    return false;
  }
  return true;
}

void atuFantasma(const char *) {}
uint32_t atuFantasmaFwBytes() { return 0; }
bool atuFantasmaFwTrocou() { return false; }
void atuFantasmaFalha(int, uint32_t) {}

// Com a versao nova dada por boa, o espaco de antes nao serve mais para
// voltar. Apaga o comeco dele: dai em diante, QUALQUER app que aparecer la
// foi gravado pelo cabo -- mesmo a mesmissima versao de antes (visto na
// placa em 2026-12-06: regravar a 1.53 igual nao mudava a impressao, e a
// placa seguia na 1.54).
static void apagaOutro(const esp_partition_t *rod) {
  Preferences p;
  if (!p.begin("atu", true)) return;
  char lbl[17] = "";
  if (p.isKey("oLbl")) p.getString("oLbl", lbl, sizeof(lbl));
  bool feito = p.getBool("oApag", false);
  p.end();
  if (!lbl[0] || feito || strcmp(rod->label, lbl) == 0) return;   // nada / ja / voltou para a de antes
  const esp_partition_t *outro = esp_ota_get_next_update_partition(nullptr);
  if (!outro || strcmp(outro->label, lbl) != 0) return;
  if (esp_partition_erase_range(outro, 0, 0x1000) != ESP_OK) return;
  p.begin("atu", false);
  p.putBool("oApag", true);
  p.end();
  Serial.printf("[atu] %s apagado: gravar pelo cabo passa a valer\n", outro->label);
}

static void marcaBoa() {
  const esp_partition_t *rod = esp_ota_get_running_partition();
  esp_ota_img_states_t st;
  if (!rod || esp_ota_get_state_partition(rod, &st) != ESP_OK) return;
  if (st == ESP_OTA_IMG_PENDING_VERIFY) {
    if (esp_ota_mark_app_valid_cancel_rollback() != ESP_OK) return;
    Serial.printf("[atu] versao %s dada por boa\n", gAtual);
    st = ESP_OTA_IMG_VALID;
  }
  if (st == ESP_OTA_IMG_VALID) apagaOutro(rod);
}

// O nucleo vem com CONFIG_MBEDTLS_INTERNAL_MEM_ALLOC: cada sessao TLS (uns
// 40 KB) sai da RAM interna. Visto na placa nova em 2026-12-30: a checagem
// do arranque levava o minimo do heap a 1,6 KB. A PSRAM tem megas sobrando;
// a interna fica so de reserva. (O IDF aceita o TLS na PSRAM no S3: e a
// opcao CONFIG_MBEDTLS_EXTERNAL_MEM_ALLOC, so que escolhida em tempo de
// execucao.)
static void *tlsCalloc(size_t n, size_t tam) {
  void *p = heap_caps_calloc(n, tam, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p ? p : heap_caps_calloc(n, tam, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
}
static void tlsFree(void *p) { heap_caps_free(p); }
static void tlsNaPsram() {
  if (heap_caps_get_total_size(MALLOC_CAP_SPIRAM) == 0) return;   // placa sem PSRAM
  mbedtls_platform_set_calloc_free(tlsCalloc, tlsFree);
}

#else
// ================================================================ PC
// A release e uma pasta: o nome do arquivo e o fim da URL.
#include <string>

static std::string gPasta;
static int gFalhaArq = 0;          // 0 = nao falha; N = o N-esimo abre (1 = ota.txt)
static uint32_t gFalhaDepois = 0;
static uint32_t gFwBytes = 0;
static bool gFwTrocou = false;

void atuFantasma(const char *pasta) { gPasta = pasta ? pasta : ""; }
uint32_t atuFantasmaFwBytes() { return gFwBytes; }
bool atuFantasmaFwTrocou() { return gFwTrocou; }
void atuFantasmaFalha(int arq, uint32_t depois) {
  gFalhaArq = arq;
  gFalhaDepois = depois;
}

class FonteFantasma : public AtuFonte {
  FILE *f = nullptr;
  int abertos = 0;
  uint32_t lidos = 0;
  bool falha = false;

 public:
  bool abre(const char *url, int32_t *tam) override {
    fecha();
    abertos++;
    const char *b = strrchr(url, '/');
    if (gPasta.empty() || !b) return false;
    f = fopen((gPasta + "/" + (b + 1)).c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    *tam = (int32_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    lidos = 0;
    falha = (gFalhaArq == abertos);
    return true;
  }
  int le(uint8_t *b, int n) override {
    if (!f) return -1;
    if (falha && lidos >= gFalhaDepois) return -1;   // "o Wi-Fi caiu"
    if (falha && lidos + (uint32_t)n > gFalhaDepois) n = (int)(gFalhaDepois - lidos);
    int k = (int)fread(b, 1, (size_t)n, f);
    lidos += (uint32_t)k;
    return k;
  }
  void fecha() override {
    if (f) fclose(f);
    f = nullptr;
  }
  ~FonteFantasma() override { fecha(); }
};

class FwFantasma : public AtuFw {
  uint32_t tam = 0;

 public:
  bool comeca(uint32_t t) override {
    tam = t;
    gFwBytes = 0;
    gFwTrocou = false;
    return true;
  }
  bool escreve(const uint8_t *, size_t n) override {
    gFwBytes += (uint32_t)n;
    return gFwBytes <= tam;
  }
  bool termina() override {
    gFwTrocou = gFwBytes == tam;
    return gFwTrocou;
  }
  void aborta() override { gFwBytes = 0; }
};

bool atuTrabalhoComeca(AtuTrabalho t) {
  if (gRodando || !memoria()) return false;
  gTipo = t;
  memset((void *)&gProg, 0, sizeof(gProg));
  gFwBytes = 0;
  gFwTrocou = false;
  FonteFantasma net;
  AtuRes r;
  if (t == ATU_T_CHECA) {
    r = atuChecaVersao(net, gAtual, gLista);
    registraChecagem(r);
  } else {
    FwFantasma fw;
    r = atuInstala(net, fw, gAtual, &gProg, gTemSd);
    registraInstalacao(r);
  }
  gRes = r;
  gAcabou = true;
  return true;
}

static void atuChecaCabo() {
  // o simulador: TAMA_OTA=<pasta> faz de release (os testes chamam atuFantasma)
  const char *e = getenv("TAMA_OTA");
  if (gPasta.empty() && e && *e) gPasta = e;
}
static void marcaBoa() {}
#endif

void atuInicia(const char *versaoAtual, bool temSd) {
  gAtual = versaoAtual;
  gTemSd = temSd;
  gConfirmado = false;
  gInstalada = false;
  gTemUltimo = false;
  gNova[0] = 0;
  gBytesNova = 0;
#ifdef ESP_PLATFORM
  tlsNaPsram();   // antes de qualquer conexao
#endif
  atuChecaCabo();
  Preferences p;
  if (p.begin("atu", true)) {
    if (p.isKey("nova")) p.getString("nova", gNova, sizeof(gNova));
    gBytesNova = p.getUInt("bytes", 0);
    p.end();
  }
  if (gNova[0] && atuComparaVersao(gNova, gAtual) <= 0) guardaNova("", 0);   // ja e esta
  if (temSd) {
    int f = atuAoLigar(gAtual);
    static const char *const O[] = { "", "arquivos novos no lugar", "versao nova nao pegou: arquivos velhos de volta",
                                     "sobras limpas" };
    if (f > 0 && f < 4) Serial.printf("[atu] %s\n", O[f]);
  }
}

// A versao nova so e dada por boa depois de rodar 15 s: se ela reiniciar
// antes disso (travou, deu panico), o bootloader volta para a de antes.
void atuTick(uint32_t ms) {
  if (gConfirmado || ms < 15000) return;
  gConfirmado = true;
  marcaBoa();
  if (gTemSd) atuConfirma(gAtual);
}
