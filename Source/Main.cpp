#include <JuceHeader.h>
#include <iostream>
#include "Lexer.h"
#include "Parser.h"
#include "MidiGenerator.h"
#include "AudioGenerator.h"

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;

    juce::StringArray args (argv, argc);
    args.remove (0);

    if (args.isEmpty())
    {
        std::cout << "Vibc Compiler (C++ Port)\n"
                  << "Usage: vibccompiler <input_file.vibc> [-o <output_directory>]\n";
        return 1;
    }

    juce::File inputFile (args[0]);

    juce::File outputDir = inputFile.getParentDirectory();
    
    // Parse arguments for -o <output_dir>
    for (int i = 1; i < args.size(); ++i)
    {
        if (args[i] == "-o" && i + 1 < args.size())
        {
            juce::String outPath = args[i + 1];
            outputDir = juce::File::getCurrentWorkingDirectory().getChildFile(outPath);
            if (!outputDir.exists())
            {
                outputDir.createDirectory();
            }
            i++; // skip next arg
        }
    }

    if (! inputFile.existsAsFile())
    {
        std::cerr << "Error: The file '" << inputFile.getFullPathName() << "' does not exist.\n";
        return 1;
    }

    std::cout << "Compiling: " << inputFile.getFileName() << "...\n";

    juce::String fileContents = inputFile.loadFileAsString();
    if (fileContents.isEmpty())
    {
        std::cerr << "Warning: The file is empty.\n";
        return 0;
    }

    try
    {
        // 1. Lexical Analysis
        vibc::Lexer lexer(fileContents);
        auto tokens = lexer.tokenize();
        std::cout << "Lexer completed. Tokens generated: " << tokens.size() << "\n";

        // 2. Parsing
        vibc::Parser parser(tokens);
        auto program = parser.parse();
        std::cout << "Parser completed. AST built.\n";

        // 3. Code Generation (MIDI)
        juce::String baseName = inputFile.getFileNameWithoutExtension();
        juce::File outputMidiFile = outputDir.getChildFile(baseName + ".mid");
        
        vibc::MidiGenerator midiGenerator;
        if (midiGenerator.generate(program.get(), outputMidiFile))
        {
            std::cout << "MIDI file successfully generated: " << outputMidiFile.getFullPathName() << "\n";
        }
        else
        {
            std::cerr << "Failed to generate MIDI file.\n";
            return 1;
        }

        // 4. Code Generation (Audio)
        juce::File outputWavFile = outputDir.getChildFile(baseName + ".wav");
        std::cout << "Synthesizing audio...\n";
        
        vibc::AudioGenerator audioGenerator;
        if (audioGenerator.generate(program.get(), outputWavFile))
        {
            std::cout << "WAV file successfully generated: " << outputWavFile.getFullPathName() << "\n";
            
            // Optional: call ffmpeg here via juce::ChildProcess if we wanted, 
            // but just WAV is fine for compiler core feature.
        }
        else
        {
            std::cerr << "Failed to generate WAV file.\n";
        }
    }
    catch (const vibc::ParseError& e)
    {
        std::cerr << "Parse Error at line " << e.line << ", col " << e.column << ": " << e.what() << "\n";
        return 1;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Compilation Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
