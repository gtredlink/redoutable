# Manuel Utilisateur — REDOUTABLE (`v0.0.1`)

**REDOUTABLE** transforme le **M-VAVE FM-1** en station de *live-coding par blocs* autonome (et contrôleur MIDI 4 canaux), combinant le meilleur de **Strudel / TidalCycles**, **FoxDot**, **Sonic Pi**, **MusicLab** et **Loopmaster**.

---

## 1. Philosophie : Temps en Cycles & Pipeline de Blocs

1. **Un cycle va de `0.0` à `1.0`** (par défaut 1 mesure de 4 temps, matérialisée par la **barre sonar** en haut de l'écran).
   - 2 éléments (`0 2`) jouent en blanches (`0.0`, `0.5`).
   - 3 éléments (`0 2 4`) jouent naturellement en **triolets** (`0.0`, `0.333`, `0.666`).
   - 5 éléments jouent en **quintolets** (`0.0`, `0.2`, `0.4`, `0.6`, `0.8`).
   - Les crochets `[4 5]` subdivisent leur tranche équitablement ; `~` est un silence ; `_` prolonge la note précédente (tenue/legato).
2. **4 pistes indépendantes** :
   - **`T1 BAS`** (Cyan) : Basse FM 2-op + filtre SVF · Canal MIDI 1
   - **`T2 PLK`** (Ambre) : Pluck / Claviers FM 3 voix · Canal MIDI 2
   - **`T3 LED`** (Violet) : Lead détuné + enveloppe filtre · Canal MIDI 3
   - **`T4 DRM`** (Vert) : Percussions synthétisées (`x` Kick, `o` Snare, `-` Hat, `*` Perc) · Canal MIDI 4 (GM 36/38/42/47)
3. **Chaîne linéaire par piste** :
   `[SRC: Motif] > [BLOC 1] > [BLOC 2] > [BLOC 3]`

---

## 2. Vue Principale (`HOME`)

![Vue principale](docs/screens/main.png) ![Vue SRC Drums](docs/screens/src-drums.png)

### Contrôles en mode Normal (`MAIN`)

| Contrôle | Action |
| :--- | :--- |
| **`PLAY`** | Démarre / Arrête l'horloge cyclique (depuis n'importe quelle vue) |
| **Encodeur `SELECT`** | Change la piste active (`T1` à `T4`) |
| **Encodeur `ALGO`** | Règle le tempo **BPM** (`40..240`, depuis n'importe quelle vue) |
| **Encodeur `PRESET`** | Change le type du bloc sélectionné (`OFF`, `EUC`, `SCALE`, `EVERY`, `DEGRADE`) |
| **`K1` – `K4`** | Modifient en direct les 4 paramètres du slot actif (`SRC` ou `B1..B3`) |
| **`SEL` (appui court)** | Passe au slot suivant (`SRC` → `B1` → `B2` → `B3`) |
| **`SEL` (appui long ≥ 0.45 s)** | Ouvre / Ferme l'**Aide embarquée en ROM (FR/EN)** |
| **`ARP`** | Accès direct à l'**Aide embarquée en ROM** |
| **`ENV`** | Saut rapide sur le slot `SRC` |
| **`FX`** | Mute / Unmute la piste active |
| **`EDIT`** | Ouvre l'éditeur Brouillon **Step-Capture (Piano -> Code)** sur `SRC` |
| **`REC`** | Ouvre l'éditeur Brouillon **Live-Capture (Boucle)** sur `SRC` |
| **`GLO`** | Ouvre la page **Global & Projet** (Gamme globale, Langue, Drive) |
| **`SAVE`** | Sauvegarde le projet complet en **Flash** |

### Mini-clavier 27 touches en mode Normal
- **Touches `1–4`** : sélection directe du slot `[SRC]`, `[B1]`, `[B2]`, `[B3]`.
- **Touches `5–8`** : sélection directe de la piste `T1`, `T2`, `T3`, `T4`.
- **Touches `9–12`** : **Mute / Unmute instantané** de `T1`, `T2`, `T3`, `T4`.
- **Touches `13–27`** : **jeu live / audition** de la voix de la piste active.

---

## 3. Les 4 Blocs de Transformation & le Slot `SRC`

Chaque slot expose exactement **4 paramètres** sur `K1–K4` :

| Slot / Bloc | `K1` | `K2` | `K3` | `K4` |
| :--- | :--- | :--- | :--- | :--- |
| **`SRC`** (Source) | **Cycles** (`0.5 / 1 / 2 / 4`) | **Transpose** (`-12..+12`) | **Tone** (`0..100%`) | **Level** (`0..100%`) |
| **`EUC`** (Euclidien) | **Pulses** (`0..16`) | **Steps** (`1..16`) | **Rotation** (`0..15`) | **Probabilité** (`0..100%`) |
| **`SCALE`** (Gamme) | **Gamme** (`MAJ`, `MIN`, `DOR`, `PHRY`, `LYD`, `MIXO`, `PMAJ`, `PMIN`, `CHRM`) | **Tonique** (`C..B`) | **Transpose** (`-12..+12`) | **Octave** (`-2..+2`) |
| **`EVERY`** (Conditionnel) | **Tous les N cycles** (`1..8`) | **Action** (`REV`, `FST2`, `OCT+`, `MUTE`) | **Intensité** (`0..100%`) | **Offset** (`0..7`) |
| **`DEGRADE`** (Temps) | **Speed** (`0.5x`, `1x`, `2x`) | **Reverse** (`OFF / ON`) | **Drop Prob** (`0..100%`) | **Swing / Humanize** (`0..100%`) |

> **Gamme globale FoxDot :** Si une piste n'a pas de bloc `SCALE`, ses degrés relatifs (`0 2 4...`) suivent automatiquement la gamme globale réglée dans **`GLO`**. Changer la tonique ou la gamme dans `GLO` transpose tout votre set en harmonie !

---

## 4. Éditeur Brouillon « Piano -> Code » (`EDIT` / `REC`)

![Éditeur Piano -> Code](docs/screens/draft-piano.png)

L'éditeur brouillon permet de créer le motif `SRC` sans clavier d'ordinateur, avec une **timeline visuelle colorée** (façon MusicLab) et la **compression one-liner Strudel en temps réel** (ex: `[0, _, 2, _, 4, 5, ~, ~]` → `0 2 [4 5] ~`).

- **Mode Step-Capture (`EDIT`)** :
  - Le mini-clavier passe en **piano 27 touches (`F3..G5`, `OCT-/+` décale l'octave)** avec audition sonore immédiate.
  - Jouer une touche ajoute la note à la grille ; **`SEL`** ajoute un silence `~` ; **`ENV`** ajoute une tenue `_` ; **`GLO`** annule le dernier pas ; **`FX`** vide la grille.
- **Mode Live-Capture (`REC`)** :
  - Lance l'horloge si elle est arrêtée et enregistre vos notes jouées au clavier dans un buffer brut (`RawEvent`), quantifié puis compressé en direct !
  - **`GLO`** annule la dernière note enregistrée ; **`FX`** efface la prise.
- **Les 4 potards en mode Brouillon** (recalculent instantanément le one-liner) :
  - **`K1` (`GRIL`)** : Résolution de la grille (`4`, `8`, `12`, `16`).
  - **`K2` (`CYC`)** : Longueur en cycles (`0.5`, `1`, `2`, `4`).
  - **`K3` (`MODE`)** : **`REL`** (degrés de gamme `0 2 4`, transformables par `SCALE`) ou **`ABS`** (notes MIDI absolues `C4 E4`).
  - **`K4` (`LEG`)** : Densité / Legato (`0..100%`) — transforme les silences intermédiaires en tenues `_` pour une compression plus agressive.
- **Validation (`SAVE`)** :
  - Si la lecture est active, le motif est mis en file d'attente (petit point doré sur la piste) et bascule **proprement au début du cycle suivant** (hot-swap façon Sonic Pi `live_loop`).
  - **`HOME`** annule le brouillon sans modifier la piste.

---

## 5. Global (`GLO`), Aide ROM (`ARP` / `Hold SEL`) & Flash

![Global](docs/screens/global.png) ![Aide FR](docs/screens/help-fr.png)

- **Page `GLO`** :
  - `K1` Tonique globale (`C..B`), `K2` Gamme globale, `K3` Langue de l'interface et de l'aide ROM (`FR / EN`), `K4` Drive Master (`0..100%`).
  - Affiche en direct la charge **CPU0**, la **RAM** utilisée et l'état de la sauvegarde Flash.
  - Appuyer sur **`SAVE`** enregistre les 4 pistes, les blocs, le BPM, la gamme globale et la langue dans la Flash du FM-1.
- **Aide embarquée en ROM (`Hold SEL` ou `ARP`)** :
  - 6 cartes complètes en français et en anglais (navigables avec `SELECT` ou `OCT-/+`, bascule `FR/EN` sur `K1`).
- **Mise à jour firmware (OTA / Bootloader)** :
  - Maintenir **`OCT-` + `OCT+`** pendant 5 secondes pour passer en mode `UBOOT` (puis flasher via `m-flasher`).
