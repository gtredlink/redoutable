/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * On-device bilingual EN/FR documentation stored strictly in XIP flash (.rodata, 0 B RAM). */
#pragma once
#include <stdint.h>

#define RED_HELP_PAGES 8u
#define RED_HELP_LINES 6u

typedef struct {
    const char *title_en;
    const char *title_fr;
    const char *en[RED_HELP_LINES];
    const char *fr[RED_HELP_LINES];
} red_help_card_t;

static const red_help_card_t RED_HELP_CARDS[RED_HELP_PAGES] = {
    {
        "1/8 HOME: LIVE CODE",
        "1/8 HOME: CODE GLOBAL",
        {
            "Shows live Strudel code (T1-4 / T5-8)",
            "K1:Pack (INIT + 8) | K2:Scene A..D",
            "K3:Master DJ Filt  | K4:Delay Mix",
            "White B1-8:Track | SEL+B1-8:Mute!",
            "White B9-16:Play (OCT-/+:Octave!)",
            "TOP1-4:Scn | TOP9:Shift | Hold SEL"
        },
        {
            "Code Strudel live (8 pistes T1-T8) !",
            "K1:Pack (INIT + 8) | K2:Scene A..D",
            "K3:Filtre DJ Mstr  | K4:Delay Mix",
            "Blanches 1-8:Piste | SEL+1-8:Mute !",
            "Blanches 9-16:Jouer (OCT-/+:Octave)",
            "N1-4:Scn | N9:Shift | Long SEL:Aide"
        }
    },
    {
        "2/8 SEQ: SCENES & SONG",
        "2/8 SEQ: SCENES & SONG",
        {
            "Build a full 8-track song (Scenes A-D)",
            "K1:Mode (SCEN/SONG) | K2:Bars 1..8",
            "K3 / OCT-/+: Move Song Step 1..8",
            "K4:Set Step A-D | TOP1-4/5-8:Scn/Cpy",
            "White B1-8:Track | SEL+B1-8:Mute",
            "B9-16:Play | TOP11:Song | TOP9:Shift"
        },
        {
            "Cree un morceau 8 pistes (Scenes A-D)",
            "K1:Mode (SCEN/SONG) | K2:Mesures 1-8",
            "K3 / OCT-/+: Curseur Chaine 1..8",
            "K4:Scene A-D | Noires 1-4/5-8:Scn/Cp",
            "Blanches 1-8:Piste | SEL+1-8:Mute",
            "B9-16:Jouer | N11:Song | N9:Shift"
        }
    },
    {
        "3/8 EDIT: BLOCKS & SNIP",
        "3/8 EDIT: BLOCS & SUGG",
        {
            "Pipeline: [SRC] > [B1] > [B2] > [B3]",
            "OCT-/+ or TOP1-4: Move Left/Right!",
            "PRESET enc: Autocomplete snippets",
            "K1-K4: Tweak active slot params",
            "EDITx2: Step Piano->Code | SEL:Shift",
            "B1-8:Trk | SEL+B:Mute | B9-16:Play"
        },
        {
            "Pipeline: [SRC] > [B1] > [B2] > [B3]",
            "OCT-/+ ou Noires 1-4: Gauche/Droite",
            "Enc PRESET: Suggestions auto live !",
            "K1-K4: Regler les 4 params du slot",
            "EDITx2: Piano->Code | SEL:Shift",
            "B1-8:Trk | SEL+B:Mute | B9-16:Jouer"
        }
    },
    {
        "4/8 PIANO -> CODE",
        "4/8 PIANO -> CODE",
        {
            "EDITx2: Step-Capture | REC: Live Loop",
            "Mini-keys: Full 27-key piano + sound",
            "K1:Grid 4-16 K2:Cyc K3:Rel K4:Legato",
            "Step: SEL=~ (Rest) | ENV=_ (Hold)",
            "GLO:Undo | FX:Clear | OCT-/+:Octave",
            "SAVE:Hot-swap next cycle | HOME:Back"
        },
        {
            "EDITx2: Pas-a-pas | REC: Boucle Live",
            "Clavier: 27 touches piano + audition",
            "K1:Gril 4-16 K2:Cyc K3:Rel K4:Legato",
            "Pas: SEL=~ (Sil) | ENV=_ (Tenue)",
            "GLO:Undo | FX:Vider | OCT-/+:Octave",
            "SAVE:Swap au cycle | HOME:Annuler"
        }
    },
    {
        "5/8 ENV: 32 VOICES",
        "5/8 ENV: 32 SONS/KITS",
        {
            "8 voices/kits per track (32 total)!",
            "K1:Voice/Kit (1..8) | K2:Tone/Cutoff",
            "K3:Decay / Release  | K4:Track Level",
            "White B1-8: Pick voice directly",
            "White B9-16: Audition (OCT-/+:Oct)",
            "Black TOP1-8 or SELECT: Track T1-T8"
        },
        {
            "8 voix/kits par piste (32 au total) !",
            "K1:Voix/Kit (1..8)  | K2:Tone/Cutoff",
            "K3:Decay / Release  | K4:Niveau",
            "Blanches 1-8: Choisir la voix (1..8)",
            "Blanches 9-16: Jouer (OCT-/+:Octave)",
            "Noires 1-8 ou SELECT: Piste T1..T8"
        }
    },
    {
        "6/8 FX & LFO MOD",
        "6/8 FX & MOD LFO",
        {
            "FX: Stereo cycle-synced Ping-Pong Dly",
            "K1:Dly Mix K2:Div K3:DJ Filt K4:Crush",
            "FX TOP1-8: Toggle Delay Send T1-T8",
            "LFO: Cyclic modulation (1/4c..4c)",
            "K1:Rate K2:Wave K3:Depth K4:Target",
            "Targets: FILT / TONE / DLY / PAN"
        },
        {
            "FX: Delay stereo synchro au cycle",
            "K1:Dly Mix K2:Div K3:DJ Filt K4:Crush",
            "FX Noires 1-8: Send Delay T1..T8",
            "LFO: Modulation cyclique (1/4c..4c)",
            "K1:Vit K2:Onde K3:Profond K4:Cible",
            "Cibles: FILT / TONE / DLY / PAN"
        }
    },
    {
        "7/8 ARP: GENERATOR",
        "7/8 ARP: GENERATEUR",
        {
            "Instant Strudel/FoxDot pattern gen!",
            "K1:Style (UP/DN/RND/BASS/CHRD/BRK..)",
            "K2:Density (1..8) | K3:Range (1-2o)",
            "K4:Seed (32 musical variations)",
            "Press SAVE: Hot-swap to active track",
            "B1-8:Style | B9-16 or SELECT:T1..T8"
        },
        {
            "Generateur de motifs instantane !",
            "K1:Style (UP/DN/RND/BASS/CHRD/BRK..)",
            "K2:Densite (1..8) | K3:Etendue 1-2o",
            "K4:Seed (32 variations musicales)",
            "Appuyer SAVE: Appliquer sur la piste",
            "B1-8:Style | B9-16 ou SELECT:T1..T8"
        }
    },
    {
        "8/8 GLO, CHORDS & OTA",
        "8/8 GLO, ACCORDS & OTA",
        {
            "K1:Root C..B | K2:FoxDot Global Scale",
            "K3:Auto Chord Prog (i-VI-III-VII...)",
            "K4:Language (EN/FR)",
            "SAVE: Persist all 4 Scenes to Flash!",
            "USB & TRS MIDI Out: Channels 1..4",
            "Hold OCT-+OCT+ (5s): Firmware update"
        },
        {
            "K1:Tonique | K2:Gamme globale FoxDot",
            "K3:Progression d'accords auto (4 cyc)",
            "K4:Langue (FR/EN)",
            "SAVE: Sauver 4 Scenes + Song en Flash",
            "Sortie MIDI USB & TRS: Canaux 1 a 4",
            "Long OCT-+OCT+ (5s): Mise a jour OTA"
        }
    }
};
