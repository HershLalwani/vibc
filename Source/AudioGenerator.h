#pragma once

#include "AST.h"
#include "CustomInstrument.h"
#include <JuceHeader.h>
#include <map>

namespace vibc
{

class AudioGenerator
{
public:
    AudioGenerator();
    
    bool generate(const Program* program, const juce::File& outputFile);

private:
    int noteToMidi(const juce::String& noteName, const juce::String& keySignature);
    double parseDuration(const juce::String& durationStr);
    
    void applyADSR(juce::AudioBuffer<float>& buffer, double aSec, double dSec, float sLevel, double rSec, double durationSec);
    void generateTone(juce::AudioBuffer<float>& buffer, double frequency, double durationSec, const juce::String& instrumentType, int midiNote, const CustomInstrument* customInst);

    std::map<juce::String, std::map<juce::String, juce::String>> keySignatures;
    std::map<juce::String, int> drumMap;
    std::map<juce::String, CustomInstrument> loadedCustomInstruments;
    
    double sampleRate = 44100.0;
};

} // namespace vibc
