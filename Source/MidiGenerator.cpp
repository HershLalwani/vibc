#include "MidiGenerator.h"
#include "MusicTheory.h"
#include <iostream>

namespace vibc
{

MidiGenerator::MidiGenerator()
{
    // Family 1: Piano
    programMap["AcousticGrandPiano"] = 0; programMap["GrandPiano"] = 0;
    programMap["BrightAcousticPiano"] = 1; programMap["ElectricGrandPiano"] = 2;
    programMap["HonkytonkPiano"] = 3; programMap["ElectricPiano1"] = 4;
    programMap["ElectricPiano2"] = 5; programMap["Harpsichord"] = 6; programMap["Clavinet"] = 7;

    // Family 2: Chromatic Percussion
    programMap["Celesta"] = 8; programMap["Glockenspiel"] = 9;
    programMap["MusicBox"] = 10; programMap["Vibraphone"] = 11;
    programMap["Marimba"] = 12; programMap["Xylophone"] = 13;
    programMap["TubularBells"] = 14; programMap["Dulcimer"] = 15;

    // Family 3: Organ
    programMap["DrawbarOrgan"] = 16; programMap["PercussiveOrgan"] = 17;
    programMap["RockOrgan"] = 18; programMap["ChurchOrgan"] = 19;
    programMap["ReedOrgan"] = 20; programMap["Accordion"] = 21;
    programMap["Harmonica"] = 22; programMap["TangoAccordion"] = 23;

    // Family 4: Guitar
    programMap["AcousticGuitarNylon"] = 24; programMap["AcousticGuitarSteel"] = 25;
    programMap["ElectricGuitarJazz"] = 26; programMap["ElectricGuitarClean"] = 27;
    programMap["ElectricGuitarMuted"] = 28; programMap["OverdrivenGuitar"] = 29;
    programMap["DistortionGuitar"] = 30; programMap["GuitarHarmonics"] = 31;

    // Family 5: Bass
    programMap["AcousticBass"] = 32; programMap["ElectricBassFinger"] = 33;
    programMap["ElectricBassPick"] = 34; programMap["FretlessBass"] = 35;
    programMap["SlapBass1"] = 36; programMap["SlapBass2"] = 37;
    programMap["SynthBass1"] = 38; programMap["SynthBass2"] = 39;

    // Family 6: Strings
    programMap["Violin"] = 40; programMap["Viola"] = 41;
    programMap["Cello"] = 42; programMap["Contrabass"] = 43;
    programMap["TremoloStrings"] = 44; programMap["PizzicatoStrings"] = 45;
    programMap["OrchestralHarp"] = 46; programMap["Timpani"] = 47;

    // Family 7: Ensemble
    programMap["StringEnsemble1"] = 48; programMap["StringEnsemble2"] = 49;
    programMap["SynthStrings1"] = 50; programMap["SynthStrings2"] = 51;
    programMap["ChoirAahs"] = 52; programMap["VoiceOohs"] = 53;
    programMap["SynthVoice"] = 54; programMap["OrchestraHit"] = 55;

    // Family 8: Brass
    programMap["Trumpet"] = 56; programMap["Trombone"] = 57;
    programMap["Tuba"] = 58; programMap["MutedTrumpet"] = 59;
    programMap["FrenchHorn"] = 60; programMap["BrassSection"] = 61;
    programMap["SynthBrass1"] = 62; programMap["SynthBrass2"] = 63;

    // Family 9: Reed
    programMap["SopranoSax"] = 64; programMap["AltoSax"] = 65;
    programMap["TenorSax"] = 66; programMap["BaritoneSax"] = 67;
    programMap["Oboe"] = 68; programMap["EnglishHorn"] = 69;
    programMap["Bassoon"] = 70; programMap["Clarinet"] = 71;

    // Family 10: Pipe
    programMap["Piccolo"] = 72; programMap["Flute"] = 73;
    programMap["Recorder"] = 74; programMap["PanFlute"] = 75;
    programMap["BlownBottle"] = 76; programMap["Shakuhachi"] = 77;
    programMap["Whistle"] = 78; programMap["Ocarina"] = 79;

    // Family 11: Synth Lead
    programMap["Lead1Square"] = 80; programMap["Lead2Sawtooth"] = 81;
    programMap["Lead3Calliope"] = 82; programMap["Lead4Chiff"] = 83;
    programMap["Lead5Charang"] = 84; programMap["Lead6Voice"] = 85;
    programMap["Lead7Fifths"] = 86; programMap["Lead8BassLead"] = 87;

    // Family 12: Synth Pad
    programMap["Pad1NewAge"] = 88; programMap["Pad2Warm"] = 89;
    programMap["Pad3Polysynth"] = 90; programMap["Pad4Choir"] = 91;
    programMap["Pad5Bowed"] = 92; programMap["Pad6Metallic"] = 93;
    programMap["Pad7Halo"] = 94; programMap["Pad8Sweep"] = 95;

    // Family 13: Synth Effects
    programMap["FX1Rain"] = 96; programMap["FX2Soundtrack"] = 97;
    programMap["FX3Crystal"] = 98; programMap["FX4Atmosphere"] = 99;
    programMap["FX5Brightness"] = 100; programMap["FX6Goblins"] = 101;
    programMap["FX7Echoes"] = 102; programMap["FX8SciFi"] = 103;

    // Family 14: Ethnic
    programMap["Sitar"] = 104; programMap["Banjo"] = 105;
    programMap["Shamisen"] = 106; programMap["Koto"] = 107;
    programMap["Kalimba"] = 108; programMap["Bagpipe"] = 109;
    programMap["Fiddle"] = 110; programMap["Shanai"] = 111;

    // Family 15: Percussive
    programMap["TinkleBell"] = 112; programMap["Agogo"] = 113;
    programMap["SteelDrums"] = 114; programMap["Woodblock"] = 115;
    programMap["TaikoDrum"] = 116; programMap["MelodicTom"] = 117;
    programMap["SynthDrum"] = 118; programMap["ReverseCymbal"] = 119;

    // Family 16: Sound Effects
    programMap["GuitarFretNoise"] = 120; programMap["BreathNoise"] = 121;
    programMap["Seashore"] = 122; programMap["BirdTweet"] = 123;
    programMap["TelephoneRing"] = 124; programMap["Helicopter"] = 125;
    programMap["Applause"] = 126; programMap["Gunshot"] = 127;

    programMap["Drums"] = 0; // MIDI Channel 10 special handling
}

int MidiGenerator::getProgramForInstrument(const juce::String& instrument)
{
    if (programMap.find(instrument) != programMap.end())
        return programMap[instrument];
    return 0; // Default to Grand Piano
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
            auto sequence = stmt->expandSequence();

            for (int measure = stmt->measureStart; measure <= stmt->measureEnd; ++measure)
            {
                double startBeat = (measure - 1) * track->timeSigNumerator;
                double currentBeat = startBeat;

                for (const auto& note : sequence)
                {
                    double duration = MusicTheory::parseDuration(note.duration);

                    for (const auto& pitch : note.pitches)
                    {
                        int midiNote = MusicTheory::noteToMidi(pitch.name, track->keySignature) + pitch.semitoneOffset;
                        midiNote = std::clamp(midiNote, 0, 127);

                        auto noteOn = juce::MidiMessage::noteOn(channel, midiNote, 1.0f);
                        noteOn.setTimeStamp(currentBeat * MusicTheory::kTicksPerQuarterNote);

                        auto noteOff = juce::MidiMessage::noteOff(channel, midiNote, 0.0f);
                        noteOff.setTimeStamp((currentBeat + duration) * MusicTheory::kTicksPerQuarterNote);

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

    midiFile.setTicksPerQuarterNote(MusicTheory::kTicksPerQuarterNote);

    juce::FileOutputStream fos(outputFile);
    if (fos.openedOk())
    {
        midiFile.writeTo(fos);
        return true;
    }

    return false;
}

} // namespace vibc
