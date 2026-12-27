#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace nsb {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;

inline float dbToGain(float db) noexcept {
    return std::pow(10.0f, db * 0.05f);
}

inline float gainToDb(float gain) noexcept {
    return 20.0f * std::log10(std::max(gain, 1.0e-6f));
}

inline float clampf(float v, float lo, float hi) noexcept {
    return std::max(lo, std::min(hi, v));
}

inline float flushDenormal(float x) noexcept {
    return (std::abs(x) < 1.0e-20f) ? 0.0f : x;
}

// ============================================================================
// Direct Form II Transposed Biquad Filter (RBJ Cookbook)
// ============================================================================
struct Biquad {
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
    float a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    void reset() noexcept {
        z1 = 0.0f;
        z2 = 0.0f;
    }

    inline float process(float x) noexcept {
        float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        z1 = flushDenormal(z1);
        z2 = flushDenormal(z2);
        return y;
    }

    void setHighPass(float sampleRate, float freq, float q) noexcept {
        freq = clampf(freq, 20.0f, sampleRate * 0.45f);
        float w0 = kTwoPi * freq / sampleRate;
        float c = std::cos(w0);
        float s = std::sin(w0);
        float alpha = s / (2.0f * q);
        float a0 = 1.0f + alpha;
        b0 = ((1.0f + c) * 0.5f) / a0;
        b1 = -(1.0f + c) / a0;
        b2 = ((1.0f + c) * 0.5f) / a0;
        a1 = (-2.0f * c) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    void setLowPass(float sampleRate, float freq, float q) noexcept {
        freq = clampf(freq, 40.0f, sampleRate * 0.45f);
        float w0 = kTwoPi * freq / sampleRate;
        float c = std::cos(w0);
        float s = std::sin(w0);
        float alpha = s / (2.0f * q);
        float a0 = 1.0f + alpha;
        b0 = ((1.0f - c) * 0.5f) / a0;
        b1 = (1.0f - c) / a0;
        b2 = ((1.0f - c) * 0.5f) / a0;
        a1 = (-2.0f * c) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    void setBandPass(float sampleRate, float freq, float q) noexcept {
        freq = clampf(freq, 40.0f, sampleRate * 0.45f);
        float w0 = kTwoPi * freq / sampleRate;
        float c = std::cos(w0);
        float s = std::sin(w0);
        float alpha = s / (2.0f * q);
        float a0 = 1.0f + alpha;
        b0 = alpha / a0;
        b1 = 0.0f;
        b2 = -alpha / a0;
        a1 = (-2.0f * c) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    void setPeaking(float sampleRate, float freq, float q, float gainDb) noexcept {
        freq = clampf(freq, 40.0f, sampleRate * 0.45f);
        float A = std::pow(10.0f, gainDb * 0.025f);
        float w0 = kTwoPi * freq / sampleRate;
        float c = std::cos(w0);
        float s = std::sin(w0);
        float alpha = s / (2.0f * q);
        float a0 = 1.0f + alpha / A;
        b0 = (1.0f + alpha * A) / a0;
        b1 = (-2.0f * c) / a0;
        b2 = (1.0f - alpha * A) / a0;
        a1 = (-2.0f * c) / a0;
        a2 = (1.0f - alpha / A) / a0;
    }

    void setHighShelf(float sampleRate, float freq, float q, float gainDb) noexcept {
        freq = clampf(freq, 500.0f, sampleRate * 0.45f);
        float A = std::pow(10.0f, gainDb * 0.025f);
        float w0 = kTwoPi * freq / sampleRate;
        float c = std::cos(w0);
        float s = std::sin(w0);
        float alpha = s / (2.0f * q);
        float sqrtA2Alpha = 2.0f * std::sqrt(A) * alpha;
        float a0 = (A + 1.0f) - (A - 1.0f) * c + sqrtA2Alpha;
        b0 = (A * ((A + 1.0f) + (A - 1.0f) * c + sqrtA2Alpha)) / a0;
        b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * c)) / a0;
        b2 = (A * ((A + 1.0f) + (A - 1.0f) * c - sqrtA2Alpha)) / a0;
        a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * c)) / a0;
        a2 = ((A + 1.0f) - (A - 1.0f) * c - sqrtA2Alpha) / a0;
    }
};

