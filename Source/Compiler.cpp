#include "Compiler.h"
#include "MusicTheory.h"
#include <iostream>

namespace vibc
{

Compiler::Compiler()
{
}

ProgramData Compiler::compile(const Program* program)
{
    ProgramData data;
    if (!program) return data;

    data.initialTempo = program->header ? program->header->tempo : 120.0;
    std::map<juce::String, juce::String> aliases;
    std::map<juce::String, std::shared_ptr<const CustomInstrument>> loadedCustomInstruments;

    for (const auto& imp : program->imports)
    {
        aliases[imp->alias] = imp->instrumentType;
        if (imp->isCustom)
        {
            juce::String path = imp->sourceFile;
            if (path.startsWithChar('/')) path = path.substring(1);
            juce::File vibiFile = juce::File::getCurrentWorkingDirectory().getChildFile(path);
            CustomInstrumentBank bank;
            bank.loadFromFile(vibiFile);
            if (bank.instruments.count(imp->instrumentType))
            {
                loadedCustomInstruments[imp->instrumentType] = std::make_shared<const CustomInstrument>(bank.instruments[imp->instrumentType]);
            }
        }
    }

    int trackIdx = 0;
    for (const auto& track : program->tracks)
    {
        juce::String instType = aliases.count(track->alias) ? aliases[track->alias] : "GrandPiano";

        for (const auto& stmt : track->statements)
        {
            auto sequence = stmt->expandSequence();

            for (int measure = stmt->measureStart; measure <= stmt->measureEnd; ++measure)
            {
                double startBeat = (measure - 1) * track->timeSigNumerator;
                double currentBeat = startBeat;

                for (const auto& note : sequence)
                {
                    double durBeats = MusicTheory::parseDuration(note.duration);

                    for (const auto& pitch : note.pitches)
                    {
                        int midiNote = MusicTheory::noteToMidi(pitch.name, track->keySignature) + pitch.semitoneOffset;
                        midiNote = std::clamp(midiNote, 0, 127);
                        double freq = 440.0 * std::pow(2.0, (midiNote - 69.0) / 12.0);
                        
                        Instruction inst;
                        inst.type = Instruction::NoteOn;
                        inst.beat = currentBeat;
                        inst.channel = trackIdx;
                        inst.midiNote = midiNote;
                        inst.frequency = freq;
                        inst.durationBeats = durBeats;
                        inst.instrumentType = instType;
                        
                        if (loadedCustomInstruments.count(instType))
                        {
                            inst.customInst = loadedCustomInstruments[instType];
                        }
                        
                        data.instructions.push_back(inst);
                    }

                    currentBeat += durBeats;
                }
            }
        }
        trackIdx++;
    }

    // Sort by beat
    std::sort(data.instructions.begin(), data.instructions.end(), [](const Instruction& a, const Instruction& b) {
        return a.beat < b.beat;
    });

    return data;
}

} // namespace vibc
