#pragma once

#include "AST.h"
#include <JuceHeader.h>
#include <map>

namespace vibc
{

class MidiGenerator
{
public:
    MidiGenerator();
    
    bool generate(const Program* program, const juce::File& outputFile);

private:
    int noteToMidi(const juce::String& noteName, const juce::String& keySignature);
    double parseDuration(const juce::String& durationStr);
    int getProgramForInstrument(const juce::String& instrument);
    
    std::map<juce::String, std::map<juce::String, juce::String>> keySignatures;
    std::map<juce::String, int> drumMap;
    std::map<juce::String, int> programMap;
};

} // namespace vibc
