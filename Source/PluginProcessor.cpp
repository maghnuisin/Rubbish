#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters.h"
#include "StateMigration.h"
#include "LfoShapeSerialiser.h"

namespace
{
    std::atomic<float>& getRawParameter (juce::AudioProcessorValueTreeState& state, const char* id)
    {
        auto* value = state.getRawParameterValue (id);
        jassert (value != nullptr); // a parameter ID is missing from createParameterLayout()
        return *value;
    }
}

RubbishAudioProcessor::RubbishAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "RubbishState", rubbish::createParameterLayout()),
      characterParam (getRawParameter (parameters, rubbish::ParamIDs::character)),
      filterOrderParam (getRawParameter (parameters, rubbish::ParamIDs::filterOrder)),
      autoGainParam (getRawParameter (parameters, rubbish::ParamIDs::autoGain)),
      deltaParam (getRawParameter (parameters, rubbish::ParamIDs::delta)),
      twistParams (parameters),
      lfoParams (parameters),
      knobs (parameters)
{
    rubbish::markCurrentCharacterChoices (parameters.state);
}

void RubbishAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const juce::dsp::ProcessSpec spec { sampleRate,
                                        static_cast<juce::uint32> (samplesPerBlock),
                                        static_cast<juce::uint32> (getTotalNumOutputChannels()) };
    maxChunkSize = spec.maximumBlockSize;

    distortion.prepare (spec);
    const auto latency = distortion.getLatencyInSamples();

    inputLoudness.prepare (spec);
    cleanLow.prepare (spec, latency);
    filterFollow.prepare (sampleRate, spec.maximumBlockSize);
    filters.prepare (spec);
    filterOrderSwitch.prepare (sampleRate);
    twist.prepare (spec);
    lfos.prepare (sampleRate, samplesPerBlock);
    modulation.prepare (sampleRate, samplesPerBlock);
    knobs.prepare (sampleRate);
    dynamicsRestore.prepare (spec, latency);
    outputSection.prepare (spec, latency);

    updateAllSettings();
    knobs.reset();      // knobs start at their settings rather than gliding from defaults...
    applyKnobSettings();
    resetProcessing();  // ...and so does everything they feed
    setLatencySamples (latency);
}

void RubbishAudioProcessor::releaseResources() {}

void RubbishAudioProcessor::reset()
{
    resetProcessing();
}

void RubbishAudioProcessor::resetProcessing()
{
    inputLoudness.reset();
    cleanLow.reset();
    filterFollow.reset();
    dynamicsRestore.reset();
    distortion.reset();
    filters.reset();
    filterOrderSwitch.reset (getRequestedFilterOrder());
    twist.reset();
    lfos.reset();
    modulation.reset();
    knobs.reset();
    outputSection.reset();
}

bool RubbishAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();

    if (output != juce::AudioChannelSet::mono() && output != juce::AudioChannelSet::stereo())
        return false;

    return output == layouts.getMainInputChannelSet();
}

void RubbishAudioProcessor::updateCharacter() noexcept
{
    const auto characterIndex = juce::jlimit (0, rubbish::numCharacters - 1,
                                              juce::roundToInt (characterParam.load()));
    distortion.setCharacter (static_cast<rubbish::Character> (characterIndex));
}

// Switches and menus, read once per audio block. Knobs an LFO can move are read
// by KnobModulator and handed on piece by piece in applyKnobSettings().
void RubbishAudioProcessor::updateAllSettings() noexcept
{
    updateCharacter();
    updateTwistSettings();
    updateLfoSettings();
    updateOutputSwitches();
    knobs.readKnobs();
}

float RubbishAudioProcessor::knobValue (int targetIndex) const noexcept
{
    return knobs.valueOf (targetIndex, modulation.getModulation (targetIndex));
}

void RubbishAudioProcessor::applyDriveSettings() noexcept
{
    const auto driveDb = knobValue (rubbish::driveTarget);
    const auto push = knobs.getPush();
    distortion.setDrive ({ driveDb, driveDb + push * rubbish::pushBoostDb, push });
    distortion.setSpread (knobValue (rubbish::spreadTarget) * percentToFraction);
}

