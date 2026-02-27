#include "MidiGenerator.h"
#include <iostream>
#include <regex>

namespace vibc
{

MidiGenerator::MidiGenerator()
{
    // Initialize key signatures
    keySignatures["Cmaj"] = {}; keySignatures["Amin"] = {};
    keySignatures["Gmaj"] = {{"F", "#"}}; keySignatures["Emin"] = {{"F", "#"}};
    keySignatures["Dmaj"] = {{"F", "#"}, {"C", "#"}}; keySignatures["Bmin"] = {{"F", "#"}, {"C", "#"}};
    keySignatures["Amaj"] = {{"F", "#"}, {"C", "#"}, {"G", "#"}}; keySignatures["F#min"] = {{"F", "#"}, {"C", "#"}, {"G", "#"}};
    keySignatures["Emaj"] = {{"F", "#"}, {"C", "#"}, {"G", "#"}, {"D", "#"}}; keySignatures["C#min"] = {{"F", "#"}, {"C", "#"}, {"G", "#"}, {"D", "#"}};
    keySignatures["Bmaj"] = {{"F", "#"}, {"C", "#"}, {"G", "#"}, {"D", "#"}, {"A", "#"}}; keySignatures["G#min"] = {{"F", "#"}, {"C", "#"}, {"G", "#"}, {"D", "#"}, {"A", "#"}};
    keySignatures["F#maj"] = {{"F", "#"}, {"C", "#"}, {"G", "#"}, {"D", "#"}, {"A", "#"}, {"E", "#"}}; keySignatures["D#min"] = {{"F", "#"}, {"C", "#"}, {"G", "#"}, {"D", "#"}, {"A", "#"}, {"E", "#"}};
    keySignatures["C#maj"] = {{"F", "#"}, {"C", "#"}, {"G", "#"}, {"D", "#"}, {"A", "#"}, {"E", "#"}, {"B", "#"}}; keySignatures["A#min"] = {{"F", "#"}, {"C", "#"}, {"G", "#"}, {"D", "#"}, {"A", "#"}, {"E", "#"}, {"B", "#"}};
    keySignatures["Fmaj"] = {{"B", "b"}}; keySignatures["Dmin"] = {{"B", "b"}};
    keySignatures["Bbmaj"] = {{"B", "b"}, {"E", "b"}}; keySignatures["Gmin"] = {{"B", "b"}, {"E", "b"}};
    keySignatures["Ebmaj"] = {{"B", "b"}, {"E", "b"}, {"A", "b"}}; keySignatures["Cmin"] = {{"B", "b"}, {"E", "b"}, {"A", "b"}};
    keySignatures["Abmaj"] = {{"B", "b"}, {"E", "b"}, {"A", "b"}, {"D", "b"}}; keySignatures["Fmin"] = {{"B", "b"}, {"E", "b"}, {"A", "b"}, {"D", "b"}};
    keySignatures["Dbmaj"] = {{"B", "b"}, {"E", "b"}, {"A", "b"}, {"D", "b"}, {"G", "b"}}; keySignatures["Bbmin"] = {{"B", "b"}, {"E", "b"}, {"A", "b"}, {"D", "b"}, {"G", "b"}};
    keySignatures["Gbmaj"] = {{"B", "b"}, {"E", "b"}, {"A", "b"}, {"D", "b"}, {"G", "b"}, {"C", "b"}}; keySignatures["Ebmin"] = {{"B", "b"}, {"E", "b"}, {"A", "b"}, {"D", "b"}, {"G", "b"}, {"C", "b"}};
    keySignatures["Cbmaj"] = {{"B", "b"}, {"E", "b"}, {"A", "b"}, {"D", "b"}, {"G", "b"}, {"C", "b"}, {"F", "b"}}; keySignatures["Abmin"] = {{"B", "b"}, {"E", "b"}, {"A", "b"}, {"D", "b"}, {"G", "b"}, {"C", "b"}, {"F", "b"}};

    // Initialize drum map
    drumMap["Kick"] = 36;
    drumMap["Snare"] = 38;
    drumMap["CHat"] = 42;
    drumMap["OHat"] = 46;
    drumMap["Clap"] = 39;
    drumMap["Tom"] = 45;

    // Initialize programs
    programMap["GrandPiano"] = 0;
    programMap["ElectricPiano1"] = 4;
    programMap["AcousticBass"] = 32;
    programMap["StringEnsemble1"] = 48;
    programMap["SynthStrings1"] = 50;
    programMap["Drums"] = 0; // Handled specially by channel 10
    // (Add more as needed or keep it simple for now, standard GM mapping applies)
}

int MidiGenerator::getProgramForInstrument(const juce::String& instrument)
{
    if (programMap.find(instrument) != programMap.end())
        return programMap[instrument];
    return 0; // Default to Grand Piano
}

double MidiGenerator::parseDuration(const juce::String& d)
{
    if (d == "s") return 0.25;
    if (d == "e") return 0.5;
    if (d == "q") return 1.0;
    if (d == "h") return 2.0;
    if (d == "w") return 4.0;
    return 1.0;
}

int MidiGenerator::noteToMidi(const juce::String& noteName, const juce::String& keySignature)
{
    if (drumMap.find(noteName) != drumMap.end())
    {
        return drumMap[noteName];
    }

    std::string s = noteName.toStdString();
    std::regex r("([A-G])([#bn]?)(\\d+)");
    std::smatch match;
    
    if (!std::regex_match(s, match, r))
    {
        std::cerr << "Warning: Invalid note name: " << s << "\n";
        return 60; // Middle C fallback
    }

    juce::String baseNote = juce::String(match[1].str());
    juce::String accidental = juce::String(match[2].str());
    int octave = std::stoi(match[3].str());

    auto& sigDict = keySignatures[keySignature];

    if (accidental.isEmpty())
    {
        if (sigDict.find(baseNote) != sigDict.end())
        {
            accidental = sigDict[baseNote];
        }
    }

    if (accidental == "n")
    {
        accidental = "";
    }

    std::map<juce::String, int> baseNotes = {
        {"C", 0}, {"D", 2}, {"E", 4}, {"F", 5}, {"G", 7}, {"A", 9}, {"B", 11}
    };

    int midiVal = baseNotes[baseNote] + (octave + 1) * 12;

    if (accidental == "#") midiVal += 1;
    else if (accidental == "b") midiVal -= 1;

    return midiVal;
}

bool MidiGenerator::generate(const Program* program, const juce::File& outputFile)
{
    if (!program) return false;

    juce::MidiFile midiFile;
    int tempo = program->header ? program->header->tempo : 120;
    
    // Track 0 for tempo/meta
    juce::MidiMessageSequence metaTrack;
    auto tempoMsg = juce::MidiMessage::tempoMetaEvent((int)(60000000.0 / tempo));
    tempoMsg.setTimeStamp(0.0);
    metaTrack.addEvent(tempoMsg);
    
    // Add track name
    juce::String title = program->header ? program->header->title : "Untitled";
    auto titleMsg = juce::MidiMessage::textMetaEvent(3, title);
    titleMsg.setTimeStamp(0.0);
    metaTrack.addEvent(titleMsg);

    midiFile.addTrack(metaTrack);

    std::map<juce::String, juce::String> aliases;
    for (const auto& imp : program->imports)
    {
        aliases[imp->alias] = imp->instrumentType;
    }

    int trackIdx = 1;
    for (const auto& track : program->tracks)
    {
        juce::MidiMessageSequence seq;
        
        juce::String instType = "GrandPiano";
        if (aliases.find(track->alias) != aliases.end())
        {
            instType = aliases[track->alias];
        }

        bool isDrum = (instType == "Drums");
        int channel = isDrum ? 10 : ((trackIdx - 1) % 15 + 1);
        if (!isDrum && channel == 10) channel = 11;

        auto trackNameMsg = juce::MidiMessage::textMetaEvent(3, title + " - " + instType);
        trackNameMsg.setTimeStamp(0.0);
        seq.addEvent(trackNameMsg);

        int prog = getProgramForInstrument(instType);
        auto pcMsg = juce::MidiMessage::programChange(channel, prog);
        pcMsg.setTimeStamp(0.0);
        seq.addEvent(pcMsg);

        // Process statements
        for (const auto& stmt : track->statements)
        {
            std::vector<Note> sequence;
            for (int r = 0; r < stmt->repeats; ++r)
            {
                for (const auto& note : stmt->notes)
                {
                    sequence.push_back(note);
                }
            }

            for (int measure = stmt->measureStart; measure <= stmt->measureEnd; ++measure)
            {
                double startBeat = (measure - 1) * track->timeSigNumerator;
                double currentBeat = startBeat;

                for (const auto& note : sequence)
                {
                    double duration = parseDuration(note.duration);

                    for (const auto& pitch : note.pitches)
                    {
                        int midiNote = noteToMidi(pitch.name, track->keySignature) + pitch.semitoneOffset;

                        auto noteOn = juce::MidiMessage::noteOn(channel, midiNote, 1.0f);
                        noteOn.setTimeStamp(currentBeat * 960.0);
                        
                        auto noteOff = juce::MidiMessage::noteOff(channel, midiNote, 0.0f);
                        noteOff.setTimeStamp((currentBeat + duration) * 960.0);

                        seq.addEvent(noteOn);
                        seq.addEvent(noteOff);
                    }

                    currentBeat += duration;
                }
            }
        }

        seq.updateMatchedPairs();
        midiFile.addTrack(seq);
        trackIdx++;
    }

    midiFile.setTicksPerQuarterNote(960);
    
    juce::FileOutputStream fos(outputFile);
    if (fos.openedOk())
    {
        midiFile.writeTo(fos);
        return true;
    }

    return false;
}

} // namespace vibc
