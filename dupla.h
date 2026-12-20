#pragma once
// BATALHA EM DUPLA (leva 92).
//
// O motor (battle.cpp) continua a ser de UM contra UM: tudo nele le
// side[from] e side[from ^ 1]. Em vez de o reescrever (6400 linhas e 1236
// testes que valem para o 1x1), a dupla e um CONTROLE por cima dele: guarda
// os dois times, sabe quem esta em cada uma das quatro posicoes e, a cada
// acao, poe o que pega em side[lado] e o que leva em side[lado ^ 1], chama o
// golpe de sempre e devolve os dois aos seus lugares.
//
// O que e do LADO (pantallas, Viento Afin, Puas, Deseo) e do CAMPO (clima,
// terreno, Espacio Raro) ja vive no Battle por lado, nao no bicho: com dois
// por lado continua certo sem mudar nada. O que e do BICHO (subidas,
// confusao, sementes...) viaja dentro do Combatant, que e o que se troca.
//
// Regras desta primeira versao (as do dono, 2026-12-14):
//   - entram os dois primeiros do time de cada lado;
//   - quem cai e substituido no FIM da ronda: o jogador escolhe, o rival
//     manda o proximo; sem banco a posicao fica vazia e segue 1 contra 2;
//   - acaba quando um lado nao tem mais ninguem de pe.
//
// A ordem de uma ronda: escolhe() para cada posicao viva, iniciaRonda(),
// proximaAcao() ate devolver false, fechaRonda(), e as substituicoes.
// Tudo isto e da logica; a tela so le os eventos e anima.

#include <stdint.h>
#include "battle.h"

#define DU2_TIME 6
// Uma posicao no campo: lado (0 = jogador, 1 = rival) e pos (0 = esquerda,
// 1 = direita). Codificada num byte como lado*2+pos, para caber nos alvos.
#define DU2_POS(lado, pos) ((uint8_t)((lado) * 2 + (pos)))
#define DU2_LADO(p) ((uint8_t)((p) >> 1))
#define DU2_PPOS(p) ((uint8_t)((p) & 1))
#define DU2_NINGUEM 0xFF

// O que aconteceu num golpe contra UM alvo. Um Terremoto da tres.
struct DuplaImpacto {
  uint8_t alvo = DU2_NINGUEM;   // DU2_POS de quem levou
  HitResult r;
};

// Uma acao inteira de um bicho: quem, que golpe, e cada alvo.
#define DU2_IMPACTOS 3
struct DuplaAcao {
  uint8_t ator = DU2_NINGUEM;   // DU2_POS de quem agiu
  uint16_t mv = 0xFFFF;        // o golpe que SAIU (depois da obediencia)
  uint8_t ordem = OB_OBEY;     // OB_* da obediencia
  bool travou = false;         // nao se moveu (sono, paralisia...): r[0].blocked diz porque
  uint8_t n = 0;               // impactos validos em imp[]
  DuplaImpacto imp[DU2_IMPACTOS];
  // A TROCA por gosto vem em duas accoes do mesmo ator: primeiro `chama`
  // ("volta, X!", ainda nada mudou) e depois `entra` (o indice do time que
  // acabou de entrar). No meio cabe a Persecucion de um rival.
  bool chama = false;
  int8_t entra = -1;
  // UM OBJETO da bolsa (0 = nao): qual, e em qual do time. O efeito e a
  // bolsa sao de quem manda; aqui so a vez dele.
  uint8_t item = 0, itemEm = 0;
  // O golpe ARRASTOU este para fora (Rugido): na logica ja la esta outro.
  uint8_t arrastado = DU2_NINGUEM;
  bool mega = false;           // o ator acabou de megaevoluir (nao gasta a vez)
  bool trocou = false;         // Cambio de Banda: na logica ja estao trocados de lugar
};

