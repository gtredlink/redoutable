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
static const float   kCycleLens[4]  = {0.5f, 1.0f, 2.0f, 4.0f};
static const uint8_t kSongBars[4]   = {1, 2, 4, 8};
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

/* 4 engine families x 8 voices = 32 distinct voices (shared by T1/T5, T2/T6, T3/T7, T4/T8) */
static const char *const kVoiceNames[4][RED_NUM_VOICES] = {
    {"SubFM", "Acid3", "Reese", "PlukB", "FM80s", "Wobbl", "MoogB", "808Bs"},
    {"FMBel", "EPian", "Harp",  "ChrdS", "Kalim", "Organ", "Sitar", "PadWv"},
    {"DetSw", "SqSyn", "Chip8", "Brass", "Choir", "Flute", "Tranc", "ZapFM"},
    {"909Cl", "808Dp", "DubKt", "Elctr", "Acous", "LoFiD", "AfroP", "ChipD"},
};

static const char *const kPackNames[RED_NUM_PACKS] = {
    "INIT", "CYBER", "ACID", "LOFI", "DUB", "CHIP", "AFRO", "AMBI", "DNB"
};

struct SnippetDef {
    const char *code;
    const char *desc_en;
    const char *desc_fr;
    uint8_t     blk_type;
    int16_t     p[4];
};

static const SnippetDef kSnippets[RED_NUM_SNIPPETS] = {
    {"OFF",        "Bypass block",          "Desactiver bloc",       RED_BLK_NONE,    {0, 0, 0, 0}},
    {".euc(5,8)",  "Euclid 5/8 Cinquillo",  "Euclide 5/8 Cinquillo", RED_BLK_EUC,     {5, 8, 0, 100}},
    {".euc(3,8)",  "Euclid 3/8 Tresillo",   "Euclide 3/8 Tresillo",  RED_BLK_EUC,     {3, 8, 0, 100}},
    {".euc(7,12)", "Euclid 7/12 Afro",      "Euclide 7/12 Afro",     RED_BLK_EUC,     {7, 12, 0, 100}},
    {".euc(5,16)", "Euclid 5/16 Syncope",   "Euclide 5/16 Syncope",  RED_BLK_EUC,     {5, 16, 2, 95}},
    {".ev(4,rev)", "Reverse every 4 cyc",   "Inverser ts les 4 cyc", RED_BLK_EVERY,   {4, EVERY_REV, 100, 0}},
    {".ev(4,f2)",  "Double-time every 4",   "Double vit ts les 4",   RED_BLK_EVERY,   {4, EVERY_FAST2, 50, 0}},
    {".ev(2,oct)","+1 Oct every 2 cyc",     "+1 Oct ts les 2 cyc",   RED_BLK_EVERY,   {2, EVERY_OCTP, 50, 0}},
    {".ev(4,mut)", "Drop silence 1 in 4",   "Silence drop 1 sur 4",  RED_BLK_EVERY,   {4, EVERY_MUTE, 100, 0}},
    {".fast(2)",   "Double speed 2x",       "Double vitesse 2x",     RED_BLK_DEGRADE, {2, 0, 0, 0}},
    {".slow(2)",   "Half speed 0.5x",       "Demi-vitesse 0.5x",     RED_BLK_DEGRADE, {0, 0, 0, 0}},
    {".deg(30%)",  "Glitch drop + Swing",   "Glitch 30% + Swing",    RED_BLK_DEGRADE, {1, 0, 30, 35}},
    {".scl(PMIN)", "Lock Penta Minor",      "Gamme Penta Mineure",   RED_BLK_SCALE,   {RED_SCALE_PENTA_MIN, 0, 0, 0}},
};

static const float kLfoRates[5] = {0.25f, 0.5f, 1.0f, 2.0f, 4.0f};
static const char *const kLfoRateNames[5] = {"1/4c", "1/2c", "1c", "2c", "4c"};
static const char *const kLfoWaveNames[RED_LFO_WAVE_COUNT] = {"SIN", "TRI", "SQR", "S&H"};
static const char *const kLfoTgtNames[RED_LFO_TGT_COUNT]   = {"FILT", "TONE", "DLY", "PAN"};
static const char *const kDlyDivNames[4] = {"1/8", "3/16", "1/4", "1/3"};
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
    uint8_t     voice;      /* 0..3 */
    uint8_t     tone;       /* 0..100 */
    uint8_t     decay;      /* 0..100 */
    uint8_t     level;      /* 0..100 */
    uint8_t     activeLeaf;
    uint8_t     lastEucStep;
    bool        eucInitialized;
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
    float rate = kLfoRates[g_eng.lfo.rate_idx % 5u];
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

