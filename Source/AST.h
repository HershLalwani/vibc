#pragma once

#include <JuceHeader.h>
#include <vector>
#include <memory>
#include <string>

namespace vibc
{

struct ASTNode
{
    virtual ~ASTNode() = default;
};

struct ImportStmt : public ASTNode
{
    juce::String instrumentType;
    juce::String sourceFile;
    juce::String alias;
    bool isCustom = false;
};

struct HeaderStmt : public ASTNode
{
    juce::String title = "Untitled";
    int tempo = 120;
};

struct Pitch
{
    juce::String name; // e.g., "C3", "Kick", "Eb4"
    int semitoneOffset = 0;
};

struct Note : public ASTNode
{
    std::vector<Pitch> pitches; // 1 for single note, >1 for chords
    juce::String duration;      // e.g., "q", "e", "w"
};

struct PlayStmt : public ASTNode
{
    std::vector<Note> notes;
    int repeats = 1;
    int measureStart = 1;
    int measureEnd = 1;
    
    std::vector<Note> expandSequence() const
    {
        std::vector<Note> sequence;
        sequence.reserve(notes.size() * repeats);
        for (int r = 0; r < repeats; ++r)
        {
            for (const auto& n : notes)
            {
                sequence.push_back(n);
            }
        }
        return sequence;
    }
};

struct TrackStmt : public ASTNode
{
    juce::String alias;
    int timeSigNumerator = 4;
    int timeSigDenominator = 4;
    juce::String keySignature;
    std::vector<std::unique_ptr<PlayStmt>> statements;
};

struct Program : public ASTNode
{
    std::vector<std::unique_ptr<ImportStmt>> imports;
    std::unique_ptr<HeaderStmt> header;
    std::vector<std::unique_ptr<TrackStmt>> tracks;
};

} // namespace vibc
