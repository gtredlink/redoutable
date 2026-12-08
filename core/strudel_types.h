/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1 */
#pragma once
#include <stdint.h>

#define RED_NUM_TRACKS      8u   /* Bank 1: T1..T4, Bank 2: T5..T8 */
#define RED_NUM_BLOCKS      6u   /* Chain up to 6 Strudel functions per track (B1..B6)! */
#define RED_NUM_SCENES      8u   /* 8 Independent Scenes A..H (each with own mutes, patterns & blocks) */
#define RED_SONG_LEN        16u  /* 16-step Song Arranger chain */
#define RED_MAX_TREE_NODES  64u
#define RED_MAX_RAW_EVENTS  64u
#define RED_MAX_GRID_SLOTS  64u
#define RED_MAX_EVENTS      24u
#define RED_NO_NODE         0xFFu

#define RED_NODE_FLAG_REL   0x01u   /* value is relative scale degree (-12..+24), else MIDI (0..127) */

typedef enum {
    RED_NODE_EMPTY    = 0,
    RED_NODE_REST     = 1,   /* ~ */
    RED_NODE_HOLD     = 2,   /* _ */
    RED_NODE_NOTE     = 3,   /* MIDI or relative degree */
    RED_NODE_SUBGROUP = 4    /* [ ... ] */
} red_node_type_t;

typedef enum {
    RED_BLK_NONE    = 0,
    RED_BLK_EUC     = 1,     /* K1:Pulses, K2:Steps, K3:Rot, K4:Prob */
    RED_BLK_SCALE   = 2,     /* K1:Scale, K2:Root, K3:Transp, K4:Oct */
    RED_BLK_EVERY   = 3,     /* K1:EveryN, K2:Action, K3:Param, K4:Offset */
    RED_BLK_DEGRADE = 4,     /* K1:Speed, K2:Rev, K3:DropProb, K4:Swing */
    RED_BLK_JUX     = 5,     /* K1:Act(OCT+/5TH/REV..), K2:Vel, K3:Off, K4:Prob */
    RED_BLK_PLY     = 6,     /* K1:Rep(2..6x), K2:Decay, K3:Ramp, K4:Prob */
    RED_BLK_CHORD   = 7,     /* K1:Voic(5TH/TRI/7TH..), K2:Inv, K3:Strum, K4:Vel */
    RED_BLK_ITER    = 8,     /* K1:Mode(ITER/PAL/SHF/MIR), K2:Step, K3:Acc, K4:Hum */
    RED_BLK_COUNT   = 9
} red_block_type_t;

typedef enum {
    RED_PROG_OFF = 0,
    RED_PROG_EPIC,       /* i - VI - III - VII */
    RED_PROG_MINOR,      /* i - iv - v - i */
    RED_PROG_POP,        /* I - V - vi - IV */
    RED_PROG_JAZZ,       /* ii - V - I - vi */
    RED_PROG_ANDALUS,    /* i - VII - VI - V */
    RED_PROG_COUNT
} red_prog_id_t;

typedef enum {
    RED_ARP_UP = 0,
    RED_ARP_DOWN,
    RED_ARP_UPDN,
    RED_ARP_RND,
    RED_ARP_BASS,
    RED_ARP_CHRD,
    RED_ARP_BRK,
    RED_ARP_EUCL,
    RED_ARP_COUNT
} red_arp_style_t;

typedef enum {
    RED_LFO_SIN = 0,
    RED_LFO_TRI,
    RED_LFO_SQR,
    RED_LFO_SH,
    RED_LFO_WAVE_COUNT
} red_lfo_wave_t;

typedef enum {
    RED_LFO_TGT_FILT = 0,
    RED_LFO_TGT_TONE,
    RED_LFO_TGT_DLY,
    RED_LFO_TGT_PAN,
    RED_LFO_TGT_REV,
    RED_LFO_TGT_CHOR,
    RED_LFO_TGT_COUNT
} red_lfo_target_t;

typedef struct {
    uint8_t  type;           /* red_node_type_t */
    int8_t   value;          /* MIDI (0..127) or relative degree (-12..+24) */
    uint8_t  velocity;       /* 0..127 */
    uint8_t  flags;          /* RED_NODE_FLAG_REL */
    uint8_t  first_child;    /* index in node pool, or RED_NO_NODE */
    uint8_t  next_sibling;   /* index in node pool, or RED_NO_NODE */
    uint8_t  child_count;    /* number of direct children (SUBGROUP) */
    uint8_t  _pad;
} red_node_t;

typedef struct {
    float    phase;          /* [0.0f, cycles) */
    int8_t   midi_note;      /* 0..127 */
    float    duration;       /* in cycles */
    uint8_t  velocity;       /* 0..127 */
} red_raw_event_t;

typedef struct {
    uint8_t  track;          /* 0..3 */
    int8_t   pitch;          /* resolved MIDI note 0..127 (or drum id on track 3) */
    uint8_t  velocity;       /* 0..127 */
    uint8_t  node_idx;       /* AST leaf index for LCD playhead highlight */
    float    gate_cycles;    /* note duration in cycles */
} red_note_event_t;
