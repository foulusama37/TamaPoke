#!/usr/bin/env python3
"""A arte e a tabela da MINERACAO -> mina_art.h (leva 96).

    python tools/gen_mina.py

Vem do minijogo de mineracao do Anil (Graphics/UI/Mining e a classe
MiningGameScene dos scripts): so os itens que existem na nossa ITEM_TBL, mais
o Fragmento Mega (o desenho do Comet Shard, que nao temos). A folha do Anil
esta em dobro: guarda-se metade e desenha-se x2.
"""
import os
import re
import zlib

from PIL import Image

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(AQUI)
ANIL = r'W:/Users/foulu/Downloads/Pokemon Anil V4.13'
PASTA = ANIL + '/Graphics/UI/Mining/'
FRAGMENTO, PESO_FRAGMENTO = 'COMETSHARD', 150


def script():
    d = open(ANIL + '/Data/Scripts.rxdata', 'rb').read()
    i = 0
    while True:
        i = d.find(b'x\x9c', i)
        if i < 0:
            raise SystemExit('nao achei MiningGameScene')
        try:
            o = zlib.decompressobj()
            t = o.decompress(d[i:])
        except zlib.error:
            i += 2
            continue
        if b'class MiningGameScene' in t:
            return t.decode('utf-8', 'replace')
        i += max(2, len(d[i:]) - len(o.unused_data))


def arte(nome, im):
    """Art: paleta RGB565 + pares (repeticoes, indice); 255 = transparente."""
    im = im.convert('RGBA')
    assert im.width < 256 and im.height < 256, nome
    pal, idx = [], []
    for r, g, b, a in im.get_flattened_data() if hasattr(im, 'get_flattened_data') else im.getdata():
        if a < 128:
            idx.append(255)
            continue
        c = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
        if c not in pal:
            pal.append(c)
        idx.append(pal.index(c))
    assert len(pal) < 255, nome
    rle, k = [], 0
    while k < len(idx):
        n = 1
        while k + n < len(idx) and idx[k + n] == idx[k] and n < 255:
            n += 1
        rle += [n, idx[k]]
        k += n
    assert len(rle) < 65536, nome
    s = 'static const uint16_t %s_PAL[] = { %s };\n' % (nome, ', '.join('0x%04X' % c for c in pal))
    s += 'static const uint8_t %s_RLE[] = {\n' % nome
    for k in range(0, len(rle), 24):
        s += '  ' + ', '.join(map(str, rle[k:k + 24])) + ',\n'
    s += '};\nstatic const Art %s = { %d, %d, %s_PAL, %s_RLE, %d };\n\n' % (
        nome, im.width, im.height, nome, nome, len(rle))
    return s


