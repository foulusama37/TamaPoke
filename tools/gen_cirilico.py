#!/usr/bin/env python3
"""As letras cirilicas da 5x7 classica, para o russo (CP866).

Por que
-------
As linguas latinas desenham com a 5x7 classica do Arduino_GFX, um byte por
letra, 6 px de avanco: a tela toda e centrada contando `strlen * 6`. O DOS
russo usava a CP866, que e a CP437 na metade de baixo e traz o cirilico na
metade de cima (0x80-0xAF = А..Я а..п, 0xE0-0xEF = р..я, 0xF0 Ё, 0xF1 ё).
Em russo, a tela desenha esses bytes com os glifos daqui (printT); todo o
resto continua a 5x7 de sempre, e nenhuma caixa se mexe.

As letras com a MESMA forma da latina (А В Е К М Н О Р С Т Х а е о р с у х)
sao copiadas da glcdfont.h; as outras estao desenhadas abaixo, 5 colunas x
8 linhas, no mesmo estilo (maiusculas nas linhas 0-6, minusculas 2-6,
descendente na 7).

  python tools/gen_cirilico.py            # escreve cirilico.h
  python tools/gen_cirilico.py --ver X.png  # e uma folha de prova
"""
import argparse
import os
import re

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GLCD = os.path.join(os.path.expanduser("~"), "OneDrive", "Documentos", "Arduino", "libraries",
                    "GFX_Library_for_Arduino", "src", "font", "glcdfont.h")

# CP866: a ordem das 66 letras
MAI = "АБВГДЕЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ"
MIN = "абвгдежзийклмнопрстуфхцчшщъыьэюя"


def cp866(ch):
    return ch.encode("cp866")[0]


# mesma forma que a latina: copia da glcdfont
IGUAL = {"А": "A", "В": "B", "Е": "E", "К": "K", "М": "M", "Н": "H", "О": "O", "Р": "P",
         "С": "C", "Т": "T", "Х": "X", "а": "a", "е": "e", "о": "o", "р": "p", "с": "c",
         "у": "y", "х": "x"}

# 8 linhas de 5; '.' apagado, '#' aceso. Linha 7 so para descendentes.
D = {}


def g(ch, *linhas):
    assert len(linhas) in (7, 8), ch
    linhas = list(linhas) + ["....."] * (8 - len(linhas))
    assert all(len(l) == 5 for l in linhas), ch
    D[ch] = linhas


