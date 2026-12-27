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
// Parameters & Lock-Free Live Telemetry (60 Hz UI + Intelligent Vocal AI Agent)
// ============================================================================
enum class AIAgentState : int {
    Manual   = 0,
    Scanning = 1,
    Active   = 2,
    Locked   = 3
};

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
    // Core metering
    std::atomic<float> inputPeakDb{-60.0f};
    std::atomic<float> inputRmsDb{-60.0f};
    std::atomic<float> outputPeakDb{-60.0f};
    std::atomic<float> outputRmsDb{-60.0f};
    std::atomic<float> gainReductionDb{0.0f};   // positive dB of main comp GR (0..20)
    std::atomic<float> deEssGrDb{0.0f};         // positive dB of de-ess cut
    std::atomic<float> deMudCutDb{0.0f};        // positive dB of mud cut
    std::atomic<float> gateOpen{0.0f};          // 0..1
    std::atomic<float> echoLevelDb{-60.0f};     // dB of wet echo return
    std::atomic<float> noiseFloorDb{-55.0f};    // estimated noise floor dB
    std::atomic<float> autoLocked{0.0f};        // 0..1

    // Embedded Intelligent Vocal AI Agent telemetry
    std::atomic<float> aiPeakGrDb{0.0f};        // positive dB of fast AI Peak Catcher GR
    std::atomic<float> aiHarshCutDb{0.0f};      // positive dB of dynamic harshness cut (0..6)
    std::atomic<float> aiHarshFreqHz{3400.0f};  // detected dominant harshness freq (2200..4800 Hz)
    std::atomic<float> aiMudCutDb{0.0f};        // positive dB of AI mud cut
    std::atomic<float> aiSibCutDb{0.0f};        // positive dB of AI sibilance cut
    std::atomic<float> aiNasalCutDb{0.0f};      // positive dB of AI nasal honk notch (0..4)
    std::atomic<float> aiAirBoostDb{0.0f};      // dB of adaptive air lift (0..3.5)
    std::atomic<float> aiHpfHz{85.0f};          // adaptive plosive/rumble HPF cutoff (65..135 Hz)
    std::atomic<float> aiCrestDb{8.0f};         // measured vocal crest factor (peak - rms dB)
    std::atomic<int>   aiState{static_cast<int>(AIAgentState::Scanning)};
};

// ============================================================================
// N.S.B Vocals Core DSP Engine + Embedded Local Intelligent Vocal AI Agent
// Zero-latency, 100% local, allocation-free audio thread, Mono / Stereo / 1->2
// ============================================================================
class VocalsDSP {
public:
    void prepare(double sampleRate, int /*maxBlockSize*/) {
        sr = static_cast<float>(std::max(22050.0, sampleRate));

        // 4th-order Butterworth HPF (default 85 Hz; AI Agent adapts 65..135 Hz)
        for (int ch = 0; ch < 2; ++ch) {
            hpf1[ch].setHighPass(sr, 85.0f, 0.54119610f);
            hpf2[ch].setHighPass(sr, 85.0f, 1.30656296f);
            deMudEq[ch].setPeaking(sr, 280.0f, 1.1f, 0.0f);
            nasalEq[ch].setPeaking(sr, 1300.0f, 2.2f, 0.0f);
            harshEq[ch].setPeaking(sr, 3400.0f, 2.2f, 0.0f);
            presenceEq[ch].setPeaking(sr, 3200.0f, 0.9f, 0.0f);
            airShelf[ch].setHighShelf(sr, 10500.0f, 0.707f, 0.0f);
            deEssEq[ch].setPeaking(sr, 7000.0f, 1.5f, 0.0f);
            echoHpf[ch].setHighPass(sr, 300.0f, 0.707f);
            echoLpf[ch].setLowPass(sr, 3600.0f, 0.707f);
        }

        // 7-Band Perceptual AI Analyzer Sidechain Filters
        plosiveDetectBp.setBandPass(sr, 70.0f, 0.85f);     // Band 1: 20-110 Hz sub/plosives
        mudLowBp.setBandPass(sr, 215.0f, 1.3f);            // Band 2a: lower mud
        mudHighBp.setBandPass(sr, 345.0f, 1.3f);           // Band 2b: upper mud
        nasalDetectBp.setBandPass(sr, 1300.0f, 1.4f);      // Band 3: 900-1800 Hz nasal honk
        harshLowBp.setBandPass(sr, 2650.0f, 1.6f);         // Band 4a: lower harshness (2.2-3.3 kHz)
        harshHighBp.setBandPass(sr, 3950.0f, 1.6f);        // Band 4b: upper harshness (3.3-4.8 kHz)
        sibDetectBp.setBandPass(sr, 7200.0f, 1.1f);        // Band 5: 5.5-9.5 kHz sibilance
        airDetectBp.setBandPass(sr, 12500.0f, 0.85f);      // Band 6: 10-16 kHz air/dullness

        // Pre-allocate stereo echo delay buffer (max 2.0 seconds per channel)
        maxDelaySamples = static_cast<int>(std::ceil(sr * 2.0f)) + 16;
        delayBuf[0].assign(static_cast<size_t>(maxDelaySamples), 0.0f);
        delayBuf[1].assign(static_cast<size_t>(maxDelaySamples), 0.0f);

        // Precompute time constants
        gateAttackCoeff  = calcCoeff(0.003f);
        gateReleaseCoeff = calcCoeff(0.140f);
        gateHoldSamples  = static_cast<int>(sr * 0.055f);

        rmsCoeff         = calcCoeff(0.045f);
        bandRmsCoeff     = calcCoeff(0.065f);
        sibAttackCoeff   = calcCoeff(0.001f);
        sibReleaseCoeff  = calcCoeff(0.035f);

        // Fast Soothe-style harshness detector (3 ms attack, 55 ms release)
        harshAttackCoeff  = calcCoeff(0.003f);
        harshReleaseCoeff = calcCoeff(0.055f);

        // Fast AI Peak Catcher (FET transient limiter: 0.25 ms attack, 38 ms release)
        peakDetAttackCoeff  = calcCoeff(0.00025f);
        peakDetReleaseCoeff = calcCoeff(0.030f);
        peakGrAttackCoeff   = calcCoeff(0.00004f);
        peakGrReleaseCoeff  = calcCoeff(0.042f);

        compAttackCoeff  = calcCoeff(0.007f);
        compReleaseCoeff = calcCoeff(0.085f);

        duckAttackCoeff  = calcCoeff(0.008f);
        duckReleaseCoeff = calcCoeff(0.220f);

        limAttackCoeff   = calcCoeff(0.0002f);
        limReleaseCoeff  = calcCoeff(0.050f);

        autoSmoothCoeff  = calcCoeff(0.220f);
        hpfSmoothCoeff   = calcCoeff(0.180f);
        meterReleaseCoeff = calcCoeff(0.180f);

        reset();
    }

