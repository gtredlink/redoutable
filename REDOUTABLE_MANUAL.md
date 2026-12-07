# Manuel Utilisateur — REDOUTABLE (`v0.1.0`)

**REDOUTABLE** transforme le **M-VAVE FM-1** en véritable station de *live-coding par blocs* autonome (et séquenceur MIDI USB/TRS 4 canaux) où **chacun des 14 boutons du boîtier correspond directement à son étiquette imprimée**.

---

## 1. Carte des 14 Boutons du FM-1

| Bouton | Vue / Action |
| :--- | :--- |
| **`HOME`** | **Code Global Live** : affiche les 4 pistes en syntaxe Strudel/Sonic Pi + Packs (`K1`), Scènes (`K2`), Filtre DJ (`K3`), Delay (`K4`) |
| **`SEQ`** | **Scènes `A–D` & Mode Morceau (Song)** : lancez/copiez les 4 scènes ou activez l'enchaînement automatique de 8 sections |
| **`EDIT`** | **Pipeline Blocs `[SRC > B1 > B2 > B3]`** + **Suggestions auto** sur `PRESET` · **2e appui sur `EDIT`** = Brouillon **Piano -> Code Step-Capture** |
| **`REC`** | **Brouillon Piano -> Code Live-Capture** (enregistrement en boucle + timeline MusicLab + compression temps réel) |
| **`ENV`** | **32 Voix Synthé & Kits Batterie** (8 par piste) + `Tone`, `Decay`, `Level` |
| **`FX`** | **Delay Stéréo synchronisé au cycle**, **Filtre DJ LP/HP**, **Crush/Drive** et **Sends par piste** (touches `1–4`) |
| **`LFO`** | **Modulation Cyclique** (`1/4c..4c`, `SIN/TRI/SQR/S&H`, cibles `FILT/TONE/DLY/PAN`) avec oscilloscope live |
| **`ARP`** | **Générateur instantané de motifs** (`UP`, `DOWN`, `UPDN`, `RND`, `BASS`, `CHRD`, `BRK`, `EUCL`) + `SAVE` pour appliquer au cycle |
| **`GLO`** | **Gamme globale FoxDot**, **6 Progressions d'accords auto**, **Langue FR/EN**, télémétrie CPU/RAM & Flash |
| **`SEL`** | **Maintien + Blanches `1–8`** : **Mute / Unmute `T1–T8`** (Shift!) · **Appui court** : `EDIT` ou silence `~` en Step-Capture · **Appui long (≥ 0.45 s)** : **Aide ROM contextuelle (FR/EN)** |
| **`SAVE`** | En `DRAFT` ou `ARP` : valide avec **hot-swap au cycle suivant** · Ailleurs : **sauvegarde les 4 Scènes + Song + FX en Flash** |
| **`PLAY`** | Démarre / Arrête l'horloge cyclique depuis n'importe quelle vue |
| **`OCT-` / `OCT+`** | **Mode hybride** : **`◄ / ►`** dans `EDIT` (slots `SRC↔B1↔B2↔B3`), `SEQ` (pas Song `1..8`) et `Aide` (pages `1..8`) · **Octave (`-2..+2`)** du clavier live (`B9–16`) et `DRAFT` (`SEL + OCT-/+` pour l'octave depuis `EDIT`/`SEQ`) · **Maintien 5 s ensemble** = `UBOOT` |

> **Encodeurs globaux** : **`SELECT`** change la piste active (`T1..T8`) partout · **`ALGO`** règle le **BPM (`40..240`)** partout · **`PRESET`** parcourt les **Suggestions auto** (`EDIT`), les **Packs de genres** (`HOME`), les **Voix** (`ENV`) ou les **Styles** (`ARP`).

---

## 2. Vue `HOME` — Code Global Live & 8 Packs de Genres

![Code Global Live](docs/screens/main.png)

- Affiche en direct le code généré qui tourne sur les 4 pistes (`bas(...)`, `plk(...)`, `led(...)`, `drm(...)`) avec surlignage playhead sur la note active, suivi de la chaîne d'effets/accords globale (`fx: i-VI-III-VII .dly(3/16)`).
- **`K1` (`PACK`)** ou **`PRESET`** : charge instantanément l'un des **8 Packs de genres complets** (BPM, gamme, progression d'accords, 4 voix synthé, FX, LFO et 4 Scènes cohérentes) :
  - `CYBER` (124 BPM, C Min, Reese + FM Bell + 909) · `ACID` (132 BPM, A Min, Acid 303 + Chord Stab)
  - `LOFI` (86 BPM, D Dor, Moog + EPian + Flute + LoFi) · `DUB` (118 BPM, G Min, 808 + Heavy Delay 3/16)
  - `CHIP` (140 BPM, C Maj, Chiptune 8-bit) · `AFRO` (116 BPM, E PMin, Kalimba + AfroPerc + Euclide 7/12)
  - `AMBI` (78 BPM, F Lyd, Pad + Choir + Delay) · `DNB` (166 BPM, F Min, Reese + Breakbeat)
