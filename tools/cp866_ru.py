# -*- coding: utf-8 -*-
"""O russo no firmware: literais C em CP866 + os nomes oficiais dos tipos.

A 5x7 classica desenha um byte por letra (CP437); em russo a metade de
cima vira o cirilico da CP866 (ver tools/gen_cirilico.py e printT). Os
textos russos ficam em UTF-8 nos .py e viram octal CP866 nos .h/.cpp.

Os 'nomes oficiais' dos tipos sao os do Pokemon GO em russo (o unico jogo
traduzido oficialmente), arquivo de 2025-01 do PokeMiners/pogo_assets.
"""
import re

# na ordem dos T_* (o 0 e T_NONE), como tools/type_names.py
TYPE_NAMES_RU = ['---', 'ОБЫЧНЫЙ', 'БОЕВОЙ', 'ЛЕТАЮЩИЙ', 'ЯД', 'ЗЕМЛЯ', 'КАМЕНЬ',
                 'НАСЕКОМОЕ', 'ПРИВИДЕНИЕ', 'ОГОНЬ', 'ВОДА', 'ТРАВА', 'ЭЛЕКТРО',
                 'ПСИХО', 'ЛЁД', 'ДРАКОН', 'ТЁМНЫЙ', 'СТАЛЬ', 'ФЕЯ']

# simbolos que a CP866 nao tem e a 5x7 classica tem nos codigos baixos
_TROCA = {'♀': '\x0c', '♂': '\x0b', '’': "'", '–': '-', '—': '-', '«': '"', '»': '"',
          '…': '...', 'é': 'e'}


def cp866(s):
    """bytes CP866 do texto (falha alto se sobrar letra sem glifo)."""
    s = ''.join(_TROCA.get(c, c) for c in s)
    return s.encode('cp866')


def literal_c(s):
    """'"..."' em C: ASCII como e, o resto em octal (3 digitos sempre:
    um digito colado depois de um octal curto mudaria o byte)."""
    out = []
    for b in cp866(s):
        if b in (34, 92):
            out.append('\\' + chr(b))
        elif 32 <= b < 127:
            out.append(chr(b))
        elif b == 10:
            out.append('\\n')
        else:
            out.append('\\%03o' % b)
    return '"' + ''.join(out) + '"'


def maiuscula(s):
    return s.upper()


MAX_NOME = 12   # o maior nome de especie de qualquer lingua (THEFFROYABLE)


def encurta(nome):
    """Nome de especie em ate 12 letras: os paradoxos (ЖЕЛЕЗНЫЕ ГУСЕНИЦЫ)
    abreviam a primeira palavra (ЖЕЛ.ГУСЕНИЦЫ)."""
    nome = nome.upper()
    if len(nome) <= MAX_NOME or ' ' not in nome:
        return nome
    a, b = nome.split(' ', 1)
    if a.startswith('ЖЕЛЕЗН'):
        a = 'ЖЕЛ'
    else:
        k = max(3, MAX_NOME - 1 - len(b))
        a = a[:k]
        # nao terminar a abreviacao numa vogal (ВОЛНИ. -> ВОЛН.)
        while len(a) > 3 and a[-1] in 'АЕЁИОУЫЭЮЯЬЪЙ':
            a = a[:-1]
    r = a + '.' + b
    assert len(r) <= MAX_NOME, r
    return r


if __name__ == '__main__':
    import sys
    sys.stdout.reconfigure(encoding='utf-8')
    for n in ('Железные Гусеницы', 'Великий Бивень', 'Пронзающее Пламя', 'Яростная Молния',
              'Фералигейтор', 'Нидоран♀'):
        print(n, '->', encurta(n), literal_c(encurta(n)))
    assert re.match(r'^"[ -~]*"$', literal_c('ПИКАЧУ'))
