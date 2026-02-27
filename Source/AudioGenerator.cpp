#include "AudioGenerator.h"
#include <iostream>
#include <regex>
#include <cmath>
#include <random>

namespace vibc
{

AudioGenerator::AudioGenerator()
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
}

double AudioGenerator::parseDuration(const juce::String& d)
{
    if (d == "s") return 0.25;
    if (d == "e") return 0.5;
    if (d == "q") return 1.0;
    if (d == "h") return 2.0;
    if (d == "w") return 4.0;
    return 1.0;
}

int AudioGenerator::noteToMidi(const juce::String& noteName, const juce::String& keySignature)
{
    if (drumMap.find(noteName) != drumMap.end())
        return drumMap[noteName];

    std::string s = noteName.toStdString();
    std::regex r("([A-G])([#bn]?)(\\d+)");
    std::smatch match;
    
    if (!std::regex_match(s, match, r))
        return 60;

    juce::String baseNote = juce::String(match[1].str());
    juce::String accidental = juce::String(match[2].str());
    int octave = std::stoi(match[3].str());

    auto& sigDict = keySignatures[keySignature];

    if (accidental.isEmpty())
    {
        if (sigDict.find(baseNote) != sigDict.end())
            accidental = sigDict[baseNote];
    }

    if (accidental == "n") accidental = "";

    std::map<juce::String, int> baseNotes = {
        {"C", 0}, {"D", 2}, {"E", 4}, {"F", 5}, {"G", 7}, {"A", 9}, {"B", 11}
    };

    int midiVal = baseNotes[baseNote] + (octave + 1) * 12;
    if (accidental == "#") midiVal += 1;
    else if (accidental == "b") midiVal -= 1;

    return midiVal;
}

void AudioGenerator::applyADSR(juce::AudioBuffer<float>& buffer, double aSec, double dSec, float sLevel, double rSec, double durationSec)
{
    int numSamples = buffer.getNumSamples();
    int aSamp = (int)(aSec * sampleRate);
    int dSamp = (int)(dSec * sampleRate);
    int rSamp = (int)(rSec * sampleRate);
    
    auto* ptr = buffer.getWritePointer(0);

    for (int i = 0; i < numSamples; ++i)
    {
        float env = 1.0f;
        
        if (i < aSamp && aSamp > 0)
        {
            env = (float)i / aSamp;
        }
        else if (i < aSamp + dSamp && dSamp > 0)
        {
            float prog = (float)(i - aSamp) / dSamp;
            env = 1.0f - prog * (1.0f - sLevel);
        }
        else
        {
            int susEnd = numSamples - rSamp;
            if (i < susEnd)
            {
                env = sLevel;
            }
            else if (rSamp > 0)
            {
                float prog = (float)(i - susEnd) / rSamp;
                env = sLevel * (1.0f - prog);
            }
        }
        
        ptr[i] *= env;
    }
}

