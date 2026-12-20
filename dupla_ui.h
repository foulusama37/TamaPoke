#pragma once
// A TELA da batalha em dupla (leva 92). A logica esta em dupla.h; aqui so o
// estado do que se ve. Vai num .h porque o gerador de prototipos dos .ino
// corre antes de qualquer struct que esteja neles.
#include "dupla.h"
#include "duelo.h"

enum : uint8_t {
  DF_INTRO,     // "um X selvagem!" (e o segundo)
  DF_ESCOLHE,   // o cartao de golpe, de quem esta na vez
  DF_ALVO,      // em quem? (toque num rival)
  DF_PROX,      // tira a proxima acao da fila
  DF_DIZ,       // "X usou Y!" ou por que nao se moveu
  DF_CARGA,     // "voou bem alto!" / "Magnitude 7!": antes do golpe
  DF_GOLPE,     // a estocada de quem pega
  DF_IMPACTO,   // um alvo leva: a barra cai, ele treme, a eficacia
  DF_EFEITO,    // a segunda frase do impacto (estado, subida)
  DF_EVENTO,    // o que a ronda cobra ao fechar, frase a frase
  DF_CAI,       // alguem afunda
  DF_FECHA,     // o fim da ronda (veneno, clima...)
  DF_REPOE,     // caiu um meu: quem entra?
  DF_ENTRA,     // "Vai, X!" / o rival manda outro
  DF_FIM,       // ganhou / perdeu
  DF_BOLSA,     // a lista de bolas (bt.phase = BP_BAG, a mesma do 1x1)
  DF_BOLA,      // a bola no ar, o forcejo e o clique (bt.phase = BP_THROW...)
  DF_VITORIA,   // a janela do que se ganhou; fica ate tocarem
  DF_TROCA,     // por quem troco o da vez? (fora da lista = volta ao cartao)
  DF_SAI,       // o que sai encolhe para a bola
  DF_MEGA,      // a escena da mega (os aneis, o branco)
  DF_ITEM,      // em qual do time uso o objeto? (fora = volta a bolsa)
  DF_ESPERA,    // entre placas: ja decidi (ou nao me cabe) e falta a outra
  DF_VSFIM,     // entre placas: a frase de como acabou, e fecha (pvpEsperaTick)
};

