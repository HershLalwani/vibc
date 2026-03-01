#include "MusicTheory.h"
#include <regex>
#include <iostream>
#include <algorithm>
#include <map>

namespace vibc
{
namespace MusicTheory
{

double parseDuration(const juce::String& d)
{
    if (d == "s") return 0.25;
    if (d == "e") return 0.5;
    if (d == "q") return 1.0;
    if (d == "h") return 2.0;
    if (d == "w") return 4.0;
    return 1.0;
}

int noteToMidi(const juce::String& noteName, const juce::String& keySignature)
{
    static const std::map<juce::String, int> drumMap = {
        {"AcousticBassDrum", 35}, {"BassDrum1", 36}, {"Kick", 36},
        {"SideStick", 37}, {"Stick", 37}, {"AcousticSnare", 38}, {"Snare", 38},
        {"HandClap", 39}, {"Clap", 39}, {"ElectricSnare", 40}, {"LowFloorTom", 41},
        {"ClosedHiHat", 42}, {"CHat", 42}, {"HighFloorTom", 43}, {"PedalHiHat", 44},
        {"LowTom", 45}, {"Tom", 45}, {"OpenHiHat", 46}, {"OHat", 46},
        {"LowMidTom", 47}, {"HiMidTom", 48}, {"CrashCymbal1", 49}, {"Crash", 49},
        {"HighTom", 50}, {"RideCymbal1", 51}, {"Ride", 51}, {"ChineseCymbal", 52},
        {"RideBell", 53}, {"Tambourine", 54}, {"SplashCymbal", 55}, {"Cowbell", 56},
        {"CrashCymbal2", 57}, {"Vibraslap", 58}, {"RideCymbal2", 59}, {"HiBongo", 60},
        {"LowBongo", 61}, {"MuteHiConga", 62}, {"OpenHiConga", 63}, {"LowConga", 64},
        {"HighTimbale", 65}, {"LowTimbale", 66}, {"HighAgogo", 67}, {"LowAgogo", 68},
        {"Cabasa", 69}, {"Maracas", 70}, {"ShortWhistle", 71}, {"LongWhistle", 72},
        {"ShortGuiro", 73}, {"LongGuiro", 74}, {"Claves", 75}, {"HiWoodBlock", 76},
        {"LowWoodBlock", 77}, {"MuteCuica", 78}, {"OpenCuica", 79}, {"MuteTriangle", 80},
        {"OpenTriangle", 81}
    };

    if (auto it = drumMap.find(noteName); it != drumMap.end())
        return it->second;

    std::string s = noteName.toStdString();
    static const std::regex r("([A-G])([#bn]?)(\\d+)");
    std::smatch match;
    
    if (!std::regex_match(s, match, r))
    {
        std::cerr << "Warning: Invalid note name: " << s << "\n";
        return 60; // Middle C fallback
    }

    juce::String baseNote = juce::String(match[1].str());
    juce::String accidental = juce::String(match[2].str());
    int octave = std::stoi(match[3].str());

    static const std::map<juce::String, std::map<juce::String, juce::String>> keySignatures = {
        {"Cmaj", {}}, {"Amin", {}},
        {"Gmaj", {{"F", "#"}}}, {"Emin", {{"F", "#"}}},
        {"Dmaj", {{"F", "#"}, {"C", "#"}}}, {"Bmin", {{"F", "#"}, {"C", "#"}}},
        {"Amaj", {{"F", "#"}, {"C", "#"}, {"G", "#"}}}, {"F#min", {{"F", "#"}, {"C", "#"}, {"G", "#"}}},
        {"Emaj", {{"F", "#"}, {"C", "#"}, {"G", "#"}, {"D", "#"}}}, {"C#min", {{"F", "#"}, {"C", "#"}, {"G", "#"}, {"D", "#"}}},
        {"Bmaj", {{"F", "#"}, {"C", "#"}, {"G", "#"}, {"D", "#"}, {"A", "#"}}}, {"G#min", {{"F", "#"}, {"C", "#"}, {"G", "#"}, {"D", "#"}, {"A", "#"}}},
        {"F#maj", {{"F", "#"}, {"C", "#"}, {"G", "#"}, {"D", "#"}, {"A", "#"}, {"E", "#"}}}, {"D#min", {{"F", "#"}, {"C", "#"}, {"G", "#"}, {"D", "#"}, {"A", "#"}, {"E", "#"}}},
        {"C#maj", {{"F", "#"}, {"C", "#"}, {"G", "#"}, {"D", "#"}, {"A", "#"}, {"E", "#"}, {"B", "#"}}}, {"A#min", {{"F", "#"}, {"C", "#"}, {"G", "#"}, {"D", "#"}, {"A", "#"}, {"E", "#"}, {"B", "#"}}},
        {"Fmaj", {{"B", "b"}}}, {"Dmin", {{"B", "b"}}},
        {"Bbmaj", {{"B", "b"}, {"E", "b"}}}, {"Gmin", {{"B", "b"}, {"E", "b"}}},
        {"Ebmaj", {{"B", "b"}, {"E", "b"}, {"A", "b"}}}, {"Cmin", {{"B", "b"}, {"E", "b"}, {"A", "b"}}},
        {"Abmaj", {{"B", "b"}, {"E", "b"}, {"A", "b"}, {"D", "b"}}}, {"Fmin", {{"B", "b"}, {"E", "b"}, {"A", "b"}, {"D", "b"}}},
        {"Dbmaj", {{"B", "b"}, {"E", "b"}, {"A", "b"}, {"D", "b"}, {"G", "b"}}}, {"Bbmin", {{"B", "b"}, {"E", "b"}, {"A", "b"}, {"D", "b"}, {"G", "b"}}},
        {"Gbmaj", {{"B", "b"}, {"E", "b"}, {"A", "b"}, {"D", "b"}, {"G", "b"}, {"C", "b"}}}, {"Ebmin", {{"B", "b"}, {"E", "b"}, {"A", "b"}, {"D", "b"}, {"G", "b"}, {"C", "b"}}},
        {"Cbmaj", {{"B", "b"}, {"E", "b"}, {"A", "b"}, {"D", "b"}, {"G", "b"}, {"C", "b"}, {"F", "b"}}}, {"Abmin", {{"B", "b"}, {"E", "b"}, {"A", "b"}, {"D", "b"}, {"G", "b"}, {"C", "b"}, {"F", "b"}}}
    };

    if (accidental.isEmpty())
    {
        if (auto sigIt = keySignatures.find(keySignature); sigIt != keySignatures.end())
        {
            if (auto accIt = sigIt->second.find(baseNote); accIt != sigIt->second.end())
            {
                accidental = accIt->second;
            }
        }
        else
        {
            std::cerr << "Warning: Unknown key signature: " << keySignature << "\n";
        }
    }

    if (accidental == "n") accidental = "";

    static const std::map<juce::String, int> baseNotes = {
        {"C", 0}, {"D", 2}, {"E", 4}, {"F", 5}, {"G", 7}, {"A", 9}, {"B", 11}
    };

    int midiVal = baseNotes.at(baseNote) + (octave + 1) * 12;
    if (accidental == "#") midiVal += 1;
    else if (accidental == "b") midiVal -= 1;

    return std::clamp(midiVal, 0, 127);
}

} // namespace MusicTheory
} // namespace vibc