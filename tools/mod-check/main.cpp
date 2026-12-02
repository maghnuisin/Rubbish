// Plays a 110 Hz sine through the whole plugin (Auto Gain off, Twist off) for 4 s with
// LFO 4 on one knob, and reports how the output level moves every 50 ms, how far it
// swings, and the biggest sample-to-sample jump (a click check), compared with no LFO.
// Usage: RubbishModCheck
#include "PluginProcessor.h"

#include <cmath>
#include <cstdio>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace
{
    constexpr double sampleRate = 48000.0;
    constexpr int blockSize = 256;

    void set (juce::AudioProcessor& p, const juce::String& id, float value)
    {
        for (auto* parameter : p.getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter); ranged != nullptr && ranged->getParameterID() == id)
                ranged->setValueNotifyingHost (ranged->convertTo0to1 (value));
    }

    struct Result { double minDb = 1e9, maxDb = -1e9, biggestJump = 0.0; };

    enum class Bypass { never, fromStart, halfWay };

    void setBypass (juce::AudioProcessor& p, bool bypassed)
    {
        // LFO 4 (index 3) on Drive (target 9)
        dynamic_cast<RubbishAudioProcessor&> (p).getLfoConnections().setBypassed (3, 9, bypassed);
    }

    Result run (const juce::String& ringId, float amount, const juce::String& otherId = {}, float otherValue = 0.0f,
                Bypass bypass = Bypass::never)
    {
        std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
        p->setPlayConfigDetails (2, 2, sampleRate, blockSize);
        set (*p, "autoGain", 0.0f);
        set (*p, "drive", 12.0f);
        set (*p, "lfo4Sync", 0.0f);
        set (*p, "lfo4SpeedFree", 1.0f); // one sweep per second
        if (ringId.isNotEmpty()) set (*p, ringId, amount);
        if (otherId.isNotEmpty()) set (*p, otherId, otherValue);
        if (bypass == Bypass::fromStart) setBypass (*p, true);
        p->prepareToPlay (sampleRate, blockSize);

        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;
        Result r;
        double sumSquares = 0.0, phase = 0.0;
        int windowCount = 0;
        float last = 0.0f;
        const int total = static_cast<int> (sampleRate * 4.0), window = static_cast<int> (sampleRate * 0.05);

        for (int done = 0; done < total; done += blockSize)
        {
            if (bypass == Bypass::halfWay && done == (total / 2 / blockSize) * blockSize)
                setBypass (*p, true);

            for (int i = 0; i < blockSize; ++i, phase += 110.0 / sampleRate)
                buffer.setSample (0, i, 0.25f * static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * phase))),
                buffer.setSample (1, i, buffer.getSample (0, i));

            p->processBlock (buffer, midi);

            for (int i = 0; i < blockSize; ++i)
            {
                const auto x = buffer.getSample (0, i);
                if (done > sampleRate) // skip the first second while things settle
                    r.biggestJump = std::max (r.biggestJump, static_cast<double> (std::abs (x - last)));
                last = x;
                sumSquares += x * x;

                if (++windowCount == window)
                {
                    const auto db = 10.0 * std::log10 (sumSquares / window + 1e-12);
                    if (done > sampleRate) { r.minDb = std::min (r.minDb, db); r.maxDb = std::max (r.maxDb, db); }
                    sumSquares = 0.0; windowCount = 0;
                }
            }
        }

        p->releaseResources();
        return r;
    }

    void report (const char* label, const Result& r)
    {
        std::printf ("%-34s level swings %5.1f dB (%.1f to %.1f dB)   biggest step %.3f\n",
                     label, r.maxDb - r.minDb, r.minDb, r.maxDb, r.biggestJump);
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    report ("No LFO", run ({}, 0.0f));
    report ("Drive held at 36 dB (reference)", run ({}, 0.0f, "drive", 36.0f));
    report ("LFO 4 -> Drive 100%", run ("lfo4ToDrive", 100.0f));
    report ("LFO 4 -> Drive 30%", run ("lfo4ToDrive", 30.0f));
    report ("LFO 4 -> Drive 100%, bypassed", run ("lfo4ToDrive", 100.0f, {}, 0.0f, Bypass::fromStart));
    report ("LFO 4 -> Drive 100%, bypass at 2 s", run ("lfo4ToDrive", 100.0f, {}, 0.0f, Bypass::halfWay));
    report ("LFO 4 -> Output 50%", run ("lfo4ToOutput", 50.0f));
    report ("LFO 4 -> High Cut -60% (8 kHz)", run ("lfo4ToHighCut", -60.0f, "highCut", 8000.0f));
    report ("LFO 4 -> Mix 100% (Mix 50%)", run ("lfo4ToMix", 100.0f, "mix", 50.0f));
    return 0;
}
