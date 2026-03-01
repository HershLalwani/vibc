#include "VM.h"
#include "Synthesizer.h"
#include <random>
#include <cmath>
#include <iostream>

namespace vibc
{

VirtualMachine::VirtualMachine()
{
    voices.resize(maxVoices);
}

VirtualMachine::~VirtualMachine()
{
    ProgramData* pending = pendingProgram.exchange(nullptr);
    if (pending) delete pending;
}

void VirtualMachine::setProgram(const ProgramData& data)
{
    ProgramData* newData = new ProgramData(data);
    ProgramData* oldData = pendingProgram.exchange(newData);
    if (oldData) delete oldData;
}

void VirtualMachine::setPlaying(bool play)
{
    playing = play;
}

void VirtualMachine::prepareToPlay(int samplesPerBlockExpected, double sr)
{
    sampleRate = sr;
}

void VirtualMachine::releaseResources()
{
}

void VirtualMachine::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    bufferToFill.clearActiveBufferRegion();

    if (!playing) return;

    ProgramData* newProg = pendingProgram.exchange(nullptr);
    if (newProg)
    {
        activeProgram.reset(newProg);
        tempo = activeProgram->initialTempo;
        currentBeat = 0.0;
        nextInstructionIndex = 0;
        for (auto& v : voices) v.active = false;
        std::cout << "VM: Program swapped. Instructions: " << activeProgram->instructions.size() << "\n";
    }

    if (!activeProgram) return;

    double beatDurationSec = 60.0 / tempo;
    double samplesPerBeat = sampleRate * beatDurationSec;
    double beatsInBlock = bufferToFill.numSamples / samplesPerBeat;

    double startBeat = currentBeat;
    double endBeat = currentBeat + beatsInBlock;

    processInstructions(startBeat, endBeat);

    for (auto& voice : voices)
    {
        if (voice.active)
        {
            voice.render(*bufferToFill.buffer, bufferToFill.startSample, bufferToFill.numSamples, sampleRate);
        }
    }

    currentBeat = endBeat;
    
    // Simple loop for now
    if (activeProgram->instructions.empty()) return;
    double lastBeat = activeProgram->instructions.back().beat + Config::kLoopTailBeats;
    if (currentBeat > lastBeat)
    {
        currentBeat = 0.0;
        nextInstructionIndex = 0;
    }
}

void VirtualMachine::processInstructions(double startBeat, double endBeat)
{
    while (nextInstructionIndex < activeProgram->instructions.size())
    {
        const auto& inst = activeProgram->instructions[nextInstructionIndex];
        if (inst.beat >= endBeat) break;

        if (inst.type == Instruction::NoteOn)
        {
            // Find free voice
            for (auto& v : voices)
            {
                if (!v.active)
                {
                    v.active = true;
                    v.frequency = inst.frequency;
                    v.durationSamples = inst.durationBeats * (sampleRate * (60.0 / tempo));
                    v.ageSamples = 0;
                    v.instrumentType = inst.instrumentType;
                    v.midiNote = inst.midiNote;
                    v.customInst = inst.customInst;
                    v.lastNoise = 0.0f; // Reset noise state
                    break;
                }
            }
        }
        
        nextInstructionIndex++;
    }
}

void VirtualMachine::Voice::render(juce::AudioBuffer<float>& buffer, int startSample, int numSamples, double sr)
{
    auto* ptr = buffer.getWritePointer(0);
    
    std::mt19937 rng(42 + (int)frequency);
    
    double a, d, s, r;
    Synthesizer::getADSRParams(instrumentType, midiNote, customInst.get(), a, d, s, r);

    int aSamp = (int)(a * sr);
    int dSamp = (int)(d * sr);
    int rSamp = (int)(r * sr);

    for (int i = 0; i < numSamples; ++i)
    {
        if (ageSamples >= durationSamples)
        {
            active = false;
            break;
        }

        double t = ageSamples / sr;
        double w = Synthesizer::getSample(t, frequency, instrumentType, midiNote, customInst.get(), lastNoise, rng);

        float env = Synthesizer::getADSREnv(ageSamples, aSamp, dSamp, (float)s, rSamp, durationSamples);

        ptr[startSample + i] += (float)w * env * Config::kLiveVolumeScale; // Low volume to avoid clipping
        ageSamples += 1.0;
    }
}

} // namespace vibc
