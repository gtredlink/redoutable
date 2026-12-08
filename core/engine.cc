/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * Full 4-track continuous-cycle live-coding engine (v0.1.0):
 * 4 Scenes (A..D), Song Arranger, Global Chord Progressions, ARP Generator,
 * FX & Cyclic LFO state, Global Strudel Code Formatter & Compact Persistence.
 * Zero heap allocation, strict single-precision float, zero libm. */
#include "engine_bridge.h"
#include "pattern_tree.h"
#include "pattern_compress.h"
#include "blocks.h"

namespace red {

static const uint8_t kGridSizes[4]  = {4, 8, 12, 16};
static const float   kCycleLens[6]  = {0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 8.0f};
static const uint8_t kSongBars[5]   = {1, 2, 4, 8, 16};
static const float   kDegradeSpd[11] = {
    0.25f, 0.333333f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 6.0f, 8.0f
};
static const int8_t  kTrackOct[8]   = {2, 4, 5, 3, 2, 3, 5, 3}; /* T1-4: BAS/PLK/LED/DRM | T5-8: SUB/PAD/SYN/PRC */

/* 6 Global Chord Progressions (scale-degree offsets over 4 cycles, Strudel .add("<...>")) */
static const int8_t kProgs[RED_PROG_COUNT][4] = {
    {0,  0,  0,  0},  /* OFF */
    {0, -2,  2, -1},  /* i-VI-III-VII */
    {0,  3,  4,  0},  /* i-iv-v-i */
    {0,  4,  5,  3},  /* I-V-vi-IV */
    {1,  4,  0,  5},  /* ii-V-I-vi */
    {0, -1, -2, -3},  /* i-VII-VI-V */
};
static const char *const kProgNames[RED_PROG_COUNT] = {
    "OFF", "i-VI-III-VII", "i-iv-v-i", "I-V-vi-IV", "ii-V-I-vi", "i-VII-VI-V"
};

/* 4 engine families x 16 voices (0..7 Classic + 8..15 Mathematical Formulas) = 64 engines! */
static const char *const kVoiceNames[4][RED_NUM_VOICES] = {
    {"SubFM", "Acid3", "Reese", "PlukB", "FM80s", "Wobbl", "MoogB", "808Bs",
     "WaveF", "Phase", "Karpl", "RingM", "AddHv", "SyncS", "Formt", "ByteB"},
    {"FMBel", "EPian", "Harp",  "ChrdS", "Kalim", "Organ", "Sitar", "PadWv",
     "WaveF", "Phase", "Karpl", "RingM", "AddHv", "SyncS", "Formt", "ByteB"},
    {"DetSw", "SqSyn", "Chip8", "Brass", "Choir", "Flute", "Tranc", "ZapFM",
     "WaveF", "Phase", "Karpl", "RingM", "AddHv", "SyncS", "Formt", "ByteB"},
    {"909Cl", "808Dp", "DubKt", "Elctr", "Acous", "LoFiD", "AfroP", "ChipD",
     "FMDrM", "Modal", "Glitc", "ZapDr", "Sub8M", "Metal", "WoodM", "Noise"},
};
static const char *const kMathFormulas[2][8] = {
    {
        "sin(p*(1+4F)+M*sin(rp))",
        "sin(warp(p, d=1-F))",
        "sum(sin(kp)*e^k)+burst",
        "sin(p)*sin(p*(1+5M))",
        "sum_{k=1..5} sin(kp)/k",
        "saw(frac(p*(1+6M*e)))",
        "sin(p*(2+7M))*(1-p)^2",
        "(t*(1+M))^(t>>(2+F))"
    },
    {
        "sin(f(e)+M*sin(1.4f))",
        "sum sin(f*[1,1.58,2.31])",
        "(t*M)^(t>>F) micro-hit",
        "fold(sin(f0*e^2), F)",
        "tanh(sin(sub)+F*sin(2f))",
        "xor(sq(f*[1,1.4,1.9,2.7]))",
        "sin(f1)+sin(f1*1.47)",
        "svf(pink_noise, M, F)"
    }
};

static const char *const kPackCatNames[RED_NUM_PACK_CATS] = {
    "INIT", "CLUB", "CHILL", "BASS", "RETRO", "WORLD", "IDM",
    "ACID", "MODUL", "GROOV", "DARK", "SPACE", "LIVE"
};
static const char *const kPackNames[RED_NUM_PACKS] = {
    "INIT",
    /*  1: CLUB  ( 1.. 6) */ "CYBER",  "ACID",   "TECHNO", "HOUSE",  "TRANCE", "HARDTC",
    /*  2: CHILL ( 7..12) */ "LOFI",   "AMBI",   "CHILL",  "DRONE",  "DOWNTP", "SLEEP",
    /*  3: BASS  (13..18) */ "DUB",    "DNB",    "TRAP",   "GARAGE", "JUNGLE", "HALFTM",
    /*  4: RETRO (19..24) */ "CHIP",   "SYNTHW", "ELECTR", "DISCO",  "ITLDSC", "VAPOR",
    /*  5: WORLD (25..30) */ "AFRO",   "ORIENT", "LATIN",  "ZEN",    "BALKAN", "REGGAE",
    /*  6: IDM   (31..36) */ "IDM",    "GLITCH", "MINIML", "CINEMA", "BREAKC", "MICRO",
    /*  7: ACID  (37..42) */ "303RAW", "SQUELC", "ACIDHS", "ACIDTK", "DETRT",  "RAVE",
    /*  8: MODUL (43..48) */ "TURING", "WESTC",  "BUCHLA", "KARPL",  "FORMNT", "BYTEBT",
    /*  9: GROOV (49..54) */ "FUNK",   "NEOSUL", "JAZHOP", "BOOMB",  "NUJAZ",  "AFROBT",
    /* 10: DARK  (55..60) */ "EBM",    "INDUS",  "DARKWV", "WITCH",  "PHONK",  "CYBDK",
    /* 11: SPACE (61..66) */ "BERLIN", "KOSMIK", "PSYCHL", "GOA",    "ORBIT",  "NEBULA",
    /* 12: LIVE  (67..72) */ "STRUDL", "ALGORV", "TIDAL",  "SONCPI", "POLYRY", "CANON"
};

static const char *const kSnipCatNames[RED_NUM_SNIP_CATS] = {
    "RHYTHM", "TIME", "HARMONY", "JUX/OFF", "GLITCH", "EVOLVE",
    "CHUNK", "FILL", "ECHO", "ARP/MSK", "MELODY", "GROOVE"
};

struct SnippetDef {
    const char *code;
    const char *desc_en;
    const char *desc_fr;
    uint8_t     cat;
    uint8_t     blk_type;
    int16_t     p[4];
};

static const SnippetDef kSnippets[RED_NUM_SNIPPETS] = {
    {"OFF",         "Bypass block",          "Desactiver bloc",       0, RED_BLK_NONE,    {0, 0, 0, 0}},
    /* 0: RHYTHM (1..4) */
    {".euc(5,8)",   "Euclid 5/8 Cinquillo",  "Euclide 5/8 Cinquillo", 0, RED_BLK_EUC,     {5, 8, 0, 100}},
    {".euc(3,8)",   "Euclid 3/8 Tresillo",   "Euclide 3/8 Tresillo",  0, RED_BLK_EUC,     {3, 8, 0, 100}},
    {".euc(7,12)",  "Euclid 7/12 Afro",      "Euclide 7/12 Afro",     0, RED_BLK_EUC,     {7, 12, 0, 100}},
    {".euc(5,16)",  "Euclid 5/16 Syncope",   "Euclide 5/16 Syncope",  0, RED_BLK_EUC,     {5, 16, 2, 95}},
    /* 1: TIME (5..8) */
    {".fast(2)",    "Double speed 2x",       "Double vitesse 2x",     1, RED_BLK_DEGRADE, {6, 0, 0, 0}},
    {".slow(2)",    "Half speed 0.5x",       "Demi-vitesse 0.5x",     1, RED_BLK_DEGRADE, {2, 0, 0, 0}},
    {".rev()",      "Reverse pattern",       "Inverser le motif",     1, RED_BLK_DEGRADE, {4, 1, 0, 0}},
    {".swg(45%)",   "Groove Swing 45%",      "Swing Groove 45%",      1, RED_BLK_DEGRADE, {4, 0, 0, 45}},
    /* 2: HARMONY (9..12) */
    {".chd(TRI)",   "Triad Chords",          "Accords Triades",       2, RED_BLK_CHORD,   {CHORD_TRI, 0, 1, 75}},
    {".chd(7TH)",   "Lush 7th Chords",       "Accords 7eme riches",   2, RED_BLK_CHORD,   {CHORD_7TH, 1, 2, 70}},
    {".chd(5TH)",   "Power 5th Layer",       "Quintes puissantes",    2, RED_BLK_CHORD,   {CHORD_5TH, 0, 0, 80}},
    {".scl(PMIN)",  "Lock Penta Minor",      "Gamme Penta Mineure",   2, RED_BLK_SCALE,   {RED_SCALE_PENTA_MIN, 0, 0, 0}},
    /* 3: JUX/OFF (13..16) */
    {".jux(5TH)",   "Parallel 5th Harmony",  "Voix parallele Quinte", 3, RED_BLK_JUX,     {JUX_5TH, 75, 0, 100}},
    {".jux(OCT+)",  "Shimmer +1 Oct Layer",  "Doublage +1 Octave",    3, RED_BLK_JUX,     {JUX_OCTP, 70, 0, 100}},
    {".jux(REV)",   "Mirror Reverse Voice",  "Voix miroir inversee",  3, RED_BLK_JUX,     {JUX_REV, 75, 0, 100}},
    {".off(1/8)",   "Canon Echo +1 Oct",     "Canon decale +1 Oct",   3, RED_BLK_JUX,     {JUX_OCTP, 75, 4, 100}},
    /* 4: GLITCH (17..20) */
    {".ply(3)",     "Triplet Ratchet 3x",    "Roulement Triolet 3x",  4, RED_BLK_PLY,     {1, 0, 0, 65}},
    {".stut(4)",    "Stutter Echo 4x",       "Echo Stutter 4x",       4, RED_BLK_PLY,     {2, 55, 0, 80}},
    {".ply(4,+1)",  "Rising Laser Roll 4x",  "Ratchet montant 4x",    4, RED_BLK_PLY,     {2, 20, 1, 60}},
    {".deg(30%)",   "Random Glitch Drop",    "Glitch aleatoire 30%",  4, RED_BLK_DEGRADE, {4, 0, 30, 35}},
    /* 5: EVOLVE (21..24) */
    {".iter(4)",    "Shift Phase / Cycle",   "Decalage 1/4 par cyc",  5, RED_BLK_ITER,    {ITER_SHIFT, 2, 30, 15}},
    {".palin()",    "Palindrome Fwd/Rev",    "Aller-Retour cyclique", 5, RED_BLK_ITER,    {ITER_PALIN, 2, 25, 10}},
    {".ev(4,rev)",  "Reverse every 4 cyc",   "Inverser ts les 4 cyc", 5, RED_BLK_EVERY,   {4, EVERY_REV, 100, 0}},
    {".ev(4,f2)",   "Double-time every 4",   "Double vit ts les 4",   5, RED_BLK_EVERY,   {4, EVERY_FAST2, 50, 0}},
    /* 6: CHUNK (25..28) */
    {".chk(4,rev)", "Chunk 4: Reverse slice","Tranche 1/4 inversee",  6, RED_BLK_CHUNK,   {2, CHUNK_REV, 0, 100}},
    {".chk(4,o+)",  "Chunk 4: +1 Oct sweep", "Tranche 1/4 +1 Oct",    6, RED_BLK_CHUNK,   {2, CHUNK_OCTP, 0, 100}},
    {".chk(4,f2)",  "Chunk 4: 2x Rush slice","Tranche 1/4 vit 2x",    6, RED_BLK_CHUNK,   {2, CHUNK_FAST2, 0, 100}},
    {".chk(8,mut)", "Chunk 8: Moving cutout","Tranche 1/8 coupee",    6, RED_BLK_CHUNK,   {4, CHUNK_MUTE, 2, 100}},
    /* 7: FILL (29..32) */
    {".fil(4,r4)",  "Fill 4x Roll last beat","Fill roulement 4x fin", 7, RED_BLK_FILL,    {1, 1, FILL_ROLL4, 100}},
    {".fil(4,snr)", "Fill Snare/Arp Burst",  "Fill burst fin mesure", 7, RED_BLK_FILL,    {1, 1, FILL_SNARE, 100}},
    {".fil(4,drp)", "Fill Pre-Drop Silence", "Coupure avant le drop", 7, RED_BLK_FILL,    {1, 1, FILL_DROP, 100}},
    {".fil(4,ris)", "Fill Rising Pitch End", "Montee fin de phrase",  7, RED_BLK_FILL,    {1, 2, FILL_RISE, 100}},
    /* 8: ECHO (33..36) */
    {".ech(3,1/8)", "Note Echo 3x @ 1/8",    "Echo notes 3x 1/8",     8, RED_BLK_ECHO,    {3, 3, 70, 0}},
    {".ech(4,3/16)","Dotted Dub Echo 4x",    "Echo Dub pointe 4x",    8, RED_BLK_ECHO,    {4, 4, 72, 0}},
    {".ech(3,+7)",  "Shimmer +1 Oct Echo",   "Echo Shimmer +1 Oct",   8, RED_BLK_ECHO,    {3, 3, 68, 7}},
    {".ech(4,+2)",  "Ascending Arp Echo",    "Echo arpege montant",   8, RED_BLK_ECHO,    {4, 1, 75, 2}},
    /* 9: ARP/MSK (37..40) */
    {".arp(UP,16)", "Live Arp Up 1/16",      "Arpege montant 1/16",   9, RED_BLK_ARP,     {ARPBLK_UP, 4, 1, 70}},
    {".arp(UD,12)", "Triplet Arp Up-Down",   "Arpege triolet A/R",    9, RED_BLK_ARP,     {ARPBLK_UPDN, 3, 2, 65}},
    {".msk(CLAV)",  "Son Clave Rhythm Mask", "Masque Clave Son",      9, RED_BLK_MASK,    {3, 3, 0, 0}},
    {".msk(OFFB)",  "Offbeat Syncopation",   "Masque contretemps",    9, RED_BLK_MASK,    {1, 1, 0, 0}},
    /* 10: MELODY (41..44) */
    {".add(EPIC)",  "Track Prog i-VI-III-7", "Prog piste i-VI-III",  10, RED_BLK_ADD,     {1, 2, 100, 0}},
    {".add(OCT8)",  "Octave Jump Bassline",  "Saut d'octave 1/2c",   10, RED_BLK_ADD,     {4, 1, 100, 0}},
    {".wlk(25%)",   "Turing Walk 25% Mut",   "Turing Machine 25%",   10, RED_BLK_WALK,    {25, 5, 2, 0}},
    {".wlk(LOCK)",  "Locked Turing Loop",    "Boucle Turing figee",  10, RED_BLK_WALK,    {0, 5, 2, 3}},
    /* 11: GROOVE (45..48) */
    {".gat(0.25)",  "Acid Staccato 0.25x",   "Staccato acide 0.25x", 11, RED_BLK_GATE,    {1, GDYN_FLAT, 50, 35}},
    {".gat(2.0)",   "Lush Legato 2.0x",      "Legato ample 2.0x",    11, RED_BLK_GATE,    {7, GDYN_FLAT, 50, 35}},
    {".dyn(CRES)",  "Crescendo Velocity",    "Crescendo dynamique",  11, RED_BLK_GATE,    {4, GDYN_CRES, 80, 30}},
    {".dyn(OFFB)",  "Offbeat Groove Accents","Accents contretemps",  11, RED_BLK_GATE,    {4, GDYN_OFFB, 75, 40}},
};

static const float kLfoRates[8] = {0.125f, 0.25f, 0.5f, 1.0f, 2.0f, 3.0f, 4.0f, 8.0f};
static const char *const kLfoRateNames[8] = {"1/8c", "1/4c", "1/2c", "1c", "2c", "3c", "4c", "8c"};
static const char *const kLfoWaveNames[RED_LFO_WAVE_COUNT] = {"SIN", "TRI", "SQR", "S&H"};
static const char *const kLfoTgtNames[RED_LFO_TGT_COUNT]   = {"FILT", "TONE", "DLY", "PAN", "REV", "CHOR"};
static const char *const kDlyDivNames[8] = {"1/16", "1/12", "1/8", "3/16", "1/4", "1/3", "3/8", "1/2"};
static const char *const kArpStyleNames[RED_ARP_COUNT] = {
    "UP", "DOWN", "UPDN", "RND", "BASS", "CHRD", "BRK", "EUCL"
};

/* A Scene snapshot: stores all 4 tracks' patterns, blocks, mutes & cycle lengths */
struct SceneData {
    PatternTree trees[RED_NUM_TRACKS];
    Block       blocks[RED_NUM_TRACKS][RED_NUM_BLOCKS];
    uint8_t     cyclesIdx[RED_NUM_TRACKS];
    uint8_t     muteMask; /* bits 0..3 */
};

struct TrackRuntime {
    PatternTree pendingTree;
    bool        hasPending;
    uint8_t     pendingCyclesIdx;
    int8_t      transpose;
    uint8_t     voice;      /* 0..15 (0..7 Classic, 8..15 Math Formulas) */
    uint8_t     tone;       /* 0..100 */
    uint8_t     decay;      /* 0..100 */
    uint8_t     level;      /* 0..100 */
    uint8_t     mathMod;    /* 0..100 Formula Ratio / Mod Index */
    uint8_t     mathFold;   /* 0..100 Wavefold / Distortion / Warp */
    int8_t      mathPenv;   /* -50..+50 Pitch Envelope Sweep */
    uint8_t     mathNoise;  /* 0..100 Breath Noise / Sub Layer */
    uint8_t     activeLeaf;
    uint8_t     lastEucStep;
    bool        eucInitialized;
    uint8_t     arpLastStep;
    bool        arpInitialized;
    int8_t      walkBuf[16];
    uint8_t     walkLastStep;
    uint8_t     walkSeedInit;
    bool        isDrum;
    Rng         rng;
};

struct DraftEditor {
    uint8_t         mode;          /* 0=off, 1=step, 2=live */
    uint8_t         track;
    uint8_t         gridIdx;       /* 0..3 -> 4, 8, 12, 16 */
    uint8_t         cyclesIdx;     /* 0..3 -> 0.5, 1, 2, 4 */
    uint8_t         relativeMode;  /* 0=abs, 1=rel */
    uint8_t         legatoPct;     /* 0..100 */
    uint8_t         stepCount;
    uint8_t         rawCount;
    GridSlot        stepGrid[RED_MAX_GRID_SLOTS];
    GridSlot        quantGrid[RED_MAX_GRID_SLOTS];
    red_raw_event_t rawEvents[RED_MAX_RAW_EVENTS];
    PatternTree     previewTree;
};

struct ArpGen {
    uint8_t     track;
    uint8_t     style;
    uint8_t     density;    /* 1..8 */
    uint8_t     range;      /* 1..2 */
    uint8_t     seed;       /* 0..31 */
    PatternTree previewTree;
};

struct EngineState {
    float        bpm;
    float        phase;          /* continuous [0.0f, 1.0f) */
    uint32_t     cycle;
    bool         playing;
    bool         justStarted;
    uint8_t      globalRoot;     /* 0..11 */
    uint8_t      globalScale;    /* red_scale_id_t */
    uint8_t      progId;         /* red_prog_id_t */
    uint8_t      activePack;     /* 0..RED_NUM_PACKS-1 */
    uint8_t      lang;           /* 0=EN, 1=FR */

    /* Scenes & Song Arranger */
    SceneData    scenes[RED_NUM_SCENES];
    uint8_t      activeScene;
    int8_t       pendingScene;   /* -1 = none */
    bool         songEnabled;
    uint8_t      songBarsIdx;    /* 0:1, 1:2, 2:4, 3:8 */
    uint8_t      songChain[RED_SONG_LEN]; /* 0..3=A..D, 4=END */
    uint8_t      songPos;        /* 0..7 */
    uint8_t      songBarCount;

    /* Per-track runtime & synth voice params */
    TrackRuntime tracks[RED_NUM_TRACKS];

    /* FX & LFO */
    red_fx_cfg_t  fx;
    red_lfo_cfg_t lfo;
    float         lfoVal;
    uint32_t      lfoLastStep;
    float         lfoShVal;
    Rng           lfoRng;

    /* Editors */
    DraftEditor  draft;
    ArpGen       arp;
    GridSlot     stepEdit[16];
    uint8_t      stepEditTrack;
    uint8_t      stepEditLen;

