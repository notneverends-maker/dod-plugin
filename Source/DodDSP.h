#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>

namespace dod
{

//==============================================================================
// Enkel biquad (RBJ-cookbook), double-precision för stabilitet vid låga
// frekvenser på översamplad samplerate. Allokerar aldrig i ljudtråden.
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    std::array<double, 2> z1 {}, z2 {};

    void reset() { z1.fill (0.0); z2.fill (0.0); }

    inline float process (float xIn, int ch) noexcept
    {
        const double x = xIn;
        const double y = b0 * x + z1[(size_t) ch];
        z1[(size_t) ch] = b1 * x - a1 * y + z2[(size_t) ch];
        z2[(size_t) ch] = b2 * x - a2 * y;
        return (float) y;
    }

    void setNormalised (double B0, double B1, double B2, double A0, double A1, double A2)
    {
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }

    static double clampFreq (double f, double fs) { return juce::jlimit (5.0, fs * 0.45, f); }

    void lowPass (double fs, double f, double q)
    {
        const double w = juce::MathConstants<double>::twoPi * clampFreq (f, fs) / fs;
        const double c = std::cos (w), a = std::sin (w) / (2.0 * q);
        setNormalised ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + a, -2 * c, 1 - a);
    }

    void highPass (double fs, double f, double q)
    {
        const double w = juce::MathConstants<double>::twoPi * clampFreq (f, fs) / fs;
        const double c = std::cos (w), a = std::sin (w) / (2.0 * q);
        setNormalised ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + a, -2 * c, 1 - a);
    }

    void peak (double fs, double f, double q, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = juce::MathConstants<double>::twoPi * clampFreq (f, fs) / fs;
        const double c = std::cos (w), a = std::sin (w) / (2.0 * q);
        setNormalised (1 + a * A, -2 * c, 1 - a * A, 1 + a / A, -2 * c, 1 - a / A);
    }

    void lowShelf (double fs, double f, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = juce::MathConstants<double>::twoPi * clampFreq (f, fs) / fs;
        const double c = std::cos (w), s = std::sin (w);
        const double a = s / 2.0 * std::sqrt (2.0);
        const double k = 2 * std::sqrt (A) * a;
        setNormalised (A * ((A + 1) - (A - 1) * c + k), 2 * A * ((A - 1) - (A + 1) * c),
                       A * ((A + 1) - (A - 1) * c - k), (A + 1) + (A - 1) * c + k,
                       -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - k);
    }

    void highShelf (double fs, double f, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = juce::MathConstants<double>::twoPi * clampFreq (f, fs) / fs;
        const double c = std::cos (w), s = std::sin (w);
        const double a = s / 2.0 * std::sqrt (2.0);
        const double k = 2 * std::sqrt (A) * a;
        setNormalised (A * ((A + 1) + (A - 1) * c + k), -2 * A * ((A - 1) + (A + 1) * c),
                       A * ((A + 1) + (A - 1) * c - k), (A + 1) - (A - 1) * c + k,
                       2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - k);
    }
};

//==============================================================================
// FÖRSTÄRKARMODELLER
enum class Clip { Tanh, Tube, Hard, Diode, Fuzz };

struct AmpModel
{
    const char* name;
    float g1, g2, g3;          // dB-offset per steg
    float bias;                // asymmetri i steg 1 (jämna övertoner)
    Clip c1, c2, c3;
    float s1HP, s1LP, s2HP, s2LP, s3LP, preLP;
    float boostHz;
    float makeupDb;
};

