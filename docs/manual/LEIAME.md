# TamaPoke: manual do jogador

*[English version](README.md)*

O TamaPoke é um bichinho virtual de Pokémon numa Poké Ball com tela redonda. Você
cria um Pokémon de verdade: dá comida, banho e hora de dormir, treina, batalha,
captura outros, enfrenta ginásios e viaja por nove regiões.

As telas deste manual saem do simulador do próprio jogo, então são iguais às da
placa.

<p align="center"><img src="img/pt_casa.png" width="300" alt="Tela inicial"></p>

## Sumário

0. [Instalar](#0-instalar)
1. [Começando](#1-começando)
2. [A tela inicial](#2-a-tela-inicial)
3. [Cuidados](#3-cuidados)
4. [Treino](#4-treino)
5. [Batalhas](#5-batalhas)
6. [Ginásios, regiões e revanche](#6-ginásios-regiões-e-revanche)
7. [A ficha](#7-a-ficha)
8. [Pokédex e caçada](#8-pokédex-e-caçada)
9. [Atividades: aventura, Expedição Mega, mineração e pesca](#9-atividades)
10. [Quiz do Professor](#10-quiz-do-professor)
11. [Conectar duas placas: troca e batalha](#11-conectar-duas-placas-troca-e-batalha)
12. [Evolução, despedida, fuga e soltar](#12-evolução-despedida-fuga-e-soltar)
13. [Ajustes e energia](#13-ajustes-e-energia)
14. [Bugs e sugestões](#14-bugs-e-sugestões)
15. [Para quem mexe no código](#15-para-quem-mexe-no-código)

---

## 0. Instalar

### O que você precisa

- **A placa: Waveshare ESP32-S3-Touch-AMOLED-1.75.** É um microcontrolador
  ESP32-S3 (Wi-Fi e Bluetooth, 16 MB de memória) já montado com uma tela
  **redonda AMOLED de 466×466 sensível ao toque**, relógio de tempo real,
  leitor de microSD, saída de som e controle de bateria com botão liga/desliga.
  Não precisa soldar nada. Compre a versão **comum** ou a **-G** (com GPS, que o
  jogo não usa). **Não compre a -B**: ela vem com uma capa que não cabe na
  Pokébola. A "1.75**C**" é outra placa. [Loja](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm) · [wiki](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75)
- **Bateria (opcional, para jogar sem cabo):** LiPo de 3,7 V **com proteção**,
  uns 1100 mAh, tamanho **102540**, com plugue **MX1.25** (micro-JST de 1,25 mm).
  Ela carrega pelo USB da placa. **Confira a polaridade do plugue** (fio
  vermelho no +) antes de ligar: plugue invertido pode danificar a placa.
- **Cartão microSD** de 2 GB ou mais, formatado em **FAT32** (a placa não lê exFAT).
- **Carcaça de Pokébola (opcional):** impressa em 3D, do socquique:
  [MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi).

### Gravar

Tudo sai da página **[Releases](https://github.com/foulusama37/TamaPoke/releases)** do repositório: cada versão tem os
arquivos prontos. Você precisa de um cartão microSD de 2 GB ou mais: o jogo ocupa 1,4 GB.

> ⚠️ **Na primeira instalação são duas partes: o cartão SD (passo 1) e o firmware
> (passo 2).** Só com o firmware o jogo liga, mas com gráficos básicos: cenário liso,
> sprites simples e sem os sons e animações do cartão.

**1. O cartão SD.** O cartão precisa estar em **FAT32**. Os de 64 GB ou mais costumam
vir em exFAT, que a placa não lê: reformate antes (isso apaga o que estiver nele).
Baixe `TamaPoke-sdcard-vX.YY.zip` e extraia **tudo na raiz**
do cartão: as pastas `mons`, `snd`, `av`... ficam direto no cartão, não dentro de
outra pasta. São os sprites, sons, cenários e animações, já no formato da tela.
O pacote **não** traz o save: pode extrair por cima de um cartão em uso, para
atualizar, que o seu jogo continua. Coloque o cartão com a placa desligada.

**2. O firmware.** Ligue a placa no PC pelo USB e abra o gravador da Espressif no
Chrome ou Edge: <https://espressif.github.io/esptool-js/>. Clique em *Connect*,
escolha a porta da placa e grave **um** destes arquivos:

| Arquivo | Endereço | Quando usar |
|---|---|---|
| `TamaPoke-vX.YY-instalacao-completa.bin` | `0x0` | primeira vez. **Apaga tudo**, inclusive o save |
| `TamaPoke-vX.YY-atualizacao.bin` | `0x10000` | placa que já tem o jogo. **Mantém o save** |

Se a placa não conectar, segure o botão **BOOT**, aperte e solte **RESET**, e
solte o BOOT: ela entra no modo de gravação.

Da v1.53 em diante, as versões novas também chegam **pelo Wi-Fi**, sem PC (veja
*Atualizar pelo Wi-Fi*, nos ajustes). O cabo continua valendo sempre.

---

## 1. Começando

Na primeira vez que liga, o jogo mostra a abertura e o Professor, e depois
pergunta se você é menino ou menina. A escolha muda o sprite do treinador.
Toque para passar cada página. Na última fala ele conta onde fica este manual.

<p align="center">
<img src="img/pt_intro_titulo.png" width="230" alt="Abertura">
<img src="img/pt_intro_professor.png" width="230" alt="Professor">
<img src="img/pt_intro_manual.png" width="230" alt="O Professor fala do manual">
<img src="img/pt_intro_genero.png" width="230" alt="Menino ou menina">
</p>

Depois você escolhe o **inicial** entre os três da região: em Kanto, Bulbasaur,
Charmander e Squirtle. Ele nasce de um **ovo**: toque no ovo 3 vezes para
chocar, ou espere 3 minutos.

O Professor também dá **5 Poké Bolas** para começar.

## 2. A tela inicial

Em cima ficam o nome, o nível e o humor do Pokémon. No meio fica o cenário, que
muda com o tipo dele e com a hora (de noite, das 20h às 6h, entra o cenário
noturno). Embaixo ficam as quatro barras e os seis botões.

<p align="center"><img src="img/pt_casa.png" width="300" alt="Tela inicial"></p>

**As barras** vão de 0 a 100: **COM** (comida), **ALE** (alegria), **ENE**
(energia) e **HIG** (higiene). Quando uma fica abaixo de 35, aparece um balão
com o que ele precisa.

**Os seis botões**, da esquerda para a direita:

| Botão | O que faz |
|---|---|
| 🍓 Comida | Abre as bagas (veja [Cuidados](#3-cuidados)) |
| 🥊 Treinar | Um minijogo para cada stat ([Treino](#4-treino)) |
| 🌿 Mato | Procura um Pokémon selvagem para batalhar |
| 🗺️ Atividades | Aventura, Expedição Mega, mineração e pesca ([Atividades](#9-atividades)) |
| 🌙 Luz | Apaga a luz para dormir, ou acorda |
| 🛁 Banho | Limpa as sujeiras e enche a higiene |

**Gestos na tela inicial:**

| Gesto | Abre |
|---|---|
| Deslizar para cima | [A ficha](#7-a-ficha) |
| Deslizar para baixo | [Ajustes e relógio](#13-ajustes-e-energia) |
| Deslizar para a esquerda | [Pokédex](#8-pokédex-e-caçada) |
| Deslizar para a direita | [Mapa das regiões](#6-ginásios-regiões-e-revanche) |
| Tocar no Pokémon | Carinho: +5 alegria, +1 de laço ([outros carinhos](#carinhos)) |
| Segurar 3 s no Pokémon | Pergunta se quer soltá-lo |

<a id="carinhos"></a>
**Carinhos (v1.62).** Ele reage diferente a cada toque:

| Com o dedo, em cima dele | O que ele faz |
|---|---|
| Tocar na cabeça | Faz que sim |
| Tocar na barriga | Balança |
| Alisar de um lado para o outro | Se derrete todo, e conta como carinho |
| Toque duplo | Dá um pulinho |
| 5 toques seguidos | Cócegas: fica pulando |
| 14 toques seguidos | Se irrita e vira de costas. Por 5 segundos, carinho não dá alegria |
| Desenhar um círculo | Dá duas voltas |

<p align="center"><img src="img/mimos.gif" width="260" alt="Carinhos"></p>

Ele também pode reagir ao **movimento da placa**. Vem desligado: ligue no botão
da Pokébola, ao lado da hora, nos [Ajustes](#13-ajustes-e-energia).

| Com a placa | O que ele faz |
|---|---|
| Inclinar para um lado | Desce a ladeira |
| Chacoalhar forte | Fica tonto (−4 de alegria) |
| Tela para baixo por 2 s | Vai dormir. O botão da Luz acorda |

**Visitas.** De vez em quando aparece alguém na tela. Toque para atender:

- **"!" (treinador)**: um treinador quer batalhar. Ele espera até 8 minutos.
- **Enfermeira**: passa a cada 7 minutos, mas só se alguém do time estiver
  ferido. Fica 2 minutos. Tocar cura o time todo.
- **Professor**: passa a cada 11 minutos e fica 3. Tocar abre o
  [Quiz](#10-quiz-do-professor).

<p align="center"><img src="img/pt_comida.png" width="260" alt="Menu de comida"></p>

## 3. Cuidados

As barras caem com o tempo (por minuto, acordado):

- **Comida** −2
- **Energia** −1 (−2 se ele estiver gordinho)
- **Higiene** −1, e cada sujeira a mais tira 4. Até 3 sujeiras.
- **Alegria** −1, e cai mais rápido com fome ou sujo.

**Comer.** O botão de comida abre 3 bagas e um doce:

- Baga: +25 de comida. Cura 15% dos PS e repõe os PP.
- A baga **favorita** dele: +35 de comida, +10 de alegria, +2 de laço, cura 30%.
  Descubra qual é testando.
- Doce (Casteliacone): +10 de comida e +12 de alegria, mas engorda.

**Dormir.** Dormindo, a energia sobe 6 por minuto, as outras barras caem bem
mais devagar e ele recupera PS e PP.

**Banho.** Tira todas as sujeiras, enche a higiene e dá +1 de laço.

**Descuido.** Qualquer barra chegando a 10 ou menos conta como um descuido e
tira 1 de laço (no máximo um por hora). Os descuidos não atrasam a evolução, mas
pioram o ovo que ele deixa na despedida.

**Sequência de dias.** O primeiro cuidado de cada dia conta. Ele dá:

- +4 de laço e +120 de EXP;
- uma Poké Bola e, 1 vez em 4, também uma bola especial;
- a cada 7 dias seguidos, uma Grande Bola; a cada 30, uma Ultra Bola;
- comemorações em 3, 7, 30 e 100 dias.

**Laço.** Começa em 60 e sobe no máximo 20 por dia. Abaixo de 60, ele pode
**desobedecer** em batalha (até 1 vez em 5 turnos).

## 4. Treino

O botão de treinar abre a escolha do stat. Desde a **v2.0**, cada stat tem o
**seu minijogo**:

| Stat | Minijogo |
|---|---|
| PS | **Fôlego**: ritmo |
| Ataque | **Quebra-pedra**: toques rápidos |
| Defesa | **Guarda**: bloquear o lado do ataque |
| Atq. Esp. | **Saco de pancadas**: acertar a fraqueza |
| Def. Esp. | **Concentração**: repetir a sequência |
| Velocidade | **Corrida**: segurar e soltar |

<p align="center">
<img src="img/pt_treino_escolha.png" width="250" alt="Escolher o stat">
</p>

Todos contam do mesmo jeito: cada 2 pontos viram 1 ponto de treino (EV) naquele
stat, até 12 por sessão. O teto é 100 por stat e 200 no total. Precisa de 30 de
energia e gasta 12. A cada 12 pontos você ganha uma Poké Bola (no máximo 2 por
sessão), e com pontuação alta saem Grandes Bolas e Ultra Bolas.

<p align="center">
<img src="img/pt_treino_folego.png" width="230" alt="Fôlego">
<img src="img/pt_treino_quebra.png" width="230" alt="Quebra-pedra">
<img src="img/pt_treino_guarda.png" width="230" alt="Guarda">
</p>
<p align="center">
<img src="img/pt_treino_rodada.png" width="230" alt="Saco de pancadas">
<img src="img/pt_treino_concentra.png" width="230" alt="Concentração">
<img src="img/pt_treino_corrida.png" width="230" alt="Corrida">
</p>

**Fôlego (PS).** As notas descem pelas duas pistas. Quando uma chega no anel,
toque **aquela metade** da tela. São 16 notas, e o compasso aperta aos poucos.
- No tempo: +2. Perto: +1. A cada 5 seguidas: +2.

**Quebra-pedra (Ataque).** Toque rápido para quebrar a pedra, em 15 segundos.
Cada pedra é mais dura que a anterior, e o estrago não volta.
- Cada 3 socos: +1. Cada pedra quebrada: +2.

**Guarda (Defesa).** O ataque vem de um dos 4 lados. Toque o lado (a tela é
dividida num X) antes de ele chegar. São 12 ataques.
- Bloqueio: +2. Em cima da hora (perfeito): +3. A partir de 3 seguidos: +1 a mais.
- Lado errado ou atrasado: o ataque entra.

**Saco de pancadas (Atq. Esp.).** Acerte a fraqueza do tipo que aparece no saco,
em 15 segundos.
- Super eficaz: +3 (+1 a mais a cada 3 seguidos). Neutro: +1.
- Resistido: perde quase 1 segundo.

**Concentração (Def. Esp.).** As 4 fatias do X acendem numa ordem, e depois você
repete. Vale tocar em qualquer ponto da fatia. A sequência começa com 3 e cresce
até 8.
- Cada toque certo: +1. Cada sequência completa: +2.
- Errar a ordem, ou ficar 6 segundos parado, gasta 1 de 3 chances, e a mesma
  sequência é mostrada de novo.

**Corrida (Velocidade).** Segure o dedo para encher a barra e solte na **faixa
verde** para dar um pique. Segurar demais cansa. Acaba quando você ou o rival
cruza a bandeira.
- No verde: +2. No miolo do verde: +3. Chegar antes do rival: +5.

## 5. Batalhas

Uma batalha começa pelo botão do **mato**, por um **"!"** de treinador, pelo
[ginásio](#6-ginásios-regiões-e-revanche) ou pela revanche.

Para batalhar, ele precisa estar acordado, com pelo menos 20 de energia e 25% dos
PS. Cada batalha gasta 8 de energia. O botão do mato espera 60 segundos entre
uma busca e outra.

<p align="center">
<img src="img/pt_bat_elegir.png" width="250" alt="Escolher o golpe">
<img src="img/pt_bat_bolsa.png" width="250" alt="Mochila">
<img src="img/pt_bat_equipo.png" width="250" alt="Trocar de Pokémon">
</p>

**Na tela de batalha:**

- **Cartão do golpe** (embaixo): as setas trocam o golpe, e tocar no cartão ataca.
- **Mochila** (direita): poções e Poké Bolas.
- **Time** (esquerda, embaixo): troca o Pokémon que está lutando.
- **Fugir** (esquerda, no meio): só contra selvagens.
- **Mega** (esquerda, em cima): aparece se ele segura a Mega Stone dele. Uma vez
  por batalha.

Quem cai fica caído até a batalha acabar: só o **Reviver** levanta no meio dela.

**Capturar.** Jogue uma bola pela mochila. Enquanto a bola balança,
**toque na tela**: cada toque ajuda um pouco. A chance também sobe com o
selvagem fraco, dormindo ou congelado, e com bolas melhores. O capturado vai
para o time, ou para o banco se o time estiver cheio.

<p align="center">
<img src="img/pt_bat_bola.png" width="250" alt="Bola balançando">
<img src="img/pt_bat_vitoria.png" width="250" alt="Vitória">
</p>

**Vitória.** Mostra a EXP ganha, a subida de nível e o que caiu. Os outros do time
também ganham um quarto da EXP.

**Selvagens:**

- aparecem com nível parecido com o seu;
- 1 em 128 é **shiny**;
- os da região atual aparecem mais, assim como os do mesmo ambiente que o seu
  Pokémon; fantasma e veneno aparecem mais à noite;
- 1 em cada 10 buscas espia a próxima região, ainda fechada;
- **lendários**: depois das 8 insígnias de uma região, cada busca tem 3% de
  chance de trazer um lendário dela ou de uma região anterior.

Os "!" automáticos são sempre treinadores, com 1 a 3 Pokémon.

### Batalhas em dupla (v1.59)

De vez em quando a batalha é **2 contra 2**: cerca de 15% das buscas no mato
trazem dois selvagens, e 15% dos "!" são uma dupla de treinadores (aparecem
duas pessoas no aviso). Precisa ter pelo menos dois Pokémon de pé no time.

<p align="center">
<img src="img/pt_dupla_golpe.png" width="250" alt="Batalha em dupla">
<img src="img/pt_dupla_alvo.png" width="250" alt="Escolher o alvo">
<img src="img/pt_dupla_troca.png" width="250" alt="Trocar um dos dois">
</p>

- Entram os **dois primeiros** do time. A seta amarela mostra de quem é a vez
  de escolher.
- Escolha o golpe de um e **toque no rival** que ele vai atacar; depois o do
  outro. Golpes que acertam os dois rivais, ou todo mundo, não pedem alvo.
  Alguns golpes de ajuda podem ser apontados para o seu parceiro.
- Se o golpe acerta mais de um alvo, a frase diz em quem foi eficaz: "É super
  eficaz em PIDGEY!" (v1.60).
- **Trocar, mochila e Mega** ficam nos mesmos botões. Trocar ou usar um item
  gasta a vez só daquele Pokémon; o outro ainda escolhe a dele.
- Quando um dos seus cai, você escolhe quem entra no lugar, até acabar o time.
  O rival também manda o próximo. A dupla de treinadores traz 2 Pokémon, ou 4
  se você tiver quatro ou mais de pé.
- **Capturar**: só selvagens, quando sobrar **um** de pé, e antes de escolher
  os golpes da rodada. Derrube o que você não quer.
  A bola gasta a vez dos seus dois.
- **Prêmio**: vencer uma dupla de treinadores sempre dá uma bola especial, além
  do que cair.
- **EXP**: inteira para cada Pokémon seu que enfrentou o rival derrotado, e um
  quarto para o resto do time.
- O Pokémon marcado para a [caçada](#8-pokédex-e-caçada) e os lendários
  aparecem sempre sozinhos.

**Não há loja.** As bolas vêm dos cuidados diários, do treino, dos prêmios de
líder e medalha, do que cai nas batalhas e da aventura.

## 6. Ginásios, regiões e revanche

Deslize para a **direita** na tela inicial para abrir o mapa. Na região onde você
está ficam os botões **Ginásios** e **Medalhas**.

<p align="center">
<img src="img/pt_mapa.png" width="250" alt="Mapa">
<img src="img/pt_ficha_5_gimnasio_listo.png" width="250" alt="Ginásio">
</p>

**O ginásio.** Cada líder tem **3 treinadores** na frente, que você vence em
ordem. Só então o botão **DESAFIAR** acende. Cada região tem **13 desafios**:
8 líderes (as insígnias), 4 da Elite e o Campeão.

Cada líder vencido dá a insígnia, uma **MT** do tipo dele (as MTs não acabam) e
uma pedra de evolução ou bolas.

<p align="center"><img src="img/pt_bat_insignia.png" width="260" alt="Nova insígnia"></p>

**Teto de nível.** Acima do teto, o Pokémon luta no nível do teto. O teto é o
nível do ás do próximo desafio mais 3. Quando você termina uma região, o teto
some.

**Viajar.** Depois do Campeão, o mesmo botão leva à próxima região (Kanto, Johto,
Hoenn, Sinnoh, Unova, Kalos, Alola, Galar, Paldea). No mapa você vai e volta
quando quiser. Cada região guarda seu próprio time, titular e insígnias, e na
primeira visita você ganha o inicial de lá.

<p align="center">
<img src="img/pt_mapa_coronado.png" width="250" alt="Região terminada">
<img src="img/pt_revancha.png" width="250" alt="Revanche">
</p>

**Revanche.** Com a região terminada, o mapa mostra o botão **REVANCHE**: os 13
desafios de novo, todos no nível do Campeão, com Mega e prêmios melhores (mas sem
insígnia).

## 7. A ficha

Deslize para **cima** na tela inicial. Deslize para os lados para trocar de
página e toque no título para voltar.

<p align="center">
<img src="img/pt_ficha_0_perfil.png" width="230" alt="Perfil">
<img src="img/pt_ficha_1_stats.png" width="230" alt="Combate">
<img src="img/pt_ficha_2_golpes.png" width="230" alt="Golpes">
</p>

- **Perfil**: a bola em que veio, a sequência, o laço, a baga favorita, a idade.
  Toque no nome para dar um apelido.
- **Combate**: os stats, a habilidade (toque para ler o que ela faz) e as
  fraquezas.
- **Golpes**: os 4 golpes em uso em cima. Embaixo vêm os que ele conhece e as
  MTs que pode aprender (marcadas "MT"). Toque para equipar, ou para ler a
  descrição.

<p align="center">
<img src="img/pt_ficha_3_bolsa.png" width="230" alt="Mochila">
<img src="img/pt_ficha_3_bolsa_objeto.png" width="230" alt="Objeto">
<img src="img/pt_ficha_4_equipo.png" width="230" alt="Equipe">
</p>

- **Mochila**: as abas são Segurar, Batalha, Bolas, Pedras e Chave, e o botão
  ORDEM muda a ordenação. Itens de batalha se usam direto. Um objeto para segurar
  abre a ficha dele, com **SEGURAR** e **DAR** (dar para outro do time). Pedras de
  evolução também se usam direto.
- **Equipe**: o círculo à esquerda faz daquele o titular. A seta à direita manda
  para o banco, e tocar na linha mostra os golpes. Embaixo fica o botão
  **CONECTAR** ([troca e batalha entre placas](#11-conectar-duas-placas-troca-e-batalha)).

<p align="center">
<img src="img/pt_ficha_4_banco.png" width="230" alt="Caixa">
<img src="img/pt_ficha_6_entrenador.png" width="230" alt="Ficha de treinador">
<img src="img/pt_ficha_8_progreso.png" width="230" alt="Progresso">
</p>

- **Caixa (banco)**: são 32 caixas de 30 Pokémon. Toque em um para trazê-lo ao
  time, e o X solta (com confirmação). Um cadeado marca quem está acima do nível
  que você pode usar na região.
- **Ficha de treinador**: vitórias, capturas, Pokédex e insígnias.
- **Progresso**: o nível, quanto falta para o próximo, o teto e a evolução
  (o nível em que evolui, ou a pedra de que precisa).

As **medalhas** (pelo botão do mapa) são 30 conquistas: níveis, sequência, laço,
Pokédex, capturas, vitórias, shiny, Mega, revanche e uma por região terminada.
Cada uma dá um prêmio.

<p align="center"><img src="img/pt_ficha_7_medallas.png" width="250" alt="Medalhas"></p>

## 8. Pokédex e caçada

Deslize para a **esquerda** na tela inicial. A Pokédex tem 1025 Pokémon, 16 por
página.

<p align="center">
<img src="img/pt_dex_estados.png" width="250" alt="Os três estados">
<img src="img/pt_dex_ficha.png" width="250" alt="Registrado">
</p>

Cada Pokémon aparece de um de três jeitos:

- **Colorido**: registrado (você teve ele).
- **Cinza-azulado**: **visto**. Você batalhou contra ele, ou ele apareceu na
  aventura.
- **Escuro**: nunca visto.

O registrado mostra o sprite, o choro, os tipos e o texto da Pokédex. A seta troca
entre normal, shiny, formas e Mega.

<p align="center">
<img src="img/pt_dex_visto.png" width="250" alt="Visto: CAÇAR">
<img src="img/pt_dex_cacando.png" width="250" alt="Caçando">
</p>

**Caçar.** Tocar num **visto** mostra o Pokémon e o botão **CAÇAR**. Enquanto você
caça:

- **1 em cada 4** buscas no mato traz ele, se ele aparece naquela região;
- lendário: **1 em cada 10**, e só depois das 8 insígnias;
- só uma espécie por vez: caçar outra troca a caçada;
- a caçada acaba quando você captura o Pokémon;
- não muda a aventura, só o mato;
- na grade, o caçado ganha um anel laranja.

Um visto que não aparece no mato daquela região mostra "Não aparece no mato aqui".

<a id="9-aventura"></a>
## 9. Atividades

O botão do mapa, na tela inicial, abre o menu **ATIVIDADES** (v1.63).

<p align="center"><img src="img/pt_at_menu.png" width="250" alt="Menu das atividades"></p>

Enquanto qualquer uma destas telas está aberta, o tempo do titular fica parado:
as barras não caem e ele não acumula descuidos.

### Aventura

Manda o titular **passear**. A tela mostra o passeio: ele anda,
brinca, encontra outros Pokémon, luta, acha itens e cochila. Enquanto ele está
fora, as barras não caem.

<p align="center">
<img src="img/pt_aventura.png" width="250" alt="Aventura">
<img src="img/pt_aventura_resumo.png" width="250" alt="Resumo">
</p>

Toque **ENCERRAR** para ver o resumo. O relógio conta mesmo com a placa
desligada:

- vale até **8 horas**, e depois de 2 horas o tempo conta pela metade;
- **EXP**: o titular ganha cerca de 1/4 de nível por hora, o resto do time ganha
  metade disso, e até 6 do banco ganham um quarto (sempre respeitando o teto);
- quem já está no [teto de nível](#6-ginásios-regiões-e-revanche) não ganha EXP:
  o resumo mostra **TETO Nv.X** em amarelo. Vença o próximo ginásio para o teto
  subir;
- **itens**: a cada 40 minutos há um sorteio (no máximo 8): remédios, objetos,
  bolas, pedras e, raramente, uma Mega Stone
  ou a Poção Brilhante.

### Expedição Mega

Três Pokémon das suas **caixas** saem por **8 horas** atrás da Mega Stone que
**você escolher**, e voltam com fragmentos dela. Com todos os fragmentos, a
pedra vai para a mochila.

<p align="center">
<img src="img/pt_at_pedra.png" width="250" alt="Escolher a pedra">
<img src="img/pt_at_equipe.png" width="250" alt="Escolher quem vai">
<img src="img/pt_at_fora.png" width="250" alt="Os três a caminho">
<img src="img/pt_at_volta.png" width="250" alt="Pedra completa">
</p>

1. **Qual pedra buscar?** Aparecem as pedras dos Pokémon que você já teve. Passe
   com as setas ou deslizando para os lados, e toque **ESCOLHER**. São **20
   fragmentos** por pedra, ou **30** se for de um lendário.
2. **Quem vai?** O jogo já deixa marcados os três melhores. Toque num deles para
   trocar. Só vai um de cada espécie, então você precisa de três espécies
   diferentes nas caixas.
3. Toque **ENVIAR**. O relógio conta mesmo com a placa desligada, e quando eles
   voltam aparece uma **bolinha vermelha** no botão do mapa.

**As setas verdes** mostram quanto cada um ajuda: uma por ir, mais uma se ele tem
um dos tipos da Mega, mais uma se está no nível 45 ou acima.

| Setas dos três, somadas | Fragmentos |
|---|---|
| 8 ou 9 | 3 |
| 5 a 7 | 2 |
| 3 ou 4 | 1 |

Os três continuam na caixa: você pode usá-los enquanto a expedição corre. O
titular fica em casa, e o tempo dele só para enquanto a tela da expedição está
aberta, para você poder deixá-la ligada.

### Mineração

Quebre a parede e fique com o que achar. Cada parede esconde 2 ou 3 itens. O
titular precisa de 30 de energia e gasta 12, como no [treino](#4-treino).

<p align="center">
<img src="img/pt_at_mina.png" width="250" alt="Mineração">
<img src="img/pt_at_fim.png" width="250" alt="O que foi achado">
</p>

- **Picareta** (azul): precisa, e racha pouco a parede.
- **Marreta** (vermelha): quebra uma área maior, mas racha o **dobro**.
- A **rachadura** em cima avança a cada golpe. Se chegar ao fim, a parede cai e
  você fica só com o que já tinha descoberto por inteiro.
- Os **ferros** cinza não quebram: bata em volta.
- O **X** sai antes do fim, com dois toques.

Saem Reviver, pedras de evolução, outros itens e o **Fragmento Mega** (até 3 por
dia), que serve para **qualquer** Mega Stone: na tela de escolher a pedra, toque
**USAR**.

### Pesca

Lance a linha e pesque itens (v2.0). Como na mineração, o titular precisa de 30
de energia e gasta 12. Cada partida tem **3 lances**.

<p align="center">
<img src="img/pt_at_pesca.png" width="230" alt="Lançar">
<img src="img/pt_at_pesca_morde.png" width="230" alt="A mordida">
<img src="img/pt_at_pesca_puxa.png" width="230" alt="Puxar">
</p>

1. **Lançar:** toque na água. A boia cai ali.
2. **Fisgar:** uma sombra vem até a boia, belisca de mentira algumas vezes e
   depois morde de verdade: aparece o **"!"**. Toque nessa hora. Se tocar antes,
   a sombra foge e vem outra (o lance não se perde). Se demorar, ela escapa.
3. **Puxar:** segure o dedo para a faixa verde da direita subir, e solte para
   descer. Com o peixe dentro da faixa, a barra da esquerda enche. Cheia, você
   pescou.

O tamanho da sombra diz o que vem: as **pequenas** trazem Poké Bolas, Poções e
bagas; as **médias**, Grandes Bolas, Bolas Rede, Reviver e Gota Mística; as
**grandes**, Ultra Bolas, Pedra Aquática, Doce Raro, Rocha do Rei, Escama Prisma
e outros itens raros. Um titular do tipo **Água** fisga com mais folga, tem a faixa
maior e acha mais sombras grandes.

No fim, o que você pescou aparece em **ACHADOS** e vai para a mochila. Dois
toques no alto da tela saem antes do fim.

## 10. Quiz do Professor

Quando o Professor aparece na tela inicial, toque nele. São 5 perguntas: tipo do
Pokémon, em quem ele evolui, tipo do golpe, o mais pesado, qual golpe ele aprende,
e "Quem é esse Pokémon?".

<p align="center"><img src="img/pt_quiz.png" width="250" alt="Quiz"></p>

**Prêmios:**

| Acertos | Prêmio |
|---|---|
| 2 | Superpoção |
| 3 | Hiperpoção |
| 4 | Poção Máxima |
| 5 | 2 Doces Raros, ou (1 em 20) a **Poção Brilhante**, que deixa o titular shiny |

## 11. Conectar duas placas: troca e batalha

Na página **Equipe** da ficha, toque **CONECTAR**. A outra placa precisa estar
perto e com a mesma tela aberta. Toque nela e escolha **TROCAR** ou
**BATALHAR**.

<p align="center">
<img src="img/pt_conectar_placas.png" width="230" alt="Procurando placas">
<img src="img/pt_duelo_pergunta.png" width="230" alt="Trocar ou batalhar">
</p>

**Troca.** Cada um escolhe um Pokémon do time ou da caixa, e os dois confirmam.
- O objeto que ele segura vai junto.
- Quem evolui por troca evolui ao chegar.
- Quem chega acima do teto vai para a caixa.
- O recebido entra na sua Pokédex.

<p align="center">
<img src="img/pt_troca_lista.png" width="230" alt="Escolher">
<img src="img/pt_troca_resumo.png" width="230" alt="Confirmar">
</p>

**Batalha.** Quem convida escolhe as regras: simples (1 contra 1, 3 contra 3 ou 6
contra 6) ou em dupla, e itens (nenhum, até 3, ou livres). Todos lutam no **nível 50** e ninguém
desobedece. Cada escolha tem 60 segundos, e a bandeira desiste (tocando 2 vezes).
**O save não muda**: só o placar de vitórias, derrotas e empates.

<p align="center">
<img src="img/pt_duelo_regras.png" width="230" alt="Regras">
<img src="img/pt_duelo_escolha.png" width="230" alt="Escolher o time">
</p>

**Em dupla, entre placas (v1.61).** Na tela das regras, toque **DUPLA** e escolha
2 contra 2, 4 contra 4 ou 6 contra 6. Cada um luta com dois Pokémon ao mesmo
tempo, como nas [batalhas em dupla](#5-batalhas). As outras regras são as mesmas, e
os 60 segundos valem para cada um dos dois. Funciona de perto e na sala online.
- As duas placas precisam estar na v1.61 ou mais nova. Se a outra for mais
  antiga, o botão fica apagado.
- É preciso ter pelo menos dois Pokémon no time.

<p align="center">
<img src="img/pt_dupla_regras.png" width="230" alt="Regras em dupla">
<img src="img/pt_dupla_placas.png" width="230" alt="Dupla entre placas">
</p>

**De longe, pela internet (v1.55).** Na tela de **CONECTAR**, toque **ONLINE**.
Uma placa toca **CRIAR SALA** e mostra um código de 4 letras. A outra toca
**ENTRAR** e digita esse código. Quando as duas estão na sala, a outra placa
aparece na lista e tudo funciona igual: troca, batalha, as mesmas regras.
- Usa o Wi-Fi guardado nos ajustes (veja *Wi-Fi*, nos ajustes). Sem ele, o botão avisa.
- As duas placas precisam estar na v1.55 ou mais nova.
- **SAIR DA SALA** volta para o rádio de perto.

<p align="center">
<img src="img/pt_online_menu.png" width="200" alt="Criar ou entrar">
<img src="img/pt_online_teclado.png" width="200" alt="Digitar o código">
<img src="img/pt_online_sala_esperando.png" width="200" alt="Esperando o amigo">
<img src="img/pt_online_sala_pareada.png" width="200" alt="Na sala">
</p>

## 12. Evolução, despedida, fuga e soltar

Nenhum desses acontece sozinho: o jogo sempre pergunta, e você assiste.

<p align="center">
<img src="img/pt_decide_evolucao.png" width="230" alt="Evoluir?">
<img src="img/pt_decide_despedida.png" width="230" alt="Despedir?">
<img src="img/pt_decide_fuga.png" width="230" alt="Deixar ir?">
</p>

- **Evolução**: ao chegar no nível, aparece o botão vermelho. **EVOLUIR** ou
  **Manter forma**. Quem evolui por pedra usa a pedra pela mochila. Segurando uma
  Pedra Eterna, ele não evolui. Quem está no time também pode evoluir: aparece um
  botão verde.
- **Despedida**: na forma final, com pelo menos 3 dias de idade, 1 dia na forma
  final e laço 70 ou mais, ele pode se despedir. Deixa um **ovo** da mesma
  espécie, com genes melhores, mais chance de shiny e um golpe dele. Se você
  disser não, ele pergunta de novo no dia seguinte.
- **Fuga**: com as 4 barras zeradas por 1 hora, ele foge. Antes disso, chora a
  cada 15 minutos, e um único cuidado cancela. Quem foge deixa o próximo ovo
  mais fraco.
- **Soltar**: segure 3 s no Pokémon.

<p align="center"><img src="img/pt_medalha.png" width="250" alt="Medalha"></p>

## 13. Ajustes e energia

Deslize para **baixo** na tela inicial. Ali ficam a hora e os minutos, o volume
(0 a 3), a **língua** (ES, EN, FR, DE, IT, PT, JA, KO, RU) e **APAGAR TUDO** (pede
duas confirmações). Toque **OK** para aplicar, ou deslize para cancelar.
O **sol**, à direita do OK, troca o **brilho** da tela (normal, alto, baixo) na
hora, e a escolha fica guardada.
A **Pokébola**, ao lado da hora (v1.62), liga e desliga o **movimento**: com ela
verde, ele reage quando você inclina, chacoalha ou vira a placa
([Carinhos](#carinhos)).

No topo fica o botão **MANUAL**: ele mostra um QR code. Aponte a câmera do
celular e abre este manual (em português o LEIAME, nas outras línguas o README
em inglês). Qualquer toque fecha o QR e volta aos ajustes.

<p align="center">
<img src="img/pt_ajustes.png" width="250" alt="Ajustes">
<img src="img/pt_ajustes_qr.png" width="250" alt="QR do manual">
<img src="img/pt_desligar.png" width="250" alt="Desligar">
</p>

**Wi-Fi (acertar a hora sozinho):** o botão do leque, à esquerda do **OK**, abre
a tela de Wi-Fi. Toque **Procurar redes**, escolha a sua e digite a senha no
teclado (**ABC** vale uma maiúscula; **123** e **#+=** trazem números e
símbolos). Ou, pelo cabo USB, rode `python tools/wifi_usb.py` no PC. A partir
daí ele liga o Wi-Fi uns segundos por dia, acerta a hora e desliga. O fuso é
aprendido da hora que você pôs à mão (dá para corrigir com **−/+**); mudou de
fuso ou de horário de verão, acerte a hora à mão uma vez. Só a **hora** muda,
nunca o **dia** da placa, para não bagunçar a sequência e a idade. A senha fica
só na placa.

<p align="center">
<img src="img/pt_wifi_inicio.png" width="250" alt="Wi-Fi">
<img src="img/pt_wifi_lista.png" width="250" alt="Procurar redes">
<img src="img/pt_wifi_senha.png" width="250" alt="Senha">
</p>

**Atualizar pelo Wi-Fi:** quando ele acerta a hora, também confere se saiu
versão nova. Se saiu, aparece um **selo verde com uma seta** na tela inicial
(v1.58): toque nele e em **Instalar**. Também dá pelos ajustes: a tela de Wi-Fi
mostra embaixo a sua versão e o botão **Nova versão** (ou **Procurar versão
nova**, para conferir na hora). Precisa de
bateria acima da metade ou do cabo ligado. Ele baixa tudo primeiro, inclusive os
arquivos novos do cartão, e confere cada um; se a rede cair ou algo vier com
defeito, nada é mudado e dá para tentar de novo. Enquanto baixa, o seu Pokémon
fica em pausa (nada de fome nem descuido). No fim a placa reinicia sozinha na
versão nova. Se a versão nova não ligar direito, a placa volta sozinha para a
anterior, com os arquivos do cartão de antes. O save nunca é tocado. Gravar pelo
cabo continua funcionando como sempre. Uma atualização muito grande pede o zip
no PC.

<p align="center">
<img src="img/pt_wifi_versao_nova.png" width="250" alt="Nova versão">
<img src="img/pt_atualizacao.png" width="250" alt="Atualização">
<img src="img/pt_atualizacao_baixando.png" width="250" alt="Baixando">
</p>

O número ao lado da bateria, no canto da tela, é a carga em %.

**O botão de ligar:**

- **Toque curto**: apaga ou acende a tela.
- **Segurar**: pergunta como desligar.
  - **PAUSAR**: o tempo para, e ele volta igualzinho.
  - **DESLIGAR SEM PAUSA**: o relógio continua, e ele segue vivendo (e sentindo
    fome) sem você.

A tela escurece sozinha: depois de 90 segundos parado e de novo depois de 5
minutos.

---

## 14. Bugs e sugestões

Achou um defeito ou tem uma ideia? Conte por um destes caminhos:

- **GitHub:** abra uma *issue* em <https://github.com/foulusama37/TamaPoke/issues>.
- **Discord:** canal **#sugestões-e-bugs** do servidor Foulu Games, <https://discord.gg/ueU3a4pSXz>.
  Dúvidas de montagem e gravação vão no **#tamapoke-ajuda**.

Para a gente achar o problema rápido, mande:

1. a **versão** do firmware (Ajustes, deslizando para baixo na tela inicial);
2. **o que você fez** antes de dar errado, passo a passo;
3. **o que aconteceu** e **o que você esperava**;
4. uma **foto ou vídeo da tela**, se der.

Sem o save, ninguém mexe na sua placa: as correções saem num Release novo.

## 15. Para quem mexe no código

**Refazer as fotos deste manual** depois de mudar o jogo (de `test/`, com a
toolchain no PATH):

```sh
mingw32-make uibin
TAMA_MANUAL=pt ./build/tamapoke_uitests manual
TAMA_MANUAL=en ./build/tamapoke_uitests manual
cd .. && python tools/manual_fotos.py
```

O teste `manual` está no fim de `test/test_ui.cpp`. Ele monta um jogo de exemplo
e grava cada tela em `_claude_scratch/prev_man_<língua>_<tela>.ppm`.
`tools/manual_fotos.py` recorta as fotos em círculo e as põe em `docs/manual/img/`.

**Publicar uma versão** (o cartão vai no Release, não no git):

```sh
python tools/pack_sdcard_zip.py      # -> dist/TamaPoke-sdcard-vX.YY.zip (conferido)
```

Depois anexe o zip e os dois `.bin` (`build/.../TamaPoke.ino.merged.bin` como
`instalacao-completa`, `TamaPoke.ino.bin` como `atualizacao`) num Release novo.

Para as placas acharem a versão pelo Wi-Fi, gere também a lista:

```sh
python tools/ota_manifesto.py --tag vX.YY-levaNN   # -> dist/ota-vX.YY/
```

e anexe ao Release o `ota.txt` e os `sd-NNN.bin` que ela mandar (os arquivos do
cartão que mudaram desde o zip-base). As placas leem o `ota.txt` do Release
marcado como *latest*.
