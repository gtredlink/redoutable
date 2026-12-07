/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1 */
#pragma once
#include <stdint.h>

#define RED_NUM_TRACKS      4u
#define RED_NUM_BLOCKS      3u
#define RED_MAX_TREE_NODES  64u
#define RED_MAX_RAW_EVENTS  64u
#define RED_MAX_GRID_SLOTS  64u
#define RED_MAX_EVENTS      16u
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
    RED_BLK_COUNT   = 5
} red_block_type_t;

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