// ============================================================================
// Parameters & Live Telemetry
// ============================================================================
struct Parameters {
    bool autoMode = true;
    bool bypass = false;
    float clean = 0.55f;   // 0..1
    float gate = 0.35f;    // 0..1
    float deEss = 0.42f;   // 0..1
    float comp = 0.45f;    // 0..1
    float echo = 0.0f;     // 0..1
    float outDb = 0.0f;    // -12..+12 dB
    float hostBpm = 120.0f;
};

struct Telemetry {
    std::atomic<float> inputPeakDb{-60.0f};
    std::atomic<float> inputRmsDb{-60.0f};
    std::atomic<float> outputPeakDb{-60.0f};
    std::atomic<float> outputRmsDb{-60.0f};
    std::atomic<float> gainReductionDb{0.0f};   // positive dB of GR (0..20)
    std::atomic<float> deEssGrDb{0.0f};         // positive dB of de-ess cut
    std::atomic<float> deMudCutDb{0.0f};        // positive dB of mud cut
    std::atomic<float> gateOpen{0.0f};          // 0..1
    std::atomic<float> echoLevelDb{-60.0f};     // dB of wet echo return
    std::atomic<float> noiseFloorDb{-55.0f};    // estimated noise floor dB
    std::atomic<float> autoLocked{0.0f};        // 0..1
};

// ============================================================================
// N.S.B Vocals Core DSP Engine (Mono, Stereo, and Mono-to-Stereo)
// ============================================================================
class VocalsDSP {
public:
    void prepare(double sampleRate, int /*maxBlockSize*/) {
        sr = static_cast<float>(std::max(22050.0, sampleRate));

        // 4th-order Butterworth HPF at 85 Hz
        for (int ch = 0; ch < 2; ++ch) {
            hpf1[ch].setHighPass(sr, 85.0f, 0.54119610f);
            hpf2[ch].setHighPass(sr, 85.0f, 1.30656296f);
            deMudEq[ch].setPeaking(sr, 280.0f, 1.1f, 0.0f);
            presenceEq[ch].setPeaking(sr, 3200.0f, 0.9f, 0.0f);
            airShelf[ch].setHighShelf(sr, 10500.0f, 0.707f, 0.0f);
            deEssEq[ch].setPeaking(sr, 7000.0f, 1.5f, 0.0f);
            echoHpf[ch].setHighPass(sr, 300.0f, 0.707f);
            echoLpf[ch].setLowPass(sr, 3600.0f, 0.707f);
        }

        // Analyzer sidechain filters
        mudDetectBp.setBandPass(sr, 275.0f, 1.1f);
        sibDetectBp.setBandPass(sr, 7000.0f, 1.1f);

        // Pre-allocate stereo echo delay buffer (max 2.0 seconds per channel)
        maxDelaySamples = static_cast<int>(std::ceil(sr * 2.0f)) + 16;
        delayBuf[0].assign(static_cast<size_t>(maxDelaySamples), 0.0f);
        delayBuf[1].assign(static_cast<size_t>(maxDelaySamples), 0.0f);

        // Precompute time constants
        gateAttackCoeff = calcCoeff(0.003f);
        gateReleaseCoeff = calcCoeff(0.140f);
        gateHoldSamples = static_cast<int>(sr * 0.055f);

        rmsCoeff = calcCoeff(0.045f);
        sibAttackCoeff = calcCoeff(0.001f);
        sibReleaseCoeff = calcCoeff(0.035f);
        mudEnvCoeff = calcCoeff(0.080f);

        compAttackCoeff = calcCoeff(0.007f);
        compReleaseCoeff = calcCoeff(0.085f);

        duckAttackCoeff = calcCoeff(0.008f);
        duckReleaseCoeff = calcCoeff(0.220f);

        limAttackCoeff = calcCoeff(0.0002f);
        limReleaseCoeff = calcCoeff(0.050f);

        autoSmoothCoeff = calcCoeff(0.350f);
        meterReleaseCoeff = calcCoeff(0.180f);

        reset();
    }

