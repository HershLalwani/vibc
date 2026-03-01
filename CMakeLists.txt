cmake_minimum_required(VERSION 3.20)
project(VibcCompiler VERSION 1.0.0)

# We'll use FetchContent to pull JUCE directly from GitHub.
# This makes it easy to set up without managing external dependencies manually.
include(FetchContent)
FetchContent_Declare(
    juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
)
FetchContent_MakeAvailable(juce)

# Create a console application (suitable for a compiler/CLI tool)
juce_add_console_app(VibcCompiler
    PRODUCT_NAME "Vibc Compiler"
    VERSION 1.0.0
)

# Add our source files
target_sources(VibcCompiler
    PRIVATE
        Source/Main.cpp
        Source/Lexer.cpp
        Source/Parser.cpp
        Source/MidiGenerator.cpp
        Source/AudioGenerator.cpp
        Source/MusicTheory.cpp
        Source/Synthesizer.cpp
        Source/Compiler.cpp
        Source/VM.cpp
        Source/LiveServer.cpp
        Source/Watcher.cpp
)

# Link against the necessary JUCE modules for a typical compiler
target_link_libraries(VibcCompiler
    PRIVATE
        juce::juce_core
        juce::juce_events
        juce::juce_data_structures
        # Add audio formats/basics if the compiler outputs audio/MIDI directly
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_audio_devices
        juce::juce_audio_utils
)

# Set the C++ standard to at least C++20 for modern features
target_compile_features(VibcCompiler PUBLIC cxx_std_20)

# Generate a JuceHeader.h
juce_generate_juce_header(VibcCompiler)