    void requestReanalyze() noexcept {
        reanalyzePending.store(true, std::memory_order_relaxed);
    }

    void reset() {
        for (int ch = 0; ch < 2; ++ch) {
            hpf1[ch].reset();
            hpf2[ch].reset();
            deMudEq[ch].reset();
            nasalEq[ch].reset();
            harshEq[ch].reset();
            presenceEq[ch].reset();
            airShelf[ch].reset();
            deEssEq[ch].reset();
            echoHpf[ch].reset();
            echoLpf[ch].reset();
            std::fill(delayBuf[ch].begin(), delayBuf[ch].end(), 0.0f);
        }

        plosiveDetectBp.reset();
        mudLowBp.reset();
        mudHighBp.reset();
        nasalDetectBp.reset();
        harshLowBp.reset();
        harshHighBp.reset();
        sibDetectBp.reset();
        airDetectBp.reset();

        delayWriteIdx = 0;

        gateEnv = 0.0f;
        gateGain = 1.0f;
        gateHoldCounter = 0;

        resetAIAdaptiveState();

        deEssGrSmooth = 0.0f;
        compEnvDb = -60.0f;
        compGrDb = 0.0f;
        duckEnv = 0.0f;
        limGain = 1.0f;
        controlCounter = 0;
        lastAutoMode = true;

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

        telemetry.aiPeakGrDb.store(0.0f, std::memory_order_relaxed);
        telemetry.aiHarshCutDb.store(0.0f, std::memory_order_relaxed);
        telemetry.aiHarshFreqHz.store(3400.0f, std::memory_order_relaxed);
        telemetry.aiMudCutDb.store(0.0f, std::memory_order_relaxed);
        telemetry.aiSibCutDb.store(0.0f, std::memory_order_relaxed);
        telemetry.aiNasalCutDb.store(0.0f, std::memory_order_relaxed);
        telemetry.aiAirBoostDb.store(0.0f, std::memory_order_relaxed);
        telemetry.aiHpfHz.store(85.0f, std::memory_order_relaxed);
        telemetry.aiCrestDb.store(8.0f, std::memory_order_relaxed);
        telemetry.aiState.store(static_cast<int>(AIAgentState::Scanning), std::memory_order_relaxed);
    }