    void reset() {
        for (int ch = 0; ch < 2; ++ch) {
            hpf1[ch].reset();
            hpf2[ch].reset();
            deMudEq[ch].reset();
            presenceEq[ch].reset();
            airShelf[ch].reset();
            deEssEq[ch].reset();
            echoHpf[ch].reset();
            echoLpf[ch].reset();
            std::fill(delayBuf[ch].begin(), delayBuf[ch].end(), 0.0f);
        }
        mudDetectBp.reset();
        sibDetectBp.reset();
        delayWriteIdx = 0;

        gateEnv = 0.0f;
        gateGain = 1.0f;
        gateHoldCounter = 0;

        fullRmsSq = 1.0e-10f;
        mudRmsSq = 1.0e-10f;
        sibEnv = 0.0f;
        broadEnv = 0.0f;

        noiseFloorDbEst = -55.0f;
        autoMudCutSmooth = 0.0f;
        autoSibBiasSmooth = 0.0f;
        autoCompThreshSmooth = -18.0f;
        autoActiveSmooth = 0.0f;

        deEssGrSmooth = 0.0f;
        compEnvDb = -60.0f;
        compGrDb = 0.0f;
        duckEnv = 0.0f;
        limGain = 1.0f;
        controlCounter = 0;

        smInPeak = 0.0f;
        smOutPeak = 0.0f;
        smInRmsSq = 1.0e-10f;
        smOutRmsSq = 1.0e-10f;
        smEchoEnv = 0.0f;

        telemetry.inputPeakDb.store(-60.0f, std::memory_order_relaxed);
        telemetry.inputRmsDb.store(-60.0f, std::memory_order_relaxed);
        telemetry.outputPeakDb.store(-60.0f, std::memory_order_relaxed);
        telemetry.outputRmsDb.store(-60.0f, std::memory_order_relaxed);
        telemetry.gainReductionDb.store(0.0f, std::memory_order_relaxed);
        telemetry.deEssGrDb.store(0.0f, std::memory_order_relaxed);
        telemetry.deMudCutDb.store(0.0f, std::memory_order_relaxed);
        telemetry.gateOpen.store(0.0f, std::memory_order_relaxed);
        telemetry.echoLevelDb.store(-60.0f, std::memory_order_relaxed);
        telemetry.noiseFloorDb.store(-55.0f, std::memory_order_relaxed);
        telemetry.autoLocked.store(0.0f, std::memory_order_relaxed);
    }

