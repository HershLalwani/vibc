#pragma once
#include <JuceHeader.h>
#include "CustomInstrument.h"
#include <random>

namespace vibc
{

class Synthesizer
{
public:
    static void getADSRParams(const juce::String& instrumentType, int midiNote, const CustomInstrument* customInst, 
                              double& a, double& d, double& s, double& r);

    static double getSample(double t, double frequency, const juce::String& instrumentType, int midiNote, 
                            const CustomInstrument* customInst, float& lastNoise, std::mt19937& rng);

    static float getADSREnv(double ageSamples, double aSamp, double dSamp, float sLevel, double rSamp, double durationSamples);
};

} // namespace vibc