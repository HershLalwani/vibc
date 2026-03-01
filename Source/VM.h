#pragma once
#include <JuceHeader.h>
#include "Instruction.h"
#include "Config.h"
#include <atomic>
#include <memory>

namespace vibc
{

class VirtualMachine : public juce::AudioSource
{
public:
    VirtualMachine();
    ~VirtualMachine() override;

    void setProgram(const ProgramData& data);
    void setPlaying(bool play);
    bool isPlaying() const { return playing; }
    
    // AudioSource overrides
    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void releaseResources() override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;

private:
    struct Voice
    {
        double frequency;
        double durationSamples;
        double ageSamples;
        juce::String instrumentType;
        int midiNote;
        std::shared_ptr<const CustomInstrument> customInst;
        bool active = false;
        float lastNoise = 0.0f;
        
        void render(juce::AudioBuffer<float>& buffer, int startSample, int numSamples, double sampleRate);
    };

    void processInstructions(double startBeat, double endBeat);

    std::atomic<ProgramData*> pendingProgram{nullptr};
    std::unique_ptr<ProgramData> activeProgram;
    
    double sampleRate = Config::kSampleRate;
    double tempo = 120.0;
    double currentBeat = 0.0;
    std::atomic<bool> playing{false};
    
    size_t nextInstructionIndex = 0;
    std::vector<Voice> voices;
    static constexpr int maxVoices = 32;
};

} // namespace vibc