    /* Solo TEST / Function Audition Preview (works even when PLAY is stopped!) */
    bool         testActive;
    uint8_t      testTrack;
    uint8_t      testMaxCycles;
    bool         testUseSeed;
    bool         testUseArp;
    bool         testJustStarted;
    float        testPhase;
    uint32_t     testCycle;
    PatternTree  testSeedTree;
};

static EngineState g_eng;

static inline float wrap01(float x) {
    while (x < 0.0f) x += 1.0f;
    while (x >= 1.0f) x -= 1.0f;
    return x;
}

static inline SceneData &curScene() {
    return g_eng.scenes[g_eng.activeScene % RED_NUM_SCENES];
}

/* Fast parabolic sine approximation on [0, 1) without libm */
static float fastSin01(float p) {
    float x = p * 2.0f - 1.0f; /* [-1, 1) */
    float ax = (x < 0.0f) ? -x : x;
    float y = 4.0f * x * (1.0f - ax);
    float ay = (y < 0.0f) ? -y : y;
    return 0.225f * (y * ay - y) + y;
}

static void updateLfo() {
    float rate = kLfoRates[g_eng.lfo.rate_idx % 8u];
    float cycF = (float)(g_eng.cycle % 16u) + g_eng.phase;
    float p = wrap01(cycF * rate);
    uint32_t step = (uint32_t)(cycF * rate * 4.0f);
    float v = 0.0f;
    switch ((red_lfo_wave_t)g_eng.lfo.wave) {
    case RED_LFO_SIN:
        v = fastSin01(p);
        break;
    case RED_LFO_TRI:
        v = (p < 0.5f) ? (p * 4.0f - 1.0f) : (3.0f - p * 4.0f);
        break;
    case RED_LFO_SQR:
        v = (p < 0.5f) ? 1.0f : -1.0f;
        break;
    case RED_LFO_SH:
        if (step != g_eng.lfoLastStep) {
            g_eng.lfoLastStep = step;
            g_eng.lfoShVal = ((float)(int32_t)(g_eng.lfoRng.next() % 200u) - 100.0f) * 0.01f;
        }
        v = g_eng.lfoShVal;
        break;
    default:
        break;
    }
    g_eng.lfoVal = v * ((float)g_eng.lfo.depth * 0.01f);
}

static inline float applySwing(float p, int16_t swingPct) {
    if (swingPct <= 0) return p;
    float cell = p * 4.0f;
    int idx = (int)cell;
    float frac = cell - (float)idx;
    float mid = 0.5f + 0.15f * ((float)swingPct * 0.01f);
    float warped = (frac < mid) ? ((frac / mid) * 0.5f)
                                : (0.5f + ((frac - mid) / (1.0f - mid)) * 0.5f);
    return ((float)idx + warped) * 0.25f;
}

static GridSlot mkSlot(uint8_t type, int8_t val = 0, bool rel = true);

static void buildStarterTree(PatternTree &dst, uint8_t trkIdx) {
    static const int8_t kSeedPat[4][4] = {
        {0, -99, 0, 4}, /* Bass / Sub:  0 ~ 0 4 */
        {0,   2, 4, 5}, /* Pluck / Pad: 0 2 4 5 */
        {0,   4, 7, 5}, /* Lead / Syn:  0 4 7 5 */
        {0,   2, 1, 3}  /* Drums / Prc: x - o * */
    };
    bool isDrum = (trkIdx == 3u || trkIdx == 7u);
    GridSlot g[4];
    for (uint32_t i = 0; i < 4u; i++) {
        int8_t v = kSeedPat[trkIdx & 3u][i];
        if (v == -99) g[i] = mkSlot(RED_NODE_REST);
        else          g[i] = mkSlot(RED_NODE_NOTE, v, !isDrum);
    }
    buildCompressedTree(dst, g, 4u, 1.0f);
}

static void evalTrack(uint8_t trkIdx, float prevCyclePhase, float currCyclePhase,
                      uint32_t cycleIdx, bool justStarted,
                      red_note_event_t *out, uint32_t maxOut, uint32_t &outCount,
                      const PatternTree *overrideTree = nullptr,
                      bool ignoreMute = false,
                      bool forceEveryActive = false) {
    SceneData &sc = curScene();
    TrackRuntime &rt = g_eng.tracks[trkIdx];
    const PatternTree &tree = overrideTree ? *overrideTree : sc.trees[trkIdx];

    if ((!ignoreMute && ((sc.muteMask >> trkIdx) & 1u)) || tree.isEmpty()) {
        rt.activeLeaf = RED_NO_NODE;
        return;
    }

    float speed = 1.0f;
    bool  rev   = false;
    int16_t dropProb = 0;
    int16_t swingPct = 0;
    int16_t extraOct = 0;
    bool    condMute = false;

    const Block *eucBlk   = nullptr;
    const Block *scaleBlk = nullptr;
    const Block *juxBlk   = nullptr;
    const Block *plyBlk   = nullptr;
    const Block *chordBlk = nullptr;
    const Block *iterBlk  = nullptr;
    const Block *chunkBlk = nullptr;
    const Block *fillBlk  = nullptr;
    const Block *echoBlk  = nullptr;
    const Block *arpBlk   = nullptr;
    const Block *maskBlk  = nullptr;
    const Block *addBlk   = nullptr;
    const Block *walkBlk  = nullptr;
    const Block *gateBlk  = nullptr;
    bool    evPalin = false;
    bool    evIter  = false;

    for (uint32_t b = 0; b < RED_NUM_BLOCKS; b++) {
        const Block &blk = sc.blocks[trkIdx][b];
        switch ((red_block_type_t)blk.type) {
        case RED_BLK_EUC:
            eucBlk = &blk;
            break;
        case RED_BLK_SCALE:
            scaleBlk = &blk;
            break;
        case RED_BLK_EVERY: {
            int32_t N = blk.p[0] > 0 ? blk.p[0] : 1;
            int32_t ofs = blk.p[3];
            bool active = forceEveryActive || ((((int32_t)cycleIdx + ofs) % N) == (N - 1));
            if (active) {
                switch ((EveryAction)blk.p[1]) {
                case EVERY_REV:   rev = !rev; break;
                case EVERY_FAST2: speed *= 2.0f; break;
                case EVERY_FAST3: speed *= 3.0f; break;
                case EVERY_FAST4: speed *= 4.0f; break;
                case EVERY_SLOW:  speed *= 0.5f; break;
                case EVERY_OCTP:  extraOct += (blk.p[2] >= 75 ? 2 : 1); break;
                case EVERY_OCTM:  extraOct -= (blk.p[2] >= 75 ? 2 : 1); break;
                case EVERY_MUTE:  condMute = true; break;
                case EVERY_PALIN: evPalin = true; break;
                case EVERY_ITER:  evIter  = true; break;
                default: break;
                }
            }
            break;
        }
        case RED_BLK_DEGRADE:
            speed *= kDegradeSpd[blk.p[0] % 11];
            if (blk.p[1]) rev = !rev;
            dropProb = (int16_t)(dropProb + blk.p[2]);
            if (dropProb > 100) dropProb = 100;
            swingPct = blk.p[3];
            break;
        case RED_BLK_JUX:   juxBlk   = &blk; break;
        case RED_BLK_PLY:   plyBlk   = &blk; break;
        case RED_BLK_CHORD: chordBlk = &blk; break;
        case RED_BLK_ITER:  iterBlk  = &blk; break;
        case RED_BLK_CHUNK: chunkBlk = &blk; break;
        case RED_BLK_FILL:  fillBlk  = &blk; break;
        case RED_BLK_ECHO:  echoBlk  = &blk; break;
        case RED_BLK_ARP:   arpBlk   = &blk; break;
        case RED_BLK_MASK:  maskBlk  = &blk; break;
        case RED_BLK_ADD:   addBlk   = &blk; break;
        case RED_BLK_WALK:  walkBlk  = &blk; break;
        case RED_BLK_GATE:  gateBlk  = &blk; break;
        default:
            break;
        }
    }

    int8_t  extraDegAll = 0;
    int32_t velBoost    = 0;
    bool    chunkPly2   = false;
    bool    fillSnare   = false;

    /* CHUNK block (TidalCycles .chunk(n, fn): applies transform to a moving 1/n slice each cycle!) */
    if (chunkBlk) {
        static const uint32_t kChkDiv[6] = {2u, 3u, 4u, 6u, 8u, 16u};
        uint32_t div = kChkDiv[chunkBlk->p[0] % 6];
        uint32_t actSlice = cycleIdx % div;
        if (chunkBlk->p[2] == 1) {
            actSlice = (div - 1u) - (cycleIdx % div);
        } else if (chunkBlk->p[2] == 2 && div > 1u) {
            uint32_t span = (div - 1u) * 2u;
            uint32_t p = cycleIdx % span;
            actSlice = (p < div) ? p : (span - p);
        }
        uint32_t curSlice = (uint32_t)(currCyclePhase * (float)div);
        if (curSlice >= div) curSlice = div - 1u;
        uint32_t ch = (cycleIdx * 97u + curSlice * 31u + trkIdx * 13u) % 100u;
        if (curSlice == actSlice && ch < (uint32_t)chunkBlk->p[3]) {
            switch ((ChunkAction)chunkBlk->p[1]) {
            case CHUNK_REV:   rev = !rev; break;
            case CHUNK_OCTP:  extraOct += 1; break;
            case CHUNK_OCTM:  extraOct -= 1; break;
            case CHUNK_5TH:   extraDegAll += 4; break;
            case CHUNK_FAST2: speed *= 2.0f; break;
            case CHUNK_MUTE:  condMute = true; break;
            case CHUNK_ACC:   velBoost += 28; break;
            case CHUNK_PLY2:  chunkPly2 = true; break;
            default: break;
            }
        }
    }

    /* FILL block (.lastOf(bars, act): triggers drum rolls / breaks on end of phrase!) */
    if (fillBlk) {
        static const uint32_t kFillBars[6] = {2u, 4u, 6u, 8u, 12u, 16u};
        static const float    kFillWin[5]  = {0.125f, 0.25f, 0.5f, 0.75f, 1.0f};
        uint32_t bars = kFillBars[fillBlk->p[0] % 6];
        float    win  = kFillWin[fillBlk->p[1] % 5];
        bool inBar = forceEveryActive || ((cycleIdx % bars) == (bars - 1u));
        bool inWin = (currCyclePhase >= (1.0f - win));
        uint32_t fh = (cycleIdx * 73u + trkIdx * 19u) % 100u;
        if (inBar && inWin && fh < (uint32_t)fillBlk->p[3]) {
            switch ((FillAction)fillBlk->p[2]) {
            case FILL_ROLL2:  speed *= 2.0f; break;
            case FILL_ROLL4:  speed *= 4.0f; break;
            case FILL_SNARE:  speed *= 4.0f; fillSnare = true; break;
            case FILL_OCTP:   extraOct += 1; break;
            case FILL_REV:    rev = !rev; break;
            case FILL_DROP:   condMute = true; break;
            case FILL_RISE: {
                float prog = (currCyclePhase - (1.0f - win)) / (win > 0.01f ? win : 1.0f);
                extraDegAll = (int8_t)(extraDegAll + (int8_t)(prog * 7.0f));
                break;
            }
            case FILL_GLITCH:
                speed *= 3.0f;
                dropProb = (int16_t)(dropProb + 25);
                if (dropProb > 100) dropProb = 100;
                break;
            default: break;
            }
        }
    }

    if (condMute) {
        rt.activeLeaf = RED_NO_NODE;
        return;
    }

    /* ADD block (per-track melodic/harmonic interval sequence .add("<...>")) */
    if (addBlk) {
        static const int8_t kAddSeqs[12][4] = {
            {0,  2,  4,  2},  /* UP3 */
            {0, -2,  2, -1},  /* EPIC */
            {0,  3,  4,  0},  /* MIN */
            {0,  4,  5,  3},  /* POP */
            {0,  7,  0,  7},  /* OCT8 */
            {0,  0,  2,  4},  /* WALK */
            {0,  4,  2,  5},  /* 5THS */
            {0, -1, -2, -3},  /* ANDA */
            {0,  2,  4,  6},  /* ASC7 */
            {0,  5,  3,  4},  /* NEO */
            {0,  0,  0,  7},  /* DRP8 */
            {0,  3,  5,  7},  /* PNT */
        };
        uint32_t sIdx = 0;
        switch (addBlk->p[1] % 5) {
        case 0: sIdx = (uint32_t)(currCyclePhase * 4.0f) & 3u; break;
        case 1: sIdx = ((cycleIdx & 1u) * 2u + (uint32_t)(currCyclePhase * 2.0f)) & 3u; break;
        case 2: sIdx = cycleIdx & 3u; break;
        case 3: sIdx = (cycleIdx >> 1) & 3u; break;
        default: sIdx = (cycleIdx >> 2) & 3u; break;
        }
        uint32_t ah = (cycleIdx * 43u + sIdx * 17u + trkIdx * 5u) % 100u;
        if (ah < (uint32_t)addBlk->p[2]) {
            extraDegAll = (int8_t)(extraDegAll + kAddSeqs[addBlk->p[0] % 12][sIdx] + (int8_t)addBlk->p[3]);
        }
    }

    /* Apply ITER / PALINDROME / SHUFFLE / MIRROR phase transforms */
    int16_t accentPct = 0;
    int16_t humanPct  = 0;
    float   iterShift = 0.0f;
    bool    mirrorMode = false;
    if (evPalin && (cycleIdx & 1u)) rev = !rev;
    if (evIter) iterShift += (float)(cycleIdx & 3u) * 0.25f;
    if (iterBlk) {
        static const uint32_t kISteps[8] = {2u, 3u, 4u, 5u, 6u, 8u, 12u, 16u};
        uint32_t steps = kISteps[iterBlk->p[1] % 8];
        accentPct = iterBlk->p[2];
        humanPct  = iterBlk->p[3];
        switch ((IterMode)iterBlk->p[0]) {
        case ITER_SHIFT:
            iterShift += (float)(cycleIdx % steps) / (float)steps;
            break;
        case ITER_PALIN:
            if (cycleIdx & 1u) rev = !rev;
            break;
        case ITER_SHUF: {
            uint32_t perm = (cycleIdx * 3u + trkIdx + 1u) % steps;
            iterShift += (float)perm / (float)steps;
            break;
        }
        case ITER_MIRR:
            mirrorMode = true;
            break;
        case ITER_BACK: {
            uint32_t inv = (steps - (cycleIdx % steps)) % steps;
            iterShift += (float)inv / (float)steps;
            break;
        }
        default:
            break;
        }
    }

    float totalCycles = tree.cycles();
    float effSpeed = speed / totalCycles;
    float absPrev = ((float)cycleIdx + prevCyclePhase) * effSpeed;
    float absCurr = ((float)cycleIdx + currCyclePhase) * effSpeed;
    if (currCyclePhase < prevCyclePhase) {
        absPrev = ((float)(cycleIdx > 0 ? cycleIdx - 1u : 0u) + prevCyclePhase) * effSpeed;
    }
    float pPrev = absPrev - (float)(uint32_t)absPrev;
    float pCurr = absCurr - (float)(uint32_t)absCurr;

    if (swingPct > 0) {
        pPrev = applySwing(pPrev, swingPct);
        pCurr = applySwing(pCurr, swingPct);
    }
    if (iterShift > 0.0f) {
        pPrev = wrap01(pPrev + iterShift);
        pCurr = wrap01(pCurr + iterShift);
    }
    if (mirrorMode) {
        auto fold = [](float x) -> float {
            return (x < 0.5f) ? (x * 2.0f) : ((1.0f - x) * 2.0f);
        };
        float m0 = fold(pPrev), m1 = fold(pCurr);
        if (pCurr >= 0.5f) { pPrev = m1; pCurr = m0; }
        else               { pPrev = m0; pCurr = m1; }
    }
    if (rev) {
        float rp0 = wrap01(1.0f - pCurr);
        float rp1 = wrap01(1.0f - pPrev);
        pPrev = rp0;
        pCurr = rp1;
    }

    /* MASK block helper (12 musical 16-bit rhythm gates + rotation + invert) */
    auto maskAllows = [&](float phase01) -> bool {
        if (!maskBlk) return true;
        static const uint16_t kMasks[12] = {
            0x1111u, /* 0: 4/4  (0,4,8,12) */
            0x4444u, /* 1: OFFB (2,6,10,14) */
            0x4949u, /* 2: TRES (0,3,6,8,11,14) */
            0x1449u, /* 3: CLAV (Son Clave: 0,3,6,10,12) */
            0x1489u, /* 4: RUMB (Rumba Clave: 0,3,7,10,12) */
            0x49A5u, /* 5: SYNC (Funk syncope) */
            0x9695u, /* 6: BRK1 (Breakbeat) */
            0x5459u, /* 7: BRK2 (2-Step garage) */
            0x00FFu, /* 8: HALF (First half) */
            0xFF00u, /* 9: HAL2 (Second half) */
            0x9249u, /* 10: TRIP (Ternary 3-step) */
            0x0841u, /* 11: SPAR (Minimal) */
        };
        static const uint32_t kMSteps[4] = {4u, 8u, 12u, 16u};
        uint32_t mLen = kMSteps[maskBlk->p[1] % 4];
        uint32_t step = (uint32_t)(phase01 * (float)mLen) % mLen;
        uint32_t rstep = (step + (uint32_t)maskBlk->p[2]) % mLen;
        uint32_t bit = (rstep * 16u) / mLen;
        bool hit = ((kMasks[maskBlk->p[0] % 12] >> bit) & 1u) != 0u;
        if (maskBlk->p[3]) hit = !hit;
        return hit;
    };

    /* WALK block (Turing Machine bounded random walk with lockable loop) */
    if (walkBlk) {
        static const uint32_t kWLen[5] = {4u, 6u, 8u, 12u, 16u};
        uint32_t wLen = kWLen[walkBlk->p[2] % 5];
        int32_t  span = walkBlk->p[1] > 0 ? walkBlk->p[1] : 1;
        uint8_t  seedTag = (uint8_t)(walkBlk->p[3] + 1);
        if (rt.walkSeedInit != seedTag) {
            rt.walkSeedInit = seedTag;
            Rng wr(0x57414C4Bu ^ ((uint32_t)walkBlk->p[3] * 2654435761u) ^ ((uint32_t)trkIdx << 8));
            int32_t cur = 0;
            for (uint32_t wi = 0; wi < 16u; wi++) {
                int32_t d = (int32_t)(wr.next() % 5u) - 2;
                cur += d;
                if (cur > span) cur = span;
                if (cur < -span) cur = -span;
                rt.walkBuf[wi] = (int8_t)cur;
            }
        }
        uint32_t wStep = (uint32_t)(pCurr * (float)wLen) % wLen;
        if (wStep != rt.walkLastStep) {
            rt.walkLastStep = (uint8_t)wStep;
            if (walkBlk->p[0] > 0 && rt.rng.chance(walkBlk->p[0])) {
                static const int8_t kStepD[4] = {-2, -1, 1, 2};
                int32_t nv = (int32_t)rt.walkBuf[wStep] + kStepD[rt.rng.next() & 3u];
                if (nv > span) nv = span - 1;
                if (nv < -span) nv = -span + 1;
                rt.walkBuf[wStep] = (int8_t)nv;
            }
        }
        int32_t wo = rt.walkBuf[wStep];
        if (wo > span) wo = span;
        if (wo < -span) wo = -span;
        extraDegAll = (int8_t)(extraDegAll + wo);
    }

    EvalEvent rawEv[8];
    uint32_t  nEv = 0;
    int8_t    arpExtraDeg = 0;
    int8_t    arpExtraSemi = 0;

    if (arpBlk != nullptr) {
        /* Live ARP block: arpeggiates the note (or CHORD voicing!) under the playhead at RATE */
        static const uint32_t kArpRates[7] = {4u, 6u, 8u, 12u, 16u, 24u, 32u};
        uint32_t steps = kArpRates[arpBlk->p[1] % 7];
        uint32_t curStep = (uint32_t)(pCurr * (float)steps);
        if (curStep >= steps) curStep = steps - 1u;
        bool stepped = (!rt.arpInitialized) || (curStep != rt.arpLastStep);
        rt.arpInitialized = true;
        rt.arpLastStep = (uint8_t)curStep;

        uint8_t leaf = RED_NO_NODE;
        tree.evaluate(pCurr, pCurr, false, rawEv, 0, &leaf);
        rt.activeLeaf = leaf;
        bool eucOk = (!eucBlk) || euclidHit(curStep, eucBlk->p[0], eucBlk->p[1], eucBlk->p[2]);
        if (stepped && eucOk && maskAllows(pCurr) && leaf != RED_NO_NODE && tree.node(leaf).type == RED_NODE_NOTE) {
            /* Build chord pool: from CHORD block if present, else melodic triad + octave */
            int8_t pool[5] = {0, 2, 4, 7, 0};
            uint32_t pLen = 4u;
            if (chordBlk && !rt.isDrum) {
                static const int8_t kCD[CHORD_COUNT][4] = {
                    {4, 0, 0, 0}, {2, 4, 0, 0}, {2, 4, 6, 0}, {2, 4, 8, 0},
                    {2, 4, 6, 10}, {1, 4, 0, 0}, {3, 4, 0, 0}, {4, 7, 0, 0}, {-3, 2, 6, 0}
                };
                static const uint8_t kCC[CHORD_COUNT] = {1, 2, 3, 3, 4, 2, 2, 2, 3};
                uint8_t cv = (uint8_t)(chordBlk->p[0] % CHORD_COUNT);
                pLen = (uint32_t)kCC[cv] + 1u;
                for (uint32_t ci = 0; ci < kCC[cv]; ci++) pool[ci + 1u] = kCD[cv][ci];
            }
            uint32_t octs = (uint32_t)(arpBlk->p[2] > 0 ? arpBlk->p[2] : 1);
            uint32_t total = pLen * octs;
            uint32_t idx = curStep % total;
            switch ((ArpBlkMode)arpBlk->p[0]) {
            case ARPBLK_UP:   idx = curStep % total; break;
            case ARPBLK_DOWN: idx = (total - 1u) - (curStep % total); break;
            case ARPBLK_UPDN: {
                uint32_t span = (total > 1u) ? ((total - 1u) * 2u) : 1u;
                uint32_t k = curStep % span;
                idx = (k < total) ? k : (span - k);
                break;
            }
            case ARPBLK_CONV: idx = (curStep & 1u) ? (total - 1u - ((curStep >> 1) % total)) : ((curStep >> 1) % total); break;
            case ARPBLK_DIV:  idx = (total / 2u + ((curStep & 1u) ? (curStep / 2u) : (total - (curStep / 2u) % total))) % total; break;
            case ARPBLK_RND:  idx = rt.rng.next() % total; break;
            case ARPBLK_OCT:  idx = (curStep % octs) * pLen; break;
            default: break;
            }
            arpExtraDeg  = pool[idx % pLen];
            arpExtraSemi = (int8_t)((idx / pLen) * 12u);

            const red_node_t &nd = tree.node(leaf);
            rawEv[0].value      = nd.value;
            rawEv[0].velocity   = nd.velocity;
            rawEv[0].flags      = nd.flags;
            rawEv[0].nodeIdx    = leaf;
            rawEv[0].gateCycles = (1.0f / (float)steps) * ((float)arpBlk->p[3] * 0.01f);
            nEv = 1;
        }
    } else if (eucBlk != nullptr) {
        rt.arpInitialized = false;
        int32_t pulses = eucBlk->p[0];
        int32_t steps  = eucBlk->p[1] > 0 ? eucBlk->p[1] : 1;
        int32_t rot    = eucBlk->p[2];
        int32_t prob   = eucBlk->p[3];

        uint32_t curStep = (uint32_t)(pCurr * (float)steps);
        if (curStep >= (uint32_t)steps) curStep = (uint32_t)(steps - 1);

        bool stepped = (!rt.eucInitialized) || (curStep != rt.lastEucStep);
        rt.eucInitialized = true;
        rt.lastEucStep = (uint8_t)curStep;

        uint8_t leaf = RED_NO_NODE;
        tree.evaluate(pCurr, pCurr, false, rawEv, 0, &leaf);
        rt.activeLeaf = leaf;

        if (stepped && euclidHit(curStep, pulses, steps, rot) && maskAllows(pCurr) && rt.rng.chance(prob)) {
            if (leaf != RED_NO_NODE && tree.node(leaf).type == RED_NODE_NOTE) {
                const red_node_t &nd = tree.node(leaf);
                rawEv[0].value      = nd.value;
                rawEv[0].velocity   = nd.velocity;
                rawEv[0].flags      = nd.flags;
                rawEv[0].nodeIdx    = leaf;
                rawEv[0].gateCycles = (1.0f / (float)steps) * 0.85f;
                nEv = 1;
            }
        }
    } else {
        rt.eucInitialized = false;
        rt.arpInitialized = false;
        nEv = tree.evaluate(pPrev, pCurr, justStarted, rawEv, 8, &rt.activeLeaf);
    }

    uint8_t useScale = scaleBlk ? (uint8_t)scaleBlk->p[0] : g_eng.globalScale;
    uint8_t useRoot  = scaleBlk ? (uint8_t)scaleBlk->p[1] : g_eng.globalRoot;
    int16_t transp   = (int16_t)((scaleBlk ? scaleBlk->p[2] : 0) + (int16_t)rt.transpose);
    int16_t octShift = (int16_t)((scaleBlk ? scaleBlk->p[3] : 0) + extraOct);
    int8_t  progDeg  = kProgs[g_eng.progId % RED_PROG_COUNT][cycleIdx & 3u];

    auto resolvePitch = [&](const EvalEvent &re, int8_t extraDeg, int8_t extraSemi) -> int8_t {
        int8_t pitch = re.value;
        if (rt.isDrum) {
            int d = ((int)pitch + (int)extraDeg) % 4;
            if (d < 0) d += 4;
            return (int8_t)d;
        }
        if (re.flags & RED_NODE_FLAG_REL) {
            int8_t deg = (int8_t)(pitch + progDeg + extraDeg);
            int m = (int)red_scale_degree_to_midi(deg, useRoot, useScale,
                                                  (int8_t)(kTrackOct[trkIdx] + octShift)) +
                    (int)transp + (int)extraSemi;
            if (m < 0) m = 0;
            if (m > 127) m = 127;
            return (int8_t)m;
        }
        int m = (int)pitch + (int)transp + (int)octShift * 12 + (int)extraSemi;
        if (extraDeg != 0) {
            int8_t d0 = red_midi_to_scale_degree((int8_t)(m < 0 ? 0 : m > 127 ? 127 : m),
                                                 useRoot, useScale, kTrackOct[trkIdx]);
            m = (int)red_scale_degree_to_midi((int8_t)(d0 + extraDeg), useRoot, useScale, kTrackOct[trkIdx]);
        } else if (scaleBlk) {
            int8_t d0 = red_midi_to_scale_degree((int8_t)(m < 0 ? 0 : m > 127 ? 127 : m),
                                                 useRoot, useScale, kTrackOct[trkIdx]);
            m = (int)red_scale_degree_to_midi(d0, useRoot, useScale, kTrackOct[trkIdx]);
        }
        if (m < 0) m = 0;
        if (m > 127) m = 127;
        return (int8_t)m;
    };

    auto pushNote = [&](int8_t pitch, uint8_t vel, uint8_t nodeIdx, float gate) {
        if (outCount >= maxOut) return;
        /* Apply GATE & DYN block shaping to every emitted note */
        if (gateBlk) {
            static const float kGateMul[9] = {0.15f, 0.25f, 0.4f, 0.6f, 1.0f, 1.3f, 1.6f, 2.0f, 3.0f};
            gate *= kGateMul[gateBlk->p[0] % 9];
            if (gateBlk->p[1] != GDYN_FLAT && gateBlk->p[2] > 0) {
                float shape = 1.0f;
                switch ((GateDynMode)gateBlk->p[1]) {
                case GDYN_CRES: shape = currCyclePhase; break;
                case GDYN_DECR: shape = 1.0f - currCyclePhase; break;
                case GDYN_DOWN: shape = ((uint32_t)(currCyclePhase * 8.0f) % 4u == 0u) ? 1.0f : 0.35f; break;
                case GDYN_OFFB: shape = (((uint32_t)(currCyclePhase * 8.0f) & 1u) != 0u) ? 1.0f : 0.35f; break;
                case GDYN_RND:  shape = (float)(rt.rng.next() % 100u) * 0.01f; break;
                default: break;
                }
                float amt = (float)gateBlk->p[2] * 0.01f;
                float minv = (float)gateBlk->p[3] * 0.01f;
                float scale = (1.0f - amt) + amt * (minv + (1.0f - minv) * shape);
                int32_t nv = (int32_t)((float)vel * scale);
                if (nv < 14) nv = 14;
                if (nv > 127) nv = 127;
                vel = (uint8_t)nv;
            }
        }
        red_note_event_t &ev = out[outCount++];
        ev.track       = trkIdx;
        ev.pitch       = pitch;
        ev.velocity    = vel;
        ev.node_idx    = nodeIdx;
        ev.gate_cycles = gate;
    };

    for (uint32_t i = 0; i < nEv && outCount < maxOut; i++) {
        if (!arpBlk && !eucBlk && !maskAllows(pCurr)) continue;
        if (dropProb > 0 && rt.rng.chance(dropProb)) continue;

        int8_t fDeg = extraDegAll + arpExtraDeg;
        if (fillSnare) {
            if (rt.isDrum) fDeg = (int8_t)(((uint32_t)(currCyclePhase * 16.0f) & 1u) ? 1 : 3);
            else           fDeg = (int8_t)(fDeg + ((uint32_t)(currCyclePhase * 16.0f) & 3u) * 2);
        }
        int8_t pitch = resolvePitch(rawEv[i], fDeg, arpExtraSemi);
        int32_t v = (int32_t)rawEv[i].velocity + velBoost;
        if (swingPct > 0 || humanPct > 0) {
            int32_t hp = (swingPct > humanPct) ? swingPct : humanPct;
            int32_t jitter = (int32_t)(rt.rng.next() % 25u) - 12;
            v += (jitter * hp) / 100;
        }
        if (accentPct > 0) {
            bool downbeat = (pCurr < 0.08f || (pCurr >= 0.48f && pCurr < 0.56f));
            v += downbeat ? (accentPct / 4) : -(accentPct / 5);
        }
        if (v < 20) v = 20;
        if (v > 127) v = 127;
        uint8_t vel = (uint8_t)v;
        float gate = rawEv[i].gateCycles / speed;
        if (plyBlk || chunkPly2) gate *= 0.45f;

        pushNote(pitch, vel, rawEv[i].nodeIdx, gate);

        /* CHORD block (instant voicing when STRM == 0 and no ARP block consuming it!) */
        if (chordBlk && !arpBlk && !rt.isDrum && chordBlk->p[2] == 0) {
            static const int8_t kChdDeg[CHORD_COUNT][4] = {
                {4, 0, 0, 0},  /* 5TH */
                {2, 4, 0, 0},  /* TRI */
                {2, 4, 6, 0},  /* 7TH */
                {2, 4, 8, 0},  /* 9TH */
                {2, 4, 6, 10}, /* 11TH */
                {1, 4, 0, 0},  /* SUS2 */
                {3, 4, 0, 0},  /* SUS4 */
                {4, 7, 0, 0},  /* OCT2 */
                {-3, 2, 6, 0}, /* DROP */
            };
            static const uint8_t kChdCnt[CHORD_COUNT] = {1, 2, 3, 3, 4, 2, 2, 2, 3};
            uint8_t cv = (uint8_t)(chordBlk->p[0] % CHORD_COUNT);
            uint8_t inv = (uint8_t)(chordBlk->p[1] % 4);
            uint8_t cvel = (uint8_t)((vel * (uint32_t)chordBlk->p[3]) / 100u);
            if (cvel < 20u) cvel = 20u;
            for (uint8_t ci = 0; ci < kChdCnt[cv]; ci++) {
                int8_t extraSemi = (ci < inv) ? 12 : 0;
                int8_t cp = resolvePitch(rawEv[i], (int8_t)(kChdDeg[cv][ci] + fDeg), extraSemi);
                pushNote(cp, cvel, rawEv[i].nodeIdx, gate);
            }
        }

        /* JUX block (zero-offset parallel pitch-shifted voice) */
        if (juxBlk && juxBlk->p[2] == 0 && juxBlk->p[0] < JUX_REV) {
            if (rt.rng.chance(juxBlk->p[3])) {
                int8_t jd = 0, js = 0;
                if (juxBlk->p[0] == JUX_OCTP) js = 12;
                else if (juxBlk->p[0] == JUX_OCTM) js = -12;
                else if (juxBlk->p[0] == JUX_5TH)  jd = 4;
                else if (juxBlk->p[0] == JUX_3RD)  jd = 2;
                else if (juxBlk->p[0] == JUX_7TH)  jd = 6;
                else if (juxBlk->p[0] == JUX_2OCT) js = 24;
                uint8_t jv = (uint8_t)((vel * (uint32_t)juxBlk->p[1]) / 100u);
                if (jv < 18u) jv = 18u;
                pushNote(resolvePitch(rawEv[i], (int8_t)(jd + fDeg), (int8_t)(js + arpExtraSemi)), jv, rawEv[i].nodeIdx, gate);
            }
        }
    }

    /* CHORD strummed extra voices (STRM > 0, skipped if ARP block consumes chord) */
    if (chordBlk && !arpBlk && !rt.isDrum && chordBlk->p[2] > 0 && outCount < maxOut) {
        static const float kStrumStep[7] = {
            0.0f, 0.015625f, 0.03125f, 0.041667f, 0.0625f, 0.083333f, 0.125f
        };
        static const int8_t kChdDeg[CHORD_COUNT][4] = {
            {4, 0, 0, 0}, {2, 4, 0, 0}, {2, 4, 6, 0}, {2, 4, 8, 0},
            {2, 4, 6, 10}, {1, 4, 0, 0}, {3, 4, 0, 0}, {4, 7, 0, 0}, {-3, 2, 6, 0}
        };
        static const uint8_t kChdCnt[CHORD_COUNT] = {1, 2, 3, 3, 4, 2, 2, 2, 3};
        uint8_t cv = (uint8_t)(chordBlk->p[0] % CHORD_COUNT);
        uint8_t inv = (uint8_t)(chordBlk->p[1] % 4);
        float st = kStrumStep[chordBlk->p[2] % 7];
        for (uint8_t ci = 0; ci < kChdCnt[cv] && outCount < maxOut; ci++) {
            float ofs = st * (float)(ci + 1u);
            EvalEvent sev[2];
            uint32_t sn = tree.evaluate(wrap01(pPrev - ofs), wrap01(pCurr - ofs), false, sev, 2, nullptr);
            for (uint32_t i = 0; i < sn && outCount < maxOut; i++) {
                uint8_t cvel = (uint8_t)((sev[i].velocity * (uint32_t)chordBlk->p[3]) / 100u);
                if (cvel < 20u) cvel = 20u;
                int8_t extraSemi = (ci < inv) ? 12 : 0;
                pushNote(resolvePitch(sev[i], kChdDeg[cv][ci], extraSemi), cvel, sev[i].nodeIdx,
                         sev[i].gateCycles / speed);
            }
        }
    }

    /* PLY / STUT ratchet repeats (2x..16x sample-accurate sub-beat echoes!) */
    if ((plyBlk || chunkPly2) && outCount < maxOut) {
        static const uint8_t kPlyN[8] = {2u, 3u, 4u, 5u, 6u, 8u, 12u, 16u};
        uint8_t N = plyBlk ? kPlyN[plyBlk->p[0] % 8] : 2u;
        int32_t dec = plyBlk ? plyBlk->p[1] : 15;
        int8_t  ramp = plyBlk ? (int8_t)plyBlk->p[2] : 0;
        uint32_t prob = plyBlk ? (uint32_t)plyBlk->p[3] : 100u;
        float sub = 0.25f / (float)N;
        for (uint8_t r = 1u; r < N && outCount < maxOut; r++) {
            float ofs = sub * (float)r;
            EvalEvent pev[2];
            uint32_t pn = tree.evaluate(wrap01(pPrev - ofs), wrap01(pCurr - ofs), false, pev, 2, nullptr);
            for (uint32_t i = 0; i < pn && outCount < maxOut; i++) {
                uint32_t h = (cycleIdx * 131u + (uint32_t)pev[i].nodeIdx * 17u + trkIdx * 7u) % 100u;
                if (h >= prob) continue;
                int32_t scale = 100 - (dec * (int32_t)r) / (int32_t)(N > 1u ? (N - 1u) : 1u);
                if (scale < 15) scale = 15;
                uint8_t pv = (uint8_t)((pev[i].velocity * (uint32_t)scale) / 100u);
                if (pv < 16u) pv = 16u;
                int8_t rdeg = (int8_t)(ramp * (int8_t)r + extraDegAll);
                pushNote(resolvePitch(pev[i], rdeg, 0), pv, pev[i].nodeIdx, sub * 0.75f);
            }
        }
    }

    /* ECHO block (rhythmic note/MIDI echo with feedback decay & per-bounce pitch shift!) */
    if (echoBlk && outCount < maxOut) {
        static const float kEchoDiv[8] = {
            0.03125f, 0.0625f, 0.083333f, 0.125f, 0.1875f, 0.25f, 0.333333f, 0.5f
        };
        uint8_t reps = (uint8_t)(echoBlk->p[0] > 0 ? echoBlk->p[0] : 1);
        float   div  = kEchoDiv[echoBlk->p[1] % 8];
        float   fb   = (float)echoBlk->p[2] * 0.01f;
        int8_t  trns = (int8_t)echoBlk->p[3];
        float   gain = 1.0f;
        for (uint8_t r = 1u; r <= reps && outCount < maxOut; r++) {
            gain *= fb;
            if (gain < 0.10f) break;
            float ofs = div * (float)r;
            EvalEvent eev[2];
            uint32_t en = tree.evaluate(wrap01(pPrev - ofs), wrap01(pCurr - ofs), false, eev, 2, nullptr);
            for (uint32_t i = 0; i < en && outCount < maxOut; i++) {
                uint8_t evv = (uint8_t)((float)eev[i].velocity * gain);
                if (evv < 14u) evv = 14u;
                int8_t edeg = (int8_t)(trns * (int8_t)r + extraDegAll);
                pushNote(resolvePitch(eev[i], edeg, 0), evv, eev[i].nodeIdx, (eev[i].gateCycles / speed) * 0.85f);
            }
        }
    }

    /* JUX / OFF parallel ghost pass (REV, FST2/3, SLOW, or 8 Canon delays OFF > 0) */
    if (juxBlk && (juxBlk->p[2] > 0 || juxBlk->p[0] >= JUX_REV) && outCount < maxOut) {
        static const float kOffAmt[9] = {
            0.0f, 0.03125f, 0.0625f, 0.083333f, 0.125f, 0.1875f, 0.25f, 0.333333f, 0.5f
        };
        float jp0 = wrap01(pPrev - kOffAmt[juxBlk->p[2] % 9]);
        float jp1 = wrap01(pCurr - kOffAmt[juxBlk->p[2] % 9]);
        if (juxBlk->p[0] == JUX_REV) {
            float t0 = wrap01(1.0f - jp1), t1 = wrap01(1.0f - jp0);
            jp0 = t0; jp1 = t1;
        } else if (juxBlk->p[0] == JUX_FAST2) {
            jp0 = wrap01(jp0 * 2.0f); jp1 = wrap01(jp1 * 2.0f);
        } else if (juxBlk->p[0] == JUX_FAST3) {
            jp0 = wrap01(jp0 * 3.0f); jp1 = wrap01(jp1 * 3.0f);
        } else if (juxBlk->p[0] == JUX_SLOW) {
            float half = (cycleIdx & 1u) ? 0.5f : 0.0f;
            jp0 = half + jp0 * 0.5f; jp1 = half + jp1 * 0.5f;
        }
        EvalEvent jev[4];
        uint32_t jn = tree.evaluate(jp0, jp1, false, jev, 4, nullptr);
        int8_t jd = 0, js = 0;
        if (juxBlk->p[0] == JUX_OCTP) js = 12;
        else if (juxBlk->p[0] == JUX_OCTM) js = -12;
        else if (juxBlk->p[0] == JUX_5TH)  jd = 4;
        else if (juxBlk->p[0] == JUX_3RD)  jd = 2;
        else if (juxBlk->p[0] == JUX_7TH)  jd = 6;
        else if (juxBlk->p[0] == JUX_2OCT) js = 24;
        for (uint32_t i = 0; i < jn && outCount < maxOut; i++) {
            if (!rt.rng.chance(juxBlk->p[3])) continue;
            uint8_t jv = (uint8_t)((jev[i].velocity * (uint32_t)juxBlk->p[1]) / 100u);
            if (jv < 18u) jv = 18u;
            pushNote(resolvePitch(jev[i], jd, js), jv, jev[i].nodeIdx, jev[i].gateCycles / speed);
        }
    }
}

static GridSlot mkSlot(uint8_t type, int8_t val, bool rel) {
    return GridSlot{type, val, 100, rel ? (uint8_t)RED_NODE_FLAG_REL : (uint8_t)0};
}

static void draftRebuildPreview() {
    DraftEditor &d = g_eng.draft;
    uint32_t gsz = kGridSizes[d.gridIdx % 4u];
    float cyc = kCycleLens[d.cyclesIdx % 6u];
    if (d.mode == 1) {
        buildCompressedTree(d.previewTree, d.stepGrid, gsz, cyc);
    } else if (d.mode == 2) {
        quantizeToGrid(d.rawEvents, d.rawCount, gsz, cyc,
                       d.relativeMode != 0,
                       g_eng.globalRoot, g_eng.globalScale, kTrackOct[d.track],
                       d.legatoPct, d.quantGrid);
        buildCompressedTree(d.previewTree, d.quantGrid, gsz, cyc);
    }
}

static void arpRebuildPreview() {
    ArpGen &a = g_eng.arp;
    GridSlot grid[16];
    const uint32_t gsz = (a.density > 8u) ? 16u : 8u;
    for (uint32_t i = 0; i < gsz; i++) grid[i] = mkSlot(RED_NODE_REST);

    bool isDrum = (a.track == 3u || a.track == 7u);
    Rng rng(0xA511E9B3u ^ ((uint32_t)a.seed * 2654435761u) ^ ((uint32_t)a.style << 8) ^ a.track);
    static const int8_t chord[4] = {0, 2, 4, 6};
    int span = (int)a.range * 7;
    if (span < 7) span = 7;

    for (uint32_t i = 0; i < gsz; i++) {
        bool hit = euclidHit(i, (int32_t)a.density, (int32_t)gsz, (int32_t)(a.seed % 8u));
        if (!hit && a.style != RED_ARP_UP && a.style != RED_ARP_DOWN && a.style != RED_ARP_UPDN) {
            continue;
        }
        int8_t octShift = (int8_t)(((i / 4u) % (uint32_t)a.range) * 7u);
        int8_t deg = 0;
        switch ((red_arp_style_t)a.style) {
        case RED_ARP_UP:
            if (i < (uint32_t)a.density || hit) {
                deg = (int8_t)(chord[i % 4u] + octShift + (int8_t)(a.seed % 3u));
                grid[i] = mkSlot(RED_NODE_NOTE, isDrum ? (int8_t)(i % 4u) : deg, !isDrum);
            }
            break;
        case RED_ARP_DOWN:
            if (hit) {
                uint32_t ri = (gsz - 1u - i);
                int8_t roct = (int8_t)(((ri / 4u) % (uint32_t)a.range) * 7u);
                deg = (int8_t)(chord[ri % 4u] + roct);
                grid[i] = mkSlot(RED_NODE_NOTE, isDrum ? (int8_t)(ri % 4u) : deg, !isDrum);
            }
            break;
        case RED_ARP_UPDN:
            if (hit) {
                uint32_t half = gsz / 2u;
                uint32_t idx = (i < half) ? i : (gsz - 1u - i);
                int8_t uoct = (a.range >= 3 && (i % 3u == 2u)) ? 14 : (a.range >= 2 && (i & 1u)) ? 7 : 0;
                deg = (int8_t)(chord[idx % 4u] + uoct);
                grid[i] = mkSlot(RED_NODE_NOTE, isDrum ? (int8_t)(idx % 4u) : deg, !isDrum);
            }
            break;
        case RED_ARP_RND:
            deg = isDrum ? (int8_t)(rng.next() % 4u) : (int8_t)(rng.next() % (uint32_t)span);
            grid[i] = mkSlot(RED_NODE_NOTE, deg, !isDrum);
            break;
        case RED_ARP_BASS: {
            static const int8_t bpat[4] = {0, 0, 4, 2};
            deg = (i == 0) ? 0 : bpat[(i + a.seed) % 4u];
            if (a.range >= 2 && (i % 8u == 6u)) deg = (a.range >= 3 && i >= 8u) ? 14 : 7;
            grid[i] = mkSlot(RED_NODE_NOTE, isDrum ? 0 : deg, !isDrum);
            if (i + 1u < gsz && !euclidHit(i + 1u, (int32_t)a.density, (int32_t)gsz, 0)) {
                grid[i + 1u] = mkSlot(RED_NODE_HOLD);
            }
            break;
        }
        case RED_ARP_CHRD:
            deg = (int8_t)(chord[(i + a.seed) % 4u] + octShift);
            grid[i] = mkSlot(RED_NODE_NOTE, isDrum ? (int8_t)(i % 4u) : deg, !isDrum);
            break;
        case RED_ARP_BRK:
            /* Breakbeat / rhythmic syncopated pattern */
            if (isDrum) {
                static const int8_t dbrk[8] = {0, 2, 1, 2, 0, 3, 1, 2};
                grid[i] = mkSlot(RED_NODE_NOTE, dbrk[(i + a.seed) % 8u], false);
            } else {
                deg = (int8_t)(chord[(i * 3u + a.seed) % 4u] + octShift);
                grid[i] = mkSlot(RED_NODE_NOTE, deg, true);
            }
            break;
        case RED_ARP_EUCL:
            deg = isDrum ? (int8_t)((i % 4u == 0u) ? 0 : (i % 4u == 2u) ? 1 : 2)
                         : (int8_t)(chord[(i + a.seed) % 4u] + octShift);
            grid[i] = mkSlot(RED_NODE_NOTE, deg, !isDrum);
            break;
        default:
            break;
        }
    }
    buildCompressedTree(a.previewTree, grid, gsz, 1.0f);
}

static void copyScene(SceneData &dst, const SceneData &src) {
    dst.muteMask = src.muteMask;
    for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
        dst.trees[t].copyFrom(src.trees[t]);
        dst.cyclesIdx[t] = src.cyclesIdx[t];
        for (uint32_t b = 0; b < RED_NUM_BLOCKS; b++) {
            dst.blocks[t][b] = src.blocks[t][b];
        }
    }
}

