#pragma once
#include <JuceHeader.h>

namespace vibc
{
namespace MusicTheory
{
    // Phase 6.2 and 6.3 Constants
    static constexpr int kKickNote = 36;
    static constexpr int kSnareNote = 38;
    static constexpr int kClapNote = 39;
    static constexpr int kClosedHiHatNote = 42;
    static constexpr int kOpenHiHatNote = 46;
    static constexpr int kTomNote = 45;

    static constexpr double kTicksPerQuarterNote = 960.0;

    double parseDuration(const juce::String& durationStr);
    int noteToMidi(const juce::String& noteName, const juce::String& keySignature);
}
}
