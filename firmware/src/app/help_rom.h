/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * On-device bilingual EN/FR documentation stored strictly in XIP flash (.rodata, 0 B RAM).
 * Opened via Long-press GLO (>= 0.45 s) — SEL is reserved as a pure SHIFT key! */
#pragma once
#include <stdint.h>

#define RED_HELP_PAGES 11u
#define RED_HELP_LINES 6u

typedef struct {
    const char *title_en;
    const char *title_fr;
    const char *en[RED_HELP_LINES];
    const char *fr[RED_HELP_LINES];
} red_help_card_t;

static const red_help_card_t RED_HELP_CARDS[RED_HELP_PAGES] = {
    {
        "1/11 NOTATION: KEYS & ENCODERS",
        "1/11 NOTATION: TOUCHES & ENCODEURS",
        {
            "T1..T8: tracks | B1..B8: same rows",
            "TOP1..8: scenes | B9..16: play notes",
            "K1..K4: the 4 knobs under the screen",
            "PRESET: style | ALGO/K1: pack",
            "SEL+key: shift | OCT-/+: step/octave",
            "GLO: tempo/setup | long GLO: help"
        },
        {
            "T1..T8: pistes | B1..B8: memes touches",
            "TOP1..8: scenes | B9..16: jouer notes",
            "K1..K4: les 4 potards sous l'ecran",
            "PRESET: style | ALGO/K1: pack",
            "SEL+touche: shift | OCT-/+: pas/octave",
            "GLO: tempo/reglages | long GLO: aide"
        }
    },
    {
        "2/11 QUICK START: FIRST GROOVE",
        "2/11 DEMARRAGE RAPIDE",
        {
            "1 PRESET style, ALGO pack, PLAY",
            "2 B1..8 select track, EDIT to shape",
            "3 B9..16 play | TOP10: TEST solo",
            "4 TOP1..8 scene | K4: song step letter",
            "5 SEQ: song chain top, scenes below",
            "6 SAVE: slot | hold SAVE: 8 slots"
        },
        {
            "1 PRESET style, ALGO pack, PLAY",
            "2 B1..8 piste, EDIT pour editer",
            "3 B9..16 jouer | TOP10: TEST solo",
            "4 TOP1..8 scene | K4: lettre du pas",
            "5 SEQ: chaine en haut, scenes dessous",
            "6 SAVE: slot | long SAVE: 8 slots"
        }
    },
    {
        "3/11 HOME: 72 PACKS & CODE",
        "3/11 HOME: 72 PACKS & CODE",
        {
            "Live Strudel code (8 tracks T1..T8)",
            "PRESET:12 Styles | ALGO/K1:72 Packs",
            "K2:Scene | K3:DJ Filt | K4:Delay Mix",
            "White B1-8:Track | SEL+B1-8:Mute!",
            "White B9-16:Play (OCT-/+:Octave)",
            "TOP9:Bank | TOP10:TEST | Hold GLO:Help"
        },
        {
            "Code Strudel live (8 pistes T1..T8)",
            "PRESET:12 Styles | ALGO/K1:72 Packs",
            "K2:Scene | K3:Filt DJ | K4:Delay Mix",
            "Blanches 1-8:Piste | SEL+1-8:Mute !",
            "Blanches 9-16:Jouer (OCT-/+:Octave)",
            "N9:Bank | N10:TEST | Long GLO:Aide"
        }
    },
    {
        "4/11 SEQ: 8 SCENES & SONG",
        "4/11 SEQ: 8 SCENES & SONG",
        {
            "Arrange full 8-track song (Scenes A-H)",
            "K1:Mode (SCEN/SONG) | K2:Bars 1..16",
            "K3 / OCT-/+: Move Song Step 1..16",
            "K4:Scene A-H | TOP1-8: launch scene",
            "White B1-8:Track | SEL+B1-8:Mute",
            "TOP10:TEST | TOP11:Song | TOP9:Bank"
        },
        {
            "Cree un morceau 8 pistes (Scenes A-H)",
            "K1:Mode (SCEN/SONG) | K2:Mesures 1-16",
            "K3 / OCT-/+: Curseur Chaine 1..16",
            "K4:Scene A-H | N1-8: lancer scene",
            "Blanches 1-8:Piste | SEL+1-8:Mute",
            "N10:TEST | N11:Song | N9:Bank"
        }
    },
    {
        "5/11 EDIT 1-3: 12 BLKS/NOT",
        "5/11 EDIT 1-3: 12 BLOC/NOT",
        {
            "EDIT cycles 1/3 Blk | 2/3 Notes | 3/3 Pno",
            "1/3: Dynamic [SRC > B1..B12 +] OCT-/+",
            "ALGO:48 Strudel Fns (SEL+ALGO:12 Cats!)",
            "TOP10:TEST solo (even stopped!) SEL+11:Clr",
            "2/3 Notes: OCT:Step K2:Note K3:~/Hold",
            "B9-16:Write Note! | B1-8:Trk | SEL+B:Mut"
        },
        {
            "EDIT: 1/3 Blocs | 2/3 Notes | 3/3 Piano",
            "1/3: Dynamique [SRC > B1..B12 +] OCT-/+",
            "ALGO:48 Fns Strudel (SEL+ALGO:12 Cats!)",
            "N10:TEST solo (meme arret!) SEL+N11:Off",
            "2/3 Notes: OCT:Pas K2:Note K3:~/Tenue",
            "B9-16:Ecrire Note! | B1-8:T1-8 SEL:Mute"
        }
    },
    {
        "6/11 EDIT 3/3: PIANO->CODE",
        "6/11 EDIT 3/3: PIANO->CODE",
        {
            "EDIT 3/3: Step-Capture | REC: Live Loop",
            "Mini-keys: Full 27-key piano + sound",
            "K1:Grid 4-16 K2:Cyc K3:Rel K4:Legato",
            "Step: SEL=~ (Rest) | ENV=_ (Hold)",
            "GLO:Undo | FX:Clear | OCT-/+:Octave",
            "SAVE:Hot-swap next cycle | HOME:Back"
        },
        {
            "EDIT 3/3: Pas-a-pas | REC: Boucle Live",
            "Clavier: 27 touches piano + audition",
            "K1:Gril 4-16 K2:Cyc K3:Rel K4:Legato",
            "Pas: SEL=~ (Sil) | ENV=_ (Tenue)",
            "GLO:Undo | FX:Vider | OCT-/+:Octave",
            "SAVE:Swap au cycle | HOME:Annuler"
        }
    },
    {
        "7/11 ENV 1-2: 64 VOX/MATH",
        "7/11 ENV 1-2: 64 VOIX/MATH",
        {
            "64 engines: 32 Classic + 32 Math Formulas!",
            "ENV 1/2: K1/B1-8 Voice | SEL+K1/B:MATH!",
            "Math: WaveF Phase Karpl RingM AddHv Sync..",
            "ENV 2/2 (press ENV): Sculpt Math Formula!",
            "K1:MOD K2:FOLD K3:P-ENV K4:NOISE (SAVED!)",
            "TOP1-8:Track | B9-16:Play | TOP10:TEST"
        },
        {
            "64 moteurs: 32 Classiques + 32 Formules!",
            "ENV 1/2: K1/B1-8 Voix | SEL+K1/B:MATH!",
            "Math: WaveF Phase Karpl RingM AddHv Sync..",
            "ENV 2/2 (rappuyer ENV): Modeler Formule!",
            "K1:MOD K2:FOLD K3:P-ENV K4:BRUIT (SAUVE)",
            "N1-8:Piste | B9-16:Jouer | N10:TEST"
        }
    },
    {
        "8/11 FX 1-2 & LFO (6 TGT)",
        "8/11 FX 1-2 & LFO (6 CIBL)",
        {
            "FX 1/2: Stereo Ping-Pong Delay, DJ, Crush",
            "FX 2/2 (press FX): Stereo Reverb, Chorus,",
            "  Size & Analog Punch! TOP1-8: FX Sends",
            "LFO: Cyclic mod (1/8c..8c) SIN/TRI/SQR/SH",
            "K1:Rate K2:Wave K3:Depth K4:Target",
            "Targets: FILT/TONE/DLY/PAN/REV/CHOR"
        },
        {
            "FX 1/2: Delay Ping-Pong, Filtre DJ, Crush",
            "FX 2/2 (rappuyer FX): Reverb Stereo,",
            "  Chorus BBD & Punch! N1-8: Sends T1-T8",
            "LFO: Mod cyclique (1/8c..8c) SIN/TRI/SQR",
            "K1:Vit K2:Onde K3:Profond K4:Cible",
            "Cibles: FILT/TONE/DLY/PAN/REV/CHOR"
        }
    },
    {
        "9/11 ARP: GENERATOR",
        "9/11 ARP: GENERATEUR",
        {
            "Instant Strudel/FoxDot pattern gen!",
            "K1/B1-8:Style (UP/DN/RND/BASS/CHRD/BRK)",
            "K2:Density (1..16) | K3:Range (1-3 oct)",
            "K4:Seed (64 musical variations)",
            "TOP10:TEST preview before applying!",
            "SAVE:Hot-swap to track | B9-16:T1..T8"
        },
        {
            "Generateur de motifs instantane !",
            "K1/B1-8:Style (UP/DN/RND/BASS/CHRD/BRK)",
            "K2:Densite (1..16) | K3:Etendue 1-3 oct",
            "K4:Seed (64 variations musicales)",
            "N10:TEST pour ecouter avant d'appliquer!",
            "SAVE:Swap sur piste | B9-16:T1..T8"
        }
    },
    {
        "10/11 GLO 1-2: TEMPO & SYS",
        "10/11 GLO 1-2: TEMPO & SYS",
        {
            "GLO 1/2: K1:BPM(40-240) K2:Root K3:Scale",
            "  K4:Auto Chord Prog (6 progressions)",
            "GLO 2/2 (press GLO): K1:Lang EN/FR, BPM,",
            "  Bank, Panic + CPU/RAM/Flash v6 status",
            "Long-press GLO: Open/Close this ROM Help",
            "Hold OCT- & OCT+ 5s: UBOOT Update Mode"
        },
        {
            "GLO 1/2: K1:BPM(40-240) K2:Note K3:Gamme",
            "  K4:Progression Accords auto (6 choix)",
            "GLO 2/2 (rappuyer GLO): K1:Langue FR/EN,",
            "  BPM, Bank, Panic + etat CPU/RAM/Flash v6",
            "Appui long GLO: Ouvrir/Fermer cette Aide",
            "Maintenir OCT- + OCT+ 5s: Mode UBOOT"
        }
    },
    {
        "11/11 SAVE: 8 SLOTS",
        "11/11 SAVE: 8 SLOTS",
        {
            "SAVE: quick-save to the current slot",
            "Hold SAVE: open the 8-slot menu",
            "K1 or WHITE 1-8: pick SLOT 1..8",
            "SAVE: write (press again to overwrite)",
            "PLAY: load the selected slot",
            "HOME / GLO: close | 8 scenes per slot"
        },
        {
            "SAVE: sauvegarde rapide du slot courant",
            "Appui long SAVE: menu des 8 slots",
            "K1 ou BLANCHES 1-8: choisir SLOT 1..8",
            "SAVE: ecrire (rappuyer: ecraser)",
            "PLAY: charger le slot selectionne",
            "HOME / GLO: fermer | 8 scenes par slot"
        }
    }
};
