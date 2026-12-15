/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-ARCAVE's MUTABLE sound engine: see mv.h. Every choice of what each engine is given (the per-engine defaults, the
 * strikes, the levels) is FM-ARCAVE's (Claude, 2026-12-13); the engines are Mutable Instruments' code as Mutable Dreams
 * keeps it (third_party/, their notices kept), and Mutable Dreams' own soft voices written again here (soft_render). Compiled with the FPU (-mcpu=r3 -mfprev1) on the FM-1, as C++11 with
 * no exceptions, no RTTI and no allocation: each slot's engine is built in place in the memory mv_attach was given. */
#include "mv.h"
#include <math.h>
#include <string.h>
#include <new>
#include "plaits/dsp/engine/additive_engine.h"
#include "plaits/dsp/engine/virtual_analog_engine.h"
#include "plaits/dsp/engine/grain_engine.h"
#include "plaits/dsp/engine/swarm_engine.h"
#include "plaits/dsp/drums/analog_bass_drum.h"
#include "plaits/dsp/drums/analog_snare_drum.h"
#include "plaits/dsp/drums/hi_hat.h"
#include "plaits/dsp/oscillator/sine_oscillator.h"
#include "plaits/resources.h"
#include "stmlib/dsp/units.h"
#include "stmlib/utils/buffer_allocator.h"

extern "C" void __cxa_pure_virtual(void) { for (;;) { } }   /* (never called: every engine is a whole class) */

namespace {

/* FM-ARCAVE's waves (ac_synth.h's enum, which checks these with _Static_assert) */
enum { W_SINE, W_TRI, W_SQUARE, W_SAW, W_NOISE, W_HAT, W_FM, W_PD, W_SYNC, W_RING, W_FOLD, W_SUB, W_NES, W_METAL,
       W_CRACK, W_STRING, W_PIPE, W_VOICE, W_SWARM };

const unsigned N = 32;                           /* a block, as FM-ARCAVE's */
bool half_rate;                                  /* (mv_half) */
typedef plaits::HiHat<plaits::SquareNoise, plaits::SwingVCA, false, true> Hat;

struct Swarm { plaits::SwarmEngine eng; plaits::SwarmVoice grain[plaits::kNumSwarmVoices]; };   /* (its grains in the union, not in mem) */
const unsigned MEM_FLOATS = 72;                  /* what an engine asks its allocator for: the analog's block (64), the
                                                    additive's 24 harmonics */
/* (2026-12-15, 24 slots where 16 were) each engine with the working memory it asks for, so SWARM, the largest, which
   asks for none, does not carry the others' */
struct Additive { plaits::AdditiveEngine eng; float mem[MEM_FLOATS]; };
struct Analog { plaits::VirtualAnalogEngine eng; float mem[MEM_FLOATS]; };
struct Grain { plaits::GrainEngine eng; float mem[MEM_FLOATS]; };
union Engine {
    Additive additive; Analog va; Grain grain; Swarm swarm;
    plaits::AnalogBassDrum kick;
    plaits::AnalogSnareDrum snare; Hat hat;   /* (the soft voices need none: their phases are the slot's) */
    Engine() { }
    ~Engine() { }
};

struct Slot {
    Engine e;
    float f0, timbre, morph, harm, accent, gain, damping, strike, noise_lp, dc;
    float ph0, ph1, ph2, drift, slow;            /* (the soft voices') three sines' phases, the slow drift's, a second noise filter */
    float swoff;                                 /* (MVM_SWELL) where in the slow swell this note is, 0..1 of a turn */
    float hl;                                    /* (mv_half) the last sample of the half-rate block before */
    uint32_t rng, model, wave, first, held, swell;
};

Slot *slots;                                     /* (in the memory mv_attach was given) */
volatile uint32_t nslots;
uint32_t clock_blocks;                           /* (mv_clock) blocks since power-on, for the slow swell */
float buf_out[N], buf_aux[N], buf_a[N], buf_b[N];   /* one engine renders at a time on a core: the first core's (the
                                                    second's, 2026-12-14 round 3, its own: mv_block_on) */

inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float inc_to_f(uint32_t inc) { return (float)inc * (1.0f / 4294967296.0f); }   /* cycles a sample */
inline float f_to_note(float f)                  /* MIDI note of f (cycles a sample at 44.1 kHz) */
{
    return 69.0f + 12.0f * log2f(clampf(f, 1e-5f, 0.49f) * (44100.0f / 440.0f));
}
inline float u8(uint32_t v) { return (float)(v > 255u ? 255u : v) * (1.0f / 255.0f); }
inline float noise(uint32_t &r) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return (float)(r >> 8) * (1.0f / 8388608.0f) - 1.0f; }