// O que acontece SEM ninguem atacar (o fim da ronda, as habilidades de
// entrada), na ordem, para a tela o contar frase a frase. `hp` e a vida das
// quatro posicoes logo a seguir: a barra desce com a frase dela.
enum : uint8_t {
  DE_ABIL,       // arg = habilidade
  DE_CLIMA,      // o clima segue (WE_*)
  DE_CLIMAFIM,   // passou
  DE_SUELOFIM,   // o terreno passou (TR_*)
  DE_DANO,       // arg = DC_*
  DE_CURA,       // arg = objeto, ou 0
  DE_SONO,       // o Bocejo adormeceu-o
  DE_ENCORE,     // acabou-lhe o Encore
  DE_DESEJO,     // o Deseo cumpriu-se
  DE_CONTA,      // arg = rondas que faltam do Canto Mortal
  DE_FUTURO,     // caiu a Premonicion
  DE_LADOFIM,    // acabou um campo dos Votos: arg = 0 arco-iris, 1 chamas, 2 pantano
};
enum : uint8_t { DC_LACO, DC_MALDICAO, DC_FOGO, DC_VENENO, DC_SEMENTE, DC_AREIA, DC_GRANIZO, DC_MAR, DC_OUTRO };
struct DuplaEvento {
  uint8_t tipo = DE_ABIL;
  uint8_t quem = DU2_NINGUEM;    // DU2_POS, ou ninguem (e do campo)
  uint16_t arg = 0;
  uint16_t hp[4] = { 0, 0, 0, 0 };
};
#define DU2_EVENTOS 32

struct Dupla {
  Battle b;
  Combatant time[2][DU2_TIME];
  uint8_t n[2] = { 0, 0 };
  // Quem esta em cada posicao: indice em time[lado], ou -1 (vazia).
  int8_t campo[2][2] = { { -1, -1 }, { -1, -1 } };

  // A escolha de cada posicao para esta ronda.
  uint8_t slot[2][2] = { { 0, 0 }, { 0, 0 } };
  uint8_t alvo[2][2] = { { DU2_NINGUEM, DU2_NINGUEM }, { DU2_NINGUEM, DU2_NINGUEM } };
  bool escolheu[2][2] = { { false, false }, { false, false } };
  // Em vez de um golpe, sai: o indice de quem entra por ele (-1 = nao troca).
  int8_t troca[2][2] = { { -1, -1 }, { -1, -1 } };
  // Ou usa um objeto da bolsa: qual (0 = nenhum) e em time[lado][itemEm].
  uint8_t item[2][2] = { { 0, 0 }, { 0, 0 } };
  uint8_t itemEm[2][2] = { { 0, 0 }, { 0, 0 } };
  // Megaevolui antes dos golpes desta ronda (uma por lado e por combate).
  bool mega[2][2] = { { false, false }, { false, false } };
  // Os dados da ordem, tirados UMA vez: a ordem refaz-se depois de uma mega.
  bool garraDe[2][2] = { { false, false }, { false, false } };
  uint16_t sorteDe[2][2] = { { 0, 0 }, { 0, 0 } };
  DuplaEvento ev[DU2_EVENTOS];   // a tela le de 0 a nEv e chama limpaEventos()
  uint8_t nEv = 0;
  void limpaEventos() { nEv = 0; }
  // Ida e Volta, Relevo, Huida: este sai a meio da ronda e o dono escolhe quem
  // entra. A tela pergunta (pedeRelevo) e responde (relevo); a troca corre
  // depois pela fila, com a Persecucion e tudo.
  bool pede[2][2] = { { false, false }, { false, false } };
  bool relevoDe[2][2] = { { false, false }, { false, false } };   // a troca em curso veio dai
  bool fugiu = false;            // o selvagem foi espantado: ninguem ganhou
  bool temBanco(uint8_t lado) const;
  bool pedeRelevo(uint8_t lado, uint8_t pos) const;
  bool relevo(uint8_t lado, uint8_t pos, uint8_t idx);
  bool relevoEmCurso() const {
    return relevoDe[0][0] || relevoDe[0][1] || relevoDe[1][0] || relevoDe[1][1];
  }
  bool chamou[2][2] = { { false, false }, { false, false } };   // ja se disse "volta!"
  bool entrouMeio[2][2] = { { false, false }, { false, false } };  // entrou nesta ronda
  // Quem ATA quem esta em cada posicao (lado*8 + indice no time), para o
  // soltar quando esse sair ou cair: o agarre, e o Mal de Ojo / Presa Maxilar.
  uint8_t ataPor[2][2] = { { DU2_NINGUEM, DU2_NINGUEM }, { DU2_NINGUEM, DU2_NINGUEM } };
  uint8_t olhoPor[2][2] = { { DU2_NINGUEM, DU2_NINGUEM }, { DU2_NINGUEM, DU2_NINGUEM } };
  // O lugar de cada um no time: quem sai e quem entra trocam de lugar
  // (pbPartyOrder do Anil). So a Ilusion o le: imita o ULTIMO de pe.
  uint8_t ordem[2][DU2_TIME] = { { 0, 1, 2, 3, 4, 5 }, { 0, 1, 2, 3, 4, 5 } };
  void poeIlusao(uint8_t lado, uint8_t idx);
  // Como cada um era ao comecar: quem volta ao banco reconstroi-se daqui.
  Combatant fresco[2][DU2_TIME];

