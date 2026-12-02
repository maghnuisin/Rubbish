#include "FineDragSlider.h"

namespace rubbish
{
    FineDragSlider::FineDragSlider()
    {
        // Stop JUCE's own modifier behaviour (switching to velocity drag) from
        // competing with fine adjustment.
        setVelocityModeParameters (1.0, 1, 0.0, false);
    }

    bool FineDragSlider::wantsFineAdjustment (const juce::ModifierKeys& mods) noexcept
    {
        return mods.isShiftDown() || mods.isCommandDown() || mods.isCtrlDown();
    }

    void FineDragSlider::mouseDown (const juce::MouseEvent& e)
    {
        clickOpenedMenu = e.mods.isRightButtonDown() && onRightClick != nullptr;

        if (clickOpenedMenu)
        {
            onRightClick();
            return;
        }

        virtualPosition = lastRealPosition = e.position;
        juce::Slider::mouseDown (e);
    }

    void FineDragSlider::mouseDrag (const juce::MouseEvent& e)
    {
        if (clickOpenedMenu)
            return;

        const auto scale = wantsFineAdjustment (e.mods) ? fineScale : 1.0f;
        virtualPosition += (e.position - lastRealPosition) * scale;
        lastRealPosition = e.position;

        juce::Slider::mouseDrag (e.withNewPosition (virtualPosition));
    }

    // After a right-click the slider never started a drag, so it mustn't finish one.
    void FineDragSlider::mouseUp (const juce::MouseEvent& e)
    {
        if (clickOpenedMenu)
        {
            clickOpenedMenu = false;
            return;
        }

        juce::Slider::mouseUp (e);
    }
}
