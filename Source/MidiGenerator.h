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
    int getProgramForInstrument(const juce::String& instrument);
    
    std::map<juce::String, int> programMap;
};

} // namespace vibc