inline void organ_shape(float &timbre, float &morph, float m)
{
    const float slope = 0.01f + 1.99f * m * m * m, margin = 1.0f / slope - 1.0f;
    morph = m;
    timbre = margin > 0.0f ? 0.5f * margin / (23.0f + margin) : 0.0f;
}

/* how long the note was asked to ring, 0..1 (40 ms .. 6 s), for the engines that ring by themselves */
inline float ring_of(uint32_t dur_ms) { return clampf(log2f((float)(dur_ms < 40u ? 40u : dur_ms) / 40.0f) / 7.2f, 0.0f, 1.0f); }

/* each engine's level in the place of each of FM-ARCAVE's waves, in quarters of a dB: the engine's held A3 as loud as
   that wave's (mv_level.h, written by tests/mutable_waves.py --write from every engine on every wave) */
#include "mv_level.h"
static_assert(MV_LEVEL_MODELS == MVM_KICK - 1, "mv_level.h: its rows are HARMONIC .. BREATH");
/* the drums, which stand in for no wave: their level beside FM-ARCAVE's noises, measured on the room's own voices
   (tests/mutable_level.py) */
const float DRUM[3] = { 1.0f, 3.0f, 2.2f };      /* KICK, SNARE, HAT */
inline float level_of(uint32_t model, uint32_t wave, float note, uint32_t held)
{
    const uint32_t w = wave < MV_LEVEL_WAVES ? wave : 0u, e = model - 1u;   /* (the tables' rows: HARMONIC first) */
    if (model >= MVM_KICK) return DRUM[model - MVM_KICK];   /* (a drum: its own level, beside FM-ARCAVE's noises) */
    const int8_t (*lv)[MV_LEVEL_WAVES] = held ? MV_LEVEL : MV_LEVEL_T;
    const int8_t (*tl)[2] = held ? MV_TILT : MV_TILT_T;
    const float oct = clampf((note - 57.0f) * (1.0f / 12.0f), -4.0f, 4.0f);
    const uint32_t up = oct > 0.0f;
    float q = (float)lv[e][w] + oct * (float)(tl[e][up] + tl[MV_LEVEL_MODELS + w][up]);
    if (model == MVM_FORMANT && note > 81.0f) q += 2.0f * (note - 81.0f);   /* (its formants stay where a voice's are:
                                                    past A5 the note leaves them and it loses 6 dB an octave; THE GEODE's
                                                    sparkle, D7 to D8) */
    return stmlib::SemitonesToRatio(clampf(q, -160.0f, 160.0f) * (0.25f * 12.0f / 6.0206f));   /* (40 dB at most) */
}

/* Mutable Dreams' own soft voices (app/dsp/dreams.cpp, three of its MD_FELT .. MD_VOWEL, Kid Bunka, MIT / GPL-3.0:
   the three FM-ARCAVE's instruments take since 2026-12-14; FELT, VELVET KEYS, REED, MELLOW and VOWEL went out with the
   engines none took), written again as it renders them, at FM-ARCAVE's block: tone, harm and shape as it names them
   (the slot's timbre, harm and morph), i its voice's number (here the slot's, for the slow drifts' rates). Left out:
   what reads Mutable Dreams' own amplitude envelope and its BREATHE. Each one's tone, harm and shape when it stands in for a wave with no TONE, the softest it has (FM-ARCAVE's
   choice): */