static void loadBlankProject() {
    for (uint32_t s = 0; s < RED_NUM_SCENES; s++) {
        SceneData &sc = g_eng.scenes[s];
        sc.muteMask = 0x00u; /* all tracks unmuted, ready to play */
        for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
            sc.trees[t].clear();
            sc.trees[t].setCycles(1.0f);
            sc.cyclesIdx[t] = 2; /* 1.0 cycle */
            for (uint32_t b = 0; b < RED_NUM_BLOCKS; b++) {
                blockInit(sc.blocks[t][b], RED_BLK_NONE);
            }
        }
    }
    g_eng.activeScene  = 0; /* Scene A */
    g_eng.pendingScene = -1;
}

/* Pure ASCII helper */
static char *cpyS(char *p, char *end, const char *s) {
    while (*s && p < end) *p++ = *s++;
    *p = '\0';
    return p;
}
static char *cpyI(char *p, char *end, int32_t v) {
    char tmp[12]; int n = 0;
    if (v < 0) { if (p < end) *p++ = '-'; v = -v; }
    if (v == 0) { if (p < end) *p++ = '0'; *p = '\0'; return p; }
    while (v > 0 && n < 11) { tmp[n++] = (char)('0' + (v % 10)); v /= 10; }
    while (n > 0 && p < end) *p++ = tmp[--n];
    *p = '\0';
    return p;
}

} // namespace red

/* ==================== C Bridge ==================== */
using red::g_eng;
extern "C" {

void red_engine_init(void) {
    g_eng.bpm          = 120.0f;
    g_eng.phase        = 0.0f;
    g_eng.cycle        = 0u;
    g_eng.playing      = false;
    g_eng.justStarted  = false;
    g_eng.globalRoot   = 0; /* C */
    g_eng.globalScale  = RED_SCALE_MIN;
    g_eng.progId       = RED_PROG_OFF; /* Clean blank boot: no pre-applied progression */
    g_eng.activePack   = 0;            /* 0 = INIT (blank canvas) */
    g_eng.lang         = 0; /* EN (default) */

    g_eng.songEnabled  = false;
    g_eng.songBarsIdx  = 1; /* 2 cycles per song step */
    static const uint8_t kDefChain[RED_SONG_LEN] = {
        0, 1, 1, 2, 3, 3, 4, 5, 6, 6, 3, 2, 1, 7, 8, 8
    }; /* A B B C D D E F G G D C B H - - */
    for (uint32_t i = 0; i < RED_SONG_LEN; i++) g_eng.songChain[i] = kDefChain[i];
    g_eng.songPos      = 0;
    g_eng.songBarCount = 0;

    for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
        red::TrackRuntime &rt = g_eng.tracks[t];
        rt.pendingTree.clear();
        rt.hasPending       = false;
        rt.pendingCyclesIdx = 2; /* 1.0 cycle */
        rt.transpose        = 0;
        rt.voice            = (t == 5u) ? 7u : (t == 6u) ? 4u : (t == 7u) ? 6u : 0u;
        rt.tone             = 60;
        rt.decay            = (t == 5u || t == 6u) ? 80u : 55u;
        rt.level            = (t >= 4u) ? 72u : 85u;
        rt.mathMod          = 40u;
        rt.mathFold         = 35u;
        rt.mathPenv         = 0;
        rt.mathNoise        = 15u;
        rt.activeLeaf       = RED_NO_NODE;
        rt.lastEucStep      = 0;
        rt.eucInitialized   = false;
        rt.arpLastStep      = 0;
        rt.arpInitialized   = false;
        for (uint32_t wi = 0; wi < 16u; wi++) rt.walkBuf[wi] = 0;
        rt.walkLastStep     = 0xFFu;
        rt.walkSeedInit     = 0u;
        rt.isDrum           = (t == 3u || t == 7u);
        rt.rng              = red::Rng(0x52454431u + t * 7919u);
    }

    /* Clean blank boot FX & LFO (dry, neutral) */
    g_eng.fx.dly_mix     = 0;
    g_eng.fx.dly_div     = 3; /* 3/16 dotted */
    g_eng.fx.dj_filter   = 0;
    g_eng.fx.crush_drive = 0;
    g_eng.fx.send_mask   = (1u << 1) | (1u << 2) | (1u << 5) | (1u << 6);
    g_eng.fx.rev_mix     = 0;
    g_eng.fx.rev_size    = 55;
    g_eng.fx.chorus      = 0;
    g_eng.fx.punch       = 15;

    g_eng.lfo.rate_idx   = 2; /* 1/2c */
    g_eng.lfo.wave       = RED_LFO_SIN;
    g_eng.lfo.depth      = 0;
    g_eng.lfo.target     = RED_LFO_TGT_FILT;
    g_eng.lfoVal         = 0.0f;
    g_eng.lfoLastStep    = 0xFFFFFFFFu;
    g_eng.lfoShVal       = 0.0f;
    g_eng.lfoRng         = red::Rng(0x1F0C0DE1u);

    g_eng.draft.mode     = 0;
    g_eng.arp.track      = 0;
    g_eng.arp.style      = RED_ARP_UP;
    g_eng.arp.density    = 5;
    g_eng.arp.range      = 1;
    g_eng.arp.seed       = 0;

    g_eng.testActive      = false;
    g_eng.testTrack       = 0;
    g_eng.testMaxCycles   = 1;
    g_eng.testUseSeed     = false;
    g_eng.testUseArp      = false;
    g_eng.testJustStarted = false;
    g_eng.testPhase       = 0.0f;
    g_eng.testCycle       = 0;
    g_eng.testSeedTree.clear();

    red::loadBlankProject();
    red::arpRebuildPreview();
}

void  red_engine_set_bpm(float bpm) { g_eng.bpm = (bpm < 40.0f) ? 40.0f : (bpm > 240.0f) ? 240.0f : bpm; }
float red_engine_get_bpm(void)      { return g_eng.bpm; }

void red_engine_set_playing(int playing) {
    bool p = (playing != 0);
    if (p && !g_eng.playing) {
        g_eng.phase        = 0.0f;
        g_eng.justStarted  = true;
        g_eng.songBarCount = 0;
        if (g_eng.songEnabled) {
            g_eng.songPos = 0;
            uint8_t s0 = g_eng.songChain[0];
            if (s0 < RED_NUM_SCENES) g_eng.activeScene = s0;
        }
        for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
            g_eng.tracks[t].eucInitialized = false;
            g_eng.tracks[t].arpInitialized = false;
        }
    }
    g_eng.playing = p;
    g_eng.testActive = false;
}
int      red_engine_is_playing(void) { return g_eng.playing ? 1 : 0; }
float    red_engine_get_phase(void)  { return g_eng.testActive && !g_eng.playing ? g_eng.testPhase : g_eng.phase; }
uint32_t red_engine_get_cycle(void)  { return g_eng.cycle; }

void red_engine_trigger_test(uint8_t trk, int use_arp_preview) {
    if (trk >= RED_NUM_TRACKS) return;
    g_eng.testTrack = trk;
    g_eng.testUseArp = (use_arp_preview != 0);
    g_eng.testUseSeed = false;
    bool hasEvery = false;
    if (!g_eng.testUseArp) {
        const red::SceneData &sc = red::curScene();
        if (sc.trees[trk].isEmpty()) {
            red::buildStarterTree(g_eng.testSeedTree, trk);
            g_eng.testUseSeed = true;
        }
        for (uint32_t b = 0; b < RED_NUM_BLOCKS; b++) {
            if (sc.blocks[trk][b].type == RED_BLK_EVERY || sc.blocks[trk][b].type == RED_BLK_FILL) hasEvery = true;
        }
    }
    g_eng.testMaxCycles   = hasEvery ? 2u : 1u;
    g_eng.testPhase       = 0.0f;
    g_eng.testCycle       = 0u;
    g_eng.testJustStarted = true;
    g_eng.tracks[trk].eucInitialized = false;
    g_eng.tracks[trk].arpInitialized = false;
    g_eng.testActive      = true;
}
void red_engine_stop_test(void) {
    if (g_eng.testActive) {
        g_eng.tracks[g_eng.testTrack].activeLeaf = RED_NO_NODE;
        g_eng.testActive = false;
    }
}
int     red_engine_is_testing(void)  { return g_eng.testActive ? 1 : 0; }
uint8_t red_engine_test_cycles(void) { return g_eng.testMaxCycles; }

void red_engine_set_global_scale(uint8_t root_pc, uint8_t scale_id) {
    g_eng.globalRoot  = (uint8_t)(root_pc % 12u);
    g_eng.globalScale = (uint8_t)(scale_id % RED_SCALE_COUNT);
}
uint8_t     red_engine_get_global_root(void)  { return g_eng.globalRoot; }
uint8_t     red_engine_get_global_scale(void) { return g_eng.globalScale; }
void        red_engine_set_prog(uint8_t id)   { g_eng.progId = (uint8_t)(id % RED_PROG_COUNT); }
uint8_t     red_engine_get_prog(void)         { return g_eng.progId; }
const char *red_prog_name(uint8_t id)         { return red::kProgNames[id % RED_PROG_COUNT]; }
uint8_t     red_engine_get_prog_step(void)    { return (uint8_t)(g_eng.cycle & 3u); }
void        red_engine_set_lang(uint8_t lang) { g_eng.lang = (lang != 0) ? 1u : 0u; }
uint8_t     red_engine_get_lang(void)         { return g_eng.lang; }