- **Démarrage à vide (`INIT`)** : au démarrage (sans projet sauvegardé en Flash), les 8 pistes sont vierges (`~`, aucun bloc appliqué, silencieux) après le **splashscreen sous-marin REDOUTABLE**.
- **8 pistes indépendantes (`T1..T8`, MIDI Ch 1–8)** : Banque 1 (`T1 BAS`, `T2 PLK`, `T3 LED`, `T4 DRM`) + Banque 2 (`T5 SUB`, `T6 PAD`, `T7 SYN`, `T8 PRC`).
- **Mini-clavier physique 100 % juxtaposé sur `HOME` / `SEQ` / `EDIT` / `FX`** :
  - **Touches BLANCHES `1–8` (gauche)** : sélectionner piste `T1–T8` (bascule automatiquement entre Banque `1–4` et `5–8`).
  - **`SEL` + BLANCHES `1–8`** : **Mute / Unmute `T1–T8`** sur les mêmes touches (avec LEDs de statut Mute affichées pendant le maintien de `SEL` !).
  - **Touches BLANCHES `9–16` (droite)** : **jouer en direct** la gamme globale sur la piste active !
  - **Touches NOIRES `1–4`** : Scènes `A–D` (`HOME`/`SEQ`) ou Slots `SRC/B1/B2/B3` (`EDIT`) · **NOIRES `5–8`** : Copier Scène (`SEQ`) ou Sends Delay `T5–T8` (`FX`) · **NOIRE `9`** : **Shift Banque `T1-4 ↔ T5-8`** · **NOIRE `10`** : Audition · **NOIRE `11`** : Toggle `SONG`.

---

## 3. Vue `SEQ` — Construire un Morceau Complet (4 Scènes & Song)

![Scènes & Song](docs/screens/seq-song.png)

- **4 Scènes complètes (`A` Intro, `B` Groove, `C` Break, `D` Drop)** : chaque scène mémorise ses propres motifs, blocs et mutes sur les 4 pistes.
- **Touches NOIRES `1–4`** : lancent la Scène `A–D` (quantifiée proprement au début du cycle suivant si la lecture est active).
- **Touches NOIRES `5–8`** : copient la Scène active vers `A–D` pour créer une variation rapide.
- **Touches BLANCHES `1–8`** : sélectionner piste `T1–T8` (`SEL + B1–8` = Mute) · **BLANCHES `9–16`** : jouer en live · **`OCT-` / `OCT+`** : déplacer le curseur gauche/droite sur les 8 étapes Song.
- **Mode Song (`K1 = SONG`)** : enchaîne automatiquement les **8 étapes** de la chaîne (`A B B C D D B A` par défaut), avec `K2` = nombre de cycles par section (`1/2/4/8`), `K3` = étape à éditer (`1..8`), `K4` = scène (`A/B/C/D/-` fin de boucle).

---

## 4. Vue `EDIT` — Pipeline Blocs & Suggestions Automatiques

![Blocs & Suggestions](docs/screens/edit-blocks.png)

- Chaque piste traverse `[SRC] > [B1] > [B2] > [B3]`.
- **Suggestions automatiques façon Sonic Pi / Strudel** : déplacez-vous entre `[SRC] ↔ [B1] ↔ [B2] ↔ [B3]` avec **`OCT-` / `OCT+`** (ou noires `1–4` / `SEL`) et tournez **`PRESET`** pour parcourir **13 recettes musicales** (`.euc(5,8)`, `.euc(3,8)`, `.euc(7,12)`, `.ev(4,rev)`, `.ev(4,f2)`, `.ev(2,oct)`, `.ev(4,mut)`, `.fast(2)`, `.slow(2)`, `.deg(30%)`, `.scl(PMIN)`...) — la recette s'applique et s'affiche avec sa description en direct, puis s'affine avec **`K1–K4`** !
- **2e appui sur `EDIT`** (ou **`REC`** pour le mode boucle live) : ouvre l'**Éditeur Piano -> Code** avec timeline visuelle MusicLab et compression récursive live (`K1` Grille `4/8/12/16`, `K2` Cycles `0.5..4`, `K3` `REL/ABS`, `K4` Legato `0..100%`, `SAVE` = hot-swap au cycle).

![Piano -> Code](docs/screens/draft-piano.png)

---

## 5. Vues `ENV` (32 Voix), `FX`, `LFO`, `ARP` & `GLO`

![32 Voix](docs/screens/env-voices.png) ![FX Delay](docs/screens/fx-delay.png) ![LFO](docs/screens/lfo.png) ![ARP](docs/screens/arp-gen.png)

- **`ENV` (32 Sons/Kits)** : 8 moteurs dédiés par famille de piste (touches blanches `1–8` juxtaposées pour choisir la voix, blanches `9–16` pour écouter la gamme, noires `1–8` pour changer de piste `T1–T8`) + `K2 Tone`, `K3 Decay`, `K4 Level`.
- **`FX`** : Delay stéréo ping-pong synchronisé (`K1 Mix`, `K2 Time 1/8..1/3`), `K3 Filtre DJ` (`-100 LP .. 0 .. +100 HP`), `K4 Crush/Drive`, et touches noires `1–8` juxtaposées pour les Sends Delay des 8 pistes `T1–T8`.
- **`LFO`** : modulation cyclique (`K1 Rate 1/4c..4c`, `K2 Wave SIN/TRI/SQR/S&H`, `K3 Depth`, `K4 Target FILT/TONE/DLY/PAN`).
- **`ARP`** : générateur instantané de motifs (`K1 Style`, `K2 Densité`, `K3 Étendue 1–2 oct`, `K4 Seed 0–31`) + `SAVE` pour hot-swap sur la piste active.
- **`GLO`** : `K1 Tonique`, `K2 Gamme globale FoxDot`, `K3 Progression d'accords auto (6 choix)`, `K4 Langue FR/EN`.
- **Aide ROM contextuelle (`Hold SEL`)** : 8 cartes bilingues FR/EN stockées en XIP (`0 B` RAM).
