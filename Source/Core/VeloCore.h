// VeloCore.h
// JUCE-free DSP core for Velo: wavetable generator, style randomiser, 808 voice engine, WAV writer.
// Everything lives in this header so it can be unit-tested without JUCE (see tests/core_test.cpp).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

namespace velo
{
constexpr double kPi = 3.14159265358979323846;
constexpr int kRootNote = 29;   // F1 (43.65 Hz): a common 808 tuning that stays audible on small speakers

enum Style { Aggressive = 0, Clean, Dirty, LoFi, Unique, NumStyles };

inline const char* styleName (int s)
{
    static const char* const names[] = { "AGGRESSIVE", "CLEAN", "DIRTY", "LO-FI", "UNIQUE" };
    return names[std::clamp (s, 0, (int) NumStyles - 1)];
}

//==============================================================================
// Small deterministic RNG (splitmix64) so a seed always gives the same 808.
struct Rng
{
    explicit Rng (std::uint32_t seed)
        : state (0x9E3779B97F4A7C15ull ^ ((std::uint64_t) seed * 0xD1B54A32D192ED03ull))
    {
        next();
        next();
    }

    std::uint64_t next() noexcept
    {
        std::uint64_t z = (state += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }

    float uni() noexcept { return (float) (next() >> 40) * (1.0f / 16777216.0f); }
    float range (float lo, float hi) noexcept { return lo + (hi - lo) * uni(); }
    int index (int n) noexcept { return (int) (next() % (std::uint64_t) n); }
    bool chance (float p) noexcept { return uni() < p; }

    std::uint64_t state;
};

//==============================================================================
// Engine parameters. Every continuous value is 0..1 (the UI shows them as percentages).
struct Params
{
    float attack = 0.0f, decay = 0.7f, sustain = 0.3f, release = 0.5f;
    float kick = 0.6f, knock = 0.3f, transient = 0.4f;
    float drive = 0.35f, mix = 0.6f, noise = 0.05f;
    float tone = 0.5f, warp = 0.4f, filter = 0.85f;
    float schain = 0.0f, speed = 0.5f, shape = 0.5f;
    float glide = 0.0f, glideCurve = 0.5f;
    float velo = 0.0f, gain = 0.8f;
    bool mono = true, legato = false, always = false, sync = false, scaled = false;
};

inline bool sameParams (const Params& a, const Params& b)
{
    return a.attack == b.attack && a.decay == b.decay && a.sustain == b.sustain && a.release == b.release
        && a.kick == b.kick && a.knock == b.knock && a.transient == b.transient
        && a.drive == b.drive && a.mix == b.mix && a.noise == b.noise
        && a.tone == b.tone && a.warp == b.warp && a.filter == b.filter
        && a.schain == b.schain && a.speed == b.speed && a.shape == b.shape
        && a.glide == b.glide && a.glideCurve == b.glideCurve && a.velo == b.velo && a.gain == b.gain
        && a.mono == b.mono && a.legato == b.legato && a.always == b.always && a.sync == b.sync
        && a.scaled == b.scaled;
}

// Lock groups: a locked group is left untouched when the lever is pulled.
struct Locks
{
    bool env = false, kick = false, drive = false, tone = false, schain = false, glide = false;
};

//------------------------------------------------------------------------------
// Style ranges used by the lever randomiser.
// Order: attack, decay, sustain, release, kick, knock, transient, drive, mix, noise,
//        tone, warp, filter, schain, speed, shape
inline constexpr float kRanges[NumStyles][16][2] = {
    // Aggressive: warm, punchy saturation with real bite
    { { 0.00f, 0.04f }, { 0.55f, 0.85f }, { 0.10f, 0.50f }, { 0.25f, 0.60f }, { 0.40f, 0.80f }, { 0.20f, 0.50f },
      { 0.25f, 0.60f }, { 0.55f, 0.90f }, { 0.55f, 0.95f }, { 0.00f, 0.10f }, { 0.50f, 0.80f }, { 0.30f, 0.90f },
      { 0.75f, 1.00f }, { 0.00f, 0.30f }, { 0.30f, 0.70f }, { 0.30f, 0.70f } },
    // Clean: round sub with enough harmonic body to stay audible on small speakers
    { { 0.00f, 0.02f }, { 0.60f, 0.90f }, { 0.15f, 0.55f }, { 0.30f, 0.65f }, { 0.20f, 0.50f }, { 0.15f, 0.40f },
      { 0.10f, 0.35f }, { 0.25f, 0.50f }, { 0.45f, 0.85f }, { 0.00f, 0.02f }, { 0.50f, 0.75f }, { 0.10f, 0.40f },
      { 0.65f, 0.95f }, { 0.00f, 0.15f }, { 0.30f, 0.70f }, { 0.30f, 0.70f } },
    // Dirty: crunchy and thick, still musical
    { { 0.00f, 0.05f }, { 0.50f, 0.80f }, { 0.10f, 0.45f }, { 0.25f, 0.60f }, { 0.35f, 0.75f }, { 0.20f, 0.50f },
      { 0.25f, 0.55f }, { 0.70f, 1.00f }, { 0.65f, 1.00f }, { 0.05f, 0.25f }, { 0.50f, 0.85f }, { 0.40f, 1.00f },
      { 0.70f, 1.00f }, { 0.00f, 0.35f }, { 0.30f, 0.70f }, { 0.30f, 0.70f } },
    // Lo-Fi: dark and smudged
    { { 0.00f, 0.06f }, { 0.40f, 0.75f }, { 0.05f, 0.40f }, { 0.25f, 0.60f }, { 0.25f, 0.60f }, { 0.20f, 0.50f },
      { 0.10f, 0.40f }, { 0.30f, 0.65f }, { 0.40f, 0.80f }, { 0.05f, 0.20f }, { 0.15f, 0.40f }, { 0.10f, 0.60f },
      { 0.45f, 0.75f }, { 0.00f, 0.20f }, { 0.30f, 0.70f }, { 0.30f, 0.70f } },
    // Unique: wide but sane
    { { 0.00f, 0.15f }, { 0.30f, 0.95f }, { 0.00f, 0.80f }, { 0.15f, 0.70f }, { 0.10f, 0.90f }, { 0.10f, 0.80f },
      { 0.00f, 0.60f }, { 0.10f, 0.85f }, { 0.30f, 0.95f }, { 0.00f, 0.30f }, { 0.30f, 0.85f }, { 0.00f, 1.00f },
      { 0.50f, 1.00f }, { 0.00f, 0.50f }, { 0.20f, 0.80f }, { 0.20f, 0.80f } }
};

// Draws a new random patch for the given style. All values are drawn in a fixed order and the
// locks are applied afterwards, so a seed is reproducible no matter which groups are locked.
inline void randomize (Params& p, int style, Rng& rng, const Locks& lk)
{
    style = std::clamp (style, 0, (int) NumStyles - 1);
    const auto& r = kRanges[style];
    float v[16];
    for (int i = 0; i < 16; ++i)
        v[i] = rng.range (r[i][0], r[i][1]);

    const float glideAmt = rng.chance (style == Unique ? 0.25f : 0.0f) ? rng.range (0.10f, 0.35f) : 0.0f;

    if (! lk.env)    { p.attack = v[0]; p.decay = v[1]; p.sustain = v[2]; p.release = v[3]; }
    if (! lk.kick)   { p.kick = v[4]; p.knock = v[5]; p.transient = v[6]; }
    if (! lk.drive)  { p.drive = v[7]; p.mix = v[8]; p.noise = v[9]; }
    if (! lk.tone)   { p.tone = v[10]; p.warp = v[11]; p.filter = v[12]; }
    if (! lk.schain) { p.schain = v[13]; p.speed = v[14]; p.shape = v[15]; }
    if (! lk.glide)  { p.glide = glideAmt; }
}

//==============================================================================
// Wavetable: 16 single-cycle frames of 2048 samples (+1 guard sample for interpolation).
struct WavetableSet
{
    static constexpr int kFrames = 16;
    static constexpr int kSize = 2048;
    static constexpr int kStride = kSize + 1;

