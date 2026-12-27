#include "../Source/NSBVocalsDSP.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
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
        const size_t N = 96000;
        std::vector<float> chL(N, 0.0f), chR(N, 0.0f);
        for (size_t i = 0; i < N; ++i) {
            float hiss = 0.002f * dist(rng);
            float v = 0.0f;
            if (i >= 9600 && i < 40800) {
                float t = float(i) / float(SR);
                v = 0.35f * std::sin(nsb::kTwoPi * 220.0f * t)
                  + 0.25f * std::sin(nsb::kTwoPi * 280.0f * t)
                  + 0.14f * std::sin(nsb::kTwoPi * 1200.0f * t)
                  + 0.10f * std::sin(nsb::kTwoPi * 6800.0f * t);
            }
            chL[i] = hiss + v;
        }
        for (size_t pos = 0; pos < N; pos += BLOCK) {
            float* ptrs[2] = { chL.data() + pos, chR.data() + pos };
            dsp.process(ptrs, 1, 2, std::min<int>(BLOCK, int(N - pos)), p);
        }
        float maxPkL = peakDb(chL, 0, N);
        float maxPkR = peakDb(chR, 0, N);
        float tailL = rmsDb(chL, 45600, 62400);
        float tailR = rmsDb(chR, 45600, 62400);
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

    // 7. AI Agent Harshness Detection & Dynamic Suppression Test (3.4 kHz harsh spike)
    {
        nsb::VocalsDSP dspManual, dspAuto;
        dspManual.prepare(SR, BLOCK);
        dspAuto.prepare(SR, BLOCK);

        nsb::Parameters pManual, pAuto;
        pManual.autoMode = false; pManual.clean = 0.0f; pManual.gate = 0.0f; pManual.deEss = 0.0f; pManual.comp = 0.0f; pManual.echo = 0.0f;
        pAuto.autoMode   = true;  pAuto.clean   = 0.0f; pAuto.gate   = 0.0f; pAuto.deEss   = 0.0f; pAuto.comp   = 0.0f; pAuto.echo   = 0.0f;

        const size_t N = 48000;
        std::vector<float> bufManual(N), bufAuto(N);
        for (size_t i = 0; i < N; ++i) {
            float t = float(i) / float(SR);
            // Vocal body (220 Hz) + strong harsh glare spike at 3.4 kHz
            float sig = 0.10f * std::sin(nsb::kTwoPi * 220.0f * t)
                      + 0.30f * std::sin(nsb::kTwoPi * 3400.0f * t);
            bufManual[i] = sig;
            bufAuto[i]   = sig;
        }

        float maxHarshCut = 0.0f;
        float detectedFreq = 0.0f;
        for (size_t pos = 0; pos < N; pos += BLOCK) {
            int n = std::min<int>(BLOCK, int(N - pos));
            float* ptrM[1] = { bufManual.data() + pos };
            float* ptrA[1] = { bufAuto.data() + pos };
            dspManual.process(ptrM, 1, 1, n, pManual);
            dspAuto.process(ptrA, 1, 1, n, pAuto);
            maxHarshCut = std::max(maxHarshCut, dspAuto.telemetry.aiHarshCutDb.load());
            detectedFreq = dspAuto.telemetry.aiHarshFreqHz.load();
        }

        // Measure 3.4 kHz band energy before vs after AI suppression using a narrow bandpass
        nsb::Biquad bpM, bpA;
        bpM.setBandPass(float(SR), 3400.0f, 3.0f);
        bpA.setBandPass(float(SR), 3400.0f, 3.0f);
        std::vector<float> hM(N), hA(N);
        for (size_t i = 0; i < N; ++i) {
            hM[i] = bpM.process(bufManual[i]);
            hA[i] = bpA.process(bufAuto[i]);
        }
        float harshManualDb = rmsDb(hM, 24000, 48000);
        float harshAutoDb   = rmsDb(hA, 24000, 48000);
        float reductionDb   = harshManualDb - harshAutoDb;

        std::cout << "[TEST 7] AI Harshness Suppressor (3.4kHz glare): manual=" << harshManualDb
                  << " dB -> auto=" << harshAutoDb << " dB (reduction=" << reductionDb
                  << " dB, aiHarshCut=" << maxHarshCut << " dB @ " << detectedFreq << " Hz)\n";
        assert(!hasBadFloat(bufAuto));
        assert(maxHarshCut > 2.0f);
        assert(reductionDb > 2.5f);
        assert(detectedFreq >= 2600.0f && detectedFreq <= 4200.0f);
    }

    // 8. AI Agent Transient Peak Catcher Test (+6 dB shout transients -> crest factor reduced cleanly)
    {
        nsb::VocalsDSP dsp;
        dsp.prepare(SR, BLOCK);
        nsb::Parameters p;
        p.autoMode = true;
        p.clean = 0.0f; p.gate = 0.0f; p.deEss = 0.0f; p.comp = 0.0f; p.echo = 0.0f; p.outDb = 0.0f;

        const size_t N = 48000;
        std::vector<float> inBuf(N), outBuf(N);
        for (size_t i = 0; i < N; ++i) {
            float t = float(i) / float(SR);
            // Steady -18 dBFS vocal body
            float base = 0.14f * std::sin(nsb::kTwoPi * 260.0f * t)
                       + 0.06f * std::sin(nsb::kTwoPi * 520.0f * t);
            // Inject sudden +12 dB shout transients (20 ms bursts every 0.25 s)
            size_t mod = i % 12000;
            if (i >= 18000 && mod < 960) {
                base *= 4.2f; // strong transient peak spike
            }
            inBuf[i] = base;
            outBuf[i] = base;
        }

        float inCrest  = peakDb(inBuf, 18000, 48000) - rmsDb(inBuf, 18000, 48000);
        float maxPeakGr = 0.0f;
        for (size_t pos = 0; pos < N; pos += BLOCK) {
            int n = std::min<int>(BLOCK, int(N - pos));
            float* ptrs[1] = { outBuf.data() + pos };
            dsp.process(ptrs, 1, 1, n, p);
            maxPeakGr = std::max(maxPeakGr, dsp.telemetry.aiPeakGrDb.load());
        }
        float outPk    = peakDb(outBuf, 18000, 48000);
        float outCrest = outPk - rmsDb(outBuf, 18000, 48000);

        std::cout << "[TEST 8] AI Peak Catcher (shout transients): inCrest=" << inCrest
                  << " dB -> outCrest=" << outCrest << " dB, maxAiPeakGR=" << maxPeakGr
                  << " dB, outPeak=" << outPk << " dB\n";
        assert(!hasBadFloat(outBuf));
        assert(maxPeakGr > 2.5f);
        assert(outCrest < inCrest - 1.5f);
        assert(outPk <= -0.45f);
    }

    // 9. All 10 Presets Stability & AI Lock Verification
    {
        struct PresetTest { const char* name; float clean, gate, deEss, comp, echo, outDb; };
        const PresetTest presets[10] = {
            { "01 Instant Clean",     0.55f, 0.35f, 0.42f, 0.45f, 0.00f, 0.0f },
            { "02 Raw Rap",           0.68f, 0.52f, 0.38f, 0.64f, 0.00f, 1.0f },
            { "03 Dark Grime Lead",   0.74f, 0.46f, 0.44f, 0.58f, 0.14f, 0.8f },
            { "04 Bright Hook",       0.78f, 0.30f, 0.52f, 0.52f, 0.24f, 0.5f },
            { "05 Heavy Room Rescue", 0.76f, 0.72f, 0.46f, 0.56f, 0.00f, 0.5f },
            { "06 Bedroom Mic Fix",   0.66f, 0.58f, 0.68f, 0.50f, 0.00f, 0.4f },
            { "07 Ad-Lib Echo",       0.72f, 0.48f, 0.50f, 0.60f, 0.48f, 0.0f },
            { "08 Radio Ready",       0.64f, 0.42f, 0.56f, 0.74f, 0.00f, 1.2f },
            { "09 Silky Melodic",     0.60f, 0.22f, 0.48f, 0.44f, 0.28f, 0.3f },
            { "10 Late Night Slap",   0.58f, 0.38f, 0.45f, 0.50f, 0.36f, 0.0f }
        };
        for (int idx = 0; idx < 10; ++idx) {
            nsb::VocalsDSP dsp;
            dsp.prepare(SR, BLOCK);
            nsb::Parameters p;
            p.autoMode = true;
            p.clean = presets[idx].clean; p.gate = presets[idx].gate; p.deEss = presets[idx].deEss;
            p.comp  = presets[idx].comp;  p.echo = presets[idx].echo; p.outDb = presets[idx].outDb;
            std::vector<float> bufL(36000), bufR(36000);
            for (size_t i = 0; i < 36000; ++i) {
                float t = float(i) / float(SR);
                bufL[i] = 0.22f * std::sin(nsb::kTwoPi * 240.0f * t) + 0.08f * std::sin(nsb::kTwoPi * 3300.0f * t);
                bufR[i] = bufL[i];
            }
            for (size_t pos = 0; pos < 36000; pos += BLOCK) {
                float* ptrs[2] = { bufL.data() + pos, bufR.data() + pos };
                dsp.process(ptrs, 2, 2, std::min<int>(BLOCK, int(36000 - pos)), p);
            }
            assert(!hasBadFloat(bufL) && !hasBadFloat(bufR));
            assert(peakDb(bufL, 0, 36000) <= -0.45f);
            assert(dsp.telemetry.aiState.load() >= static_cast<int>(nsb::AIAgentState::Active));
        }
        std::cout << "[TEST 9] All 10 Studio Presets (Stereo + AI Agent Lock + Ceiling): PASS\n";
    }

    std::cout << "ALL 9 DSP + AI AGENT TESTS PASSED!\n";
    return 0;
}