static void evalTrack(uint8_t trkIdx, float prevCyclePhase, float currCyclePhase,
                      uint32_t cycleIdx, bool justStarted,
                      red_note_event_t *out, uint32_t maxOut, uint32_t &outCount) {
    SceneData &sc = curScene();
    TrackRuntime &rt = g_eng.tracks[trkIdx];
    const PatternTree &tree = sc.trees[trkIdx];

    if (((sc.muteMask >> trkIdx) & 1u) || tree.isEmpty()) {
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
            bool active = (((int32_t)cycleIdx + ofs) % N) == (N - 1);
            if (active) {
                switch ((EveryAction)blk.p[1]) {
                case EVERY_REV:   rev = !rev; break;
                case EVERY_FAST2: speed *= (blk.p[2] >= 75 ? 4.0f : 2.0f); break;
                case EVERY_OCTP:  extraOct += (blk.p[2] >= 75 ? 2 : 1); break;
                case EVERY_MUTE:  condMute = true; break;
                default: break;
                }
            }
            break;
        }
        case RED_BLK_DEGRADE:
            if (blk.p[0] == 0) speed *= 0.5f;
            else if (blk.p[0] == 2) speed *= 2.0f;
            if (blk.p[1]) rev = !rev;
            dropProb = (int16_t)(dropProb + blk.p[2]);
            if (dropProb > 100) dropProb = 100;
            swingPct = blk.p[3];
            break;
        default:
            break;
        }
    }

    if (condMute) {
        rt.activeLeaf = RED_NO_NODE;
        return;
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
    if (rev) {
        float rp0 = wrap01(1.0f - pCurr);
        float rp1 = wrap01(1.0f - pPrev);
        pPrev = rp0;
        pCurr = rp1;
    }

    EvalEvent rawEv[8];
    uint32_t  nEv = 0;

    if (eucBlk != nullptr) {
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

        if (stepped && euclidHit(curStep, pulses, steps, rot) && rt.rng.chance(prob)) {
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
        nEv = tree.evaluate(pPrev, pCurr, justStarted, rawEv, 8, &rt.activeLeaf);
    }

    uint8_t useScale = scaleBlk ? (uint8_t)scaleBlk->p[0] : g_eng.globalScale;
    uint8_t useRoot  = scaleBlk ? (uint8_t)scaleBlk->p[1] : g_eng.globalRoot;
    int16_t transp   = (int16_t)((scaleBlk ? scaleBlk->p[2] : 0) + (int16_t)rt.transpose);
    int16_t octShift = (int16_t)((scaleBlk ? scaleBlk->p[3] : 0) + extraOct);
    int8_t  progDeg  = kProgs[g_eng.progId % RED_PROG_COUNT][cycleIdx & 3u];

    for (uint32_t i = 0; i < nEv && outCount < maxOut; i++) {
        if (dropProb > 0 && rt.rng.chance(dropProb)) continue;

        int8_t pitch = rawEv[i].value;
        if (rt.isDrum) {
            int d = (int)pitch % 4;
            if (d < 0) d += 4;
            pitch = (int8_t)d;
        } else if (rawEv[i].flags & RED_NODE_FLAG_REL) {
            int8_t deg = (int8_t)(pitch + progDeg);
            pitch = red_scale_degree_to_midi(deg, useRoot, useScale,
                                             (int8_t)(kTrackOct[trkIdx] + octShift));
            int m = (int)pitch + (int)transp;
            if (m < 0) m = 0;
            if (m > 127) m = 127;
            pitch = (int8_t)m;
        } else {
            int m = (int)pitch + (int)transp + (int)octShift * 12;
            if (m < 0) m = 0;
            if (m > 127) m = 127;
            if (scaleBlk) {
                int8_t deg = red_midi_to_scale_degree((int8_t)m, useRoot, useScale, kTrackOct[trkIdx]);
                m = (int)red_scale_degree_to_midi(deg, useRoot, useScale, kTrackOct[trkIdx]);
            }
            pitch = (int8_t)m;
        }

        uint8_t vel = rawEv[i].velocity;
        if (swingPct > 0) {
            int32_t jitter = (int32_t)(rt.rng.next() % 21u) - 10;
            int32_t v = (int32_t)vel + (jitter * swingPct) / 100;
            if (v < 20) v = 20;
            if (v > 127) v = 127;
            vel = (uint8_t)v;
        }

        red_note_event_t &ev = out[outCount++];
        ev.track       = trkIdx;
        ev.pitch       = pitch;
        ev.velocity    = vel;
        ev.node_idx    = rawEv[i].nodeIdx;
        ev.gate_cycles = rawEv[i].gateCycles / speed;
    }
}

static GridSlot mkSlot(uint8_t type, int8_t val = 0, bool rel = true) {
    return GridSlot{type, val, 100, rel ? (uint8_t)RED_NODE_FLAG_REL : (uint8_t)0};
}

static void draftRebuildPreview() {
    DraftEditor &d = g_eng.draft;
    uint32_t gsz = kGridSizes[d.gridIdx % 4u];
    float cyc = kCycleLens[d.cyclesIdx % 4u];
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
    const uint32_t gsz = 8u;
    for (uint32_t i = 0; i < gsz; i++) grid[i] = mkSlot(RED_NODE_REST);

    bool isDrum = (a.track == 3u || a.track == 7u);
    Rng rng(0xA511E9B3u ^ ((uint32_t)a.seed * 2654435761u) ^ ((uint32_t)a.style << 8) ^ a.track);
    static const int8_t chord[4] = {0, 2, 4, 6};
    int span = (a.range >= 2) ? 14 : 7;

    for (uint32_t i = 0; i < gsz; i++) {
        bool hit = euclidHit(i, (int32_t)a.density, (int32_t)gsz, (int32_t)(a.seed % 4u));
        if (!hit && a.style != RED_ARP_UP && a.style != RED_ARP_DOWN && a.style != RED_ARP_UPDN) {
            continue;
        }
        int8_t deg = 0;
        switch ((red_arp_style_t)a.style) {
        case RED_ARP_UP:
            if (i < (uint32_t)a.density || hit) {
                deg = (int8_t)((chord[i % 4u] + ((i >= 4u && a.range >= 2) ? 7 : 0)) + (a.seed % 3u));
                grid[i] = mkSlot(RED_NODE_NOTE, isDrum ? (int8_t)(i % 4u) : deg, !isDrum);
            }
            break;
        case RED_ARP_DOWN:
            if (hit) {
                uint32_t ri = (gsz - 1u - i);
                deg = (int8_t)(chord[ri % 4u] + ((ri >= 4u && a.range >= 2) ? 7 : 0));
                grid[i] = mkSlot(RED_NODE_NOTE, isDrum ? (int8_t)(ri % 4u) : deg, !isDrum);
            }
            break;
        case RED_ARP_UPDN:
            if (hit) {
                uint32_t idx = (i < 4u) ? i : (7u - i);
                deg = (int8_t)(chord[idx % 4u] + ((a.range >= 2 && (i & 1u)) ? 7 : 0));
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
            if (a.range >= 2 && (i == 6)) deg = 7;
            grid[i] = mkSlot(RED_NODE_NOTE, isDrum ? 0 : deg, !isDrum);
            if (i + 1u < gsz && !euclidHit(i + 1u, (int32_t)a.density, (int32_t)gsz, 0)) {
                grid[i + 1u] = mkSlot(RED_NODE_HOLD);
            }
            break;
        }
        case RED_ARP_CHRD:
            deg = chord[(i + a.seed) % 4u] + ((a.range >= 2 && i >= 4u) ? 7 : 0);
            grid[i] = mkSlot(RED_NODE_NOTE, isDrum ? (int8_t)(i % 4u) : deg, !isDrum);
            break;
        case RED_ARP_BRK:
            /* Breakbeat / rhythmic syncopated pattern */
            if (isDrum) {
                static const int8_t dbrk[8] = {0, 2, 1, 2, 0, 3, 1, 2};
                grid[i] = mkSlot(RED_NODE_NOTE, dbrk[(i + a.seed) % 8u], false);
            } else {
                deg = chord[(i * 3u + a.seed) % 4u];
                grid[i] = mkSlot(RED_NODE_NOTE, deg, true);
            }
            break;
        case RED_ARP_EUCL:
            deg = isDrum ? (int8_t)((i == 0 || i == 4) ? 0 : (i == 2 || i == 6) ? 1 : 2)
                         : (int8_t)chord[(i + a.seed) % 4u];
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
            sc.cyclesIdx[t] = 1;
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
    g_eng.lang         = 1; /* FR */

    g_eng.songEnabled  = false;
    g_eng.songBarsIdx  = 1; /* 2 cycles per song step */
    static const uint8_t kDefChain[RED_SONG_LEN] = {0, 1, 1, 2, 3, 3, 1, 0}; /* A B B C D D B A */
    for (uint32_t i = 0; i < RED_SONG_LEN; i++) g_eng.songChain[i] = kDefChain[i];
    g_eng.songPos      = 0;
    g_eng.songBarCount = 0;

    for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
        red::TrackRuntime &rt = g_eng.tracks[t];
        rt.pendingTree.clear();
        rt.hasPending       = false;
        rt.pendingCyclesIdx = 1;
        rt.transpose        = 0;
        rt.voice            = (t == 5u) ? 7u : (t == 6u) ? 4u : (t == 7u) ? 6u : 0u;
        rt.tone             = 60;
        rt.decay            = (t == 5u || t == 6u) ? 80u : 55u;
        rt.level            = (t >= 4u) ? 72u : 85u;
        rt.activeLeaf       = RED_NO_NODE;
        rt.lastEucStep      = 0;
        rt.eucInitialized   = false;
        rt.isDrum           = (t == 3u || t == 7u);
        rt.rng              = red::Rng(0x52454431u + t * 7919u);
    }

    /* Clean blank boot FX & LFO (dry, neutral) */
    g_eng.fx.dly_mix     = 0;
    g_eng.fx.dly_div     = 1; /* 3/16 dotted */
    g_eng.fx.dj_filter   = 0;
    g_eng.fx.crush_drive = 0;
    g_eng.fx.send_mask   = (1u << 1) | (1u << 2) | (1u << 5) | (1u << 6);

    g_eng.lfo.rate_idx   = 1;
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
        }
    }
    g_eng.playing = p;
}
int      red_engine_is_playing(void) { return g_eng.playing ? 1 : 0; }
float    red_engine_get_phase(void)  { return g_eng.phase; }
uint32_t red_engine_get_cycle(void)  { return g_eng.cycle; }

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
    if (!g_eng.playing || sample_rate <= 0.0f || !out_events || max_events == 0) {
        return 0u;
    }
    const float cycles_per_sec = g_eng.bpm / 240.0f;
    const float dt = ((float)num_samples / sample_rate) * cycles_per_sec;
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
        /* 1. Song Mode automatic scene advance */
        if (g_eng.songEnabled) {
            g_eng.songBarCount++;
            uint8_t limit = red::kSongBars[g_eng.songBarsIdx % 4u];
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
    for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) {
        red::evalTrack(t, prev, curr, g_eng.cycle, g_eng.justStarted,
                       out_events, max_events, outCount);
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
void    red_song_set_bars_idx(uint8_t idx) { g_eng.songBarsIdx = (uint8_t)(idx % 4u); }
uint8_t red_song_get_pos(void)             { return g_eng.songPos; }
uint8_t red_song_get_step(uint8_t pos)     { return (pos < RED_SONG_LEN) ? g_eng.songChain[pos] : 4u; }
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
        if (v > 3) v = 3;
        sc.cyclesIdx[trk] = (uint8_t)v;
        sc.trees[trk].setCycles(red::kCycleLens[v]);
    } else if (k == 1) {
        int v = (int)rt.transpose + delta;
        if (v < -12) v = -12;
        if (v > 12) v = 12;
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
        static const char *const CL[4] = {"0.5", "1", "2", "4"};
        red::cpyS(p, end, CL[red::curScene().cyclesIdx[trk] % 4u]);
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
uint8_t red_track_get_voice(uint8_t trk) { return (trk < RED_NUM_TRACKS) ? g_eng.tracks[trk].voice : 0u; }
uint8_t red_track_get_tone(uint8_t trk)  { return (trk < RED_NUM_TRACKS) ? g_eng.tracks[trk].tone  : 60u; }
uint8_t red_track_get_decay(uint8_t trk) { return (trk < RED_NUM_TRACKS) ? g_eng.tracks[trk].decay : 55u; }
uint8_t red_track_get_level(uint8_t trk) { return (trk < RED_NUM_TRACKS) ? g_eng.tracks[trk].level : 85u; }
const char *red_track_voice_name(uint8_t trk, uint8_t v) {
    return red::kVoiceNames[trk & 3u][v % RED_NUM_VOICES];
}

/* ---- 8 Full-Track Genre Sound Packs ---- */
struct PackSpec {
    float   bpm;
    uint8_t root, scale, prog;
    uint8_t voice[4], tone[4], decay[4], level[4];
    uint8_t dlyMix, dlyDiv, crush, sendMask;
    int8_t  djFilt;
    uint8_t lfoRate, lfoDepth, lfoTgt;
    /* Track patterns (8 slots each: -99=REST, -98=HOLD, else degree/drum) */
    int8_t  pat[4][8];
    uint8_t blk0[4]; /* snippet idx for block 0 on each track */
};

static const int8_t R = -99, H = -98;
static const PackSpec kPacks[8] = {
    /* 0: CYBER (124 BPM, C MIN, Reese + FMBel + DetSw + 909Cl) */
    {124.0f, 0, RED_SCALE_MIN, RED_PROG_EPIC,
     {2, 0, 0, 0}, {65, 65, 60, 60}, {60, 55, 55, 50}, {88, 82, 78, 90},
     30, 1, 20, (1u<<1)|(1u<<2), 0, 1, 25, RED_LFO_TGT_FILT,
     {{0, H, R, R, 0, 2, R, R},
      {0, H, 2, H, 4, 5, R, R},
      {7, 5, R, R, 4, H, 2, 0},
      {0, H, 2, H, 1, H, 2, 3}},
     {0, 1, 11, 6}},
    /* 1: ACID (132 BPM, A MIN, Acid303 + ChrdS + ZapFM + 909Cl) */
    {132.0f, 9, RED_SCALE_MIN, RED_PROG_ANDALUS,
     {1, 3, 7, 0}, {80, 60, 75, 70}, {45, 45, 40, 45}, {92, 78, 76, 92},
     25, 0, 30, (1u<<0)|(1u<<2), 0, 2, 40, RED_LFO_TGT_TONE,
     {{0, 0, 7, 0, 3, H, 5, 2},
      {0, R, R, 0, R, R, 2, R},
      {7, R, 5, 4, R, 2, 0, R},
      {0, 2, 1, 2, 0, 2, 1, 3}},
     {7, 2, 5, 6}},
    /* 2: LOFI (86 BPM, D DOR, MoogB + EPian + Flute + LoFiD) */
    {86.0f, 2, RED_SCALE_DOR, RED_PROG_JAZZ,
     {6, 1, 5, 5}, {40, 50, 45, 40}, {70, 75, 75, 55}, {85, 86, 75, 82},
     38, 1, 15, (1u<<1)|(1u<<2), -15, 0, 20, RED_LFO_TGT_FILT,
     {{0, H, H, 2, 4, H, R, R},
      {0, 2, 4, H, 6, 4, 2, R},
      {7, H, R, 5, 4, H, R, R},
      {0, R, 2, R, 1, R, 2, 3}},
     {0, 11, 5, 0}},
    /* 3: DUB (118 BPM, G MIN, 808Bs + ChrdS + Brass + DubKt) */
    {118.0f, 7, RED_SCALE_MIN, RED_PROG_MINOR,
     {7, 3, 3, 2}, {45, 60, 55, 65}, {80, 45, 70, 55}, {92, 84, 78, 88},
     58, 1, 20, (1u<<1)|(1u<<2)|(1u<<3), 0, 0, 30, RED_LFO_TGT_DLY,
     {{0, H, R, 0, R, R, 4, H},
      {R, R, 0, R, R, R, 2, R},
      {4, H, R, R, 2, H, R, R},
      {0, R, 2, 2, 1, R, 2, 3}},
     {0, 2, 8, 5}},
    /* 4: CHIP (140 BPM, C MAJ, PlukB + Kalim + Chip8 + ChipD) */
    {140.0f, 0, RED_SCALE_MAJ, RED_PROG_POP,
     {3, 4, 2, 7}, {75, 75, 80, 70}, {40, 45, 45, 40}, {85, 80, 82, 88},
     18, 0, 25, (1u<<2), 0, 3, 20, RED_LFO_TGT_TONE,
     {{0, 4, 0, 4, 2, 4, 5, 4},
      {0, 2, 4, 7, 4, 2, 4, 5},
      {7, 7, 5, 4, 2, 4, 5, 7},
      {0, 2, 1, 2, 0, 0, 1, 3}},
     {0, 9, 7, 6}},
    /* 5: AFRO (116 BPM, E PMIN, SubFM + Kalim + Harp + AfroP) */
    {116.0f, 4, RED_SCALE_PENTA_MIN, RED_PROG_OFF,
     {0, 4, 2, 6}, {55, 70, 70, 65}, {55, 60, 55, 60}, {88, 86, 80, 90},
     28, 3, 10, (1u<<1)|(1u<<2), 0, 1, 20, RED_LFO_TGT_PAN,
     {{0, H, R, 0, R, 2, 0, R},
      {0, 2, 4, 2, 5, 4, 2, 0},
      {7, R, 5, 4, R, 2, 4, R},
      {0, 3, 2, 3, 1, 3, 2, 3}},
     {2, 3, 1, 3}},
    /* 6: AMBI (78 BPM, F LYD, SubFM + PadWv + Choir + LoFiD) */
    {78.0f, 5, RED_SCALE_LYD, RED_PROG_EPIC,
     {0, 7, 4, 5}, {35, 55, 60, 30}, {90, 95, 95, 50}, {82, 88, 84, 55},
     55, 2, 5, (1u<<1)|(1u<<2), -10, 0, 45, RED_LFO_TGT_FILT,
     {{0, H, H, H, 4, H, H, H},
      {0, H, 2, H, 4, H, 6, H},
      {7, H, H, 5, 4, H, H, R},
      {0, R, R, 2, R, R, 3, R}},
     {10, 5, 11, 8}},
    /* 7: DNB (166 BPM, F MIN, Reese + EPian + Tranc + DubKt) */
    {166.0f, 5, RED_SCALE_MIN, RED_PROG_EPIC,
     {2, 1, 6, 2}, {75, 65, 75, 75}, {75, 60, 50, 45}, {92, 80, 82, 95},
     32, 1, 25, (1u<<1)|(1u<<2), 0, 2, 35, RED_LFO_TGT_FILT,
     {{0, H, H, 2, 0, H, 4, H},
      {0, R, 4, R, 2, R, 5, R},
      {7, 5, 4, 2, 4, 5, 7, 9},
      {0, 2, 1, 2, 2, 0, 1, 3}},
     {0, 1, 5, 6}},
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

    g_eng.fx.dly_mix     = pk.dlyMix;
    g_eng.fx.dly_div     = pk.dlyDiv;
    g_eng.fx.dj_filter   = pk.djFilt;
    g_eng.fx.crush_drive = pk.crush;
    g_eng.fx.send_mask   = pk.sendMask;

    g_eng.lfo.rate_idx   = pk.lfoRate;
    g_eng.lfo.wave       = RED_LFO_SIN;
    g_eng.lfo.depth      = pk.lfoDepth;
    g_eng.lfo.target     = pk.lfoTgt;

    for (uint8_t t = 0; t < 4u; t++) {
        g_eng.tracks[t].voice     = pk.voice[t];
        g_eng.tracks[t].tone      = pk.tone[t];
        g_eng.tracks[t].decay     = pk.decay[t];
        g_eng.tracks[t].level     = pk.level[t];
        g_eng.tracks[t].transpose = 0;
        g_eng.tracks[t].hasPending = false;
    }
    /* Bank 2 voices complement Bank 1 per genre */
    g_eng.tracks[4].voice = (uint8_t)((pk.voice[0] + 7u) % 8u); g_eng.tracks[4].tone = 45; g_eng.tracks[4].decay = 75; g_eng.tracks[4].level = 72;
    g_eng.tracks[5].voice = 7u; /* PadWv */                     g_eng.tracks[5].tone = 55; g_eng.tracks[5].decay = 85; g_eng.tracks[5].level = 70;
    g_eng.tracks[6].voice = (uint8_t)((pk.voice[2] + 4u) % 8u); g_eng.tracks[6].tone = 60; g_eng.tracks[6].decay = 75; g_eng.tracks[6].level = 68;
    g_eng.tracks[7].voice = (uint8_t)((pk.voice[3] + 6u) % 8u); g_eng.tracks[7].tone = 65; g_eng.tracks[7].decay = 50; g_eng.tracks[7].level = 72;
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
        sB.cyclesIdx[t] = 1;
        for (uint8_t b = 0; b < RED_NUM_BLOCKS; b++) red::blockInit(sB.blocks[t][b], RED_BLK_NONE);
        if (pk.blk0[t] > 0 && pk.blk0[t] < RED_NUM_SNIPPETS) {
            const red::SnippetDef &sn = red::kSnippets[pk.blk0[t]];
            sB.blocks[t][0].type = sn.blk_type;
            for (int j = 0; j < 4; j++) sB.blocks[t][0].p[j] = sn.p[j];
        }
    }
    /* Populate Bank 2 layers (T5 SUB, T6 PAD, T7 SYN, T8 PRC) so Scene D Drop hits with all 8 tracks */
    {
        red::GridSlot g[4] = { red::mkSlot(RED_NODE_NOTE, 0), red::mkSlot(RED_NODE_HOLD), red::mkSlot(RED_NODE_NOTE, 4), red::mkSlot(RED_NODE_HOLD) };
        red::buildCompressedTree(sB.trees[4], g, 4, 2.0f); sB.cyclesIdx[4] = 2;
        red::GridSlot gp[4] = { red::mkSlot(RED_NODE_NOTE, 0), red::mkSlot(RED_NODE_HOLD), red::mkSlot(RED_NODE_NOTE, 2), red::mkSlot(RED_NODE_HOLD) };
        red::buildCompressedTree(sB.trees[5], gp, 4, 2.0f); sB.cyclesIdx[5] = 2;
        red::GridSlot gs[8] = {
            red::mkSlot(RED_NODE_REST), red::mkSlot(RED_NODE_NOTE, 9), red::mkSlot(RED_NODE_REST), red::mkSlot(RED_NODE_NOTE, 7),
            red::mkSlot(RED_NODE_REST), red::mkSlot(RED_NODE_NOTE, 4), red::mkSlot(RED_NODE_NOTE, 5), red::mkSlot(RED_NODE_REST)
        };
        red::buildCompressedTree(sB.trees[6], gs, 8, 1.0f); sB.cyclesIdx[6] = 1;
        red::GridSlot gd[8] = {
            red::mkSlot(RED_NODE_NOTE, 2, false), red::mkSlot(RED_NODE_NOTE, 3, false), red::mkSlot(RED_NODE_REST), red::mkSlot(RED_NODE_NOTE, 2, false),
            red::mkSlot(RED_NODE_NOTE, 3, false), red::mkSlot(RED_NODE_REST), red::mkSlot(RED_NODE_NOTE, 2, false), red::mkSlot(RED_NODE_NOTE, 3, false)
        };
        red::buildCompressedTree(sB.trees[7], gd, 8, 1.0f); sB.cyclesIdx[7] = 1;
        for (uint8_t t = 4; t < 8u; t++) {
            for (uint8_t b = 0; b < RED_NUM_BLOCKS; b++) red::blockInit(sB.blocks[t][b], RED_BLK_NONE);
        }
        red::blockInit(sB.blocks[6][0], RED_BLK_EUC); sB.blocks[6][0].p[0] = 3; sB.blocks[6][0].p[1] = 8;
        red::blockInit(sB.blocks[7][0], RED_BLK_DEGRADE); sB.blocks[7][0].p[2] = 15; sB.blocks[7][0].p[3] = 25;
    }
    /* Derive Scenes A (Intro), C (Break), D (Drop — all 8 tracks!) coherently */
    red::copyScene(g_eng.scenes[0], sB);
    g_eng.scenes[0].muteMask = (uint8_t)~((1u << 0) | (1u << 3) | (1u << 5));

    red::copyScene(g_eng.scenes[2], sB);
    g_eng.scenes[2].muteMask = (uint8_t)~((1u << 1) | (1u << 2) | (1u << 5) | (1u << 6));

    red::copyScene(g_eng.scenes[3], sB);
    g_eng.scenes[3].muteMask = 0x00u; /* Drop: all 8 tracks! */
    red::blockInit(g_eng.scenes[3].blocks[2][1], RED_BLK_EVERY);
    g_eng.scenes[3].blocks[2][1].p[0] = 2;
    g_eng.scenes[3].blocks[2][1].p[1] = red::EVERY_OCTP;

    g_eng.activeScene  = 1;
    g_eng.pendingScene = -1;
}

