/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * On-device bilingual EN/FR documentation stored strictly in XIP flash (.rodata, 0 B RAM).
 * Pure ASCII only (safe on all FM-1 bitmap fonts). */
#pragma once
#include <stdint.h>

#define RED_HELP_PAGES 6u
#define RED_HELP_LINES 6u

typedef struct {
    const char *title_en;
    const char *title_fr;
    const char *en[RED_HELP_LINES];
    const char *fr[RED_HELP_LINES];
} red_help_card_t;

static const red_help_card_t RED_HELP_CARDS[RED_HELP_PAGES] = {
    {
        "1/6 NAV & TRACKS",
        "1/6 NAV & PISTES",
        {
            "PLAY: Start/Stop cycle clock",
            "SELECT enc: Track T1..T4 | ALGO: BPM",
            "Keys 1-4: Slot [SRC B1 B2 B3]",
            "Keys 5-8: Select T1..T4 | 9-12: Mute",
            "Keys 13-27: Live play active track",
            "FX: Mute track | SAVE: Save to Flash"
        },
        {
            "PLAY: Demarrer / Arreter le cycle",
            "Enc SELECT: Piste T1-T4 | ALGO: BPM",
            "Touches 1-4: Slot [SRC B1 B2 B3]",
            "Touches 5-8: Piste | 9-12: Mute T1-4",
            "Touches 13-27: Jeu live sur la piste",
            "FX: Mute piste | SAVE: Sauver Flash"
        }
    },
    {
        "2/6 PIPELINE & BLOCKS",
        "2/6 PIPELINE & BLOCS",
        {
            "Chain: [SRC] -> [B1] -> [B2] -> [B3]",
            "PRESET enc: Block type (OFF/EUC/SCL..)",
            "EUC: K1 Puls K2 Step K3 Rot K4 Prob",
            "SCL: K1 Scale K2 Root K3 Trns K4 Oct",
            "EVR: K1 Cyc K2 Rev/F2/Oct+/Mut K3 Amt",
            "DEG: K1 Spd K2 Rev K3 Drop K4 Swing"
        },
        {
            "Chaine: [SRC] -> [B1] -> [B2] -> [B3]",
            "Enc PRESET: Type (OFF/EUC/SCL/EVR/DEG)",
            "EUC: K1 Puls K2 Pas K3 Rot K4 Prob",
            "SCL: K1 Gamme K2 Ton K3 Trns K4 Oct",
            "EVR: K1 Cyc K2 Act K3 Amt K4 Offset",
            "DEG: K1 Vit K2 Rev K3 Drop K4 Swing"
        }
    },
    {
        "3/6 STEP CAPTURE (EDIT)",
        "3/6 CAPTURE PAS (EDIT)",
        {
            "Press EDIT: Piano -> Code step mode",
            "Mini-keys: Play note to add to grid",
            "SEL: Add rest (~) | ENV: Add hold (_)",
            "GLO: Undo last step | FX: Clear grid",
            "K1:Grid K2:Cyc K3:Rel/Abs K4:Legato",
            "SAVE: Apply (next cycle) | HOME: Exit"
        },
        {
            "Appuyer EDIT: Mode Piano -> Code pas",
            "Clavier: Jouer note pour l'ajouter",
            "SEL: Silence (~) | ENV: Tenue (_)",
            "GLO: Annuler pas | FX: Tout effacer",
            "K1:Grille K2:Cyc K3:Rel/Abs K4:Legato",
            "SAVE: Valider (cycle) | HOME: Annuler"
        }
    },
    {
        "4/6 LIVE CAPTURE (REC)",
        "4/6 CAPTURE LIVE (REC)",
        {
            "Press REC: Loop record on active track",
            "Play mini-keys live over the cycle!",
            "Turn K1-K4 anytime to re-compress:",
            "K1:Grid 4/8/12/16 | K2:Cycles 0.5..4",
            "K3:Rel degree/Abs | K4:Legato density",
            "GLO:Undo | FX:Clear | SAVE:Hot-swap"
        },
        {
            "Appuyer REC: Enregistrement en boucle",
            "Jouer au clavier sur le cycle actif !",
            "Tourner K1-K4 pour recompresser live:",
            "K1:Grille 4/8/12/16 | K2:Cycles 0.5-4",
            "K3:Degre Rel/Abs | K4:Densite Legato",
            "GLO:Undo | FX:Vider | SAVE:Hot-swap"
        }
    },
    {
        "5/6 MINI-NOTATION",
        "5/6 MINI-NOTATION",
        {
            "Cycle = 0.0 to 1.0 (3 items=triplets)",
            "0 2 4 : Scale degrees (FoxDot scale)",
            "[4 5] : Subgroup (subdivided evenly)",
            "~ : Rest (silence) | _ : Hold sustain",
            "Track 4 Drums: x=Kick o=Snr -=Hat *=Pr",
            "SRC knobs: K1 Cyc K2 Trns K3 Ton K4 Lvl"
        },
        {
            "Cycle = 0.0 a 1.0 (3 elem = triolets)",
            "0 2 4 : Degres gamme globale FoxDot",
            "[4 5] : Sous-groupe (subdivise egal)",
            "~ : Silence | _ : Tenue (legato)",
            "Piste 4 Drums: x=Kik o=Snr -=Hat *=Prc",
            "SRC: K1 Cyc K2 Trns K3 Tone K4 Niveau"
        }
    },
    {
        "6/6 GLOBAL, MIDI & OTA",
        "6/6 GLOBAL, MIDI & OTA",
        {
            "GLO: Global Root/Scale, Lang FR/EN,",
            "Master Drive + SAVE project to Flash.",
            "USB & TRS MIDI Out: Ch 1..4 auto gate.",
            "Hold SEL (or ARP): Open/Close Help.",
            "Hold OCT- + OCT+ (5s): Firmware update",
            "REDOUTABLE v0.0.1 by gtredlink"
        },
        {
            "GLO: Gamme globale, Langue FR/EN,",
            "Drive Master + SAVE projet en Flash.",
            "Sortie MIDI USB & TRS: Canaux 1 a 4.",
            "Maintenir SEL (ou ARP): Ouvrir Aide.",
            "Maintenir OCT- + OCT+ (5s): Mise a jr",
            "REDOUTABLE v0.0.1 par gtredlink"
        }
    }
};
