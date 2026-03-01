#include "Synthesizer.h"
#include "MusicTheory.h"
#include <cmath>

namespace vibc
{

void Synthesizer::getADSRParams(const juce::String& instrumentType, int midiNote, const CustomInstrument* customInst, 
                                double& a, double& d, double& s, double& r)
{
    a = 0.05; d = 0.1; s = 0.7; r = 0.1;

    if (customInst && customInst->isValid)
    {
        a = customInst->attack;
        d = customInst->decay;
        s = customInst->sustain;
        r = customInst->release;
    }
    else if (instrumentType.containsIgnoreCase("Drum"))
    {
        if (midiNote == MusicTheory::kKickNote) { a = 0.005; d = 0.1; s = 0.0; r = 0.0; }
        else if (midiNote == MusicTheory::kSnareNote || midiNote == MusicTheory::kClapNote) { a = 0.005; d = 0.15; s = 0.0; r = 0.0; }
        else if (midiNote == MusicTheory::kClosedHiHatNote || midiNote == MusicTheory::kOpenHiHatNote) { a = 0.005; d = (midiNote == MusicTheory::kClosedHiHatNote) ? 0.05 : 0.2; s = 0.0; r = 0.0; }
        else { a = 0.01; d = 0.1; s = 0.0; r = 0.0; }
    }
    else if (instrumentType.containsIgnoreCase("Piano") || instrumentType.containsIgnoreCase("Harpsichord"))
    {
        a = 0.01; d = 0.1; s = 0.4; r = 0.2;
    }
    else if (instrumentType.containsIgnoreCase("Guitar"))
    {
        a = 0.02; d = 0.2; s = 0.2; r = 0.3;
    }
    else if (instrumentType.containsIgnoreCase("Bass"))
    {
        a = 0.05; d = 0.2; s = 0.6; r = 0.1;
    }
    else if (instrumentType.containsIgnoreCase("Strings") || instrumentType.containsIgnoreCase("Violin"))
    {
        a = 0.1; d = 0.1; s = 0.8; r = 0.2;
    }
}

double Synthesizer::getSample(double t, double frequency, const juce::String& instrumentType, int midiNote, 
                              const CustomInstrument* customInst, float& lastNoise, std::mt19937& rng)
{
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
    double w = 0;

    if (customInst && customInst->isValid)
    {
        if (customInst->waveform == "sawtooth") w = 2.0 * (t * frequency - std::floor(t * frequency + 0.5));
        else if (customInst->waveform == "square") w = (std::sin(2.0 * juce::MathConstants<double>::pi * frequency * t) > 0) ? 1.0 : -1.0;
        else if (customInst->waveform == "triangle") w = 2.0 * std::abs(2.0 * (t * frequency - std::floor(t * frequency + 0.5))) - 1.0;
        else w = std::sin(2.0 * juce::MathConstants<double>::pi * frequency * t);
    }
    else if (instrumentType.containsIgnoreCase("Drum"))
    {
        if (midiNote == MusicTheory::kKickNote)
        {
            double pitch_env = std::exp(-t * 20.0);
            w = std::sin(2.0 * juce::MathConstants<double>::pi * frequency * t * (1.0 + 2.0 * pitch_env));
        }
        else if (midiNote == MusicTheory::kSnareNote || midiNote == MusicTheory::kClapNote)
        {
            double tone = std::sin(2.0 * juce::MathConstants<double>::pi * frequency * t);
            double noise = dist(rng);
            w = (tone * 0.3) + (noise * 0.7);
        }
        else if (midiNote == MusicTheory::kClosedHiHatNote || midiNote == MusicTheory::kOpenHiHatNote)
        {
            float noise = dist(rng);
            w = noise - lastNoise;
            lastNoise = noise;
        }
        else
        {
            for (int n = 1; n < 4; n+=2)
                w += (1.0/n) * std::sin(2.0 * juce::MathConstants<double>::pi * frequency * n * t);
        }
    }
    else if (instrumentType.containsIgnoreCase("Piano") || instrumentType.containsIgnoreCase("Harpsichord"))
    {
        w = std::sin(2.0 * juce::MathConstants<double>::pi * frequency * t) +
            0.5 * std::sin(2.0 * juce::MathConstants<double>::pi * frequency * 2 * t) +
            0.25 * std::sin(2.0 * juce::MathConstants<double>::pi * frequency * 3 * t) +
            0.1 * std::sin(2.0 * juce::MathConstants<double>::pi * frequency * 4 * t);
    }
    else if (instrumentType.containsIgnoreCase("Guitar"))
    {
        for (int n = 1; n < 6; ++n)
            w += (1.0/n) * std::sin(2.0 * juce::MathConstants<double>::pi * frequency * n * t);
    }
    else if (instrumentType.containsIgnoreCase("Bass"))
    {
        w = std::sin(2.0 * juce::MathConstants<double>::pi * frequency * t) +
            0.5 * std::sin(2.0 * juce::MathConstants<double>::pi * frequency * 2 * t);
    }
    else if (instrumentType.containsIgnoreCase("Strings") || instrumentType.containsIgnoreCase("Violin"))
    {
        for (int n = 1; n < 8; ++n)
            w += (1.0/n) * std::sin(2.0 * juce::MathConstants<double>::pi * frequency * n * t);
    }
    else
    {
        for (int n = 1; n < 4; n+=2)
            w += (1.0/n) * std::sin(2.0 * juce::MathConstants<double>::pi * frequency * n * t);
    }
    
    return w;
}

float Synthesizer::getADSREnv(double ageSamples, double aSamp, double dSamp, float sLevel, double rSamp, double durationSamples)
{
    float env = 1.0f;
    int susEnd = (int)(durationSamples - rSamp);
    
    if (ageSamples < aSamp && aSamp > 0)
    {
        env = (float)ageSamples / aSamp;
    }
    else if (ageSamples < aSamp + dSamp && dSamp > 0)
    {
        float prog = (float)(ageSamples - aSamp) / dSamp;
        env = 1.0f - prog * (1.0f - sLevel);
    }
    else if (ageSamples < susEnd)
    {
        env = sLevel;
    }
    else if (rSamp > 0)
    {
        float prog = (float)(ageSamples - susEnd) / rSamp;
        env = sLevel * (1.0f - prog);
        if (env < 0.0f) env = 0.0f;
    }
    else
    {
        env = 0.0f;
    }
    return env;
}

} // namespace vibc