def folha(nome):
    im = Image.open(PASTA + nome + '.png').convert('RGBA')
    return im.resize((im.width // 2, im.height // 2), Image.NEAREST)


def bits(txt):
    v = 0
    for k, c in enumerate(x.strip() for x in txt.split(',')):
        if c == '1':
            v |= 1 << k
    return v


def main():
    s = script()
    b = s[s.index('ITEMS = ['):s.index('IRON = [')]
    itens = re.findall(r'^\s*\[:(\w+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*\[([01, ]+)\]\]', b, re.M)
    b = s[s.index('IRON = ['):]
    ferros = re.findall(r'^\s*\[(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*\[([01, ]+)\]\]', b[:b.index('def ')], re.M)
    tab = re.findall(r'^  \{ "[^"]*",[^\n]*pbs:(\w+)', open(os.path.join(RAIZ, 'items.h'), encoding='latin-1').read(), re.M)
    out = ['// GENERADO por tools/gen_mina.py (arte e regras do Anil) - no editar.\n',
           '#pragma once\n#include <stdint.h>\n#include "art_def.h"\n\n']
    fi, linhas = folha('items'), []
    for k, (nome, peso, gx, gy, w, h, pat) in enumerate(itens):
        if nome == FRAGMENTO:
            iid, peso = 0, PESO_FRAGMENTO
        elif nome in tab:
            iid = tab.index(nome) + 1           # 0 = nada
        else:
            continue
        gx, gy, w, h = int(gx), int(gy), int(w), int(h)
        assert len(pat.split(',')) == w * h, nome
        out.append(arte('MN_I%d' % len(linhas), fi.crop((gx * 16, gy * 16, (gx + w) * 16, (gy + h) * 16))))
        linhas.append('  { %3d, %3d, %d, %d, 0x%07X, &MN_I%d },  // %s\n' % (iid, int(peso), w, h, bits(pat), len(linhas), nome))
    fe, lf = folha('irons'), []
    for gx, gy, w, h, pat in ferros:
        gx, gy, w, h = map(int, (gx, gy, w, h))
        assert len(pat.split(',')) == w * h
        out.append(arte('MN_F%d' % len(lf), fe.crop((gx * 16, gy * 16, (gx + w) * 16, (gy + h) * 16))))
        lf.append('  { 0, 1, %d, %d, 0x%07X, &MN_F%d },\n' % (w, h, bits(pat), len(lf)))
    bg, cr, ti, to, hi = folha('bg'), folha('cracks'), folha('tiles'), folha('tools'), folha('hits')
    out.append(arte('MN_FUNDO', bg.crop((0, 33, 160, 161))))
    out.append(arte('MN_FAIXA', bg.crop((0, 4, 200, 30))))
    out.append(arte('MN_RACHA0', cr.crop((0, 0, 24, 26))))
    for k in range(1, 7):
        out.append(arte('MN_RACHA%d' % k, cr.crop((0, 26 * k, 48, 26 * k + 26))))
    out.append('static const Art *const MN_RACHA[7] = { %s };\n' % ', '.join('&MN_RACHA%d' % k for k in range(7)))
    for k in range(6):
        out.append(arte('MN_TERRA%d' % (k + 1), ti.crop((0, 16 * k, 16, 16 * k + 16))))
    out.append('static const Art *const MN_TERRA[7] = { nullptr, %s };\n' % ', '.join('&MN_TERRA%d' % (k + 1) for k in range(6)))
    for m in range(2):
        for p in range(2):
            out.append(arte('MN_FERRAM%d%d' % (m, p), to.crop((48 * p, 48 * m, 48 * p + 48, 48 * m + 48))))
    out.append('// [picareta/marreta][em pe / batendo]\nstatic const Art *const MN_FERRAM[2][2] = { { &MN_FERRAM00, &MN_FERRAM01 }, { &MN_FERRAM10, &MN_FERRAM11 } };\n')
    for k in range(3):
        out.append(arte('MN_FAISCA%d' % k, hi.crop((80 * k, 0, 80 * k + 80, 80))))
    out.append('// picareta, marreta, ferro\nstatic const Art *const MN_FAISCA[3] = { &MN_FAISCA0, &MN_FAISCA1, &MN_FAISCA2 };\n\n')
    out.append('// `id` = ITEM_TBL; 0 = o Fragmento Mega. `pat` = as celas ocupadas, bit 0 em cima a esquerda.\n'
               'struct MinaCoisa { uint8_t id, peso, w, h; uint32_t pat; const Art *art; };\n')
    out.append('#define MINA_COISAS %d\nstatic const MinaCoisa MINA_TBL[MINA_COISAS] = {\n%s};\n' % (len(linhas), ''.join(linhas)))
    out.append('#define MINA_FERROS %d\nstatic const MinaCoisa MINA_FERRO[MINA_FERROS] = {\n%s};\n' % (len(lf), ''.join(lf)))
    txt = ''.join(out)
    open(os.path.join(RAIZ, 'mina_art.h'), 'w', encoding='utf-8', newline='\n').write(txt)
    print('mina_art.h: %d itens, %d ferros, %d KB na flash' % (len(linhas), len(lf), sum(
        len(x.split(',')) for x in re.findall(r'_RLE\[\] = \{([^}]*)\}', txt)) // 1024))


if __name__ == '__main__':
    main()
