# -*- coding: utf-8 -*-
"""Monta a lista da atualizacao pelo Wi-Fi (leva 86) para uma release.

    python tools/ota_manifesto.py --tag v1.53-leva86 [--base dist/TamaPoke-sdcard-v1.51.zip]

Gera dist/ota-v<versao>/:
    ota.txt       a lista que a placa le (formato em atualiza.h)
    sd-NNN.bin    uma copia de cada arquivo do cartao que mudou
e diz quais arquivos subir na release (o firmware e o
TamaPoke-v<versao>-atualizacao.bin que a release ja tem).

A lista de SD e ACUMULADA desde o zip-base: tudo o que em tools/sdcard
difere do zip (ou nao existe nele). A placa nao baixa o que ja tem igual,
entao repetir arquivo de uma versao para a outra so custa uma linha.

So entram as pastas de recursos; o save (save/, boxes/, troca/) NUNCA.
As regras de caminho sao as MESMAS de atuCaminhoOk (atualiza.cpp): o que
a placa recusaria, a ferramenta recusa antes de publicar.
"""
import argparse
import hashlib
import os
import re
import shutil
import sys
import zipfile

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SD = os.path.join(RAIZ, "tools", "sdcard")
PASTAS = ["mons", "por", "snd", "av", "fx", "anim", "map", "bg"]   # = PASTAS_OK de atualiza.cpp
FW_MAX = 0x640000
GRANDE = 64 * 1024 * 1024   # = ATU_GRANDE
SD_MAX = 256                # = ATU_SD_MAX
RX_NOME = re.compile(r"^[A-Za-z0-9_.\-]+$")


def caminho_ok(p):
    """atuCaminhoOk, em Python."""
    if not (4 <= len(p) < 64) or not p.startswith("/") or p.endswith("/"):
        return False
    if ".." in p or "//" in p:
        return False
    if not all(c.isascii() and (c.isalnum() or c in "_.-/") for c in p[1:]):
        return False
    partes = p[1:].split("/")
    return len(partes) >= 2 and partes[0] in PASTAS


def sha(dados):
    return hashlib.sha256(dados).hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tag", required=True, help="a tag da release, ex. v1.53-leva86")
    ap.add_argument("--base", default=os.path.join(RAIZ, "dist", "TamaPoke-sdcard-v1.51.zip"))
    ap.add_argument("--fw", default=os.path.join(RAIZ, "build", "esp32.esp32.esp32s3", "TamaPoke.ino.bin"))
    a = ap.parse_args()

    ver = re.search(r'#define\s+FW_VERSION\s+"([^"]+)"',
                    open(os.path.join(RAIZ, "TamaPoke.ino"), encoding="utf-8").read()).group(1)
    if not re.fullmatch(r"[0-9][0-9.]{0,10}", ver):
        sys.exit("FW_VERSION estranha: %r" % ver)
    if not RX_NOME.match(a.tag) or len(a.tag) >= 40:
        sys.exit("tag invalida para a placa: %r" % a.tag)

    fw = open(a.fw, "rb").read()
    if not (0 < len(fw) <= FW_MAX) or fw[0] != 0xE9:
        sys.exit("o firmware nao parece uma imagem de app ESP32 (ou nao cabe): %s" % a.fw)
    fw_asset = "TamaPoke-v%s-atualizacao.bin" % ver

    # o que o zip-base tem (o cartao de quem extraiu o pacote)
    base = {}
    with zipfile.ZipFile(a.base) as z:
        for info in z.infolist():
            if info.is_dir():
                continue
            nome = "/" + info.filename.replace("\\", "/").lstrip("/")
            base[nome] = sha(z.read(info))

    mudou = []
    for pasta in PASTAS:
        raiz = os.path.join(SD, pasta)
        for dp, _, fs in os.walk(raiz):
            for f in sorted(fs):
                full = os.path.join(dp, f)
                cam = "/" + os.path.relpath(full, SD).replace("\\", "/")
                dados = open(full, "rb").read()
                if base.get(cam) == sha(dados):
                    continue
                if not caminho_ok(cam):
                    sys.exit("caminho que a placa recusaria: %s" % cam)
                mudou.append((cam, full, len(dados), sha(dados)))
    mudou.sort()
    if len(mudou) > SD_MAX:
        sys.exit("%d arquivos mudaram (maximo %d): esta versao vai so pelo zip" % (len(mudou), SD_MAX))
    total = sum(m[2] for m in mudou)

    saida = os.path.join(RAIZ, "dist", "ota-v%s" % ver)
    if os.path.isdir(saida):
        shutil.rmtree(saida)
    os.makedirs(saida)
    linhas = ["TPOTA 1", "versao " + ver, "tag " + a.tag,
              "fw %s %d %s" % (fw_asset, len(fw), sha(fw))]
    for i, (cam, full, tam, h) in enumerate(mudou):
        asset = "sd-%03d.bin" % i
        shutil.copyfile(full, os.path.join(saida, asset))
        linhas.append("sd %s %s %d %s" % (asset, cam, tam, h))
    linhas.append("fim")
    txt = "\n".join(linhas) + "\n"
    if len(txt.encode()) >= 32768:
        sys.exit("ota.txt passou de 32 KB")
    open(os.path.join(saida, "ota.txt"), "w", encoding="ascii", newline="\n").write(txt)

    # confere: as copias batem com a lista
    for i, (cam, full, tam, h) in enumerate(mudou):
        d = open(os.path.join(saida, "sd-%03d.bin" % i), "rb").read()
        assert len(d) == tam and sha(d) == h, cam
    print("versao %s, tag %s" % (ver, a.tag))
    print("firmware: %s (%d bytes)" % (fw_asset, len(fw)))
    print("cartao: %d arquivo(s), %.1f MB%s" % (len(mudou), total / 1048576.0,
                                                "  ** MAIS QUE 64 MB: a placa vai mandar usar o zip **"
                                                if total > GRANDE else ""))
    for cam, _, tam, _ in mudou[:20]:
        print("   ", cam, tam)
    if len(mudou) > 20:
        print("    ... e mais %d" % (len(mudou) - 20))
    print("subir na release:", "ota.txt", fw_asset, *["sd-%03d.bin" % i for i in range(len(mudou))])
    print("pasta:", saida)
    # A release Latest tem de servir a quem instala pela PRIMEIRA vez: sem o zip
    # o jogo liga com graficos basicos (faltou da v1.52 a v1.56).
    for nome in ("TamaPoke-sdcard-v%s.zip" % ver, "TamaPoke-v%s-instalacao-completa.bin" % ver):
        ha = os.path.exists(os.path.join(RAIZ, "dist", nome))
        print("subir TAMBEM, sempre:", nome, "" if ha else "<-- FALTA em dist/ (pack_sdcard_zip.py / merged.bin)")


if __name__ == "__main__":
    main()