const float SOFT[MVM_BREATH - MVM_SILK + 1][3] = {
    {0.30f, 0.45f, 0.60f},                       /* SILK: the two either side half as far as they go, drifting */
    {0.35f, 0.30f, 0.50f},                       /* AERO: half the breath it can take */
    {0.35f, 0.30f, 0.40f},                       /* BREATH: the reed, a third of the way to the sea */
};
inline float soft_tone(float t) { return 0.15f + 0.6f * t; }   /* (a wave's TONE: never all the way dark or bright) */
inline float pgain(float f) { return clampf((0.45f - f) * 10.0f, 0.0f, 1.0f); }   /* (Mutable Dreams' partial_gain: a
                                                    partial fades out before it reaches Nyquist) */
inline float adv(float &p, float f) { p += f; if (p >= 1.0f) p -= 1.0f; return p; }
inline void drift_on(float &d, float secs) { d += (float)N / (44100.0f * secs); if (d >= 1.0f) d -= 1.0f; }
using plaits::Sine;
void soft_render(Slot &v, unsigned i, float f, float *o)
{
    const float tone = v.timbre, harm = v.harm, shape = v.morph;
    unsigned k;
    switch (v.model) {
    case MVM_SILK: {                             /* a steady middle and a sine drifting either side of it */
        drift_on(v.drift, 5.0f + 0.91f * (float)i);
        const float d = Sine(v.drift) * shape, spread = 0.004f + 0.014f * harm;
        const float l = f * (1.0f - spread + 0.003f * d), r = f * (1.0f + spread + 0.004f * d);
        const float third = 0.14f * tone * pgain(3.0f * f), ens = 0.15f + 0.06f * shape;
        for (k = 0; k < N; k++) {
            const float p = adv(v.ph0, f);
            o[k] = 0.49f * Sine(p) - third * Sine(3.0f * p) + ens * (Sine(adv(v.ph1, l)) + Sine(adv(v.ph2, r)));
        }
        break;
    }
    case MVM_AERO: {                             /* a blown tube: tapered partials and a two-pole breath */
        drift_on(v.drift, 8.0f + (float)i);
        const float df = f * stmlib::SemitonesToRatio(0.06f * shape * Sine(v.drift));
        const float h2 = (0.03f + 0.19f * tone) * pgain(df * 2.0f), h3 = 0.08f * harm * tone * pgain(df * 3.0f);
        const float pole = 0.012f + 0.055f * tone, air = 0.08f + 0.16f * shape;
        for (k = 0; k < N; k++) {
            const float p = adv(v.ph0, df);
            v.noise_lp += (noise(v.rng) - v.noise_lp) * pole; v.slow += (v.noise_lp - v.slow) * (0.35f * pole);
            o[k] = 0.62f * Sine(p) + h2 * Sine(p * 2.0f) + h3 * Sine(p * 3.0f) + air * (v.noise_lp - v.slow);
        }
        break;
    }
    default: {                                   /* MVM_BREATH: soft breath, like the sea, over a reed */
        const float c = 0.008f + 0.11f * tone * tone, rc = 0.20f * shape * pgain(f * 3.0f);
        for (k = 0; k < N; k++) {
            const float p = adv(v.ph0, f);
            v.noise_lp += (noise(v.rng) - v.noise_lp) * c; v.slow += (v.noise_lp - v.slow) * 0.0008f;
            const float air = (v.noise_lp - v.slow) * 2.3f, reed = 0.56f * Sine(p) + rc * Sine(p * 3.0f);
            o[k] = reed + (air - reed) * harm;
        }
        break;
    }
    }
}

}  // namespace

extern "C" uint32_t mv_slot_bytes(void) { return (uint32_t)sizeof(Slot); }

extern "C" uint32_t mv_attach(void *mem, uint32_t bytes)
{
    uint32_t n;
    nslots = 0;                                  /* (the audio sees none from here: the main loop lays them out) */
    if (!mem) { slots = 0; return 0; }
    n = bytes / (uint32_t)sizeof(Slot);
    if (n > MV_SLOTS_MAX) n = MV_SLOTS_MAX;
    slots = static_cast<Slot *>(mem);
    for (uint32_t i = 0; i < n; i++) { memset(static_cast<void *>(&slots[i]), 0, sizeof(Slot)); slots[i].rng = 0x9E3779B9u * (i + 1u); }
    __asm__ volatile("" ::: "memory");
    nslots = n;
    return n;
}

