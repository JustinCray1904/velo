// Standalone tests for the JUCE-free DSP core. Build: g++ -std=c++17 -O2 tests/core_test.cpp -o core_test
#include "../Source/Core/VeloCore.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>

#include <complex>

// tiny radix-2 FFT for the spectral quality checks
static void fft (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = -2.0 * 3.14159265358979323846 / (double) len;
        const std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<double> w (1);
            for (size_t k = 0; k < len / 2; ++k)
            {
                const auto u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v;
                a[i + k + len / 2] = u - v;
                w *= wl;
            }
        }
    }
}

static int failures = 0;
#define CHECK(cond, ...)                                              \
    do {                                                              \
        if (! (cond)) {                                               \
            ++failures;                                               \
            std::printf ("FAIL %s:%d  %s  ", __FILE__, __LINE__, #cond); \
            std::printf (__VA_ARGS__);                                \
            std::printf ("\n");                                       \
        }                                                             \
    } while (0)

static bool allFinite (const std::vector<float>& v)
{
    for (float x : v)
        if (! std::isfinite (x))
            return false;
    return true;
}

int main (int argc, char** argv)
{
    using namespace velo;
    const char* dumpDir = argc > 1 ? argv[1] : nullptr;

    // ---- wavetables: finite, normalised, periodic, deterministic
    for (int style = 0; style < NumStyles; ++style)
        for (std::uint32_t seed = 1; seed <= 40; ++seed)
        {
            WavetableSet a, b;
            generateWavetable (a, style, seed);
            generateWavetable (b, style, seed);
            CHECK (a.data == b.data, "wavetable not deterministic style=%d seed=%u", style, seed);
            for (int f = 0; f < WavetableSet::kFrames; ++f)
            {
                const float* fr = a.frame (f);
                float pk = 0.f;
                double mean = 0.0;
                for (int n = 0; n < WavetableSet::kSize; ++n)
                {
                    CHECK (std::isfinite (fr[n]), "nan in wavetable");
                    pk = std::max (pk, std::fabs (fr[n]));
                    mean += fr[n];
                }
                mean /= WavetableSet::kSize;
                CHECK (pk > 0.9f && pk <= 1.0f, "frame peak %f style=%d seed=%u f=%d", pk, style, seed, f);
                CHECK (std::fabs (mean) < 0.02, "dc %f style=%d seed=%u", mean, style, seed);
                CHECK (fr[WavetableSet::kSize] == fr[0], "guard sample");
            }
        }

    // ---- randomiser: reproducible, locks respected
    {
        Rng r1 (123), r2 (123);
        Params a, b;
        Locks none;
        randomize (a, Aggressive, r1, none);
        randomize (b, Aggressive, r2, none);
        CHECK (sameParams (a, b), "randomize not deterministic");

        Params c;
        c.decay = 0.123f;
        c.kick = 0.456f;
        Locks lk;
        lk.env = true;
        lk.kick = true;
        Rng r3 (123);
        randomize (c, Aggressive, r3, lk);
        CHECK (c.decay == 0.123f && c.kick == 0.456f, "locks ignored");
        CHECK (c.drive == a.drive, "locked draw changed other params");
        for (int style = 0; style < NumStyles; ++style)
            for (std::uint32_t s = 1; s < 200; ++s)
            {
                Params q;
                Rng rr (s);
                randomize (q, style, rr, none);
                CHECK (q.decay >= kRanges[style][1][0] - 1e-5f && q.decay <= kRanges[style][1][1] + 1e-5f, "decay out of range");
            }
    }

    // ---- full renders: finite, audible, bounded, sensible length
    for (int style = 0; style < NumStyles; ++style)
        for (std::uint32_t seed = 1; seed <= 30; ++seed)
        {
            WavetableSet ws;
            generateWavetable (ws, style, seed);
            Params p;
            Rng rng (seed ^ 0xA5A5F00Du);
            randomize (p, style, rng, Locks {});
            auto buf = renderSample (p, ws);
            CHECK (allFinite (buf), "non-finite output style=%d seed=%u", style, seed);
            CHECK (buf.size() > 4410, "sample too short (%zu) style=%d seed=%u", buf.size(), style, seed);
            CHECK (buf.size() <= 154350, "sample too long (%zu)", buf.size());
            float pk = 0.f;
            double dc = 0.0;
            for (float x : buf) { pk = std::max (pk, std::fabs (x)); dc += x; }
            dc /= (double) buf.size();
            CHECK (pk > 0.85f && pk <= 1.0f, "peak %f style=%d seed=%u", pk, style, seed);
            CHECK (std::fabs (dc) < 0.1, "dc %f style=%d seed=%u", dc, style, seed);

            if (dumpDir && seed <= 8)
            {
                char name[256];
                std::snprintf (name, sizeof name, "%s/%s_%u.wav", dumpDir, styleName (style), seed);
                auto wav = makeWav (buf, 44100, 24);
                std::ofstream f (name, std::ios::binary);
                f.write ((const char*) wav.data(), (std::streamsize) wav.size());
            }
        }


    // ---- sound quality guard rails: no harsh fizz, never squashed into a square wave, enough body for small speakers
    for (int style = 0; style < NumStyles; ++style)
        for (std::uint32_t seed = 1; seed <= 25; ++seed)
        {
            WavetableSet ws;
            generateWavetable (ws, style, seed);
            Params p;
            Rng rng (seed ^ 0xA5A5F00Du);
            randomize (p, style, rng, Locks {});
            auto buf = renderSample (p, ws);
            const size_t a0 = 2205, N = 32768;
            if (buf.size() < a0 + N) continue;
            std::vector<std::complex<double>> X (N);
            double rmsAcc = 0, pk = 0;
            for (size_t i = 0; i < N; ++i)
            {
                const double w = 0.5 - 0.5 * std::cos (2.0 * 3.14159265358979323846 * (double) i / (double) N);
                X[i] = buf[a0 + i] * w;
                rmsAcc += (double) buf[a0 + i] * buf[a0 + i];
                pk = std::max (pk, (double) std::fabs (buf[a0 + i]));
            }
            fft (X);
            double eHi = 0, eMid = 0, eLow = 0, eAll = 0;
            for (size_t k = 1; k < N / 2; ++k)
            {
                const double f = (double) k * 44100.0 / (double) N, e = std::norm (X[k]);
                eAll += e;
                if (f > 2000.0) eHi += e;
                else if (f > 130.0) eMid += e;
                else eLow += e;
            }
            const double hiDb = 10.0 * std::log10 (eHi / eAll + 1e-12);
            const double midDb = 10.0 * std::log10 (eMid / std::max (eLow, 1e-12) + 1e-12);
            const double crest = pk / std::sqrt (rmsAcc / (double) N);
            CHECK (hiDb < -30.0, "fizz: %.1f dB above 2 kHz style=%d seed=%u", hiDb, style, seed);
            CHECK (crest > 1.3, "squashed: crest %.2f style=%d seed=%u", crest, style, seed);
            if (style == Clean)
                CHECK (midDb > -40.0, "clean too thin for small speakers: %.1f dB style=%d seed=%u", midDb, style, seed);
        }

    // ---- extreme parameter sweeps never blow up
    {
        WavetableSet ws;
        generateWavetable (ws, Unique, 77);
        for (int corner = 0; corner < 256; ++corner)
        {
            Params p;
            Rng rng ((std::uint32_t) corner + 1000u);
            p.attack = (corner & 1) ? 1.f : 0.f;
            p.decay = (corner & 2) ? 1.f : 0.f;
            p.sustain = (corner & 4) ? 1.f : 0.f;
            p.release = (corner & 8) ? 1.f : 0.f;
            p.kick = (corner & 16) ? 1.f : 0.f;
            p.drive = (corner & 32) ? 1.f : 0.f;
            p.filter = (corner & 64) ? 1.f : 0.f;
            p.warp = (corner & 128) ? 1.f : 0.f;
            p.noise = 1.f; p.transient = 1.f; p.mix = 1.f; p.tone = (corner & 3) * 0.5f; p.schain = 1.f;
            auto buf = renderSample (p, ws, 48000.0, kRootNote + (corner % 40));
            CHECK (allFinite (buf), "extreme corner %d not finite", corner);
        }
    }

    // ---- live synth: mono / legato / glide / poly / host-sized blocks
    {
        WavetableSet ws;
        generateWavetable (ws, Clean, 5);
        for (int mode = 0; mode < 8; ++mode)
        {
            Synth808 s;
            s.prepare (48000.0);
            s.setTable (&ws);
            Params p;
            p.mono = (mode & 1) != 0;
            p.legato = (mode & 2) != 0;
            p.always = (mode & 4) != 0;
            p.glide = 0.5f;
            p.sync = mode == 5;
            p.scaled = mode == 6;
            p.release = 0.2f;
            p.sustain = 0.8f;
            s.setParams (p, true);
            s.setTempo (128.0);

            std::vector<float> out (96000);
            int pos = 0;
            auto run = [&] (int n) { s.render (out.data() + pos, n); pos += n; };
            s.noteOn (36, 1.f); run (4800);
            s.noteOn (43, 0.7f); run (4800);
            s.noteOn (31, 0.5f); run (4800);
            s.noteOff (43); run (4800);
            s.noteOff (36); run (480);
            s.noteOff (31); run (24000);
            s.noteOn (48, 1.f); run (333);
            s.allNotesOff(); run (20000);
            out.resize ((size_t) pos);
            CHECK (allFinite (out), "live synth not finite mode=%d", mode);
            float pk = 0.f;
            for (float x : out) pk = std::max (pk, std::fabs (x));
            CHECK (pk > 0.05f && pk <= 1.0f, "live synth peak %f mode=%d", pk, mode);
            float tailPeak = 0.f;
            for (size_t i = out.size() - 2000; i < out.size(); ++i) tailPeak = std::max (tailPeak, std::fabs (out[i]));
            CHECK (tailPeak < 0.01f, "voices stuck: tail %f mode=%d", tailPeak, mode);
        }
    }


    // ---- taste model: learns a preference, picks better candidates, survives a save/load round-trip
    {
        auto liked = [] (const Params& p) { return p.drive > 0.7f && p.noise < 0.15f && p.decay > 0.6f; };
        TasteModel m;
        Rng rng (2024);
        for (int i = 0; i < 150; ++i)
        {
            Params p;
            randomize (p, Unique, rng, Locks {});
            m.add (TasteModel::features (p, Unique), liked (p));
        }
        m.train();
        double sLike = 0, sBad = 0; int nl = 0, nb = 0;
        for (int i = 0; i < 400; ++i)
        {
            Params p;
            randomize (p, Unique, rng, Locks {});
            const float sc = m.score (TasteModel::features (p, Unique));
            CHECK (std::isfinite (sc) && sc >= 0.f && sc <= 1.f, "score range");
            if (liked (p)) { sLike += sc; ++nl; } else { sBad += sc; ++nb; }
        }
        CHECK (nl > 5 && nb > 5, "need both classes (%d/%d)", nl, nb);
        sLike /= std::max (1, nl); sBad /= std::max (1, nb);
        CHECK (sLike > sBad + 0.15, "model did not separate classes: liked %.3f vs other %.3f", sLike, sBad);

        int base = 0, picked = 0;
        for (int round = 0; round < 60; ++round)
        {
            Params best; float bestScore = -1.f;
            for (int c = 0; c < 48; ++c)
            {
                Params p;
                randomize (p, Unique, rng, Locks {});
                if (c == 0 && liked (p)) ++base;
                const float sc = m.score (TasteModel::features (p, Unique));
                if (sc > bestScore) { bestScore = sc; best = p; }
            }
            if (liked (best)) ++picked;
        }
        CHECK (picked > base + 10, "AI pick rate %d not better than random %d", picked, base);

        TasteModel m2;
        CHECK (m2.deserialize (m.serialize()), "deserialize failed");
        CHECK (m2.numSamples() == m.numSamples(), "sample count after reload");
        Params q; Rng r5 (5); randomize (q, Dirty, r5, Locks {});
        CHECK (std::fabs (m.score (TasteModel::features (q, Dirty)) - m2.score (TasteModel::features (q, Dirty))) < 1e-4, "reload changed score");
        CHECK (! m2.deserialize ("garbage"), "garbage accepted");
    }

    // ---- WAV header
    {
        std::vector<float> v (1000, 0.25f);
        auto w = makeWav (v, 44100, 24);
        CHECK (w.size() == 44 + 3000, "wav size %zu", w.size());
        CHECK (std::memcmp (w.data(), "RIFF", 4) == 0 && std::memcmp (w.data() + 8, "WAVEfmt ", 8) == 0, "wav tags");
        std::uint32_t riffSize = w[4] | (w[5] << 8) | (w[6] << 16) | ((std::uint32_t) w[7] << 24);
        CHECK (riffSize == w.size() - 8, "riff size");
        auto w16 = makeWav (v, 48000, 16);
        CHECK (w16.size() == 44 + 2000, "wav16 size");
    }

    if (failures == 0)
        std::printf ("core tests passed\n");
    else
        std::printf ("%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
