#include "PluginEditor.h"

namespace
{
    // The window can shrink to 80% of the design size (so it fits a laptop screen
    // with the LFO section added; text stays readable) and grow to 180%.
    constexpr double minimumScale = 0.9;
    constexpr double maximumScale = 2.4;
}

RubbishAudioProcessorEditor::RubbishAudioProcessorEditor (RubbishAudioProcessor& owner)
    : AudioProcessorEditor (owner),
      layout (owner.getValueTreeState(), owner.getInputLevel(), owner.getOutputLevel(),
              owner.getTwistDisplaySource(), owner.getLfoShapes(), owner.getLfoDisplaySource(),
              owner.getLfoConnections())
{
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (layout);
    configureResizing();
}

RubbishAudioProcessorEditor::~RubbishAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void RubbishAudioProcessorEditor::configureResizing()
{
    using rubbish::MainLayout;
    const auto scaled = [] (int size, double scale) { return juce::roundToInt (size * scale); };

    setResizable (true, true);
    setResizeLimits (scaled (MainLayout::designWidth, minimumScale), scaled (MainLayout::designHeight, minimumScale),
                     scaled (MainLayout::designWidth, maximumScale), scaled (MainLayout::designHeight, maximumScale));
    getConstrainer()->setFixedAspectRatio (static_cast<double> (MainLayout::designWidth) / MainLayout::designHeight);
    setSize (MainLayout::designWidth, MainLayout::designHeight);
}

void RubbishAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

// The layout is always arranged at its design size, then scaled as a whole.
void RubbishAudioProcessorEditor::resized()
{
    using rubbish::MainLayout;
    const auto scale = static_cast<float> (getWidth()) / static_cast<float> (MainLayout::designWidth);

    layout.setBounds (0, 0, MainLayout::designWidth, MainLayout::designHeight);
    layout.setTransform (juce::AffineTransform::scale (scale));
}