uint32_t red_engine_advance(uint32_t num_samples, float sample_rate,
                            red_note_event_t *out_events, uint32_t max_events) {
    if (sample_rate <= 0.0f || !out_events || max_events == 0) {
        return 0u;
    }
    const float cycles_per_sec = g_eng.bpm / 240.0f;
    const float dt = ((float)num_samples / sample_rate) * cycles_per_sec;

    /* Standalone solo TEST audition when global PLAY transport is stopped */
    if (!g_eng.playing) {
        if (!g_eng.testActive) return 0u;
        float prev = g_eng.testPhase;
        float curr = prev + dt;
        while (curr >= 1.0f) {
            curr -= 1.0f;
            g_eng.testCycle++;
        }
        g_eng.testPhase = curr;
        if (g_eng.testCycle >= g_eng.testMaxCycles) {
            g_eng.testActive = false;
            g_eng.tracks[g_eng.testTrack].activeLeaf = RED_NO_NODE;
            return 0u;
        }
        const red::PatternTree *ov = g_eng.testUseArp  ? &g_eng.arp.previewTree :
                                     g_eng.testUseSeed ? &g_eng.testSeedTree : nullptr;
        /* On a 2-cycle test (EVERY block), cycle 0 = normal, cycle 1 = EVERY triggered! */
        bool forceEv = (g_eng.testMaxCycles == 2u && g_eng.testCycle == 1u);
        uint32_t outCount = 0u;
        red::evalTrack(g_eng.testTrack, prev, curr, g_eng.testCycle, g_eng.testJustStarted,
                       out_events, max_events, outCount, ov, true, forceEv);
        g_eng.testJustStarted = false;
        return outCount;
    }

    float prev = g_eng.phase;
    float curr = prev + dt;
    bool wrapped = false;
    while (curr >= 1.0f) {
        curr -= 1.0f;
        g_eng.cycle++;
        wrapped = true;
    }
    g_eng.phase = curr;
    red::updateLfo();

    if (wrapped) {
        if (g_eng.testActive) {
            g_eng.testCycle++;
            if (g_eng.testCycle >= g_eng.testMaxCycles) {
                g_eng.testActive = false;
            }
        }
        /* 1. Song Mode automatic scene advance */
        if (g_eng.songEnabled) {
            g_eng.songBarCount++;
            uint8_t limit = red::kSongBars[g_eng.songBarsIdx % 5u];
            if (g_eng.songBarCount >= limit) {
                g_eng.songBarCount = 0;
                uint8_t nxt = (uint8_t)((g_eng.songPos + 1u) % RED_SONG_LEN);
                if (g_eng.songChain[nxt] >= RED_NUM_SCENES) nxt = 0; /* END loops to start */
                g_eng.songPos = nxt;
                uint8_t sc = g_eng.songChain[nxt];
                if (sc < RED_NUM_SCENES) g_eng.activeScene = sc;
            }
        }
        /* 2. Manual quantized Scene switch */
        if (g_eng.pendingScene >= 0 && g_eng.pendingScene < (int8_t)RED_NUM_SCENES) {
            g_eng.activeScene  = (uint8_t)g_eng.pendingScene;
            g_eng.pendingScene = -1;
        }
        /* 3. Sonic Pi live_loop hot-swap for edited patterns */
        red::SceneData &sc = red::curScene();
        for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
            if (g_eng.tracks[t].hasPending) {
                sc.trees[t].copyFrom(g_eng.tracks[t].pendingTree);
                sc.cyclesIdx[t] = g_eng.tracks[t].pendingCyclesIdx;
                g_eng.tracks[t].hasPending = false;
            }
        }
    }

    uint32_t outCount = 0u;
    if (g_eng.testActive) {
        /* While playing, TEST momentarily solos the tested track for 1-2 cycles! */
        const red::PatternTree *ov = g_eng.testUseArp  ? &g_eng.arp.previewTree :
                                     g_eng.testUseSeed ? &g_eng.testSeedTree : nullptr;
        bool forceEv = (g_eng.testMaxCycles == 2u && g_eng.testCycle == 1u);
        red::evalTrack(g_eng.testTrack, prev, curr, g_eng.cycle, g_eng.justStarted,
                       out_events, max_events, outCount, ov, true, forceEv);
    } else {
        for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) {
            red::evalTrack(t, prev, curr, g_eng.cycle, g_eng.justStarted,
                           out_events, max_events, outCount);
        }
    }
    g_eng.justStarted = false;
    return outCount;
}

/* ---- Scenes & Song Arranger ---- */
uint8_t red_scene_get_active(void)  { return g_eng.activeScene; }
int8_t  red_scene_get_pending(void) { return g_eng.pendingScene; }

void red_scene_select(uint8_t scene_idx) {
    scene_idx %= RED_NUM_SCENES;
    if (g_eng.playing) {
        g_eng.pendingScene = (int8_t)scene_idx;
    } else {
        g_eng.activeScene  = scene_idx;
        g_eng.pendingScene = -1;
    }
}

void red_scene_copy(uint8_t src_idx, uint8_t dst_idx) {
    src_idx %= RED_NUM_SCENES;
    dst_idx %= RED_NUM_SCENES;
    if (src_idx == dst_idx) return;
    red::copyScene(g_eng.scenes[dst_idx], g_eng.scenes[src_idx]);
}

int     red_song_is_enabled(void)          { return g_eng.songEnabled ? 1 : 0; }
void    red_song_set_enabled(int enabled)  { g_eng.songEnabled = (enabled != 0); g_eng.songBarCount = 0; }
uint8_t red_song_get_bars_idx(void)        { return g_eng.songBarsIdx; }
void    red_song_set_bars_idx(uint8_t idx) { g_eng.songBarsIdx = (uint8_t)(idx % 5u); }
uint8_t red_song_get_pos(void)             { return g_eng.songPos; }
uint8_t red_song_get_step(uint8_t pos)     { return (pos < RED_SONG_LEN) ? g_eng.songChain[pos] : (uint8_t)RED_NUM_SCENES; }
void    red_song_set_step(uint8_t pos, uint8_t val) {
    if (pos < RED_SONG_LEN) g_eng.songChain[pos] = (uint8_t)(val % (RED_NUM_SCENES + 1u));
}

/* ---- Tracks, Synth & SRC Params ---- */
void red_track_set_mute(uint8_t trk, int muted) {
    if (trk >= RED_NUM_TRACKS) return;
    if (muted) red::curScene().muteMask |= (uint8_t)(1u << trk);
    else       red::curScene().muteMask &= (uint8_t)~(1u << trk);
}
int red_track_is_muted(uint8_t trk) {
    return (trk < RED_NUM_TRACKS && ((red::curScene().muteMask >> trk) & 1u)) ? 1 : 0;
}
int red_track_is_empty(uint8_t trk) {
    return (trk < RED_NUM_TRACKS && red::curScene().trees[trk].isEmpty()) ? 1 : 0;
}
int red_track_ensure_seed(uint8_t trk) {
    if (trk >= RED_NUM_TRACKS) return 0;
    red::SceneData &sc = red::curScene();
    if (!sc.trees[trk].isEmpty()) return 0;
    red::buildStarterTree(sc.trees[trk], trk);
    sc.cyclesIdx[trk] = 2; /* 1.0 cycle */
    sc.muteMask &= (uint8_t)~(1u << trk);
    return 1;
}
uint8_t red_track_active_leaf(uint8_t trk) {
    return (trk < RED_NUM_TRACKS) ? g_eng.tracks[trk].activeLeaf : RED_NO_NODE;
}
int red_track_has_pending(uint8_t trk) {
    return (trk < RED_NUM_TRACKS && g_eng.tracks[trk].hasPending) ? 1 : 0;
}

void red_track_adjust_src_param(uint8_t trk, uint8_t k, int32_t delta) {
    if (trk >= RED_NUM_TRACKS || k >= 4u) return;
    red::SceneData &sc = red::curScene();
    red::TrackRuntime &rt = g_eng.tracks[trk];
    if (k == 0) {
        int v = (int)sc.cyclesIdx[trk] + delta;
        if (v < 0) v = 0;
        if (v > 5) v = 5;
        sc.cyclesIdx[trk] = (uint8_t)v;
        sc.trees[trk].setCycles(red::kCycleLens[v]);
    } else if (k == 1) {
        int v = (int)rt.transpose + delta;
        if (v < -24) v = -24;
        if (v > 24) v = 24;
        rt.transpose = (int8_t)v;
    } else if (k == 2) {
        int v = (int)rt.tone + delta * 5;
        if (v < 0) v = 0;
        if (v > 100) v = 100;
        rt.tone = (uint8_t)v;
    } else {
        int v = (int)rt.level + delta * 5;
        if (v < 0) v = 0;
        if (v > 100) v = 100;
        rt.level = (uint8_t)v;
    }
}

int16_t red_track_get_src_param(uint8_t trk, uint8_t k) {
    if (trk >= RED_NUM_TRACKS || k >= 4u) return 0;
    if (k == 0) return (int16_t)red::curScene().cyclesIdx[trk];
    if (k == 1) return (int16_t)g_eng.tracks[trk].transpose;
    if (k == 2) return (int16_t)g_eng.tracks[trk].tone;
    return (int16_t)g_eng.tracks[trk].level;
}

void red_track_format_src_param(uint8_t trk, uint8_t k, char *out, uint32_t cap) {
    if (!out || cap == 0 || trk >= RED_NUM_TRACKS || k >= 4u) return;
    char *p = out, *end = out + cap - 1;
    if (k == 0) {
        static const char *const CL[6] = {"0.25", "0.5", "1", "2", "4", "8"};
        red::cpyS(p, end, CL[red::curScene().cyclesIdx[trk] % 6u]);
    } else if (k == 1) {
        int8_t tr = g_eng.tracks[trk].transpose;
        if (tr > 0) p = red::cpyS(p, end, "+");
        red::cpyI(p, end, tr);
    } else if (k == 2) {
        p = red::cpyI(p, end, g_eng.tracks[trk].tone);
        red::cpyS(p, end, "%");
    } else {
        p = red::cpyI(p, end, g_eng.tracks[trk].level);
        red::cpyS(p, end, "%");
    }
}

void red_synth_param_adjust(uint8_t trk, uint8_t k, int32_t delta) {
    if (trk >= RED_NUM_TRACKS || k >= 4u) return;
    red::TrackRuntime &rt = g_eng.tracks[trk];
    if (k == 0) {
        int v = ((int)rt.voice + delta) % (int)RED_NUM_VOICES;
        if (v < 0) v += (int)RED_NUM_VOICES;
        rt.voice = (uint8_t)v;
    } else if (k == 1) {
        int v = (int)rt.tone + delta * 5;
        if (v < 0) v = 0;
        if (v > 100) v = 100;
        rt.tone = (uint8_t)v;
    } else if (k == 2) {
        int v = (int)rt.decay + delta * 5;
        if (v < 0) v = 0;
        if (v > 100) v = 100;
        rt.decay = (uint8_t)v;
    } else {
        int v = (int)rt.level + delta * 5;
        if (v < 0) v = 0;
        if (v > 100) v = 100;
        rt.level = (uint8_t)v;
    }
}
void red_math_param_adjust(uint8_t trk, uint8_t k, int32_t delta) {
    if (trk >= RED_NUM_TRACKS || k >= 4u) return;
    red::TrackRuntime &rt = g_eng.tracks[trk];
    if (k == 0) {
        int v = (int)rt.mathMod + delta * 5;
        rt.mathMod = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v);
    } else if (k == 1) {
        int v = (int)rt.mathFold + delta * 5;
        rt.mathFold = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v);
    } else if (k == 2) {
        int v = (int)rt.mathPenv + delta * 5;
        rt.mathPenv = (int8_t)(v < -50 ? -50 : v > 50 ? 50 : v);
    } else {
        int v = (int)rt.mathNoise + delta * 5;
        rt.mathNoise = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v);
    }
}
uint8_t red_track_get_voice(uint8_t trk) { return (trk < RED_NUM_TRACKS) ? g_eng.tracks[trk].voice : 0u; }
uint8_t red_track_get_tone(uint8_t trk)  { return (trk < RED_NUM_TRACKS) ? g_eng.tracks[trk].tone  : 60u; }
uint8_t red_track_get_decay(uint8_t trk) { return (trk < RED_NUM_TRACKS) ? g_eng.tracks[trk].decay : 55u; }
uint8_t red_track_get_level(uint8_t trk) { return (trk < RED_NUM_TRACKS) ? g_eng.tracks[trk].level : 85u; }
int8_t  red_track_get_math_param(uint8_t trk, uint8_t k) {
    if (trk >= RED_NUM_TRACKS || k >= 4u) return 0;
    const red::TrackRuntime &rt = g_eng.tracks[trk];
    if (k == 0) return (int8_t)rt.mathMod;
    if (k == 1) return (int8_t)rt.mathFold;
    if (k == 2) return rt.mathPenv;
    return (int8_t)rt.mathNoise;
}
const char *red_track_voice_name(uint8_t trk, uint8_t v) {
    return red::kVoiceNames[trk & 3u][v % RED_NUM_VOICES];
}
const char *red_track_voice_formula(uint8_t trk, uint8_t v) {
    v %= RED_NUM_VOICES;
    if (v < 8u) return "Classic DSP Synth";
    return red::kMathFormulas[((trk & 3u) == 3u) ? 1u : 0u][v - 8u];
}

/* ---- 72 Full-Track Genre Sound Packs across 12 Styles (6 per style, in XIP .rodata, 0 B RAM) ---- */
struct PackSpec {
    float   bpm;
    uint8_t root, scale, prog;
    uint8_t voice[4], tone[4], decay[4], level[4];
    uint8_t dlyMix, dlyDiv, crush, sendMask;
    int8_t  djFilt;
    uint8_t revMix, revSize, chorus, punch;
    uint8_t lfoRate, lfoDepth, lfoTgt;
    /* Track patterns (8 slots each: -99=REST, -98=HOLD, else degree/drum) */
    int8_t  pat[4][8];
    uint8_t blk0[4]; /* snippet idx (0..48) for block B1 on each track */
    uint8_t blk1[4]; /* optional snippet idx (0..48) for block B2 on each track */
};