    // Processes in-place. Supports numInCh in {1,2}, numOutCh in {1,2} (1->1, 2->2, 1->2).
    void process(float* const* channels, int numInCh, int numOutCh, int numSamples, const Parameters& p) {
        if (numSamples <= 0 || numOutCh <= 0 || numInCh <= 0)
            return;

        float* chL = channels[0];
        float* chR = (numOutCh >= 2) ? channels[1] : nullptr;

        // Mono-to-Stereo duplication of input
        if (numInCh == 1 && numOutCh >= 2 && chR != nullptr) {
            std::copy(chL, chL + numSamples, chR);
        }

        const bool stereoOut = (numOutCh >= 2 && chR != nullptr);

        // Compute tempo-synced delay times (1/8 note L, dotted-1/8 R for wide ping-pong)
        float bpm = clampf(p.hostBpm > 20.0f ? p.hostBpm : 120.0f, 55.0f, 220.0f);
        float eighthSec = 30.0f / bpm; // 60 / bpm / 2
        int delaySamplesL = clampInt(static_cast<int>(sr * eighthSec), 64, maxDelaySamples - 4);
        int delaySamplesR = clampInt(static_cast<int>(sr * eighthSec * 1.5f), 64, maxDelaySamples - 4);

        const float outGain = dbToGain(clampf(p.outDb, -12.0f, 12.0f));
        const float limCeiling = dbToGain(-0.5f); // -0.5 dBTP ceiling

        float blockMaxGr = 0.0f;
        float blockMaxDeEss = 0.0f;
        float blockMaxMudCut = 0.0f;

        for (int i = 0; i < numSamples; ++i) {
            float inL = std::isfinite(chL[i]) ? chL[i] : 0.0f;
            float inR = stereoOut ? (std::isfinite(chR[i]) ? chR[i] : 0.0f) : inL;

            // Input metering
            float inAbs = std::max(std::abs(inL), std::abs(inR));
            smInPeak = (inAbs > smInPeak) ? inAbs : (smInPeak * meterReleaseCoeff + inAbs * (1.0f - meterReleaseCoeff));
            float inMono = stereoOut ? 0.5f * (inL + inR) : inL;
            smInRmsSq = smInRmsSq * rmsCoeff + (inMono * inMono) * (1.0f - rmsCoeff);

            if (p.bypass) {
                chL[i] = inL;
                if (stereoOut) chR[i] = inR;
                smOutPeak = smInPeak;
                smOutRmsSq = smInRmsSq;
                continue;
            }

            // ----------------------------------------------------------------
            // Stage 1: Steep 85 Hz High-Pass Filter (4th-order Butterworth)
            // ----------------------------------------------------------------
            float xL = hpf2[0].process(hpf1[0].process(inL));
            float xR = stereoOut ? hpf2[1].process(hpf1[1].process(inR)) : xL;
            float mono = stereoOut ? 0.5f * (xL + xR) : xL;

            // ----------------------------------------------------------------
            // Stage 2: Real-Time Adaptive Analyzer (AUTO MODE)
            // ----------------------------------------------------------------
            float absMono = std::abs(mono);
            fullRmsSq = fullRmsSq * rmsCoeff + (mono * mono) * (1.0f - rmsCoeff);
            float fullRmsDb = gainToDb(std::sqrt(std::max(fullRmsSq, 1.0e-12f)));

            // Noise floor tracking: drops quickly when quiet, rises very slowly when signal stays low
            if (fullRmsDb < noiseFloorDbEst) {
                noiseFloorDbEst += (fullRmsDb - noiseFloorDbEst) * 0.0025f;
            } else if (fullRmsDb < noiseFloorDbEst + 8.0f) {
                noiseFloorDbEst += (fullRmsDb - noiseFloorDbEst) * 0.00018f;
            }
            noiseFloorDbEst = clampf(noiseFloorDbEst, -64.0f, -26.0f);

            // Mud band (~275 Hz) and Sibilance band (~7 kHz) analysis
            float mudSample = mudDetectBp.process(mono);
            mudRmsSq = mudRmsSq * mudEnvCoeff + (mudSample * mudSample) * (1.0f - mudEnvCoeff);
            float mudRmsDb = gainToDb(std::sqrt(std::max(mudRmsSq, 1.0e-12f)));

            float sibSample = std::abs(sibDetectBp.process(mono));
            sibEnv = (sibSample > sibEnv)
                         ? (sibEnv * sibAttackCoeff + sibSample * (1.0f - sibAttackCoeff))
                         : (sibEnv * sibReleaseCoeff + sibSample * (1.0f - sibReleaseCoeff));
            broadEnv = (absMono > broadEnv)
                           ? (broadEnv * sibAttackCoeff + absMono * (1.0f - sibAttackCoeff))
                           : (broadEnv * sibReleaseCoeff + absMono * (1.0f - sibReleaseCoeff));

            bool vocalActive = (fullRmsDb > noiseFloorDbEst + 7.5f) && (fullRmsDb > -44.0f);
            float autoTargetLock = (p.autoMode && vocalActive) ? 1.0f : 0.0f;
            autoActiveSmooth = autoActiveSmooth * autoSmoothCoeff + autoTargetLock * (1.0f - autoSmoothCoeff);

            if (p.autoMode && vocalActive) {
                // Excess low-mid mud ratio drives extra de-mud cut (0..4.5 dB)
                float mudRatioDb = mudRmsDb - fullRmsDb; // typically -14 to -3 dB
                float targetAutoMud = clampf((mudRatioDb + 10.5f) * 0.55f, 0.0f, 4.5f);
                autoMudCutSmooth = autoMudCutSmooth * autoSmoothCoeff + targetAutoMud * (1.0f - autoSmoothCoeff);

                // Excess sibilance ratio drives extra de-ess sensitivity (0..6 dB bias)
                float sibRatioDb = gainToDb(sibEnv) - gainToDb(broadEnv);
                float targetSibBias = clampf((sibRatioDb + 14.0f) * 0.55f, 0.0f, 6.0f);
                autoSibBiasSmooth = autoSibBiasSmooth * autoSmoothCoeff + targetSibBias * (1.0f - autoSmoothCoeff);

                // Adaptive compressor threshold targets ~4-5 dB below active vocal RMS
                float targetCompThresh = clampf(fullRmsDb - 4.5f, -30.0f, -10.0f);
                autoCompThreshSmooth = autoCompThreshSmooth * autoSmoothCoeff + targetCompThresh * (1.0f - autoSmoothCoeff);
            } else if (!p.autoMode) {
                autoMudCutSmooth *= autoSmoothCoeff;
                autoSibBiasSmooth *= autoSmoothCoeff;
            }

            // ----------------------------------------------------------------
            // Stage 3: Smart Vocal Noise Gate / Soft Downward Expander
            // ----------------------------------------------------------------
            float gateAmount = clampf(p.gate, 0.0f, 1.0f);
            float gateThreshDb = -58.0f + gateAmount * 40.0f; // -58 to -18 dB
            if (p.autoMode) {
                float autoGateThresh = clampf(noiseFloorDbEst + 7.0f, -56.0f, -24.0f);
                // Blend auto threshold with knob trim
                gateThreshDb = clampf(autoGateThresh + (gateAmount - 0.35f) * 18.0f, -60.0f, -20.0f);
            }

            gateEnv = (absMono > gateEnv)
                          ? (gateEnv * gateAttackCoeff + absMono * (1.0f - gateAttackCoeff))
                          : (gateEnv * gateReleaseCoeff + absMono * (1.0f - gateReleaseCoeff));
            float gateEnvDb = gainToDb(gateEnv);

            float targetGateGain = 1.0f;
            if (gateAmount > 0.001f || p.autoMode) {
                if (gateEnvDb >= gateThreshDb) {
                    gateHoldCounter = gateHoldSamples;
                    targetGateGain = 1.0f;
                } else if (gateHoldCounter > 0) {
                    --gateHoldCounter;
                    targetGateGain = 1.0f;
                } else {
                    float underDb = gateThreshDb - gateEnvDb;
                    // Smooth downward expander (ratio ~3.8:1, max -36 dB)
                    float attenDb = std::min(underDb * 3.4f, 42.0f);
                    targetGateGain = dbToGain(-attenDb);
                }
            }
            float gCoeff = (targetGateGain > gateGain) ? gateAttackCoeff : gateReleaseCoeff;
            gateGain = gateGain * gCoeff + targetGateGain * (1.0f - gCoeff);

            xL *= gateGain;
            xR *= gateGain;

            // ----------------------------------------------------------------
            // Stage 4: De-Mud & Clarity Sculpt (CLEAN) + Stage 5: Dynamic De-Esser
            // ----------------------------------------------------------------
            float cleanAmt = clampf(p.clean, 0.0f, 1.0f);
            float totalMudCut = clampf(cleanAmt * 5.0f + (p.autoMode ? autoMudCutSmooth : 0.0f), 0.0f, 8.5f);
            float presenceBoost = cleanAmt * 3.8f;
            float airBoost = cleanAmt * 3.2f;
            blockMaxMudCut = std::max(blockMaxMudCut, totalMudCut);

            // Dynamic De-Esser detector (5.5 - 9 kHz band vs broadband)
            float deEssAmt = clampf(p.deEss, 0.0f, 1.0f);
            float sibDb = gainToDb(sibEnv);
            float broadDb = gainToDb(broadEnv);
            float sibExcess = (sibDb - broadDb) + 12.5f + (p.autoMode ? autoSibBiasSmooth : 0.0f);
            float deEssThresh = 10.5f - deEssAmt * 11.0f; // lower threshold as knob turns up
            float targetDeEssCut = 0.0f;
            if ((deEssAmt > 0.001f || p.autoMode) && sibDb > -48.0f && sibExcess > deEssThresh) {
                targetDeEssCut = clampf((sibExcess - deEssThresh) * (0.65f + deEssAmt * 0.75f), 0.0f, 10.5f);
            }
            float deCoeff = (targetDeEssCut > deEssGrSmooth) ? sibAttackCoeff : sibReleaseCoeff;
            deEssGrSmooth = deEssGrSmooth * deCoeff + targetDeEssCut * (1.0f - deCoeff);
            blockMaxDeEss = std::max(blockMaxDeEss, deEssGrSmooth);

            // Update EQ coefficients at control rate (every 32 samples) to avoid zipper noise & save CPU
            if ((controlCounter & 31) == 0) {
                for (int ch = 0; ch < (stereoOut ? 2 : 1); ++ch) {
                    deMudEq[ch].setPeaking(sr, 280.0f, 1.1f, -totalMudCut);
                    presenceEq[ch].setPeaking(sr, 3200.0f, 0.9f, presenceBoost);
                    airShelf[ch].setHighShelf(sr, 10500.0f, 0.707f, airBoost);
                    deEssEq[ch].setPeaking(sr, 7000.0f, 1.5f, -deEssGrSmooth);
                }
            }
            ++controlCounter;

            xL = deEssEq[0].process(airShelf[0].process(presenceEq[0].process(deMudEq[0].process(xL))));
            if (stereoOut) {
                xR = deEssEq[1].process(airShelf[1].process(presenceEq[1].process(deMudEq[1].process(xR))));
            } else {
                xR = xL;
            }

            // ----------------------------------------------------------------
            // Stage 6: Smooth Upfront Vocal Compressor (Soft-Knee + Auto Makeup)
            // ----------------------------------------------------------------
            float compAmt = clampf(p.comp, 0.0f, 1.0f);
            float compDet = std::max(std::abs(xL), std::abs(xR));
            float compDetDb = gainToDb(compDet);
            float cCoeff = (compDetDb > compEnvDb) ? compAttackCoeff : compReleaseCoeff;
            compEnvDb = compEnvDb * cCoeff + compDetDb * (1.0f - cCoeff);

            float compThresh = -8.0f - compAmt * 22.0f; // -8 to -30 dB
            if (p.autoMode) {
                compThresh = clampf(autoCompThreshSmooth - (compAmt - 0.45f) * 14.0f, -32.0f, -8.0f);
            }
            float compRatio = 1.8f + compAmt * 3.7f; // 1.8:1 to 5.5:1
            const float knee = 6.0f;

            float grDb = 0.0f;
            if (compAmt > 0.001f || p.autoMode) {
                float over = compEnvDb - compThresh;
                if (over > -knee * 0.5f) {
                    if (over < knee * 0.5f) {
                        float k = over + knee * 0.5f;
                        grDb = (1.0f - 1.0f / compRatio) * (k * k) / (2.0f * knee);
                    } else {
                        grDb = over * (1.0f - 1.0f / compRatio);
                    }
                }
            }
            compGrDb = clampf(grDb, 0.0f, 20.0f);
            blockMaxGr = std::max(blockMaxGr, compGrDb);

            // Musical auto-makeup so vocals stay upfront without clipping
            float makeupDb = compAmt * 3.8f;
            float compGain = dbToGain(-compGrDb + makeupDb);
            xL *= compGain;
            xR *= compGain;

            // ----------------------------------------------------------------
            // Stage 7: Studio Vocal Echo (Tempo-Synced Ping-Pong + Vocal Ducking)
            // ----------------------------------------------------------------
            float echoAmt = clampf(p.echo, 0.0f, 1.0f);
            float dryAbs = std::max(std::abs(xL), std::abs(xR));
            float dCoeff = (dryAbs > duckEnv) ? duckAttackCoeff : duckReleaseCoeff;
            duckEnv = duckEnv * dCoeff + dryAbs * (1.0f - dCoeff);

            // Read delayed samples
            int readIdxL = delayWriteIdx - delaySamplesL;
            if (readIdxL < 0) readIdxL += maxDelaySamples;
            int readIdxR = delayWriteIdx - delaySamplesR;
            if (readIdxR < 0) readIdxR += maxDelaySamples;

            float tapL = delayBuf[0][static_cast<size_t>(readIdxL)];
            float tapR = delayBuf[1][static_cast<size_t>(readIdxR)];

            // Filter feedback loop (300 Hz HPF + 3.6 kHz LPF = dark analog vocal slap)
            float filtL = echoLpf[0].process(echoHpf[0].process(tapL));
            float filtR = echoLpf[1].process(echoHpf[1].process(tapR));

            float feedback = 0.18f + echoAmt * 0.34f; // up to 0.52 feedback
            float echoIn = 0.5f * (xL + xR);

            // Ping-pong cross-feed
            delayBuf[0][static_cast<size_t>(delayWriteIdx)] = flushDenormal(echoIn + filtR * feedback);
            delayBuf[1][static_cast<size_t>(delayWriteIdx)] = flushDenormal(echoIn * 0.75f + filtL * feedback);
            if (++delayWriteIdx >= maxDelaySamples) delayWriteIdx = 0;

            float wetL = 0.0f;
            float wetR = 0.0f;
            if (echoAmt > 0.001f) {
                // Duck echo return up to -9 dB while vocalist is actively singing/rapping
                float duckDb = clampf((gainToDb(duckEnv) + 26.0f) * 0.45f, 0.0f, 9.0f);
                float duckGain = dbToGain(-duckDb);
                float wetMix = echoAmt * 0.55f * duckGain;
                wetL = filtL * wetMix;
                wetR = stereoOut ? (filtR * wetMix) : (0.5f * (filtL + filtR) * wetMix);
            }

            float wetAbs = std::max(std::abs(wetL), std::abs(wetR));
            smEchoEnv = (wetAbs > smEchoEnv) ? wetAbs : (smEchoEnv * meterReleaseCoeff + wetAbs * (1.0f - meterReleaseCoeff));

            float yL = (xL + wetL) * outGain;
            float yR = (xR + wetR) * outGain;

            // ----------------------------------------------------------------
            // Stage 8: True-Peak Ceiling Limiter (-0.5 dBTP)
            // ----------------------------------------------------------------
            float peakOut = std::max(std::abs(yL), std::abs(yR));
            float targetLim = (peakOut > limCeiling) ? (limCeiling / peakOut) : 1.0f;
            float lCoeff = (targetLim < limGain) ? limAttackCoeff : limReleaseCoeff;
            limGain = limGain * lCoeff + targetLim * (1.0f - lCoeff);

            yL *= limGain;
            yR *= limGain;

            // Hard safety clamp at -0.5 dBTP so it is mathematically impossible to clip Logic
            yL = clampf(yL, -limCeiling, limCeiling);
            yR = clampf(yR, -limCeiling, limCeiling);

            chL[i] = yL;
            if (stereoOut) chR[i] = yR;

            // Output metering
            float outAbs = std::max(std::abs(yL), std::abs(yR));
            smOutPeak = (outAbs > smOutPeak) ? outAbs : (smOutPeak * meterReleaseCoeff + outAbs * (1.0f - meterReleaseCoeff));
            float outMono = stereoOut ? 0.5f * (yL + yR) : yL;
            smOutRmsSq = smOutRmsSq * rmsCoeff + (outMono * outMono) * (1.0f - rmsCoeff);
        }

        // Publish lock-free telemetry once per block
        telemetry.inputPeakDb.store(clampf(gainToDb(smInPeak), -60.0f, 6.0f), std::memory_order_relaxed);
        telemetry.inputRmsDb.store(clampf(gainToDb(std::sqrt(std::max(smInRmsSq, 1.0e-12f))), -60.0f, 6.0f), std::memory_order_relaxed);
        telemetry.outputPeakDb.store(clampf(gainToDb(smOutPeak), -60.0f, 6.0f), std::memory_order_relaxed);
        telemetry.outputRmsDb.store(clampf(gainToDb(std::sqrt(std::max(smOutRmsSq, 1.0e-12f))), -60.0f, 6.0f), std::memory_order_relaxed);
        telemetry.gainReductionDb.store(p.bypass ? 0.0f : blockMaxGr, std::memory_order_relaxed);
        telemetry.deEssGrDb.store(p.bypass ? 0.0f : blockMaxDeEss, std::memory_order_relaxed);
        telemetry.deMudCutDb.store(p.bypass ? 0.0f : blockMaxMudCut, std::memory_order_relaxed);
        telemetry.gateOpen.store(p.bypass ? 1.0f : clampf(gateGain, 0.0f, 1.0f), std::memory_order_relaxed);
        telemetry.echoLevelDb.store(p.bypass ? -60.0f : clampf(gainToDb(smEchoEnv), -60.0f, 0.0f), std::memory_order_relaxed);
        telemetry.noiseFloorDb.store(noiseFloorDbEst, std::memory_order_relaxed);
        telemetry.autoLocked.store(p.bypass ? 0.0f : autoActiveSmooth, std::memory_order_relaxed);
    }