struct DuplaUi {
  bool on = false;
  Dupla d;
  uint8_t fase = DF_INTRO;
  uint32_t ate = 0;
  uint8_t passo = 0;
  uint8_t vez = 0;               // qual dos meus escolhe (0 = esquerda)
  uint8_t sel[2] = { 0, 0 };     // o golpe marcado no cartao de cada um
  DuplaAcao ac;                  // a acao que esta sendo contada
  uint8_t impI = 0;              // qual impacto dela
  // O que a TELA mostra. A logica resolve a acao inteira de uma vez; a
  // barra e o bicho so mudam quando a tela chega la.
  uint16_t hpVisto[2][2] = { { 0, 0 }, { 0, 0 } };
  // Acabou de entrar e a tela ainda o mostra como E (nome e desenho): um
  // Ditto com Impostor ja esta transformado na logica, mas primeiro se ve o
  // Ditto e so depois a frase e a cara nova.
  bool cru[2][2] = { { false, false }, { false, false } };
  int8_t idxVisto[2][2] = { { -1, -1 }, { -1, -1 } };   // indice no time
  uint8_t caindo = DU2_NINGUEM;   // quem esta afundando (DU2_POS)
  uint8_t tremendo = DU2_NINGUEM; // quem esta levando
  bool forcado[2] = { false, false };   // este nao escolheu: segue o golpe que traz
  uint8_t megaPos = DU2_NINGUEM;  // quem volta do branco, e desde quando
  uint32_t megaAt = 0;
  // A ANIMACAO DO ANIL do golpe (animMove, a mesma do 1x1). `animPend` e o
  // que falta ler do cartao; `anim` = a tocar, desde animAt.
  uint16_t animPend = 0;
  uint32_t animPendAt = 0;
  bool anim = false;
  bool animTela = false;         // um mosaico que cobre a tela (Surf): nao se desloca
  uint32_t animAt = 0;
  uint8_t animDe = DU2_NINGUEM;  // de quem e a que toca
  bool animEv = false;           // e a de um evento (Electrogenesis), nao a do golpe
  // Cambio de Banda: os dois deste lado cruzam-se na tela.
  uint8_t cruzaLado = DU2_NINGUEM;
  uint32_t cruzaAt = 0;
  uint8_t evI = 0;               // o proximo evento por contar
  uint8_t golpeN = 0;            // qual impacto de um multigolpe
  // Voo, Excavar...: que classe de esconderijo se ve e desde quando.
  uint8_t esc[2][2] = { { 0, 0 }, { 0, 0 } };
  bool escSome[2][2] = { { false, false }, { false, false } };
  uint32_t escAt[2][2] = { { 0, 0 }, { 0, 0 } };
  bool meio = false;             // quem entra, entra a meio da ronda (troca)
  bool relevo = false;           // DF_REPOE a meio da ronda, pelo golpe (Ida e Volta)
  uint8_t repoe = 0;             // a posicao minha a preencher
  uint32_t entrouEm[2][2] = { { 0, 0 }, { 0, 0 } };
  // De que hueco do Pet veio cada um do meu time (para devolver PS e PP).
  uint8_t slotDe[DU2_TIME] = { 0, 0, 0, 0, 0, 0 };
  uint32_t abertoEm = 0;
  // Quem desafia: -1 = selvagens; senao a classe de duas pessoas.
  int8_t tr = -1;
  // Com que objeto cada um entrou: so se perde o que se COMEU e era dele.
  uint8_t itemIni[2][DU2_TIME] = { { 0 }, { 0 } };
  // Quem dos meus esteve em pista com cada rival (mascara de indices do
  // meu time): sao os que levam a EXP dele, inteira cada um (Anil,
  // SPLIT_EXP_BETWEEN_GAINERS = false).
  uint8_t viu[DU2_TIME] = { 0 };
  uint32_t expDe[DU2_TIME] = { 0 };     // o que cada um ganhou em pista
  uint32_t expResto = 0;                // e a soma do que se repartiu
  uint16_t nvAntes[DU2_TIME] = { 0 };
  uint8_t premio[4] = { 0, 0, 0, 0 };   // ids de objeto, 0 = vazio
  // A CAPTURA: so com UM rival de pe, e na primeira escolha da ronda
  // (Anil, 269_Item_BattleEffects). Gasta a vez dos meus dois.
  uint8_t mira = DU2_NINGUEM;   // a posicao do rival a que se jogou a bola
  int16_t miraAlto = 0;         // a altura dele antes de encolher
  uint8_t ocupados = 0;         // os huecos do time antes de jogar
  bool guardado = false;        // ja se cobrou a captura
  int16_t capturado = 0;        // a especie, para abrir a ficha ao sair
  uint16_t ronda = 0;           // rondas inteiras ja jogadas (Timer Ball)
  // ENTRE PLACAS (leva 94). `d` e SEMPRE canonico (o anfitriao e o lado 0 nas
  // duas placas) e so o desenho troca: `eu` e o lado que fica embaixo. Contra
  // a maquina, eu = 0 e nada muda.
  bool vs = false;
  uint8_t eu = 0;
  uint8_t vsLado = 0;                   // de quem e o relevo a meio da ronda
  int8_t vsQuem[2] = { -1, -1 };        // quem mando entrar (ainda nao enviado)
  int8_t vsEntra[2][2] = { { -1, -1 }, { -1, -1 } };   // quem falta entrar, dos dois lados
};
extern DuplaUi dp;
// De quem (indice no time) e o desenho carregado naquela posicao; -1 = nenhum.
int16_t dpDesenhoDe(uint8_t l, uint8_t p);
// Que especie se ve e se le nessa posicao (com a Ilusion, a que imita).
int16_t dpEspecieNaTela(uint8_t l, uint8_t p);
// A bolsa do combate (capture.ino) pergunta isto quando bt.dupla.
bool dpDuasAbas();              // ha a aba das bolas?
bool dpPodeMirar();             // um rival so? senao diz porque e volta ao cartao
uint8_t dpReservado(uint8_t id);   // os que o primeiro ja pediu nesta ronda
// ENTRE PLACAS: o combate aberto pela battleStartPvp; o resto do controle e o
// do 1x1 (pvpAbre, pvpDecidePar...), que chama estes quando bt.dupla.
bool dpVsComeca(uint8_t n);
void dpVsEspera();                 // ja decidi: "esperando a outra"
void dpVsExecuta(uint8_t ponto);   // as duas jogadas estao na mesa
void dpVsTempo();                  // acabaram os 60 s: a placa escolhe por mim
void dpVsFantasma(uint8_t lado, DueloDecisao d[2]);   // a placa do PC joga
void dpVsSolta();                  // fechar: larga os desenhos e o estado
uint32_t dpVsHash();
uint8_t dpItensPedidos();          // objetos que ja pedi nesta ronda

// Abre o encontro que o aviso ou o matinho escolheu: em dupla se ha segundo
// e ainda ha dois de pe; senao, o 1x1 de sempre com o primeiro.
void encontroAbre(int16_t d, uint16_t nv, bool shiny, int8_t tr,
                  int16_t d2, uint16_t nv2, bool shiny2 = false);
bool duplaStart(int16_t dexA, uint16_t nvA, int16_t dexB, uint16_t nvB,
                int8_t tr = -1, bool shA = false, bool shB = false);