    WavetableSet() : data ((size_t) kFrames * kStride, 0.0f) {}

    const float* frame (int i) const noexcept { return data.data() + (size_t) i * kStride; }
    float* frame (int i) noexcept { return data.data() + (size_t) i * kStride; }

    std::vector<float> data;
};

struct SineTables
{
    SineTables()
    {
        for (int i = 0; i < WavetableSet::kSize; ++i)
        {
            const double a = 2.0 * kPi * (double) i / (double) WavetableSet::kSize;
            s[(size_t) i] = (float) std::sin (a);
            c[(size_t) i] = (float) std::cos (a);
        }
    }
    std::array<float, WavetableSet::kSize> s {}, c {};
};

inline const SineTables& sineTables()
{
    static const SineTables t;
    return t;
}

constexpr int kMaxHarm = 64;

struct Recipe
{
    int harmonics;
    float tilt[2];        // spectral slope: amp = h^-tilt
    float bright[2];      // multiplier on every harmonic above the fundamental
    float even[2];        // gain on even harmonics
    float phaseJitter;    // random harmonic phases (fraction of a full turn)
    int shaper;           // 0 none, 1 tanh, 2 fold, 3 quantise, 4 asymmetric, 5 random pick
    float shapeAmt[2];
    float formantChance;
};

inline constexpr Recipe kRecipes[NumStyles] = {
    { 24, { 1.6f, 2.4f }, { 0.8f, 1.3f }, { 0.6f, 1.0f }, 0.03f, 1, { 1.2f, 2.0f }, 0.25f },   // Aggressive
    { 8,  { 2.5f, 3.5f }, { 0.5f, 0.9f }, { 0.8f, 1.0f }, 0.00f, 0, { 1.0f, 1.0f }, 0.0f },    // Clean
    { 32, { 1.4f, 2.2f }, { 0.8f, 1.4f }, { 0.5f, 1.2f }, 0.10f, 2, { 1.1f, 1.8f }, 0.3f },    // Dirty
    { 12, { 2.0f, 3.0f }, { 0.6f, 1.0f }, { 0.6f, 1.1f }, 0.05f, 3, { 48.0f, 96.0f }, 0.1f },  // Lo-Fi
    { 24, { 1.2f, 3.0f }, { 0.5f, 1.2f }, { 0.2f, 1.2f }, 0.30f, 5, { 1.1f, 2.0f }, 0.5f }     // Unique
};

struct Keyframe
{
    float amp[kMaxHarm + 1];
    float phase[kMaxHarm + 1];
};

inline Keyframe makeKeyframe (const Recipe& rc, int H, Rng& rng)
{
    Keyframe k {};
    const float tilt = rng.range (rc.tilt[0], rc.tilt[1]);
    const float bright = rng.range (rc.bright[0], rc.bright[1]);
    const float evenGain = rng.range (rc.even[0], rc.even[1]);
    const bool formant = rng.chance (rc.formantChance);
    const float fc = rng.range (2.0f, std::max (3.0f, (float) H * 0.5f));
    const float fw = rng.range (1.0f, 4.0f);
    const float fg = rng.range (0.5f, 2.0f);

    for (int h = 1; h <= H; ++h)
    {
        float a = std::pow ((float) h, -tilt);
        float ph = 0.0f;
        if (h > 1)
        {
            a *= bright * rng.range (0.55f, 1.0f);
            if ((h & 1) == 0)
                a *= evenGain;
            if (formant)
            {
                const float d = ((float) h - fc) / fw;
                a *= 1.0f + fg * std::exp (-d * d);
            }
            ph = rng.range (-1.0f, 1.0f) * rc.phaseJitter * (float) (2.0 * kPi);
        }
        k.amp[h] = a;
        k.phase[h] = ph;
    }
    return k;
}

// Builds the morphing wavetable for a style + seed. Deterministic.
inline void generateWavetable (WavetableSet& ws, int style, std::uint32_t seed)
{
    style = std::clamp (style, 0, (int) NumStyles - 1);
    const Recipe& rc = kRecipes[style];
    Rng rng (seed * 2654435761u + 12345u + (std::uint32_t) style * 7919u);

    int H = rc.harmonics;
    if (style == Unique)
        H = 16 + rng.index (17);
    H = std::min (H, kMaxHarm);

    Keyframe K[3];
    for (auto& k : K)
        k = makeKeyframe (rc, H, rng);

    int shaper = rc.shaper;
    if (shaper == 5)
        shaper = 1 + rng.index (4);
    const float shapeAmt = rng.range (rc.shapeAmt[0], rc.shapeAmt[1]);

    const auto& T = sineTables();
    constexpr int N = WavetableSet::kSize;
    constexpr int F = WavetableSet::kFrames;
    std::vector<float> buf ((size_t) N);

    for (int f = 0; f < F; ++f)
    {
        float u = (float) f / (float) (F - 1) * 2.0f;
        const int seg = u >= 1.0f ? 1 : 0;
        float t = u - (float) seg;
        t = t * t * (3.0f - 2.0f * t);
        const Keyframe& A = K[seg];
        const Keyframe& B = K[seg + 1];

        float amp[kMaxHarm + 1], cp[kMaxHarm + 1], sp[kMaxHarm + 1];
        for (int h = 1; h <= H; ++h)
        {
            amp[h] = A.amp[h] + (B.amp[h] - A.amp[h]) * t;
            const float ph = A.phase[h] + (B.phase[h] - A.phase[h]) * t;
            cp[h] = std::cos (ph);
            sp[h] = std::sin (ph);
        }

        float peak = 0.0f;
        for (int n = 0; n < N; ++n)
        {
            float v = 0.0f;
            for (int h = 1; h <= H; ++h)
            {
                const int idx = (h * n) & (N - 1);
                v += amp[h] * (cp[h] * T.s[(size_t) idx] + sp[h] * T.c[(size_t) idx]);
            }
            buf[(size_t) n] = v;
            peak = std::max (peak, std::fabs (v));
        }

        if (peak < 1.0e-6f)
        {
            for (int n = 0; n < N; ++n)
                buf[(size_t) n] = T.s[(size_t) n];
            peak = 1.0f;
        }

        const float inv = 1.0f / peak;
        for (auto& v : buf)
            v *= inv;

        // optional waveshaping per style
        switch (shaper)
        {
            case 1: for (auto& v : buf) v = std::tanh (shapeAmt * v); break;
            case 2: for (auto& v : buf) v = std::sin (shapeAmt * v * (float) (kPi * 0.5)); break;
            case 3: for (auto& v : buf) v = std::round (v * shapeAmt) / shapeAmt; break;
            case 4:
            {
                const float bias = 0.35f, off = std::tanh (shapeAmt * bias);
                for (auto& v : buf) v = std::tanh (shapeAmt * (v + bias)) - off;
                break;
            }
            default: break;
        }

        // remove DC, renormalise
        double mean = 0.0;
        for (float v : buf)
            mean += v;
        mean /= (double) N;
        peak = 0.0f;
        for (auto& v : buf)
        {
            v -= (float) mean;
            peak = std::max (peak, std::fabs (v));
        }
        const float norm = peak > 1.0e-6f ? 0.98f / peak : 1.0f;

        float* out = ws.frame (f);
        for (int n = 0; n < N; ++n)
            out[n] = buf[(size_t) n] * norm;
        out[N] = out[0];
    }
}

//==============================================================================
struct Smooth
{
    float cur = 0.0f, tgt = 0.0f, a = 0.01f;