extern "C" const char *mv_name(uint32_t model)
{
    static const char *const NAME[MVM_N] = {"ARCAVE", "HARMONIC", "ANALOG", "FORMANT", "SWARM", "SILK", "AERO", "BREATH",
                                            "KICK", "SNARE", "HAT"};
    return model < MVM_N ? NAME[model] : "?";
}

extern "C" void mv_begin(uint32_t s, uint32_t model, uint32_t inc, uint32_t vel, uint32_t wave, uint32_t ratio,
                         uint32_t dur_ms, uint32_t tone)
{
    const uint32_t held = (model & MVM_HELD) != 0, swell = (model & MVM_SWELL) != 0, lane = model >> 8 & 15u;
    model &= 15u;
    if (s >= nslots || model == MVM_NONE || model >= MVM_N) return;
    Slot &v = slots[s];
    const float t = wave >= W_FM ? u8(tone) : -1.0f;   /* (-1: a wave with no TONE: the engine's own colour) */
    const float ring = ring_of(dur_ms);
    (void)ratio;                                 /* (FM's, which went 2026-12-14) */
    v.model = model; v.wave = wave; v.first = 1;
    v.f0 = inc_to_f(inc); v.accent = 0.35f + 0.65f * u8(vel); v.held = held;
    v.gain = level_of(model, wave, f_to_note(v.f0), held);
    v.noise_lp = 0.0f; v.strike = held ? 0.0f : 1.0f; v.dc = 0.0f;
    v.swell = swell;                             /* (each place's notes at its own point of the swell, a chord's a little apart) */
    v.swoff = 0.29f * (float)lane + 0.05f * (float)((int)f_to_note(v.f0) % 12);
    memset(static_cast<void *>(&v.e), 0, sizeof v.e);
    switch (model) {
    case MVM_HARMONIC:                           /* an organ of 24 sines: the note's own the strongest, the rest falling away */
        { stmlib::BufferAllocator a(v.e.additive.mem, sizeof v.e.additive.mem);
          new (&v.e.additive.eng) plaits::AdditiveEngine(); v.e.additive.eng.Init(&a); v.e.additive.eng.Reset(); }
        v.harm = 0.0f;
        organ_shape(v.timbre, v.morph, t >= 0.0f ? 0.46f - 0.16f * t : wave == W_SINE ? 0.8f : wave == W_TRI ? 0.46f : 0.32f);
        break;
    case MVM_ANALOG: {                           /* two oscillators a few cents apart: a triangle-to-saw and a square */
        stmlib::BufferAllocator a(v.e.va.mem, sizeof v.e.va.mem);
        new (&v.e.va.eng) plaits::VirtualAnalogEngine(); v.e.va.eng.Init(&a);
        v.harm = 0.515f;
        switch (wave) {
        case W_SAW: case W_SUB: case W_SWARM: v.morph = 0.42f; v.timbre = 0.0f; break;
        case W_SQUARE: v.morph = 1.0f; v.timbre = 0.38f; break;
        case W_SYNC: v.morph = 0.42f; v.timbre = 0.5f + 0.45f * (t >= 0.0f ? t : 0.4f); break;
        case W_PD: case W_FOLD: v.morph = 0.12f + 0.3f * (t >= 0.0f ? t : 0.5f); v.timbre = 0.0f; break;
        default: v.morph = 0.0f; v.timbre = 0.0f; break;   /* (sine, triangle: the triangle, the softest it has) */
        }
        break;
    }
    case MVM_FORMANT:                            /* two grainlets: a voice's formants, TONE the vowel */
        { stmlib::BufferAllocator a(v.e.grain.mem, sizeof v.e.grain.mem);
          new (&v.e.grain.eng) plaits::GrainEngine(); v.e.grain.eng.Init(&a); v.e.grain.eng.main_only = true; }   /* (its aux unheard) */
        v.timbre = t >= 0.0f ? 0.32f + 0.3f * t : 0.4f; v.harm = 0.62f; v.morph = 0.35f;
        break;
    case MVM_SWARM:                              /* eight drifting sawtooth grains */
        { stmlib::BufferAllocator g(v.e.swarm.grain, sizeof v.e.swarm.grain);
          new (&v.e.swarm.eng) plaits::SwarmEngine(); v.e.swarm.eng.Init(&g); v.e.swarm.eng.Reset();
          v.e.swarm.eng.main_only = true; }
        v.timbre = 0.55f; v.harm = t >= 0.0f ? 0.18f + 0.5f * t : 0.3f; v.morph = 0.85f;
        break;
    case MVM_KICK:
        new (&v.e.kick) plaits::AnalogBassDrum(); v.e.kick.Init();
        v.f0 = clampf(v.f0 * 0.5f, 38.0f / 44100.0f, 95.0f / 44100.0f);
        v.timbre = 0.45f; v.damping = 0.35f + 0.5f * ring;
        break;
    case MVM_SNARE:
        new (&v.e.snare) plaits::AnalogSnareDrum(); v.e.snare.Init();
        v.f0 = clampf(v.f0, 140.0f / 44100.0f, 320.0f / 44100.0f);
        v.timbre = 0.5f; v.damping = 0.45f + 0.4f * ring;   /* (its own decay longer than a short note: the note's envelope shapes it) */
        break;
    case MVM_SILK: case MVM_AERO: case MVM_BREATH: {   /* Mutable Dreams' soft voices: TONE their tone, the rest each one's
                                                    softest */
        const float *d = SOFT[model - MVM_SILK];
        v.timbre = t >= 0.0f ? soft_tone(t) : d[0]; v.harm = d[1]; v.morph = d[2];
        v.ph0 = v.ph1 = v.ph2 = v.slow = 0.0f; v.drift = 0.17f * (float)(s % 6u);
        break;
    }
    default:                                     /* MVM_HAT */
        new (&v.e.hat) Hat(); v.e.hat.Init();
        v.f0 = clampf(v.f0, 320.0f / 44100.0f, 1200.0f / 44100.0f);
        v.timbre = 0.6f; v.damping = 0.45f + 0.4f * ring;
        break;
    }
}

