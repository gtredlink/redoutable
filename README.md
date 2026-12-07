# REDOUTABLE (`v0.0.1`)

**Firmware custom « Live-Coding par Blocs » pour le synthétiseur M-VAVE FM-1** (AC7911 / pi32v2), inspiré par **Strudel / TidalCycles**, **FoxDot**, **Sonic Pi**, **MusicLab** et **Loopmaster** — entièrement pilotable sans clavier d'ordinateur grâce aux 4 potards (`K1–K4`) et au mini-clavier 27 touches du FM-1.

> **Transparence IA :** Ce firmware (cœur C++11, DSP, interface Canvas 240×240, aide embarquée en ROM et documentation) est **vibecodé avec Gemini Neon** sur la base du socle BSP open-source Felucca.

---

## Captures d'écran (émulateur matériel FM-1)

| Vue Principale (`MAIN`) | Mode `SRC` (Drums `x o - *`) | Éditeur Piano -> Code (`DRAFT`) |
| :---: | :---: | :---: |
| ![Vue principale](docs/screens/main.png) | ![Piste Drums SRC](docs/screens/src-drums.png) | ![Brouillon Piano -> Code](docs/screens/draft-piano.png) |

| Global & Flash (`GLO`) | Aide ROM FR (`ARP` / `Hold SEL`) | Aide ROM EN (`K1` = FR/EN) |
| :---: | :---: | :---: |
| ![Global](docs/screens/global.png) | ![Aide FR](docs/screens/help-fr.png) | ![Help EN](docs/screens/help-en.png) |

---

## Concept & Points clés

- **Temps continu en cycles `[0.0 .. 1.0)`** : pas de grille rigide de 16 pas. Un motif de 3 éléments joue en triolets, 5 en quintolets, avec sous-groupes arbitraires `[a b]`, silences `~` et tenues `_`.
- **4 pistes indépendantes en pipeline linéaire** : `[SRC: PatternTree] -> [BLOC 1] -> [BLOC 2] -> [BLOC 3]`.
- **4 blocs de transformation (4 potards `K1–K4` directs)** :
  - **`EUC`** : Rythmes euclidiens (`Pulses`, `Steps`, `Rotation`, `Probabilité`).
  - **`SCALE`** : Quantification de gamme (`Gamme`, `Tonique`, `Transposition`, `Octave`).
  - **`EVERY`** : Conditionnel tous les N cycles (`REV`, `FAST 2`, `OCT+`, `MUTE`, `Intensité`, `Offset`).
  - **`DEGRADE`** : Temps & humanisation (`0.5x / 1x / 2x`, `Reverse`, `Drop Prob`, `Swing`).
- **Éditeur Brouillon « Piano -> Code » (`EDIT` Step-Capture / `REC` Live-Capture)** :
  - Jouez au mini-clavier, observez la **timeline visuelle MusicLab** et le **one-liner compressé en direct** (`[0, _, 2, _, 4, 5, ~, ~]` → `0 2 [4 5] ~`).
  - Ajustez `K1` Grille (`4/8/12/16`), `K2` Cycles (`0.5/1/2/4`), `K3` Relatif/Absolu, `K4` Legato/Densité en temps réel.
  - **`SAVE`** applique le motif proprement au **début du cycle suivant** (hot-swap synchronisé façon Sonic Pi `live_loop`).
- **Gamme globale partagée FoxDot + Glyphes percussifs (`x o - *`)** sur la piste 4.
- **Synthé interne 4 pistes + USB MIDI & TRS MIDI Out (Canaux 1–4)** : Bass FM, Pluck FM 3 voix, Lead détuné et Kit Drums synthétisé (`~8 %` CPU0, pur `float`, zéro allocation heap).
- **Documentation embarquée en ROM (FR & EN)** : 6 cartes d'aide accessibles à tout moment (`Hold SEL` ou `ARP`), stockées en XIP (`0 B` de RAM).
- **Sauvegarde Flash sécurisée** (`OBJ_PROJ` avec garde FNV-1a).

---

## Manuels complets

- 🇫🇷 **[Manuel utilisateur complet (FR)](REDOUTABLE_MANUAL.md)**
- 🇬🇧 **[Complete User Manual (EN)](REDOUTABLE_MANUAL_EN.md)**
- 📜 **[Changelog](CHANGELOG.md)** · **[Licences & Crédits](LICENSING.md)**

---

## Essayer, Compiler & Flasher

### 1. Émulateur WASM dans le navigateur
```bash
./run-sim.sh
# Puis ouvrir http://localhost:8766/?fw=redoutable
```

### 2. Tests unitaires C++11 (host)
```bash
./tests/run_tests.sh
```

### 3. Compiler le firmware FM-1 (`.fwsc`)
Prérequis sous Linux x86-64 : Python 3 + Pillow, toolchain JieLi `pi32v2` (`~/.jieli/toolchain`), SDK AC79 (`~/fw-AC79_AIoT_SDK`).
```bash
./build.sh --release 0.0.1
# Produit build/redoutable-0.0.1.fwsc et met à jour web-sim/redoutable-current.fwsc
```
Le build vérifie automatiquement : **zéro `double`**, **zéro allocation heap (`malloc`/`new`)**, **isolation MMIO (`firmware/hal/` uniquement)** et budget RAM/XIP/POOL.

### 4. Flasher sur un M-VAVE FM-1 (Linux)
```bash
m-flasher flash build/redoutable-0.0.1.fwsc
```
> Pour entrer en mode mise à jour depuis REDOUTABLE : maintenez **`OCT-` + `OCT+`** pendant 5 secondes.

---

## Politique de Versioning (SemVer)

REDOUTABLE démarre volontairement à **`v0.0.1`** et suit strictement le [Semantic Versioning](https://semver.org/) :
- **Patch (`0.0.2`, `0.0.3`, ...)** : correctifs, ajustements DSP/UI, petites améliorations.
- **Mineure (`0.1.0`, `0.2.0`, ...)** : nouveau bloc de transformation, nouvelle vue ou nouveau moteur audio.
- **Majeure (`1.0.0`)** : version complète et éprouvée sur matériel réel.

## Licence

`GPL-3.0-only` — © 2026 `gtredlink`. Voir [LICENSE](LICENSE) et [LICENSING.md](LICENSING.md).