    void setRate (double sr, double ms) { a = 1.0f - (float) std::exp (-1.0 / (0.001 * ms * sr)); }
    void set (float v, bool snap) { tgt = v; if (snap) cur = v; }
    float next() { cur += a * (tgt - cur); return cur; }
};

inline float softLimit (float x)
{
    const float t = 0.9f, ax = std::fabs (x);
    if (ax <= t)
        return x;
    return std::copysign (t + (1.0f - t) * std::tanh ((ax - t) / (1.0f - t)), x);
}

inline float gainToLinear (float g)
{
    return g <= 0.002f ? 0.0f : (float) std::pow (10.0, (-30.0 + 36.0 * (double) g) / 20.0);
}

//==============================================================================
class Synth808
{
public:
    static constexpr int kVoices = 4;
    static constexpr int kChunk = 64;

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        toneA = 1.0f - (float) std::exp (-2.0 * kPi * 900.0 / sr);
        for (Smooth* s : { &sDrive, &sMix, &sNoise, &sTone, &sWarp, &sFilter, &sGain })
            s->setRate (sr, 8.0);
        reset();
        setParams (p, true);
    }

    void reset()
    {
        for (auto& v : voices)
            v = Voice {};
        for (size_t i = 0; i < voices.size(); ++i)
            voices[i].rng = 0x1234567u + (std::uint32_t) i * 7919u;
        heldCount = 0;
        hasLast = false;
    }

