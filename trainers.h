// Los entrenadores de a pie: los que te cruzas entre gimnasio y gimnasio.
//
// Por que existen, si ya hay salvajes: un salvaje siempre es lo mismo (sale
// de la hierba, lo cazas o lo ignoras). Un entrenador da VARIEDAD sin
// contenido nuevo — pega mas fuerte, paga mejor y no se puede capturar —, y
// es lo que hace que el camino hasta el gimnasio no sea una sola cosa
// repetida treinta veces.
//
// Leva 82: eran 8 y el dibujo no tenia nada que ver con el bicho ("o
// pescador deveria usar pokemons de agua, hiker de terra/pedra"). Ahora son
// 106 CLASES (Anil + Project Vanguard) y cada una dice que TIPOS lleva su
// equipo; quien sortea el bicho los respeta (Pet::pickTrainerSpecies y
// btSorteaDelCamino). La tabla la escribe tools/gen_treinadores.py, y los
// dibujos van en la tarjeta (/por/treinadores.bin): los 8 de antes siguen
// en flash (ART_TRAINER) como reserva, y son los 8 primeros de la tabla en
// el MISMO orden, porque un save guarda el indice del que te espera.
#pragma once
#include <stdint.h>
#include "dex.h"   // T_*

struct TrainerEntry {
  const char *name;   // nombre de la clase, en ingles: NO se traduce
  // CUANTOS bichos saca. El nivel es el mismo que el tuyo: la dificultad
  // esta en que son varios seguidos y tu vas gastando PS y PP, no en que
  // pegue mas fuerte. Un rival de nivel superior se siente injusto; tres
  // rivales de tu nivel se sienten como un combate de verdad.
  uint8_t team;
  uint32_t tipos;     // TB(T_*) de los tipos que lleva su equipo
  const char *spr;    // el fichero de origen; entra en la firma del cartao
  uint8_t reserva;    // cual de los 8 de flash se pinta sin tarjeta
  // Leva 92: 0 = uma pessoa so. Senao o desenho sao DUAS, e estas classes
  // (e so estas) desafiam em dupla, com ate `duo` bichos cada uma: quem ve
  // dois sabe que e dupla antes de tocar (pedido do dono).
  uint8_t duo;
};
#define TB(t) (1UL << (t))

#include "trainers_tbl.h"
#define TRAINER_TEAM_MAX 3
#define TRAINER_FLASH 8     // los que tienen dibujo en flash (ART_TRAINER)

static inline const TrainerEntry &trainerAt(uint8_t i) {
  return TRAINER_TBL[i < TRAINER_COUNT ? i : 0];
}

// Este bicho le pega a esta clase? Basta con UNO de sus dos tipos: un
// Gyarados (agua/volador) vale para el pescador y para el ornitologo.
static inline bool trainerUsa(uint8_t tr, int16_t dex) {
  if (dex < 1 || dex > DEX_COUNT) return false;
  const uint32_t m = trainerAt(tr).tipos;
  const DexEntry &d = DEX_TBL[dex];
  return (d.type1 != T_NONE && (m & TB(d.type1))) ||
         (d.type2 != T_NONE && (m & TB(d.type2)));
}

static inline bool trainerDuo(uint8_t tr) { return trainerAt(tr).duo != 0; }

// A `r`-esima classe (modulo quantas ha) entre as de uma pessoa ou as de duas.
static inline uint8_t trainerSorteia(bool duo, uint32_t r) {
  uint8_t n = 0;
  for (uint8_t i = 0; i < TRAINER_COUNT; i++) if (trainerDuo(i) == duo) n++;
  if (!n) return 0;
  uint8_t k = (uint8_t)(r % n);
  for (uint8_t i = 0; i < TRAINER_COUNT; i++)
    if (trainerDuo(i) == duo && k-- == 0) return i;
  return 0;
}

// Uno de los tipos de la clase, el `r`-esimo (modulo cuantos tiene). Para
// cuando el reparto de la hierba no tiene ninguno y hay que pedirlo por tipo.
static inline uint8_t trainerTipo(uint8_t tr, uint32_t r) {
  const uint32_t m = trainerAt(tr).tipos;
  uint8_t n = 0;
  for (uint8_t t = 1; t < T_COUNT; t++) if (m & TB(t)) n++;
  if (!n) return T_NORMAL;
  uint8_t k = (uint8_t)(r % n);
  for (uint8_t t = 1; t < T_COUNT; t++)
    if ((m & TB(t)) && k-- == 0) return t;
  return T_NORMAL;
}

// La firma de la tabla, la misma cuenta que gen_treinadores.py escribe en
// el cartao: FNV-1a de "NOMBRE|fichero\n" en orden. Com `n`, so das n
// primeiras: e a firma de um cartao de quando a tabela tinha n classes.
static inline uint32_t trainerFirma(uint8_t n = TRAINER_COUNT) {
  uint32_t h = 0x811C9DC5u;
  for (uint8_t i = 0; i < n && i < TRAINER_COUNT; i++) {
    const char *partes[2] = { TRAINER_TBL[i].name, TRAINER_TBL[i].spr };
    for (uint8_t p = 0; p < 2; p++) {
      for (const char *c = partes[p]; *c; c++) { h ^= (uint8_t)*c; h *= 0x01000193u; }
      h ^= (uint8_t)(p == 0 ? '|' : '\n');
      h *= 0x01000193u;
    }
  }
  return h;
}