void AudioGenerator::generateTone(juce::AudioBuffer<float>& buffer, double frequency, double durationSec, const juce::String& instrumentType, int midiNote, const CustomInstrument* customInst)
{
    int numSamples = buffer.getNumSamples();
    auto* ptr = buffer.getWritePointer(0);
    
    std::mt19937 rng(42);
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);

    double a = 0.05, d = 0.1, s = 0.7, r = 0.1;

    if (customInst)
    {
        a = customInst->attack;
        d = customInst->decay;
        s = customInst->sustain;
        r = customInst->release;
        
        for (int i = 0; i < numSamples; ++i) {
            double t = i / sampleRate;
            double w = 0;
            if (customInst->waveform == "sawtooth") {
                w = 2.0 * (t * frequency - std::floor(t * frequency + 0.5));
            } else if (customInst->waveform == "square") {
                w = (std::sin(2.0 * juce::MathConstants<double>::pi * frequency * t) > 0) ? 1.0 : -1.0;
            } else if (customInst->waveform == "triangle") {
                w = 2.0 * std::abs(2.0 * (t * frequency - std::floor(t * frequency + 0.5))) - 1.0;
            } else {
                w = std::sin(2.0 * juce::MathConstants<double>::pi * frequency * t);
            }
            ptr[i] = (float)w;
        }
    }
    else if (instrumentType.containsIgnoreCase("Drum"))
    {
        if (midiNote == 36) // Kick
        {
            a = 0.005; d = 0.1; s = 0.0; r = 0.0;
            for (int i = 0; i < numSamples; ++i) {
                double t = i / sampleRate;
                double pitch_env = std::exp(-t * 20.0);
                ptr[i] = std::sin(2.0 * juce::MathConstants<double>::pi * frequency * t * (1.0 + 2.0 * pitch_env));
            }
        }
        else if (midiNote == 38 || midiNote == 39) // Snare/Clap
        {
            a = 0.005; d = 0.15; s = 0.0; r = 0.0;
            for (int i = 0; i < numSamples; ++i) {
                double t = i / sampleRate;
                double tone = std::sin(2.0 * juce::MathConstants<double>::pi * frequency * t);
                double noise = dist(rng);
                ptr[i] = (float)((tone * 0.3) + (noise * 0.7));
            }
        }
        else if (midiNote == 42 || midiNote == 46) // HiHat
        {
            a = 0.005; d = (midiNote == 42) ? 0.05 : 0.2; s = 0.0; r = 0.0;
            float lastNoise = 0;
            for (int i = 0; i < numSamples; ++i) {
                float noise = dist(rng);
                ptr[i] = noise - lastNoise; // diff
                lastNoise = noise;
            }
        }
        else
        {
            a = 0.01; d = 0.1; s = 0.0; r = 0.0;
            for (int i = 0; i < numSamples; ++i) {
                double t = i / sampleRate;
                double val = 0;
                for (int n = 1; n < 4; n+=2)
                    val += (1.0/n) * std::sin(2.0 * juce::MathConstants<double>::pi * frequency * n * t);
                ptr[i] = (float)val;
            }
        }
    }
    else if (instrumentType.containsIgnoreCase("Piano") || instrumentType.containsIgnoreCase("Harpsichord"))
    {
        a = 0.01; d = 0.1; s = 0.4; r = 0.2;
        for (int i = 0; i < numSamples; ++i) {
            double t = i / sampleRate;
            double w = std::sin(2.0 * juce::MathConstants<double>::pi * frequency * t) +
                       0.5 * std::sin(2.0 * juce::MathConstants<double>::pi * frequency * 2 * t) +
                       0.25 * std::sin(2.0 * juce::MathConstants<double>::pi * frequency * 3 * t) +
                       0.1 * std::sin(2.0 * juce::MathConstants<double>::pi * frequency * 4 * t);
            ptr[i] = (float)w;
        }
    }
    else if (instrumentType.containsIgnoreCase("Guitar"))
    {
        a = 0.02; d = 0.2; s = 0.2; r = 0.3;
        for (int i = 0; i < numSamples; ++i) {
            double t = i / sampleRate;
            double w = 0;
            for (int n = 1; n < 6; ++n)
                w += (1.0/n) * std::sin(2.0 * juce::MathConstants<double>::pi * frequency * n * t);
            ptr[i] = (float)w;
        }
    }
    else if (instrumentType.containsIgnoreCase("Bass"))
    {
        a = 0.05; d = 0.2; s = 0.6; r = 0.1;
        for (int i = 0; i < numSamples; ++i) {
            double t = i / sampleRate;
            double w = std::sin(2.0 * juce::MathConstants<double>::pi * frequency * t) +
                       0.5 * std::sin(2.0 * juce::MathConstants<double>::pi * frequency * 2 * t);
            ptr[i] = (float)w;
        }
    }
    else if (instrumentType.containsIgnoreCase("Strings") || instrumentType.containsIgnoreCase("Violin"))
    {
        a = 0.1; d = 0.1; s = 0.8; r = 0.2;
        for (int i = 0; i < numSamples; ++i) {
            double t = i / sampleRate;
            double w = 0;
            for (int n = 1; n < 8; ++n)
                w += (1.0/n) * std::sin(2.0 * juce::MathConstants<double>::pi * frequency * n * t);
            ptr[i] = (float)w;
        }
    }
    else
    {
        a = 0.05; d = 0.1; s = 0.7; r = 0.1;
        for (int i = 0; i < numSamples; ++i) {
            double t = i / sampleRate;
            double w = 0;
            for (int n = 1; n < 4; n+=2)
                w += (1.0/n) * std::sin(2.0 * juce::MathConstants<double>::pi * frequency * n * t);
            ptr[i] = (float)w;
        }
    }

    applyADSR(buffer, a, d, (float)s, r, durationSec);
}

struct RenderNote
{
    double startBeat;
    double freq;
    double durBeats;
    juce::String instType;
    int midiNote;
    const CustomInstrument* customInst;
};