    void setTable (const WavetableSet* t) noexcept { table = t; }

    void setTempo (double bpm) noexcept
    {
        if (bpm > 20.0 && bpm < 400.0)
            tempo = bpm;
    }

    void setParams (const Params& np, bool snap)
    {
        p = np;
        const double attackSec = 0.0005 * std::pow (160.0, (double) p.attack);
        attackInc = (float) (1.0 / (attackSec * sr));
        const double decaySec = 0.02 * std::pow (200.0, (double) p.decay);
        decayCoef = (float) std::exp (-1.0 / (decaySec * 0.25 * sr));
        const double relSec = 0.01 * std::pow (200.0, (double) p.release);
        releaseCoef = (float) std::exp (-1.0 / (relSec * 0.25 * sr));
        sustainLevel = p.sustain;
        const double droopSec = 0.6 + 29.4 * (double) p.sustain * p.sustain * p.sustain;
        droopCoef = (float) std::exp (-1.0 / (droopSec * sr));
        knockTau = 0.004 * std::pow (40.0, (double) p.knock);
        duckSamples = std::max (1.0, 0.4 * std::pow (0.05, (double) p.speed) * sr);
        duckPow = std::pow (4.0, (double) (p.shape - 0.5f) * 2.0);
        glideExp = std::pow (4.0, (double) (0.5f - p.glideCurve) * 2.0);

        sDrive.set (p.drive, snap);
        sMix.set (p.mix, snap);
        sNoise.set (p.noise, snap);
        sTone.set (p.tone, snap);
        sWarp.set (p.warp, snap);
        sFilter.set (p.filter, snap);
        sGain.set (gainToLinear (p.gain), snap);
    }

    void noteOn (int note, float vel)
    {
        vel = std::clamp (vel, 0.0f, 1.0f);
        if (p.mono)
        {
            pushHeld (note);
            Voice& v = voices[0];
            const bool overlap = v.gate;
            if (p.legato && overlap && v.active)
            {
                retarget (v, note);
                v.vel = vel;
            }
            else
            {
                startVoice (v, note, vel, hasLast && (p.always || overlap));
            }
        }
        else
        {
            bool anyGate = false;
            for (auto& v : voices)
                anyGate = anyGate || v.gate;

            Voice* target = nullptr;
            for (auto& v : voices)
                if (! v.active && ! v.gate) { target = &v; break; }
            if (target == nullptr)
            {
                target = &voices[0];
                for (auto& v : voices)
                    if (v.level < target->level)
                        target = &v;
            }
            startVoice (*target, note, vel, hasLast && (p.always || anyGate));
        }
    }

    void noteOff (int note)
    {
        if (p.mono)
        {
            removeHeld (note);
            Voice& v = voices[0];
            if (heldCount > 0)
            {
                if (v.note == note)
                {
                    const int prev = held[heldCount - 1];
                    if (p.legato && v.active)
                        retarget (v, prev);
                    else
                        startVoice (v, prev, v.vel, hasLast && p.always);
                }
            }
            else if (v.note == note)
            {
                v.gate = false;
                if (v.active)
                    v.stage = Stage::Release;
            }
        }
        else
        {
            for (auto& v : voices)
                if (v.gate && v.note == note)
                {
                    v.gate = false;
                    if (v.active)
                        v.stage = Stage::Release;
                }
        }
    }

    void allNotesOff()
    {
        heldCount = 0;
        for (auto& v : voices)
        {
            v.gate = false;
            if (v.active)
                v.stage = Stage::Release;
        }
    }

    // Renders n mono samples into out (overwrites).
    void render (float* out, int n)
    {
        std::fill (out, out + n, 0.0f);
        if (table == nullptr || n <= 0)
            return;

        int done = 0;
        while (done < n)
        {
            const int m = std::min (kChunk, n - done);
            Ctl c;
            for (int i = 0; i < m; ++i)
            {
                c.drive[i] = sDrive.next();
                c.mix[i] = sMix.next();
                c.noise[i] = sNoise.next();
                c.tone[i] = sTone.next();
                c.warp[i] = sWarp.next();
                c.filter[i] = sFilter.next();
                c.gain[i] = sGain.next();
            }
            float* o = out + done;
            for (auto& v : voices)
                if (v.active)
                    processVoice (v, o, m, c);
            for (int i = 0; i < m; ++i)
                o[i] = softLimit (o[i] * c.gain[i]);
            done += m;
        }
    }

private:
    enum class Stage { Idle, Attack, Decay, Release };

