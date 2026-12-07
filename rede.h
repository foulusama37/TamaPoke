#pragma once
// Leva 85: o Wi-Fi da casa, so para ACERTAR O RELOGIO (e, numa leva futura,
// para atualizar). Fica desligado o resto do tempo: liga, pega a hora num
// servidor NTP e desliga, uns poucos segundos por dia.
//
// A senha mora na NVS da placa (namespace "rede") e nunca sai pelo serial.
// Chega por dois caminhos: a tela de Wi-Fi (lista de redes + teclado) ou o
// cabo USB (`WIFI SET <ssid em hex> <senha em hex>`, o que a pagina de
// instalacao manda).
//
// O jogo guarda a hora LOCAL no RTC, sem fuso (ver openClock). O NTP da UTC.
// O fuso se APRENDE na primeira vez: a diferenca entre a hora que o dono pos
// a mao e a UTC, arredondada a 30 min. Depois disso o relogio fica certo
// sozinho. Mudou de fuso ou de horario de verao? Acerta a hora a mao uma vez
// (ou mexe no fuso na tela de Wi-Fi) e ele reaprende.
//
// Como no acerto a mao, o DIA da placa nao muda: so a hora do dia. A racha,
// a idade e o resto contam dias do relogio da placa, e pular para a data
// real (a placa pode estar em 2026-01-01 desde que nasceu) estragaria tudo.
//
// Nome do arquivo: "rede", nao "wifi": WiFi.h e do nucleo, e no Windows um
// wifi.h nosso seria achado no lugar dele (ja aconteceu com usbmsc.h).
#include <stdint.h>

enum RedeEstado : uint8_t {
  REDE_PARADA = 0,     // nada acontecendo (Wi-Fi desligado)
  REDE_PROCURANDO,     // varrendo as redes da volta
  REDE_CONECTANDO,     // entrando na rede da casa
  REDE_HORA,           // conectado, esperando o NTP
  REDE_OK,             // a ultima tentativa acertou a hora
  REDE_ERRO_SENHA,     // a rede existe e recusou
  REDE_ERRO_REDE,      // a rede nao apareceu
  REDE_ERRO_HORA,      // conectou mas nenhum servidor de hora respondeu
  // leva 86 (no fim: o numero de cada estado sai no serial, ver wifi_usb.py)
  REDE_VERSAO,         // hora acertada; perguntando ao GitHub se ha versao nova
  REDE_INSTALANDO,     // baixando a atualizacao (atualiza.cpp)
};

void redeInicia();                    // le a NVS (chamar no setup)
bool redeTemRede();                   // ha uma rede guardada?
const char *redeSsid();               // "" se nao ha
void redeGuarda(const char *ssid, const char *senha);
void redeEsquece();

bool redeSincroniza();                // comeca (nao bloqueia); false = ocupado/sem rede
bool redeInstala();                   // conecta e instala a versao nova (atualiza.h)
void redeProcura();                   // comeca a varredura
void redeCancela();                   // desliga tudo ja (a tela de troca precisa do radio)
bool redeOcupada();                   // procurando/conectando/esperando hora
// Leva 88: a SALA ONLINE (troca_radio.cpp) pega o Wi-Fi da casa e fica com
// ele ate soltar. Nao passa pelo `estado` acima: enquanto a sala esta ligada,
// radioLigado() e verdade e o acerto da hora nem comeca.
bool redeLigaSta();                   // false = nao ha rede guardada
int8_t redeStaEstado();               // 0 conectando, 1 conectado, -1 recusou, -2 nao apareceu/tempo
void redeDesligaSta();
RedeEstado redeEstado();
void redeTick(uint32_t agoraMs);      // no loop()

#define REDE_ACHADAS_MAX 12
int redeAchadas();                    // quantas a ultima varredura viu (-1 = nenhuma ainda)
const char *redeAchada(int i);
int8_t redeAchadaRssi(int i);
bool redeAchadaAberta(int i);

// A hora que chegou, UMA vez: true e a UTC em *utc. Quem aplica e o sketch
// (precisa do RTC e do bicho), com redeAjusta.
bool redeHoraNova(uint32_t *utc);

// O fuso, em minutos (-720..+840). `conhecido` = ja aprendido ou posto.
int16_t redeFuso();
bool redeFusoConhecido();
void redeDefineFuso(int16_t minutos);  // posto a mao: conhecido
void redeReaprendeFuso();             // o dono acertou o relogio a mao
uint32_t redeUltima();                // hora local do ultimo acerto (0 = nunca)
void redeMarcaUltima(uint32_t local);

// Pura, testavel: a hora local nova a partir da do relogio da placa (`placa`)
// e da UTC do NTP. Mantem o dia da placa (escolhendo o vizinho mais perto
// quando cruza a meia-noite). Se o fuso nao e conhecido, aprende-o aqui.
// Devolve 0 se nao da para aplicar (placa sem hora ou UTC absurda).
uint32_t redeAjusta(uint32_t placa, uint32_t utc, int16_t *fuso, bool *conhecido);

// So no PC (simulador e testes): o que a "rede fantasma" responde.
void redeFantasma(uint32_t utc, RedeEstado resultado);
void redeFantasmaEstado(RedeEstado e);   // (so no PC: a previa do meio da instalacao)
