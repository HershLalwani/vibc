#include "AudioGenerator.h"
#include "MusicTheory.h"
#include "Synthesizer.h"
#include <iostream>
#include <cmath>
#include <random>

namespace vibc
{

AudioGenerator::AudioGenerator()
{
}

void AudioGenerator::applyADSR(juce::AudioBuffer<float>& buffer, double aSec, double dSec, float sLevel, double rSec, double durationSec)
{
    int numSamples = buffer.getNumSamples();
    int aSamp = (int)(aSec * sampleRate);
    int dSamp = (int)(dSec * sampleRate);
    int rSamp = (int)(rSec * sampleRate);
    int durationSamples = (int)(durationSec * sampleRate);
    
    auto* ptr = buffer.getWritePointer(0);

    for (int i = 0; i < numSamples; ++i)
    {
        float env = Synthesizer::getADSREnv(i, aSamp, dSamp, sLevel, rSamp, durationSamples);
        ptr[i] *= env;
    }
}

void AudioGenerator::generateTone(juce::AudioBuffer<float>& buffer, double frequency, double durationSec, const juce::String& instrumentType, int midiNote, const CustomInstrument* customInst)
{
    int numSamples = buffer.getNumSamples();
    auto* ptr = buffer.getWritePointer(0);
    
    std::mt19937 rng(42);
    
    double a, d, s, r;
    Synthesizer::getADSRParams(instrumentType, midiNote, customInst, a, d, s, r);

    float lastNoise = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        double t = i / sampleRate;
        double w = Synthesizer::getSample(t, frequency, instrumentType, midiNote, customInst, lastNoise, rng);
        ptr[i] = (float)w;
    }

    applyADSR(buffer, a, d, (float)s, r, durationSec);
}

namespace {
struct RenderNote
{
    double startBeat;
    double freq;
    double durBeats;
    juce::String instType;
    int midiNote;
    const CustomInstrument* customInst;
};
}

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
            juce::String path = imp->sourceFile;
            if (path.startsWithChar('/')) path = path.substring(1);
            juce::File vibiFile = juce::File::getCurrentWorkingDirectory().getChildFile(path);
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
        mainBuffer.applyGain(Config::kOfflineNormalizationTarget / maxAmp);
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
