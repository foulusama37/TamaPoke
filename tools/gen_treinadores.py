#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Os treinadores de a pe (leva 82): a tabela e os desenhos.

Antes eram 8, em flash, e o sprite nao tinha nada a ver com o bicho: o
PESCADOR saia com um Charmander. Agora cada CLASSE diz que tipos o time dela
usa, e quem escolhe o bicho respeita isso (pet.cpp / battle_ui.ino).

Escreve:
  trainers_tbl.h              a tabela (nome, time, tipos, arquivo, reserva)
  tools/sdcard/por/treinadores.bin   os desenhos, formato TPTR (ver sdmon.h)

Os 8 PRIMEIROS sao os de antes e na mesma ordem: um save velho guarda o
indice do treinador que esta te esperando (Pet::wildTrainer), e esse indice
tem de continuar a ser o mesmo treinador. Eles continuam tambem em flash
(ART_TRAINER, gen_art.py), como reserva para quando nao ha cartao.

O arquivo do cartao vai ASSINADO duas vezes: cada entrada leva o seu indice,
e o cabecalho leva um FNV-1a de "NOME|arquivo" de todas as classes, na
ordem. O firmware calcula o mesmo sobre a SUA tabela: um cartao de outra
versao (classe inserida no meio, arquivo trocado) nao desenha o vizinho, cai
na reserva.
"""
import os
import struct
import sys

from PIL import Image

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
import gen_art as G  # noqa: E402  (mitad, indexa, comprimir, estilo_gba)

ANIL = os.path.join(G.ANIL, "Trainers")      # V4.13: ja com o estilo GBA
ALTO_MAX = 84
VANGUARD = r"G:\LaunchBox\Games\Fangames\Project Vanguard 4.0.14\Graphics\Trainers"

T = ["NONE", "Normal", "Fighting", "Flying", "Poison", "Ground", "Rock", "Bug",
     "Ghost", "Fire", "Water", "Grass", "Electric", "Psychic", "Ice", "Dragon",
     "Dark", "Steel", "Fairy"]   # mesma ordem do enum T_* (dex.h)
CPP = {"Normal": "T_NORMAL", "Fighting": "T_FIGHT", "Flying": "T_FLYING",
       "Poison": "T_POISON", "Ground": "T_GROUND", "Rock": "T_ROCK", "Bug": "T_BUG",
       "Ghost": "T_GHOST", "Fire": "T_FIRE", "Water": "T_WATER", "Grass": "T_GRASS",
       "Electric": "T_ELEC", "Psychic": "T_PSYCHIC", "Ice": "T_ICE",
       "Dragon": "T_DRAGON", "Dark": "T_DARK", "Steel": "T_STEEL", "Fairy": "T_FAIRY"}

# (fonte, arquivo, nome, tipos, time). Fonte A = Anil V4.13, V = Vanguard.
# Os 8 primeiros: os de antes, na ordem de antes (ver docstring).
CAT = [
    ("A", "CAZABICHOS", "BUG CATCHER", "Bug", 1),
    ("A", "JUGON", "GAMBLER", "Normal Electric", 2),
    ("A", "NADADOR", "SWIMMER", "Water", 2),
    ("A", "MOTORISTA", "BIKER", "Poison Fire", 2),
    ("A", "CIENTIFICA", "SCIENTIST", "Electric Steel Poison", 2),
    ("A", "MONTANERO", "HIKER", "Rock Ground", 3),
    ("A", "PESCADOR", "FISHERMAN", "Water", 2),
    ("A", "ROCKETO", "ROCKET", "Poison Dark Normal", 3),
    # --- leva 82 ---
    ("V", "BUGCATCHER", "BUG MANIAC", "Bug Poison", 2),
    ("A", "NADADORA", "SWIMMER", "Water Ice", 2),
    ("A", "PESCADORA", "FISHER", "Water", 2),
    ("A", "MARINERO", "SAILOR", "Water Fighting", 2),
    ("V", "TUBER_M", "TUBER", "Water", 1),
    ("V", "TUBER_F", "TUBER", "Water", 1),
    ("V", "BEAUTY", "BEAUTY", "Water Normal Fairy", 2),
    ("V", "PARASOLLADY", "PARASOL LADY", "Water Grass", 2),
    ("V", "RUINMANIAC", "RUIN MANIAC", "Rock Ground", 2),
    ("V", "LINEBACKER", "LINEBACKER", "Rock Fighting", 2),
    ("V", "WORKER", "WORKER", "Fighting Rock Steel", 2),
    ("V", "BACKPACKER_M", "BACKPACKER", "Ground Grass", 2),
    ("V", "RANCHER", "RANCHER", "Normal Ground", 2),
    ("V", "COWGIRL", "COWGIRL", "Normal Ground", 2),
    ("A", "KARATEKA", "BLACK BELT", "Fighting", 2),
    ("V", "BATTLEGIRL", "BATTLE GIRL", "Fighting", 2),
    ("V", "STRIKER", "STRIKER", "Fighting", 2),
    ("V", "HOOPSTER", "HOOPSTER", "Fighting Normal", 2),
    ("V", "JOGGER", "JOGGER", "Fighting Normal", 2),
    ("V", "SMASHER", "SMASHER", "Fighting Normal", 2),
    ("V", "INFIELDER", "INFIELDER", "Normal Fighting", 2),
    ("V", "DANCER", "DANCER", "Fighting Fairy", 2),
    ("A", "ORNITOLOGO", "BIRD KEEPER", "Flying", 2),
    ("V", "SKYTRAINER_M", "SKY TRAINER", "Flying", 2),
    ("V", "SKYTRAINER_F", "SKY TRAINER", "Flying", 2),
    ("V", "PILOT", "PILOT", "Flying Dragon", 2),
    ("A", "CIENTIFICO", "SCIENTIST", "Electric Steel", 2),
    ("A", "MECANICO", "MECHANIC", "Steel Electric", 2),
    ("A", "MECANICA", "MECHANIC", "Steel Electric", 2),
    ("V", "GUITARIST", "GUITARIST", "Electric", 2),
    ("V", "ROCKER", "ROCKER", "Electric Poison", 2),
    ("V", "CAMERAMAN", "CAMERAMAN", "Electric Normal", 2),
    ("V", "CYCLIST_M", "CYCLIST", "Electric Steel", 2),
    ("V", "CYCLIST_F", "CYCLIST", "Normal Electric", 2),
    ("V", "POKEKID", "POKE KID", "Electric", 1),
    ("V", "SUPERNERD", "SUPER NERD", "Electric Psychic Poison", 2),
    ("V", "COLLECTOR", "COLLECTOR", "Steel Normal", 2),
    ("V", "BUTLER", "BUTLER", "Normal Steel", 2),
    ("V", "CUEBALL", "CUE BALL", "Poison Fighting", 2),
    ("V", "JANITOR", "JANITOR", "Poison", 2),
    ("A", "ROCKETA", "ROCKET", "Poison Dark Normal", 3),
    ("A", "MACARRA", "PUNK", "Dark Poison", 2),
    ("V", "ROUGHNECK", "ROUGHNECK", "Dark Poison", 2),
    ("V", "BURGLAR", "BURGLAR", "Fire Poison Dark", 2),
    ("A", "NINJA", "NINJA", "Poison Bug Dark", 2),
    ("A", "NINJAA", "NINJA", "Poison Dark", 2),
    ("A", "MATON", "THUG", "Dark Fighting", 2),
    ("V", "FIREBREATHER", "FIREBREATHER", "Fire", 2),
    ("V", "POLICEMAN", "POLICEMAN", "Fire Electric", 2),
    ("V", "WAITER", "WAITER", "Fire Water Grass", 2),
    ("V", "FURISODEGIRL", "FURISODE GIRL", "Fire Water Grass", 2),
    ("A", "MALABARISTA", "JUGGLER", "Psychic Fire", 2),
    ("V", "PSYCHIC_F", "PSYCHIC", "Psychic", 2),
    ("V", "TEACHER", "TEACHER", "Psychic Normal", 2),
    ("V", "DOCTOR", "DOCTOR", "Normal Psychic", 2),
    ("V", "CLOWN", "CLOWN", "Psychic Fairy", 2),
    ("V", "KIMONOGIRL", "KIMONO GIRL", "Psychic Fairy Fire", 2),
    ("V", "FAIRYTALEGIRL", "FAIRY TALE GIRL", "Fairy Psychic", 2),
    ("A", "MEDIUM", "CHANNELER", "Ghost Psychic", 2),
    ("A", "BRUJITA", "HEX MANIAC", "Ghost Dark", 2),
    ("A", "EXORCISTA", "EXORCIST", "Ghost", 2),
    ("V", "SAGE", "SAGE", "Ghost Grass", 2),
    ("A", "CAMPISTA", "PICNICKER", "Grass Normal", 2),
    ("A", "CAMPISTO", "CAMPER", "Grass Ground Bug", 2),
    ("A", "DAMISELA", "AROMA LADY", "Grass Fairy", 2),
    ("V", "GARDENER", "GARDENER", "Grass", 2),
    ("V", "POKEMONRANGER_M", "RANGER", "Grass Bug", 2),
    ("V", "POKEMONRANGER_F", "RANGER", "Grass Flying", 2),
    ("V", "BACKPACKER_F", "BACKPACKER", "Bug Grass", 2),
    ("V", "SKIER_M", "SKIER", "Ice", 2),
    ("V", "SKIER_F", "SKIER", "Ice", 2),
    ("V", "BOARDER", "BOARDER", "Ice", 2),
    ("A", "GUAY", "ACE TRAINER", "Dragon Steel", 3),
    ("A", "GUAYA", "ACE TRAINER", "Dragon Fairy Ice", 3),
    ("V", "DRAGONTAMER", "DRAGON TAMER", "Dragon", 3),
    ("A", "VETERANO", "VETERAN", "Dragon Steel Dark", 3),
    ("A", "VETERANA", "VETERAN", "Dragon Psychic", 3),
    ("A", "POKEMANIACO", "POKEMANIAC", "Dragon Ground", 2),
    ("A", "JOVENRICA", "LADY", "Fairy Normal", 2),
    ("V", "IDOL", "IDOL", "Fairy Normal", 2),
    ("V", "MAID", "MAID", "Fairy Normal", 2),
    ("V", "SOCIALITE", "SOCIALITE", "Fairy Normal", 2),
    ("V", "POKEFAN_F", "POKEFAN", "Fairy Normal", 2),
    ("V", "NURSE", "NURSE", "Normal Fairy", 2),
    ("V", "BAKER", "BAKER", "Normal Fairy", 2),
    ("A", "CHICO", "YOUNGSTER", "Normal", 1),
    ("A", "CHICA", "LASS", "Normal Fairy Grass", 1),
    ("A", "CABALLERO", "GENTLEMAN", "Normal Fire", 2),
    ("V", "POKEFAN_M", "POKEFAN", "Normal Electric", 2),
    ("V", "RICHBOY", "RICH BOY", "Normal Fairy", 2),
    ("V", "PAINTER", "PAINTER", "Normal", 2),
    ("V", "TOURIST_M", "TOURIST", "Normal", 2),
    ("V", "TWINS", "TWINS", "Normal Fairy", 2),
    ("V", "POKEMONBREEDER_M", "BREEDER", "Normal Grass", 2),
    ("V", "TAMER", "TAMER", "Poison Ground Normal", 2),
    ("A", "ESTUDIANTA", "SCHOOLGIRL", "Normal Grass Electric", 2),
    ("A", "FOTOGRAFA", "PHOTOGRAPHER", "Normal Electric", 2),
    ("A", "MODELO", "MODEL", "Fairy Normal", 2),
    # --- leva 92: DUAS pessoas num desenho so. Sao as que desafiam em dupla
    # (ver DUOS). Sempre no FIM: um cartao de antes continua a valer para as
    # classes que ja tinha (SdTreinador::load aceita a firma do comeco).
    ("A", "DUOCAMPISTA", "CAMPERS", "Grass Bug Ground", 2),
    ("A", "DUOLUCHA", "BODY & MIND", "Fighting Ghost Psychic", 2),
    ("A", "DUOMOTORISTA", "BIKERS", "Poison Fire", 2),
    ("A", "DUOPRISMA", "PRISM GUARDS", "Dragon Psychic", 3),
    ("V", "COOLCOUPLE", "COOL COUPLE", "Dragon Steel", 3),
    ("V", "YOUNGCOUPLE", "YOUNG COUPLE", "Normal Fairy", 2),
    ("V", "SISANDBRO", "SIS & BRO", "Water", 2),
    ("V", "CRUSHKIN", "CRUSH KIN", "Fighting Rock", 2),
    ("V", "INTERVIEWERS", "INTERVIEWERS", "Electric Normal", 2),
    ("V", "BELLEANDPA", "BELLE & PA", "Ground Normal", 2),
    ("V", "DOUBLETEAM", "DOUBLE TEAM", "Grass Flying", 2),
    ("V", "DOUBLETEAM2", "DOUBLE TEAM", "Dark Ice", 2),
    ("V", "HOOLIGANS", "HOOLIGANS", "Fire Dark", 2),
    ("V", "CRIMINALS", "CRIMINALS", "Dark Poison", 2),
]

# As classes que sao DUAS pessoas, e ate quantos bichos traz cada uma.
DUOS = {"TWINS": 1}
DUOS.update({c[1]: 2 for c in CAT[106:]})

# A reserva em flash (sem cartao): o de antes que mais se parece, pelo
# PRIMEIRO tipo. So serve para nao ficar sem desenho.
RESERVA = {"Bug": 0, "Normal": 1, "Electric": 4, "Steel": 4, "Psychic": 4,
           "Water": 2, "Ice": 2, "Poison": 3, "Fire": 3, "Rock": 5, "Ground": 5,
           "Fighting": 5, "Dark": 7, "Ghost": 7, "Grass": 0, "Fairy": 1,
           "Dragon": 5, "Flying": 6}


def fnv1a(s, h=0x811C9DC5):
    for b in s.encode("ascii"):
        h ^= b
        h = (h * 0x01000193) & 0xFFFFFFFF
    return h


def firma():
    h = 0x811C9DC5
    for _, arq, nome, _, _ in CAT:
        h = fnv1a(f"{nome}|{arq}\n", h)
    return h


def desenho(fonte, arq):
    if fonte == "A":
        im = Image.open(os.path.join(ANIL, arq + ".png")).convert("RGBA")
    else:
        im = Image.open(os.path.join(VANGUARD, arq + ".png")).convert("RGBA")
        # O de fora nao traz o estilo que o dono deu ao Anil: borde negro de 3
        # px a 160 e mais cor (gen_art.estilo_gba). Folga antes, para o borde
        # nao bater na beira do lienzo.
        f = Image.new("RGBA", (im.width + 8, im.height + 8), (0, 0, 0, 0))
        f.paste(im, (4, 4))
        im = G.estilo_gba(f, G.GBA_BORDE_160)
    im = G.mitad(im)
    x0, y0, x1, y1 = G.recorte(im)
    # A caixa da casa do ginasio cabe ate ALTO_MAX (TamaPoke.ino, GYMTR_*:
    # base a +84). So o Juggler passa (as bolinhas no ar): corta-se o que
    # sobra POR CIMA, que e ar e bolinha, nunca a cabeca de ninguem —— o
    # teste do tamanho lista quem foi cortado.
    if y1 - y0 + 1 > ALTO_MAX:
        y0 = y1 - ALTO_MAX + 1
    w, h, pal, idx = G.indexa(im, (x0, y0, x1, y1))
    return w, h, pal, G.comprimir(idx)


def main():
    assert len(CAT) <= 127, "Pet::wildTrainer e int8_t"
    vistos = set()
    for c in CAT:
        assert (c[0], c[1]) not in vistos, c
        vistos.add((c[0], c[1]))
        for t in c[3].split():
            assert t in CPP, (c, t)
        assert 1 <= c[4] <= 3, c

    # ---- a tabela ----
    L = ["// GERADO por tools/gen_treinadores.py. Nao editar a mao.",
         "// As classes de treinador e os tipos que o time de cada uma usa.",
         "// O ultimo campo: 0 = uma pessoa; senao sao DUAS, e traz ate esses bichos cada.",
         "#pragma once",
         f"#define TRAINER_COUNT {len(CAT)}",
         f"#define TRAINER_FIRMA 0x{firma():08X}u   // FNV-1a de \"NOME|arquivo\\n\", na ordem",
         "static const TrainerEntry TRAINER_TBL[TRAINER_COUNT] = {"]
    for fonte, arq, nome, tipos, time in CAT:
        m = " | ".join(f"TB({CPP[t]})" for t in tipos.split())
        L.append(f'  {{ "{nome}", {time}, {m}, "{arq}", {RESERVA[tipos.split()[0]]}, {DUOS.get(arq, 0)} }},')
    L.append("};")
    with open(os.path.join(AQUI, "..", "trainers_tbl.h"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(L) + "\n")

    # ---- o cartao: TPTR ----
    #   "TPTR" u8 ver=1 u8 n u16 0 u32 firma  u32 desloc[n]
    #   entrada: u8 indice, u8 w, u8 h, u8 0, u16 cores, u16 bytes RLE, pal, rle
    cab = b"TPTR" + bytes([1, len(CAT)]) + b"\0\0" + struct.pack("<I", firma())
    base = len(cab) + 4 * len(CAT)
    corpo, offs, maxh = bytearray(), [], 0
    for i, (fonte, arq, nome, tipos, time) in enumerate(CAT):
        w, h, pal, rle = desenho(fonte, arq)
        assert w <= 255 and h <= 255 and len(pal) <= 255, (arq, w, h, len(pal))
        maxh = max(maxh, h)
        if len(corpo) % 2:
            corpo.append(0)
        offs.append(base + len(corpo))
        corpo += bytes([i, w, h, 0]) + struct.pack("<HH", len(pal), len(rle))
        corpo += struct.pack("<%dH" % len(pal), *pal) + bytes(rle)
    out = os.path.join(AQUI, "sdcard", "por")
    os.makedirs(out, exist_ok=True)
    dados = cab + struct.pack("<%dI" % len(offs), *offs) + bytes(corpo)
    with open(os.path.join(out, "treinadores.bin"), "wb") as fh:
        fh.write(dados)
    print(f"{len(CAT)} classes, firma 0x{firma():08X}, treinadores.bin {len(dados) / 1024:.1f} KB, "
          f"alto maximo {maxh} px")


if __name__ == "__main__":
    main()