inline const std::array<AmpModel, 7>& ampModels()
{
    static const std::array<AmpModel, 7> m {{
        //  namn                         g1    g2    g3   bias  c1          c2          c3          s1HP  s1LP    s2HP  s2LP    s3LP    preLP   boost  makeup
        { "Svart rör (hi-gain)",          0,    0,    0,  0.25f, Clip::Tube,  Clip::Tanh,  Clip::Diode, 35,  11000,  140,  8000,  12000,  8000,   850,   0 },
        { "Brittiskt rör",               -4,   -5,   -2,  0.18f, Clip::Tube,  Clip::Tube,  Clip::Tanh,  30,   9000,   90,  6500,   9000,  7000,  1000,   0 },
        { "Transistor",                   2,    0,    3,  0.0f,  Clip::Hard,  Clip::Hard,  Clip::Diode, 60,  14000,  160, 11000,  15000, 10000,   900,   0 },
        { "Fuzzpedal",                    8,   -4,   -2,  0.35f, Clip::Fuzz,  Clip::Tanh,  Clip::Hard,  25,   6000,   60,  4800,   7000,  5000,   700,   0 },
        { "\xc3\x96vningsf\xc3\xb6rst\xc3\xa4rkare",
                                         -2,   -3,    0,  0.10f, Clip::Diode, Clip::Hard,  Clip::Tanh, 150,   8000,  260,  4500,   7000,  6000,  1200,   0 },
        { "Distpedal i mixern",           0,    2,    2,  0.05f, Clip::Hard,  Clip::Diode, Clip::Hard,  50,  16000,  120, 15000,  18000, 12000,   950,   0 },
        // Ren: så lite gain att stegen nästan aldrig klipper – bara lite rörvärme i topparna
        { "Ren (clean)",                -22,  -16,  -14,  0.05f, Clip::Tube,  Clip::Tanh,  Clip::Tanh,  30,  16000,   60, 14000,  18000, 14000,   800,  36 },
    }};
    return m;
}

//==============================================================================
// KABINETT: inbyggda impulssvar genereras från en akustisk modell
struct CabSpec
{
    const char* name;
    double hp, hpQ, resHz, resDb, boxHz, boxDb, midHz, midDb, presHz, presDb, presQ, lpHz, lpQ, lp2Hz;
    double reflMs, reflGain, roomDb;
};

inline const std::array<CabSpec, 8>& cabSpecs()
{
    static const std::array<CabSpec, 8> c {{
        //  namn                      hp   hpQ  res   resDb box  boxDb mid   midDb pres  presDb presQ lp    lpQ  lp2    refl  reflG  room
        { "4x12 Stängd V",            80, 0.9, 110,  4,   400, -4,   1500,  2,   3000,  5,   1.5, 5500, 1.0, 7000,  0.25, -0.35, -42 },
        { "4x12 St\xc3\xa4ngd M\xc3\xb6rk",
                                      70, 0.8, 100,  3,   500, -2,   2000, -2,   2500,  2,   1.0, 4200, 0.8, 6000,  0.30, -0.30, -44 },
        { "2x12 \xc3\x96ppen",       100, 0.7, 130,  1,   350, -2,   1200,  3,   3500,  3,   1.2, 6000, 0.9, 8000,  0.60,  0.30, -36 },
        { "1x12 Kombo",              110, 0.7, 140,  2,   600,  1,   1800,  3,   3800,  2,   1.2, 5200, 1.1, 7000,  0.45,  0.25, -38 },
        { "1x8 \xc3\x96vningsf\xc3\xb6rst\xc3\xa4rkare",
                                     220, 0.8, 300,  5,   800,  3,   1600,  4,   3000, -2,   1.0, 3800, 1.4, 5000,  0.15,  0.40, -34 },
        { "Kassettdemo",             120, 0.7, 200,  2,   600,  2,   1000,  3,   3000,  0,   1.0, 3200, 0.7, 3600,  0.80,  0.20, -26 },
        { "Bas 8x10",                 40, 0.8,  70,  3,   300, -3,    900,  2,   2000,  3,   1.0, 4000, 0.8, 6000,  0.30, -0.25, -42 },
        { "Bas 1x15",                 35, 0.8,  60,  4,   250, -2,    700,  2,   1800, -2,   1.0, 2800, 0.9, 4000,  0.40,  0.20, -40 },
    }};
    return c;
}