static const int8_t R = -99, H = -98;
static const PackSpec kPacks[72] = {
    /* ===== 1: CLUB (1..6) ===== */
    /* 1: CYBER */
    {124.0f, 0, RED_SCALE_MIN, RED_PROG_EPIC,
     {2, 0, 0, 0}, {65, 65, 60, 60}, {60, 55, 55, 50}, {88, 82, 78, 90},
     30, 1, 20, (1u<<1)|(1u<<2), 0, 22, 55, 25, 35, 1, 25, RED_LFO_TGT_FILT,
     {{0, H, R, R, 0, 2, R, R}, {0, H, 2, H, 4, 5, R, R}, {7, 5, R, R, 4, H, 2, 0}, {0, H, 2, H, 1, H, 2, 3}},
     {0, 1, 20, 24}, {0, 0, 0, 0}},
    /* 2: ACID */
    {132.0f, 9, RED_SCALE_MIN, RED_PROG_ANDALUS,
     {1, 3, 7, 0}, {80, 60, 75, 70}, {45, 45, 40, 45}, {92, 78, 76, 92},
     25, 0, 30, (1u<<0)|(1u<<2), 0, 15, 45, 10, 50, 2, 40, RED_LFO_TGT_TONE,
     {{0, 0, 7, 0, 3, H, 5, 2}, {0, R, R, 0, R, R, 2, R}, {7, R, 5, 4, R, 2, 0, R}, {0, 2, 1, 2, 0, 2, 1, 3}},
     {14, 2, 23, 24}, {45, 0, 0, 29}},
    /* 3: TECHNO */
    {136.0f, 5, RED_SCALE_MIN, RED_PROG_OFF,
     {0, 3, 6, 0}, {55, 68, 65, 75}, {50, 40, 45, 45}, {94, 80, 72, 95},
     35, 1, 35, (1u<<1)|(1u<<2), 0, 28, 65, 15, 65, 2, 35, RED_LFO_TGT_FILT,
     {{0, R, 0, 0, R, 0, 2, R}, {R, R, 0, R, R, 2, R, 0}, {7, R, R, 4, R, 7, R, 5}, {0, 2, 0, 2, 0, 2, 0, 3}},
     {0, 4, 21, 17}, {48, 0, 33, 30}},
    /* 4: HOUSE */
    {122.0f, 7, RED_SCALE_DOR, RED_PROG_JAZZ,
     {4, 5, 1, 0}, {60, 65, 60, 65}, {55, 60, 55, 50}, {88, 84, 78, 90},
     22, 1, 10, (1u<<1)|(1u<<2), 0, 25, 50, 35, 40, 1, 15, RED_LFO_TGT_FILT,
     {{0, R, 0, 2, R, 4, 2, R}, {0, R, R, 2, R, 4, R, 2}, {7, H, 5, R, 4, H, 2, R}, {0, 2, 1, 2, 0, 2, 1, 3}},
     {8, 10, 16, 8}, {0, 40, 0, 0}},
    /* 5: TRANCE (138 BPM, A MIN, Rolling bass + euphoric chord arp) */
    {138.0f, 9, RED_SCALE_MIN, RED_PROG_EPIC,
     {0, 3, 6, 0}, {72, 74, 80, 72}, {42, 48, 60, 45}, {92, 84, 84, 94},
     42, 1, 12, (1u<<1)|(1u<<2), 0, 48, 76, 45, 55, 2, 35, RED_LFO_TGT_FILT,
     {{0, 0, 7, 0, 0, 0, 7, 0}, {0, H, 4, H, 5, H, 2, H}, {7, H, 9, H, 11, H, 7, 5}, {0, 2, 0, 2, 0, 2, 0, 3}},
     {45, 9, 35, 29}, {0, 37, 0, 0}},
    /* 6: HARDTC (148 BPM, F PHRYG, Industrial rave kick + sync lead) */
    {148.0f, 5, RED_SCALE_PHRYG, RED_PROG_OFF,
     {1, 13, 13, 12}, {82, 76, 84, 80}, {40, 38, 42, 42}, {96, 80, 82, 98},
     28, 0, 48, (1u<<1)|(1u<<2), 0, 24, 58, 15, 78, 3, 40, RED_LFO_TGT_TONE,
     {{0, 0, R, 0, 1, 0, R, 3}, {0, R, 1, R, 0, R, 3, R}, {7, 8, R, 7, 5, R, 3, 1}, {0, 2, 0, 2, 0, 2, 0, 1}},
     {45, 27, 25, 29}, {0, 0, 33, 0}},

    /* ===== 2: CHILL (7..12) ===== */
    /* 7: LOFI */
    {86.0f, 2, RED_SCALE_DOR, RED_PROG_JAZZ,
     {6, 1, 5, 5}, {40, 50, 45, 40}, {70, 75, 75, 55}, {85, 86, 75, 82},
     38, 1, 15, (1u<<1)|(1u<<2), -15, 38, 65, 30, 25, 0, 20, RED_LFO_TGT_FILT,
     {{0, H, H, 2, 4, H, R, R}, {0, 2, 4, H, 6, 4, 2, R}, {7, H, R, 5, 4, H, R, R}, {0, R, 2, R, 1, R, 2, 3}},
     {0, 10, 20, 8}, {46, 0, 0, 0}},
    /* 8: AMBI */
    {78.0f, 5, RED_SCALE_LYD, RED_PROG_EPIC,
     {0, 7, 4, 5}, {35, 55, 60, 30}, {90, 95, 95, 50}, {82, 88, 84, 55},
     55, 2, 5, (1u<<1)|(1u<<2), -10, 68, 88, 55, 10, 0, 45, RED_LFO_TGT_REV,
     {{0, H, H, H, 4, H, H, H}, {0, H, 2, H, 4, H, 6, H}, {7, H, H, 5, 4, H, H, R}, {0, R, R, 2, R, R, 3, R}},
     {6, 9, 14, 20}, {46, 46, 35, 0}},
    /* 9: CHILL */
    {94.0f, 3, RED_SCALE_MAJ, RED_PROG_POP,
     {6, 4, 5, 4}, {48, 60, 55, 50}, {70, 65, 75, 55}, {84, 84, 76, 78},
     34, 1, 5, (1u<<1)|(1u<<2), -5, 42, 70, 40, 20, 0, 20, RED_LFO_TGT_CHOR,
     {{0, H, R, 2, 4, H, R, 0}, {0, 2, 4, 6, 4, 2, 0, R}, {7, H, 5, H, 4, R, 2, R}, {0, R, 2, R, 1, R, 2, R}},
     {0, 16, 13, 8}, {0, 0, 33, 0}},
    /* 10: DRONE */
    {68.0f, 0, RED_SCALE_PENTA_MIN, RED_PROG_MINOR,
     {2, 7, 4, 2}, {30, 45, 50, 35}, {95, 98, 98, 60}, {86, 90, 84, 48},
     60, 2, 10, (1u<<0)|(1u<<1)|(1u<<2), -20, 78, 92, 65, 20, 0, 50, RED_LFO_TGT_FILT,
     {{0, H, H, H, 0, H, 2, H}, {0, H, H, 3, 4, H, H, 2}, {5, H, H, H, 7, H, 4, H}, {0, R, R, R, 3, R, R, R}},
     {6, 21, 15, 20}, {46, 46, 46, 0}},
    /* 11: DOWNTP (90 BPM, E DOR, Trip-hop bass + dusty harp + offbeat dynamics) */
    {90.0f, 4, RED_SCALE_DOR, RED_PROG_MINOR,
     {6, 2, 14, 5}, {44, 56, 54, 48}, {72, 70, 78, 52}, {88, 84, 76, 84},
     44, 1, 14, (1u<<1)|(1u<<2), -8, 46, 72, 35, 35, 0, 25, RED_LFO_TGT_FILT,
     {{0, H, R, 0, R, 2, H, R}, {0, 4, 2, R, 5, 4, 2, R}, {7, H, R, 4, 5, H, 2, R}, {0, R, 2, R, 1, R, 0, 3}},
     {8, 34, 43, 8}, {0, 0, 46, 31}},
    /* 12: SLEEP (64 BPM, F MAJ, Ultra-soft musicbox & warm pad) */
    {64.0f, 5, RED_SCALE_MAJ, RED_PROG_POP,
     {0, 4, 5, 4}, {28, 48, 42, 25}, {92, 88, 92, 50}, {76, 84, 78, 38},
     52, 2, 0, (1u<<1)|(1u<<2), -25, 72, 90, 50, 5, 0, 30, RED_LFO_TGT_REV,
     {{0, H, H, H, 2, H, H, H}, {0, R, 4, R, 2, R, 6, R}, {7, H, H, R, 4, H, H, R}, {0, R, R, R, 2, R, R, R}},
     {6, 35, 46, 20}, {46, 0, 47, 0}},

    /* ===== 3: BASS (13..18) ===== */
    /* 13: DUB */
    {118.0f, 7, RED_SCALE_MIN, RED_PROG_MINOR,
     {7, 3, 3, 2}, {45, 60, 55, 65}, {80, 45, 70, 55}, {92, 84, 78, 88},
     58, 1, 20, (1u<<1)|(1u<<2)|(1u<<3), 0, 45, 72, 15, 55, 0, 30, RED_LFO_TGT_DLY,
     {{0, H, R, 0, R, R, 4, H}, {R, R, 0, R, R, R, 2, R}, {4, H, R, R, 2, H, R, R}, {0, R, 2, 2, 1, R, 2, 3}},
     {0, 34, 18, 23}, {0, 40, 0, 0}},
    /* 14: DNB */
    {166.0f, 5, RED_SCALE_MIN, RED_PROG_EPIC,
     {2, 1, 6, 2}, {75, 65, 75, 75}, {75, 60, 50, 45}, {92, 80, 82, 95},
     32, 1, 25, (1u<<1)|(1u<<2), 0, 26, 58, 30, 55, 2, 35, RED_LFO_TGT_FILT,
     {{0, H, H, 2, 0, H, 4, H}, {0, R, 4, R, 2, R, 5, R}, {7, 5, 4, 2, 4, 5, 7, 9}, {0, 2, 1, 2, 2, 0, 1, 3}},
     {0, 1, 23, 30}, {0, 0, 0, 25}},
    /* 15: TRAP */
    {140.0f, 0, RED_SCALE_MIN, RED_PROG_ANDALUS,
     {7, 0, 1, 1}, {55, 70, 60, 75}, {85, 60, 50, 50}, {95, 80, 76, 94},
     28, 0, 30, (1u<<1)|(1u<<2), 0, 30, 62, 15, 65, 1, 20, RED_LFO_TGT_TONE,
     {{0, H, R, 0, R, 3, H, R}, {0, 2, 4, R, 0, 2, 5, R}, {7, R, 5, R, 4, R, 2, 0}, {0, 2, 2, 2, 1, 2, 2, 3}},
     {0, 14, 13, 17}, {0, 0, 33, 29}},
    /* 16: GARAGE */
    {130.0f, 9, RED_SCALE_MIN, RED_PROG_MINOR,
     {5, 5, 4, 3}, {65, 62, 65, 70}, {55, 50, 55, 45}, {92, 82, 74, 92},
     24, 1, 18, (1u<<1)|(1u<<2), 0, 22, 48, 25, 50, 2, 35, RED_LFO_TGT_TONE,
     {{0, R, R, 2, R, 0, 4, R}, {0, R, 2, R, 4, R, 2, 0}, {7, R, 5, 4, R, 2, R, 0}, {0, R, 2, 1, R, 0, 2, 3}},
     {8, 10, 16, 8}, {0, 0, 0, 30}},
    /* 17: JUNGLE (170 BPM, G MIN, Amen chopper with CHUNK + Sub8M) */
    {170.0f, 7, RED_SCALE_MIN, RED_PROG_OFF,
     {7, 7, 1, 4}, {52, 64, 68, 78}, {82, 82, 55, 42}, {95, 80, 76, 96},
     38, 1, 22, (1u<<1)|(1u<<2), 0, 34, 66, 30, 62, 1, 30, RED_LFO_TGT_FILT,
     {{0, H, H, R, 3, H, 0, R}, {0, H, 4, H, 2, H, 5, H}, {7, R, 5, R, 3, 2, 0, R}, {0, 2, 1, 2, 0, 1, 2, 3}},
     {0, 10, 34, 25}, {0, 46, 0, 29}},
    /* 18: HALFTM (172 BPM, D MIN, Slow heavy half-time neuro bass + glitches) */
    {172.0f, 2, RED_SCALE_PHRYG, RED_PROG_OFF,
     {2, 8, 11, 12}, {72, 68, 72, 80}, {78, 52, 58, 48}, {96, 78, 76, 94},
     36, 2, 36, (1u<<1)|(1u<<2), 0, 32, 68, 25, 70, 1, 45, RED_LFO_TGT_TONE,
     {{0, H, H, 1, 0, H, 3, R}, {0, R, 3, R, 1, R, 4, R}, {7, H, R, 8, 7, R, 3, R}, {0, R, R, 2, 1, R, 2, 3}},
     {6, 28, 33, 6}, {0, 0, 0, 29}},

    /* ===== 4: RETRO (19..24) ===== */
    /* 19: CHIP */
    {140.0f, 0, RED_SCALE_MAJ, RED_PROG_POP,
     {3, 4, 2, 7}, {75, 75, 80, 70}, {40, 45, 45, 40}, {85, 80, 82, 88},
     18, 0, 25, (1u<<2), 0, 12, 35, 10, 35, 3, 20, RED_LFO_TGT_TONE,
     {{0, 4, 0, 4, 2, 4, 5, 4}, {0, 2, 4, 7, 4, 2, 4, 5}, {7, 7, 5, 4, 2, 4, 5, 7}, {0, 2, 1, 2, 0, 0, 1, 3}},
     {0, 37, 19, 24}, {0, 0, 0, 0}},
    /* 20: SYNTHW */
    {112.0f, 9, RED_SCALE_MIN, RED_PROG_EPIC,
     {4, 7, 3, 0}, {70, 68, 72, 65}, {55, 80, 70, 60}, {90, 84, 82, 90},
     38, 1, 12, (1u<<1)|(1u<<2)|(1u<<3), 0, 48, 74, 55, 40, 1, 25, RED_LFO_TGT_CHOR,
     {{0, 0, 0, 0, 2, 2, 4, 4}, {0, H, 2, H, 4, H, 5, H}, {7, H, 5, 4, 5, H, 7, 9}, {0, 2, 1, 2, 0, 2, 1, 3}},
     {0, 9, 13, 30}, {0, 0, 0, 0}},
    /* 21: ELECTR */
    {128.0f, 4, RED_SCALE_MIN, RED_PROG_OFF,
     {7, 3, 7, 3}, {75, 68, 80, 72}, {50, 42, 45, 45}, {92, 80, 78, 92},
     26, 0, 30, (1u<<1)|(1u<<2), 0, 18, 45, 25, 50, 2, 35, RED_LFO_TGT_PAN,
     {{0, R, 0, 4, R, 2, 0, 7}, {0, R, R, 4, R, R, 2, R}, {7, 5, R, 4, 2, R, 0, 4}, {0, 2, 1, 3, 0, 2, 1, 2}},
     {0, 2, 19, 17}, {45, 0, 0, 0}},
    /* 22: DISCO */
    {120.0f, 2, RED_SCALE_DOR, RED_PROG_POP,
     {3, 1, 3, 4}, {68, 70, 72, 65}, {50, 55, 60, 50}, {88, 84, 80, 90},
     20, 1, 8, (1u<<1)|(1u<<2), 0, 24, 50, 35, 40, 1, 15, RED_LFO_TGT_FILT,
     {{0, 7, 0, 7, 2, 9, 4, 7}, {0, 2, 4, 2, 5, 4, 2, 0}, {7, R, 5, 4, 5, R, 7, 9}, {0, 2, 1, 2, 0, 2, 1, 3}},
     {0, 11, 13, 8}, {42, 0, 0, 0}},
    /* 23: ITLDSC (118 BPM, C MIN, Octave Italo-Disco bass + bright FM bells) */
    {118.0f, 0, RED_SCALE_MIN, RED_PROG_EPIC,
     {4, 0, 0, 3}, {74, 76, 78, 66}, {46, 52, 62, 48}, {90, 84, 82, 88},
     32, 1, 8, (1u<<1)|(1u<<2), 0, 38, 66, 48, 38, 1, 20, RED_LFO_TGT_CHOR,
     {{0, 7, 0, 7, 3, 10, 4, 11}, {0, 2, 4, 7, 4, 2, 5, 4}, {7, H, 9, 7, 5, 4, 2, 4}, {0, 2, 1, 2, 0, 2, 1, 3}},
     {45, 33, 14, 0}, {0, 0, 0, 0}},
    /* 24: VAPOR (84 BPM, Eb MAJ, Slowed 80s chorus haze + lush reverb) */
    {84.0f, 3, RED_SCALE_MAJ, RED_PROG_JAZZ,
     {4, 1, 3, 5}, {44, 54, 52, 42}, {78, 82, 86, 56}, {84, 86, 80, 74},
     48, 2, 12, (1u<<1)|(1u<<2), -14, 62, 84, 72, 22, 0, 32, RED_LFO_TGT_CHOR,
     {{0, H, 4, R, 2, H, 5, R}, {0, H, 2, 4, 6, H, 4, 2}, {9, H, 7, H, 5, 4, 2, R}, {0, R, 2, R, 1, R, 2, R}},
     {6, 10, 35, 6}, {0, 46, 0, 0}},

    /* ===== 5: WORLD (25..30) ===== */
    /* 25: AFRO */
    {116.0f, 4, RED_SCALE_PENTA_MIN, RED_PROG_OFF,
     {0, 4, 2, 6}, {55, 70, 70, 65}, {55, 60, 55, 60}, {88, 86, 80, 90},
     28, 3, 10, (1u<<1)|(1u<<2), 0, 25, 55, 20, 35, 1, 20, RED_LFO_TGT_PAN,
     {{0, H, R, 0, R, 2, 0, R}, {0, 2, 4, 2, 5, 4, 2, 0}, {7, R, 5, 4, R, 2, 4, R}, {0, 3, 2, 3, 1, 3, 2, 3}},
     {2, 3, 1, 3}, {0, 0, 0, 0}},
    /* 26: ORIENT */
    {108.0f, 2, RED_SCALE_PHRYG, RED_PROG_ANDALUS,
     {0, 6, 5, 6}, {48, 72, 62, 65}, {65, 65, 75, 55}, {86, 86, 78, 88},
     36, 1, 8, (1u<<1)|(1u<<2), 0, 42, 70, 20, 30, 0, 25, RED_LFO_TGT_TONE,
     {{0, H, R, 1, 0, H, 3, R}, {0, 1, 3, 4, 3, 1, 0, R}, {7, 5, 4, 3, 1, 0, 1, 3}, {0, 3, 2, 3, 1, 2, 3, 2}},
     {0, 13, 22, 1}, {0, 0, 33, 0}},
    /* 27: LATIN */
    {104.0f, 9, RED_SCALE_MIN, RED_PROG_MINOR,
     {6, 1, 3, 6}, {58, 72, 68, 65}, {55, 50, 55, 50}, {88, 86, 80, 90},
     20, 1, 8, (1u<<1)|(1u<<2), 0, 22, 48, 15, 35, 1, 15, RED_LFO_TGT_PAN,
     {{0, R, R, 4, R, R, 2, R}, {0, 2, 4, 2, 0, 4, 5, 4}, {7, R, 5, 4, R, 2, 4, 5}, {0, 3, 2, 3, 1, 3, 2, 3}},
     {2, 39, 13, 2}, {0, 9, 0, 0}},
    /* 28: ZEN */
    {88.0f, 7, RED_SCALE_PENTA_MAJ, RED_PROG_OFF,
     {0, 2, 5, 4}, {40, 68, 58, 40}, {80, 75, 85, 55}, {80, 86, 80, 62},
     48, 2, 0, (1u<<1)|(1u<<2), -8, 60, 82, 35, 10, 0, 30, RED_LFO_TGT_REV,
     {{0, H, H, R, 2, H, H, R}, {0, 2, 4, 7, 4, 2, 5, 4}, {9, H, 7, 5, 4, H, 2, R}, {0, R, R, 3, R, R, 2, R}},
     {6, 21, 16, 20}, {0, 35, 0, 0}},
    /* 29: BALKAN (136 BPM, E PHRYG, Fast festive brass & 7/12 Euclidean pulse) */
    {136.0f, 4, RED_SCALE_PHRYG, RED_PROG_ANDALUS,
     {6, 6, 3, 14}, {64, 76, 78, 72}, {48, 46, 58, 44}, {90, 84, 84, 90},
     22, 0, 10, (1u<<1)|(1u<<2), 0, 28, 52, 18, 42, 1, 15, RED_LFO_TGT_PAN,
     {{0, 4, 0, 1, 0, 4, 3, 1}, {0, 1, 3, 4, 6, 4, 3, 1}, {7, 8, 7, 6, 4, 3, 1, 0}, {0, 2, 1, 3, 0, 1, 2, 3}},
     {3, 3, 13, 3}, {0, 0, 0, 29}},
    /* 30: REGGAE (76 BPM, G MAJ, Deep one-drop bass + offbeat skank organ) */
    {76.0f, 7, RED_SCALE_MAJ, RED_PROG_POP,
     {6, 5, 3, 2}, {38, 64, 60, 58}, {82, 36, 66, 52}, {92, 86, 76, 86},
     48, 1, 8, (1u<<1)|(1u<<2)|(1u<<3), -6, 42, 68, 22, 48, 0, 22, RED_LFO_TGT_DLY,
     {{0, H, R, 2, 4, H, R, 0}, {0, 2, 4, 2, 0, 4, 2, 4}, {7, H, R, 5, 4, H, R, R}, {R, 2, 0, 2, 1, 2, 0, 3}},
     {0, 40, 34, 8}, {0, 9, 0, 0}},

    /* ===== 6: IDM (31..36) ===== */
    /* 31: IDM */
    {148.0f, 0, RED_SCALE_MIN, RED_PROG_OFF,
     {1, 0, 7, 3}, {75, 78, 72, 75}, {42, 45, 40, 40}, {88, 82, 78, 92},
     40, 3, 35, (1u<<1)|(1u<<2)|(1u<<3), 0, 30, 60, 25, 45, 3, 45, RED_LFO_TGT_PAN,
     {{0, R, 5, 0, R, 2, 7, R}, {0, 4, 7, 2, 5, 9, 4, 0}, {9, 7, R, 4, 2, 5, R, 0}, {0, 3, 1, 2, 3, 0, 1, 3}},
     {4, 17, 15, 18}, {0, 25, 0, 29}},
    /* 32: GLITCH */
    {134.0f, 6, RED_SCALE_MIN, RED_PROG_ANDALUS,
     {5, 6, 2, 7}, {80, 75, 82, 78}, {38, 40, 38, 35}, {90, 82, 80, 92},
     35, 0, 55, (1u<<0)|(1u<<1)|(1u<<2), 0, 24, 52, 20, 55, 4, 60, RED_LFO_TGT_TONE,
     {{0, 7, R, 0, 3, R, 5, 2}, {0, 2, R, 6, 4, R, 7, 5}, {9, R, 5, 7, 2, 4, R, 0}, {0, 2, 3, 1, 2, 3, 0, 1}},
     {18, 19, 20, 17}, {28, 0, 25, 30}},
    /* 33: MINIML */
    {126.0f, 9, RED_SCALE_MIN, RED_PROG_OFF,
     {3, 0, 1, 2}, {55, 65, 55, 65}, {45, 50, 45, 42}, {88, 80, 74, 90},
     32, 1, 12, (1u<<1)|(1u<<2), 0, 28, 55, 20, 40, 1, 25, RED_LFO_TGT_FILT,
     {{0, R, 0, R, 2, R, 0, 4}, {0, 2, R, 4, 0, R, 5, 2}, {7, R, R, 4, R, 2, R, 0}, {0, 2, 0, 2, 1, 2, 0, 3}},
     {21, 1, 22, 4}, {45, 0, 0, 0}},
    /* 34: CINEMA */
    {96.0f, 2, RED_SCALE_MIN, RED_PROG_EPIC,
     {2, 7, 3, 4}, {55, 62, 72, 55}, {85, 92, 82, 65}, {90, 88, 86, 84},
     42, 2, 10, (1u<<1)|(1u<<2), 0, 62, 85, 50, 45, 0, 35, RED_LFO_TGT_FILT,
     {{0, H, H, H, 0, H, 2, H}, {0, H, 2, H, 4, H, 5, H}, {7, H, 5, H, 4, 5, 7, H}, {0, R, R, 0, 1, R, 2, 3}},
     {0, 10, 14, 0}, {47, 46, 0, 0}},
    /* 35: BREAKC (184 BPM, A MIN, Hyper-fast breakcore + modal glitches) */
    {184.0f, 9, RED_SCALE_MIN, RED_PROG_OFF,
     {2, 15, 11, 10}, {82, 78, 80, 85}, {44, 34, 38, 32}, {94, 80, 78, 96},
     28, 0, 50, (1u<<1)|(1u<<2), 0, 20, 48, 18, 65, 3, 55, RED_LFO_TGT_PAN,
     {{0, H, R, 2, 0, R, 5, 3}, {0, 7, R, 3, 5, R, 2, 9}, {9, 7, 5, R, 4, 7, 2, 0}, {0, 1, 2, 1, 0, 3, 1, 2}},
     {0, 18, 25, 17}, {0, 0, 0, 29}},
    /* 36: MICRO (122 BPM, C LYD, Microsound clicks, karplus & Turing walk) */
    {122.0f, 0, RED_SCALE_LYD, RED_PROG_OFF,
     {10, 10, 9, 9}, {62, 74, 72, 76}, {32, 36, 40, 28}, {86, 82, 78, 86},
     44, 3, 18, (1u<<1)|(1u<<2)|(1u<<3), 0, 42, 72, 28, 25, 2, 40, RED_LFO_TGT_PAN,
     {{0, R, R, 4, R, 2, R, 0}, {0, 4, R, 6, R, 2, 7, R}, {9, R, 6, R, 4, R, 2, R}, {0, 3, R, 2, 1, R, 3, 2}},
     {45, 43, 36, 4}, {0, 45, 0, 28}},

    /* ===== 7: ACID (37..42) ===== */
    /* 37: 303RAW (134 BPM, E MIN, Classic squelchy TB-303 pattern + 909) */
    {134.0f, 4, RED_SCALE_MIN, RED_PROG_OFF,
     {1, 1, 7, 0}, {84, 72, 70, 72}, {38, 42, 46, 46}, {95, 76, 74, 94},
     28, 1, 32, (1u<<0)|(1u<<1), 0, 18, 46, 12, 58, 2, 45, RED_LFO_TGT_TONE,
     {{0, 0, 7, 0, 3, 0, 5, 7}, {0, R, 4, R, 0, R, 5, R}, {7, R, 5, 4, R, 2, 0, R}, {0, 2, 0, 2, 0, 2, 0, 3}},
     {45, 1, 33, 29}, {42, 0, 0, 0}},
    /* 38: SQUELC (128 BPM, G PHRYG, Phase-distorted acid + echoing stabs) */
    {128.0f, 7, RED_SCALE_PHRYG, RED_PROG_ANDALUS,
     {9, 3, 1, 0}, {86, 68, 78, 70}, {42, 44, 48, 44}, {94, 80, 78, 92},
     34, 1, 38, (1u<<0)|(1u<<2), 0, 22, 52, 20, 54, 2, 50, RED_LFO_TGT_FILT,
     {{0, 1, 0, 7, 3, 1, 0, 4}, {R, 0, R, 3, R, 1, R, 4}, {7, 8, R, 4, 3, R, 1, 0}, {0, 2, 1, 2, 0, 2, 1, 3}},
     {45, 34, 25, 24}, {0, 0, 0, 0}},
    /* 39: ACIDHS (124 BPM, A DOR, Chicago Acid House with swung 808/909) */
    {124.0f, 9, RED_SCALE_DOR, RED_PROG_MINOR,
     {1, 5, 1, 1}, {78, 66, 68, 68}, {44, 52, 50, 48}, {92, 82, 76, 92},
     26, 1, 22, (1u<<0)|(1u<<1), 0, 26, 54, 28, 48, 1, 35, RED_LFO_TGT_TONE,
     {{0, R, 0, 7, R, 2, 4, 0}, {0, R, 2, R, 4, R, 6, R}, {7, H, 5, R, 4, R, 2, 0}, {0, 2, 1, 2, 0, 2, 1, 3}},
     {8, 10, 16, 8}, {45, 0, 0, 0}},
    /* 40: ACIDTK (140 BPM, F MIN, Hypnotic Berlin Acid Techno) */
    {140.0f, 5, RED_SCALE_MIN, RED_PROG_OFF,
     {1, 8, 13, 0}, {84, 72, 76, 76}, {40, 42, 44, 42}, {95, 80, 78, 96},
     36, 1, 36, (1u<<0)|(1u<<1)|(1u<<2), 0, 32, 66, 18, 64, 2, 42, RED_LFO_TGT_FILT,
     {{0, 0, 3, 0, 7, 0, 2, 5}, {0, R, R, 4, R, 2, R, 0}, {7, R, 5, R, 7, R, 4, 2}, {0, 2, 0, 2, 0, 2, 0, 3}},
     {21, 4, 33, 30}, {45, 0, 0, 0}},
    /* 41: DETRT (130 BPM, D MIN, Detroit Techno soulful chord stabs + 909) */
    {130.0f, 2, RED_SCALE_MIN, RED_PROG_JAZZ,
     {4, 3, 6, 0}, {66, 72, 74, 70}, {50, 56, 62, 48}, {90, 86, 80, 92},
     38, 1, 14, (1u<<1)|(1u<<2), 0, 38, 68, 42, 48, 1, 28, RED_LFO_TGT_FILT,
     {{0, R, 0, 2, R, 4, R, 2}, {0, R, R, 4, R, 2, R, 5}, {7, H, 5, 4, R, 2, 4, 5}, {0, 2, 1, 2, 0, 2, 1, 3}},
     {0, 10, 33, 8}, {0, 48, 0, 29}},
    /* 42: RAVE (142 BPM, C MIN, 90s warehouse stab + hoover + break roll) */
    {142.0f, 0, RED_SCALE_MIN, RED_PROG_EPIC,
     {2, 3, 0, 0}, {78, 78, 84, 76}, {52, 46, 56, 46}, {94, 86, 84, 96},
     32, 1, 28, (1u<<1)|(1u<<2), 0, 36, 66, 40, 62, 2, 30, RED_LFO_TGT_FILT,
     {{0, 0, 4, 0, 2, 2, 5, 4}, {0, R, 0, 2, R, 4, R, 5}, {7, 7, R, 5, 4, H, 7, 9}, {0, 2, 1, 2, 0, 2, 1, 3}},
     {0, 11, 14, 29}, {0, 0, 0, 0}},

    /* ===== 8: MODUL (43..48 — Mathematical Formula Sound Lab Showcase!) ===== */
    /* 43: TURING (118 BPM, D DOR, Pure Turing Machine WALK + Wavefolder + Modal) */
    {118.0f, 2, RED_SCALE_DOR, RED_PROG_OFF,
     {8, 8, 12, 9}, {66, 72, 68, 70}, {52, 56, 60, 46}, {90, 84, 80, 88},
     42, 1, 12, (1u<<1)|(1u<<2), 0, 44, 72, 32, 35, 1, 32, RED_LFO_TGT_TONE,
     {{0, R, 0, 2, R, 0, 4, R}, {0, 2, 4, 2, 0, 4, 5, 2}, {7, 5, 4, 2, 4, 5, 7, 4}, {0, 3, 1, 2, 0, 2, 3, 1}},
     {44, 43, 35, 1}, {0, 0, 43, 0}},
    /* 44: WESTC (112 BPM, F LYD, Buchla West-Coast WaveF + RingM + FMDrM) */
    {112.0f, 5, RED_SCALE_LYD, RED_PROG_OFF,
     {8, 11, 8, 8}, {70, 74, 72, 68}, {48, 52, 58, 44}, {88, 84, 80, 88},
     46, 3, 10, (1u<<1)|(1u<<2)|(1u<<3), 0, 48, 76, 35, 28, 2, 40, RED_LFO_TGT_PAN,
     {{0, R, 4, 0, R, 2, 6, R}, {0, 4, 2, 6, 4, 2, 7, 4}, {7, R, 6, 4, 2, R, 4, 7}, {0, 2, 3, 0, 1, 3, 2, 3}},
     {2, 36, 25, 3}, {0, 0, 0, 0}},
    /* 45: BUCHLA (124 BPM, C PMAJ, Bouncing Karplus + Modal percussion) */
    {124.0f, 0, RED_SCALE_PENTA_MAJ, RED_PROG_OFF,
     {9, 10, 12, 14}, {62, 76, 70, 72}, {50, 58, 62, 42}, {88, 86, 80, 86},
     40, 1, 6, (1u<<1)|(1u<<2), 0, 42, 70, 28, 30, 1, 35, RED_LFO_TGT_PAN,
     {{0, H, 2, R, 4, R, 2, 0}, {0, 2, 4, 5, 7, 5, 4, 2}, {9, R, 7, 5, R, 4, 2, 5}, {0, 3, 2, 1, 0, 2, 3, 2}},
     {1, 34, 43, 2}, {0, 0, 0, 25}},
    /* 46: KARPL (106 BPM, A MIN, Physical plucked strings Karpl + WoodM + Echo) */
    {106.0f, 9, RED_SCALE_MIN, RED_PROG_EPIC,
     {10, 10, 10, 14}, {58, 72, 76, 66}, {64, 68, 72, 48}, {88, 86, 82, 84},
     38, 1, 4, (1u<<1)|(1u<<2), 0, 46, 74, 30, 24, 0, 22, RED_LFO_TGT_REV,
     {{0, H, 4, R, 2, H, 5, R}, {0, 2, 4, 7, 4, 2, 5, 4}, {7, H, 5, 4, 2, 4, 5, 7}, {0, R, 2, 3, 1, R, 2, 3}},
     {0, 13, 35, 1}, {0, 33, 0, 0}},
    /* 47: FORMNT (120 BPM, D MIN, VOSIM Vocal Formant Choir & Acid Talking Bass) */
    {120.0f, 2, RED_SCALE_MIN, RED_PROG_MINOR,
     {14, 14, 14, 12}, {74, 70, 76, 70}, {56, 68, 72, 48}, {90, 86, 82, 90},
     36, 1, 16, (1u<<1)|(1u<<2), 0, 50, 78, 45, 42, 1, 38, RED_LFO_TGT_TONE,
     {{0, R, 0, 3, R, 2, 0, 4}, {0, H, 2, H, 4, H, 3, H}, {7, H, 5, 3, 4, H, 2, 0}, {0, 2, 1, 2, 0, 2, 1, 3}},
     {0, 9, 16, 0}, {0, 47, 0, 29}},
    /* 48: BYTEBT (138 BPM, C CHROM, Pure Bytebeat math synth + Glitc drums!) */
    {138.0f, 0, RED_SCALE_PENTA_MIN, RED_PROG_OFF,
     {15, 15, 15, 10}, {78, 76, 80, 80}, {42, 40, 44, 36}, {90, 82, 80, 92},
     26, 0, 45, (1u<<1)|(1u<<2), 0, 20, 46, 15, 52, 3, 45, RED_LFO_TGT_TONE,
     {{0, 0, 3, 0, 5, 0, 3, 2}, {0, 3, 5, 7, 5, 3, 2, 0}, {7, 5, R, 3, 5, 7, 9, 5}, {0, 2, 1, 3, 0, 3, 1, 2}},
     {25, 17, 19, 18}, {0, 0, 0, 29}},

    /* ===== 9: GROOV (49..54) ===== */
    /* 49: FUNK (110 BPM, E MIXO, Slap PlukB + Clav EPian + Funky Brass + Swung Acous) */
    {110.0f, 4, RED_SCALE_MIXO, RED_PROG_OFF,
     {3, 1, 3, 4}, {72, 74, 76, 68}, {46, 44, 54, 48}, {92, 86, 80, 92},
     16, 0, 10, (1u<<1)|(1u<<2), 0, 20, 44, 24, 48, 1, 18, RED_LFO_TGT_FILT,
     {{0, R, 0, 2, R, 4, 5, 7}, {0, 2, R, 4, 0, R, 5, 4}, {7, R, 5, 4, R, 2, 4, R}, {0, 2, 1, 2, 0, 0, 1, 3}},
     {8, 39, 48, 8}, {45, 0, 0, 30}},
    /* 50: NEOSUL (88 BPM, Ab MAJ, Warm MoogB + Lush 7th EPian + Swung LoFi) */
    {88.0f, 8, RED_SCALE_MAJ, RED_PROG_JAZZ,
     {6, 1, 5, 5}, {46, 60, 56, 48}, {72, 76, 78, 52}, {88, 88, 78, 84},
     32, 1, 8, (1u<<1)|(1u<<2), -6, 42, 68, 42, 30, 0, 18, RED_LFO_TGT_CHOR,
     {{0, H, R, 4, 2, H, R, 5}, {0, H, 2, 4, 6, H, 4, R}, {9, H, 7, 5, 4, H, 2, R}, {0, R, 2, R, 1, R, 2, 3}},
     {8, 10, 16, 8}, {0, 46, 0, 0}},
    /* 51: JAZHOP (92 BPM, F DOR, Upright Moog + Rhodes 7th + Flute solo) */
    {92.0f, 5, RED_SCALE_DOR, RED_PROG_JAZZ,
     {6, 1, 5, 4}, {48, 62, 60, 52}, {68, 70, 74, 50}, {88, 86, 80, 86},
     30, 1, 10, (1u<<1)|(1u<<2), -8, 36, 64, 26, 32, 0, 20, RED_LFO_TGT_FILT,
     {{0, H, 2, R, 4, 3, 2, R}, {0, 2, 4, 6, 4, 2, 3, R}, {7, 5, 4, 6, 7, 9, 7, 4}, {0, R, 2, 0, 1, R, 2, 3}},
     {8, 10, 43, 8}, {0, 0, 0, 0}},
    /* 52: BOOMB (90 BPM, C MIN, Heavy Boom-Bap 90s Hip-Hop + dusty chords) */
    {90.0f, 0, RED_SCALE_MIN, RED_PROG_MINOR,
     {6, 3, 1, 5}, {45, 58, 56, 64}, {66, 52, 54, 48}, {94, 84, 76, 94},
     24, 1, 22, (1u<<1)|(1u<<2), -6, 26, 52, 16, 58, 0, 15, RED_LFO_TGT_FILT,
     {{0, H, R, 0, R, 3, 2, R}, {0, R, R, 2, R, R, 4, R}, {7, R, 5, 3, R, 2, 0, R}, {0, 2, 0, 2, 1, 2, 0, 3}},
     {8, 9, 20, 8}, {0, 0, 0, 30}},
    /* 53: NUJAZ (116 BPM, D DOR, Broken-beat Nu-Jazz + organ + syncopated drums) */
    {116.0f, 2, RED_SCALE_DOR, RED_PROG_JAZZ,
     {3, 5, 3, 4}, {60, 68, 66, 64}, {54, 58, 62, 46}, {90, 84, 80, 90},
     30, 1, 8, (1u<<1)|(1u<<2), 0, 32, 60, 30, 38, 1, 22, RED_LFO_TGT_PAN,
     {{0, R, 2, 4, R, 0, 5, R}, {0, 2, 4, 6, 4, 2, 0, 4}, {9, R, 7, 5, 6, R, 4, 2}, {0, 3, 2, 1, 0, 2, 3, 1}},
     {8, 10, 33, 1}, {0, 0, 0, 8}},
    /* 54: AFROBT (114 BPM, G MIXO, Afrobeat interlocking bass, guitar & perc) */
    {114.0f, 7, RED_SCALE_MIXO, RED_PROG_OFF,
     {3, 4, 3, 6}, {62, 72, 74, 70}, {52, 50, 58, 52}, {90, 86, 82, 92},
     24, 1, 6, (1u<<1)|(1u<<2), 0, 24, 50, 18, 42, 1, 18, RED_LFO_TGT_PAN,
     {{0, R, 0, 2, 4, R, 2, 0}, {0, 2, 4, 2, 5, 4, 2, 0}, {7, 5, R, 4, 5, 7, 9, 7}, {0, 3, 2, 3, 1, 3, 2, 3}},
     {39, 1, 13, 3}, {0, 0, 0, 0}},

    /* ===== 10: DARK (55..60) ===== */
    /* 55: EBM (124 BPM, C MIN, Relentless 16th EBM bass + metallic snares) */
    {124.0f, 0, RED_SCALE_MIN, RED_PROG_OFF,
     {4, 11, 13, 13}, {78, 72, 78, 76}, {44, 42, 48, 46}, {95, 80, 80, 94},
     26, 0, 36, (1u<<1)|(1u<<2), 0, 28, 60, 20, 62, 2, 30, RED_LFO_TGT_FILT,
     {{0, 0, 3, 0, 0, 0, 5, 3}, {0, R, 3, R, 0, R, 5, R}, {7, R, 6, 5, R, 3, 2, 0}, {0, 2, 1, 2, 0, 2, 1, 3}},
     {45, 25, 33, 0}, {0, 0, 0, 29}},
    /* 56: INDUS (132 BPM, F PHRYG, Heavy Industrial Noise/Metal + RingM) */
    {132.0f, 5, RED_SCALE_PHRYG, RED_PROG_OFF,
     {11, 11, 13, 15}, {84, 78, 82, 84}, {48, 44, 50, 52}, {96, 80, 80, 96},
     32, 0, 58, (1u<<1)|(1u<<2)|(1u<<3), 0, 38, 74, 15, 75, 2, 48, RED_LFO_TGT_TONE,
     {{0, H, 1, 0, 0, H, 3, 1}, {0, R, 1, R, 3, R, 1, R}, {7, 8, R, 7, 3, R, 1, 0}, {0, 2, 1, 3, 0, 2, 1, 3}},
     {27, 18, 25, 30}, {0, 0, 0, 0}},
    /* 57: DARKWV (116 BPM, A MIN, Cold Post-Punk / Darkwave Reese + Choir) */
    {116.0f, 9, RED_SCALE_MIN, RED_PROG_EPIC,
     {2, 7, 4, 3}, {58, 60, 64, 64}, {64, 82, 80, 50}, {90, 84, 82, 90},
     44, 1, 14, (1u<<1)|(1u<<2), -6, 58, 82, 62, 42, 1, 28, RED_LFO_TGT_CHOR,
     {{0, 0, 0, 2, 0, 0, 3, 2}, {0, H, 2, H, 4, H, 5, H}, {7, H, 5, 4, 3, H, 2, 0}, {0, 2, 1, 2, 0, 2, 1, 3}},
     {0, 9, 35, 0}, {0, 46, 0, 0}},
    /* 58: WITCH (74 BPM, C# MIN, Slow Witch-House sub + shimmering chopped lead) */
    {74.0f, 1, RED_SCALE_MIN, RED_PROG_ANDALUS,
     {7, 7, 0, 1}, {48, 56, 74, 68}, {88, 86, 66, 48}, {94, 84, 80, 90},
     50, 1, 28, (1u<<1)|(1u<<2), -10, 68, 88, 55, 58, 0, 35, RED_LFO_TGT_REV,
     {{0, H, H, 0, 3, H, 2, H}, {0, H, 3, H, 4, H, 2, H}, {7, 5, 7, 9, 7, 5, 3, 2}, {0, 2, 2, 1, 0, 2, 1, 3}},
     {0, 10, 14, 17}, {0, 46, 33, 0}},
    /* 59: PHONK (128 BPM, G MIN, Memphis Drift Phonk 808 + Cowbell FMBel!) */
    {128.0f, 7, RED_SCALE_PHRYG, RED_PROG_OFF,
     {7, 0, 0, 1}, {66, 84, 82, 76}, {78, 42, 44, 46}, {96, 88, 82, 96},
     18, 0, 46, (1u<<1)|(1u<<2), 0, 22, 48, 12, 78, 1, 20, RED_LFO_TGT_TONE,
     {{0, H, 0, 1, 0, H, 3, 1}, {0, 3, 4, 3, 0, 3, 6, 4}, {7, R, 6, 4, 3, R, 1, 0}, {0, 2, 1, 2, 0, 2, 1, 3}},
     {0, 11, 13, 17}, {0, 0, 0, 29}},
    /* 60: CYBDK (122 BPM, D MIN, Midtempo Cyberpunk Darksynth heavy bass) */
    {122.0f, 2, RED_SCALE_PHRYG, RED_PROG_ANDALUS,
     {2, 8, 13, 12}, {76, 70, 80, 76}, {64, 58, 62, 50}, {96, 82, 82, 94},
     34, 1, 42, (1u<<1)|(1u<<2), 0, 38, 68, 35, 70, 1, 38, RED_LFO_TGT_FILT,
     {{0, H, 0, 1, 0, H, 4, 3}, {0, R, 3, 4, 0, R, 6, 4}, {7, H, 8, 7, 4, H, 3, 1}, {0, 2, 1, 2, 0, 2, 1, 3}},
     {0, 14, 34, 30}, {0, 0, 0, 0}},

    /* ===== 11: SPACE (61..66 — CHORD->ARP & Cosmic Echo Showcase!) ===== */
    /* 61: BERLIN (116 BPM, C MIN, Classic Tangerine Dream Berlin-School CHORD->ARP!) */
    {116.0f, 0, RED_SCALE_MIN, RED_PROG_EPIC,
     {6, 7, 0, 3}, {62, 68, 72, 54}, {66, 84, 58, 44}, {90, 84, 84, 78},
     48, 1, 6, (1u<<0)|(1u<<1)|(1u<<2), 0, 56, 82, 48, 28, 0, 36, RED_LFO_TGT_FILT,
     {{0, H, 0, H, 4, H, 2, H}, {0, H, 2, H, 4, H, 5, H}, {7, H, H, 5, 4, H, 2, H}, {0, R, 2, R, 0, R, 3, R}},
     {37, 9, 34, 1}, {0, 37, 0, 0}},
    /* 62: KOSMIK (108 BPM, F LYD, Krautrock motorik pulse + hypnotic Arp Up-Down) */
    {108.0f, 5, RED_SCALE_LYD, RED_PROG_OFF,
     {6, 2, 12, 4}, {58, 68, 70, 56}, {60, 74, 72, 48}, {88, 84, 82, 82},
     46, 1, 8, (1u<<1)|(1u<<2), 0, 54, 80, 44, 30, 0, 32, RED_LFO_TGT_PAN,
     {{0, 0, 4, 0, 2, 2, 6, 4}, {0, H, 4, H, 2, H, 6, H}, {7, H, 6, H, 4, H, 2, H}, {0, 2, 1, 2, 0, 2, 1, 2}},
     {0, 10, 36, 0}, {0, 38, 0, 0}},
    /* 63: PSYCHL (96 BPM, D DOR, Psybient / Psydub shimmering echoes & sitar) */
    {96.0f, 2, RED_SCALE_DOR, RED_PROG_MINOR,
     {0, 6, 14, 2}, {52, 72, 64, 56}, {76, 68, 74, 50}, {90, 86, 80, 82},
     56, 1, 10, (1u<<1)|(1u<<2)|(1u<<3), -4, 62, 86, 45, 36, 0, 40, RED_LFO_TGT_DLY,
     {{0, H, R, 0, 4, H, R, 2}, {0, 2, 4, 6, 4, 2, 3, 0}, {7, R, 6, 4, R, 3, 2, R}, {0, R, 2, 3, 1, R, 2, 3}},
     {0, 34, 35, 1}, {0, 0, 0, 0}},
    /* 64: GOA (144 BPM, E PHRYG, Classic Goa Psytrance 16th rolling bass + acid arp!) */
    {144.0f, 4, RED_SCALE_PHRYG, RED_PROG_OFF,
     {1, 6, 6, 0}, {78, 76, 82, 74}, {38, 44, 52, 42}, {94, 82, 84, 94},
     42, 1, 20, (1u<<1)|(1u<<2), 0, 38, 68, 32, 62, 2, 45, RED_LFO_TGT_TONE,
     {{0, 0, 0, 0, 1, 0, 0, 3}, {0, 1, 3, 4, 6, 4, 3, 1}, {7, 8, 7, 6, 4, 3, 1, 0}, {0, 2, 0, 2, 0, 2, 0, 3}},
     {45, 37, 36, 29}, {0, 0, 0, 0}},
    /* 65: ORBIT (102 BPM, A MIN, Deep orbital arpeggios & harmonic math pads) */
    {102.0f, 9, RED_SCALE_MIN, RED_PROG_EPIC,
     {0, 12, 4, 9}, {46, 66, 64, 48}, {82, 86, 88, 46}, {86, 86, 82, 72},
     52, 2, 4, (1u<<1)|(1u<<2), -6, 66, 88, 55, 22, 0, 35, RED_LFO_TGT_CHOR,
     {{0, H, H, 4, 2, H, H, 5}, {0, H, 2, H, 4, H, 6, H}, {7, H, 5, H, 4, H, 2, H}, {0, R, 3, R, 2, R, 3, R}},
     {46, 9, 35, 2}, {0, 38, 0, 0}},
    /* 66: NEBULA (72 BPM, G LYD, Vast ambient space chords + slow shimmer) */
    {72.0f, 7, RED_SCALE_LYD, RED_PROG_EPIC,
     {2, 7, 12, 9}, {36, 58, 60, 34}, {94, 96, 94, 55}, {84, 88, 84, 52},
     58, 2, 0, (1u<<0)|(1u<<1)|(1u<<2), -12, 78, 94, 68, 12, 0, 48, RED_LFO_TGT_REV,
     {{0, H, H, H, 4, H, H, H}, {0, H, 4, H, 6, H, 2, H}, {9, H, 7, H, 6, H, 4, H}, {0, R, R, 3, R, R, 2, R}},
     {6, 10, 35, 20}, {46, 46, 47, 0}},

    /* ===== 12: LIVE (67..72 — Pure Strudel / Algorave Live-Coding Showcases!) ===== */
    /* 67: STRUDL (128 BPM, C MIN, Iconic Strudel poly-blocks: EUC + JUX + CHUNK + FILL) */
    {128.0f, 0, RED_SCALE_MIN, RED_PROG_OFF,
     {1, 0, 1, 0}, {70, 72, 72, 72}, {48, 48, 52, 44}, {90, 84, 82, 92},
     32, 1, 18, (1u<<1)|(1u<<2), 0, 28, 56, 22, 46, 2, 28, RED_LFO_TGT_FILT,
     {{0, 0, 4, 2, 0, 3, 5, 2}, {0, 2, 4, 5, 7, 5, 4, 2}, {7, 5, 4, 2, 4, 5, 7, 9}, {0, 2, 1, 2, 0, 2, 1, 3}},
     {41, 1, 13, 29}, {0, 25, 33, 0}},
    /* 68: ALGORV (142 BPM, A MIN, Full Algorave banger: CHUNK + PLY + ECHO + FILL!) */
    {142.0f, 9, RED_SCALE_MIN, RED_PROG_ANDALUS,
     {1, 8, 7, 3}, {78, 76, 80, 78}, {42, 44, 42, 40}, {94, 82, 82, 95},
     34, 0, 34, (1u<<1)|(1u<<2), 0, 24, 54, 20, 60, 3, 40, RED_LFO_TGT_PAN,
     {{0, 0, 7, 0, 3, 0, 5, 2}, {0, 4, 2, 7, 5, 2, 4, 0}, {9, 7, 5, 4, 7, 5, 2, 0}, {0, 2, 1, 3, 0, 2, 1, 3}},
     {25, 17, 36, 29}, {45, 0, 0, 25}},
    /* 69: TIDAL (134 BPM, D DOR, Classic TidalCycles ITER + PALIN + CHUNK showcase) */
    {134.0f, 2, RED_SCALE_DOR, RED_PROG_OFF,
     {4, 4, 2, 8}, {68, 74, 74, 72}, {48, 50, 52, 44}, {90, 84, 80, 90},
     36, 1, 14, (1u<<1)|(1u<<2), 0, 32, 62, 26, 42, 2, 32, RED_LFO_TGT_PAN,
     {{0, 2, 4, 0, 5, 4, 2, 0}, {0, 2, 4, 6, 4, 2, 5, 4}, {7, 6, 4, 2, 0, 2, 4, 6}, {0, 3, 1, 2, 0, 2, 3, 1}},
     {21, 22, 26, 3}, {0, 0, 0, 30}},
    /* 70: SONCPI (120 BPM, G MIN, Sonic Pi live_loop vibe: Prophecy + Prophet + Echo) */
    {120.0f, 7, RED_SCALE_MIN, RED_PROG_EPIC,
     {6, 1, 0, 0}, {64, 68, 72, 68}, {58, 60, 62, 48}, {90, 86, 82, 90},
     38, 1, 12, (1u<<1)|(1u<<2), 0, 40, 68, 36, 44, 1, 26, RED_LFO_TGT_FILT,
     {{0, H, 4, 2, 0, H, 5, 4}, {0, 2, 4, 7, 4, 2, 5, 4}, {7, H, 5, 4, 2, 4, 5, 7}, {0, 2, 1, 2, 0, 2, 1, 3}},
     {42, 33, 16, 29}, {0, 0, 0, 0}},
    /* 71: POLYRY (126 BPM, F PMAJ, Interlocking 5/8, 7/12, 3/8 & 5/16 polyrhythms!) */
    {126.0f, 5, RED_SCALE_PENTA_MAJ, RED_PROG_OFF,
     {3, 4, 2, 6}, {64, 74, 72, 70}, {50, 52, 54, 48}, {88, 86, 82, 90},
     30, 3, 6, (1u<<1)|(1u<<2), 0, 34, 62, 24, 34, 1, 28, RED_LFO_TGT_PAN,
     {{0, 2, 4, 2, 0, 4, 2, 5}, {0, 2, 4, 7, 5, 4, 2, 0}, {9, 7, 5, 4, 2, 4, 5, 7}, {0, 3, 2, 1, 0, 2, 3, 1}},
     {1, 3, 2, 4}, {0, 21, 33, 0}},
    /* 72: CANON (114 BPM, C MAJ, Generative Bach/Reich phase canon with OFF + WALK!) */
    {114.0f, 0, RED_SCALE_MAJ, RED_PROG_POP,
     {10, 2, 5, 14}, {56, 70, 66, 58}, {64, 68, 76, 46}, {86, 86, 82, 78},
     44, 1, 4, (1u<<1)|(1u<<2), 0, 50, 78, 38, 22, 0, 26, RED_LFO_TGT_REV,
     {{0, 2, 4, 2, 0, 4, 5, 4}, {0, 2, 4, 6, 7, 6, 4, 2}, {7, 5, 4, 2, 0, 2, 4, 5}, {0, R, 2, R, 1, R, 2, 3}},
     {21, 16, 15, 2}, {0, 33, 43, 0}},
};