uint8_t     red_pack_get_active(void)        { return g_eng.activePack; }
const char *red_pack_name(uint8_t pack_idx)  { return red::kPackNames[pack_idx % RED_NUM_PACKS]; }

const char *red_snippet_code(uint8_t idx) {
    return red::kSnippets[idx % RED_NUM_SNIPPETS].code;
}
const char *red_snippet_desc(uint8_t idx, uint8_t lang) {
    const red::SnippetDef &sn = red::kSnippets[idx % RED_NUM_SNIPPETS];
    return lang ? sn.desc_fr : sn.desc_en;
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
    if (k == 0) {
        int v = (int)g_eng.fx.dly_mix + delta * 5;
        g_eng.fx.dly_mix = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v);
    } else if (k == 1) {
        int v = (int)g_eng.fx.dly_div + delta;
        g_eng.fx.dly_div = (uint8_t)(v < 0 ? 0 : v > 3 ? 3 : v);
    } else if (k == 2) {
        int v = (int)g_eng.fx.dj_filter + delta * 5;
        g_eng.fx.dj_filter = (int8_t)(v < -100 ? -100 : v > 100 ? 100 : v);
    } else if (k == 3) {
        int v = (int)g_eng.fx.crush_drive + delta * 5;
        g_eng.fx.crush_drive = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v);
    }
}
void red_fx_toggle_send(uint8_t trk) {
    if (trk < RED_NUM_TRACKS) g_eng.fx.send_mask ^= (uint8_t)(1u << trk);
}
void red_fx_get(red_fx_cfg_t *out) { if (out) *out = g_eng.fx; }
const char *red_fx_div_name(uint8_t d) { return red::kDlyDivNames[d % 4u]; }

