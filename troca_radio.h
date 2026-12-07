#pragma once
// O radio das trocas. Na placa: ESP-NOW (Wi-Fi em STA, canal 1), ligado so
// com a tela de troca aberta — o Wi-Fi come uns 100 mA e ~50 KB de RAM, e
// fora dela nao serve para nada. No PC (simulador e testes de tela): uma
// "placa fantasma" que anuncia, aceita o convite e oferece um Kadabra, para
// a tela poder ser exercitada sem duas placas.
#include <stdint.h>

// ---- Leva 88: a SALA ONLINE. Em vez do ESP-NOW, os pacotes vao por um
// servidor na internet (servidor/ no repo) ate a outra placa da sala. Os
// mesmos radioEnvia/radioRecebe, o mesmo protocolo: troca e batalha nao
// sabem por onde passam. O pacote ja leva dentro o MAC de quem mandou, e o
// servidor so liga duas placas; o MAC de destino e ignorado.
// Usa o Wi-Fi da casa (o guardado na tela de Wi-Fi). Desliga com radioDesliga().
enum RadioOnline : uint8_t {
  RO_DESLIGADO = 0,
  RO_WIFI,              // entrando no Wi-Fi da casa
  RO_SERVIDOR,          // abrindo a conexao com o servidor
  RO_ESPERA,            // na sala, sozinha (a anfitria espera o amigo)
  RO_PAR,               // as duas na sala: os pacotes passam
  RO_SAIU,              // a outra saiu (a anfitria pode esperar outra)
  RO_ERRO_WIFI,         // o Wi-Fi da casa nao conectou
  RO_ERRO_SERVIDOR,     // o servidor nao respondeu
  RO_ERRO_OCUPADA,      // ja tem anfitria nesse codigo (ou a sala esta cheia)
  RO_ERRO_NAO_EXISTE,   // convidada num codigo sem anfitria
  RO_CAIU,              // a conexao caiu no meio
};
#define RADIO_SERVIDOR "tamapoke-salas.tamapoke-salas.workers.dev"
// 4 caracteres de RADIO_CODIGO_ALFA (sem I, O, 0, 1: nao se confundem)
#define RADIO_CODIGO_ALFA "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"
bool radioCodigoOk(const char *c);
void radioCodigoNovo(char out[5], uint32_t semente);
// false = nao ha Wi-Fi guardado (nada liga). Se o radio local estava
// ligado, desliga antes.
bool radioLigaOnline(const char *codigo, bool anfitria);
bool radioEhOnline();
RadioOnline radioOnline();
const char *radioSala();   // o codigo da sala ("" fora dela)
// So no PC (testes): o que o servidor fantasma responde ao entrar
// (RO_PAR = tudo certo; um RO_ERRO_*), e depois RO_SAIU / RO_CAIU no meio.
void radioFantasmaOnline(RadioOnline r);

bool radioLiga();
void radioDesliga();
bool radioLigado();
void radioMac(uint8_t mac[6]);
void radioEnvia(const uint8_t *mac, const uint8_t *buf, int n);
// o proximo pacote que chegou (copiado para buf); 0 = nenhum
int radioRecebe(uint8_t *buf, int cap);
// PC: o relogio da fantasma anda junto com a tela
void radioTick(uint32_t agora);
// So no PC (testes): a fantasma some, ou passa a ver outro combate.
void radioFantasmaCala(bool s);
void radioFantasmaHashErrado(bool s);
void radioFantasmaConvida(uint8_t regras);
