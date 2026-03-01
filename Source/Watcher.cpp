#include "Watcher.h"
#include "Config.h"

namespace vibc
{

Watcher::Watcher(const juce::File& fileToWatch)
    : juce::InterprocessConnection(false), // Run IPC on background thread
      juce::Thread("Watcher Thread"),
      file(fileToWatch)
{
    lastModTime = file.getLastModificationTime();
}

Watcher::~Watcher()
{
    stopThread(vibc::Config::kWatcherStopTimeoutMs);
    disconnect();
}

void Watcher::connectionMade() { std::cout << "Connected to VM Server.\n"; }
void Watcher::connectionLost() { std::cout << "Lost connection to VM Server.\n"; }
void Watcher::messageReceived(const juce::MemoryBlock&) {}

void Watcher::startWatching()
{
    if (connectToSocket("localhost", vibc::Config::kDefaultPort, vibc::Config::kConnectionTimeoutMs))
    {
        std::cout << "Watching file: " << file.getFullPathName() << "\n";
        sendUpdate(); // Send initial version
        startThread(); // Start the background thread
    }
    else
    {
        std::cerr << "Error: Could not connect to VM Server on localhost:" << vibc::Config::kDefaultPort << ". Make sure 'vibc server' is running.\n";
    }
}

void Watcher::run()
{
    while (!threadShouldExit())
    {
        auto currentModTime = file.getLastModificationTime();
        if (currentModTime > lastModTime)
        {
            lastModTime = currentModTime;
            std::cout << "Watcher: Change detected in " << file.getFileName() << "\n";
            sendUpdate();
        }
        
        wait(vibc::Config::kWatcherPollIntervalMs);
    }
}

void Watcher::sendUpdate()
{
    juce::String source = file.loadFileAsString();
    if (source.isNotEmpty())
    {
        std::cout << "Watcher: Sending " << source.length() << " bytes to server...\n";
        juce::MemoryBlock mb;
        mb.append(source.toRawUTF8(), source.getNumBytesAsUTF8());
        if (sendMessage(mb))
            std::cout << "Watcher: Message sent successfully.\n";
        else
            std::cout << "Watcher: Failed to send message.\n";
    }
}

} // namespace vibc
