#include "RubbishFonts.h"

#include <BinaryData.h>

namespace rubbish::fonts
{
    namespace
    {
        juce::Typeface::Ptr load (const char* data, int size)
        {
            auto typeface = juce::Typeface::createSystemTypefaceFor (data, static_cast<size_t> (size));
            jassert (typeface != nullptr); // a bundled font failed to load
            return typeface;
        }

        juce::Font withHeight (const juce::Typeface::Ptr& typeface, float height)
        {
            return juce::Font (juce::FontOptions (typeface).withHeight (height));
        }
    }

    juce::Font logo (float height)
    {
        static const auto typeface = load (BinaryData::RubikDirtRegular_ttf, BinaryData::RubikDirtRegular_ttfSize);
        return withHeight (typeface, height);
    }

    juce::Font marker (float height)
    {
        static const auto typeface = load (BinaryData::PermanentMarkerRegular_ttf, BinaryData::PermanentMarkerRegular_ttfSize);
        return withHeight (typeface, height);
    }

    juce::Typeface::Ptr monoTypeface (bool bold)
    {
        static const auto regular = load (BinaryData::SpaceMonoRegular_ttf, BinaryData::SpaceMonoRegular_ttfSize);
        static const auto heavy = load (BinaryData::SpaceMonoBold_ttf, BinaryData::SpaceMonoBold_ttfSize);
        return bold ? heavy : regular;
    }

    juce::Font mono (float height, bool bold)
    {
        return withHeight (monoTypeface (bold), height);
    }
}