void red_pack_load(uint8_t pack_idx) {
    pack_idx %= RED_NUM_PACKS;
    if (pack_idx == 0u) {
        /* 0 = INIT: reset to completely clean blank canvas */
        uint8_t keepLang = g_eng.lang;
        red_engine_init();
        g_eng.lang = keepLang;
        return;
    }
    const PackSpec &pk = kPacks[pack_idx - 1u];
    g_eng.activePack  = pack_idx;
    g_eng.bpm         = pk.bpm;
    g_eng.globalRoot  = pk.root;
    g_eng.globalScale = pk.scale;
    g_eng.progId      = pk.prog;

    static const uint8_t kLfoMap[5] = {1, 2, 3, 4, 6};
    g_eng.fx.dly_mix     = pk.dlyMix;
    g_eng.fx.dly_div     = (uint8_t)((pk.dlyDiv + 2u) % 8u);
    g_eng.fx.dj_filter   = pk.djFilt;
    g_eng.fx.crush_drive = pk.crush;
    g_eng.fx.send_mask   = pk.sendMask;
    g_eng.fx.rev_mix     = pk.revMix;
    g_eng.fx.rev_size    = pk.revSize;
    g_eng.fx.chorus      = pk.chorus;
    g_eng.fx.punch       = pk.punch;

    g_eng.lfo.rate_idx   = kLfoMap[pk.lfoRate % 5u];
    g_eng.lfo.wave       = (pack_idx == 32u || pack_idx == 35u || pack_idx == 48u) ? RED_LFO_SH : RED_LFO_SIN;
    g_eng.lfo.depth      = pk.lfoDepth;
    g_eng.lfo.target     = pk.lfoTgt;

    for (uint8_t t = 0; t < 4u; t++) {
        g_eng.tracks[t].voice      = (uint8_t)(pk.voice[t] % RED_NUM_VOICES);
        g_eng.tracks[t].tone       = pk.tone[t];
        g_eng.tracks[t].decay      = pk.decay[t];
        g_eng.tracks[t].level      = pk.level[t];
        g_eng.tracks[t].transpose  = 0;
        g_eng.tracks[t].hasPending = false;
    }
    /* Bank 2 voices complement Bank 1 per genre (preserving Classic/Math family!) */
    g_eng.tracks[4].voice = (uint8_t)((pk.voice[0] >= 8u) ? 8u + ((pk.voice[0] + 1u) % 8u) : ((pk.voice[0] + 7u) % 8u));
    g_eng.tracks[4].tone = 45; g_eng.tracks[4].decay = 75; g_eng.tracks[4].level = 72;
    g_eng.tracks[5].voice = (pk.voice[1] >= 8u) ? 12u : 7u; /* AddHv or PadWv */
    g_eng.tracks[5].tone = 55; g_eng.tracks[5].decay = 85; g_eng.tracks[5].level = 70;
    g_eng.tracks[6].voice = (uint8_t)((pk.voice[2] >= 8u) ? 8u + ((pk.voice[2] + 3u) % 8u) : ((pk.voice[2] + 4u) % 8u));
    g_eng.tracks[6].tone = 60; g_eng.tracks[6].decay = 75; g_eng.tracks[6].level = 68;
    g_eng.tracks[7].voice = (uint8_t)((pk.voice[3] >= 8u) ? 8u + ((pk.voice[3] + 2u) % 8u) : ((pk.voice[3] + 6u) % 8u));
    g_eng.tracks[7].tone = 65; g_eng.tracks[7].decay = 50; g_eng.tracks[7].level = 72;
    g_eng.fx.send_mask = (uint8_t)(pk.sendMask | (1u << 5) | (1u << 6));

    /* Populate Scene B (Main Groove) from PackSpec */
    red::SceneData &sB = g_eng.scenes[1];
    sB.muteMask = 0xF0u; /* T1-T4 active, T5-T8 layered ready */
    for (uint8_t t = 0; t < 4u; t++) {
        red::GridSlot g[8];
        for (uint32_t i = 0; i < 8u; i++) {
            int8_t v = pk.pat[t][i];
            if (v == R)      g[i] = red::mkSlot(RED_NODE_REST);
            else if (v == H) g[i] = red::mkSlot(RED_NODE_HOLD);
            else             g[i] = red::mkSlot(RED_NODE_NOTE, v, t != 3u);
        }
        red::buildCompressedTree(sB.trees[t], g, 8, 1.0f);
        sB.cyclesIdx[t] = 2; /* 1.0 cycle */
        for (uint8_t b = 0; b < RED_NUM_BLOCKS; b++) red::blockInit(sB.blocks[t][b], RED_BLK_NONE);
        if (pk.blk0[t] > 0 && pk.blk0[t] < RED_NUM_SNIPPETS) {
            const red::SnippetDef &sn = red::kSnippets[pk.blk0[t]];
            sB.blocks[t][0].type = sn.blk_type;
            for (int j = 0; j < 4; j++) sB.blocks[t][0].p[j] = sn.p[j];
        }
        if (pk.blk1[t] > 0 && pk.blk1[t] < RED_NUM_SNIPPETS) {
            const red::SnippetDef &sn = red::kSnippets[pk.blk1[t]];
            sB.blocks[t][1].type = sn.blk_type;
            for (int j = 0; j < 4; j++) sB.blocks[t][1].p[j] = sn.p[j];
        }
    }
    /* Populate Bank 2 layers (T5 SUB, T6 PAD, T7 SYN, T8 PRC) so Scene D/G hit with all 8 tracks */
    {
        red::GridSlot g[4] = { red::mkSlot(RED_NODE_NOTE, 0), red::mkSlot(RED_NODE_HOLD), red::mkSlot(RED_NODE_NOTE, 4), red::mkSlot(RED_NODE_HOLD) };
        red::buildCompressedTree(sB.trees[4], g, 4, 2.0f); sB.cyclesIdx[4] = 3; /* 2.0 cycles */
        red::GridSlot gp[4] = { red::mkSlot(RED_NODE_NOTE, 0), red::mkSlot(RED_NODE_HOLD), red::mkSlot(RED_NODE_NOTE, 2), red::mkSlot(RED_NODE_HOLD) };
        red::buildCompressedTree(sB.trees[5], gp, 4, 2.0f); sB.cyclesIdx[5] = 3; /* 2.0 cycles */
        red::GridSlot gs[8] = {
            red::mkSlot(RED_NODE_REST), red::mkSlot(RED_NODE_NOTE, 9), red::mkSlot(RED_NODE_REST), red::mkSlot(RED_NODE_NOTE, 7),
            red::mkSlot(RED_NODE_REST), red::mkSlot(RED_NODE_NOTE, 4), red::mkSlot(RED_NODE_NOTE, 5), red::mkSlot(RED_NODE_REST)
        };
        red::buildCompressedTree(sB.trees[6], gs, 8, 1.0f); sB.cyclesIdx[6] = 2;
        red::GridSlot gd[8] = {
            red::mkSlot(RED_NODE_NOTE, 2, false), red::mkSlot(RED_NODE_NOTE, 3, false), red::mkSlot(RED_NODE_REST), red::mkSlot(RED_NODE_NOTE, 2, false),
            red::mkSlot(RED_NODE_NOTE, 3, false), red::mkSlot(RED_NODE_REST), red::mkSlot(RED_NODE_NOTE, 2, false), red::mkSlot(RED_NODE_NOTE, 3, false)
        };
        red::buildCompressedTree(sB.trees[7], gd, 8, 1.0f); sB.cyclesIdx[7] = 2;
        for (uint8_t t = 4; t < 8u; t++) {
            for (uint8_t b = 0; b < RED_NUM_BLOCKS; b++) red::blockInit(sB.blocks[t][b], RED_BLK_NONE);
        }
        red::blockInit(sB.blocks[6][0], RED_BLK_EUC); sB.blocks[6][0].p[0] = 3; sB.blocks[6][0].p[1] = 8;
        red::blockInit(sB.blocks[7][0], RED_BLK_DEGRADE); sB.blocks[7][0].p[2] = 15; sB.blocks[7][0].p[3] = 25;
    }
    /* Derive all 8 Scenes (A..H) coherently:
     * A: Intro, B: Groove, C: Break, D: Drop, E: Rhythm, F: Melo, G: Peak, H: Outro */
    red::copyScene(g_eng.scenes[0], sB);
    g_eng.scenes[0].muteMask = (uint8_t)~((1u << 0) | (1u << 3) | (1u << 5));

    red::copyScene(g_eng.scenes[2], sB);
    g_eng.scenes[2].muteMask = (uint8_t)~((1u << 1) | (1u << 2) | (1u << 5) | (1u << 6));

    red::copyScene(g_eng.scenes[3], sB);
    g_eng.scenes[3].muteMask = 0x00u; /* Drop: all 8 tracks! */
    red::blockInit(g_eng.scenes[3].blocks[2][2], RED_BLK_EVERY);
    g_eng.scenes[3].blocks[2][2].p[0] = 2;
    g_eng.scenes[3].blocks[2][2].p[1] = red::EVERY_OCTP;

    red::copyScene(g_eng.scenes[4], sB);
    g_eng.scenes[4].muteMask = (uint8_t)~((1u << 0) | (1u << 3) | (1u << 4) | (1u << 7)); /* E: Rhythm */

    red::copyScene(g_eng.scenes[5], sB);
    g_eng.scenes[5].muteMask = (uint8_t)~((1u << 1) | (1u << 2) | (1u << 4) | (1u << 5) | (1u << 6)); /* F: Melo */

    red::copyScene(g_eng.scenes[6], sB);
    g_eng.scenes[6].muteMask = 0x00u; /* G: Peak (all 8 + double-time drums & shimmer lead) */
    red::blockInit(g_eng.scenes[6].blocks[3][2], RED_BLK_EVERY);
    g_eng.scenes[6].blocks[3][2].p[0] = 4;
    g_eng.scenes[6].blocks[3][2].p[1] = red::EVERY_FAST2;
    red::blockInit(g_eng.scenes[6].blocks[2][2], RED_BLK_JUX);
    g_eng.scenes[6].blocks[2][2].p[0] = red::JUX_OCTP;
    g_eng.scenes[6].blocks[2][2].p[1] = 70;

    red::copyScene(g_eng.scenes[7], sB);
    g_eng.scenes[7].muteMask = (uint8_t)~((1u << 1) | (1u << 4) | (1u << 5)); /* H: Outro */

    g_eng.activeScene  = 1;
    g_eng.pendingScene = -1;
}