    struct Voice
    {
        bool active = false, gate = false;
        int note = -1;
        float vel = 1.0f;
        Stage stage = Stage::Idle;
        float level = 0.0f, sus = 0.0f;
        double phase = 0.0;
        double semiStart = 36.0, semiTarget = 36.0, curSemi = 36.0, glideAge = 0.0, glideDur = 0.0;
        double pitchEnv = 0.0, pitchCoef = 0.0, kickOct = 0.0;
        float clickEnv = 0.0f, transAmt = 0.0f, clickLp = 0.0f, noiseLp = 0.0f, tonePrevLp = 0.0f, tonePrevLp2 = 0.0f;
        double clickAge = 0.0, age = 0.0;
        float ic1 = 0.0f, ic2 = 0.0f, dcX = 0.0f, dcY = 0.0f;
        std::uint32_t rng = 1u;

        float noise() noexcept
        {
            rng ^= rng << 13;
            rng ^= rng >> 17;
            rng ^= rng << 5;
            return (float) (std::int32_t) rng * (1.0f / 2147483648.0f);
        }
    };

    struct Ctl
    {
        float drive[kChunk], mix[kChunk], noise[kChunk], tone[kChunk], warp[kChunk], filter[kChunk], gain[kChunk];
    };

    double glideSamples (double from, double to) const
    {
        if (p.glide <= 0.001f)
            return 0.0;
        double sec;
        if (p.sync)
        {
            static const double beats[] = { 0.0625, 0.125, 0.25, 0.5, 1.0, 2.0 };
            const int idx = std::clamp ((int) (p.glide * 6.0f), 0, 5);
            sec = beats[idx] * 60.0 / tempo;
        }
        else
        {
            sec = (double) p.glide * (double) p.glide * 0.8;
        }
        if (p.scaled)
            sec *= std::min(4.0, std::fabs (to - from) / 12.0);
        return sec * sr;
    }

    void retarget (Voice& v, int note)
    {
        const double from = v.curSemi;
        v.semiStart = from;
        v.semiTarget = (double) note;
        v.glideAge = 0.0;
        v.glideDur = glideSamples (from, (double) note);
        if (v.glideDur <= 0.0)
            v.curSemi = (double) note;
        v.note = note;
        lastSemi = (double) note;
        hasLast = true;
    }

    void startVoice (Voice& v, int note, float vel, bool glideFromPrev)
    {
        const double target = (double) note;
        const double from = glideFromPrev ? lastSemi : target;
        v.note = note;
        v.vel = vel;
        v.gate = true;
        v.active = true;
        v.semiTarget = target;
        v.semiStart = from;
        v.curSemi = from;
        v.glideAge = 0.0;
        v.glideDur = glideSamples (from, target);
        if (v.glideDur <= 0.0)
        {
            v.curSemi = target;
            v.semiStart = target;
        }
        v.phase = 0.0;
        v.stage = Stage::Attack;
        v.level = 0.0f;
        v.sus = sustainLevel;
        v.kickOct = 2.5 * (double) p.kick;
        v.pitchEnv = 1.0;
        v.pitchCoef = std::exp (-1.0 / (knockTau * sr));
        v.clickEnv = 1.0f;
        v.clickAge = 0.0;
        v.transAmt = p.transient * 0.35f;
        v.age = 0.0;
        v.ic1 = v.ic2 = v.dcX = v.dcY = 0.0f;
        v.clickLp = v.noiseLp = v.tonePrevLp = v.tonePrevLp2 = 0.0f;
        v.rng ^= 0x9E3779B9u * (++noteCounter);
        if (v.rng == 0)
            v.rng = 1u;
        lastSemi = target;
        hasLast = true;
    }

    void pushHeld (int note)
    {
        removeHeld (note);
        if (heldCount < (int) held.size())
            held[(size_t) heldCount++] = note;
        else
        {
            std::copy (held.begin() + 1, held.end(), held.begin());
            held.back() = note;
        }
    }

    void removeHeld (int note)
    {
        int w = 0;
        for (int i = 0; i < heldCount; ++i)
            if (held[(size_t) i] != note)
                held[(size_t) w++] = held[(size_t) i];
        heldCount = w;
    }

