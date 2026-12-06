# Guarda a rede Wi-Fi da casa no TamaPoke pelo cabo USB (leva 85).
#
#   python tools/wifi_usb.py            pergunta a rede e a senha (a senha nao aparece)
#   python tools/wifi_usb.py --esquece  apaga a rede guardada
#
# A senha vai direto do teclado para a placa: nao fica em arquivo, nao e
# impressa, e a placa nunca a devolve. O fuso horario vai junto, tirado do
# relogio do PC (o mesmo que a pagina de instalacao faz com o navegador).
# Nao mexe no save do bicho.
import getpass
import sys
import time

import serial
import serial.tools.list_ports as lp

ESPRESSIF = 0x303A


def acha_placa():
    p = [x for x in lp.comports() if x.vid == ESPRESSIF]
    if not p:
        sys.exit("Nenhum TamaPoke no USB. Ligue a placa (tela acesa) e tente de novo.")
    if len(p) > 1:
        sys.exit("Ha %d placas no USB (%s): deixe so uma." % (len(p), ", ".join(x.device for x in p)))
    return p[0].device


def manda(s, linha, espera=3.0):
    s.reset_input_buffer()
    s.write((linha + "\n").encode("ascii"))
    fim = time.time() + espera
    saida = []
    while time.time() < fim:
        l = s.readline().decode("utf-8", "replace").strip()
        if l == "DONE":
            break
        if l:
            saida.append(l)
    return saida


def main():
    porta = acha_placa()
    s = serial.Serial(porta, 115200, timeout=0.5)
    s.dtr = True   # sem DTR o console USB da placa fica mudo
    time.sleep(0.5)
    if "--esquece" in sys.argv:
        print("\n".join(manda(s, "WIFI ESQUECE")))
        return
    ssid = input("Nome da rede (SSID): ").strip()
    if not ssid or len(ssid.encode("utf-8")) > 32:
        sys.exit("O nome da rede tem de ter de 1 a 32 caracteres.")
    senha = getpass.getpass("Senha (vazia = rede aberta; nao aparece enquanto digita): ")
    if len(senha.encode("utf-8")) > 64:
        sys.exit("Senha com mais de 64 caracteres: o Wi-Fi nao aceita.")
    fuso = time.localtime().tm_gmtoff // 60
    print("\n".join(manda(s, "WIFI FUSO %d" % fuso)))
    hs = ssid.encode("utf-8").hex()
    hp = senha.encode("utf-8").hex() if senha else "-"
    print("\n".join(manda(s, "WIFI SET %s %s" % (hs, hp))))
    del hp, senha
    print("Esperando a placa acertar a hora (ate 30 s)...")
    for _ in range(15):
        time.sleep(2)
        r = manda(s, "WIFI")
        est = next((l for l in r if l.startswith("wifi ")), "")
        if " estado=4 " in est:
            print("Hora acertada.", est)
            return
        if any(" estado=%d " % e in est for e in (5, 6, 7)):
            nomes = {5: "a rede recusou a senha", 6: "a rede nao foi achada", 7: "o servidor de hora nao respondeu"}
            e = int(est.split("estado=")[1].split()[0])
            sys.exit("Nao deu: %s. (%s)" % (nomes[e], est))
    print("A placa ainda nao terminou. Veja em Ajustes > Wi-Fi.")


if __name__ == "__main__":
    main()
