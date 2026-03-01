#include <JuceHeader.h>
#include <iostream>
#include <csignal>
#include <atomic>
#include "Lexer.h"
#include "Parser.h"
#include "MidiGenerator.h"
#include "AudioGenerator.h"
#include "VM.h"
#include "LiveServer.h"
#include "Watcher.h"
#include "Config.h"

static std::atomic<bool> running{true};

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;

    std::signal(SIGINT, [](int) { running = false; });

    juce::StringArray args (argv, argc);
    args.remove (0);

    if (args.isEmpty())
    {
        std::cout << "Vibc Music Compiler & Live VM\n"
                  << "Usage:\n"
                  << "  vibc compile <file.vibc> [-o <out_dir>]  (Batch compile to MIDI/WAV)\n"
                  << "  vibc server                            (Start the real-time VM server)\n"
                  << "  vibc watch <file.vibc>                 (Watch file and push to server)\n";
        return 0;
    }

    juce::String command = args[0].toLowerCase();

    if (command == "server")
    {
        std::cout << "Starting Vibc VM Server...\n";
        vibc::VirtualMachine vm;
        
        juce::AudioDeviceManager deviceManager;
        juce::AudioSourcePlayer sourcePlayer;
        
        auto error = deviceManager.initialiseWithDefaultDevices(0, 2);
        if (error.isNotEmpty())
        {
            std::cerr << "Audio error: " << error << "\n";
            return 1;
        }
        else
        {
            std::cout << "Audio device: " << deviceManager.getCurrentAudioDevice()->getName() << "\n";
            sourcePlayer.setSource(&vm);
            deviceManager.addAudioCallback(&sourcePlayer);
        }

        vibc::LiveServer server(vm);
        
        if (server.start(vibc::Config::kDefaultPort))
        {
            std::cout << "Server listening on localhost:" << vibc::Config::kDefaultPort << "\n";
            std::cout << "Press Ctrl+C to stop.\n";
            
            // Keep the server alive without relying on a GUI event loop
            while (running)
            {
                juce::Thread::sleep(vibc::Config::kMainThreadSleepMs);
            }
            
            server.stop();
            deviceManager.removeAudioCallback(&sourcePlayer);
            sourcePlayer.setSource(nullptr);
        }
        else
        {
            std::cerr << "Failed to start server on port " << vibc::Config::kDefaultPort << ".\n";
            return 1;
        }
    }
    else if (command == "watch")
    {
        if (args.size() < 2)
        {
            std::cerr << "Error: No file specified to watch.\n";
            return 1;
        }

        juce::File fileToWatch = juce::File::getCurrentWorkingDirectory().getChildFile(args[1]);
        if (!fileToWatch.existsAsFile())
        {
            std::cerr << "Error: File '" << fileToWatch.getFullPathName() << "' not found.\n";
            return 1;
        }

        std::cout << "Starting Watcher...\n";
        vibc::Watcher watcher(fileToWatch);
        watcher.startWatching();

        std::cout << "Press Ctrl+C to stop.\n";
        
        while (running)
        {
            juce::Thread::sleep(vibc::Config::kMainThreadSleepMs);
        }
    }
    else if (command == "compile" || args.size() == 1) // Default to compile if one arg or "compile" keyword
    {
        int fileIdx = (command == "compile") ? 1 : 0;
        if (args.size() <= fileIdx)
        {
            std::cerr << "Error: No input file specified.\n";
            return 1;
        }

        juce::File inputFile (args[fileIdx]);
        juce::File outputDir = inputFile.getParentDirectory();
        
        for (int i = fileIdx + 1; i < args.size(); ++i)
        {
            if (args[i] == "-o" && i + 1 < args.size())
            {
                outputDir = juce::File::getCurrentWorkingDirectory().getChildFile(args[i + 1]);
                if (!outputDir.exists()) outputDir.createDirectory();
                i++;
            }
        }

        if (!inputFile.existsAsFile())
        {
            std::cerr << "Error: The file '" << inputFile.getFullPathName() << "' does not exist.\n";
            return 1;
        }

        std::cout << "Compiling: " << inputFile.getFileName() << "...\n";
        juce::String fileContents = inputFile.loadFileAsString();

        try
        {
            vibc::Lexer lexer(fileContents);
            auto tokens = lexer.tokenize();
            vibc::Parser parser(tokens);
            auto program = parser.parse();

            juce::String baseName = inputFile.getFileNameWithoutExtension();
            
            // MIDI
            vibc::MidiGenerator midiGen;
            if (midiGen.generate(program.get(), outputDir.getChildFile(baseName + ".mid")))
                std::cout << "MIDI generated.\n";

            // Audio
            vibc::AudioGenerator audioGen;
            if (audioGen.generate(program.get(), outputDir.getChildFile(baseName + ".wav")))
                std::cout << "WAV generated.\n";
        }
        catch (const std::exception& e)
        {
            std::cerr << "Error: " << e.what() << "\n";
            return 1;
        }
    }
    else
    {
        std::cerr << "Unknown command: " << command << "\n";
        return 1;
    }

    return 0;
}
