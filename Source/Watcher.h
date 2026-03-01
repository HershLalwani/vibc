#pragma once
#include <JuceHeader.h>

namespace vibc
{

class Watcher : public juce::InterprocessConnection, public juce::Thread
{
public:
    Watcher(const juce::File& fileToWatch);
    ~Watcher() override;

    void connectionMade() override;
    void connectionLost() override;
    void messageReceived(const juce::MemoryBlock& message) override;

    void startWatching();
    void run() override; // Thread loop

private:
    void sendUpdate();

    juce::File file;
    juce::Time lastModTime;
};

} // namespace vibc
