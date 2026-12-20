# -*- coding: utf-8 -*-
"""A cara de TONTO (Dizzy do SpriteCollab) -> /por/tonto.bin (leva 95).

    python tools/gen_tonto.py G:/SpriteCollab/repo

Arquivo SEPARADO do por.bin de proposito: la o numero de estados faz parte
da assinatura, e um estado a mais deixaria sem NENHUM retrato quem atualiza
o firmware pelo cabo sem trocar o cartao. Sem este, so o tonto cai na cara
de dor (POR_SEM_PS).

Quem nao tem Dizzy fica com deslocamento 0: aqui nao ha rede, quem decide o
que mostrar no lugar e o firmware. O shiny sem Dizzy proprio tambem, para
nao sair a cara na cor errada.

    "TPTO"  u8 ver=1  u8 0  u16 especies  u32 off[(especies + 1) * 2]
    entrada: u16 dex  u8 shiny  u8 0  u8 w, h, nPal, 0  u16 nRle  u16 0
             paleta, RLE
A entrada diz de quem e: indice deslocado nao mostra o vizinho.
"""
import os
import struct
import sys

from gen_retratos import dex_count, pastas_da_especie, pedazo, SALIDA


def main():
    if len(sys.argv) < 2:
        sys.exit("uso: python tools/gen_tonto.py <carpeta do repo>")
    base = os.path.join(sys.argv[1], "portrait")
    if not os.path.isdir(base):
        sys.exit("nao vejo " + base)
    n = dex_count()
    offs = [0] * ((n + 1) * 2)
    blob = bytearray()
    ini = 8 + 4 * len(offs)
    conta = [0, 0]
    for d in range(1, n + 1):
        c = os.path.join(base, "%04d" % d)
        if not os.path.isdir(c):
            continue
        for sh, pastas in enumerate(pastas_da_especie(c)):
            p = next((q for q in (os.path.join(x, "Dizzy.png") for x in pastas)
                      if os.path.exists(q)), None)
            if not p:
                continue
            w, h, pal, rle = pedazo(p)
            rle = bytes(rle)
            offs[d * 2 + sh] = ini + len(blob)
            blob += struct.pack("<HBBBBBBHH", d, sh, 0, w, h, len(pal), 0, len(rle), 0)
            blob += struct.pack("<%dH" % len(pal), *pal) + rle
            if len(rle) % 2:
                blob.append(0)
            conta[sh] += 1
    out = b"TPTO" + struct.pack("<BBH", 1, 0, n) + struct.pack("<%dI" % len(offs), *offs) + bytes(blob)
    with open(os.path.join(SALIDA, "tonto.bin"), "wb") as f:
        f.write(out)
    print("/por/tonto.bin: %.2f MB, %d normais + %d shiny de %d" % (len(out) / 1048576.0, conta[0], conta[1], n))


if __name__ == "__main__":
    main()