# ---- maiusculas
g("Б", "#####", "#....", "#....", "####.", "#...#", "#...#", "####.")
g("Г", "#####", "#....", "#....", "#....", "#....", "#....", "#....")
g("Д", ".###.", ".#.#.", ".#.#.", ".#.#.", ".#.#.", "#####", "#...#")
g("Ё", ".#.#.", "#####", "#....", "####.", "#....", "#....", "#####")
g("Ж", "#.#.#", "#.#.#", ".###.", "..#..", ".###.", "#.#.#", "#.#.#")
g("З", ".###.", "#...#", "....#", "..##.", "....#", "#...#", ".###.")
g("И", "#...#", "#...#", "#..##", "#.#.#", "##..#", "#...#", "#...#")
g("Й", ".#.#.", "..#..", "#...#", "#..##", "#.#.#", "##..#", "#...#")
g("Л", "..###", ".#..#", ".#..#", ".#..#", ".#..#", ".#..#", "#...#")
g("П", "#####", "#...#", "#...#", "#...#", "#...#", "#...#", "#...#")
g("У", "#...#", "#...#", "#...#", ".####", "....#", "#...#", ".###.")
g("Ф", "..#..", ".###.", "#.#.#", "#.#.#", "#.#.#", ".###.", "..#..")
g("Ц", "#..#.", "#..#.", "#..#.", "#..#.", "#..#.", "#####", "....#")
g("Ч", "#...#", "#...#", "#...#", ".####", "....#", "....#", "....#")
g("Ш", "#.#.#", "#.#.#", "#.#.#", "#.#.#", "#.#.#", "#.#.#", "#####")
g("Щ", "#.#.#", "#.#.#", "#.#.#", "#.#.#", "#.#.#", "#####", "....#")
g("Ъ", "##...", ".#...", ".#...", ".###.", ".#..#", ".#..#", ".###.")
g("Ы", "#...#", "#...#", "#...#", "###.#", "#.#.#", "#.#.#", "###.#")
g("Ь", "#....", "#....", "#....", "####.", "#...#", "#...#", "####.")
g("Э", ".###.", "#...#", "....#", ".####", "....#", "#...#", ".###.")
g("Ю", "#..#.", "#.#.#", "#.#.#", "###.#", "#.#.#", "#.#.#", "#..#.")
g("Я", ".####", "#...#", "#...#", ".####", "..#.#", ".#..#", "#...#")
# ---- minusculas
g("б", ".###.", "#....", "####.", "#...#", "#...#", "#...#", ".###.")
g("в", ".....", ".....", "####.", "#...#", "####.", "#...#", "####.")
g("г", ".....", ".....", "#####", "#....", "#....", "#....", "#....")
g("д", ".....", ".....", ".###.", ".#.#.", ".#.#.", "#####", "#...#")
g("ё", ".#.#.", ".....", ".###.", "#...#", "#####", "#....", ".###.")
g("ж", ".....", ".....", "#.#.#", ".###.", "..#..", ".###.", "#.#.#")
g("з", ".....", ".....", ".###.", "#...#", "..##.", "#...#", ".###.")
g("и", ".....", ".....", "#...#", "#..##", "#.#.#", "##..#", "#...#")
g("й", ".#.#.", "..#..", "#...#", "#..##", "#.#.#", "##..#", "#...#")
g("к", ".....", ".....", "#..#.", "#.#..", "##...", "#.#..", "#..#.")
g("л", ".....", ".....", "..###", ".#..#", ".#..#", ".#..#", "#...#")
g("м", ".....", ".....", "#...#", "##.##", "#.#.#", "#...#", "#...#")
g("н", ".....", ".....", "#...#", "#...#", "#####", "#...#", "#...#")
g("п", ".....", ".....", "#####", "#...#", "#...#", "#...#", "#...#")
g("т", ".....", ".....", "#####", "..#..", "..#..", "..#..", "..#..")
g("ф", "..#..", "..#..", ".###.", "#.#.#", "#.#.#", ".###.", "..#..")
g("ц", ".....", ".....", "#..#.", "#..#.", "#..#.", "#..#.", "#####", "....#")
g("ч", ".....", ".....", "#...#", "#...#", ".####", "....#", "....#")
g("ш", ".....", ".....", "#.#.#", "#.#.#", "#.#.#", "#.#.#", "#####")
g("щ", ".....", ".....", "#.#.#", "#.#.#", "#.#.#", "#.#.#", "#####", "....#")
g("ъ", ".....", ".....", "##...", ".#...", ".###.", ".#..#", ".###.")
g("ы", ".....", ".....", "#...#", "#...#", "###.#", "#.#.#", "###.#")
g("ь", ".....", ".....", "#....", "#....", "####.", "#...#", "####.")
g("э", ".....", ".....", ".###.", "#...#", "..###", "#...#", ".###.")
g("ю", ".....", ".....", "#..#.", "#.#.#", "###.#", "#.#.#", "#..#.")
g("я", ".....", ".....", ".####", "#...#", ".####", ".#..#", "#...#")


def le_glcd():
    txt = open(GLCD, encoding="utf-8", errors="replace").read()
    corpo = txt[txt.index("{", txt.index("font[]")) + 1:]
    corpo = corpo[:corpo.index("};")]
    corpo = re.sub(r"//[^\n]*", "", corpo)
    corpo = re.sub(r"/\*.*?\*/", "", corpo, flags=re.S)
    v = [int(x, 16) for x in re.findall(r"0x[0-9A-Fa-f]{2}", corpo)]
    assert len(v) >= 256 * 5, len(v)
    return v


