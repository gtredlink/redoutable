# REDOUTABLE (`v0.4.2`) — Manuel Utilisateur Complet (FR)

**REDOUTABLE** est un firmware autonome de **« Live-Coding par Blocs » & Synthèse Mathématique** pour le **M-VAVE FM-1**, inspiré de **Strudel / TidalCycles**, **Sonic Pi**, **FoxDot**, **MusicLab** et **Loopmaster** — intégralement jouable sur le boîtier (sans clavier d'ordinateur).

---

## 1. Navigation multi-pages & Ergonomie des 14 Boutons

Chaque bouton principal ouvre sa vue ; **rappuyer dessus** fait défiler ses pages numérotées (`1/2`, `2/2` ou `1/3`, `2/3`, `3/3`). Chaque action confirmée affiche une **notification (toast)** en haut de l'écran.

| Bouton | Rôle (1 clic / multi-pages / Shift) |
| :--- | :--- |
| **`HOME`** | **Terminal Code Global Live** (8 pistes `T1..T8`, **72 Packs en 12 styles × 6**, FX rapides) |
| **`SEQ`** | **8 Scènes (`A–H`) & Song Arranger (16 étapes)** pour structurer un morceau complet (chaque scène conserve ses mutes, motifs & blocs) |
| **`EDIT`** | **Cycle 3 pages** : **`1/3 Blocs`** (chaîne **dynamique `[SRC > B1..B12 +]`**, **16 types** + `ALGO` **48 recettes en 12 catégories**) → **`2/3 Notes`** → **`3/3 Piano -> Code`** |
| **`REC`** | **Enregistrement Boucle Live** (`Piano -> Code` direct sur le cycle qui tourne) |
| **`ENV`** | **Cycle 2 pages** : **`1/2 Voix & Math`** (32 Classiques + **32 Formules Math** via `SEL` Shift) ↔ **`2/2 Math Sculpt`** (`MOD / FOLD / P-ENV / NOISE`, sauvegardé en Flash) |
| **`FX`** | **Cycle 2 pages** : **`1/2 Delay & DJ Filt`** (Ping-Pong, LP/HP, Crush) ↔ **`2/2 Reverb & Chorus`** (Reverb stéréo, Size, Chorus BBD, Punch) |
| **`LFO`** | **Modulateur LFO cyclique** (`1/8c..8c`, 8 vitesses, 4 ondes, **6 cibles** : `FILT/TONE/DLY/PAN/REV/CHOR`) |
| **`ARP`** | **Générateur de motifs** (8 styles, densité `1..16`, `1..3` oct, **64 seeds**) + **`Noire 10` (`TEST`)** avant de valider avec `SAVE` |
| **`GLO`** | **Appui court** : **`1/2 Tempo/Gamme/Accords`** (`K1 BPM`, `K2 Note`, `K3 Gamme`, `K4 Prog`) ↔ **`2/2 Système/Langue/Flash`** · **Appui long (≥ 0.45 s)** : **Aide ROM bilingue de la page courante** (`K1` page préc./suiv., `K4` FR/EN) ; depuis GLO, elle ouvre les fiches générales Notation et Démarrage rapide |
| **`SEL`** | **Touche `SHIFT` pure** : `SEL + B1–8` Mute · `SEL + ALGO` catégories Strudel / BPM, `SEL + K1` banque Math · `SEL + OCT-/+` Octave · `SEL + N11` Effacer bloc |
| **`SAVE`** | **Appui court** : sauvegarde rapide du projet complet dans le **slot sélectionné** (8 pistes × 8 Scènes `A–H` × 12 blocs dynamiques + Math Sculpt + FX + song) · **Appui long (≥ 0.45 s)** : **menu 8 slots** (`K1` / Blanches `1–8` choisir, `SAVE` écrire, `PLAY` charger) · En `DRAFT` / `ARP` : **hot-swap quantifié au cycle suivant** |
| **`PLAY`** | Démarre / Arrête l'horloge cyclique depuis n'importe quelle vue |
| **`OCT-` / `OCT+`** | **Mode hybride** : **`◄ / ►`** dans `EDIT 1/3` (slots `SRC..B6`), `EDIT 2/3` (pas `1..8`), `SEQ` (étapes Song `1..16`) et `Aide` · **Octave (`-2..+2`)** du clavier live (`B9–16`) et `DRAFT` · **Maintien 5 s ensemble** = `UBOOT` |

> **Encodeurs** : **`SELECT`** = Piste `T1..T8` partout · **`ALGO`** = **48 Fonctions Strudel** en `EDIT 1/3` (`SEL + ALGO` = **12 catégories**) ou **les 72 Packs dans l'ordre** sur `HOME` (continue dans le Style suivant) (`SEL + ALGO` = BPM rapide) · **`PRESET`** = **12 Styles** sur `HOME`, **Voix/Math** sur `ENV`, **Styles** sur `ARP`.

### Répartition du mini-clavier physique FM-1 (LEDs sans scintillement)
- **Touches BLANCHES `1–8` (bas gauche)** : Sélectionner piste `T1–T8` (`B1–8` en `ENV 1/2` = Voix `1–8`, **`SEL + B1–8`** = **Mute / Unmute `T1–T8`** avec LEDs de statut!).
- **Touches BLANCHES `9–16` (bas droite)** : **Jouer en live** la piste active dans la gamme globale (et en `EDIT 2/3` : écrire directement la note sur le pas actif!).
- **Touches NOIRES `1–8` (haut)** : **Scènes `A–H`** (`HOME`/`SEQ` — en `SEQ`, **`K4`** règle la lettre de scène de chaque pas de song), Slots `SRC..B6` (`EDIT 1/3`), Pas `1–8` (`EDIT 2/3`), Sends FX `T1–T8` (`FX`).
- **NOIRE `9`** : **Shift Banque `T1–4 ↔ T5–8`** (`SEL + N9` = Scène suivante) · **NOIRE `10`** : **`TEST` (écoute solo 1–2 cycles même à l'arrêt !)** · **NOIRE `11`** : Toggle `SONG` (`SEL + N11` en `EDIT 1/3` = effacer bloc).

---

## 2. Vue `HOME` — Code Global & 72 Packs en 12 Styles (6 par style)

![Code Global Live](docs/screens/main.png)

- **Démarrage à vide (`INIT`)** : silencieux après le **splashscreen SNLE sous-marin**, aucune fonction pré-appliquée.
- **12 Grands Styles (`PRESET`) × 6 Presets (`ALGO` ou `K1`) = 72 Packs complets 8 pistes** :
  - **`CLUB`** : `CYBER, ACID, TECHNO, HOUSE, TRANCE, HARDTC` · **`CHILL`** : `LOFI, AMBI, CHILL, DRONE, DOWNTP, SLEEP`
  - **`BASS`** : `DUB, DNB, TRAP, GARAGE, JUNGLE, HALFTM` · **`RETRO`** : `CHIP, SYNTHW, ELECTR, DISCO, ITLDSC, VAPOR`
  - **`WORLD`** : `AFRO, ORIENT, LATIN, ZEN, BALKAN, REGGAE` · **`IDM`** : `IDM, GLITCH, MINIML, CINEMA, BREAKC, MICRO`
  - **`ACID`** : `303RAW, SQUELC, ACIDHS, ACIDTK, DETRT, RAVE` · **`MODUL`** : `TURING, WESTC, BUCHLA, KARPL, FORMNT, BYTEBT`
  - **`GROOV`** : `FUNK, NEOSUL, JAZHOP, BOOMB, NUJAZ, AFROBT` · **`DARK`** : `EBM, INDUS, DARKWV, WITCH, PHONK, CYBDK`
  - **`SPACE`** : `BERLIN, KOSMIK, PSYCHL, GOA, ORBIT, NEBULA` · **`LIVE`** : `STRUDL, ALGORV, TIDAL, SONCPI, POLYRY, CANON`

---

## 3. Vue `EDIT` (`1/3`, `2/3`, `3/3`) — Pipeline 12 Blocs, Éditeur de Notes & Piano -> Code

![Blocs Strudel 1/3](docs/screens/edit-blocks.png) ![Éditeur de Notes 2/3](docs/screens/edit-notes.png) ![Piano -> Code 3/3](docs/screens/draft-piano.png)

- **`EDIT 1/3` — Pipeline Dynamique 12 Blocs (`[SRC] > [B1..B12 +]`) — 16 Types & 48 Recettes `ALGO`** :
  - **Chaîne dynamique** : n'affiche que les blocs actifs + un slot **`+`** à droite (compteur `N/12`). Ajoutez un bloc sur `+` et le suivant apparaît automatiquement jusqu'à **12 fonctions chaînées** !
  - **8 blocs de base** : **`EUC`** (`.euc(0..32,1..32,r)`), **`SCALE`** (`±24` transp, `±3` oct), **`EVERY`** (`1..16` cycles, 10 actions), **`DEGRADE`** (11 vitesses `0.25x..8x`, rev, drop, swing), **`JUX / OFF`** (10 actions parallèles & 9 décalages `0..1/2`), **`PLY / STUT`** (ratchets `2x..16x` & échos `.stut()` avec rampe `-7..+7`), **`CHORD`** (9 accords + renversements `0..3` & 7 strums), **`ITER / PALIN`** (5 modes, `2..16` pas, accent & humanize).
  - **8 nouveaux blocs avancés (`v0.3.0`)** : **`CHUNK`** (tranche mobile TidalCycles `2..16` × 8 effets), **`FILL`** (fills/breaks de fin de phrase `2..16` mesures : `ROL2/ROL4/SNAR/OCT+/REV/DROP/RISE/GLCH`), **`ECHO`** (écho de notes/MIDI `1..8x` avec feedback & transposition par rebond `±12`), **`ARP`** (arpégiateur live `UP/DOWN/UPDN/CONV/DIV/RND/OCT`, parfait chaîné après `CHORD` !), **`MASK`** (12 masques rythmiques binaires `4/4, OFFB, TRES, CLAV, RUMB, SYNC, BRK1/2...` + rotation & inversion), **`ADD`** (12 progressions harmoniques par piste `1/4c..4c`), **`WALK`** (*Turing Machine* : marche aléatoire bornée avec verrouillage `LOCK` à `0%`), et **`GATE`** (durée `0.15x..3.0x` + 6 courbes dynamiques `FLAT/CRES/DECR/DOWN/OFFB/RND`).
  - Tournez **`ALGO`** pour parcourir **48 recettes prêtes à l'emploi**, et **`SEL + ALGO`** pour sauter entre les **12 catégories** (`RHYTHM`, `TIME`, `HARMONY`, `JUX/OFF`, `GLITCH`, `EVOLVE`, `CHUNK`, `FILL`, `ECHO`, `ARP/MSK`, `MELODY`, `GROOVE`).
  - **Auto-motif sur piste vide** : appliquer un bloc sur une piste vierge (`~`) amorce automatiquement un motif musical (`AUTO+`) pour qu'il sonne tout de suite.
  - **Touche `TEST` (`Noire 10`)** : lance une écoute solo de 1 cycle (ou 2 cycles pour `.every()` afin d'entendre l'avant/après), **même quand `PLAY` est arrêté** !
- **`EDIT 2/3` — Éditeur de Notes Pas-à-Pas** : ouvre directement les 8 pas du motif `SRC` existant (`OCT-/+` ou `K1` = pas `◄ / ►`, `K2` = note avec audition immédiate, `K3` = `NOTE / ~ / _`, `K4` = vélocité, `B9–16` = écrire au clavier).
- **`EDIT 3/3` / `REC` — Piano -> Code** : capture 27 touches pas-à-pas ou boucle live avec compression AST récursive (`SAVE` = hot-swap au cycle).

---

## 4. Vue `ENV` (`1/2`, `2/2`) — 64 Voix & Laboratoire de Formules Mathématiques

![64 Voix 1/2](docs/screens/env-voices.png) ![Math Sculpt 2/2](docs/screens/env-math.png)

- **`ENV 1/2`** :
  - **Banque Classique (`1..8`, 32 voix)** : `SubFM, Acid3, Reese, PlukB, FM80s, Wobbl, MoogB, 808Bs` · `FMBel, EPian, Harp, ChrdS, Kalim, Organ, Sitar, PadWv` · `DetSw, SqSyn, Chip8, Brass, Choir, Flute, Tranc, ZapFM` · `909Cl, 808Dp, DubKt, Elctr, Acous, LoFiD, AfroP, ChipD`.
  - **Banque Formules Mathématiques (`9..16`, `SEL + K1/PRESET/B1-8`, 32 moteurs)** :
    - *Mélodiques* : **`WaveF`** (Chebyshev Wavefolder), **`Phase`** (Distorsion de Phase), **`Karpl`** (Karplus-Strong), **`RingM`** (Modulation en Anneau), **`AddHv`** (Additif Harmonique), **`SyncS`** (Hard Sync), **`Formt`** (Formant vocal VOSIM), **`ByteB`** (Bytebeat algorithmique).
    - *Percussives* : **`FMDrM`** (FM 2-op), **`Modal`** (Résonateur modal 3 modes), **`Glitc`** (XOR Bytebeat), **`ZapDr`** (Laser Fold), **`Sub8M`** (Sub-808 harmonique), **`Metal`** (Anneau carré 808), **`WoodM`** (Woodblock physique), **`Noise`** (SVF industriel).
- **`ENV 2/2` (`MATH SCULPT`)** : affiche la formule mathématique de la voix et permet de la modeler sur 4 paramètres sauvegardés par piste en Flash (`K1 MOD/RATIO`, `K2 FOLD/SHP`, `K3 PITCH-ENV`, `K4 NOISE/SUB`).

---

## 5. Vues `FX` (`1/2`, `2/2`), `LFO`, `SEQ`, `ARP` & `GLO` (`1/2`, `2/2`)

![FX Delay 1/2](docs/screens/fx-delay.png) ![FX Reverb 2/2](docs/screens/fx-reverb.png) ![LFO](docs/screens/lfo.png) ![GLO Tempo 1/2](docs/screens/global.png)

- **`FX 1/2`** : Delay stéréo Ping-Pong synchro (`K1 DLY`, `K2 TIME 1/16..1/2`, 8 divisions), `K3 Filtre DJ` (`LP ↔ HP`), `K4 Crush/Drive` + Sends `T1–T8` sur Noires `1–8`.
- **`FX 2/2`** : **Reverb stéréo Schroeder** (`K1 REV`, `K2 SIZE`), **Chorus BBD stéréo** (`K3 CHOR`), **Punch analogique** (`K4 PNCH`).
- **`LFO`** : `K1 Rate (1/8c..8c, 8 vitesses)`, `K2 Wave (SIN/TRI/SQR/S&H)`, `K3 Depth`, `K4 Target (FILT/TONE/DLY/PAN/REV/CHOR)`.
- **`SEQ`** : **8 Scènes `A–H`** (`Noires 1–8` lancer ; `K4` règle la lettre de scène de chaque pas) + **Song 16 étapes** (`1..16` mesures par étape, `OCT-/+` curseur pas `1–8 / 9–16`). La **chaîne Song 16 pas est en haut**, les scènes A–H en dessous ; chaque scène garde ses propres mutes, motifs et blocs.
- **`GLO 1/2`** : **`K1 BPM (40..240)`**, `K2 Tonique`, `K3 Gamme FoxDot`, `K4 Progression d'accords (6 choix)`. **`GLO 2/2`** : `K1 Langue FR/EN (défaut EN)`, `K2 BPM`, `K3 Bank`, `K4 Panic` + CPU0/RAM/Flash. **`Appui long GLO`** : Aide ROM de la page courante ; depuis GLO, Notation/Démarrage rapide. `K1` pages, `K4` langue.

![Aide ROM — Notation](docs/screens/help-fr.png)

---

## 6. `SAVE` — 8 Slots de Projet & Sauvegarde Rapide

![Sauvegarde & Slots](docs/screens/save-slots.png)

- **Sauvegarde rapide** : un appui court sur `SAVE` écrit le projet complet (8 pistes × 8 scènes × 12 blocs, Math Sculpt, FX, chaîne Song et langue) dans le **slot sélectionné**, puis rafraîchit la copie de démarrage. Le toast affiche `SLOT n SAUVE`.
- **Menu des slots** : maintenez `SAVE` ≥ 0.45 s pour ouvrir le navigateur des 8 slots. Un slot vide affiche `VIDE` ; un slot utilisé affiche son pack, sa scène et son BPM.
- **Choisir** : tournez `K1` (bouclage) ou appuyez sur une Blanche `1–8` (`SLOT 1..8`).
- **Écrire** : appuyez sur `SAVE`. Écraser un slot utilisé demande une confirmation (`ECRASER SLOT n`), puis un second `SAVE` sous 2,5 s.
- **Effacer** : uniquement dans le menu des slots, appuyez sur `SEL` + `SAVE` sur un slot utilisé. Après `EFFACER SLOT n ?`, un second `SEL` + `SAVE` sous 2,5 s l'efface ; le projet live et la copie de démarrage ne sont pas touchés.
- **Charger** : appuyez sur `PLAY`. Le slot est restauré immédiatement et devient l'état de démarrage.
- **Fermer** : `HOME`, `GLO` ou n'importe quel bouton de page (`SEQ`, `EDIT`, `ENV`, `FX`, `LFO`, `ARP`, `REC`).
- Un REDOUTABLE neuf démarre sur `SLOT 1` ; ensuite le dernier slot sauvegardé/chargé est mémorisé.
- En `DRAFT` et `ARP`, un **appui court** sur `SAVE` garde son rôle d'origine (valider le brouillon / appliquer le motif au cycle suivant) ; un appui long ouvre quand même le menu des slots.

---

## 7. Cas d'usages pratiques (Workflows prêts à jouer)

### Cas 1 — Partir de zéro (`INIT`) et sculpter un groove Trap / IDM en 30 secondes
1. Au démarrage sur `INIT`, sélectionnez **`T4` (Drums)** via `Blanche 4` et appuyez sur **`EDIT`** (`1/3 Blocs`).
2. Sur `B1`, tournez **`ALGO`** jusqu'à `.euc(5,8)` → REDOUTABLE amorce automatiquement un kit `x - o *` (`AUTO+ .euc(5,8)`).
3. Appuyez sur **`OCT+`** pour passer sur `B2`, maintenez **`SEL` + tournez `ALGO`** → catégorie **`GLITCH`** → `.ply(3)` (roulements trap !). Appuyez sur **`Noire 10` (`TEST`)** pour écouter en solo !
4. Passez sur **`T1` (Basse)** (`Blanche 1`), appuyez sur **`ARP`**, choisissez `BASS`, appuyez sur **`Noire 10` (`TEST`)**, puis **`SAVE`** pour appliquer, puis **`PLAY`** !

### Cas 2 — Modifier une mélodie d'un Pack existant note par note
1. Sur **`HOME`**, tournez **`PRESET`** → **`RETRO`** → tournez `ALGO` → **`SYNTHW`**, lancez **`PLAY`**.
2. Sélectionnez **`T3` (Lead)** (`Blanche 3`), appuyez 2 fois sur **`EDIT`** pour ouvrir **`EDIT 2/3` (`NOTES`)**.
3. Déplacez-vous avec **`OCT-` / `OCT+`** sur le pas 5, tournez **`K2` (`NOTE`)** (audition live !) ou tapez directement une note sur **`Blanches 9–16`**. Le code Strudel se re-compresse instantanément !

### Cas 3 — Créer un synthé West-Coast / Vocal Mathématique personnalisé et le sauvegarder
1. Sélectionnez **`T2`**, appuyez sur **`ENV`** (`1/2`), maintenez **`SEL` + `Blanche 1`** (`WaveF`) ou **`Blanche 7`** (`Formt` vocal).
2. Rappuyez sur **`ENV`** (`2/2 MATH SCULPT`) : l'équation s'affiche en direct. Modelez **`K1 MOD`**, **`K2 FOLD`**, **`K3 PENV`** et **`K4 NOIS`** en testant sur **`Blanches 9–16`** ou **`Noire 10` (`TEST`)**.
3. Ouvrez **`FX`** deux fois (`2/2`), montez **`K1 REV` à 50%** et **`K3 CHOR` à 40%**, puis appuyez sur **`SAVE`** pour tout conserver en Flash !

### Cas 4 — Construire un morceau complet (`Intro → Groove → Break → Drop → Peak → Outro`)
1. Chargez un pack (ex. **`BASS / DNB`** ou **`WORLD / AFRO`**).
2. Ouvrez **`SEQ`** : lancez les 8 scènes **`A..H`** (`Intro, Groove, Break, Drop, Rhythm, Melo, Peak, Outro`) avec **`Noires 1–8`**, ou réglez la lettre de scène de chaque pas avec **`K4`** pour la décliner (les pistes mutées/activées restent mémorisées par scène !).
3. Activez **`K1 = SONG`** (ou **`Noire 11`**), réglez **`K2 BARS`** (`1..16` cycles par scène) et éditez la chaîne de **16 étapes** avec **`OCT-/+`** + **`K4`**.

### Cas 5 — Utiliser le FM-1 comme cerveau live-coding MIDI pour un synthé externe / DAW
1. Branchez le FM-1 en USB (détecté comme **`REDOUTABLE FM-1`**) ou TRS MIDI Out.
2. Les 8 pistes envoient leurs notes en temps réel sur les **canaux MIDI 1 à 8** (avec effets `JUX`, `CHORD`, `PLY`, `EUC`, `ITER` inclus dans le flux MIDI !). Réglez le tempo précisément dans **`GLO 1/2` (`K1 BPM`)**.