/** Bygger ett mono-impulssvar (48 kHz) för ett inbyggt kabinett. */
inline juce::AudioBuffer<float> makeCabIR (const CabSpec& s, double sr = 48000.0)
{
    const int len = 4096;
    juce::AudioBuffer<float> ir (1, len);
    ir.clear();
    auto* d = ir.getWritePointer (0);

    // Direkt ljud + tidig reflex (mikrofonavstånd / öppen baksida) + kort rumssvans
    d[0] = 1.0f;
    const int refl = juce::jlimit (1, len - 1, (int) (s.reflMs * 0.001 * sr));
    d[refl] += (float) s.reflGain;
    juce::Random rnd (4242);
    const float roomGain = juce::Decibels::decibelsToGain ((float) s.roomDb);
    for (int i = (int) (0.001 * sr); i < len; ++i)
    {
        const float t = (float) i / (float) sr;
        d[i] += roomGain * (rnd.nextFloat() * 2.0f - 1.0f) * std::exp (-t / 0.018f);
    }

    Biquad f[8];
    f[0].highPass (sr, s.hp, s.hpQ);
    f[1].highPass (sr, s.hp, 0.6);
    f[2].peak (sr, s.resHz, 1.2, s.resDb);
    f[3].peak (sr, s.boxHz, 1.3, s.boxDb);
    f[4].peak (sr, s.midHz, 1.0, s.midDb);
    f[5].peak (sr, s.presHz, s.presQ, s.presDb);
    f[6].lowPass (sr, s.lpHz, s.lpQ);
    f[7].lowPass (sr, s.lp2Hz, 0.7071);
    for (int i = 0; i < len; ++i)
    {
        float x = d[i];
        for (auto& bq : f) x = bq.process (x, 0);
        d[i] = x;
    }
    // Mjuk utfasning så att svansen inte klipps av
    for (int i = len - 512; i < len; ++i)
        d[i] *= 0.5f * (1.0f + std::cos (juce::MathConstants<float>::pi * (float) (i - (len - 512)) / 512.0f));
    return ir;
}

enum CabinetChoice { cabOff = 0, cabFilter = 1, cabFirstIR = 2, cabUser = 2 + 8 };

//==============================================================================
struct Params
{
    int   amp          = 0;
    float inputDb      = 0.0f;
    float gateDb       = -60.0f;   // <= -90 betyder av
    float gateReleaseMs = 60.0f;
    bool  bassMode     = false;
    float tightHz      = 120.0f;
    float boostDb      = 6.0f;
    float drive        = 8.5f;     // 0..10
    float raw          = 6.0f;     // 0..10: hur rått/fräsigt
    float crossoverHz  = 180.0f;
    float lowLevelDb   = 0.0f;
    float bassDb       = 0.0f;
    float midDb        = -6.0f;
    float midHz        = 700.0f;
    float trebleDb     = 5.0f;
    float presenceDb   = 6.0f;
    int   cabinet      = cabFirstIR;
    float outputDb     = -10.0f;
    float mix          = 1.0f;     // 0..1
    float delayMs      = 380.0f;
    float delayFeedback = 0.3f;    // 0..0.95
    float delayMix     = 0.0f;     // 0..1
    float reverbSize   = 0.6f;     // 0..1
    float reverbDark   = 0.6f;     // 0..1
    float reverbMix    = 0.1f;     // 0..1
};

//==============================================================================
class Engine
{
public:
    static constexpr int maxChannels = 2;
    static constexpr size_t osFactorLog2 = 2; // 4x översampling

    Engine()
        : oversampler (maxChannels, osFactorLog2,
                       juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true),
          dryWet (1024)
    {}