void RubbishAudioProcessor::applyFilterSettings() noexcept
{
    using namespace rubbish;
    filters.setLowCut (knobValue (lowCutTarget), knobValue (lowPeakTarget) * percentToFraction);
    filters.setHighCut (knobValue (highCutTarget), knobValue (highPeakTarget) * percentToFraction);
    filterFollow.setAmount (knobValue (filterFollowTarget) * percentToFraction);
    cleanLow.setCutoffHz (knobValue (cleanLowTarget));
}

void RubbishAudioProcessor::applyOutputSettings() noexcept
{
    using namespace rubbish;
    dynamicsRestore.setAmount (knobValue (dynamicsRestoreTarget) * percentToFraction);
    outputSection.setMix (knobValue (mixTarget) * percentToFraction);
    outputSection.setOutputDecibels (knobValue (outputTarget));
}

// The knobs an LFO can move, with their LFO movement, for the next short piece of audio.
void RubbishAudioProcessor::applyKnobSettings() noexcept
{
    applyDriveSettings();
    applyFilterSettings();
    applyOutputSettings();
}

void RubbishAudioProcessor::updateTwistSettings() noexcept
{
    twist.setEnabled (twistParams.isEnabled());

    for (int bell = 0; bell < rubbish::TwistStage::numBells; ++bell)
        twist.setBell (bell, twistParams.readBell (bell));
}

void RubbishAudioProcessor::updateLfoSettings() noexcept
{
    static_assert (rubbish::LfoBank::numLfos == rubbish::LfoDisplaySource::numLfos);

    for (int lfo = 0; lfo < rubbish::LfoBank::numLfos; ++lfo)
    {
        lfos.setLfo (lfo, lfoParams.readLfo (lfo));
        lfos.setDrawing (lfo, lfoShapes.readForAudio (lfo));

        for (int target = 0; target < rubbish::ModulationMatrix::numTargets; ++target)
            modulation.setAmount (lfo, target, lfoConnections.isBypassedForAudio (lfo, target)
                                                   ? 0.0f // the matrix glides there, so bypassing never clicks
                                                   : lfoParams.readAmount (lfo, target));
    }
}

rubbish::TwistStage::Movement RubbishAudioProcessor::getTwistMovement() const noexcept
{
    rubbish::TwistStage::Movement movement;

    for (int bell = 0; bell < rubbish::TwistStage::numBells; ++bell)
        movement[static_cast<size_t> (bell)] = { modulation.getModulation (rubbish::bellFreqTarget (bell)),
                                                 modulation.getModulation (rubbish::bellGainTarget (bell)),
                                                 modulation.getModulation (rubbish::bellQTarget (bell)) };

    return movement;
}

void RubbishAudioProcessor::publishTwistPositions() noexcept
{
    for (int bell = 0; bell < rubbish::TwistStage::numBells; ++bell)
        twistDisplay.publishFrequency (bell, twist.getCurrentFrequencyHz (bell));
}

void RubbishAudioProcessor::publishLfoPositions() noexcept
{
    for (int lfo = 0; lfo < rubbish::LfoBank::numLfos; ++lfo)
    {
        lfoDisplay.publishPhase (lfo, lfos.getLastPhase (lfo));
        lfoDisplay.publishValue (lfo, lfos.getLastValue (lfo));
    }
}

// The LFOs' Sync follows the DAW's tempo and song position.
void RubbishAudioProcessor::updateTwistTransport() noexcept
{
    rubbish::TwistTransport transport;

    if (auto* playHead = getPlayHead())
    {
        if (const auto position = playHead->getPosition())
        {
            transport.bpm = position->getBpm().orFallback (120.0);
            transport.isPlaying = position->getIsPlaying();

            if (const auto ppq = position->getPpqPosition())
                transport.songPositionBeats = *ppq;

            if (const auto timeSignature = position->getTimeSignature())
                transport.quarterNotesPerBar = 4.0 * timeSignature->numerator / juce::jmax (1, timeSignature->denominator);
        }
    }

    lfos.setTransport (transport);
}