extern "C" void mv_block_on(uint32_t s, uint32_t inc, uint32_t tone, int32_t *out, float *scr)
{
    float *const sa = scr ? scr + 2u * N : buf_a, *const sb = scr ? scr + 3u * N : buf_b;
    unsigned i;
    if (s >= nslots) { for (i = 0; i < N; i++) out[i] = 0; return; }
    Slot &v = slots[s];
    const bool trig = v.first != 0;
    const float f = inc_to_f(inc);
    float *o = scr ? scr : buf_out, *x = scr ? scr + N : buf_aux;
    bool env = false;
    v.first = 0;
    if (v.wave >= W_FM) {                        /* TONE as it moves now, for the engines that read it per block */
        const float t = u8(tone);
        switch (v.model) {
        case MVM_HARMONIC: organ_shape(v.timbre, v.morph, 0.46f - 0.16f * t); break;
        case MVM_FORMANT: v.timbre = 0.32f + 0.3f * t; break;
        case MVM_SWARM: v.harm = 0.18f + 0.5f * t; break;
        default: if (v.model >= MVM_SILK && v.model <= MVM_BREATH) v.timbre = soft_tone(t); break;
        }
    }
    const float keep = v.timbre;                 /* (the swell's opening is this block's only) */
    float lift = 1.0f;
    if (v.swell) {                               /* MVM_SWELL: a slow swell through the note, 8 s a turn, the same for
                                                    every note of the place's (Ben, 2026-12-14: the sound "can be too
                                                    grating" without it): its tone opens and closes, a filter slowly
                                                    undulating, and it grows and falls a little, 1.5 dB either way */
        float ph = (float)(clock_blocks % 11025u) * (1.0f / 11025.0f) + v.swoff;
        ph -= (float)(int)ph;
        const float up = 0.5f + 0.5f * Sine(ph);
        v.timbre *= 0.45f + 0.55f * up;
        lift = 0.84f + 0.32f * up;
    }
    plaits::EngineParameters p;
    const bool hr = half_rate && v.model >= MVM_HARMONIC && v.model <= MVM_SWARM;   /* (mv_half: these at half the rate) */
    const unsigned n = hr ? N / 2u : N;
    p.trigger = trig ? plaits::TRIGGER_RISING_EDGE : plaits::TRIGGER_LOW;
    p.note = f_to_note(hr ? 2.0f * f : f); p.timbre = v.timbre; p.morph = v.morph; p.harmonics = v.harm; p.accent = v.accent;
    if (hr && v.model == MVM_FORMANT) p.timbre = clampf(p.timbre + 12.0f / 84.0f, 0.0f, 1.0f);   /* (its formant is set in
                                                    the rate's own steps, not by the note: an octave up keeps it in place) */
    if (hr && v.model == MVM_SWARM) p.timbre += 12.0f / 120.0f;   /* (2026-12-15: its grains' pace goes by the samples made,
                                                    twice as fast in half as many) */
    switch (v.model) {
    case MVM_HARMONIC: v.e.additive.eng.plaits::AdditiveEngine::Render(p, o, 0, n, &env); break;
    case MVM_ANALOG: v.e.va.eng.plaits::VirtualAnalogEngine::Render(p, o, 0, n, &env); break;
    case MVM_FORMANT: v.e.grain.eng.plaits::GrainEngine::Render(p, o, x, n, &env); break;
    case MVM_SWARM:
        p.trigger = plaits::TRIGGER_UNPATCHED;   /* (a cloud that goes on, not a burst) */
        v.e.swarm.eng.plaits::SwarmEngine::Render(p, o, x, n, &env); break;
    case MVM_KICK: v.e.kick.Render(false, trig, v.accent, v.f0, v.timbre, v.damping, 0.55f, 0.12f, o, N); break;
    case MVM_SNARE: v.e.snare.Render(false, trig, v.accent, v.f0, v.timbre, v.damping, 0.55f, o, N); break;
    case MVM_HAT: v.e.hat.Render(false, trig, v.accent, v.f0, v.timbre, v.damping, 0.6f, sa, sb, o, N); break;
    default: soft_render(v, s % 6u, f, o); break;   /* (SILK, AERO, BREATH) */
    }
    v.timbre = keep;
    if (hr) {                                    /* 16 to 32: each made sample, and halfway from the one before (from
                                                    the end back, so nothing is read after it is written) */
        const float last = o[n - 1u];
        for (i = n; i-- > 0u; ) {
            const float a = i ? o[i - 1u] : v.hl;
            o[2u * i + 1u] = o[i]; o[2u * i] = 0.5f * (a + o[i]);
        }
        v.hl = last;
    }
    {
        const float g = v.gain * lift * 32767.0f;
        for (i = 0; i < N; i++) {
            float y = o[i] * g;
            v.dc += (y - v.dc) * 0.0014f;        /* (no offset from zero into the voice's envelope: under ~10 Hz out) */
            y -= v.dc;
            if (!(y == y)) y = 0.0f;             /* (never a NaN into the mix) */
            if (y > 36000.0f || y < -36000.0f) { /* (a soft knee, not a hard edge: a peak past 36000 rounds off toward 60000) */
                const float a = y > 0.0f ? y : -y, t = clampf((a - 36000.0f) * (1.0f / 24000.0f), 0.0f, 3.0f);
                const float k = 36000.0f + 24000.0f * (t * (27.0f + t * t) / (27.0f + 9.0f * t * t));   /* (tanh, near enough) */
                y = y > 0.0f ? k : -k;
            }
            out[i] = (int32_t)clampf(y, -60000.0f, 60000.0f);
        }
    }
}

extern "C" void mv_half(uint32_t on) { half_rate = on != 0; }
extern "C" void mv_block(uint32_t s, uint32_t inc, uint32_t tone, int32_t *out) { mv_block_on(s, inc, tone, out, 0); }

extern "C" void mv_clock(uint32_t blocks) { clock_blocks = blocks; }