    Telemetry telemetry;

private:
    float calcCoeff(float timeSec) const noexcept {
        return std::exp(-1.0f / std::max(1.0f, sr * timeSec));
    }

    static int clampInt(int v, int lo, int hi) noexcept {
        return std::max(lo, std::min(hi, v));
    }

    float sr = 48000.0f;

    Biquad hpf1[2], hpf2[2];
    Biquad deMudEq[2], presenceEq[2], airShelf[2], deEssEq[2];
    Biquad echoHpf[2], echoLpf[2];
    Biquad mudDetectBp, sibDetectBp;

    std::vector<float> delayBuf[2];
    int maxDelaySamples = 96000;
    int delayWriteIdx = 0;

    float gateAttackCoeff = 0.99f, gateReleaseCoeff = 0.999f;
    int gateHoldSamples = 2400;
    float gateEnv = 0.0f, gateGain = 1.0f;
    int gateHoldCounter = 0;

    float rmsCoeff = 0.999f;
    float sibAttackCoeff = 0.98f, sibReleaseCoeff = 0.999f;
    float mudEnvCoeff = 0.999f;
    float compAttackCoeff = 0.99f, compReleaseCoeff = 0.999f;
    float duckAttackCoeff = 0.99f, duckReleaseCoeff = 0.999f;
    float limAttackCoeff = 0.9f, limReleaseCoeff = 0.999f;
    float autoSmoothCoeff = 0.9999f;
    float meterReleaseCoeff = 0.999f;

    float fullRmsSq = 1.0e-10f, mudRmsSq = 1.0e-10f;
    float sibEnv = 0.0f, broadEnv = 0.0f;

    float noiseFloorDbEst = -55.0f;
    float autoMudCutSmooth = 0.0f;
    float autoSibBiasSmooth = 0.0f;
    float autoCompThreshSmooth = -18.0f;
    float autoActiveSmooth = 0.0f;

    float deEssGrSmooth = 0.0f;
    float compEnvDb = -60.0f, compGrDb = 0.0f;
    float duckEnv = 0.0f;
    float limGain = 1.0f;
    uint32_t controlCounter = 0;

    float smInPeak = 0.0f, smOutPeak = 0.0f;
    float smInRmsSq = 1.0e-10f, smOutRmsSq = 1.0e-10f;
    float smEchoEnv = 0.0f;
};

} // namespace nsb