    void processVoice (Voice& v, float* out, int n, const Ctl& c)
    {
        const double invSr = 1.0 / sr;
        const float velGain = (1.0f - p.velo) + p.velo * v.vel;
        const int kSize = WavetableSet::kSize;

        for (int i = 0; i < n; ++i)
        {
            // ---- pitch (glide in semitone domain, then kick pitch sweep)
            if (v.glideAge < v.glideDur)
            {
                v.glideAge += 1.0;
                const double u = std::pow (std::min (1.0, v.glideAge / v.glideDur), glideExp);
                v.curSemi = v.semiStart + (v.semiTarget - v.semiStart) * u;
            }
            else
            {
                v.curSemi = v.semiTarget;
            }

            const double base = 440.0 * std::exp2 ((v.curSemi - 69.0) / 12.0);
            double fr = base * std::exp2 (v.kickOct * v.pitchEnv);
            v.pitchEnv *= v.pitchCoef;
            if (v.pitchEnv < 1.0e-6)
                v.pitchEnv = 0.0;
            fr = std::min (fr, 0.45 * sr);
            v.phase += fr * invSr;
            v.phase -= std::floor (v.phase);

            // ---- wavetable read (warp morphs through the frames, slightly pushed by the kick sweep)
            const float fp = std::clamp (c.warp[i] + 0.12f * (float) (v.pitchEnv * v.kickOct / 2.5), 0.0f, 1.0f)
                             * (float) (WavetableSet::kFrames - 1);
            const int f0 = (int) fp;
            const int f1 = std::min (f0 + 1, WavetableSet::kFrames - 1);
            const float ff = fp - (float) f0;
            const double ph = v.phase * (double) kSize;
            int i0 = (int) ph;
            if (i0 >= kSize)
                i0 = kSize - 1;
            const float pf = (float) (ph - (double) i0);
            const float* A = table->frame (f0);
            const float* B = table->frame (f1);
            const float sa = A[i0] + pf * (A[i0 + 1] - A[i0]);
            const float sb = B[i0] + pf * (B[i0 + 1] - B[i0]);
            const float osc = sa + ff * (sb - sa);

            // ---- key-tracked low-pass (TPT state variable filter)
            const double fc = std::clamp (base * 1.5 * std::pow (40.0, (double) c.filter[i]), 20.0, std::min (12000.0, 0.45 * sr));
            const float g = (float) std::tan (kPi * fc * invSr);
            const float k = 1.4142f;
            const float a1 = 1.0f / (1.0f + g * (g + k));
            const float a2 = g * a1;
            const float a3 = g * a2;
            const float v3 = osc - v.ic2;
            const float v1 = a1 * v.ic1 + a2 * v3;
            const float v2 = v.ic2 + a2 * v.ic1 + a3 * v3;
            v.ic1 = 2.0f * v1 - v.ic1;
            v.ic2 = 2.0f * v2 - v.ic2;
            const float lp = v2;

            // ---- amplitude envelope
            bool dead = false;
            switch (v.stage)
            {
                case Stage::Attack:
                    v.level += attackInc;
                    if (v.level >= 1.0f) { v.level = 1.0f; v.stage = Stage::Decay; }
                    break;
                case Stage::Decay:
                    v.sus *= droopCoef;   // 808 tails never hold forever: the sustain level slowly droops
                    v.level = v.sus + (v.level - v.sus) * decayCoef;
                    if (v.level < 1.0e-5f && v.sus < 1.0e-5f)
                        dead = true;
                    break;
                case Stage::Release:
                    v.level *= releaseCoef;
                    if (v.level < 1.0e-4f)
                        dead = true;
                    break;
                case Stage::Idle:
                    dead = true;
                    break;
            }
            if (dead)
            {
                v.active = false;
                v.stage = Stage::Idle;
                v.level = 0.0f;
                break;
            }

            // ---- transient click + noise layer
            float click = 0.0f;
            if (v.clickEnv > 1.0e-4f)
            {
                v.clickLp += 0.12f * (v.noise() - v.clickLp);
                const float tick = std::sin ((float) (2.0 * kPi * 700.0 * v.clickAge * invSr));
                click = (v.clickLp * 2.0f + tick * 0.7f) * v.clickEnv * v.transAmt;
                v.clickAge += 1.0;
                v.clickEnv *= (float) std::exp (-1.0 / (0.004 * sr));
            }
            v.noiseLp += 0.10f * (v.noise() - v.noiseLp);
            const float noiseSig = v.noiseLp * c.noise[i] * 0.30f * v.level;

            const float x = lp * v.level + noiseSig + click;

            // ---- drive (dry/wet saturator with a touch of asymmetry), DC blocker
            const float d = c.drive[i];
            const float pre = 1.0f + 4.0f * d * std::sqrt (d);
            const float bias = 0.08f * d;
            float wet = std::tanh (pre * (x + bias)) - std::tanh (pre * bias);
            wet *= 1.0f / std::tanh (pre);
            float y = x + (wet - x) * c.mix[i];
            y *= 1.0f - d * c.mix[i] * (1.0f - std::min (1.0f, v.level));   // keep the decay audible through heavy drive
            const float dc = y - v.dcX + 0.9995f * v.dcY;
            v.dcX = y;
            v.dcY = dc;
            y = dc;

            // ---- tone: 12 dB/oct low-pass after the drive (tames fizz, sets brightness)
            const float tfc = (float) std::min (0.45 * sr, 800.0 * std::pow (25.0, (double) c.tone[i]));
            const float ta = 1.0f - std::exp (-2.0f * (float) kPi * tfc * (float) invSr);
            v.tonePrevLp += ta * (y - v.tonePrevLp);
            v.tonePrevLp2 += ta * (v.tonePrevLp - v.tonePrevLp2);
            y = v.tonePrevLp2;

            // ---- built-in sidechain duck
            float duck = 1.0f;
            if (p.schain > 0.001f && v.age < duckSamples)
            {
                const double u = v.age / duckSamples;
                duck = 1.0f - p.schain * (1.0f - (float) std::pow (u, duckPow));
            }
            v.age += 1.0;

            out[i] += y * duck * velGain;
        }
    }

