#pragma once

#include "AST.h"
#include "CustomInstrument.h"
#include "Config.h"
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
    void applyADSR(juce::AudioBuffer<float>& buffer, double aSec, double dSec, float sLevel, double rSec, double durationSec);
    void generateTone(juce::AudioBuffer<float>& buffer, double frequency, double durationSec, const juce::String& instrumentType, int midiNote, const CustomInstrument* customInst);

    std::map<juce::String, CustomInstrument> loadedCustomInstruments;
    
    double sampleRate = Config::kSampleRate;
};

} // namespace vibc
