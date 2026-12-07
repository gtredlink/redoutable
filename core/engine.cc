/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * Full 4-track continuous-cycle engine, transformation pipeline & Draft Editor.
 * Zero heap allocation, strict single-precision float. */
#include "engine_bridge.h"
#include "pattern_tree.h"
#include "pattern_compress.h"
#include "blocks.h"

namespace red {

static const uint8_t kGridSizes[4]  = {4, 8, 12, 16};
static const float   kCycleLens[4]  = {0.5f, 1.0f, 2.0f, 4.0f};
static const int8_t  kTrackOct[4]   = {2, 4, 5, 3}; /* T1:Bass(C2), T2:Pluck(C4), T3:Lead(C5), T4:Drums */

struct Track {
    PatternTree activeTree;
    PatternTree pendingTree;
    bool        hasPending;
    Block       blocks[RED_NUM_BLOCKS];
    bool        muted;
    uint8_t     cyclesIdx;     /* 0:0.5, 1:1, 2:2, 3:4 */
    int8_t      transpose;     /* -12..+12 */
    uint8_t     tone;          /* 0..100 */
    uint8_t     level;         /* 0..100 */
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

struct EngineState {
    float    bpm;
    float    phase;          /* continuous [0.0f, 1.0f) */
    uint32_t cycle;
    bool     playing;
    bool     justStarted;
    uint8_t  globalRoot;     /* 0..11 (C..B) */
    uint8_t  globalScale;    /* red_scale_id_t */
    uint8_t  lang;           /* 0=EN, 1=FR */
    uint8_t  drive;          /* 0..100 */
    Track    tracks[RED_NUM_TRACKS];
    DraftEditor draft;
};

static EngineState g_eng;

static inline float wrap01(float x) {
    while (x < 0.0f) x += 1.0f;
    while (x >= 1.0f) x -= 1.0f;
    return x;
}

/* Apply swing warp to a normalized phase [0..1) */
static inline float applySwing(float p, int16_t swingPct) {
    if (swingPct <= 0) return p;
    /* Warp 8th-note grid pairs: shift midpoint 0.5 -> 0.5 + 0.16 * swing */
    float cell = p * 4.0f;
    int idx = (int)cell;
    float frac = cell - (float)idx;
    float mid = 0.5f + 0.15f * ((float)swingPct * 0.01f);
    float warped;
    if (frac < mid) {
        warped = (frac / mid) * 0.5f;
    } else {
        warped = 0.5f + ((frac - mid) / (1.0f - mid)) * 0.5f;
    }
    return ((float)idx + warped) * 0.25f;
}

static void evalTrack(uint8_t trkIdx, float prevCyclePhase, float currCyclePhase,
                      uint32_t cycleIdx, bool justStarted,
                      red_note_event_t *out, uint32_t maxOut, uint32_t &outCount) {
    Track &trk = g_eng.tracks[trkIdx];
    if (trk.muted || trk.activeTree.isEmpty()) {
        trk.activeLeaf = RED_NO_NODE;
        return;
    }

    /* 1. Pre-evaluation time modifiers from EVERY & DEGRADE/TIME blocks */
    float speed = 1.0f;
    bool  rev   = false;
    int16_t dropProb = 0;
    int16_t swingPct = 0;
    int16_t extraOct = 0;
    bool    condMute = false;

    const Block *eucBlk   = nullptr;
    const Block *scaleBlk = nullptr;

    for (uint32_t b = 0; b < RED_NUM_BLOCKS; b++) {
        const Block &blk = trk.blocks[b];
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
        trk.activeLeaf = RED_NO_NODE;
        return;
    }

    /* Map global cycle phase into pattern phase (respecting tree.cycles() and speed) */
    float totalCycles = trk.activeTree.cycles();
    float effSpeed = speed / totalCycles;
    float absPrev = ((float)cycleIdx + prevCyclePhase) * effSpeed;
    float absCurr = ((float)cycleIdx + currCyclePhase) * effSpeed;
    if (currCyclePhase < prevCyclePhase) {
        /* Wrapped across cycle boundary: prev was in cycleIdx-1 */
        absPrev = ((float)(cycleIdx > 0 ? cycleIdx - 1u : 0u) + prevCyclePhase) * effSpeed;
    }
    float pPrev = absPrev - (float)(uint32_t)absPrev;
    float pCurr = absCurr - (float)(uint32_t)absCurr;

    if (swingPct > 0) {
        pPrev = applySwing(pPrev, swingPct);
        pCurr = applySwing(pCurr, swingPct);
    }
    if (rev) {
        /* Reverse time: [pPrev, pCurr) moving forward corresponds to (1-pCurr, 1-pPrev] */
        float rp0 = wrap01(1.0f - pCurr);
        float rp1 = wrap01(1.0f - pPrev);
        pPrev = rp0;
        pCurr = rp1;
    }

    EvalEvent rawEv[8];
    uint32_t  nEv = 0;

    if (eucBlk != nullptr) {
        /* Euclidean mode: step through `steps` per cycle; on each Euclidean pulse,
         * sample the active leaf in the PatternTree at that step's phase! */
        int32_t pulses = eucBlk->p[0];
        int32_t steps  = eucBlk->p[1] > 0 ? eucBlk->p[1] : 1;
        int32_t rot    = eucBlk->p[2];
        int32_t prob   = eucBlk->p[3];

        uint32_t curStep = (uint32_t)(pCurr * (float)steps);
        if (curStep >= (uint32_t)steps) curStep = (uint32_t)(steps - 1);

        bool stepped = (!trk.eucInitialized) || (curStep != trk.lastEucStep);
        trk.eucInitialized = true;
        trk.lastEucStep = (uint8_t)curStep;

        /* Always update activeLeaf for UI */
        uint8_t leaf = RED_NO_NODE;
        trk.activeTree.evaluate(pCurr, pCurr, false, rawEv, 0, &leaf);
        trk.activeLeaf = leaf;

        if (stepped && euclidHit(curStep, pulses, steps, rot) && trk.rng.chance(prob)) {
            if (leaf != RED_NO_NODE && trk.activeTree.node(leaf).type == RED_NODE_NOTE) {
                const red_node_t &nd = trk.activeTree.node(leaf);
                rawEv[0].value      = nd.value;
                rawEv[0].velocity   = nd.velocity;
                rawEv[0].flags      = nd.flags;
                rawEv[0].nodeIdx    = leaf;
                rawEv[0].gateCycles = (1.0f / (float)steps) * 0.85f;
                nEv = 1;
            }
        }
    } else {
        trk.eucInitialized = false;
        nEv = trk.activeTree.evaluate(pPrev, pCurr, justStarted, rawEv, 8, &trk.activeLeaf);
    }

    /* 2. Post-evaluation transforms: DEGRADE drop, SCALE / FoxDot global scale, OCT+ */
    uint8_t useScale = scaleBlk ? (uint8_t)scaleBlk->p[0] : g_eng.globalScale;
    uint8_t useRoot  = scaleBlk ? (uint8_t)scaleBlk->p[1] : g_eng.globalRoot;
    int16_t transp   = (int16_t)((scaleBlk ? scaleBlk->p[2] : 0) + (int16_t)trk.transpose);
    int16_t octShift = (int16_t)((scaleBlk ? scaleBlk->p[3] : 0) + extraOct);

    for (uint32_t i = 0; i < nEv && outCount < maxOut; i++) {
        if (dropProb > 0 && trk.rng.chance(dropProb)) {
            continue; /* degraded (dropped) */
        }

        int8_t pitch = rawEv[i].value;
        if (trk.isDrum) {
            /* Drum track: keep pitch as drum ID (0..3 -> Kick/Snare/Hat/Perc) */
            int d = (int)pitch % 4;
            if (d < 0) d += 4;
            pitch = (int8_t)d;
        } else if (rawEv[i].flags & RED_NODE_FLAG_REL) {
            pitch = red_scale_degree_to_midi(pitch, useRoot, useScale,
                                             (int8_t)(kTrackOct[trkIdx] + octShift));
            int m = (int)pitch + (int)transp;
            if (m < 0) m = 0;
            if (m > 127) m = 127;
            pitch = (int8_t)m;
        } else {
            /* Absolute MIDI: apply scale snap if SCALE block is active, plus transp/oct */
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
            /* Subtle velocity humanization */
            int32_t jitter = (int32_t)(trk.rng.next() % 21u) - 10;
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

static void draftRebuildPreview() {
    DraftEditor &d = g_eng.draft;
    uint32_t gsz = kGridSizes[d.gridIdx % 4u];
    float cyc = kCycleLens[d.cyclesIdx % 4u];
    if (d.mode == 1) {
        /* Step-Capture: compress stepGrid[0..gsz-1] */
        buildCompressedTree(d.previewTree, d.stepGrid, gsz, cyc);
    } else if (d.mode == 2) {
        /* Live-Capture: quantize rawEvents -> quantGrid -> compressSlice */
        quantizeToGrid(d.rawEvents, d.rawCount, gsz, cyc,
                       d.relativeMode != 0,
                       g_eng.globalRoot, g_eng.globalScale, kTrackOct[d.track],
                       d.legatoPct, d.quantGrid);
        buildCompressedTree(d.previewTree, d.quantGrid, gsz, cyc);
    }
}

static GridSlot mkSlot(uint8_t type, int8_t val = 0, bool rel = true) {
    return GridSlot{type, val, 100, rel ? (uint8_t)RED_NODE_FLAG_REL : (uint8_t)0};
}

static void loadDefaultGroove() {
    /* T1 (Bass): 0 ~ [0 2] ~ | SCL MIN | EV4 OCT+ */
    {
        GridSlot g[8] = {
            mkSlot(RED_NODE_NOTE, 0), mkSlot(RED_NODE_HOLD),
            mkSlot(RED_NODE_REST),    mkSlot(RED_NODE_REST),
            mkSlot(RED_NODE_NOTE, 0), mkSlot(RED_NODE_NOTE, 2),
            mkSlot(RED_NODE_REST),    mkSlot(RED_NODE_REST)
        };
        buildCompressedTree(g_eng.tracks[0].activeTree, g, 8, 1.0f);
        blockInit(g_eng.tracks[0].blocks[0], RED_BLK_SCALE);
        blockInit(g_eng.tracks[0].blocks[1], RED_BLK_EVERY);
        g_eng.tracks[0].blocks[1].p[1] = EVERY_OCTP;
        blockInit(g_eng.tracks[0].blocks[2], RED_BLK_NONE);
    }
    /* T2 (Pluck): 0 2 [4 5] ~ | EUC 5/8 | EV4 REV */
    {
        GridSlot g[8] = {
            mkSlot(RED_NODE_NOTE, 0), mkSlot(RED_NODE_HOLD),
            mkSlot(RED_NODE_NOTE, 2), mkSlot(RED_NODE_HOLD),
            mkSlot(RED_NODE_NOTE, 4), mkSlot(RED_NODE_NOTE, 5),
            mkSlot(RED_NODE_REST),    mkSlot(RED_NODE_REST)
        };
        buildCompressedTree(g_eng.tracks[1].activeTree, g, 8, 1.0f);
        blockInit(g_eng.tracks[1].blocks[0], RED_BLK_EUC);
        blockInit(g_eng.tracks[1].blocks[1], RED_BLK_EVERY);
        g_eng.tracks[1].blocks[1].p[1] = EVERY_REV;
        blockInit(g_eng.tracks[1].blocks[2], RED_BLK_NONE);
    }
    /* T3 (Lead): [7 5] ~ 4 [2 0] | DEG 20% */
    {
        GridSlot g[8] = {
            mkSlot(RED_NODE_NOTE, 7), mkSlot(RED_NODE_NOTE, 5),
            mkSlot(RED_NODE_REST),    mkSlot(RED_NODE_REST),
            mkSlot(RED_NODE_NOTE, 4), mkSlot(RED_NODE_HOLD),
            mkSlot(RED_NODE_NOTE, 2), mkSlot(RED_NODE_NOTE, 0)
        };
        buildCompressedTree(g_eng.tracks[2].activeTree, g, 8, 1.0f);
        blockInit(g_eng.tracks[2].blocks[0], RED_BLK_DEGRADE);
        blockInit(g_eng.tracks[2].blocks[1], RED_BLK_NONE);
        blockInit(g_eng.tracks[2].blocks[2], RED_BLK_NONE);
    }
    /* T4 (Drums): x - o [- *] | EV4 FAST2 */
    {
        GridSlot g[8] = {
            mkSlot(RED_NODE_NOTE, 0), mkSlot(RED_NODE_HOLD),
            mkSlot(RED_NODE_NOTE, 2), mkSlot(RED_NODE_HOLD),
            mkSlot(RED_NODE_NOTE, 1), mkSlot(RED_NODE_HOLD),
            mkSlot(RED_NODE_NOTE, 2), mkSlot(RED_NODE_NOTE, 3)
        };
        buildCompressedTree(g_eng.tracks[3].activeTree, g, 8, 1.0f);
        blockInit(g_eng.tracks[3].blocks[0], RED_BLK_EVERY);
        g_eng.tracks[3].blocks[0].p[1] = EVERY_FAST2;
        blockInit(g_eng.tracks[3].blocks[1], RED_BLK_NONE);
        blockInit(g_eng.tracks[3].blocks[2], RED_BLK_NONE);
    }
}

} // namespace red

/* ==================== C Bridge ==================== */
using red::g_eng;
extern "C" {

void red_engine_init(void) {
    g_eng.bpm         = 120.0f;
    g_eng.phase       = 0.0f;
    g_eng.cycle       = 0u;
    g_eng.playing     = false;
    g_eng.justStarted = false;
    g_eng.globalRoot  = 0; /* C */
    g_eng.globalScale = RED_SCALE_MIN;
    g_eng.lang        = 1; /* FR default */
    g_eng.drive       = 25;

    for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
        red::Track &trk = g_eng.tracks[t];
        trk.activeTree.clear();
        trk.pendingTree.clear();
        trk.hasPending     = false;
        trk.muted          = false;
        trk.cyclesIdx      = 1; /* 1.0 cycle */
        trk.transpose      = 0;
        trk.tone           = 60;
        trk.level          = 85;
        trk.activeLeaf     = RED_NO_NODE;
        trk.lastEucStep    = 0;
        trk.eucInitialized = false;
        trk.isDrum         = (t == 3u);
        trk.rng            = red::Rng(0x52454431u + t * 7919u);
        for (uint32_t b = 0; b < RED_NUM_BLOCKS; b++) {
            red::blockInit(trk.blocks[b], RED_BLK_NONE);
        }
    }
    g_eng.draft.mode = 0;
    red::loadDefaultGroove();
}

void red_engine_set_bpm(float bpm) {
    if (bpm < 40.0f) bpm = 40.0f;
    if (bpm > 240.0f) bpm = 240.0f;
    g_eng.bpm = bpm;
}
float red_engine_get_bpm(void) { return g_eng.bpm; }

void red_engine_set_playing(int playing) {
    bool p = (playing != 0);
    if (p && !g_eng.playing) {
        g_eng.phase       = 0.0f;
        g_eng.justStarted = true;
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
uint8_t red_engine_get_global_root(void)  { return g_eng.globalRoot; }
uint8_t red_engine_get_global_scale(void) { return g_eng.globalScale; }

void    red_engine_set_lang(uint8_t lang)   { g_eng.lang = (lang != 0) ? 1u : 0u; }
uint8_t red_engine_get_lang(void)           { return g_eng.lang; }
void    red_engine_set_drive(uint8_t drive) { g_eng.drive = (drive > 100u) ? 100u : drive; }
uint8_t red_engine_get_drive(void)          { return g_eng.drive; }

void red_track_adjust_src_param(uint8_t trk, uint8_t k, int32_t delta) {
    if (trk >= RED_NUM_TRACKS || k >= 4u) return;
    red::Track &t = g_eng.tracks[trk];
    if (k == 0) {
        int v = (int)t.cyclesIdx + delta;
        if (v < 0) v = 0;
        if (v > 3) v = 3;
        t.cyclesIdx = (uint8_t)v;
        t.activeTree.setCycles(red::kCycleLens[t.cyclesIdx]);
    } else if (k == 1) {
        int v = (int)t.transpose + delta;
        if (v < -12) v = -12;
        if (v > 12) v = 12;
        t.transpose = (int8_t)v;
    } else if (k == 2) {
        int v = (int)t.tone + delta * 5;
        if (v < 0) v = 0;
        if (v > 100) v = 100;
        t.tone = (uint8_t)v;
    } else if (k == 3) {
        int v = (int)t.level + delta * 5;
        if (v < 0) v = 0;
        if (v > 100) v = 100;
        t.level = (uint8_t)v;
    }
}

int16_t red_track_get_src_param(uint8_t trk, uint8_t k) {
    if (trk >= RED_NUM_TRACKS || k >= 4u) return 0;
    const red::Track &t = g_eng.tracks[trk];
    if (k == 0) return (int16_t)t.cyclesIdx;
    if (k == 1) return (int16_t)t.transpose;
    if (k == 2) return (int16_t)t.tone;
    return (int16_t)t.level;
}
uint8_t red_track_get_tone(uint8_t trk)  { return (trk < RED_NUM_TRACKS) ? g_eng.tracks[trk].tone  : 60u; }
uint8_t red_track_get_level(uint8_t trk) { return (trk < RED_NUM_TRACKS) ? g_eng.tracks[trk].level : 85u; }

void red_track_format_src_param(uint8_t trk, uint8_t k, char *out, uint32_t cap) {
    if (!out || cap == 0 || trk >= RED_NUM_TRACKS || k >= 4u) return;
    const red::Track &t = g_eng.tracks[trk];
    char *p = out, *end = out + cap - 1;
    auto putS = [&](const char *s) { while (*s && p < end) *p++ = *s++; };
    auto putI = [&](int32_t v) {
        char tmp[12]; int n = 0;
        if (v < 0) { if (p < end) *p++ = '-'; v = -v; }
        if (v == 0) { if (p < end) *p++ = '0'; return; }
        while (v > 0 && n < 11) { tmp[n++] = (char)('0' + (v % 10)); v /= 10; }
        while (n > 0 && p < end) *p++ = tmp[--n];
    };
    if (k == 0) {
        static const char *const CL[4] = {"0.5", "1", "2", "4"};
        putS(CL[t.cyclesIdx % 4u]);
    } else if (k == 1) {
        if (t.transpose > 0) putS("+");
        putI((int32_t)t.transpose);
    } else if (k == 2) {
        putI((int32_t)t.tone);
        putS("%");
    } else {
        putI((int32_t)t.level);
        putS("%");
    }
    *p = '\0';
}

/* ---- Compact Binary Flash Persistence (v1, <= 2400 B < PLAT_STORE_MAX 3840 B) ---- */
struct RedPersistTrack {
    uint8_t    root;
    uint8_t    count;
    uint8_t    cycles_idx;
    uint8_t    muted;
    int8_t     transpose;
    uint8_t    tone;
    uint8_t    level;
    uint8_t    _pad;
    red_node_t nodes[RED_MAX_TREE_NODES];
    uint8_t    blk_type[RED_NUM_BLOCKS];
    uint8_t    _pad2;
    int16_t    blk_p[RED_NUM_BLOCKS][4];
};

struct RedPersistBlob {
    uint32_t        magic;        /* "RED1" = 0x31444552 */
    uint16_t        version;      /* 1 */
    uint16_t        bpm_x10;
    uint8_t         global_root;
    uint8_t         global_scale;
    uint8_t         lang;
    uint8_t         drive;
    RedPersistTrack trk[RED_NUM_TRACKS];
};

static const uint32_t kPersistMagic = 0x31444552u;

static void fillPersistBlob(RedPersistBlob &b) {
    b.magic        = kPersistMagic;
    b.version      = 1u;
    b.bpm_x10      = (uint16_t)(g_eng.bpm * 10.0f + 0.5f);
    b.global_root  = g_eng.globalRoot;
    b.global_scale = g_eng.globalScale;
    b.lang         = g_eng.lang;
    b.drive        = g_eng.drive;
    for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
        const red::Track &s = g_eng.tracks[t];
        RedPersistTrack &d = b.trk[t];
        d.root       = s.activeTree.root();
        d.count      = s.activeTree.nodeCount();
        d.cycles_idx = s.cyclesIdx;
        d.muted      = s.muted ? 1u : 0u;
        d.transpose  = s.transpose;
        d.tone       = s.tone;
        d.level      = s.level;
        d._pad       = 0;
        for (uint32_t i = 0; i < RED_MAX_TREE_NODES; i++) {
            d.nodes[i] = s.activeTree.node((uint8_t)i);
        }
        for (uint32_t k = 0; k < RED_NUM_BLOCKS; k++) {
            d.blk_type[k] = s.blocks[k].type;
            for (uint32_t j = 0; j < 4u; j++) d.blk_p[k][j] = s.blocks[k].p[j];
        }
        d._pad2 = 0;
    }
}

uint32_t red_state_save(void *dst, uint32_t max_len) {
    if (!dst || max_len < sizeof(RedPersistBlob)) return 0u;
    RedPersistBlob *b = (RedPersistBlob *)dst;
    fillPersistBlob(*b);
    return (uint32_t)sizeof(RedPersistBlob);
}

int red_state_load(const void *src, uint32_t len) {
    if (!src || len < sizeof(RedPersistBlob)) return -1;
    const RedPersistBlob *b = (const RedPersistBlob *)src;
    if (b->magic != kPersistMagic || b->version != 1u) return -2;

    red_engine_set_bpm((float)b->bpm_x10 * 0.1f);
    red_engine_set_global_scale(b->global_root, b->global_scale);
    red_engine_set_lang(b->lang);
    red_engine_set_drive(b->drive);

    for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
        const RedPersistTrack &s = b->trk[t];
        red::Track &d = g_eng.tracks[t];
        d.activeTree.clear();
        uint8_t cnt = (s.count <= RED_MAX_TREE_NODES) ? s.count : (uint8_t)RED_MAX_TREE_NODES;
        for (uint8_t i = 0; i < cnt; i++) {
            uint8_t idx = d.activeTree.allocNode((red_node_type_t)s.nodes[i].type,
                                                 s.nodes[i].value, s.nodes[i].velocity,
                                                 (s.nodes[i].flags & RED_NODE_FLAG_REL) != 0);
            if (idx != RED_NO_NODE) {
                d.activeTree.node(idx) = s.nodes[i];
            }
        }
        d.activeTree.setRoot(s.root);
        d.cyclesIdx = (uint8_t)(s.cycles_idx % 4u);
        d.activeTree.setCycles(red::kCycleLens[d.cyclesIdx]);
        d.muted     = (s.muted != 0);
        d.transpose = s.transpose;
        d.tone      = (s.tone <= 100u) ? s.tone : 60u;
        d.level     = (s.level <= 100u) ? s.level : 85u;
        d.hasPending = false;
        for (uint32_t k = 0; k < RED_NUM_BLOCKS; k++) {
            d.blocks[k].type = (uint8_t)(s.blk_type[k] % RED_BLK_COUNT);
            for (uint32_t j = 0; j < 4u; j++) d.blocks[k].p[j] = s.blk_p[k][j];
            red::blockClamp(d.blocks[k]);
        }
    }
    return 0;
}

uint32_t red_state_hash(void) {
    /* Streaming FNV-1a over live state (zero stack blob!) */
    uint32_t h = 2166136261u;
    auto mix = [&](uint32_t v) { h = (h ^ v) * 16777619u; };
    mix((uint32_t)(g_eng.bpm * 10.0f));
    mix(g_eng.globalRoot);
    mix(g_eng.globalScale);
    mix(g_eng.lang);
    mix(g_eng.drive);
    for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
        const red::Track &s = g_eng.tracks[t];
        mix(s.cyclesIdx);
        mix(s.muted ? 1u : 0u);
        mix((uint32_t)(uint8_t)s.transpose);
        mix(s.tone);
        mix(s.level);
        mix(s.activeTree.root());
        mix(s.activeTree.nodeCount());
        for (uint8_t i = 0; i < s.activeTree.nodeCount(); i++) {
            const red_node_t &nd = s.activeTree.node(i);
            mix((uint32_t)nd.type | ((uint32_t)(uint8_t)nd.value << 8) |
                ((uint32_t)nd.first_child << 16) | ((uint32_t)nd.next_sibling << 24));
        }
        for (uint32_t b = 0; b < RED_NUM_BLOCKS; b++) {
            mix(s.blocks[b].type);
            for (uint32_t j = 0; j < 4u; j++) mix((uint32_t)(uint16_t)s.blocks[b].p[j]);
        }
    }
    return h;
}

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

    /* Sonic Pi live_loop hot-swap: apply pending patterns cleanly at cycle boundary */
    if (wrapped) {
        for (uint32_t t = 0; t < RED_NUM_TRACKS; t++) {
            if (g_eng.tracks[t].hasPending) {
                g_eng.tracks[t].activeTree.copyFrom(g_eng.tracks[t].pendingTree);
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

void red_track_set_mute(uint8_t trk, int muted) {
    if (trk < RED_NUM_TRACKS) g_eng.tracks[trk].muted = (muted != 0);
}
int red_track_is_muted(uint8_t trk) {
    return (trk < RED_NUM_TRACKS && g_eng.tracks[trk].muted) ? 1 : 0;
}
uint8_t red_track_active_leaf(uint8_t trk) {
    return (trk < RED_NUM_TRACKS) ? g_eng.tracks[trk].activeLeaf : RED_NO_NODE;
}
int red_track_has_pending(uint8_t trk) {
    return (trk < RED_NUM_TRACKS && g_eng.tracks[trk].hasPending) ? 1 : 0;
}

uint8_t red_block_get_type(uint8_t trk, uint8_t slot) {
    if (trk >= RED_NUM_TRACKS || slot >= RED_NUM_BLOCKS) return RED_BLK_NONE;
    return g_eng.tracks[trk].blocks[slot].type;
}
void red_block_set_type(uint8_t trk, uint8_t slot, uint8_t type) {
    if (trk >= RED_NUM_TRACKS || slot >= RED_NUM_BLOCKS) return;
    red::blockInit(g_eng.tracks[trk].blocks[slot], (red_block_type_t)(type % RED_BLK_COUNT));
}
void red_block_adjust_param(uint8_t trk, uint8_t slot, uint8_t k, int32_t delta) {
    if (trk >= RED_NUM_TRACKS || slot >= RED_NUM_BLOCKS) return;
    red::blockAdjust(g_eng.tracks[trk].blocks[slot], k, delta);
}
int16_t red_block_get_param(uint8_t trk, uint8_t slot, uint8_t k) {
    if (trk >= RED_NUM_TRACKS || slot >= RED_NUM_BLOCKS || k >= 4u) return 0;
    return g_eng.tracks[trk].blocks[slot].p[k];
}
const char *red_block_type_name(uint8_t type) { return red::blockTypeName(type); }
const char *red_block_param_label(uint8_t trk, uint8_t slot, uint8_t k) {
    if (trk >= RED_NUM_TRACKS || slot >= RED_NUM_BLOCKS) return "---";
    return red::blockParamLabel(g_eng.tracks[trk].blocks[slot].type, k);
}
void red_block_format_param(uint8_t trk, uint8_t slot, uint8_t k, char *out, uint32_t cap) {
    if (trk >= RED_NUM_TRACKS || slot >= RED_NUM_BLOCKS) {
        if (out && cap) out[0] = '\0';
        return;
    }
    red::blockFormatParam(g_eng.tracks[trk].blocks[slot], k, out, cap);
}

void red_track_format_src(uint8_t trk, char *out, uint32_t cap,
                          uint16_t *hl_start, uint16_t *hl_end) {
    if (trk >= RED_NUM_TRACKS || !out || cap == 0) return;
    const red::Track &t = g_eng.tracks[trk];
    red::formatOneLiner(t.activeTree, out, cap, t.isDrum, t.activeLeaf, hl_start, hl_end);
}

void red_track_format_line(uint8_t trk, char *out, uint32_t cap,
                           uint16_t *hl_start, uint16_t *hl_end) {
    if (trk >= RED_NUM_TRACKS || !out || cap == 0) return;
    const red::Track &t = g_eng.tracks[trk];
    uint32_t pos = red::formatOneLiner(t.activeTree, out, cap, t.isDrum,
                                       t.activeLeaf, hl_start, hl_end);
    for (uint32_t b = 0; b < RED_NUM_BLOCKS; b++) {
        if (t.blocks[b].type == RED_BLK_NONE) continue;
        char tag[24];
        red::blockFormatTag(t.blocks[b], tag, sizeof(tag));
        if (tag[0] && pos + 4u < cap) {
            out[pos++] = ' ';
            out[pos++] = '|';
            out[pos++] = ' ';
            for (const char *s = tag; *s && pos + 1u < cap; s++) {
                out[pos++] = *s;
            }
        }
    }
    out[pos] = '\0';
}

/* ---- Draft Editor ("Piano -> Code") ---- */

void red_draft_begin(uint8_t trk, uint8_t mode) {
    if (trk >= RED_NUM_TRACKS) return;
    red::DraftEditor &d = g_eng.draft;
    d.mode         = mode;
    d.track        = trk;
    d.gridIdx      = 1; /* 8 steps default */
    d.cyclesIdx    = 1; /* 1 cycle default */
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

void red_draft_cancel(void) {
    g_eng.draft.mode = 0;
}

void red_draft_commit(void) {
    red::DraftEditor &d = g_eng.draft;
    if (d.mode == 0 || d.track >= RED_NUM_TRACKS) return;
    red::draftRebuildPreview();
    red::Track &trk = g_eng.tracks[d.track];
    if (g_eng.playing) {
        /* Sonic Pi live_loop quantized hot-swap at next cycle boundary */
        trk.pendingTree.copyFrom(d.previewTree);
        trk.hasPending = true;
    } else {
        trk.activeTree.copyFrom(d.previewTree);
        trk.hasPending = false;
    }
    trk.cyclesIdx = d.cyclesIdx;
    d.mode = 0;
}

void red_draft_adjust_knob(uint8_t k, int32_t delta) {
    red::DraftEditor &d = g_eng.draft;
    if (d.mode == 0) return;
    if (k == 0) {
        int v = (int)d.gridIdx + delta;
        if (v < 0) v = 0;
        if (v > 3) v = 3;
        d.gridIdx = (uint8_t)v;
    } else if (k == 1) {
        int v = (int)d.cyclesIdx + delta;
        if (v < 0) v = 0;
        if (v > 3) v = 3;
        d.cyclesIdx = (uint8_t)v;
    } else if (k == 2) {
        int v = (int)d.relativeMode + delta;
        d.relativeMode = (v > 0) ? 1 : 0;
    } else if (k == 3) {
        int v = (int)d.legatoPct + delta * 10;
        if (v < 0) v = 0;
        if (v > 100) v = 100;
        d.legatoPct = (uint8_t)v;
    }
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
    if (d.stepCount < gsz) d.stepCount++;
    else d.stepCount = 1;
    red::draftRebuildPreview();
}

void red_draft_step_rest(void) {
    red::DraftEditor &d = g_eng.draft;
    if (d.mode != 1) return;
    uint32_t gsz = red::kGridSizes[d.gridIdx % 4u];
    uint32_t pos = d.stepCount % gsz;
    d.stepGrid[pos] = red::mkSlot(RED_NODE_REST);
    if (d.stepCount < gsz) d.stepCount++;
    else d.stepCount = 1;
    red::draftRebuildPreview();
}

void red_draft_step_hold(void) {
    red::DraftEditor &d = g_eng.draft;
    if (d.mode != 1) return;
    uint32_t gsz = red::kGridSizes[d.gridIdx % 4u];
    uint32_t pos = d.stepCount % gsz;
    d.stepGrid[pos] = red::mkSlot(RED_NODE_HOLD);
    if (d.stepCount < gsz) d.stepCount++;
    else d.stepCount = 1;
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
    d.rawCount = 0;
    d.stepCount = 0;
    for (uint32_t i = 0; i < RED_MAX_GRID_SLOTS; i++) {
        d.stepGrid[i]  = red::mkSlot(RED_NODE_REST);
        d.quantGrid[i] = red::mkSlot(RED_NODE_REST);
    }
    red::draftRebuildPreview();
}

void red_draft_get_info(red_draft_info_t *out) {
    if (!out) return;
    const red::DraftEditor &d = g_eng.draft;
    out->active        = d.mode;
    out->track         = d.track;
    out->grid_idx      = d.gridIdx;
    out->cycles_idx    = d.cyclesIdx;
    out->relative_mode = d.relativeMode;
    out->legato_pct    = d.legatoPct;
    out->step_cursor   = d.stepCount;
    out->raw_count     = d.rawCount;
}

void red_draft_format_preview(char *out, uint32_t cap) {
    if (!out || cap == 0) return;
    const red::DraftEditor &d = g_eng.draft;
    red::formatOneLiner(d.previewTree, out, cap, g_eng.tracks[d.track].isDrum);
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

} // extern "C"
