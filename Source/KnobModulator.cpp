#include "KnobModulator.h"
#include "RawParameterLookup.h"

namespace rubbish
{
    KnobModulator::KnobModulator (juce::AudioProcessorValueTreeState& state)
        : pushValue (&findRawParameter (state, ParamIDs::push))
    {
        for (int i = 0; i < numKnobs; ++i)
        {
            const auto& id = getModTargetIDs()[firstTarget + i];
            auto& knob = knobs[static_cast<size_t> (i)];
            knob.parameter = state.getParameter (id);
            knob.rawValue = &findRawParameter (state, id);
            jassert (knob.parameter != nullptr);
        }
    }

    void KnobModulator::prepare (double sampleRate)
    {
        jassert (sampleRate > 0.0);

        for (auto& knob : knobs)
            knob.travel.reset (sampleRate, glideSeconds);

        push.reset (sampleRate, glideSeconds);
        readKnobs();
        reset();
    }

    void KnobModulator::reset() noexcept
    {
        for (auto& knob : knobs)
            knob.travel.setCurrentAndTargetValue (knob.travel.getTargetValue());

        push.setCurrentAndTargetValue (push.getTargetValue());
    }

    void KnobModulator::readKnobs() noexcept
    {
        for (auto& knob : knobs)
            knob.travel.setTargetValue (knob.parameter->convertTo0to1 (knob.rawValue->load()));

        push.setTargetValue (pushValue->load() >= 0.5f ? 1.0f : 0.0f);
    }

    void KnobModulator::advance (int numSamples) noexcept
    {
        for (auto& knob : knobs)
            knob.travel.skip (numSamples);

        push.skip (numSamples);
    }

    float KnobModulator::valueOf (int targetIndex, const float* movement) const noexcept
    {
        jassert (targetIndex >= firstTarget && targetIndex < numModTargets);
        const auto& knob = knobs[static_cast<size_t> (juce::jlimit (0, numKnobs - 1, targetIndex - firstTarget))];
        const auto moved = knob.travel.getCurrentValue() + (movement != nullptr ? movement[0] : 0.0f);
        return knob.parameter->convertFrom0to1 (juce::jlimit (0.0f, 1.0f, moved));
    }
}