    void prepare (double sampleRate, int maxBlock, int numChannels)
    {
        fs = sampleRate;
        fsOS = sampleRate * (double) (1 << osFactorLog2);
        maxBlockSize = juce::jmax (1, maxBlock);
        channels = juce::jlimit (1, maxChannels, numChannels);

        oversampler.reset();
        oversampler.initProcessing ((size_t) maxBlockSize);
        latency = oversampler.getLatencyInSamples();

        lowBand.setSize (maxChannels, maxBlockSize, false, true, false);
        revBuf.setSize (maxChannels, maxBlockSize, false, true, false);

        juce::dsp::ProcessSpec spec { fs, (juce::uint32) maxBlockSize, (juce::uint32) maxChannels };
        lowDelay.setMaximumDelayInSamples (1024);
        lowDelay.prepare (spec);
        lowDelay.setDelay (latency);

        dryWet.prepare (spec);
        dryWet.setMixingRule (juce::dsp::DryWetMixingRule::linear);
        dryWet.setWetLatency (latency);

        convolution.prepare (spec);
        reverb.prepare (spec);

        delayLen = (int) (fs * 2.1) + 4;
        delayBuf.setSize (maxChannels, delayLen, false, true, false);
        delaySamples.reset (fs, 0.35);
        wowPhase = 0.0;

        inGain.reset (fs, 0.02);
        outGain.reset (fs, 0.02);
        for (auto& g : stageGain) g.reset (fsOS, 0.03);

        reset();
        lastParams = {};
        firstUpdate = true;
    }

    void reset()
    {
        for (auto* f : allFilters()) f->reset();
        oversampler.reset();
        lowDelay.reset();
        dryWet.reset();
        convolution.reset();
        reverb.reset();
        delayBuf.clear();
        delayWrite = 0;
        gateEnv = 0.0f; gateGain = 1.0f; gateOpen = true;
    }

    float getLatencySamples() const { return latency; }

    /** Laddar ett impulssvar i kabinett-faltningen. Anropas från meddelandetråden;
        JUCE laddar och crossfadear det i bakgrunden. */
    void loadImpulse (juce::AudioBuffer<float>&& ir, double irSampleRate)
    {
        convolution.loadImpulseResponse (std::move (ir), irSampleRate,
                                         juce::dsp::Convolution::Stereo::no,
                                         juce::dsp::Convolution::Trim::no,
                                         juce::dsp::Convolution::Normalise::yes);
    }

    void loadImpulse (const juce::File& file)
    {
        convolution.loadImpulseResponse (file, juce::dsp::Convolution::Stereo::yes,
                                         juce::dsp::Convolution::Trim::yes, (size_t) (48000 * 2),
                                         juce::dsp::Convolution::Normalise::yes);
    }

    /** Processar buffern in-place. Klarar block större än maxBlock genom att dela upp dem. */
    void process (juce::AudioBuffer<float>& buffer, int numChannelsToProcess, const Params& p)
    {
        numChannelsToProcess = juce::jlimit (1, channels, numChannelsToProcess);
        updateParameters (p);

        const int total = buffer.getNumSamples();
        for (int start = 0; start < total; start += maxBlockSize)
        {
            const int n = juce::jmin (maxBlockSize, total - start);
            juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(),
                                                (size_t) numChannelsToProcess,
                                                (size_t) start, (size_t) n);
            processChunk (block, p);
        }
    }

