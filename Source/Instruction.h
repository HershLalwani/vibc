#pragma once
#include <JuceHeader.h>
#include "CustomInstrument.h"

namespace vibc
{

struct Instruction
{
    enum Type
    {
        NoteOn,
        SetTempo
    };

    Type type;
    double beat;
    int channel;
    int midiNote;
    double frequency;
    double durationBeats;
    juce::String instrumentType;
    std::shared_ptr<const CustomInstrument> customInst;
};

struct ProgramData
{
    std::vector<Instruction> instructions;
    double initialTempo = 120.0;
};

} // namespace vibc