    // state
    double sr = 44100.0, tempo = 120.0;
    Params p;
    const WavetableSet* table = nullptr;
    std::array<Voice, kVoices> voices {};
    std::array<int, 16> held {};
    int heldCount = 0;
    double lastSemi = 36.0;
    bool hasLast = false;
    std::uint32_t noteCounter = 0;

    float attackInc = 0.01f, decayCoef = 0.999f, releaseCoef = 0.999f, sustainLevel = 0.3f, droopCoef = 0.9999f;
    double knockTau = 0.02, duckSamples = 4410.0, duckPow = 1.0, glideExp = 1.0;
    float toneA = 0.1f;
    Smooth sDrive, sMix, sNoise, sTone, sWarp, sFilter, sGain;
};

//==============================================================================
// Renders a one-shot 808 (C1 by default) offline, trims the tail and normalises it.
inline std::vector<float> renderSample (const Params& pIn, const WavetableSet& wt, double sr = 44100.0,
                                        int note = kRootNote, double holdSec = 1.5, double totalSec = 3.5)
{
    Params p = pIn;
    p.mono = true;
    p.legato = false;
    p.always = false;
    p.velo = 0.0f;

    Synth808 s;
    s.prepare (sr);
    s.setTable (&wt);
    s.setParams (p, true);

    const int total = (int) (totalSec * sr);
    const int hold = (int) (holdSec * sr);
    std::vector<float> buf ((size_t) total, 0.0f);

    s.noteOn (note, 1.0f);
    int pos = 0;
    while (pos < total)
    {
        if (pos == hold)
            s.noteOff (note);
        int n = std::min (512, total - pos);
        if (pos < hold)
            n = std::min (n, hold - pos);
        s.render (buf.data() + pos, n);
        pos += n;
    }

    // trim trailing silence (-70 dB), fade the last 10 ms
    int last = total - 1;
    const float thr = 3.16e-4f;
    while (last > 0 && std::fabs (buf[(size_t) last]) < thr)
        --last;
    const int len = std::min (total, last + 1 + (int) (0.01 * sr));
    buf.resize ((size_t) len);

    const int fade = std::min (len, (int) (0.01 * sr));
    for (int i = 0; i < fade; ++i)
        buf[(size_t) (len - 1 - i)] *= (float) i / (float) fade;

    // normalise on the body of the sound (after the first 12 ms) so the click can't make the 808 quiet
    float pk = 0.0f;
    for (size_t i = (size_t) (0.012 * sr); i < buf.size(); ++i)
        pk = std::max (pk, std::fabs (buf[i]));
    if (pk < 1.0e-6f)
        for (float x : buf)
            pk = std::max (pk, std::fabs (x));
    if (pk > 1.0e-6f)
    {
        const float g = 0.9f / pk;
        for (auto& x : buf)
            x = softLimit (x * g);
    }
    return buf;
}

//==============================================================================
// Minimal PCM WAV writer (mono). bits = 16 or 24.
inline std::vector<std::uint8_t> makeWav (const std::vector<float>& mono, int sampleRate, int bits = 24)
{
    const int bytes = bits / 8;
    const std::uint32_t dataSize = (std::uint32_t) (mono.size() * (size_t) bytes);
    std::vector<std::uint8_t> w;
    w.reserve ((size_t) 44 + dataSize);

    auto put32 = [&] (std::uint32_t v) { for (int k = 0; k < 4; ++k) w.push_back ((std::uint8_t) ((v >> (8 * k)) & 0xff)); };
    auto put16 = [&] (std::uint32_t v) { for (int k = 0; k < 2; ++k) w.push_back ((std::uint8_t) ((v >> (8 * k)) & 0xff)); };
    auto tag = [&] (const char* t) { for (int k = 0; k < 4; ++k) w.push_back ((std::uint8_t) t[k]); };

    tag ("RIFF"); put32 (36u + dataSize); tag ("WAVE");
    tag ("fmt "); put32 (16); put16 (1); put16 (1);
    put32 ((std::uint32_t) sampleRate); put32 ((std::uint32_t) (sampleRate * bytes)); put16 ((std::uint32_t) bytes); put16 ((std::uint32_t) bits);
    tag ("data"); put32 (dataSize);

    for (float s : mono)
    {
        s = std::clamp (s, -1.0f, 1.0f);
        if (bits == 16)
        {
            const std::int32_t v = (std::int32_t) std::lrint (s * 32767.0f);
            put16 ((std::uint32_t) v & 0xffffu);
        }
        else
        {
            const std::int32_t v = (std::int32_t) std::lrint (s * 8388607.0f);
            const std::uint32_t u = (std::uint32_t) v;
            w.push_back ((std::uint8_t) (u & 0xff));
            w.push_back ((std::uint8_t) ((u >> 8) & 0xff));
            w.push_back ((std::uint8_t) ((u >> 16) & 0xff));
        }
    }
    return w;
}

//==============================================================================
// Velo AI: a tiny on-device neural network (22 -> 12 -> 1) that learns your taste from like / dislike
// ratings. When AI is on, the lever draws many candidate patches and keeps the one it predicts you'll like.
class TasteModel
{
public:
    static constexpr int kCont = 17;
    static constexpr int kIn = kCont + NumStyles;
    static constexpr int kHid = 12;
    static constexpr int kMaxSamples = 400;
    using Features = std::array<float, kIn>;