  // A ordem da ronda: DU2_POS de cada um, na ordem em que agem.
  uint8_t fila[4] = { DU2_NINGUEM, DU2_NINGUEM, DU2_NINGUEM, DU2_NINGUEM };
  uint8_t nFila = 0, prox = 0;
  // Quem ja agiu nesta ronda (Analytic, Golpe Bajo... leem isto do alvo).
  bool movido[2][2] = { { false, false }, { false, false } };
  // A fila mexida a meio da ronda: Cede Paso (vem ja), Ultimo Lugar (o maior
  // foi o ultimo atrasado), o Voto que o parceiro deixou a espera, e em quem
  // cada um bateu por ultimo (o Mandato repete-o).
  bool vem[2][2] = { { false, false }, { false, false } };
  uint8_t atraso[2][2] = { { 0, 0 }, { 0, 0 } };
  uint8_t voto[2][2] = { { 0, 0 }, { 0, 0 } };       // o TIPO do Voto, 0 = nenhum
  uint8_t ultAlvo[2][2] = { { DU2_NINGUEM, DU2_NINGUEM }, { DU2_NINGUEM, DU2_NINGUEM } };
  uint8_t repete = DU2_NINGUEM;                      // este repete ja (Mandato)

  bool over = false;
  uint8_t winner = 0xFF;
  // Entre placas, os dois lados caindo juntos e EMPATE (winner 0xFF). Contra
  // a maquina perde quem joga, como no 1x1.
  bool empata = false;

  // ENTRE PLACAS (leva 94). b.side[] e rascunho e a TELA tambem o usa (posso
  // sair? posso megaevoluir?), cada placa pelo seu lado e quando quer. Antes
  // de simular ou de tirar a impressao digital, assenta() deixa la sempre a
  // mesma coisa; limpaEscolhas() apaga o que a tela andou a marcar.
  void assenta();
  void limpaEscolhas();
  uint32_t hash() const;

  void start(const Combatant *t0, uint8_t n0, const Combatant *t1, uint8_t n1);

  // O bicho daquela posicao (ou nullptr se esta vazia).
  Combatant *em(uint8_t lado, uint8_t pos);
  const Combatant *em(uint8_t lado, uint8_t pos) const;
  bool vivo(uint8_t lado, uint8_t pos) const;
  // Quantos do time ainda estao de pe (em campo ou no banco).
  uint8_t dePe(uint8_t lado) const;