uint8_t     red_pack_get_active(void)        { return g_eng.activePack; }
const char *red_pack_name(uint8_t pack_idx)  { return red::kPackNames[pack_idx % RED_NUM_PACKS]; }
uint8_t     red_pack_cat(uint8_t pack_idx) {
    pack_idx %= RED_NUM_PACKS;
    if (pack_idx == 0u) return 0u;
    return (uint8_t)(1u + ((pack_idx - 1u) / 6u));
}
const char *red_pack_cat_name(uint8_t cat_idx) { return red::kPackCatNames[cat_idx % RED_NUM_PACK_CATS]; }
uint8_t     red_pack_first_in_cat(uint8_t cat_idx) {
    cat_idx %= RED_NUM_PACK_CATS;
    return (cat_idx == 0u) ? 0u : (uint8_t)(1u + (cat_idx - 1u) * 6u);
}

const char *red_snippet_code(uint8_t idx) {
    return red::kSnippets[idx % RED_NUM_SNIPPETS].code;
}
const char *red_snippet_desc(uint8_t idx, uint8_t lang) {
    const red::SnippetDef &sn = red::kSnippets[idx % RED_NUM_SNIPPETS];
    return lang ? sn.desc_fr : sn.desc_en;
}
uint8_t red_snippet_cat(uint8_t idx) {
    return red::kSnippets[idx % RED_NUM_SNIPPETS].cat;
}
const char *red_snippet_cat_name(uint8_t cat_idx) {
    return red::kSnipCatNames[cat_idx % RED_NUM_SNIP_CATS];
}
uint8_t red_snippet_first_in_cat(uint8_t cat_idx) {
    return (uint8_t)(1u + (cat_idx % RED_NUM_SNIP_CATS) * 4u);
}
void red_snippet_apply(uint8_t trk, uint8_t slot, uint8_t idx) {
    if (trk >= RED_NUM_TRACKS || slot >= RED_NUM_BLOCKS) return;
    const red::SnippetDef &sn = red::kSnippets[idx % RED_NUM_SNIPPETS];
    red::Block &blk = red::curScene().blocks[trk][slot];
    blk.type = sn.blk_type;
    for (int j = 0; j < 4; j++) blk.p[j] = sn.p[j];
    red::blockClamp(blk);
}

/* ---- FX & LFO ---- */
void red_fx_adjust(uint8_t k, int32_t delta) {
    auto clamp100 = [](int v) -> uint8_t { return (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); };
    if (k == 0)      g_eng.fx.dly_mix     = clamp100((int)g_eng.fx.dly_mix + delta * 5);
    else if (k == 1) { int v = (int)g_eng.fx.dly_div + delta; g_eng.fx.dly_div = (uint8_t)(v < 0 ? 0 : v > 7 ? 7 : v); }
    else if (k == 2) { int v = (int)g_eng.fx.dj_filter + delta * 5; g_eng.fx.dj_filter = (int8_t)(v < -100 ? -100 : v > 100 ? 100 : v); }
    else if (k == 3) g_eng.fx.crush_drive = clamp100((int)g_eng.fx.crush_drive + delta * 5);
    else if (k == 4) g_eng.fx.rev_mix     = clamp100((int)g_eng.fx.rev_mix + delta * 5);
    else if (k == 5) g_eng.fx.rev_size    = clamp100((int)g_eng.fx.rev_size + delta * 5);
    else if (k == 6) g_eng.fx.chorus      = clamp100((int)g_eng.fx.chorus + delta * 5);
    else if (k == 7) g_eng.fx.punch       = clamp100((int)g_eng.fx.punch + delta * 5);
}
void red_fx_toggle_send(uint8_t trk) {
    if (trk < RED_NUM_TRACKS) g_eng.fx.send_mask ^= (uint8_t)(1u << trk);
}
void red_fx_get(red_fx_cfg_t *out) { if (out) *out = g_eng.fx; }
const char *red_fx_div_name(uint8_t d) { return red::kDlyDivNames[d % 8u]; }

void red_lfo_adjust(uint8_t k, int32_t delta) {
    if (k == 0) {
        int v = (int)g_eng.lfo.rate_idx + delta;
        g_eng.lfo.rate_idx = (uint8_t)(v < 0 ? 0 : v > 7 ? 7 : v);
    } else if (k == 1) {
        int v = ((int)g_eng.lfo.wave + delta) % (int)RED_LFO_WAVE_COUNT;
        if (v < 0) v += (int)RED_LFO_WAVE_COUNT;
        g_eng.lfo.wave = (uint8_t)v;
    } else if (k == 2) {
        int v = (int)g_eng.lfo.depth + delta * 5;
        g_eng.lfo.depth = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v);
    } else if (k == 3) {
        int v = ((int)g_eng.lfo.target + delta) % (int)RED_LFO_TGT_COUNT;
        if (v < 0) v += (int)RED_LFO_TGT_COUNT;
        g_eng.lfo.target = (uint8_t)v;
    }
}
void        red_lfo_get(red_lfo_cfg_t *out)    { if (out) *out = g_eng.lfo; }
float       red_lfo_value(void)                { return g_eng.lfoVal; }
const char *red_lfo_rate_name(uint8_t idx)     { return red::kLfoRateNames[idx % 8u]; }
const char *red_lfo_wave_name(uint8_t w)       { return red::kLfoWaveNames[w % RED_LFO_WAVE_COUNT]; }
const char *red_lfo_target_name(uint8_t tgt)   { return red::kLfoTgtNames[tgt % RED_LFO_TGT_COUNT]; }

/* ---- Blocks ---- */
uint8_t red_block_get_type(uint8_t trk, uint8_t slot) {
    if (trk >= RED_NUM_TRACKS || slot >= RED_NUM_BLOCKS) return RED_BLK_NONE;
    return red::curScene().blocks[trk][slot].type;
}
uint8_t red_track_active_block_count(uint8_t trk) {
    if (trk >= RED_NUM_TRACKS) return 0u;
    const red::SceneData &sc = red::curScene();
    uint8_t last = 0u;
    for (uint8_t b = 0u; b < RED_NUM_BLOCKS; b++) {
        if (sc.blocks[trk][b].type != RED_BLK_NONE) last = (uint8_t)(b + 1u);
    }
    return last;
}
void red_block_set_type(uint8_t trk, uint8_t slot, uint8_t type) {
    if (trk >= RED_NUM_TRACKS || slot >= RED_NUM_BLOCKS) return;
    red::blockInit(red::curScene().blocks[trk][slot], (red_block_type_t)(type % RED_BLK_COUNT));
}
void red_block_adjust_param(uint8_t trk, uint8_t slot, uint8_t k, int32_t delta) {
    if (trk >= RED_NUM_TRACKS || slot >= RED_NUM_BLOCKS) return;
    red::blockAdjust(red::curScene().blocks[trk][slot], k, delta);
}
int16_t red_block_get_param(uint8_t trk, uint8_t slot, uint8_t k) {
    if (trk >= RED_NUM_TRACKS || slot >= RED_NUM_BLOCKS || k >= 4u) return 0;
    return red::curScene().blocks[trk][slot].p[k];
}
const char *red_block_type_name(uint8_t type) { return red::blockTypeName(type); }
const char *red_block_param_label(uint8_t trk, uint8_t slot, uint8_t k) {
    if (trk >= RED_NUM_TRACKS || slot >= RED_NUM_BLOCKS) return "---";
    return red::blockParamLabel(red::curScene().blocks[trk][slot].type, k);
}
void red_block_format_param(uint8_t trk, uint8_t slot, uint8_t k, char *out, uint32_t cap) {
    if (trk >= RED_NUM_TRACKS || slot >= RED_NUM_BLOCKS) { if (out && cap) out[0] = '\0'; return; }
    red::blockFormatParam(red::curScene().blocks[trk][slot], k, out, cap);
}

/* ---- One-Liner & Global Strudel/Sonic Pi Code Formatters ---- */
void red_track_format_line(uint8_t trk, char *out, uint32_t cap,
                           uint16_t *hl_start, uint16_t *hl_end) {
    if (trk >= RED_NUM_TRACKS || !out || cap == 0) return;
    const red::SceneData &sc = red::curScene();
    const red::TrackRuntime &rt = g_eng.tracks[trk];
    uint32_t pos = red::formatOneLiner(sc.trees[trk], out, cap, rt.isDrum,
                                       rt.activeLeaf, hl_start, hl_end);
    for (uint32_t b = 0; b < RED_NUM_BLOCKS; b++) {
        if (sc.blocks[trk][b].type == RED_BLK_NONE) continue;
        char tag[24];
        red::blockFormatTag(sc.blocks[trk][b], tag, sizeof(tag));
        if (tag[0] && pos + 4u < cap) {
            out[pos++] = ' '; out[pos++] = '|'; out[pos++] = ' ';
            for (const char *s = tag; *s && pos + 1u < cap; s++) out[pos++] = *s;
        }
    }
    out[pos] = '\0';
}

void red_track_format_code(uint8_t trk, char *out, uint32_t cap,
                           uint16_t *hl_start, uint16_t *hl_end) {
    if (trk >= RED_NUM_TRACKS || !out || cap == 0) return;
    static const char *const PFX[8] = {
        "bas(\"", "plk(\"", "led(\"", "drm(\"",
        "sub(\"", "pad(\"", "syn(\"", "prc(\""
    };
    const red::SceneData &sc = red::curScene();
    const red::TrackRuntime &rt = g_eng.tracks[trk];
    char *end = out + cap - 1;
    char *p = red::cpyS(out, end, PFX[trk]);
    uint16_t pfxLen = (uint16_t)(p - out);

    uint16_t s0 = 0, s1 = 0;
    uint32_t rem = (uint32_t)(end - p);
    uint32_t n = red::formatOneLiner(sc.trees[trk], p, rem, rt.isDrum, rt.activeLeaf, &s0, &s1);
    p += n;
    if (hl_start) *hl_start = (s1 > s0) ? (uint16_t)(pfxLen + s0) : 0u;
    if (hl_end)   *hl_end   = (s1 > s0) ? (uint16_t)(pfxLen + s1) : 0u;
    p = red::cpyS(p, end, "\")");

    for (uint32_t b = 0; b < RED_NUM_BLOCKS; b++) {
        const red::Block &blk = sc.blocks[trk][b];
        if (blk.type == RED_BLK_EUC) {
            p = red::cpyS(p, end, ".euc(");
            p = red::cpyI(p, end, blk.p[0]);
            p = red::cpyS(p, end, ",");
            p = red::cpyI(p, end, blk.p[1]);
            p = red::cpyS(p, end, ")");
        } else if (blk.type == RED_BLK_SCALE) {
            p = red::cpyS(p, end, ".scl(");
            p = red::cpyS(p, end, RED_SCALES[blk.p[0] % RED_SCALE_COUNT].name);
            p = red::cpyS(p, end, ")");
        } else if (blk.type == RED_BLK_EVERY) {
            static const char *const A[red::EVERY_COUNT] = {
                "rev", "f2", "f3", "f4", "slw", "o+", "o-", "mut", "pal", "itr"
            };
            p = red::cpyS(p, end, ".ev(");
            p = red::cpyI(p, end, blk.p[0]);
            p = red::cpyS(p, end, ",");
            p = red::cpyS(p, end, A[blk.p[1] % red::EVERY_COUNT]);
            p = red::cpyS(p, end, ")");
        } else if (blk.type == RED_BLK_DEGRADE) {
            if (blk.p[0] > 4) {
                static const char *const FS[6] = {"1.5", "2", "3", "4", "6", "8"};
                p = red::cpyS(p, end, ".fast(");
                p = red::cpyS(p, end, FS[(blk.p[0] - 5) % 6]);
                p = red::cpyS(p, end, ")");
            } else if (blk.p[0] < 4) {
                static const char *const SS[4] = {"4", "3", "2", "1.3"};
                p = red::cpyS(p, end, ".slow(");
                p = red::cpyS(p, end, SS[blk.p[0] % 4]);
                p = red::cpyS(p, end, ")");
            } else if (blk.p[1]) {
                p = red::cpyS(p, end, ".rev()");
            } else {
                p = red::cpyS(p, end, ".deg(");
                p = red::cpyI(p, end, blk.p[2]);
                p = red::cpyS(p, end, ")");
            }
        } else if (blk.type == RED_BLK_JUX) {
            static const char *const JA[red::JUX_COUNT] = {
                "oct+", "oct-", "5th", "3rd", "7th", "2oct", "rev", "f2", "f3", "slw"
            };
            p = red::cpyS(p, end, blk.p[2] ? ".off(" : ".jux(");
            p = red::cpyS(p, end, JA[blk.p[0] % red::JUX_COUNT]);
            p = red::cpyS(p, end, ")");
        } else if (blk.type == RED_BLK_PLY) {
            static const char *const RP[8] = {"2", "3", "4", "5", "6", "8", "12", "16"};
            p = red::cpyS(p, end, blk.p[1] > 0 ? ".stut(" : ".ply(");
            p = red::cpyS(p, end, RP[blk.p[0] % 8]);
            p = red::cpyS(p, end, ")");
        } else if (blk.type == RED_BLK_CHORD) {
            static const char *const CV[red::CHORD_COUNT] = {
                "5", "tri", "7", "9", "11", "sus2", "sus4", "oct", "drp"
            };
            p = red::cpyS(p, end, ".chd(");
            p = red::cpyS(p, end, CV[blk.p[0] % red::CHORD_COUNT]);
            p = red::cpyS(p, end, ")");
        } else if (blk.type == RED_BLK_ITER) {
            static const char *const IS[8] = {"2", "3", "4", "5", "6", "8", "12", "16"};
            if (blk.p[0] == red::ITER_SHIFT) {
                p = red::cpyS(p, end, ".iter(");
                p = red::cpyS(p, end, IS[blk.p[1] % 8]);
                p = red::cpyS(p, end, ")");
            } else if (blk.p[0] == red::ITER_BACK) {
                p = red::cpyS(p, end, ".ibk(");
                p = red::cpyS(p, end, IS[blk.p[1] % 8]);
                p = red::cpyS(p, end, ")");
            } else {
                static const char *const IM[red::ITER_COUNT] = {".iter()", ".pal()", ".shuf()", ".mir()", ".ibk()"};
                p = red::cpyS(p, end, IM[blk.p[0] % red::ITER_COUNT]);
            }
        } else if (blk.type == RED_BLK_CHUNK) {
            static const char *const CD[6] = {"2", "3", "4", "6", "8", "16"};
            static const char *const CA[red::CHUNK_COUNT] = {"rev", "o+", "o-", "5th", "f2", "mut", "acc", "p2"};
            p = red::cpyS(p, end, ".chk(");
            p = red::cpyS(p, end, CD[blk.p[0] % 6]);
            p = red::cpyS(p, end, ",");
            p = red::cpyS(p, end, CA[blk.p[1] % red::CHUNK_COUNT]);
            p = red::cpyS(p, end, ")");
        } else if (blk.type == RED_BLK_FILL) {
            static const char *const FB[6] = {"2", "4", "6", "8", "12", "16"};
            static const char *const FA[red::FILL_COUNT] = {"r2", "r4", "snr", "o+", "rev", "drp", "ris", "glc"};
            p = red::cpyS(p, end, ".fil(");
            p = red::cpyS(p, end, FB[blk.p[0] % 6]);
            p = red::cpyS(p, end, ",");
            p = red::cpyS(p, end, FA[blk.p[2] % red::FILL_COUNT]);
            p = red::cpyS(p, end, ")");
        } else if (blk.type == RED_BLK_ECHO) {
            static const char *const ED[8] = {"1/32", "1/16", "1/12", "1/8", "3/16", "1/4", "1/3", "1/2"};
            p = red::cpyS(p, end, ".ech(");
            p = red::cpyI(p, end, blk.p[0]);
            p = red::cpyS(p, end, ",");
            p = red::cpyS(p, end, ED[blk.p[1] % 8]);
            p = red::cpyS(p, end, ")");
        } else if (blk.type == RED_BLK_ARP) {
            static const char *const AM[red::ARPBLK_COUNT] = {"up", "dn", "ud", "cnv", "div", "rnd", "oct"};
            p = red::cpyS(p, end, ".arp(");
            p = red::cpyS(p, end, AM[blk.p[0] % red::ARPBLK_COUNT]);
            p = red::cpyS(p, end, ")");
        } else if (blk.type == RED_BLK_MASK) {
            static const char *const MP[12] = {"4/4", "off", "trs", "clv", "rmb", "snc", "bk1", "bk2", "hl1", "hl2", "trp", "spr"};
            p = red::cpyS(p, end, blk.p[3] ? ".imsk(" : ".msk(");
            p = red::cpyS(p, end, MP[blk.p[0] % 12]);
            p = red::cpyS(p, end, ")");
        } else if (blk.type == RED_BLK_ADD) {
            static const char *const AS[12] = {"up3", "epc", "min", "pop", "oc8", "wlk", "5th", "and", "as7", "neo", "dp8", "pnt"};
            p = red::cpyS(p, end, ".add(");
            p = red::cpyS(p, end, AS[blk.p[0] % 12]);
            p = red::cpyS(p, end, ")");
        } else if (blk.type == RED_BLK_WALK) {
            p = red::cpyS(p, end, ".wlk(");
            if (blk.p[0] == 0) p = red::cpyS(p, end, "lck");
            else p = red::cpyI(p, end, blk.p[0]);
            p = red::cpyS(p, end, ")");
        } else if (blk.type == RED_BLK_GATE) {
            static const char *const GT[9] = {".15", ".25", ".4", ".6", "1", "1.3", "1.6", "2", "3"};
            static const char *const GD[red::GDYN_COUNT] = {"flt", "crs", "dec", "dwn", "off", "rnd"};
            if (blk.p[1] != red::GDYN_FLAT) {
                p = red::cpyS(p, end, ".dyn(");
                p = red::cpyS(p, end, GD[blk.p[1] % red::GDYN_COUNT]);
                p = red::cpyS(p, end, ")");
            } else {
                p = red::cpyS(p, end, ".gat(");
                p = red::cpyS(p, end, GT[blk.p[0] % 9]);
                p = red::cpyS(p, end, ")");
            }
        }
    }
    if ((g_eng.fx.send_mask >> trk) & 1u) {
        if (g_eng.fx.dly_mix > 0) p = red::cpyS(p, end, ".dly()");
    }
}

void red_format_global_chain(char *out, uint32_t cap) {
    if (!out || cap == 0) return;
    char *p = out, *end = out + cap - 1;
    p = red::cpyS(p, end, "fx: ");
    if (g_eng.progId != RED_PROG_OFF) {
        p = red::cpyS(p, end, red::kProgNames[g_eng.progId % RED_PROG_COUNT]);
    } else {
        p = red::cpyS(p, end, RED_NOTE_NAMES[g_eng.globalRoot % 12u]);
        p = red::cpyS(p, end, " ");
        p = red::cpyS(p, end, RED_SCALES[g_eng.globalScale % RED_SCALE_COUNT].name);
    }
    if (g_eng.fx.dly_mix > 0) {
        p = red::cpyS(p, end, " .dly(");
        p = red::cpyS(p, end, red::kDlyDivNames[g_eng.fx.dly_div % 8u]);
        p = red::cpyS(p, end, ")");
    }
    if (g_eng.fx.rev_mix > 0) p = red::cpyS(p, end, " .rev");
    if (g_eng.fx.chorus > 0)  p = red::cpyS(p, end, " .chr");
    if (g_eng.fx.dj_filter != 0) {
        p = red::cpyS(p, end, g_eng.fx.dj_filter < 0 ? " .lpf" : " .hpf");
    }
    if (g_eng.lfo.depth > 0) {
        p = red::cpyS(p, end, " .lfo(");
        p = red::cpyS(p, end, red::kLfoTgtNames[g_eng.lfo.target % RED_LFO_TGT_COUNT]);
        p = red::cpyS(p, end, ")");
    }
}

/* ---- ARP Pattern Generator ---- */
void red_arp_open(uint8_t trk) {
    if (trk >= RED_NUM_TRACKS) return;
    g_eng.arp.track = trk;
    if ((trk & 3u) == 0u) g_eng.arp.style = RED_ARP_BASS;
    else if ((trk & 3u) == 3u) g_eng.arp.style = RED_ARP_BRK;
    red::arpRebuildPreview();
}
void red_arp_adjust(uint8_t k, int32_t delta) {
    red::ArpGen &a = g_eng.arp;
    if (k == 0) {
        int v = ((int)a.style + delta) % (int)RED_ARP_COUNT;
        if (v < 0) v += (int)RED_ARP_COUNT;
        a.style = (uint8_t)v;
    } else if (k == 1) {
        int v = (int)a.density + delta;
        a.density = (uint8_t)(v < 1 ? 1 : v > 16 ? 16 : v);
    } else if (k == 2) {
        int v = (int)a.range + delta;
        a.range = (uint8_t)(v < 1 ? 1 : v > 3 ? 3 : v);
    } else if (k == 3) {
        int v = ((int)a.seed + delta) % 64;
        if (v < 0) v += 64;
        a.seed = (uint8_t)v;
    }
    red::arpRebuildPreview();
}
void red_arp_commit(void) {
    red::ArpGen &a = g_eng.arp;
    if (a.track >= RED_NUM_TRACKS) return;
    red::arpRebuildPreview();
    if (g_eng.playing) {
        g_eng.tracks[a.track].pendingTree.copyFrom(a.previewTree);
        g_eng.tracks[a.track].pendingCyclesIdx = 2; /* 1.0 cycle */
        g_eng.tracks[a.track].hasPending = true;
    } else {
        red::curScene().trees[a.track].copyFrom(a.previewTree);
        red::curScene().cyclesIdx[a.track] = 2; /* 1.0 cycle */
        g_eng.tracks[a.track].hasPending = false;
    }
}
void red_arp_get(red_arp_cfg_t *out) {
    if (!out) return;
    out->track   = g_eng.arp.track;
    out->style   = g_eng.arp.style;
    out->density = g_eng.arp.density;
    out->range   = g_eng.arp.range;
    out->seed    = g_eng.arp.seed;
}
void red_arp_format_preview(char *out, uint32_t cap) {
    if (!out || cap == 0) return;
    red::formatOneLiner(g_eng.arp.previewTree, out, cap, (g_eng.arp.track & 3u) == 3u);
}
const char *red_arp_style_name(uint8_t s) { return red::kArpStyleNames[s % RED_ARP_COUNT]; }

