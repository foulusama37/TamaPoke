// Leva 86: atualizar pelo Wi-Fi sem ficar pela metade (atualiza.cpp).
//
// O que importa provar aqui e o que o dono perguntou: "e se a versao
// precisar de arquivos no SD tambem, como vai atualizar pela metade?".
// Cada teste monta uma "release" e um "cartao" em pastas do PC e roda o
// codigo da placa contra elas: a rede cai no meio, um arquivo vem
// estragado, a luz cai no meio da arrumacao, a versao nova nao pega e o
// bootloader volta. Em todos, o cartao termina OU todo velho OU todo novo,
// e o save nunca e tocado.
#include "framework.h"
#include "shim/Arduino.h"
#include <FS.h>
#include <Preferences.h>
#include <SD_MMC.h>

#include "../atualiza.h"
#include "../sha256.h"

#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace fsys = std::filesystem;

static std::string sha85(const std::string &s) {
  Sha256 h;
  h.inicia();
  h.soma((const uint8_t *)s.data(), s.size());
  uint8_t d[32];
  h.fim(d);
  char x[65];
  sha256Hex(d, x);
  return x;
}

TEST(atu86, sha256_bate_com_os_vetores_do_padrao) {
  CHECK_STREQ(sha85("").c_str(), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
  CHECK_STREQ(sha85("abc").c_str(), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  CHECK_STREQ(sha85("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq").c_str(),
              "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
  // um milhao de 'a', em pedacos tortos (o download chega assim)
  Sha256 h;
  h.inicia();
  std::string a(1000000, 'a');
  size_t i = 0, passo = 1;
  while (i < a.size()) {
    size_t k = std::min(passo, a.size() - i);
    h.soma((const uint8_t *)a.data() + i, k);
    i += k;
    passo = passo * 3 % 4099 + 1;
  }
  uint8_t d[32];
  h.fim(d);
  char x[65];
  sha256Hex(d, x);
  CHECK_STREQ(x, "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
}

TEST(atu86, versoes_e_caminhos) {
  CHECK(atuComparaVersao("1.53", "1.52") > 0);
  CHECK(atuComparaVersao("1.9", "1.53") < 0);    // numeros, nao texto
  CHECK(atuComparaVersao("2.0", "1.99") > 0);
  CHECK(atuComparaVersao("2.01", "2.0") > 0);   // a v2.01 (leva 102) chega a quem tem a 2.0
  CHECK(atuComparaVersao("1.52", "1.52") == 0);
  CHECK(atuComparaVersao("1.52.1", "1.52") > 0);
  for (const char *ok : { "/anim/a123.bin", "/mons/p001.bin", "/fx/fx.bin", "/snd/golpes.txt", "/por/x/y.bin" })
    CHECK_MSG(atuCaminhoOk(ok), std::string("devia aceitar ") + ok);
  for (const char *mal : { "/save/pet.bin", "/boxes/b01.bin", "/troca/diario.bin", "/upd/000.bin",
                           "/anim/../save/pet.bin", "anim/a.bin", "/anim/", "/a.bin", "/anim//a.bin",
                           "/anim/a b.bin", "/ANIM/a.bin",
                           "/anim/aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa.bin" })
    CHECK_MSG(!atuCaminhoOk(mal), std::string("devia recusar ") + mal);
}

static const char *SHA0 = "0000000000000000000000000000000000000000000000000000000000000000";

static bool lista86(const std::string &t) {
  static AtuLista m;
  return atuLeLista(t.c_str(), t.size(), &m);
}

TEST(atu86, a_lista_da_release_so_vale_inteira) {
  std::string cab = "TPOTA 1\nversao 1.53\ntag v1.53-leva86\nfw fw.bin 1000 " + std::string(SHA0) + "\n";
  static AtuLista m;
  std::string boa = cab + "sd sd-000.bin /anim/a.bin 10 " + SHA0 + "\ndel /bg/velho.bin\nfim\n";
  CHECK(atuLeLista(boa.c_str(), boa.size(), &m));
  CHECK_STREQ(m.versao, "1.53");
  CHECK_STREQ(m.tag, "v1.53-leva86");
  CHECK_EQ(m.n, 2);
  CHECK_EQ(m.fwTam, 1000u);
  CHECK_STREQ(m.arq[1].asset, "");   // del
  // \r\n do Windows e palavra de versao futura: passam
  std::string crlf = "TPOTA 1\r\nversao 1.53\r\ntag t\r\nfw fw.bin 1 " + std::string(SHA0) + "\r\nnovidade x y\r\nfim\r\n";
  CHECK(lista86(crlf));
  CHECK_MSG(!lista86(cab), "sem 'fim' a lista veio cortada");
  CHECK_MSG(!lista86(cab + "fim\nsd sd-0.bin /anim/a.bin 1 " + SHA0 + "\n"), "nada depois do fim");
  CHECK_MSG(!lista86(cab + "sd sd-0.bin /save/pet.bin 10 " + SHA0 + "\nfim\n"), "o save nunca");
  CHECK_MSG(!lista86(cab + "del /boxes/b01.bin\nfim\n"), "nem apagar caixa");
  CHECK_MSG(!lista86(cab + "sd a.bin /anim/a.bin 1 " + SHA0 + "\nsd b.bin /anim/a.bin 1 " + SHA0 + "\nfim\n"),
            "o mesmo arquivo duas vezes");
  CHECK_MSG(!lista86("TPOTA 1\nversao 1.53\ntag t\nfw fw.bin 99999999 " + std::string(SHA0) + "\nfim\n"),
            "firmware maior que o espaco de app");
  CHECK_MSG(!lista86("TPOTA 1\nversao 1.x\ntag t\nfw fw.bin 1 " + std::string(SHA0) + "\nfim\n"), "versao torta");
  CHECK_MSG(!lista86("TPOTA 1\nversao 1.53\ntag t\nfim\n"), "sem firmware");
  CHECK_MSG(!lista86("<html>404</html>"), "uma pagina de erro nao e lista");
  CHECK_MSG(!lista86(cab + "sd sd-0.bin /anim/a.bin 10 abc\nfim\n"), "sha curto");
}

// ---------------------------------------------------------------- cenario
// Uma release (pasta rel/) e um cartao (pasta sd/) de mentira.
struct Cena86 {
  std::string raiz, rel, sd;
  std::vector<std::string> linhas;   // as linhas sd/del do ota.txt
  std::string versao = "1.53";
  std::string fw;

  explicit Cena86(const char *nome) {
    raiz = std::string("build/atu86/") + nome;
    std::error_code ec;
    fsys::remove_all(raiz, ec);
    rel = raiz + "/rel";
    sd = raiz + "/sd";
    fsys::create_directories(rel);
    fsys::create_directories(sd);
    mockSdRoot(sd.c_str());
    SD_MMC.usadoSim = 64ULL * 1024 * 1024;
    atuFantasma(rel.c_str());
    atuFantasmaFalha(0, 0);
    atuFantasmaCorte(-1);
    Preferences p;
    p.begin("atu", false);
    p.remove("nova");
    p.remove("bytes");
    p.end();
    // o firmware: 50 KB que nao se repetem
    for (int i = 0; i < 50000; i++) fw.push_back((char)(i * 7 + i / 251));
  }
  ~Cena86() {
    mockSdRoot("../tools/sdcard");   // devolve a tarjeta das outras suites
    SD_MMC.usadoSim = 64ULL * 1024 * 1024;
    atuFantasma("");
    atuFantasmaFalha(0, 0);
    atuFantasmaCorte(-1);
  }
  static void escreve(const std::string &p, const std::string &c) {
    fsys::create_directories(fsys::path(p).parent_path());
    std::ofstream o(p, std::ios::binary);
    o << c;
  }
  void noCartao(const std::string &cam, const std::string &c) { escreve(sd + cam, c); }
  std::string doCartao(const std::string &cam) const {
    std::ifstream i(sd + cam, std::ios::binary);
    if (!i) return "<nao existe>";
    std::stringstream s;
    s << i.rdbuf();
    return s.str();
  }
  bool temNoCartao(const std::string &cam) const { return fsys::exists(sd + cam); }
  void naRelease(const std::string &asset, const std::string &cam, const std::string &c) {
    escreve(rel + "/" + asset, c);
    linhas.push_back("sd " + asset + " " + cam + " " + std::to_string(c.size()) + " " + sha85(c));
  }
  void apagaNaRelease(const std::string &cam) { linhas.push_back("del " + cam); }
  void publica() {
    escreve(rel + "/fw.bin", fw);
    std::string t = "TPOTA 1\nversao " + versao + "\ntag v" + versao + "-teste\nfw fw.bin " +
                    std::to_string(fw.size()) + " " + sha85(fw) + "\n";
    for (auto &l : linhas) t += l + "\n";
    t += "fim\n";
    escreve(rel + "/ota.txt", t);
  }
  AtuRes roda(AtuTrabalho t) {
    CHECK(atuTrabalhoComeca(t));
    AtuRes r = ATU_ERRO_REDE;
    CHECK(atuTrabalhoAcabou(&r));
    return r;
  }
};

// o cartao de sempre dos testes: um que muda, um igual, um novo, um que sai
static void cartaoPadrao86(Cena86 &c) {
  c.noCartao("/anim/a.bin", "velho-a");
  c.noCartao("/anim/b.bin", "igual-b");
  c.noCartao("/bg/d.bin", "apaga-me");
  c.noCartao("/save/pet.bin", "O SAVE");
  c.noCartao("/boxes/b01.bin", "AS CAIXAS");
  c.naRelease("sd-000.bin", "/anim/a.bin", "novo-a!");
  c.naRelease("sd-001.bin", "/anim/b.bin", "igual-b");
  c.naRelease("sd-002.bin", "/mons/novo/c.bin", "novo-c, numa pasta que nem existe");
  c.apagaNaRelease("/bg/d.bin");
  c.publica();
}

static void tudoVelho86(Cena86 &c, const char *onde) {
  std::string o = std::string(" (") + onde + ")";
  CHECK_MSG(c.doCartao("/anim/a.bin") == "velho-a", "a.bin" + o + ": " + c.doCartao("/anim/a.bin"));
  CHECK_MSG(c.doCartao("/anim/b.bin") == "igual-b", "b.bin" + o);
  CHECK_MSG(!c.temNoCartao("/mons/novo/c.bin"), "c.bin nao devia existir" + o);
  CHECK_MSG(c.doCartao("/bg/d.bin") == "apaga-me", "d.bin" + o);
  CHECK_MSG(c.doCartao("/save/pet.bin") == "O SAVE" && c.doCartao("/boxes/b01.bin") == "AS CAIXAS",
            "o save" + o);
}

static void tudoNovo86(Cena86 &c, const char *onde) {
  std::string o = std::string(" (") + onde + ")";
  CHECK_MSG(c.doCartao("/anim/a.bin") == "novo-a!", "a.bin" + o + ": " + c.doCartao("/anim/a.bin"));
  CHECK_MSG(c.doCartao("/anim/b.bin") == "igual-b", "b.bin" + o);
  CHECK_MSG(c.doCartao("/mons/novo/c.bin") == "novo-c, numa pasta que nem existe", "c.bin" + o);
  CHECK_MSG(!c.temNoCartao("/bg/d.bin"), "d.bin devia ter saido" + o);
  CHECK_MSG(c.doCartao("/save/pet.bin") == "O SAVE" && c.doCartao("/boxes/b01.bin") == "AS CAIXAS",
            "o save" + o);
}

TEST(atu86, instala_baixa_tudo_antes_e_so_arruma_no_arranque_novo) {
  Cena86 c("inteira");
  cartaoPadrao86(c);
  atuInicia("1.52", true);
  CHECK_EQ(c.roda(ATU_T_CHECA), ATU_OK);
  CHECK_MSG(atuDisponivel(), "a checagem tem de achar a 1.53");
  CHECK_STREQ(atuVersaoNova(), "1.53");
  atuInicia("1.52", true);   // reinicia: o aviso continua (NVS)
  CHECK_MSG(atuDisponivel(), "o aviso de versao nova tem de sobreviver ao reinicio");

  CHECK_EQ(c.roda(ATU_T_INSTALA), ATU_OK);
  CHECK_MSG(atuInstalada(), "instalou: falta so reiniciar");
  CHECK_MSG(atuFantasmaFwTrocou(), "o arranque tem de ir para o firmware novo");
  CHECK_EQ(atuFantasmaFwBytes(), (uint32_t)c.fw.size());
  // o que e igual nao se baixa: 2 arquivos do SD + o firmware
  CHECK_EQ((int)atuProgresso()->narq, 3);
  CHECK_EQ(atuProgresso()->feitos,
           (uint32_t)(strlen("novo-a!") + strlen("novo-c, numa pasta que nem existe") + c.fw.size()));
  CHECK_MSG(!c.temNoCartao("/upd/001.bin"), "o igual nao devia ter sido baixado");
  // a versao velha ainda esta rodando: NADA no lugar mudou
  tudoVelho86(c, "antes de reiniciar");
  CHECK(c.temNoCartao("/upd/pendente.txt"));

  atuInicia("1.53", true);   // o arranque da versao nova
  tudoNovo86(c, "arranque da 1.53");
  CHECK_MSG(!atuDisponivel(), "na 1.53 nao ha mais aviso");
  CHECK(c.temNoCartao("/upd/aplicada.txt"));
  atuTick(16000);            // rodou 15 s: dada por boa
  CHECK_MSG(!c.temNoCartao("/upd"), "depois de confirmada, /upd sai inteiro");
  tudoNovo86(c, "confirmada");
}

TEST(atu86, a_rede_cai_no_meio_e_nada_muda_e_a_volta_continua) {
  Cena86 c("rede_cai");
  cartaoPadrao86(c);
  atuInicia("1.52", true);
  // abre 1 = ota.txt, 2 = sd-000, 3 = sd-002: cai no meio do terceiro
  atuFantasmaFalha(3, 5);
  CHECK_EQ(c.roda(ATU_T_INSTALA), ATU_ERRO_REDE);
  CHECK_MSG(!atuFantasmaFwTrocou() && !atuInstalada(), "com a rede caida nao pode trocar o arranque");
  CHECK_MSG(!c.temNoCartao("/upd/pendente.txt"), "sem lista do que mover");
  tudoVelho86(c, "rede caiu");
  atuInicia("1.52", true);   // e reiniciar nao muda nada
  tudoVelho86(c, "reiniciou depois da queda");
  // de novo, sem queda: o que ja tinha chegado inteiro nao vem outra vez
  atuFantasmaFalha(0, 0);
  CHECK_EQ(c.roda(ATU_T_INSTALA), ATU_OK);
  CHECK_EQ((int)atuProgresso()->narq, 2);   // sd-002 + firmware
  atuInicia("1.53", true);
  tudoNovo86(c, "segunda tentativa");
}

TEST(atu86, arquivo_estragado_nao_passa) {
  Cena86 c("estragado");
  cartaoPadrao86(c);
  // depois de publicada, alguem troca um byte do arquivo
  Cena86::escreve(c.rel + "/sd-002.bin", "novo-c, numa pasta que nem existE");
  atuInicia("1.52", true);
  CHECK_EQ(c.roda(ATU_T_INSTALA), ATU_ERRO_ARQUIVO);
  CHECK_MSG(!atuFantasmaFwTrocou(), "arquivo estragado: o firmware nem comeca");
  CHECK_MSG(!c.temNoCartao("/upd/002.bin") && !c.temNoCartao("/upd/002.tmp"), "o estragado nao fica");
  atuInicia("1.52", true);
  tudoVelho86(c, "arquivo estragado");
  // o firmware estragado tambem
  Cena86 d("fw_estragado");
  cartaoPadrao86(d);
  std::string fw = d.fw;
  fw[1234] ^= 1;
  Cena86::escreve(d.rel + "/fw.bin", fw);
  atuInicia("1.52", true);
  CHECK_EQ(d.roda(ATU_T_INSTALA), ATU_ERRO_ARQUIVO);
  CHECK_MSG(!atuFantasmaFwTrocou(), "firmware com um bit trocado nao pode arrancar");
  CHECK_MSG(!d.temNoCartao("/upd/pendente.txt"), "sem lista do que mover");
}

// A luz cai em cada um dos passos da arrumacao. Ligar de novo na versao
// nova termina o servico; se em vez disso o bootloader voltar para a velha,
// ela devolve tudo como era.
TEST(atu86, a_luz_cai_em_qualquer_passo_da_arrumacao) {
  for (int corte = 0; corte <= 3; corte++) {
    for (int volta = 0; volta < 2; volta++) {
      std::string nome = "luz_" + std::to_string(corte) + "_" + std::to_string(volta);
      Cena86 c(nome.c_str());
      cartaoPadrao86(c);
      atuInicia("1.52", true);
      CHECK_EQ(c.roda(ATU_T_INSTALA), ATU_OK);
      atuFantasmaCorte(corte);
      atuInicia("1.53", true);   // a luz cai depois de `corte` passos
      atuFantasmaCorte(-1);
      if (volta == 0) {
        atuInicia("1.53", true);
        tudoNovo86(c, nome.c_str());
        atuInicia("1.53", true);   // e mais um arranque nao estraga nada
        tudoNovo86(c, (nome + " + 1").c_str());
      } else {
        atuInicia("1.52", true);   // a nova nao pegou: o bootloader voltou
        tudoVelho86(c, nome.c_str());
        CHECK_MSG(!c.temNoCartao("/upd/pendente.txt"), "a lista da versao que nao pegou sai: " + nome);
      }
    }
  }
}

TEST(atu86, a_versao_nova_nao_pega_e_a_velha_devolve_o_cartao) {
  Cena86 c("nao_pega");
  cartaoPadrao86(c);
  atuInicia("1.52", true);
  CHECK_EQ(c.roda(ATU_T_INSTALA), ATU_OK);
  atuInicia("1.53", true);
  tudoNovo86(c, "a 1.53 arrumou");
  // reiniciou antes dos 15 s: o bootloader volta para a 1.52
  atuInicia("1.52", true);
  tudoVelho86(c, "voltou para a 1.52");
  CHECK_MSG(!c.temNoCartao("/upd"), "depois de devolver, /upd sai");
}

TEST(atu86, a_luz_cai_entre_a_lista_e_a_troca_do_arranque) {
  Cena86 c("entre");
  cartaoPadrao86(c);
  atuInicia("1.52", true);
  CHECK_EQ(c.roda(ATU_T_INSTALA), ATU_OK);
  // o arranque nao chegou a trocar: liga de novo a 1.52, com a lista da 1.53
  atuInicia("1.52", true);
  tudoVelho86(c, "a 1.52 achou a lista da 1.53");
  CHECK_MSG(!c.temNoCartao("/upd/pendente.txt"), "a lista que nao e dela sai");
  CHECK_MSG(c.temNoCartao("/upd/000.bin"), "o que ja baixou fica para a proxima");
  CHECK_EQ(c.roda(ATU_T_INSTALA), ATU_OK);
  CHECK_EQ((int)atuProgresso()->narq, 1);   // so o firmware
  atuInicia("1.53", true);
  tudoNovo86(c, "na segunda");
}

TEST(atu86, cartao_cheio_sem_cartao_grande_demais_e_em_dia) {
  {
    Cena86 c("cheio");
    cartaoPadrao86(c);
    SD_MMC.usadoSim = SD_MMC.totalBytes() - 100;
    atuInicia("1.52", true);
    CHECK_EQ(c.roda(ATU_T_INSTALA), ATU_ERRO_ESPACO);
    CHECK_MSG(!atuFantasmaFwTrocou(), "sem espaco: nada");
    tudoVelho86(c, "cartao cheio");
  }
  {
    Cena86 c("sem_cartao");
    cartaoPadrao86(c);
    atuInicia("1.52", false);
    CHECK_EQ(c.roda(ATU_T_INSTALA), ATU_ERRO_SD);
    CHECK_MSG(!atuFantasmaFwTrocou(), "a versao precisa do SD e nao ha: nem o firmware");
  }
  {
    Cena86 c("so_firmware");   // sem nada no SD: instala mesmo sem cartao
    c.publica();
    atuInicia("1.52", false);
    CHECK_EQ(c.roda(ATU_T_INSTALA), ATU_OK);
    CHECK(atuFantasmaFwTrocou());
  }
  {
    Cena86 c("grande");
    c.linhas.push_back("sd x.bin /mons/x.bin 40000000 " + sha85("x"));
    c.linhas.push_back("sd y.bin /mons/y.bin 40000000 " + sha85("y"));
    c.publica();
    atuInicia("1.52", true);
    CHECK_EQ(c.roda(ATU_T_INSTALA), ATU_GRANDE_DEMAIS);
    CHECK_MSG(!atuFantasmaFwTrocou(), "grande demais: nada");
  }
  {
    Cena86 c("em_dia");
    c.versao = "1.52";
    cartaoPadrao86(c);
    atuInicia("1.52", true);
    CHECK_EQ(c.roda(ATU_T_CHECA), ATU_EM_DIA);
    CHECK_MSG(!atuDisponivel(), "em dia: sem aviso");
    CHECK_EQ(c.roda(ATU_T_INSTALA), ATU_EM_DIA);
    tudoVelho86(c, "em dia");
  }
  {
    Cena86 c("lista_cortada");
    cartaoPadrao86(c);
    std::ifstream i(c.rel + "/ota.txt", std::ios::binary);
    std::stringstream s;
    s << i.rdbuf();
    std::string t = s.str();
    Cena86::escreve(c.rel + "/ota.txt", t.substr(0, t.size() - 4));   // sem o "fim"
    atuInicia("1.52", true);
    CHECK_EQ(c.roda(ATU_T_INSTALA), ATU_ERRO_LISTA);
    tudoVelho86(c, "lista cortada");
  }
}