  // ¿Esse golpe pede que se escolha um alvo? (MA_UM, MA_RIVAL...)
  static bool pedeAlvo(uint16_t mv);
  // Um golpe de um alvo que faz sentido no PARCEIRO (Cede Paso, Pulso Cura...).
  static bool ajudaParceiro(uint16_t mv);
  // Guarda a escolha. alvo = DU2_POS; para golpes sem escolha, ignorado.
  void escolhe(uint8_t lado, uint8_t pos, uint8_t slot, uint8_t alvo);
  // ¿Pode sair por gosto? Preso, a meio de um golpe, ou com a habilidade de
  // QUALQUER dos dois rivais a segura-lo, nao.
  bool podeSair(uint8_t lado, uint8_t pos);
  // Guarda a escolha de trocar por time[lado][idx]. false = nao pode (esse
  // nao entra, o parceiro ja o chamou, ou quem esta em pista nao sai).
  bool escolheTroca(uint8_t lado, uint8_t pos, uint8_t idx);
  // Pode marcar a mega? (a pedra, ainda nenhuma neste lado, e o parceiro
  // nao a marcou). marcaMega() marca e desmarca.
  bool podeMega(uint8_t lado, uint8_t pos);
  bool marcaMega(uint8_t lado, uint8_t pos);
  bool escolheItem(uint8_t lado, uint8_t pos, uint8_t id, uint8_t idx);
  // Vai usar um golpe nesta ronda? (nem troca nem objeto)
  bool usaGolpe(uint8_t lado, uint8_t pos) const {
    return escolheu[lado][pos] && troca[lado][pos] < 0 && !item[lado][pos];
  }
  // A IA do rival (e do jogador nos testes): golpe pelo pickFoeMove contra
  // um alvo sorteado entre os vivos do outro lado.
  void escolheIA(uint8_t lado, uint8_t pos);

  // Prepara a ronda (Forcejeo, Pico Canon...) e decide a ordem dos quatro.
  void iniciaRonda();
  // Executa a proxima acao da fila. false = a fila acabou.
  bool proximaAcao(DuplaAcao &out);
  // O fim da ronda: veneno, clima, Restos, contadores. Uma vez.
  void fechaRonda();

  // Substituicoes depois da ronda.
  bool precisaSubstituto(uint8_t lado, uint8_t pos) const;
  bool podeEntrar(uint8_t lado, uint8_t idx) const;
  bool substitui(uint8_t lado, uint8_t pos, uint8_t idx);
  // O rival (e o jogador nos testes): o proximo de pe, na ordem do time.
  bool substituiProximo(uint8_t lado, uint8_t pos);

  // Poe/tira do motor. Publicos para os testes poderem olhar o meio.
  void carrega(uint8_t lado, uint8_t pos);
  void guarda(uint8_t lado, uint8_t pos);

  // Senuelo / Polvo Ira e Pararrayos / Colector: para onde vai DE VERDADE
  // um golpe de um so alvo (170_Battler_UseMoveTargeting.rb do Anil).
  uint8_t redireciona(uint8_t ator, uint16_t mv, uint8_t alvo);

 private:
  void arrasta(uint8_t quem, DuplaAcao &out);
  void anota(uint8_t tipo, uint8_t quem, uint16_t arg);
  void anotaEntrada(uint8_t lado, uint8_t pos, uint8_t op);
  void tocaATodos(uint8_t a, uint16_t mv, HitResult &r);
  void simbiose(const uint8_t antes[2][2], const int8_t quem[2][2]);
  void fotoDosObjetos(uint8_t antes[2][2], int8_t quem[2][2]) const;
  uint8_t caidos(uint8_t lado) const;
  void anotaFecho(uint8_t l, uint8_t p, uint8_t op, uint16_t d, uint8_t causa, bool curou);
  void age(uint8_t a, DuplaAcao &out, bool mandado = false);
  bool esperaVez(uint8_t t) const;
  bool podeAtrasar(uint8_t t) const;
  bool podeRepetir(uint8_t t) const;
  void vemJa(uint8_t t);
  void atrasa(uint8_t t);
  void trocaLugar(uint8_t lado);
  void marDeChamas();
  void ordena(uint8_t de);
  void faMega(uint8_t a, DuplaAcao &out);
  uint8_t perseguidor(uint8_t quemSai);
  Combatant descansado(uint8_t lado, uint8_t idx, const Combatant &c) const;
  bool emPista(uint8_t quem) const;
  void revisaAmarras();
  void entra(uint8_t lado, uint8_t pos, uint8_t idx);
  void entradaNoOutro(uint8_t lado, uint8_t pos, uint8_t jaFoi);
  uint8_t rivalVivo(uint8_t lado, uint8_t preferido) const;
  void confereFim();
  void arrumaCampo();
};
