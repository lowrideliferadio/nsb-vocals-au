#include "../Source/NSBVocalsDSP.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <random>
#include <vector>

static float rmsDb(const std::vector<float>& buf, size_t start, size_t end) {
    double sum = 0.0;
    for (size_t i = start; i < end; ++i) sum += double(buf[i]) * double(buf[i]);
    double r = std::sqrt(sum / double(std::max<size_t>(1, end - start)));
    return nsb::gainToDb(static_cast<float>(r));
}

static float peakDb(const std::vector<float>& buf, size_t start, size_t end) {
    float p = 0.0f;
    for (size_t i = start; i < end; ++i) p = std::max(p, std::abs(buf[i]));
    return nsb::gainToDb(p);
}

static bool hasBadFloat(const std::vector<float>& buf) {
    for (float x : buf) {
        if (!std::isfinite(x)) return true;
    }
    return false;
}

int main() {
    constexpr double SR = 48000.0;
    constexpr int BLOCK = 256;

    // 1. High-Pass Filter Test (40 Hz rumble must drop >18 dB)
    {
        nsb::VocalsDSP dsp;
        dsp.prepare(SR, BLOCK);
        nsb::Parameters p;
        p.autoMode = false;
        p.clean = 0.0f; p.gate = 0.0f; p.deEss = 0.0f; p.comp = 0.0f; p.echo = 0.0f;

        std::vector<float> buf(48000);
        for (size_t i = 0; i < buf.size(); ++i)
            buf[i] = 0.5f * std::sin(nsb::kTwoPi * 40.0f * float(i) / float(SR));
        float inDb = rmsDb(buf, 24000, 48000);
        for (size_t pos = 0; pos < buf.size(); pos += BLOCK) {
            float* ptrs[1] = { buf.data() + pos };
            dsp.process(ptrs, 1, 1, std::min<int>(BLOCK, int(buf.size() - pos)), p);
        }
        float outDb = rmsDb(buf, 24000, 48000);
        float drop = inDb - outDb;
        std::cout << "[TEST 1] 85Hz HPF on 40Hz rumble: in=" << inDb << " dB, out=" << outDb << " dB, drop=" << drop << " dB\n";
        assert(!hasBadFloat(buf));
        assert(drop > 18.0f);
    }

    // 2. Noise Gate Test (room hiss at -42 dB must drop >14 dB, loud vocal passes)
    {
        nsb::VocalsDSP dsp;
        dsp.prepare(SR, BLOCK);
        nsb::Parameters p;
        p.autoMode = false;
        p.clean = 0.0f; p.gate = 0.65f; p.deEss = 0.0f; p.comp = 0.0f; p.echo = 0.0f;

        std::mt19937 rng(42);
        std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
        std::vector<float> buf(48000);
        float noiseAmp = nsb::dbToGain(-42.0f);
        for (size_t i = 0; i < buf.size(); ++i) {
            buf[i] = noiseAmp * dist(rng);
            if (i >= 24000 && i < 36000)
                buf[i] += 0.35f * std::sin(nsb::kTwoPi * 440.0f * float(i) / float(SR));
        }
        float noiseInDb = rmsDb(buf, 8000, 22000);
        for (size_t pos = 0; pos < buf.size(); pos += BLOCK) {
            float* ptrs[1] = { buf.data() + pos };
            dsp.process(ptrs, 1, 1, std::min<int>(BLOCK, int(buf.size() - pos)), p);
        }
        float noiseOutDb = rmsDb(buf, 8000, 22000);
        float vocalOutDb = rmsDb(buf, 26000, 34000);
        std::cout << "[TEST 2] Gate: noiseIn=" << noiseInDb << " dB -> noiseOut=" << noiseOutDb
                  << " dB (drop=" << (noiseInDb - noiseOutDb) << " dB), vocalOut=" << vocalOutDb << " dB\n";
        assert(!hasBadFloat(buf));
        assert((noiseInDb - noiseOutDb) > 14.0f);
        assert(vocalOutDb > -15.0f);
    }

    // 3. De-Mud & Clarity Sculpt Test (280 Hz cut, 3.2 kHz boost)
    {
        auto measureTone = [&](float freq, float cleanAmt) {
            nsb::VocalsDSP dsp;
            dsp.prepare(SR, BLOCK);
            nsb::Parameters p;
            p.autoMode = false;
            p.clean = cleanAmt; p.gate = 0.0f; p.deEss = 0.0f; p.comp = 0.0f; p.echo = 0.0f;
            std::vector<float> buf(24000);
            for (size_t i = 0; i < buf.size(); ++i)
                buf[i] = 0.25f * std::sin(nsb::kTwoPi * freq * float(i) / float(SR));
            for (size_t pos = 0; pos < buf.size(); pos += BLOCK) {
                float* ptrs[1] = { buf.data() + pos };
                dsp.process(ptrs, 1, 1, std::min<int>(BLOCK, int(buf.size() - pos)), p);
            }
            return rmsDb(buf, 12000, 24000);
        };
        float mudFlat = measureTone(280.0f, 0.0f);
        float mudClean = measureTone(280.0f, 1.0f);
        float presFlat = measureTone(3200.0f, 0.0f);
        float presClean = measureTone(3200.0f, 1.0f);
        std::cout << "[TEST 3] Clean EQ: 280Hz delta=" << (mudClean - mudFlat)
                  << " dB, 3.2kHz delta=" << (presClean - presFlat) << " dB\n";
        assert((mudClean - mudFlat) < -4.0f);
        assert((presClean - presFlat) > 2.8f);
    }

    // 4. Dynamic De-Esser Test (7 kHz sibilance spike reduced >4 dB)
    {
        nsb::VocalsDSP dsp;
        dsp.prepare(SR, BLOCK);
        nsb::Parameters p;
        p.autoMode = false;
        p.clean = 0.0f; p.gate = 0.0f; p.deEss = 0.85f; p.comp = 0.0f; p.echo = 0.0f;

        std::vector<float> buf(24000);
        for (size_t i = 0; i < buf.size(); ++i)
            buf[i] = 0.3f * std::sin(nsb::kTwoPi * 7000.0f * float(i) / float(SR));
        float inDb = rmsDb(buf, 12000, 24000);
        for (size_t pos = 0; pos < buf.size(); pos += BLOCK) {
            float* ptrs[1] = { buf.data() + pos };
            dsp.process(ptrs, 1, 1, std::min<int>(BLOCK, int(buf.size() - pos)), p);
        }
        float outDb = rmsDb(buf, 12000, 24000);
        std::cout << "[TEST 4] De-Esser on 7kHz sibilance: in=" << inDb << " dB -> out=" << outDb
                  << " dB (GR=" << (inDb - outDb) << " dB)\n";
        assert(!hasBadFloat(buf));
        assert((inDb - outDb) > 4.0f);
    }

    // 5. Auto Mode + Full Chain + Mono-to-Stereo Echo + Ceiling Limiter Test
    {
        nsb::VocalsDSP dsp;
        dsp.prepare(SR, BLOCK);
        nsb::Parameters p;
        p.autoMode = true;
        p.clean = 0.55f; p.gate = 0.35f; p.deEss = 0.45f; p.comp = 0.55f; p.echo = 0.45f; p.outDb = 6.0f; p.hostBpm = 120.0f;

        std::mt19937 rng(7);
        std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
        constexpr size_t N = 96000; // 2 seconds
        std::vector<float> chL(N, 0.0f), chR(N, 0.0f);
        for (size_t i = 0; i < N; ++i) {
            // Room hiss + muddy 275 Hz + vocal 500 Hz + sibilance 7 kHz in first 0.7s, then silence for echo tail
            float hiss = nsb::dbToGain(-46.0f) * dist(rng);
            float v = 0.0f;
            if (i >= 4800 && i < 33600) {
                float t = float(i) / float(SR);
                v = 0.35f * std::sin(nsb::kTwoPi * 275.0f * t)
                  + 0.30f * std::sin(nsb::kTwoPi * 520.0f * t)
                  + 0.20f * std::sin(nsb::kTwoPi * 7000.0f * t);
            }
            chL[i] = hiss + v;
        }
        for (size_t pos = 0; pos < N; pos += BLOCK) {
            float* ptrs[2] = { chL.data() + pos, chR.data() + pos };
            dsp.process(ptrs, 1, 2, std::min<int>(BLOCK, int(N - pos)), p);
        }
        float maxPkL = peakDb(chL, 0, N);
        float maxPkR = peakDb(chR, 0, N);
        // Check ping-pong stereo echo tail after vocal stops (at ~0.95s..1.4s)
        float tailL = rmsDb(chL, 45600, 62400);
        float tailR = rmsDb(chR, 45600, 62400);
        // Check stereo difference in echo tail
        double diffSq = 0.0;
        for (size_t i = 45600; i < 62400; ++i) {
            double d = double(chL[i]) - double(chR[i]);
            diffSq += d * d;
        }
        float stereoDiffDb = nsb::gainToDb(float(std::sqrt(diffSq / double(62400 - 45600))));

        std::cout << "[TEST 5] Full Auto Chain + Mono->Stereo Echo + Limiter: maxPkL=" << maxPkL
                  << " dB, maxPkR=" << maxPkR << " dB, echoTailL=" << tailL
                  << " dB, echoTailR=" << tailR << " dB, stereoWidthDiff=" << stereoDiffDb
                  << " dB, autoDeMud=" << dsp.telemetry.deMudCutDb.load() << " dB\n";
        assert(!hasBadFloat(chL) && !hasBadFloat(chR));
        assert(maxPkL <= -0.45f && maxPkR <= -0.45f);
        assert(tailL > -45.0f && tailR > -45.0f);
        assert(stereoDiffDb > -45.0f);
    }

    // 6. Zero-sample block & NaN input safety (auval torture checks)
    {
        nsb::VocalsDSP dsp;
        dsp.prepare(SR, BLOCK);
        nsb::Parameters p;
        float dummy[4] = { std::nanf(""), std::numeric_limits<float>::infinity(), 0.0f, 0.0f };
        float* ptrs[2] = { dummy, dummy };
        dsp.process(ptrs, 2, 2, 0, p);
        dsp.process(ptrs, 2, 2, 4, p);
        for (float x : dummy) assert(std::isfinite(x));
        std::cout << "[TEST 6] Zero-sample & NaN/Inf resilience: PASS\n";
    }

    std::cout << "ALL 6 DSP TESTS PASSED!\n";
    return 0;
}