def colunas(ch, glcd):
    """5 bytes, coluna a coluna, bit 0 = linha de cima (como a glcdfont)."""
    if ch in IGUAL:
        c = ord(IGUAL[ch])
        return glcd[c * 5:c * 5 + 5]
    l = D[ch]
    return [sum(1 << j for j in range(8) if l[j][i] == "#") for i in range(5)]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ver", help="PNG de prova")
    a = ap.parse_args()
    glcd = le_glcd()
    letras = MAI + "Ё" + MIN + "ё"
    falta = [c for c in letras if c not in IGUAL and c not in D]
    assert not falta, falta
    # tabela por byte: 0x80..0xAF, 0xE0..0xF1 (66 letras)
    tab = {cp866(c): colunas(c, glcd) for c in letras}
    assert len(tab) == 66
    out = ["// Gerado por tools/gen_cirilico.py: NAO editar a mao.",
           "// Glifos 5x8 do cirilico na CP866, no formato da glcdfont (coluna a",
           "// coluna, bit 0 em cima). cirGlifo(b) = nullptr se o byte nao e letra.",
           "#pragma once", "#include <stdint.h>", "",
           "static const uint8_t CIR_GLIFOS[66][5] = {"]
    ordem = sorted(tab)
    for b in ordem:
        ch = bytes([b]).decode("cp866")
        out.append("  { %s },  // 0x%02X %s" % (", ".join("0x%02X" % x for x in tab[b]), b,
                                                 "U+%04X" % ord(ch)))
    out += ["};", "",
            "static inline const uint8_t *cirGlifo(uint8_t b) {",
            "  if (b >= 0x80 && b <= 0xAF) return CIR_GLIFOS[b - 0x80];",
            "  if (b >= 0xE0 && b <= 0xF1) return CIR_GLIFOS[b - 0xE0 + 48];",
            "  return nullptr;",
            "}", ""]
    open(os.path.join(RAIZ, "cirilico.h"), "w", encoding="utf-8", newline="\n").write("\n".join(out))
    print("cirilico.h: 66 glifos")

    if a.ver:
        from PIL import Image, ImageDraw
        def glifo(b):
            if b in tab:
                return tab[b]
            return glcd[b * 5:b * 5 + 5]
        frases = [
            "АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ",
            "абвгдеёжзийклмнопрстуфхцчшщъыьэюя",
            "ПИКАЧУ  БУЛЬБАЗАВР  ЧАРИЗАРД",
            "Ваш покемон проголодался!",
            "Сохранить  Отмена  Назад  OK",
            "Пикачу использует Удар молнии!",
            "Lv 25  HP 48/52  PP 15/15",
        ]
        esc, ms = 4, 8
        lin = [(f, 1) for f in frases] + [(f, 2) for f in frases[2:5]]
        W = max(len(f) * 6 * t for f, t in lin) * esc + 2 * ms
        H = sum(9 * t * esc + 6 for f, t in lin) + 2 * ms
        im = Image.new("RGB", (W, H), (12, 26, 34))
        d = ImageDraw.Draw(im)
        y = ms
        for f, t in lin:
            x = ms
            for b in f.encode("cp866"):
                col = glifo(b)
                for i in range(5):
                    for j in range(8):
                        if col[i] >> j & 1:
                            d.rectangle((x + i * t * esc, y + j * t * esc,
                                         x + (i + 1) * t * esc - 1, y + (j + 1) * t * esc - 1),
                                        fill=(235, 240, 245))
                x += 6 * t * esc
            y += 9 * t * esc + 6
        im.save(a.ver)
        print("prova:", a.ver)


if __name__ == "__main__":
    main()