private:
    //==========================================================================
    std::array<Biquad*, 27> allFilters()
    {
        return {{ &tightHP1, &tightHP2, &boostPeak, &preLP,
                  &xoLP1, &xoLP2, &xoHP1, &xoHP2,
                  &s1HP, &s1LP, &s2HP, &s2LP, &s3LP,
                  &bassShelf, &midPeak, &trebleShelf, &presencePeak,
                  &cabHP, &cabLowRes, &cabBox, &cabUpper, &cabLP1, &cabLP2,
                  &dlyHP, &dlyLP, &revHP, &revLP }};
    }

    static float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }

    static inline float clip (Clip type, float x, float bias) noexcept
    {
        switch (type)
        {
            case Clip::Tube:  return std::tanh (x + bias) - std::tanh (bias);
            case Clip::Hard:  { const float y = juce::jlimit (-1.2f, 1.2f, x); return y - y * y * y * 0.18f; } // hård med litet knä
            case Clip::Diode: return x / std::sqrt (1.0f + x * x);
            case Clip::Fuzz:
            {
                // Asymmetrisk transistorfuzz: positiv halva mättar mjukt, negativ hårt och tidigt
                const float y = x + bias;
                const float o = y > 0.0f ? 1.0f - std::exp (-y) : -0.7f * (1.0f - std::exp (1.8f * y));
                return o - (1.0f - std::exp (-bias));
            }
            case Clip::Tanh:
            default:          return std::tanh (x);
        }
    }

    void updateParameters (const Params& p)
    {
        const bool bass = p.bassMode;
        const auto& m = ampModels()[(size_t) juce::jlimit (0, (int) ampModels().size() - 1, p.amp)];
        model = &m;

        const double r = juce::jlimit (0.0f, 10.0f, p.raw) / 10.0; // 0..1
        auto lerp = [r] (double a, double b) { return a + (b - a) * r; };
        const double lpScale = lerp (0.85, 1.6);   // Rå öppnar upp topparna
        const double hpScale = lerp (0.9, 1.5);    // ...och tunnar ur mellanstegen

        // --- före förstärkaren ---
        tightHP1.highPass (fs, p.tightHz, 0.7071);
        tightHP2.highPass (fs, p.tightHz, 0.7071);
        boostPeak.peak (fs, bass ? m.boostHz * 1.25 : m.boostHz, 0.9, p.boostDb);
        preLP.lowPass (fs, m.preLP * lpScale, 0.7071);

        xoLP1.lowPass (fs, p.crossoverHz, 0.7071);
        xoLP2.lowPass (fs, p.crossoverHz, 0.7071);
        xoHP1.highPass (fs, p.crossoverHz, 0.7071);
        xoHP2.highPass (fs, p.crossoverHz, 0.7071);

        // --- förstärkarstegen (översamplat) ---
        s1HP.highPass (fsOS, m.s1HP, 0.7071);
        s1LP.lowPass  (fsOS, m.s1LP * lpScale, 0.7071);
        s2HP.highPass (fsOS, bass ? juce::jmin (70.0, (double) m.s2HP) : m.s2HP * hpScale, 0.7071);
        s2LP.lowPass  (fsOS, m.s2LP * lpScale, 0.7071);
        s3LP.lowPass  (fsOS, m.s3LP * lpScale, 0.7071);

        const float d = juce::jlimit (0.0f, 10.0f, p.drive) / 10.0f;
        const float shaped = std::pow (d, 0.8f);
        stageGain[0].setTargetValue (dbToGain (m.g1 + 4.0f + 20.0f * shaped));
        stageGain[1].setTargetValue (dbToGain (m.g2 + 2.0f + 20.0f * shaped));
        stageGain[2].setTargetValue (dbToGain (m.g3 + 0.0f + 12.0f * shaped));

        // --- tonstack ---
        bassShelf.lowShelf (fs, bass ? 90.0 : 120.0, p.bassDb);
        midPeak.peak (fs, p.midHz, 0.75, p.midDb);
        trebleShelf.highShelf (fs, bass ? 2000.0 : 2800.0, p.trebleDb);
        presencePeak.peak (fs, bass ? 3500.0 : 4500.0, 0.6, p.presenceDb);

        // --- filter-kabinett (enkel modell, följer Rå) ---
        cabHP.highPass   (fs, bass ? 38.0 : 75.0, 0.8);
        cabLowRes.peak   (fs, bass ? 80.0 : 115.0, 1.2, bass ? 3.0 : lerp (3.0, -2.0));
        cabBox.peak      (fs, bass ? 350.0 : 420.0, 1.3, -3.0);
        cabUpper.peak    (fs, bass ? 1800.0 : lerp (2400.0, 3200.0), 1.4, lerp (2.5, 6.5));
        const double cabTop = bass ? lerp (4200.0, 6500.0) : lerp (5600.0, 10500.0);
        cabLP1.lowPass   (fs, cabTop, 0.7071);
        cabLP2.lowPass   (fs, cabTop, lerp (0.85, 1.3));

        // --- delay: mörk, mättad bandeko ---
        delaySamples.setTargetValue ((float) (juce::jlimit (20.0f, 2000.0f, p.delayMs) * 0.001 * fs));
        dlyHP.highPass (fs, 180.0, 0.7071);
        dlyLP.lowPass  (fs, 2800.0, 0.7071);
        delayFb = juce::jlimit (0.0f, 0.95f, p.delayFeedback);
        delayMix = juce::jlimit (0.0f, 1.0f, p.delayMix);

        // --- reverb: kall och mörk ---
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize = juce::jlimit (0.0f, 1.0f, p.reverbSize) * 0.97f;
        rp.damping  = 0.2f + 0.75f * juce::jlimit (0.0f, 1.0f, p.reverbDark);
        rp.wetLevel = 1.0f;
        rp.dryLevel = 0.0f;
        rp.width    = 1.0f;
        if (std::abs (rp.roomSize - lastRevSize) > 1.0e-4f || std::abs (rp.damping - lastRevDamp) > 1.0e-4f)
        {
            reverb.setParameters (rp);
            lastRevSize = rp.roomSize; lastRevDamp = rp.damping;
        }
        revHP.highPass (fs, 200.0, 0.7071);
        revLP.lowPass  (fs, 9000.0 - 6500.0 * juce::jlimit (0.0f, 1.0f, p.reverbDark), 0.7071);
        revMix = juce::jlimit (0.0f, 1.0f, p.reverbMix);

        // --- nivåer ---
        inGain.setTargetValue (dbToGain (p.inputDb));
        outGain.setTargetValue (dbToGain (p.outputDb + m.makeupDb));
        lowGain = dbToGain (p.lowLevelDb);
        dryWet.setWetMixProportion (juce::jlimit (0.0f, 1.0f, p.mix));

        gateThresh = p.gateDb <= -90.0f ? 0.0f : dbToGain (p.gateDb);
        gateAttackCoef  = (float) std::exp (-1.0 / (0.0005 * fs));
        gateReleaseCoef = (float) std::exp (-1.0 / (juce::jmax (1.0f, p.gateReleaseMs) * 0.001 * fs));
        envDecayCoef    = (float) std::exp (-1.0 / (0.012 * fs));

        if (firstUpdate)
        {
            for (auto& g : stageGain) g.setCurrentAndTargetValue (g.getTargetValue());
            inGain.setCurrentAndTargetValue (inGain.getTargetValue());
            outGain.setCurrentAndTargetValue (outGain.getTargetValue());
            delaySamples.setCurrentAndTargetValue (delaySamples.getTargetValue());
            firstUpdate = false;
        }

        if (bass != lastParams.bassMode || p.amp != lastParams.amp) // rensa state: inga smällar
        {
            for (int i = 0; i < 23; ++i) allFilters()[(size_t) i]->reset();
            lowDelay.reset();
        }
        lastParams = p;
    }

    //==========================================================================
    void processChunk (juce::dsp::AudioBlock<float>& block, const Params& p)
    {
        const int nCh = (int) block.getNumChannels();
        const int n = (int) block.getNumSamples();
        const bool bass = p.bassMode;
        const auto& m = *model;

        dryWet.pushDrySamples (block);

        // 1) Ingångsgain + noise gate
        for (int i = 0; i < n; ++i)
        {
            const float g = inGain.getNextValue();
            float peakIn = 0.0f;
            for (int ch = 0; ch < nCh; ++ch)
            {
                auto* d = block.getChannelPointer ((size_t) ch);
                d[i] *= g;
                peakIn = juce::jmax (peakIn, std::abs (d[i]));
            }

            float gg = 1.0f;
            if (gateThresh > 0.0f)
            {
                gateEnv = juce::jmax (peakIn, gateEnv * envDecayCoef);
                if (gateOpen && gateEnv < gateThresh * 0.5f) gateOpen = false;
                else if (! gateOpen && gateEnv > gateThresh) gateOpen = true;

                const float target = gateOpen ? 1.0f : 0.0f;
                const float coef = gateOpen ? gateAttackCoef : gateReleaseCoef;
                gateGain = target + coef * (gateGain - target);
                gg = gateGain;
            }

            for (int ch = 0; ch < nCh; ++ch)
                block.getChannelPointer ((size_t) ch)[i] *= gg;
        }

        // 2) Bas-läge: ren botten + distad topp
        if (bass)
        {
            for (int ch = 0; ch < nCh; ++ch)
            {
                auto* d = block.getChannelPointer ((size_t) ch);
                auto* lo = lowBand.getWritePointer (ch);
                for (int i = 0; i < n; ++i)
                {
                    const float x = d[i];
                    lo[i] = xoLP2.process (xoLP1.process (x, ch), ch);
                    d[i]  = xoHP2.process (xoHP1.process (x, ch), ch);
                }
            }
        }

        // 3) Tight + boost
        for (int ch = 0; ch < nCh; ++ch)
        {
            auto* d = block.getChannelPointer ((size_t) ch);
            for (int i = 0; i < n; ++i)
            {
                float x = tightHP2.process (tightHP1.process (d[i], ch), ch);
                x = boostPeak.process (x, ch);
                d[i] = preLP.process (x, ch);
            }
        }

        // 4) Förstärkarsteg, 4x översamplat
        auto os = oversampler.processSamplesUp (block);
        const int nOS = (int) os.getNumSamples();
        for (int i = 0; i < nOS; ++i)
        {
            const float g1 = stageGain[0].getNextValue();
            const float g2 = stageGain[1].getNextValue();
            const float g3 = stageGain[2].getNextValue();

            for (int ch = 0; ch < nCh; ++ch)
            {
                auto* d = os.getChannelPointer ((size_t) ch);
                float x = d[i];
                x = clip (m.c1, x * g1, m.bias);
                x = s1LP.process (s1HP.process (x, ch), ch);
                x = clip (m.c2, x * g2, 0.0f);
                x = s2LP.process (s2HP.process (x, ch), ch);
                x = clip (m.c3, x * g3 * 1.5f, 0.0f);
                d[i] = s3LP.process (x, ch);
            }
        }
        oversampler.processSamplesDown (block);

        // 5) Bas-läge: lägg tillbaka botten
        if (bass)
        {
            for (int ch = 0; ch < nCh; ++ch)
            {
                auto* d = block.getChannelPointer ((size_t) ch);
                const auto* lo = lowBand.getReadPointer (ch);
                for (int i = 0; i < n; ++i)
                {
                    lowDelay.pushSample (ch, lo[i]);
                    d[i] = 0.6f * d[i] + lowGain * lowDelay.popSample (ch);
                }
            }
        }

        // 6) Tonstack + filterkabinett
        for (int ch = 0; ch < nCh; ++ch)
        {
            auto* d = block.getChannelPointer ((size_t) ch);
            for (int i = 0; i < n; ++i)
            {
                float x = bassShelf.process (d[i], ch);
                x = midPeak.process (x, ch);
                x = trebleShelf.process (x, ch);
                x = presencePeak.process (x, ch);

                if (p.cabinet == cabFilter)
                {
                    x = cabHP.process (x, ch);
                    x = cabLowRes.process (x, ch);
                    x = cabBox.process (x, ch);
                    x = cabUpper.process (x, ch);
                    x = cabLP2.process (cabLP1.process (x, ch), ch);
                }
                d[i] = x;
            }
        }

        // 7) Impulssvar (inbyggt eller eget)
        if (p.cabinet >= cabFirstIR)
        {
            juce::dsp::ProcessContextReplacing<float> ctx (block);
            convolution.process (ctx);
        }

        for (int i = 0; i < n; ++i)
        {
            const float g = outGain.getNextValue();
            for (int ch = 0; ch < nCh; ++ch)
                block.getChannelPointer ((size_t) ch)[i] *= g;
        }

        dryWet.mixWetSamples (block);

        // 8) Delay
        if (delayMix > 0.0001f || delayTailActive)
            processDelay (block);

        // 9) Reverb
        if (revMix > 0.0001f)
            processReverb (block);
    }

    void processDelay (juce::dsp::AudioBlock<float>& block)
    {
        const int nCh = (int) block.getNumChannels();
        const int n = (int) block.getNumSamples();
        const double wowInc = juce::MathConstants<double>::twoPi * 0.55 / fs;
        const float wowDepth = (float) (0.0007 * fs);
        float energy = 0.0f;

        for (int i = 0; i < n; ++i)
        {
            const float base = delaySamples.getNextValue();
            wowPhase += wowInc;
            if (wowPhase > juce::MathConstants<double>::twoPi) wowPhase -= juce::MathConstants<double>::twoPi;
            const float dly = juce::jlimit (1.0f, (float) delayLen - 3.0f, base + wowDepth * (float) std::sin (wowPhase));

            float readPos = (float) delayWrite - dly;
            if (readPos < 0.0f) readPos += (float) delayLen;
            const int i0 = (int) readPos;
            const int i1 = (i0 + 1) % delayLen;
            const float frac = readPos - (float) i0;

            for (int ch = 0; ch < nCh; ++ch)
            {
                auto* buf = delayBuf.getWritePointer (ch);
                auto* d = block.getChannelPointer ((size_t) ch);
                const float wet = buf[i0] + frac * (buf[i1] - buf[i0]);

                // Mörk, mättad återkoppling: varje upprepning blir smutsigare
                float fb = dlyLP.process (dlyHP.process (wet, ch), ch);
                fb = std::tanh (fb * 1.3f) / 1.3f;
                buf[delayWrite] = d[i] + delayFb * fb;

                d[i] += delayMix * wet;
                energy = juce::jmax (energy, std::abs (wet));
            }
            if (++delayWrite >= delayLen) delayWrite = 0;
        }
        delayTailActive = energy > 1.0e-5f;
    }

    void processReverb (juce::dsp::AudioBlock<float>& block)
    {
        const int nCh = (int) block.getNumChannels();
        const int n = (int) block.getNumSamples();

        for (int ch = 0; ch < nCh; ++ch)
        {
            const auto* d = block.getChannelPointer ((size_t) ch);
            auto* r = revBuf.getWritePointer (ch);
            for (int i = 0; i < n; ++i)
                r[i] = revLP.process (revHP.process (d[i], ch), ch);
        }

        juce::dsp::AudioBlock<float> rb (revBuf.getArrayOfWritePointers(), (size_t) nCh, (size_t) n);
        juce::dsp::ProcessContextReplacing<float> ctx (rb);
        reverb.process (ctx);

        for (int ch = 0; ch < nCh; ++ch)
        {
            auto* d = block.getChannelPointer ((size_t) ch);
            const auto* r = revBuf.getReadPointer (ch);
            for (int i = 0; i < n; ++i)
                d[i] = d[i] * (1.0f - 0.3f * revMix) + 0.8f * revMix * r[i];
        }
    }

    //==========================================================================
    double fs = 44100.0, fsOS = 176400.0;
    int maxBlockSize = 512, channels = 2;
    float latency = 0.0f;
    const AmpModel* model = &ampModels()[0];

    juce::dsp::Oversampling<float> oversampler;
    juce::dsp::DryWetMixer<float> dryWet;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> lowDelay;
    juce::dsp::Convolution convolution;
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> lowBand, revBuf, delayBuf;

    Biquad tightHP1, tightHP2, boostPeak, preLP;
    Biquad xoLP1, xoLP2, xoHP1, xoHP2;
    Biquad s1HP, s1LP, s2HP, s2LP, s3LP;
    Biquad bassShelf, midPeak, trebleShelf, presencePeak;
    Biquad cabHP, cabLowRes, cabBox, cabUpper, cabLP1, cabLP2;
    Biquad dlyHP, dlyLP, revHP, revLP;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> inGain { 1.0f }, outGain { 1.0f };
    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative>, 3> stageGain {};
    juce::SmoothedValue<float> delaySamples;
    float lowGain = 1.0f;

    int delayLen = 1, delayWrite = 0;
    float delayFb = 0.0f, delayMix = 0.0f;
    bool delayTailActive = false;
    double wowPhase = 0.0;

    float revMix = 0.0f, lastRevSize = -1.0f, lastRevDamp = -1.0f;

    float gateThresh = 0.0f, gateEnv = 0.0f, gateGain = 1.0f;
    float gateAttackCoef = 0.0f, gateReleaseCoef = 0.0f, envDecayCoef = 0.0f;
    bool gateOpen = true;

    Params lastParams;
    bool firstUpdate = true;
};

} // namespace dod
