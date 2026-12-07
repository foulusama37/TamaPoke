#!/usr/bin/env python3
"""Escreve tools/dex_names_ru.py: os nomes OFICIAIS russos das especies.

Fonte: Bulbapedia, "List of Russian Pokemon names" (os nomes do GO, UNITE,
TCG e anime russos), conferida contra o Pokemon GO 2025-01 (999 de 1008
iguais; as 9 diferencas sao erros de digitacao do GO, com O latino no meio
do cirilico) e contra o PokeRogue (11 diferencas). #1009 e #1010 nao tem
nome oficial: ficam os da traducao da comunidade.

  python tools/gen_names_ru.py _claude_scratch/ru_fontes/especies_ru_1-1025.csv

Os nomes saem em MAIUSCULAS (como FR/DE) e com ate 12 letras
(cp866_ru.encurta). A tabela e so dados; o dex.h vem de tools/gen_dex.py.
"""
import csv
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from cp866_ru import cp866, encurta


def main():
    src = sys.argv[1]
    linhas = list(csv.DictReader(open(src, encoding='utf-8')))
    assert len(linhas) == 1025, len(linhas)
    out = ['# -*- coding: utf-8 -*-',
           '"""GERADO por tools/gen_names_ru.py - nao editar a mao.',
           '',
           'Nome oficial russo de cada especie (maiusculas, ate 12 letras).',
           '"""',
           '',
           'NAMES_RU = {']
    curtos = []
    for r in linhas:
        n = int(r['dex'])
        nome = r['chosen'].strip()
        if not nome:
            continue
        cur = encurta(nome)
        cp866(cur)   # falha aqui se sobrar letra sem glifo
        if cur != nome.upper():
            curtos.append((n, nome, cur))
        out.append('    %d: %r,' % (n, cur))
    out.append('}')
    dst = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'dex_names_ru.py')
    open(dst, 'w', encoding='utf-8', newline='\n').write('\n'.join(out) + '\n')
    sys.stdout.reconfigure(encoding='utf-8')
    print('dex_names_ru.py: %d nomes, %d abreviados' % (len(out) - 7, len(curtos)))
    for n, a, b in curtos:
        print('  #%d %s -> %s' % (n, a, b))


if __name__ == '__main__':
    main()