    // Processes in-place. Supports numInCh in {1,2}, numOutCh in {1,2} (1->1, 2->2, 1->2).
    void process(float* const* channels, int numInCh, int numOutCh, int numSamples, const Parameters& p) {
        if (numSamples <= 0 || numOutCh <= 0 || numInCh <= 0)
            return;

        // Re-trigger AI scan if requested or if Auto Mode was just toggled ON
        if (reanalyzePending.exchange(false, std::memory_order_relaxed) || (p.autoMode && !lastAutoMode)) {
            resetAIAdaptiveState();
        }
        lastAutoMode = p.autoMode;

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
        float blockMaxPeakGr = 0.0f;
        float blockMaxDeEss = 0.0f;
        float blockMaxMudCut = 0.0f;
        float blockMaxHarshCut = 0.0f;
        float blockMaxNasalCut = 0.0f;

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
            // Stage 0: Pre-HPF Sub/Plosive Band Analysis (20-110 Hz)
            // ----------------------------------------------------------------
            float plosiveSample = plosiveDetectBp.process(inMono);
            plosiveRmsSq = plosiveRmsSq * bandRmsCoeff + (plosiveSample * plosiveSample) * (1.0f - bandRmsCoeff);

            // ----------------------------------------------------------------
            // Stage 1: Steep Adaptive High-Pass Filter (4th-order Butterworth)
            // Manual: 85 Hz | AI Auto Mode: adapts 65..135 Hz on plosives/rumble
            // ----------------------------------------------------------------
            float xL = hpf2[0].process(hpf1[0].process(inL));
            float xR = stereoOut ? hpf2[1].process(hpf1[1].process(inR)) : xL;
            float mono = stereoOut ? 0.5f * (xL + xR) : xL;
            float absMono = std::abs(mono);

            // ----------------------------------------------------------------
            // Stage 2: Deep 7-Band Perceptual Vocal AI Agent (AUTO MODE)
            // ----------------------------------------------------------------
            fullRmsSq = fullRmsSq * rmsCoeff + (mono * mono) * (1.0f - rmsCoeff);
            float fullRms = std::sqrt(std::max(fullRmsSq, 1.0e-12f));
            float fullRmsDb = gainToDb(fullRms);

            // Fast peak follower for crest-factor & sudden shout transient detection
            float pkCoeff = (absMono > peakFastEnv) ? peakDetAttackCoeff : peakDetReleaseCoeff;
            peakFastEnv = peakFastEnv * pkCoeff + absMono * (1.0f - pkCoeff);
            float peakFastDb = gainToDb(std::max(peakFastEnv, 1.0e-6f));
            float crestDb = clampf(peakFastDb - fullRmsDb, 0.0f, 24.0f);
            crestSmoothDb = crestSmoothDb * 0.9985f + crestDb * 0.0015f;

            // Band 8: Room Noise Floor tracking
            if (fullRmsDb < noiseFloorDbEst) {
                noiseFloorDbEst += (fullRmsDb - noiseFloorDbEst) * 0.0028f;
            } else if (fullRmsDb < noiseFloorDbEst + 8.0f) {
                noiseFloorDbEst += (fullRmsDb - noiseFloorDbEst) * 0.00018f;
            }
            noiseFloorDbEst = clampf(noiseFloorDbEst, -64.0f, -26.0f);

            // Band 2: Boxy Mud (180-420 Hz, split into 215 Hz & 345 Hz for adaptive center)
            float mLo = mudLowBp.process(mono);
            float mHi = mudHighBp.process(mono);
            mudLowRmsSq  = mudLowRmsSq  * bandRmsCoeff + (mLo * mLo) * (1.0f - bandRmsCoeff);
            mudHighRmsSq = mudHighRmsSq * bandRmsCoeff + (mHi * mHi) * (1.0f - bandRmsCoeff);
            float mudTotalRms = std::sqrt(std::max(mudLowRmsSq + mudHighRmsSq, 1.0e-12f));
            float mudRmsDb = gainToDb(mudTotalRms);

            // Band 3: Nasal Honk (900-1800 Hz)
            float nasalSample = nasalDetectBp.process(mono);
            nasalRmsSq = nasalRmsSq * bandRmsCoeff + (nasalSample * nasalSample) * (1.0f - bandRmsCoeff);
            float nasalRmsDb = gainToDb(std::sqrt(std::max(nasalRmsSq, 1.0e-12f)));

            // Band 4: Harshness / Glare (2.2-4.8 kHz dual-subband fast Soothe-style detector)
            float hLo = std::abs(harshLowBp.process(mono));
            float hHi = std::abs(harshHighBp.process(mono));
            harshLowEnv  = (hLo > harshLowEnv)  ? (harshLowEnv  * harshAttackCoeff + hLo * (1.0f - harshAttackCoeff))
                                                : (harshLowEnv  * harshReleaseCoeff + hLo * (1.0f - harshReleaseCoeff));
            harshHighEnv = (hHi > harshHighEnv) ? (harshHighEnv * harshAttackCoeff + hHi * (1.0f - harshAttackCoeff))
                                                : (harshHighEnv * harshReleaseCoeff + hHi * (1.0f - harshReleaseCoeff));
            float harshSumEnv = harshLowEnv + harshHighEnv + 1.0e-7f;
            float harshPeakEnv = std::max(harshLowEnv, harshHighEnv);

            // Band 5: Sibilance (5.5-9.5 kHz)
            float sibSample = std::abs(sibDetectBp.process(mono));
            sibEnv = (sibSample > sibEnv)
                         ? (sibEnv * sibAttackCoeff + sibSample * (1.0f - sibAttackCoeff))
                         : (sibEnv * sibReleaseCoeff + sibSample * (1.0f - sibReleaseCoeff));
            broadEnv = (absMono > broadEnv)
                           ? (broadEnv * sibAttackCoeff + absMono * (1.0f - sibAttackCoeff))
                           : (broadEnv * sibReleaseCoeff + absMono * (1.0f - sibReleaseCoeff));

            // Band 6: Air / Dullness (10-16 kHz)
            float airSample = airDetectBp.process(mono);
            airRmsSq = airRmsSq * bandRmsCoeff + (airSample * airSample) * (1.0f - bandRmsCoeff);
            float airRmsDb = gainToDb(std::sqrt(std::max(airRmsSq, 1.0e-12f)));

            bool vocalActive = (fullRmsDb > noiseFloorDbEst + 7.0f) && (fullRmsDb > -44.0f);
            if (p.autoMode && vocalActive) {
                aiVocalActiveSamples = std::min<uint64_t>(aiVocalActiveSamples + 1, static_cast<uint64_t>(sr * 4.0f));
            }
            float lockProgress = clampf(static_cast<float>(aiVocalActiveSamples) / (sr * 0.45f), 0.0f, 1.0f);
            float autoTargetLock = (p.autoMode && vocalActive) ? lockProgress : 0.0f;
            autoActiveSmooth = autoActiveSmooth * autoSmoothCoeff + autoTargetLock * (1.0f - autoSmoothCoeff);

            if (p.autoMode && vocalActive) {
                // 1) Adaptive Plosive/Rumble HPF (65..135 Hz)
                float plosiveDb = gainToDb(std::sqrt(std::max(plosiveRmsSq, 1.0e-12f)));
                float plosiveRatioDb = plosiveDb - fullRmsDb; // >-10 dB means heavy rumble/plosives
                float targetHpf = clampf(82.0f + (plosiveRatioDb + 14.0f) * 3.8f, 65.0f, 135.0f);
                aiHpfHzSmooth = aiHpfHzSmooth * hpfSmoothCoeff + targetHpf * (1.0f - hpfSmoothCoeff);

                // 2) Adaptive Boxy Mud Cut (0..4.5 dB) + Center Freq (230..325 Hz)
                float mudRatioDb = mudRmsDb - fullRmsDb;
                float targetAutoMud = clampf((mudRatioDb + 10.0f) * 0.55f, 0.0f, 4.5f);
                autoMudCutSmooth = autoMudCutSmooth * autoSmoothCoeff + targetAutoMud * (1.0f - autoSmoothCoeff);
                float mudHiShare = mudHighRmsSq / (mudLowRmsSq + mudHighRmsSq + 1.0e-12f);
                float targetMudFreq = 225.0f + mudHiShare * 105.0f;
                aiMudFreqSmooth = aiMudFreqSmooth * autoSmoothCoeff + targetMudFreq * (1.0f - autoSmoothCoeff);

                // 3) Adaptive Nasal Honk Notch (900-1800 Hz, up to -4.0 dB)
                float nasalRatioDb = nasalRmsDb - fullRmsDb;
                float targetNasalCut = clampf((nasalRatioDb + 7.0f) * 0.55f, 0.0f, 4.0f);
                aiNasalCutSmooth = aiNasalCutSmooth * autoSmoothCoeff + targetNasalCut * (1.0f - autoSmoothCoeff);

                // 4) Dynamic Harshness Suppressor (2.2-4.8 kHz, fast Soothe-style up to -6.0 dB)
                // Compare harsh energy to broadband energy AND absolute level so harsh spikes get tamed immediately
                float harshDb = gainToDb(harshPeakEnv);
                float harshRatioDb = harshDb - gainToDb(std::max(broadEnv, 1.0e-5f));
                float excessHarsh = (harshRatioDb + 10.5f) * 0.72f;
                float targetHarshCut = (harshDb > -30.0f) ? clampf(excessHarsh, 0.0f, 6.0f) : 0.0f;
                float hCutCoeff = (targetHarshCut > aiHarshCutSmooth) ? harshAttackCoeff : harshReleaseCoeff;
                aiHarshCutSmooth = aiHarshCutSmooth * hCutCoeff + targetHarshCut * (1.0f - hCutCoeff);

                // Track dominant harsh frequency between 2.65 kHz and 3.95 kHz (with slight extension 2.4-4.3 kHz)
                float harshWeight = harshHighEnv / harshSumEnv; // 0..1
                float targetHarshFreq = clampf(2500.0f + harshWeight * 1700.0f, 2350.0f, 4400.0f);
                aiHarshFreqSmooth = aiHarshFreqSmooth * 0.996f + targetHarshFreq * 0.004f;

                // 5) Adaptive Sibilance Sensitivity Bias (0..6.5 dB)
                float sibRatioDb = gainToDb(sibEnv) - gainToDb(broadEnv);
                float targetSibBias = clampf((sibRatioDb + 14.0f) * 0.55f, 0.0f, 6.5f);
                autoSibBiasSmooth = autoSibBiasSmooth * autoSmoothCoeff + targetSibBias * (1.0f - autoSmoothCoeff);

                // 6) Adaptive Air / Dullness Lift (only lifts dark/muffled mics; 0 dB on bright mics)
                float airRatioDb = airRmsDb - fullRmsDb; // dark mic < -24 dB, bright mic > -16 dB
                float targetAirBonus = clampf((-18.0f - airRatioDb) * 0.25f, 0.0f, 3.2f);
                aiAirBoostSmooth = aiAirBoostSmooth * autoSmoothCoeff + targetAirBonus * (1.0f - autoSmoothCoeff);

                // 7) Adaptive Compressor Threshold targets ~4.5 dB below active vocal RMS
                float targetCompThresh = clampf(fullRmsDb - 4.5f, -30.0f, -10.0f);
                autoCompThreshSmooth = autoCompThreshSmooth * autoSmoothCoeff + targetCompThresh * (1.0f - autoSmoothCoeff);
            } else if (!p.autoMode) {
                aiHpfHzSmooth     = aiHpfHzSmooth     * hpfSmoothCoeff + 85.0f * (1.0f - hpfSmoothCoeff);
                autoMudCutSmooth *= autoSmoothCoeff;
                aiNasalCutSmooth *= autoSmoothCoeff;
                aiHarshCutSmooth *= harshReleaseCoeff;
                autoSibBiasSmooth *= autoSmoothCoeff;
                aiAirBoostSmooth *= autoSmoothCoeff;
            } else {
                // Auto mode on, currently in vocal silence gap: relax dynamic harshness fast
                aiHarshCutSmooth *= harshReleaseCoeff;
            }

            // ----------------------------------------------------------------
            // Stage 3: Smart Vocal Noise Gate / Expander
            // ----------------------------------------------------------------
            float gateAmt = clampf(p.gate, 0.0f, 1.0f);
            float gCoeff = (absMono > gateEnv) ? gateAttackCoeff : gateReleaseCoeff;
            gateEnv = gateEnv * gCoeff + absMono * (1.0f - gCoeff);
            float gateEnvDb = gainToDb(gateEnv);

            float gateThreshDb = -58.0f + gateAmt * 40.0f; // -58 to -18 dB
            if (p.autoMode) {
                float autoThresh = clampf(noiseFloorDbEst + 7.0f, -56.0f, -24.0f);
                gateThreshDb = clampf(autoThresh + (gateAmt - 0.35f) * 18.0f, -60.0f, -20.0f);
            }

            float targetGateGain = 1.0f;
            if (gateAmt > 0.001f || p.autoMode) {
                if (gateEnvDb >= gateThreshDb) {
                    gateHoldCounter = gateHoldSamples;
                    targetGateGain = 1.0f;
                } else if (gateHoldCounter > 0) {
                    --gateHoldCounter;
                    targetGateGain = 1.0f;
                } else {
                    float belowDb = gateThreshDb - gateEnvDb;
                    float attenDb = std::min(belowDb * 3.4f, 42.0f);
                    targetGateGain = dbToGain(-attenDb);
                }
            }
            float ggCoeff = (targetGateGain > gateGain) ? gateAttackCoeff : gateReleaseCoeff;
            gateGain = gateGain * ggCoeff + targetGateGain * (1.0f - ggCoeff);

            xL *= gateGain;
            xR *= gateGain;

            // ----------------------------------------------------------------
            // Stage 4: Dynamic De-Mud + Nasal Notch + Harshness Suppressor + Presence/Air
            // ----------------------------------------------------------------
            float cleanAmt = clampf(p.clean, 0.0f, 1.0f);
            float totalMudCut = clampf(cleanAmt * 5.2f + (p.autoMode ? autoMudCutSmooth : 0.0f), 0.0f, 8.5f);
            // Reduce presence lift proportionally if AI detects harsh glare so harsh vocals stay silky
            float harshDamp = p.autoMode ? clampf(1.0f - aiHarshCutSmooth * 0.14f, 0.25f, 1.0f) : 1.0f;
            float presBoost = cleanAmt * 3.8f * harshDamp;
            float airBoost  = clampf(cleanAmt * 2.6f + (p.autoMode ? aiAirBoostSmooth : 0.0f), 0.0f, 5.0f);
            float nasalCut  = p.autoMode ? aiNasalCutSmooth : 0.0f;
            float harshCut  = p.autoMode ? aiHarshCutSmooth : 0.0f;

            blockMaxMudCut   = std::max(blockMaxMudCut, totalMudCut);
            blockMaxHarshCut = std::max(blockMaxHarshCut, harshCut);
            blockMaxNasalCut = std::max(blockMaxNasalCut, nasalCut);

            // Stage 5 detector: Dynamic De-Esser (5.5-9.5 kHz)
            float deEssAmt = clampf(p.deEss, 0.0f, 1.0f);
            float sibDb = gainToDb(sibEnv);
            float deEssThresh = -10.0f - deEssAmt * 24.0f - (p.autoMode ? autoSibBiasSmooth : 0.0f);
            float targetDeEssGr = 0.0f;
            if (deEssAmt > 0.005f || p.autoMode) {
                float excess = sibDb - deEssThresh;
                if (excess > 0.0f) {
                    targetDeEssGr = clampf(excess * (0.45f + deEssAmt * 0.55f), 0.0f, 10.0f);
                }
            }
            float deCoeff = (targetDeEssGr > deEssGrSmooth) ? sibAttackCoeff : sibReleaseCoeff;
            deEssGrSmooth = deEssGrSmooth * deCoeff + targetDeEssGr * (1.0f - deCoeff);
            blockMaxDeEss = std::max(blockMaxDeEss, deEssGrSmooth);

            // Control-rate biquad coefficient updates every 32 samples (~0.67 ms @ 48 kHz)
            if ((controlCounter++ & 31u) == 0u) {
                float curHpf = p.autoMode ? aiHpfHzSmooth : 85.0f;
                float curMudFreq = p.autoMode ? aiMudFreqSmooth : 280.0f;
                for (int ch = 0; ch < 2; ++ch) {
                    hpf1[ch].setHighPass(sr, curHpf, 0.54119610f);
                    hpf2[ch].setHighPass(sr, curHpf, 1.30656296f);
                    deMudEq[ch].setPeaking(sr, curMudFreq, 1.15f, -totalMudCut);
                    nasalEq[ch].setPeaking(sr, 1300.0f, 2.2f, -nasalCut);
                    harshEq[ch].setPeaking(sr, aiHarshFreqSmooth, 2.3f, -harshCut);
                    presenceEq[ch].setPeaking(sr, 3200.0f, 0.9f, presBoost);
                    airShelf[ch].setHighShelf(sr, 10500.0f, 0.707f, airBoost);
                    deEssEq[ch].setPeaking(sr, 7000.0f, 1.55f, -deEssGrSmooth);
                }
            }

            xL = deEssEq[0].process(airShelf[0].process(presenceEq[0].process(
                 harshEq[0].process(nasalEq[0].process(deMudEq[0].process(xL))))));
            if (stereoOut) {
                xR = deEssEq[1].process(airShelf[1].process(presenceEq[1].process(
                     harshEq[1].process(nasalEq[1].process(deMudEq[1].process(xR))))));
            } else {
                xR = xL;
            }

            // ----------------------------------------------------------------
            // Stage 5.5: AI Transient Peak Catcher (Fast Soft-Knee FET Limiter)
            // Runs right before main optical compressor to catch sudden shouts
            // and high crest-factor transients transparently without pumping.
            // ----------------------------------------------------------------
            float targetPeakGrDb = 0.0f;
            if (p.autoMode) {
                float postEqPeak = std::max(std::abs(xL), std::abs(xR));
                float postEqPeakDb = gainToDb(std::max(postEqPeak, 1.0e-6f));
                // Adaptive ceiling sits ~6.5 dB above active vocal RMS (tightens if crest > 10 dB)
                float crestTighten = clampf((crestSmoothDb - 9.5f) * 0.35f, 0.0f, 3.0f);
                float aiPeakThreshDb = clampf(autoCompThreshSmooth + 6.5f - crestTighten, -18.0f, -3.5f);
                const float pkKnee = 3.0f;
                const float pkRatio = 8.0f;
                float overPk = postEqPeakDb - aiPeakThreshDb;
                if (overPk > -pkKnee * 0.5f) {
                    if (overPk < pkKnee * 0.5f) {
                        float k = overPk + pkKnee * 0.5f;
                        targetPeakGrDb = (1.0f - 1.0f / pkRatio) * (k * k) / (2.0f * pkKnee);
                    } else {
                        targetPeakGrDb = overPk * (1.0f - 1.0f / pkRatio);
                    }
                }
                targetPeakGrDb = clampf(targetPeakGrDb, 0.0f, 12.0f);
            }
            float pGrCoeff = (targetPeakGrDb > aiPeakGrSmooth) ? peakGrAttackCoeff : peakGrReleaseCoeff;
            aiPeakGrSmooth = aiPeakGrSmooth * pGrCoeff + targetPeakGrDb * (1.0f - pGrCoeff);
            blockMaxPeakGr = std::max(blockMaxPeakGr, aiPeakGrSmooth);

            if (aiPeakGrSmooth > 0.01f) {
                float pkGain = dbToGain(-aiPeakGrSmooth);
                xL *= pkGain;
                xR *= pkGain;
            }

            // ----------------------------------------------------------------
            // Stage 6: Smooth Optical Vocal Compressor + Auto-Makeup
            // ----------------------------------------------------------------
            float compAmt = clampf(p.comp, 0.0f, 1.0f);
            float compDet = std::max(std::abs(xL), std::abs(xR));
            float compDetDb = gainToDb(compDet);
            float cCoeff = (compDetDb > compEnvDb) ? compAttackCoeff : compReleaseCoeff;
            compEnvDb = compEnvDb * cCoeff + compDetDb * (1.0f - cCoeff);

            float compThresh = -6.0f - compAmt * 22.0f; // -6 to -28 dB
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

            int readIdxL = delayWriteIdx - delaySamplesL;
            if (readIdxL < 0) readIdxL += maxDelaySamples;
            int readIdxR = delayWriteIdx - delaySamplesR;
            if (readIdxR < 0) readIdxR += maxDelaySamples;

            float tapL = delayBuf[0][static_cast<size_t>(readIdxL)];
            float tapR = delayBuf[1][static_cast<size_t>(readIdxR)];

            // Band-limited dark studio tape/BBD echo tone (300 Hz - 3.6 kHz)
            float filtL = echoLpf[0].process(echoHpf[0].process(tapL));
            float filtR = echoLpf[1].process(echoHpf[1].process(tapR));

            float feedback = 0.18f + echoAmt * 0.42f; // 0.18 to 0.60
            float sendMono = stereoOut ? 0.5f * (xL + xR) : xL;

            // Cross-coupled ping-pong feedback
            float writeL = flushDenormal(sendMono * echoAmt + filtR * feedback);
            float writeR = flushDenormal(sendMono * echoAmt * 0.85f + filtL * feedback);
            delayBuf[0][static_cast<size_t>(delayWriteIdx)] = clampf(writeL, -2.0f, 2.0f);
            delayBuf[1][static_cast<size_t>(delayWriteIdx)] = clampf(writeR, -2.0f, 2.0f);
            if (++delayWriteIdx >= maxDelaySamples) delayWriteIdx = 0;

            // Smart vocal ducking: pulls echo down while singer is phrasing, blooms in gaps
            float duckGain = 1.0f / (1.0f + duckEnv * 3.8f);
            float wetMix = echoAmt * 0.58f * duckGain;
            float wetL = filtL * wetMix;
            float wetR = filtR * wetMix;

            if (!stereoOut) {
                wetL = 0.5f * (wetL + wetR);
                wetR = wetL;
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

        // Determine AI Agent state for UI telemetry
        AIAgentState state = AIAgentState::Manual;
        if (p.autoMode && !p.bypass) {
            if (autoActiveSmooth > 0.65f)      state = AIAgentState::Locked;
            else if (aiVocalActiveSamples > 0) state = AIAgentState::Active;
            else                               state = AIAgentState::Scanning;
        }

        // Publish lock-free telemetry once per block
        telemetry.inputPeakDb.store(clampf(gainToDb(smInPeak), -60.0f, 6.0f), std::memory_order_relaxed);
        telemetry.inputRmsDb.store(clampf(gainToDb(std::sqrt(std::max(smInRmsSq, 1.0e-12f))), -60.0f, 6.0f), std::memory_order_relaxed);
        telemetry.outputPeakDb.store(clampf(gainToDb(smOutPeak), -60.0f, 6.0f), std::memory_order_relaxed);
        telemetry.outputRmsDb.store(clampf(gainToDb(std::sqrt(std::max(smOutRmsSq, 1.0e-12f))), -60.0f, 6.0f), std::memory_order_relaxed);
        telemetry.gainReductionDb.store(p.bypass ? 0.0f : blockMaxGr, std::memory_order_relaxed);
        telemetry.deEssGrDb.store(p.bypass ? 0.0f : blockMaxDeEss, std::memory_order_relaxed);
        telemetry.deMudCutDb.store(p.bypass ? 0.0f : blockMaxMudCut, std::memory_order_relaxed);
        telemetry.gateOpen.store(p.bypass ? 1.0f : gateGain, std::memory_order_relaxed);
        telemetry.echoLevelDb.store(p.bypass ? -60.0f : clampf(gainToDb(smEchoEnv), -60.0f, 0.0f), std::memory_order_relaxed);
        telemetry.noiseFloorDb.store(noiseFloorDbEst, std::memory_order_relaxed);
        telemetry.autoLocked.store(p.bypass ? 0.0f : autoActiveSmooth, std::memory_order_relaxed);

        // Publish Intelligent Vocal AI Agent telemetry
        telemetry.aiPeakGrDb.store(p.bypass ? 0.0f : blockMaxPeakGr, std::memory_order_relaxed);
        telemetry.aiHarshCutDb.store(p.bypass ? 0.0f : blockMaxHarshCut, std::memory_order_relaxed);
        telemetry.aiHarshFreqHz.store(aiHarshFreqSmooth, std::memory_order_relaxed);
        telemetry.aiMudCutDb.store(p.bypass ? 0.0f : (p.autoMode ? autoMudCutSmooth : 0.0f), std::memory_order_relaxed);
        telemetry.aiSibCutDb.store(p.bypass ? 0.0f : blockMaxDeEss, std::memory_order_relaxed);
        telemetry.aiNasalCutDb.store(p.bypass ? 0.0f : blockMaxNasalCut, std::memory_order_relaxed);
        telemetry.aiAirBoostDb.store(p.bypass ? 0.0f : (p.autoMode ? aiAirBoostSmooth : 0.0f), std::memory_order_relaxed);
        telemetry.aiHpfHz.store(p.autoMode ? aiHpfHzSmooth : 85.0f, std::memory_order_relaxed);
        telemetry.aiCrestDb.store(crestSmoothDb, std::memory_order_relaxed);
        telemetry.aiState.store(static_cast<int>(state), std::memory_order_relaxed);
    }

    Telemetry telemetry;

private:
    void resetAIAdaptiveState() noexcept {
        fullRmsSq = 1.0e-10f;
        plosiveRmsSq = 1.0e-10f;
        mudLowRmsSq = 1.0e-10f;
        mudHighRmsSq = 1.0e-10f;
        nasalRmsSq = 1.0e-10f;
        airRmsSq = 1.0e-10f;
        harshLowEnv = 0.0f;
        harshHighEnv = 0.0f;
        sibEnv = 0.0f;
        broadEnv = 0.0f;
        peakFastEnv = 0.0f;
        crestSmoothDb = 8.0f;

        noiseFloorDbEst = -55.0f;
        aiHpfHzSmooth = 85.0f;
        aiMudFreqSmooth = 275.0f;
        autoMudCutSmooth = 0.0f;
        aiNasalCutSmooth = 0.0f;
        aiHarshCutSmooth = 0.0f;
        aiHarshFreqSmooth = 3400.0f;
        autoSibBiasSmooth = 0.0f;
        aiAirBoostSmooth = 0.0f;
        autoCompThreshSmooth = -18.0f;
        aiPeakGrSmooth = 0.0f;
        autoActiveSmooth = 0.0f;
        aiVocalActiveSamples = 0;
    }

    float calcCoeff(float timeSec) const noexcept {
        return std::exp(-1.0f / std::max(1.0f, sr * timeSec));
    }

    static int clampInt(int v, int lo, int hi) noexcept {
        return std::max(lo, std::min(hi, v));
    }

    float sr = 48000.0f;

    // Main signal path biquads
    Biquad hpf1[2], hpf2[2];
    Biquad deMudEq[2], nasalEq[2], harshEq[2], presenceEq[2], airShelf[2], deEssEq[2];
    Biquad echoHpf[2], echoLpf[2];

    // 7-Band Perceptual AI Analyzer sidechain filters
    Biquad plosiveDetectBp;
    Biquad mudLowBp, mudHighBp;
    Biquad nasalDetectBp;
    Biquad harshLowBp, harshHighBp;
    Biquad sibDetectBp;
    Biquad airDetectBp;

    std::vector<float> delayBuf[2];
    int maxDelaySamples = 96000;
    int delayWriteIdx = 0;

    float gateAttackCoeff = 0.99f, gateReleaseCoeff = 0.999f;
    int gateHoldSamples = 2400;
    float gateEnv = 0.0f, gateGain = 1.0f;
    int gateHoldCounter = 0;

    float rmsCoeff = 0.999f;
    float bandRmsCoeff = 0.999f;
    float sibAttackCoeff = 0.98f, sibReleaseCoeff = 0.999f;
    float harshAttackCoeff = 0.99f, harshReleaseCoeff = 0.999f;
    float peakDetAttackCoeff = 0.92f, peakDetReleaseCoeff = 0.999f;
    float peakGrAttackCoeff = 0.93f, peakGrReleaseCoeff = 0.999f;
    float compAttackCoeff = 0.99f, compReleaseCoeff = 0.999f;
    float duckAttackCoeff = 0.99f, duckReleaseCoeff = 0.999f;
    float limAttackCoeff = 0.9f, limReleaseCoeff = 0.999f;
    float autoSmoothCoeff = 0.9999f;
    float hpfSmoothCoeff = 0.9998f;
    float meterReleaseCoeff = 0.999f;

    float fullRmsSq = 1.0e-10f;
    float plosiveRmsSq = 1.0e-10f;
    float mudLowRmsSq = 1.0e-10f, mudHighRmsSq = 1.0e-10f;
    float nasalRmsSq = 1.0e-10f;
    float airRmsSq = 1.0e-10f;
    float harshLowEnv = 0.0f, harshHighEnv = 0.0f;
    float sibEnv = 0.0f, broadEnv = 0.0f;
    float peakFastEnv = 0.0f, crestSmoothDb = 8.0f;

    float noiseFloorDbEst = -55.0f;
    float aiHpfHzSmooth = 85.0f;
    float aiMudFreqSmooth = 275.0f;
    float autoMudCutSmooth = 0.0f;
    float aiNasalCutSmooth = 0.0f;
    float aiHarshCutSmooth = 0.0f;
    float aiHarshFreqSmooth = 3400.0f;
    float autoSibBiasSmooth = 0.0f;
    float aiAirBoostSmooth = 0.0f;
    float autoCompThreshSmooth = -18.0f;
    float aiPeakGrSmooth = 0.0f;
    float autoActiveSmooth = 0.0f;
    uint64_t aiVocalActiveSamples = 0;

    std::atomic<bool> reanalyzePending{false};
    bool lastAutoMode = true;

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
