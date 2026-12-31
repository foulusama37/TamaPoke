# TamaPoke: player's manual

*[Versão em português](LEIAME.md)*

TamaPoke is a Pokémon virtual pet inside a Poké Ball with a round screen. You
raise a real Pokémon: feed it, bathe it and put it to bed, train it, battle,
catch others, take on gyms and travel across nine regions.

The screens in this manual come from the game's own simulator, so they match
the board.

<p align="center"><img src="img/en_casa.png" width="300" alt="Home screen"></p>

## Contents

0. [Installing](#0-installing)
1. [Getting started](#1-getting-started)
2. [The home screen](#2-the-home-screen)
3. [Care](#3-care)
4. [Training](#4-training)
5. [Battles](#5-battles)
6. [Gyms, regions and rematch](#6-gyms-regions-and-rematch)
7. [The card](#7-the-card)
8. [Pokédex and hunting](#8-pokédex-and-hunting)
9. [Activities: adventure, Mega Expedition, mining and fishing](#9-activities)
10. [Professor's quiz](#10-professors-quiz)
11. [Connecting two boards: trade and battle](#11-connecting-two-boards-trade-and-battle)
12. [Evolution, farewell, running away and release](#12-evolution-farewell-running-away-and-release)
13. [Settings and power](#13-settings-and-power)
14. [Bugs and suggestions](#14-bugs-and-suggestions)
15. [For developers](#15-for-developers)

---

## 0. Installing

### What you need

- **The board: Waveshare ESP32-S3-Touch-AMOLED-1.75.** An ESP32-S3
  microcontroller (Wi-Fi and Bluetooth, 16 MB of flash) already built with a
  **round 466×466 AMOLED touch screen**, real-time clock, microSD reader, audio
  output and battery management with a power button. No soldering needed. Get
  the **standard** version or the **-G** (with GPS, which the game does not use).
  **Do not get the -B**: it ships with a case that does not fit the Pokéball.
  The "1.75**C**" is a different board. [Store](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm) · [wiki](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75)
- **Battery (optional, to play unplugged):** a **protected** 3.7 V LiPo, about
  1100 mAh, size **102540**, with an **MX1.25** plug (1.25 mm micro-JST). It
  charges through the board's USB. **Check the plug polarity** (red wire to +)
  before connecting: a reversed plug can damage the board.
- **microSD card** of 2 GB or more, formatted as **FAT32** (the board cannot read exFAT).
- **Pokéball case (optional):** 3D printed, by socquique: [MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi).

### Flashing

Everything comes from the repository's **[Releases](https://github.com/foulusama37/TamaPoke/releases)** page: each version
has the files ready. You need a microSD card of 2 GB or more: the game takes 1.4 GB.

> ⚠️ **A first install has two parts: the SD card (step 1) and the firmware (step 2).**
> With the firmware alone the game runs, but with basic graphics: plain backgrounds,
> simple sprites and none of the card's sounds and animations.

**1. The SD card.** The card must be **FAT32**. Cards of 64 GB or more usually come as
exFAT, which the board cannot read: reformat first (this erases the card).
Download `TamaPoke-sdcard-vX.YY.zip` and extract **everything
to the root** of the card: the `mons`, `snd`, `av`... folders sit directly on the
card, not inside another folder. These are the sprites, sounds, backgrounds and
animations, already in the screen's format. The package does **not** include
the save: you can extract it over a card in use to update, and your game stays.
Insert the card with the board off.

**2. The firmware.** Plug the board into the PC over USB and open Espressif's
flasher in Chrome or Edge: <https://espressif.github.io/esptool-js/>. Click
*Connect*, pick the board's port and flash **one** of these files:

| File | Address | When |
|---|---|---|
| `TamaPoke-vX.YY-instalacao-completa.bin` | `0x0` | first time. **Erases everything**, save included |
| `TamaPoke-vX.YY-atualizacao.bin` | `0x10000` | a board that already has the game. **Keeps the save** |

If the board does not connect, hold **BOOT**, press and release **RESET**, then
release BOOT: it enters flashing mode.

From v1.53 on, new versions also arrive **over Wi-Fi**, no PC needed (see
*Updating over Wi-Fi*, in Settings). The cable always works too.

---

## 1. Getting started

The first time it powers on, the game shows the title and the Professor, then
asks whether you are a boy or a girl. This choice changes the trainer sprite.
Tap to turn each page. His last line tells you where this manual is.

<p align="center">
<img src="img/en_intro_titulo.png" width="230" alt="Title">
<img src="img/en_intro_professor.png" width="230" alt="Professor">
<img src="img/en_intro_manual.png" width="230" alt="The Professor points to the manual">
<img src="img/en_intro_genero.png" width="230" alt="Boy or girl">
</p>

Next you pick your **starter** from the region's three. In Kanto they are
Bulbasaur, Charmander and Squirtle. It hatches from an **egg**: tap the egg 3
times, or wait 3 minutes.

The Professor also gives you **5 Poké Balls** to start with.

## 2. The home screen

At the top are the Pokémon's name, level and mood. In the middle is the scene,
which changes with its type and the time of day: from 8 pm to 6 am the night
scene appears. At the bottom are the four bars and the six buttons.

<p align="center"><img src="img/en_casa.png" width="300" alt="Home screen"></p>

**The bars** run from 0 to 100: **FOOD**, **JOY**, **ENE** (energy) and **HYG**
(hygiene). When one drops below 35, a bubble shows what it needs.

**The six buttons**, left to right:

| Button | What it does |
|---|---|
| 🍓 Food | Opens the berries (see [Care](#3-care)) |
| 🥊 Train | A minigame for each stat ([Training](#4-training)) |
| 🌿 Grass | Looks for a wild Pokémon to battle |
| 🗺️ Activities | Adventure, Mega Expedition, mining and fishing ([Activities](#9-activities)) |
| 🌙 Light | Turns the light off to sleep, or wakes it up |
| 🛁 Bath | Cleans up the mess and fills hygiene |

**Gestures on the home screen:**

| Gesture | Opens |
|---|---|
| Swipe up | [The card](#7-the-card) |
| Swipe down | [Settings and clock](#13-settings-and-power) |
| Swipe left | [Pokédex](#8-pokédex-and-hunting) |
| Swipe right | [Region map](#6-gyms-regions-and-rematch) |
| Tap the Pokémon | Pet it: +5 joy, +1 bond ([more ways to pet](#petting)) |
| Hold the Pokémon for 3 s | Asks whether to release it |

<a id="petting"></a>
**Petting (v1.62).** It reacts differently to each touch:

| With your finger, on the Pokémon | What it does |
|---|---|
| Tap the head | Nods |
| Tap the belly | Wobbles |
| Stroke from side to side | Melts, and it counts as petting |
| Double tap | Hops |
| 5 taps in a row | Tickles: it keeps bouncing |
| 14 taps in a row | Gets annoyed and turns its back. For 5 seconds, petting gives no joy |
| Draw a circle | Spins around twice |

<p align="center"><img src="img/mimos.gif" width="260" alt="Petting"></p>

It can also react to **moving the board**. This is off by default: turn it on
with the Poké Ball button next to the time, in [Settings](#13-settings-and-power).

| With the board | What it does |
|---|---|
| Tilt to one side | Walks downhill |
| Shake it hard | Gets dizzy (−4 joy) |
| Screen down for 2 s | Goes to sleep. The Light button wakes it |

**Visitors.** Now and then someone shows up on screen. Tap them:

- **"!" (trainer)**: a trainer wants to battle. They wait up to 8 minutes.
- **Nurse**: comes every 7 minutes, but only if someone on the team is hurt.
  She stays 2 minutes. Tapping her heals the whole team.
- **Professor**: comes every 11 minutes and stays 3. Tapping him opens the
  [quiz](#10-professors-quiz).

<p align="center"><img src="img/en_comida.png" width="260" alt="Food menu"></p>

## 3. Care

The bars drop over time (per minute, while awake):

- **Food** −2
- **Energy** −1 (−2 if it is chubby)
- **Hygiene** −1, and each mess takes 4 more. Up to 3 messes.
- **Joy** −1, and it drops faster when hungry or dirty.

**Eating.** The food button opens 3 berries and a treat:

- Berry: +25 food. Heals 15% HP and restores PP.
- Its **favourite** berry: +35 food, +10 joy, +2 bond, heals 30%. Try them to
  find out which one it is.
- Treat (Casteliacone): +10 food and +12 joy, but it is fattening.

**Sleep.** While asleep, energy rises by 6 per minute, the other bars drop much
more slowly, and HP and PP recover.

**Bath.** Removes all the mess, fills hygiene and gives +1 bond.

**Slip-ups.** Any bar reaching 10 or less counts as a slip-up and costs 1 bond
(at most one per hour). Slip-ups do not delay evolution, but they make the egg it
leaves at farewell weaker.

**Daily streak.** The first care action each day counts. It gives:

- +4 bond and +120 EXP;
- a Poké Ball and, 1 time in 4, a special ball too;
- a Great Ball every 7 days in a row, and an Ultra Ball every 30;
- celebrations at 3, 7, 30 and 100 days.

**Bond.** Starts at 60 and rises by at most 20 a day. Below 60, it may
**disobey** in battle (up to 1 turn in 5).

## 4. Training

The train button opens the stat picker. Since **v2.0**, every stat has **its own
minigame**:

| Stat | Minigame |
|---|---|
| HP | **Breath**: rhythm |
| Attack | **Rock Smash**: fast taps |
| Defense | **Guard**: block the side of the attack |
| Sp. Atk | **Punching bag**: hit the weakness |
| Sp. Def | **Focus**: repeat the sequence |
| Speed | **Race**: hold and release |

<p align="center">
<img src="img/en_treino_escolha.png" width="250" alt="Pick a stat">
</p>

They all count the same way: every 2 points become 1 training point (EV) in that
stat, up to 12 per session. The cap is 100 per stat and 200 in total. It needs 30
energy and costs 12. Every 12 points earn a Poké Ball (at most 2 per session), and
high scores give Great and Ultra Balls.

<p align="center">
<img src="img/en_treino_folego.png" width="230" alt="Breath">
<img src="img/en_treino_quebra.png" width="230" alt="Rock Smash">
<img src="img/en_treino_guarda.png" width="230" alt="Guard">
</p>
<p align="center">
<img src="img/en_treino_rodada.png" width="230" alt="Punching bag">
<img src="img/en_treino_concentra.png" width="230" alt="Focus">
<img src="img/en_treino_corrida.png" width="230" alt="Race">
</p>

**Breath (HP).** Notes fall down two lanes. When one reaches its ring, tap **that
half** of the screen. There are 16 notes, and the beat speeds up little by little.
- On time: +2. Close: +1. Every 5 in a row: +2.

**Rock Smash (Attack).** Tap fast to break the rock, in 15 seconds. Each rock is
harder than the last, and the damage does not heal.
- Every 3 punches: +1. Every rock broken: +2.

**Guard (Defense).** The attack comes from one of 4 sides. Tap that side (the
screen is split into an X) before it arrives. There are 12 attacks.
- Block: +2. At the last moment (perfect): +3. From 3 in a row: +1 more.
- Wrong side or too late: the attack lands.

**Punching bag (Sp. Atk).** Hit the weakness of the type shown on the bag, for 15
seconds.
- Super effective: +3 (+1 more for every 3 in a row). Neutral: +1.
- Resisted: you lose almost 1 second.

**Focus (Sp. Def).** The 4 slices of the X light up in an order, then you repeat
it. A tap anywhere in a slice counts. The sequence starts at 3 and grows up to 8.
- Each right tap: +1. Each full sequence: +2.
- A wrong slice, or 6 seconds without tapping, uses 1 of 3 chances, and the same
  sequence is shown again.

**Race (Speed).** Hold your finger to fill the bar and release in the **green
band** for a sprint. Holding too long tires your Pokémon out. It ends when you or
the rival crosses the flag.
- In the green: +2. In the middle of the green: +3. Beating the rival: +5.

## 5. Battles

A battle starts from the **grass** button, a trainer's **"!"**, the
[gym](#6-gyms-regions-and-rematch) or a rematch.

To battle, your Pokémon must be awake, with at least 20 energy and 25% HP. Each
battle costs 8 energy. The grass button waits 60 seconds between searches.

<p align="center">
<img src="img/en_bat_elegir.png" width="250" alt="Pick a move">
<img src="img/en_bat_bolsa.png" width="250" alt="Bag">
<img src="img/en_bat_equipo.png" width="250" alt="Switch Pokémon">
</p>

**On the battle screen:**

- **Move card** (bottom): the arrows change the move, and tapping the card attacks.
- **Bag** (right): potions and Poké Balls.
- **Team** (lower left): switches the Pokémon that is fighting.
- **Run** (middle left): wild battles only.
- **Mega** (upper left): appears when it holds its own Mega Stone. Once per
  battle.

A fainted Pokémon stays down until the battle ends: only a **Revive** brings it
back during the fight.

**Catching.** Throw a ball from the bag. While the ball wobbles, **tap the
screen**: each tap helps a little. The odds also go up when the wild Pokémon is
weak, asleep or frozen, and with better balls. The catch joins your team, or the
bank if the team is full.

<p align="center">
<img src="img/en_bat_bola.png" width="250" alt="Wobbling ball">
<img src="img/en_bat_vitoria.png" width="250" alt="Victory">
</p>

**Victory.** Shows the EXP earned, any level-up and the loot. The rest of the team
gets a quarter of the EXP too.

**Wild Pokémon:**

- appear at a level close to yours;
- 1 in 128 is **shiny**;
- ones from the current region appear more often, as do ones from your Pokémon's
  habitat; Ghost and Poison types appear more at night;
- 1 search in 10 peeks into the next region, which is still locked;
- **legendaries**: after a region's 8 badges, every search has a 3% chance of
  bringing a legendary from that region or an earlier one.

The automatic "!" is always a trainer, with 1 to 3 Pokémon.

### Double battles (v1.59)

Now and then a battle is **2 against 2**: about 15% of the searches in the
grass bring two wild Pokémon, and 15% of the "!" are a pair of trainers (the
alert shows two people). You need at least two Pokémon standing in your team.

<p align="center">
<img src="img/en_dupla_golpe.png" width="250" alt="Double battle">
<img src="img/en_dupla_alvo.png" width="250" alt="Picking the target">
<img src="img/en_dupla_troca.png" width="250" alt="Switching one of the two">
</p>

- Your **first two** Pokémon go in. The yellow arrow shows whose turn it is to
  choose.
- Pick one's move and **tap the foe** it should hit; then do the same for the
  other. Moves that hit both foes, or everyone, don't ask for a target. Some
  support moves can be aimed at your partner.
- When a move hits more than one target, the message says who it was effective
  on: "It's super effective on PIDGEY!" (v1.60).
- **Switching, the bag and Mega** use the same buttons. Switching or using an item
  only takes that Pokémon's turn; the other one still picks its own.
- When one of yours faints, you choose who comes in, until the team runs out.
  The foe sends its next one too. A trainer pair brings 2 Pokémon, or 4 if you
  have four or more standing.
- **Catching**: wild Pokémon only, when just **one** is left standing, and
  before you choose that round's moves. Knock out the one you don't want.
  The ball uses up the turn of both your Pokémon.
- **Prize**: beating a trainer pair always gives a special ball, on top of any
  loot.
- **EXP**: full for each of your Pokémon that faced the defeated foe, and a
  quarter for the rest of the team.
- The Pokémon marked for the [hunt](#8-pokédex-and-hunting) and legendaries always
  show up alone.

**There is no shop.** Balls come from daily care, training, leader and medal
prizes, battle loot and the adventure.

## 6. Gyms, regions and rematch

Swipe **right** on the home screen to open the map. The region you are in has the
**Gyms** and **Medals** buttons.

<p align="center">
<img src="img/en_mapa.png" width="250" alt="Map">
<img src="img/en_ficha_5_gimnasio_listo.png" width="250" alt="Gym">
</p>

**The gym.** Every leader has **3 trainers** in front, which you beat in order.
Only then does the **CHALLENGE** button light up. Each region has **13
challenges**: 8 leaders (the badges), the Elite Four and the Champion.

Each leader you beat gives the badge, a **TM** of their type (TMs never run out)
and an evolution stone or some balls.

<p align="center"><img src="img/en_bat_insignia.png" width="260" alt="New badge"></p>

**Level cap.** Above the cap, your Pokémon fights at the cap level. The cap is the
level of the next challenge's ace plus 3. Once you finish a region, the cap is
gone.

**Travelling.** After the Champion, the same button takes you to the next region
(Kanto, Johto, Hoenn, Sinnoh, Unova, Kalos, Alola, Galar, Paldea). On the map you
can travel back and forth freely. Each region keeps its own team, main Pokémon
and badges, and on your first visit you get that region's starter.

<p align="center">
<img src="img/en_mapa_coronado.png" width="250" alt="Region finished">
<img src="img/en_revancha.png" width="250" alt="Rematch">
</p>

**Rematch.** Once a region is finished, the map shows **REMATCH**: the 13
challenges again, all at the Champion's level, with Megas and better prizes (but
no badges).

## 7. The card

Swipe **up** on the home screen. Swipe sideways to change pages, and tap the
title to go back.

<p align="center">
<img src="img/en_ficha_0_perfil.png" width="230" alt="Profile">
<img src="img/en_ficha_1_stats.png" width="230" alt="Battle stats">
<img src="img/en_ficha_2_golpes.png" width="230" alt="Moves">
</p>

- **Profile**: the ball it came in, the streak, bond, favourite berry and age.
  Tap the name to give it a nickname.
- **Battle**: stats, ability (tap it to read what it does) and weaknesses.
- **Moves**: the 4 moves in use are at the top. Below are the moves it knows and
  the TMs it can learn (marked "TM"). Tap to equip one, or to read its
  description.

<p align="center">
<img src="img/en_ficha_3_bolsa.png" width="230" alt="Bag">
<img src="img/en_ficha_3_bolsa_objeto.png" width="230" alt="Item">
<img src="img/en_ficha_4_equipo.png" width="230" alt="Team">
</p>

- **Bag**: the tabs are Held, Battle, Balls, Stones and Key, and the SORT button
  changes the order. Battle items are used directly. A held item opens its own
  page, with **HOLD IT** and **GIVE** (give it to someone else on the team).
  Evolution stones are used directly.
- **Team**: the circle on the left makes that one your main Pokémon. The arrow on
  the right sends it to the bank, and tapping the row shows its moves. At the
  bottom is the **CONNECT** button
  ([trade and battle between boards](#11-connecting-two-boards-trade-and-battle)).

<p align="center">
<img src="img/en_ficha_4_banco.png" width="230" alt="Box">
<img src="img/en_ficha_6_entrenador.png" width="230" alt="Trainer card">
<img src="img/en_ficha_8_progreso.png" width="230" alt="Progress">
</p>

- **Box (bank)**: 32 boxes of 30 Pokémon. Tap one to bring it to the team, and X
  releases it (after a confirmation). A padlock marks anyone above the level you
  can use in this region.
- **Trainer card**: wins, catches, Pokédex and badges.
- **Progress**: the level, how far the next one is, the cap and evolution (the
  level it evolves at, or the stone it needs).

The **medals** (from the map button) are 30 achievements: levels, streak, bond,
Pokédex, catches, wins, shiny, Mega, rematch, and one for each finished region.
Each one gives a prize.

<p align="center"><img src="img/en_ficha_7_medallas.png" width="250" alt="Medals"></p>

## 8. Pokédex and hunting

Swipe **left** on the home screen. The Pokédex has 1025 Pokémon, 16 per page.

<p align="center">
<img src="img/en_dex_estados.png" width="250" alt="The three states">
<img src="img/en_dex_ficha.png" width="250" alt="Registered">
</p>

Each Pokémon shows up in one of three ways:

- **In colour**: registered (you have had it).
- **Grey-blue**: **seen**. You battled it, or it showed up on an adventure.
- **Dark**: never seen.

A registered Pokémon shows its sprite, cry, types and Pokédex text. The arrow
switches between normal, shiny, forms and Mega.

<p align="center">
<img src="img/en_dex_visto.png" width="250" alt="Seen: HUNT">
<img src="img/en_dex_cacando.png" width="250" alt="Hunting">
</p>

**Hunting.** Tapping a **seen** Pokémon shows it with a **HUNT** button. While you
hunt:

- **1 in 4** grass searches brings it, if it lives in that region;
- a legendary comes **1 in 10**, and only after the 8 badges;
- you hunt one species at a time: hunting another switches the hunt;
- the hunt ends when you catch the Pokémon;
- it only affects the grass, not the adventure;
- on the grid, the hunted Pokémon gets an orange ring.

A seen Pokémon that does not live in that region's grass shows "Not in the grass
here".

<a id="9-adventure"></a>
## 9. Activities

The map button on the home screen opens the **ACTIVITIES** menu (v1.63).

<p align="center"><img src="img/en_at_menu.png" width="250" alt="Activities menu"></p>

While any of these screens is open, time stops for your main Pokémon: its bars
do not drop and no care mistakes are counted.

### Adventure

Sends your main Pokémon out on a **trip**. The screen shows
the trip: it walks, plays, meets other Pokémon, fights, finds items and naps.
While it is away, the bars do not drop.

<p align="center">
<img src="img/en_aventura.png" width="250" alt="Adventure">
<img src="img/en_aventura_resumo.png" width="250" alt="Summary">
</p>

Tap **FINISH** to see the summary. The clock keeps counting even with the board
off:

- it counts up to **8 hours**, and after 2 hours time counts half;
- **EXP**: the main Pokémon gains about 1/4 of a level per hour, the rest of the
  team half of that, and up to 6 from the bank a quarter (always within the cap);
- a Pokémon already at the [level cap](#6-gyms-regions-and-rematch) gets no EXP:
  the summary shows **CAP Lv.X** in yellow. Beat the next gym to raise the cap;
- **items**: one roll every 40 minutes (at most 8): medicine, held items, balls,
  stones and, rarely, a Mega Stone or the Shiny Potion.

### Mega Expedition

Three Pokémon from your **boxes** leave for **8 hours** to look for the Mega
Stone **you choose**, and come back with shards of it. Once you have them all,
the stone goes to your bag.

<p align="center">
<img src="img/en_at_pedra.png" width="250" alt="Choosing the stone">
<img src="img/en_at_equipe.png" width="250" alt="Choosing who goes">
<img src="img/en_at_fora.png" width="250" alt="The three on their way">
<img src="img/en_at_volta.png" width="250" alt="Stone complete">
</p>

1. **Which stone?** You see the stones of Pokémon you have owned. Browse with the
   arrows or by swiping sideways, then tap **CHOOSE**. Each stone takes **20
   shards**, or **30** for a legendary.
2. **Who goes?** The best three are already picked. Tap one to swap it. Only one
   of each species can go, so you need three different species in your boxes.
3. Tap **SEND**. The clock keeps counting even with the board off, and a **red
   dot** shows up on the map button when they are back.

**The green arrows** show how much each one helps: one for going, one more if it
shares a type with the Mega, and one more at level 45 or above.

| Arrows of all three, added up | Shards |
|---|---|
| 8 or 9 | 3 |
| 5 to 7 | 2 |
| 3 or 4 | 1 |

The three stay in their box, so you can still use them during the expedition.
Your main Pokémon stays home, and its time only stops while the expedition
screen is open, so you can leave that screen on.

### Mining

Break the wall and keep what you find. Each wall hides 2 or 3 items. Your main
Pokémon needs 30 energy and spends 12, as in [training](#4-training).

<p align="center">
<img src="img/en_at_mina.png" width="250" alt="Mining">
<img src="img/en_at_fim.png" width="250" alt="What was found">
</p>

- **Pickaxe** (blue): precise, and cracks the wall only a little.
- **Hammer** (red): breaks a wider area but cracks the wall **twice** as much.
- The **crack** at the top grows with every hit. If it reaches the end, the wall
  collapses and you keep only what you had fully uncovered.
- The grey **iron** pieces do not break: hit around them.
- The **X** leaves early, with two taps.

You can find Revives, evolution stones, other items and the **Mega Shard** (up to 3 a
day), which works for **any** Mega Stone: on the stone screen, tap **USE**.

### Fishing

Cast the line and fish for items (v2.0). As in mining, your main Pokémon needs 30
energy and spends 12. Each game has **3 casts**.

<p align="center">
<img src="img/en_at_pesca.png" width="230" alt="Cast">
<img src="img/en_at_pesca_morde.png" width="230" alt="The bite">
<img src="img/en_at_pesca_puxa.png" width="230" alt="Reel in">
</p>

1. **Cast:** tap the water. The float lands there.
2. **Hook:** a shadow swims to the float, nibbles a few times as a feint, then
   bites for real: a **"!"** appears. Tap right then. Tap too early and the
   shadow swims off and another one comes (the cast is not lost). Wait too long
   and it gets away.
3. **Reel in:** hold your finger to move the green band on the right up, and let
   go to move it down. While the fish is inside the band, the bar on the left
   fills. When it is full, you caught it.

The size of the shadow tells you what is coming: **small** ones bring Poké Balls,
Potions and berries; **medium** ones, Great Balls, Net Balls, Revives and Mystic
Water; **large** ones, Ultra Balls, Water Stones, Rare Candy, King's Rock, Prism
Scale and other rare items. A **Water**-type main Pokémon gets more time to hook,
a bigger band and more large shadows.

At the end, what you caught shows up under **YOU FOUND** and goes to the bag. Two
taps at the top of the screen leave early.

## 10. Professor's quiz

When the Professor appears on the home screen, tap him. There are 5 questions: a
Pokémon's type, what it evolves into, a move's type, the heaviest one, which move
it learns, and "Who's that Pokémon?".

<p align="center"><img src="img/en_quiz.png" width="250" alt="Quiz"></p>

**Prizes:**

| Right answers | Prize |
|---|---|
| 2 | Super Potion |
| 3 | Hyper Potion |
| 4 | Max Potion |
| 5 | 2 Rare Candy, or (1 in 20) the **Shiny Potion**, which makes your main Pokémon shiny |

## 11. Connecting two boards: trade and battle

On the card's **Team** page, tap **CONNECT**. The other board must be nearby with
the same screen open. Tap it and choose **TRADE** or **BATTLE**.

<p align="center">
<img src="img/en_conectar_placas.png" width="230" alt="Looking for boards">
<img src="img/en_duelo_pergunta.png" width="230" alt="Trade or battle">
</p>

**Trade.** Each player picks a Pokémon from the team or the box, and both confirm.
- Its held item travels with it.
- Trade evolutions happen on arrival.
- Anyone arriving above the cap goes to the box.
- The newcomer is registered in your Pokédex.

<p align="center">
<img src="img/en_troca_lista.png" width="230" alt="Pick">
<img src="img/en_troca_resumo.png" width="230" alt="Confirm">
</p>

**Battle.** The player who invites sets the rules: single (1v1, 3v3 or 6v6) or
double, and items (none, up to 3, or free). Everyone fights at **level 50** and nobody disobeys.
Each choice has 60 seconds, and the flag gives up (tap it twice). **Your save
never changes**: only the win/loss/draw record does.

<p align="center">
<img src="img/en_duelo_regras.png" width="230" alt="Rules">
<img src="img/en_duelo_escolha.png" width="230" alt="Pick the team">
</p>

**Doubles between boards (v1.61).** On the rules screen, tap **DOUBLE** and pick
2v2, 4v4 or 6v6. Each player fights with two Pokémon at once, as in
[double battles](#5-battles). The other rules are the same, and the 60 seconds
count for each of the two. It works nearby and in the online room.
- Both boards need v1.61 or newer. If the other one is older, the button is
  greyed out.
- You need at least two Pokémon in your team.

<p align="center">
<img src="img/en_dupla_regras.png" width="230" alt="Doubles rules">
<img src="img/en_dupla_placas.png" width="230" alt="Doubles between boards">
</p>

**From afar, over the internet (v1.55).** On the **CONNECT** screen, tap **ONLINE**.
One board taps **CREATE ROOM** and shows a 4-letter code. The other taps **JOIN**
and types that code. Once both are in the room, the other board shows up in the
list and everything works the same: trades, battles, same rules.
- It uses the Wi-Fi saved in the settings (see *Wi-Fi* in the settings). Without it, the button tells you.
- Both boards need v1.55 or newer.
- **LEAVE ROOM** goes back to the local radio.

<p align="center">
<img src="img/en_online_menu.png" width="200" alt="Create or join">
<img src="img/en_online_teclado.png" width="200" alt="Type the code">
<img src="img/en_online_sala_esperando.png" width="200" alt="Waiting for a friend">
<img src="img/en_online_sala_pareada.png" width="200" alt="In the room">
</p>

## 12. Evolution, farewell, running away and release

None of these happens on its own: the game always asks, and you watch.

<p align="center">
<img src="img/en_decide_evolucao.png" width="230" alt="Evolve?">
<img src="img/en_decide_despedida.png" width="230" alt="Say goodbye?">
<img src="img/en_decide_fuga.png" width="230" alt="Let it go?">
</p>

- **Evolution**: when it reaches the level, a red button appears. Choose
  **EVOLVE!** or **Keep form**. Stone evolutions use the stone from the bag. It
  does not evolve while holding an Everstone. Team members can evolve too: a green
  button appears.
- **Farewell**: in its final form, at least 3 days old, 1 day in that form and
  with bond 70 or more, it may say goodbye. It leaves an **egg** of the same
  species, with better genes, higher shiny odds and one of its moves. If you say
  no, it asks again the next day.
- **Running away**: with all 4 bars at zero for 1 hour, it runs away. Before that
  it cries every 15 minutes, and a single care action cancels it. One that runs
  away leaves the next egg weaker.
- **Release**: hold the Pokémon for 3 s.

<p align="center"><img src="img/en_medalha.png" width="250" alt="Medal"></p>

## 13. Settings and power

Swipe **down** on the home screen. There you set the hour and minutes, the volume
(0 to 3), the **language** (ES, EN, FR, DE, IT, PT, JA, KO, RU) and **ERASE ALL**
(which asks twice). Tap **OK** to apply, or swipe to cancel.
The **sun** to the right of OK switches the screen **brightness** (normal, high,
low) right away, and your choice is saved.
The **Poké Ball** next to the time (v1.62) turns **motion** on and off: when it is
green, your Pokémon reacts when you tilt, shake or turn over the board
([Petting](#petting)).

At the top is the **MANUAL** button: it shows a QR code. Point your phone camera
at it to open this manual (the Portuguese LEIAME when the game is in Portuguese,
this English README otherwise). Any tap closes the QR and returns to Settings.

<p align="center">
<img src="img/en_ajustes.png" width="250" alt="Settings">
<img src="img/en_ajustes_qr.png" width="250" alt="Manual QR code">
<img src="img/en_desligar.png" width="250" alt="Turn off">
</p>

**Wi-Fi (sets the clock by itself):** the fan button, left of **OK**, opens the
Wi-Fi screen. Tap **Find networks**, pick yours and type the password on the
keyboard (**ABC** gives one capital letter; **123** and **#+=** bring numbers and
symbols). Or, over the USB cable, run `python tools/wifi_usb.py` on the PC. From
then on it turns Wi-Fi on for a few seconds a day, sets the time and turns it
off. The time zone is learned from the time you set by hand (fix it with
**−/+**); if your time zone or daylight saving changes, set the time by hand
once. Only the **time of day** changes, never the board's **day**, so the
streak and age stay right. The password stays on the board only.

<p align="center">
<img src="img/en_wifi_inicio.png" width="250" alt="Wi-Fi">
<img src="img/en_wifi_lista.png" width="250" alt="Find networks">
<img src="img/en_wifi_senha.png" width="250" alt="Password">
</p>

**Updating over Wi-Fi:** when it sets the clock, it also checks for a new
version. If there is one, a **green badge with an arrow** shows on the home
screen (v1.58): tap it, then **Install**. You can also go through the settings:
the bottom of the Wi-Fi screen shows your version and a **New version** button
(or **Check for updates**, to check right away). The battery must
be above half, or the cable plugged in. It downloads everything first, including
new files for the SD card, and checks each one; if the network drops or
something arrives damaged, nothing is changed and you can try again. While it
downloads, your Pokémon is paused (no hunger, no care mistakes). At the end the
board restarts by itself on the new version. If the new version does not start
properly, the board goes back to the old one by itself, with the old card files.
The save is never touched. Flashing over the cable still works as always. A very
large update asks you to use the zip on a PC.

<p align="center">
<img src="img/en_wifi_versao_nova.png" width="250" alt="New version">
<img src="img/en_atualizacao.png" width="250" alt="Update">
<img src="img/en_atualizacao_baixando.png" width="250" alt="Downloading">
</p>

The number next to the battery, at the edge of the screen, is the charge in %.

**The power button:**

- **Short press**: turns the screen off or on.
- **Hold**: asks how to turn off.
  - **PAUSE**: time stops, and it comes back exactly the same.
  - **OFF, NO PAUSE**: the clock keeps running, and it keeps living (and getting
    hungry) without you.

The screen dims on its own: after 90 seconds idle, and again after 5 minutes.

---

## 14. Bugs and suggestions

Found a bug or have an idea? Tell us through one of these:

- **GitHub:** open an *issue* at <https://github.com/foulusama37/TamaPoke/issues>.
- **Discord:** the **#sugestões-e-bugs-suggestions** channel on the Foulu Games
  server, <https://discord.gg/ueU3a4pSXz>. Building and flashing questions go to **#tamapoke-ajuda-help**.

To help us find it fast, include:

1. the firmware **version** (Settings: swipe down on the home screen);
2. **what you did** before it went wrong, step by step;
3. **what happened** and **what you expected**;
4. a **photo or video of the screen**, if you can.

Fixes ship in a new Release; nobody needs access to your board or save.

## 15. For developers

**Retaking the photos in this manual** after changing the game (from `test/`, with
the toolchain on PATH):

```sh
mingw32-make uibin
TAMA_MANUAL=pt ./build/tamapoke_uitests manual
TAMA_MANUAL=en ./build/tamapoke_uitests manual
cd .. && python tools/manual_fotos.py
```

The `manual` test is at the end of `test/test_ui.cpp`. It builds a sample game and
saves each screen to `_claude_scratch/prev_man_<language>_<screen>.ppm`.
`tools/manual_fotos.py` crops the photos into circles and puts them in
`docs/manual/img/`.

**Publishing a version** (the card goes in the Release, not in git):

```sh
python tools/pack_sdcard_zip.py      # -> dist/TamaPoke-sdcard-vX.YY.zip (verified)
```

Then attach the zip and both `.bin` files (`build/.../TamaPoke.ino.merged.bin` as
`instalacao-completa`, `TamaPoke.ino.bin` as `atualizacao`) to a new Release.

For boards to find the version over Wi-Fi, also build the list:

```sh
python tools/ota_manifesto.py --tag vX.YY-levaNN   # -> dist/ota-vX.YY/
```

and attach to the Release the `ota.txt` and any `sd-NNN.bin` it names (the card
files that changed since the base zip). Boards read `ota.txt` from the Release
marked *latest*.