void red_lfo_adjust(uint8_t k, int32_t delta) {
    if (k == 0) {
        int v = (int)g_eng.lfo.rate_idx + delta;
        g_eng.lfo.rate_idx = (uint8_t)(v < 0 ? 0 : v > 4 ? 4 : v);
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
const char *red_lfo_rate_name(uint8_t idx)     { return red::kLfoRateNames[idx % 5u]; }
const char *red_lfo_wave_name(uint8_t w)       { return red::kLfoWaveNames[w % RED_LFO_WAVE_COUNT]; }
const char *red_lfo_target_name(uint8_t tgt)   { return red::kLfoTgtNames[tgt % RED_LFO_TGT_COUNT]; }

/* ---- Blocks ---- */
uint8_t red_block_get_type(uint8_t trk, uint8_t slot) {
    if (trk >= RED_NUM_TRACKS || slot >= RED_NUM_BLOCKS) return RED_BLK_NONE;
    return red::curScene().blocks[trk][slot].type;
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
            static const char *const A[4] = {"rev", "f2", "oct", "mut"};
            p = red::cpyS(p, end, ".ev(");
            p = red::cpyI(p, end, blk.p[0]);
            p = red::cpyS(p, end, ",");
            p = red::cpyS(p, end, A[blk.p[1] % 4]);
            p = red::cpyS(p, end, ")");
        } else if (blk.type == RED_BLK_DEGRADE) {
            p = red::cpyS(p, end, ".deg(");
            p = red::cpyI(p, end, blk.p[2]);
            p = red::cpyS(p, end, ")");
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
        p = red::cpyS(p, end, red::kDlyDivNames[g_eng.fx.dly_div % 4u]);
        p = red::cpyS(p, end, ")");
    }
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
        a.density = (uint8_t)(v < 1 ? 1 : v > 8 ? 8 : v);
    } else if (k == 2) {
        int v = (int)a.range + delta;
        a.range = (uint8_t)(v < 1 ? 1 : v > 2 ? 2 : v);
    } else if (k == 3) {
        int v = ((int)a.seed + delta) % 32;
        if (v < 0) v += 32;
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
        g_eng.tracks[a.track].pendingCyclesIdx = 1;
        g_eng.tracks[a.track].hasPending = true;
    } else {
        red::curScene().trees[a.track].copyFrom(a.previewTree);
        red::curScene().cyclesIdx[a.track] = 1;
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

/* ---- Draft Editor ("Piano -> Code") ---- */
void red_draft_begin(uint8_t trk, uint8_t mode) {
    if (trk >= RED_NUM_TRACKS) return;
    red::DraftEditor &d = g_eng.draft;
    d.mode         = mode;
    d.track        = trk;
    d.gridIdx      = 1;
    d.cyclesIdx    = 1;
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
    else if (k == 1) { int v = (int)d.cyclesIdx + delta; d.cyclesIdx = (uint8_t)(v < 0 ? 0 : v > 3 ? 3 : v); }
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
    float cyc = red::kCycleLens[d.cyclesIdx % 4u];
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

/* ---- Compact Variable-Length Flash Persistence (v3, 8 tracks x 4 scenes <= 3840 B) ---- */
static const uint32_t kPersistMagicV3 = 0x33444552u; /* "RED3" */

uint32_t red_state_save(void *dst, uint32_t max_len) {
    if (!dst || max_len < 128u) return 0u;
    uint8_t *b = (uint8_t *)dst;
    uint32_t p = 0;
    auto put8  = [&](uint8_t v)  { if (p < max_len) b[p++] = v; };
    auto put16 = [&](uint16_t v) { put8((uint8_t)(v & 0xFFu)); put8((uint8_t)(v >> 8)); };
    auto put32 = [&](uint32_t v) { put16((uint16_t)(v & 0xFFFFu)); put16((uint16_t)(v >> 16)); };

    put32(kPersistMagicV3);
    put16(3u);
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
    }

    for (uint32_t s = 0; s < RED_NUM_SCENES; s++) {
        const red::SceneData &sc = g_eng.scenes[s];
        put8(sc.muteMask);
        for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
            put8(sc.cyclesIdx[t]);
            /* Compact blocks: only serialize non-NONE blocks! */
            uint8_t bmask = 0;
            for (uint32_t k = 0; k < RED_NUM_BLOCKS; k++) {
                if (sc.blocks[t][k].type != RED_BLK_NONE) bmask |= (uint8_t)(1u << k);
            }
            put8(bmask);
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

int red_state_load(const void *src, uint32_t len) {
    if (!src || len < 64u) return -1;
    const uint8_t *b = (const uint8_t *)src;
    uint32_t p = 0;
    auto get8  = [&]() -> uint8_t  { return (p < len) ? b[p++] : 0u; };
    auto get16 = [&]() -> uint16_t { uint16_t lo = get8(); return (uint16_t)(lo | ((uint16_t)get8() << 8)); };
    auto get32 = [&]() -> uint32_t { uint32_t lo = get16(); return lo | ((uint32_t)get16() << 16); };

    if (get32() != kPersistMagicV3) return -2;
    if (get16() != 3u) return -3;

    red_engine_set_bpm((float)get16() * 0.1f);
    uint8_t gr = get8(), gs = get8();
    red_engine_set_global_scale(gr, gs);
    red_engine_set_prog(get8());
    g_eng.activePack   = (uint8_t)(get8() % RED_NUM_PACKS);
    red_engine_set_lang(get8());
    g_eng.activeScene  = (uint8_t)(get8() % RED_NUM_SCENES);
    g_eng.pendingScene = -1;
    g_eng.songEnabled  = (get8() != 0);
    g_eng.songBarsIdx  = (uint8_t)(get8() % 4u);
    for (uint32_t i = 0; i < RED_SONG_LEN; i++) g_eng.songChain[i] = (uint8_t)(get8() % (RED_NUM_SCENES + 1u));

    g_eng.fx.dly_mix     = get8();
    g_eng.fx.dly_div     = (uint8_t)(get8() % 4u);
    g_eng.fx.dj_filter   = (int8_t)get8();
    g_eng.fx.crush_drive = get8();
    g_eng.fx.send_mask   = get8();

    g_eng.lfo.rate_idx   = (uint8_t)(get8() % 5u);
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
        rt.hasPending = false;
    }

    for (uint32_t s = 0; s < RED_NUM_SCENES; s++) {
        red::SceneData &sc = g_eng.scenes[s];
        sc.muteMask = get8();
        for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
            sc.cyclesIdx[t] = (uint8_t)(get8() % 4u);
            uint8_t bmask = get8();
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

uint32_t red_state_hash(void) {
    uint32_t h = 2166136261u;
    auto mix = [&](uint32_t v) { h = (h ^ v) * 16777619u; };
    mix((uint32_t)(g_eng.bpm * 10.0f));
    mix(g_eng.globalRoot | ((uint32_t)g_eng.globalScale << 8) | ((uint32_t)g_eng.progId << 16) | ((uint32_t)g_eng.lang << 24));
    mix(g_eng.activeScene | ((uint32_t)(g_eng.songEnabled ? 1u : 0u) << 4) | ((uint32_t)g_eng.songBarsIdx << 8));
    for (uint32_t i = 0; i < RED_SONG_LEN; i++) mix(g_eng.songChain[i]);
    mix(g_eng.fx.dly_mix | ((uint32_t)g_eng.fx.dly_div << 8) | ((uint32_t)(uint8_t)g_eng.fx.dj_filter << 16) | ((uint32_t)g_eng.fx.crush_drive << 24));
    mix(g_eng.fx.send_mask | ((uint32_t)g_eng.lfo.rate_idx << 8) | ((uint32_t)g_eng.lfo.wave << 12) | ((uint32_t)g_eng.lfo.depth << 16) | ((uint32_t)g_eng.lfo.target << 24));
    for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
        const red::TrackRuntime &rt = g_eng.tracks[t];
        mix((uint32_t)(uint8_t)rt.transpose | ((uint32_t)rt.voice << 8) | ((uint32_t)rt.tone << 12) | ((uint32_t)rt.decay << 20));
        mix(rt.level);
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
