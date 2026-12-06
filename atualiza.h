#pragma once
// Leva 86: atualizar pelo Wi-Fi, firmware E cartao SD, sem nunca ficar pela
// metade.
//
// A release publica um `ota.txt` (tools/ota_manifesto.py):
//   TPOTA 1
//   versao 1.53
//   tag v1.53-leva86
//   fw TamaPoke-v1.53-atualizacao.bin <bytes> <sha256>
//   sd sd-000.bin /anim/a123.bin <bytes> <sha256>     (um por arquivo do SD)
//   del /caminho/velho.bin                            (raro)
//   fim
// A lista de SD e ACUMULADA (tudo o que mudou desde o zip-base), e o que a
// placa ja tem igual (mesmo tamanho e sha) nao e baixado.
//
// A instalacao (atuInstala) acontece em duas metades:
//  1. Com o jogo rodando: baixa os arquivos do SD para /upd/NNN.bin e o
//     firmware para o OUTRO espaco de app, conferindo o sha de cada um.
//     Nada do que esta em uso e tocado. So se TUDO chegou inteiro grava
//     /upd/pendente.txt e troca o espaco de arranque. Qualquer falha antes
//     disso: a placa continua 100% na versao de antes (e o que ja baixou
//     fica em /upd para a proxima tentativa).
//  2. No arranque da versao nova (atuAoLigar): poe os arquivos no lugar so
//     renomeando, guardando os velhos em /upd/velho. Se a luz cair no meio,
//     o proximo arranque continua de onde parou.
// A versao nova so se da por boa (atuConfirma) depois de rodar uns
// segundos. Se ela reiniciar antes disso, o bootloader volta para a de
// antes, e essa, ao ver /upd/aplicada.txt de uma versao MAIOR que a sua,
// devolve os arquivos velhos do SD (atuAoLigar tambem).
//
// O save (/save, /boxes, /troca) NUNCA entra: o manifesto so aceita as
// pastas de recursos.
#include <stddef.h>
#include <stdint.h>

#define ATU_URL_LISTA "https://github.com/foulusama37/TamaPoke/releases/latest/download/ota.txt"
#define ATU_URL_BASE "https://github.com/foulusama37/TamaPoke/releases/download/"
#define ATU_SD_MAX 256
#define ATU_LISTA_MAX 32768                    // o ota.txt inteiro
#define ATU_GRANDE (64UL * 1024UL * 1024UL)    // mais que isso: o zip pelo PC
#define ATU_FW_MAX 0x640000UL                  // o tamanho do espaco de app

struct AtuArquivo {
  char asset[40];      // o nome na release ("" = del)
  char caminho[64];    // onde mora no cartao
  uint32_t tam;
  uint8_t sha[32];
};

struct AtuLista {
  char versao[12];
  char tag[40];
  char fwAsset[48];
  uint32_t fwTam;
  uint8_t fwSha[32];
  int n;
  AtuArquivo arq[ATU_SD_MAX];
};

enum AtuRes : uint8_t {
  ATU_OK = 0,          // checagem: ha versao nova / instalacao: pronta, reiniciar
  ATU_EM_DIA,          // ja e a mais nova
  ATU_ERRO_REDE,       // caiu, nao achou, timeout
  ATU_ERRO_LISTA,      // o ota.txt veio estragado
  ATU_ERRO_ARQUIVO,    // um arquivo nao bateu com o sha/tamanho
  ATU_ERRO_ESPACO,     // o cartao nao tem onde por
  ATU_ERRO_SD,         // sem cartao (ou emprestado ao PC) e a versao precisa dele
  ATU_ERRO_FW,         // a gravacao do firmware falhou
  ATU_GRANDE_DEMAIS,   // pelo Wi-Fi da placa nao: o zip no PC
  ATU_CANCELADA,
};

enum AtuEtapa : uint8_t { ATU_E_LISTA = 0, ATU_E_CONFERE, ATU_E_SD, ATU_E_FW, ATU_E_FIM };

struct AtuProgresso {
  volatile uint8_t etapa;
  volatile uint16_t arq, narq;     // qual arquivo de quantos (o firmware e o ultimo)
  volatile uint32_t feitos, total; // bytes
  volatile bool cancelar;
};

// De onde vem os bytes (HTTPS na placa, uma pasta no PC).
class AtuFonte {
 public:
  virtual ~AtuFonte() {}
  // true = abriu; *tam = bytes (-1 = desconhecido)
  virtual bool abre(const char *url, int32_t *tam) = 0;
  virtual int le(uint8_t *buf, int n) = 0;   // >0 bytes, 0 = fim, <0 = erro
  virtual void fecha() = 0;
};

// Para onde vai o firmware (o outro espaco de app; um buffer no PC).
class AtuFw {
 public:
  virtual ~AtuFw() {}
  virtual bool comeca(uint32_t tam) = 0;
  virtual bool escreve(const uint8_t *d, size_t n) = 0;
  virtual bool termina() = 0;   // confere e troca o espaco de arranque
  virtual void aborta() = 0;
};

// ---------------------------------------------------------------- puras
int atuComparaVersao(const char *a, const char *b);   // <0, 0, >0
bool atuCaminhoOk(const char *p);
bool atuLeLista(const char *txt, size_t n, AtuLista *m);

// ---------------------------------------------------------------- trabalho
// (bloqueiam: na placa rodam numa tarefa, no PC direto)
AtuRes atuChecaVersao(AtuFonte &net, const char *atual, AtuLista *m);
AtuRes atuInstala(AtuFonte &net, AtuFw &fw, const char *atual, AtuProgresso *p, bool temSd);

// No arranque, com o cartao montado e ANTES de ler recursos dele.
// Devolve o que fez (para o log): 0 nada, 1 aplicou, 2 desfez, 3 limpou.
int atuAoLigar(const char *atual);
// A versao nova rodou o bastante: da por boa e limpa /upd.
void atuConfirma(const char *atual);

// ---------------------------------------------------------------- o jogo
void atuInicia(const char *versaoAtual, bool temSd);   // setup, depois do sdBegin
void atuTick(uint32_t ms);                            // loop: a confirmacao
const char *atuVersaoAtual();
bool atuDisponivel();                 // a ultima checagem achou versao nova
const char *atuVersaoNova();
uint32_t atuBytesNova();              // firmware + SD (o maximo a baixar)

// O trabalho em segundo plano, que rede.cpp dispara quando conecta.
enum AtuTrabalho : uint8_t { ATU_T_CHECA = 1, ATU_T_INSTALA = 2 };
bool atuTrabalhoComeca(AtuTrabalho t);
bool atuTrabalhoAcabou(AtuRes *r);    // true uma vez, quando termina
bool atuTrabalhando();
AtuTrabalho atuTrabalhoTipo();
AtuProgresso *atuProgresso();
AtuRes atuUltimoResultado();          // da ultima instalacao (para a tela)
void atuZeraResultado();
bool atuInstalada();                  // instalou: falta reiniciar

// Testes na placa (serial): outro servidor no lugar do GitHub (so na RAM).
void atuDefineServidor(const char *url);
const char *atuServidor();

// So no PC: a "release fantasma" e uma pasta com ota.txt e os assets.
void atuFantasma(const char *pasta);
// O que o firmware fantasma recebeu (bytes e se trocou o arranque).
uint32_t atuFantasmaFwBytes();
bool atuFantasmaFwTrocou();
void atuFantasmaFalha(int arquivo, uint32_t depoisDe);   // a rede cai no arquivo N
void atuFantasmaCorte(int passos);   // a luz cai depois de N passos da arrumacao