bool AudioGenerator::generate(const Program* program, const juce::File& outputFile)
{
    if (!program) return false;

    int tempo = program->header ? program->header->tempo : 120;
    double beatDurationSec = 60.0 / tempo;

    std::map<juce::String, juce::String> aliases;
    for (const auto& imp : program->imports)
    {
        aliases[imp->alias] = imp->instrumentType;
        if (imp->isCustom)
        {
            // Try relative to the current working directory first, 
            // then fallback to looking in the input file's original directory,
            // we should not look relative to outputFile since outputFile might be in a separate out_dir.
            juce::File vibiFile = juce::File::getCurrentWorkingDirectory().getChildFile(imp->sourceFile);
            CustomInstrumentBank bank;
            bank.loadFromFile(vibiFile);
            if (bank.instruments.count(imp->instrumentType))
            {
                std::cout << "Loaded custom instrument: " << imp->instrumentType << " from " << imp->sourceFile << "\n";
                loadedCustomInstruments[imp->instrumentType] = bank.instruments[imp->instrumentType];
            }
            else
            {
                std::cerr << "Warning: Custom instrument '" << imp->instrumentType << "' not found in " << vibiFile.getFullPathName() << "\n";
            }
        }
    }

    std::vector<RenderNote> notesToRender;
    double maxBeat = 0;

    for (const auto& track : program->tracks)
    {
        juce::String instType = aliases.count(track->alias) ? aliases[track->alias] : "GrandPiano";

        for (const auto& stmt : track->statements)
        {
            std::vector<Note> sequence;
            for (int r = 0; r < stmt->repeats; ++r)
            {
                for (const auto& n : stmt->notes) sequence.push_back(n);
            }

            for (int measure = stmt->measureStart; measure <= stmt->measureEnd; ++measure)
            {
                double startBeat = (measure - 1) * track->timeSigNumerator;
                double currentBeat = startBeat;

                for (const auto& note : sequence)
                {
                    double durBeats = parseDuration(note.duration);

                    for (const auto& pitch : note.pitches)
                    {
                        int midiNote = noteToMidi(pitch.name, track->keySignature) + pitch.semitoneOffset;
                        double freq = 440.0 * std::pow(2.0, (midiNote - 69.0) / 12.0);
                        const CustomInstrument* ci = nullptr;
                        if (loadedCustomInstruments.count(instType))
                        {
                            ci = &loadedCustomInstruments[instType];
                        }
                        notesToRender.push_back({currentBeat, freq, durBeats, instType, midiNote, ci});
                    }

                    currentBeat += durBeats;
                    if (currentBeat > maxBeat) maxBeat = currentBeat;
                }
            }
        }
    }

    double totalDurationSec = (maxBeat + 1.0) * beatDurationSec;
    int totalSamples = (int)(totalDurationSec * sampleRate);
    
    juce::AudioBuffer<float> mainBuffer(1, totalSamples);
    mainBuffer.clear();

    for (const auto& rn : notesToRender)
    {
        double startSec = rn.startBeat * beatDurationSec;
        double durSec = rn.durBeats * beatDurationSec;
        
        int startSample = (int)(startSec * sampleRate);
        int toneSamples = (int)(durSec * sampleRate);
        if (toneSamples <= 0) continue;

        juce::AudioBuffer<float> toneBuffer(1, toneSamples);
        generateTone(toneBuffer, rn.freq, durSec, rn.instType, rn.midiNote, rn.customInst);

        int copySamples = std::min(toneSamples, totalSamples - startSample);
        mainBuffer.addFrom(0, startSample, toneBuffer, 0, 0, copySamples);
    }

    // Normalize
    float maxAmp = mainBuffer.getMagnitude(0, mainBuffer.getNumSamples());
    if (maxAmp > 0.0f)
    {
        mainBuffer.applyGain(0.9f / maxAmp);
    }

    // Write WAV
    outputFile.deleteFile();
    std::unique_ptr<juce::FileOutputStream> fos(outputFile.createOutputStream());
    if (!fos) return false;

    juce::WavAudioFormat wavFormat;
    std::unique_ptr<juce::AudioFormatWriter> writer(wavFormat.createWriterFor(fos.get(), sampleRate, 1, 16, {}, 0));
    
    if (writer)
    {
        fos.release(); // Writer takes ownership
        writer->writeFromAudioSampleBuffer(mainBuffer, 0, mainBuffer.getNumSamples());
        return true;
    }

    return false;
}

} // namespace vibc