void RubbishAudioProcessor::updateOutputSwitches() noexcept
{
    outputSection.setAutoGainEnabled (autoGainParam.load() >= 0.5f);
    outputSection.setDeltaEnabled (deltaParam.load() >= 0.5f);
}

rubbish::FilterOrder RubbishAudioProcessor::getRequestedFilterOrder() const noexcept
{
    return filterOrderParam.load() >= 0.5f ? rubbish::FilterOrder::scream
                                           : rubbish::FilterOrder::cleanFirst;
}

void RubbishAudioProcessor::processDistortionAndFilters (juce::dsp::AudioBlock<float>& block,
                                                         const float* highCutMultipliers) noexcept
{
    filterOrderSwitch.setRequestedOrder (getRequestedFilterOrder());

    if (filterOrderSwitch.getActiveOrder() == rubbish::FilterOrder::cleanFirst)
    {
        distortion.process (block);
        filters.process (block, highCutMultipliers);
    }
    else
    {
        filters.process (block, highCutMultipliers);
        distortion.process (block);
    }

    filterOrderSwitch.applyFade (block);
}

void RubbishAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (auto ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    updateAllSettings();
    updateTwistTransport();

    // Work through the buffer in short pieces, so knobs moved by LFOs are updated
    // every 32 samples (and never more than prepareToPlay() promised, as some hosts send).
    jassert (maxChunkSize > 0); // prepareToPlay() must run first

    if (maxChunkSize == 0)
        return;

    juce::dsp::AudioBlock<float> block (buffer);
    const auto numSamples = block.getNumSamples();
    const auto pieceSize = juce::jmin (maxChunkSize, knobUpdateSamples);

    for (size_t start = 0; start < numSamples; start += pieceSize)
    {
        auto chunk = block.getSubBlock (start, juce::jmin (pieceSize, numSamples - start));
        processChunk (chunk);
    }
}

// Signal flow follows prd.md: Clean Low split -> distortion and filters -> Twist ->
// recombine low band -> Dynamics Restore -> Auto Gain -> Mix -> Output -> limiter.
void RubbishAudioProcessor::processChunk (juce::dsp::AudioBlock<float>& block) noexcept
{
    const auto numSamples = static_cast<int> (block.getNumSamples());
    lfos.render (numSamples);
    modulation.process (lfos, numSamples);
    applyKnobSettings();

    inputLevel.measure (block);
    inputLoudness.process (block);
    outputSection.captureDry (block);

    const auto* highCutMultipliers = filterFollow.computeCutoffMultipliers (inputLoudness.getEnvelope(),
                                                                            block.getNumSamples());

    cleanLow.split (block);
    processDistortionAndFilters (block, highCutMultipliers);
    twist.process (block, getTwistMovement());
    publishTwistPositions();
    publishLfoPositions();
    cleanLow.recombine (block);

    dynamicsRestore.process (block, inputLoudness.getEnvelope());
    outputSection.process (block);
    outputLevel.measure (block);
    knobs.advance (numSamples);
}

juce::AudioProcessorEditor* RubbishAudioProcessor::createEditor()
{
    return new RubbishAudioProcessorEditor (*this);
}

void RubbishAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    rubbish::lfoShapeSerialiser::writeInto (state, lfoShapes.getAll());
    rubbish::LfoConnectionStore::writeInto (state, lfoConnections.getAll());

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void RubbishAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);

    if (xml == nullptr || ! xml->hasTagName (parameters.state.getType()))
        return;

    auto state = juce::ValueTree::fromXml (*xml);
    rubbish::upgradeVersion2State (state);
    rubbish::upgradeCharacterChoices (state);

    auto drawings = rubbish::lfoShapeSerialiser::takeFrom (state);
    const auto connections = rubbish::LfoConnectionStore::takeFrom (state);

    if (! drawings.has_value())
        drawings = rubbish::upgradeLegacyLfoShapes (state);

    parameters.replaceState (state);
    lfoShapes.restoreAll (drawings.value_or (rubbish::makeDefaultLfoDrawings()));
    lfoConnections.restoreAll (connections);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new RubbishAudioProcessor();
}