    struct Sample
    {
        Features x {};
        float y = 0.0f;
    };

    TasteModel() { initWeights(); }

    static Features features (const Params& p, int style)
    {
        const float v[kCont] = { p.attack, p.decay, p.sustain, p.release, p.kick, p.knock, p.transient, p.drive, p.mix,
                                 p.noise, p.tone, p.warp, p.filter, p.schain, p.speed, p.shape, p.glide };
        Features f {};
        for (int i = 0; i < kCont; ++i)
            f[(size_t) i] = v[i] * 2.0f - 1.0f;
        f[(size_t) (kCont + std::clamp (style, 0, (int) NumStyles - 1))] = 1.0f;
        return f;
    }

    int numSamples() const { return (int) samples.size(); }
    bool ready() const { return samples.size() >= 4; }

    void add (const Features& f, bool liked)
    {
        Sample s;
        s.x = f;
        s.y = liked ? 1.0f : 0.0f;
        samples.push_back (s);
        if ((int) samples.size() > kMaxSamples)
            samples.erase (samples.begin());
    }

    void clear()
    {
        samples.clear();
        initWeights();
    }

    // Plain SGD on binary cross-entropy over all stored ratings (cheap: a few ms).
    void train (int epochs = 120, float lr = 0.08f)
    {
        if (samples.empty())
            return;
        Rng rng (777u + (std::uint32_t) samples.size());
        std::vector<int> order (samples.size());
        std::iota (order.begin(), order.end(), 0);
        for (int e = 0; e < epochs; ++e)
        {
            for (int i = (int) order.size() - 1; i > 0; --i)
                std::swap (order[(size_t) i], order[(size_t) rng.index (i + 1)]);
            for (int idx : order)
                step (samples[(size_t) idx], lr);
        }
    }

    // 0..1, higher = more likely to be liked
    float score (const Features& f) const
    {
        float h[kHid];
        return forward (f, h);
    }

    std::string serialize() const
    {
        std::ostringstream o;
        o << "VT1 " << samples.size() << "\n";
        for (int j = 0; j < kHid; ++j)
        {
            for (int i = 0; i < kIn; ++i)
                o << w1[(size_t) j][(size_t) i] << ' ';
            o << b1[(size_t) j] << ' ' << w2[(size_t) j] << "\n";
        }
        o << b2 << "\n";
        for (const auto& s : samples)
        {
            for (float v : s.x)
                o << v << ' ';
            o << s.y << "\n";
        }
        return o.str();
    }

    bool deserialize (const std::string& text)
    {
        std::istringstream in (text);
        std::string tag;
        size_t n = 0;
        if (! (in >> tag >> n) || tag != "VT1" || n > (size_t) kMaxSamples)
            return false;
        TasteModel t;
        for (int j = 0; j < kHid; ++j)
        {
            for (int i = 0; i < kIn; ++i)
                if (! (in >> t.w1[(size_t) j][(size_t) i]))
                    return false;
            if (! (in >> t.b1[(size_t) j] >> t.w2[(size_t) j]))
                return false;
        }
        if (! (in >> t.b2))
            return false;
        for (size_t k = 0; k < n; ++k)
        {
            Sample s;
            for (auto& v : s.x)
                if (! (in >> v))
                    return false;
            if (! (in >> s.y))
                return false;
            t.samples.push_back (s);
        }
        *this = t;
        return true;
    }

private:
    void initWeights()
    {
        Rng rng (42u);
        for (auto& row : w1)
            for (auto& w : row)
                w = rng.range (-0.3f, 0.3f);
        for (auto& w : w2)
            w = rng.range (-0.3f, 0.3f);
        b1.fill (0.0f);
        b2 = 0.0f;
    }

    float forward (const Features& f, float* h) const
    {
        float o = b2;
        for (int j = 0; j < kHid; ++j)
        {
            float a = b1[(size_t) j];
            for (int i = 0; i < kIn; ++i)
                a += w1[(size_t) j][(size_t) i] * f[(size_t) i];
            h[j] = std::tanh (a);
            o += w2[(size_t) j] * h[j];
        }
        return 1.0f / (1.0f + std::exp (-o));
    }

    void step (const Sample& s, float lr)
    {
        constexpr float l2 = 0.001f;
        float h[kHid];
        const float out = forward (s.x, h);
        const float d = out - s.y;
        float dh[kHid];
        for (int j = 0; j < kHid; ++j)
            dh[j] = d * w2[(size_t) j] * (1.0f - h[j] * h[j]);
        for (int j = 0; j < kHid; ++j)
        {
            w2[(size_t) j] -= lr * (d * h[j] + l2 * w2[(size_t) j]);
            b1[(size_t) j] -= lr * dh[j];
            for (int i = 0; i < kIn; ++i)
                w1[(size_t) j][(size_t) i] -= lr * (dh[j] * s.x[(size_t) i] + l2 * w1[(size_t) j][(size_t) i]);
        }
        b2 -= lr * d;
    }

    std::array<std::array<float, kIn>, kHid> w1 {};
    std::array<float, kHid> b1 {}, w2 {};
    float b2 = 0.0f;
    std::vector<Sample> samples;
};

} // namespace velo