/* ---- In-Place Step Note Editor (EDIT 2/3: unpacks existing track PatternTree to 8/16 steps!) ---- */
void red_stepedit_sync(uint8_t trk) {
    if (trk >= RED_NUM_TRACKS) return;
    g_eng.stepEditTrack = trk;
    const red::PatternTree &tree = red::curScene().trees[trk];
    bool isDrum = g_eng.tracks[trk].isDrum;
    uint8_t len = 8u;
    g_eng.stepEditLen = len;
    if (tree.isEmpty()) {
        for (uint8_t i = 0; i < len; i++) g_eng.stepEdit[i] = red::mkSlot(RED_NODE_REST, 0, !isDrum);
        return;
    }
    uint8_t prevLeaf = RED_NO_NODE;
    for (uint8_t i = 0; i < len; i++) {
        float p0 = (float)i / (float)len;
        float p1 = (float)(i + 1u) / (float)len;
        red::EvalEvent ev[2];
        uint8_t leaf = RED_NO_NODE;
        uint32_t n = tree.evaluate(p0, p1 - 0.001f, true, ev, 2, &leaf);
        if (n > 0u) {
            int8_t val = ev[0].value;
            if (!isDrum && !(ev[0].flags & RED_NODE_FLAG_REL)) {
                val = red_midi_to_scale_degree(val, g_eng.globalRoot, g_eng.globalScale, red::kTrackOct[trk]);
            }
            g_eng.stepEdit[i] = red::GridSlot{RED_NODE_NOTE, val, ev[0].velocity,
                                              isDrum ? (uint8_t)0 : (uint8_t)RED_NODE_FLAG_REL};
            prevLeaf = ev[0].nodeIdx;
        } else if (leaf != RED_NO_NODE && leaf == prevLeaf && tree.node(leaf).type == RED_NODE_NOTE) {
            g_eng.stepEdit[i] = red::mkSlot(RED_NODE_HOLD, 0, !isDrum);
        } else {
            g_eng.stepEdit[i] = red::mkSlot(RED_NODE_REST, 0, !isDrum);
            prevLeaf = RED_NO_NODE;
        }
    }
}
uint8_t red_stepedit_len(void) { return g_eng.stepEditLen ? g_eng.stepEditLen : 8u; }
void red_stepedit_get(uint8_t pos, uint8_t *out_type, int8_t *out_val, uint8_t *out_vel) {
    uint8_t len = red_stepedit_len();
    const red::GridSlot &s = g_eng.stepEdit[pos % len];
    if (out_type) *out_type = s.type;
    if (out_val)  *out_val  = s.value;
    if (out_vel)  *out_vel  = s.velocity;
}
static int8_t stepeditCommitAndAudition(uint8_t trk, uint8_t pos) {
    red::SceneData &sc = red::curScene();
    uint8_t len = red_stepedit_len();
    red::buildCompressedTree(sc.trees[trk], g_eng.stepEdit, len, red::kCycleLens[sc.cyclesIdx[trk] % 6u]);
    const red::GridSlot &s = g_eng.stepEdit[pos % len];
    if (s.type != RED_NODE_NOTE) return -1;
    if (g_eng.tracks[trk].isDrum) return (int8_t)(53 + (s.value & 3));
    return red_scale_degree_to_midi(s.value, g_eng.globalRoot, g_eng.globalScale, red::kTrackOct[trk]);
}
int8_t red_stepedit_adjust(uint8_t trk, uint8_t pos, uint8_t k, int32_t delta) {
    if (trk >= RED_NUM_TRACKS) return -1;
    if (g_eng.stepEditTrack != trk || g_eng.stepEditLen == 0u) red_stepedit_sync(trk);
    uint8_t len = red_stepedit_len();
    pos %= len;
    red::GridSlot &s = g_eng.stepEdit[pos];
    bool isDrum = g_eng.tracks[trk].isDrum;
    if (k == 1u) { /* K2: Note value */
        if (s.type != RED_NODE_NOTE) {
            s.type = RED_NODE_NOTE;
            s.value = 0;
            s.velocity = 105;
            s.flags = isDrum ? 0u : (uint8_t)RED_NODE_FLAG_REL;
        } else if (isDrum) {
            int d = ((int)s.value + delta) % 4; if (d < 0) d += 4;
            s.value = (int8_t)d;
        } else {
            int v = (int)s.value + delta;
            if (v < -7) v = -7;
            if (v > 14) v = 14;
            s.value = (int8_t)v;
        }
    } else if (k == 2u) { /* K3: Type (NOTE / REST ~ / HOLD _) */
        static const uint8_t kTypes[3] = {RED_NODE_NOTE, RED_NODE_REST, RED_NODE_HOLD};
        int idx = (s.type == RED_NODE_NOTE) ? 0 : (s.type == RED_NODE_REST) ? 1 : 2;
        idx = (idx + (delta > 0 ? 1 : 2)) % 3;
        s.type = kTypes[idx];
        if (s.type == RED_NODE_NOTE && s.velocity < 30u) s.velocity = 105u;
        s.flags = isDrum ? 0u : (uint8_t)RED_NODE_FLAG_REL;
    } else if (k == 3u) { /* K4: Velocity */
        int v = (int)s.velocity + delta * 5;
        if (v < 30) v = 30;
        if (v > 127) v = 127;
        s.velocity = (uint8_t)v;
    }
    return stepeditCommitAndAudition(trk, pos);
}
int8_t red_stepedit_set_note(uint8_t trk, uint8_t pos, int8_t deg_or_drum) {
    if (trk >= RED_NUM_TRACKS) return -1;
    if (g_eng.stepEditTrack != trk || g_eng.stepEditLen == 0u) red_stepedit_sync(trk);
    uint8_t len = red_stepedit_len();
    pos %= len;
    bool isDrum = g_eng.tracks[trk].isDrum;
    g_eng.stepEdit[pos] = red::GridSlot{RED_NODE_NOTE, isDrum ? (int8_t)(deg_or_drum & 3) : deg_or_drum,
                                        108u, isDrum ? (uint8_t)0 : (uint8_t)RED_NODE_FLAG_REL};
    return stepeditCommitAndAudition(trk, pos);
}

/* ---- Draft Editor ("Piano -> Code") ---- */
void red_draft_begin(uint8_t trk, uint8_t mode) {
    if (trk >= RED_NUM_TRACKS) return;
    red::DraftEditor &d = g_eng.draft;
    d.mode         = mode;
    d.track        = trk;
    d.gridIdx      = 1;
    d.cyclesIdx    = 2; /* 1.0 cycle */
    d.relativeMode = g_eng.tracks[trk].isDrum ? 0 : 1;
    d.legatoPct    = 25;
    d.stepCount    = 0;
    d.rawCount     = 0;
    for (uint32_t i = 0; i < RED_MAX_GRID_SLOTS; i++) {
        d.stepGrid[i]  = red::mkSlot(RED_NODE_REST);
        d.quantGrid[i] = red::mkSlot(RED_NODE_REST);
    }
    red::draftRebuildPreview();
}
void red_draft_cancel(void) { g_eng.draft.mode = 0; }
void red_draft_commit(void) {
    red::DraftEditor &d = g_eng.draft;
    if (d.mode == 0 || d.track >= RED_NUM_TRACKS) return;
    red::draftRebuildPreview();
    if (g_eng.playing) {
        g_eng.tracks[d.track].pendingTree.copyFrom(d.previewTree);
        g_eng.tracks[d.track].pendingCyclesIdx = d.cyclesIdx;
        g_eng.tracks[d.track].hasPending = true;
    } else {
        red::curScene().trees[d.track].copyFrom(d.previewTree);
        red::curScene().cyclesIdx[d.track] = d.cyclesIdx;
        g_eng.tracks[d.track].hasPending = false;
    }
    d.mode = 0;
}
void red_draft_adjust_knob(uint8_t k, int32_t delta) {
    red::DraftEditor &d = g_eng.draft;
    if (d.mode == 0) return;
    if (k == 0) { int v = (int)d.gridIdx + delta; d.gridIdx = (uint8_t)(v < 0 ? 0 : v > 3 ? 3 : v); }
    else if (k == 1) { int v = (int)d.cyclesIdx + delta; d.cyclesIdx = (uint8_t)(v < 0 ? 0 : v > 5 ? 5 : v); }
    else if (k == 2) { d.relativeMode = (delta > 0) ? 1 : 0; }
    else if (k == 3) { int v = (int)d.legatoPct + delta * 10; d.legatoPct = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); }
    red::draftRebuildPreview();
}
void red_draft_step_note(int8_t midi_note, uint8_t vel) {
    red::DraftEditor &d = g_eng.draft;
    if (d.mode != 1) return;
    uint32_t gsz = red::kGridSizes[d.gridIdx % 4u];
    uint32_t pos = d.stepCount % gsz;
    int8_t val = midi_note;
    bool rel = (d.relativeMode != 0) && !g_eng.tracks[d.track].isDrum;
    if (rel) {
        val = red_midi_to_scale_degree(midi_note, g_eng.globalRoot,
                                       g_eng.globalScale, red::kTrackOct[d.track]);
    } else if (g_eng.tracks[d.track].isDrum) {
        val = (int8_t)((midi_note - 53) % 4);
        if (val < 0) val += 4;
    }
    d.stepGrid[pos] = red::GridSlot{RED_NODE_NOTE, val, vel, rel ? (uint8_t)RED_NODE_FLAG_REL : (uint8_t)0};
    d.stepCount = (d.stepCount < gsz) ? (uint8_t)(d.stepCount + 1u) : 1u;
    red::draftRebuildPreview();
}
void red_draft_step_rest(void) {
    red::DraftEditor &d = g_eng.draft;
    if (d.mode != 1) return;
    uint32_t gsz = red::kGridSizes[d.gridIdx % 4u];
    d.stepGrid[d.stepCount % gsz] = red::mkSlot(RED_NODE_REST);
    d.stepCount = (d.stepCount < gsz) ? (uint8_t)(d.stepCount + 1u) : 1u;
    red::draftRebuildPreview();
}
void red_draft_step_hold(void) {
    red::DraftEditor &d = g_eng.draft;
    if (d.mode != 1) return;
    uint32_t gsz = red::kGridSizes[d.gridIdx % 4u];
    d.stepGrid[d.stepCount % gsz] = red::mkSlot(RED_NODE_HOLD);
    d.stepCount = (d.stepCount < gsz) ? (uint8_t)(d.stepCount + 1u) : 1u;
    red::draftRebuildPreview();
}
void red_draft_step_undo(void) {
    red::DraftEditor &d = g_eng.draft;
    if (d.mode != 1 || d.stepCount == 0) return;
    d.stepCount--;
    d.stepGrid[d.stepCount] = red::mkSlot(RED_NODE_REST);
    red::draftRebuildPreview();
}
void red_draft_live_record(int8_t midi_note, uint8_t vel, float duration_cycles) {
    red::DraftEditor &d = g_eng.draft;
    if (d.mode != 2 || d.rawCount >= RED_MAX_RAW_EVENTS) return;
    float cyc = red::kCycleLens[d.cyclesIdx % 6u];
    float p = g_eng.phase + (float)(g_eng.cycle % (uint32_t)(cyc >= 1.0f ? cyc : 1.0f));
    while (p >= cyc) p -= cyc;
    red_raw_event_t &ev = d.rawEvents[d.rawCount++];
    ev.phase     = p;
    ev.midi_note = midi_note;
    ev.duration  = duration_cycles > 0.02f ? duration_cycles : 0.1f;
    ev.velocity  = vel;
    red::draftRebuildPreview();
}
void red_draft_live_undo(void) {
    red::DraftEditor &d = g_eng.draft;
    if (d.mode != 2 || d.rawCount == 0) return;
    d.rawCount--;
    red::draftRebuildPreview();
}
void red_draft_live_clear(void) {
    red::DraftEditor &d = g_eng.draft;
    d.rawCount = 0; d.stepCount = 0;
    for (uint32_t i = 0; i < RED_MAX_GRID_SLOTS; i++) {
        d.stepGrid[i] = red::mkSlot(RED_NODE_REST);
        d.quantGrid[i] = red::mkSlot(RED_NODE_REST);
    }
    red::draftRebuildPreview();
}
void red_draft_get_info(red_draft_info_t *out) {
    if (!out) return;
    const red::DraftEditor &d = g_eng.draft;
    out->active = d.mode; out->track = d.track; out->grid_idx = d.gridIdx;
    out->cycles_idx = d.cyclesIdx; out->relative_mode = d.relativeMode;
    out->legato_pct = d.legatoPct; out->step_cursor = d.stepCount; out->raw_count = d.rawCount;
}
void red_draft_format_preview(char *out, uint32_t cap) {
    if (!out || cap == 0) return;
    red::formatOneLiner(g_eng.draft.previewTree, out, cap, g_eng.tracks[g_eng.draft.track].isDrum);
}
uint32_t red_draft_get_grid(uint8_t *out_types, int8_t *out_vals, uint32_t max_slots) {
    const red::DraftEditor &d = g_eng.draft;
    uint32_t gsz = red::kGridSizes[d.gridIdx % 4u];
    if (gsz > max_slots) gsz = max_slots;
    const red::GridSlot *src = (d.mode == 1) ? d.stepGrid : d.quantGrid;
    for (uint32_t i = 0; i < gsz; i++) {
        if (out_types) out_types[i] = src[i].type;
        if (out_vals)  out_vals[i]  = src[i].value;
    }
    return gsz;
}

/* ---- Compact Dual-Object Flash Persistence (v6: 8 tracks x 8 scenes A..H x 12 dynamic blocks across OBJ_PROJ + OBJ_BANKB) ---- */
static const uint32_t kPersistMagicV6 = 0x36444552u; /* "RED6" */

static uint32_t saveStateInternal(uint8_t part, void *dst, uint32_t max_len) {
    if (!dst || max_len < 64u) return 0u;
    uint8_t *b = (uint8_t *)dst;
    uint32_t p = 0;
    auto put8  = [&](uint8_t v)  { if (p < max_len) b[p++] = v; };
    auto put16 = [&](uint16_t v) { put8((uint8_t)(v & 0xFFu)); put8((uint8_t)(v >> 8)); };
    auto put32 = [&](uint32_t v) { put16((uint16_t)(v & 0xFFFFu)); put16((uint16_t)(v >> 16)); };

    put32(kPersistMagicV6);
    put8(6u);
    put8(part); /* 0 = globals+A..D, 1 = E..H, 2 = full globals+A..H */

    if (part == 0u || part == 2u) {
        put16((uint16_t)(g_eng.bpm * 10.0f + 0.5f));
        put8(g_eng.globalRoot);
        put8(g_eng.globalScale);
        put8(g_eng.progId);
        put8(g_eng.activePack);
        put8(g_eng.lang);
        put8(g_eng.activeScene);
        put8(g_eng.songEnabled ? 1u : 0u);
        put8(g_eng.songBarsIdx);
        for (uint32_t i = 0; i < RED_SONG_LEN; i++) put8(g_eng.songChain[i]);

        put8(g_eng.fx.dly_mix);
        put8(g_eng.fx.dly_div);
        put8((uint8_t)g_eng.fx.dj_filter);
        put8(g_eng.fx.crush_drive);
        put8(g_eng.fx.send_mask);
        put8(g_eng.fx.rev_mix);
        put8(g_eng.fx.rev_size);
        put8(g_eng.fx.chorus);
        put8(g_eng.fx.punch);

        put8(g_eng.lfo.rate_idx);
        put8(g_eng.lfo.wave);
        put8(g_eng.lfo.depth);
        put8(g_eng.lfo.target);

        for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
            const red::TrackRuntime &rt = g_eng.tracks[t];
            put8((uint8_t)rt.transpose);
            put8(rt.voice);
            put8(rt.tone);
            put8(rt.decay);
            put8(rt.level);
            put8(rt.mathMod);
            put8(rt.mathFold);
            put8((uint8_t)rt.mathPenv);
            put8(rt.mathNoise);
        }
    }

    uint32_t s0 = (part == 1u) ? 4u : 0u;
    uint32_t s1 = (part == 0u) ? 4u : (uint32_t)RED_NUM_SCENES;
    for (uint32_t s = s0; s < s1; s++) {
        const red::SceneData &sc = g_eng.scenes[s];
        put8(sc.muteMask);
        for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
            put8(sc.cyclesIdx[t]);
            uint16_t bmask = 0u;
            for (uint32_t k = 0; k < RED_NUM_BLOCKS; k++) {
                if (sc.blocks[t][k].type != RED_BLK_NONE) bmask |= (uint16_t)(1u << k);
            }
            put16(bmask);
            for (uint32_t k = 0; k < RED_NUM_BLOCKS; k++) {
                if (!(bmask & (1u << k))) continue;
                put8(sc.blocks[t][k].type);
                for (uint32_t j = 0; j < 4u; j++) put8((uint8_t)(int8_t)sc.blocks[t][k].p[j]);
            }
            uint8_t cnt = sc.trees[t].nodeCount();
            put8(sc.trees[t].root());
            put8(cnt);
            for (uint8_t i = 0; i < cnt; i++) {
                const red_node_t &nd = sc.trees[t].node(i);
                if (p + 6u > max_len) return 0u;
                put8((uint8_t)((nd.type & 0x0Fu) | ((nd.flags & 0x0Fu) << 4)));
                put8((uint8_t)nd.value);
                put8(nd.velocity);
                put8(nd.first_child);
                put8(nd.next_sibling);
                put8(nd.child_count);
            }
        }
    }
    return p;
}

static int loadStateInternal(uint8_t expect_part, const void *src, uint32_t len) {
    if (!src || len < 16u) return -1;
    const uint8_t *b = (const uint8_t *)src;
    uint32_t p = 0;
    auto get8  = [&]() -> uint8_t  { return (p < len) ? b[p++] : 0u; };
    auto get16 = [&]() -> uint16_t { uint16_t lo = get8(); return (uint16_t)(lo | ((uint16_t)get8() << 8)); };
    auto get32 = [&]() -> uint32_t { uint32_t lo = get16(); return lo | ((uint32_t)get16() << 16); };

    if (get32() != kPersistMagicV6) return -2;
    if (get8() != 6u) return -3;
    uint8_t part = get8();
    if (expect_part != 0xFFu && part != expect_part) return -4;

    if (part == 0u || part == 2u) {
        red_engine_set_bpm((float)get16() * 0.1f);
        uint8_t gr = get8(), gs = get8();
        red_engine_set_global_scale(gr, gs);
        red_engine_set_prog(get8());
        g_eng.activePack   = (uint8_t)(get8() % RED_NUM_PACKS);
        red_engine_set_lang(get8());
        g_eng.activeScene  = (uint8_t)(get8() % RED_NUM_SCENES);
        g_eng.pendingScene = -1;
        g_eng.songEnabled  = (get8() != 0);
        g_eng.songBarsIdx  = (uint8_t)(get8() % 5u);
        for (uint32_t i = 0; i < RED_SONG_LEN; i++) g_eng.songChain[i] = (uint8_t)(get8() % (RED_NUM_SCENES + 1u));

        g_eng.fx.dly_mix     = get8();
        g_eng.fx.dly_div     = (uint8_t)(get8() % 8u);
        g_eng.fx.dj_filter   = (int8_t)get8();
        g_eng.fx.crush_drive = get8();
        g_eng.fx.send_mask   = get8();
        g_eng.fx.rev_mix     = get8();
        g_eng.fx.rev_size    = get8();
        g_eng.fx.chorus      = get8();
        g_eng.fx.punch       = get8();

        g_eng.lfo.rate_idx   = (uint8_t)(get8() % 8u);
        g_eng.lfo.wave       = (uint8_t)(get8() % RED_LFO_WAVE_COUNT);
        g_eng.lfo.depth      = get8();
        g_eng.lfo.target     = (uint8_t)(get8() % RED_LFO_TGT_COUNT);

        for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
            red::TrackRuntime &rt = g_eng.tracks[t];
            rt.transpose  = (int8_t)get8();
            rt.voice      = (uint8_t)(get8() % RED_NUM_VOICES);
            rt.tone       = get8();
            rt.decay      = get8();
            rt.level      = get8();
            rt.mathMod    = get8();
            rt.mathFold   = get8();
            rt.mathPenv   = (int8_t)get8();
            rt.mathNoise  = get8();
            rt.hasPending = false;
        }
    }

    uint32_t s0 = (part == 1u) ? 4u : 0u;
    uint32_t s1 = (part == 0u) ? 4u : (uint32_t)RED_NUM_SCENES;
    for (uint32_t s = s0; s < s1; s++) {
        red::SceneData &sc = g_eng.scenes[s];
        sc.muteMask = get8();
        for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
            sc.cyclesIdx[t] = (uint8_t)(get8() % 6u);
            uint16_t bmask = get16();
            for (uint32_t k = 0; k < RED_NUM_BLOCKS; k++) {
                if (bmask & (1u << k)) {
                    sc.blocks[t][k].type = (uint8_t)(get8() % RED_BLK_COUNT);
                    for (uint32_t j = 0; j < 4u; j++) sc.blocks[t][k].p[j] = (int16_t)(int8_t)get8();
                    red::blockClamp(sc.blocks[t][k]);
                } else {
                    red::blockInit(sc.blocks[t][k], RED_BLK_NONE);
                }
            }
            uint8_t root = get8();
            uint8_t cnt  = get8();
            if (cnt > RED_MAX_TREE_NODES) cnt = (uint8_t)RED_MAX_TREE_NODES;
            sc.trees[t].clear();
            for (uint8_t i = 0; i < cnt; i++) {
                uint8_t tf = get8();
                red_node_t nd;
                nd.type         = tf & 0x0Fu;
                nd.flags        = (tf >> 4) & 0x0Fu;
                nd.value        = (int8_t)get8();
                nd.velocity     = get8();
                nd.first_child  = get8();
                nd.next_sibling = get8();
                nd.child_count  = get8();
                nd._pad         = 0;
                uint8_t idx = sc.trees[t].allocNode((red_node_type_t)nd.type, nd.value, nd.velocity,
                                                    (nd.flags & RED_NODE_FLAG_REL) != 0);
                if (idx != RED_NO_NODE) sc.trees[t].node(idx) = nd;
            }
            sc.trees[t].setRoot(root);
            sc.trees[t].setCycles(red::kCycleLens[sc.cyclesIdx[t]]);
        }
    }
    return 0;
}

uint32_t red_state_save_part(uint8_t part, void *dst, uint32_t max_len) {
    return saveStateInternal((part == 0u) ? 0u : 1u, dst, max_len);
}
int red_state_load_part(uint8_t part, const void *src, uint32_t len) {
    return loadStateInternal((part == 0u) ? 0u : 1u, src, len);
}

/* Header-only checks used by the save-slot browser: a slot is shown and loaded only
 * when both stored parts carry the right magic, version and part number. The flash
 * store has already verified each payload's CRC before handing it over. */
int red_state_check_part(uint8_t part, const void *src, uint32_t len) {
    if (!src || len < 16u) return -1;
    const uint8_t *b = (const uint8_t *)src;
    uint32_t magic = (uint32_t)b[0] | ((uint32_t)b[1] << 8) |
                     ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
    if (magic != kPersistMagicV6) return -2;
    if (b[4] != 6u) return -3;
    if (b[5] != (part ? 1u : 0u)) return -4;
    return 0;
}

int red_state_peek_part0(const void *src, uint32_t len, uint16_t *bpm, uint8_t *pack, uint8_t *scene) {
    if (red_state_check_part(0u, src, len) != 0) return -1;
    const uint8_t *b = (const uint8_t *)src;
    if (bpm)   *bpm   = (uint16_t)((uint16_t)b[6] | ((uint16_t)b[7] << 8));
    if (pack)  *pack  = (uint8_t)(b[11] % RED_NUM_PACKS);
    if (scene) *scene = (uint8_t)(b[13] % RED_NUM_SCENES);
    return 0;
}
uint32_t red_state_save(void *dst, uint32_t max_len) {
    return saveStateInternal(2u, dst, max_len);
}
int red_state_load(const void *src, uint32_t len) {
    return loadStateInternal(0xFFu, src, len);
}

uint32_t red_state_hash(void) {
    uint32_t h = 2166136261u;
    auto mix = [&](uint32_t v) { h = (h ^ v) * 16777619u; };
    mix((uint32_t)(g_eng.bpm * 10.0f));
    mix(g_eng.globalRoot | ((uint32_t)g_eng.globalScale << 8) | ((uint32_t)g_eng.progId << 16) | ((uint32_t)g_eng.lang << 24));
    mix(g_eng.activeScene | ((uint32_t)(g_eng.songEnabled ? 1u : 0u) << 4) | ((uint32_t)g_eng.songBarsIdx << 8));
    for (uint32_t i = 0; i < RED_SONG_LEN; i++) mix(g_eng.songChain[i]);
    mix(g_eng.fx.dly_mix | ((uint32_t)g_eng.fx.dly_div << 8) | ((uint32_t)(uint8_t)g_eng.fx.dj_filter << 16) | ((uint32_t)g_eng.fx.crush_drive << 24));
    mix(g_eng.fx.rev_mix | ((uint32_t)g_eng.fx.rev_size << 8) | ((uint32_t)g_eng.fx.chorus << 16) | ((uint32_t)g_eng.fx.punch << 24));
    mix(g_eng.fx.send_mask | ((uint32_t)g_eng.lfo.rate_idx << 8) | ((uint32_t)g_eng.lfo.wave << 12) | ((uint32_t)g_eng.lfo.depth << 16) | ((uint32_t)g_eng.lfo.target << 24));
    for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
        const red::TrackRuntime &rt = g_eng.tracks[t];
        mix((uint32_t)(uint8_t)rt.transpose | ((uint32_t)rt.voice << 8) | ((uint32_t)rt.tone << 12) | ((uint32_t)rt.decay << 20));
        mix(rt.level | ((uint32_t)rt.mathMod << 8) | ((uint32_t)rt.mathFold << 16) | ((uint32_t)(uint8_t)rt.mathPenv << 24));
        mix(rt.mathNoise);
    }
    for (uint32_t s = 0; s < RED_NUM_SCENES; s++) {
        const red::SceneData &sc = g_eng.scenes[s];
        mix(sc.muteMask);
        for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
            mix(sc.cyclesIdx[t] | ((uint32_t)sc.trees[t].root() << 8) | ((uint32_t)sc.trees[t].nodeCount() << 16));
            for (uint8_t i = 0; i < sc.trees[t].nodeCount(); i++) {
                const red_node_t &nd = sc.trees[t].node(i);
                mix((uint32_t)nd.type | ((uint32_t)(uint8_t)nd.value << 8) |
                    ((uint32_t)nd.first_child << 16) | ((uint32_t)nd.next_sibling << 24));
            }
            for (uint32_t b = 0; b < RED_NUM_BLOCKS; b++) {
                mix(sc.blocks[t][b].type);
                for (uint32_t j = 0; j < 4u; j++) mix((uint32_t)(uint16_t)sc.blocks[t][b].p[j]);
            }
        }
    }
    return h;
}

} // extern "C"
