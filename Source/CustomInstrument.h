#pragma once
#include <JuceHeader.h>
#include <map>

namespace vibc
{

struct CustomInstrument
{
    juce::String name;
    juce::String waveform = "sine"; // "sine", "sawtooth", "square", "triangle"
    double attack = 0.05;
    double decay = 0.1;
    double sustain = 0.7;
    double release = 0.1;
    bool isValid = false;
};

struct CustomInstrumentBank
{
    std::map<juce::String, CustomInstrument> instruments;

    void loadFromFile(const juce::File& file)
    {
        if (!file.existsAsFile()) return;
        
        juce::StringArray lines;
        file.readLines(lines);

        CustomInstrument currentInst;
        bool inBlock = false;

        for (auto line : lines)
        {
            line = line.trim();
            if (line.isEmpty() || line.startsWith("//")) continue;

            if (!inBlock && line.startsWithIgnoreCase("instrument "))
            {
                juce::String namePart = line.substring(11).trim();
                if (namePart.endsWith("{")) namePart = namePart.dropLastCharacters(1).trim();
                currentInst = CustomInstrument();
                currentInst.name = namePart;
                inBlock = true;
                continue;
            }

            if (inBlock && line == "{") continue;

            if (inBlock && line.startsWith("}"))
            {
                currentInst.isValid = true;
                instruments[currentInst.name] = currentInst;
                inBlock = false;
                continue;
            }

            if (inBlock)
            {
                juce::StringArray tokens;
                if (line.contains(":")) {
                    tokens.addTokens(line, ":", "\"");
                } else {
                    tokens.addTokens(line, " ", "\"");
                }
                
                if (tokens.size() >= 2)
                {
                    juce::String key = tokens[0].trim().toLowerCase();
                    juce::String val = tokens[1].trim().removeCharacters("\"").removeCharacters(";");

                    if (key == "waveform" || key == "type")
                        currentInst.waveform = val.toLowerCase();
                    else if (key == "attack")
                        currentInst.attack = val.getDoubleValue();
                    else if (key == "decay")
                        currentInst.decay = val.getDoubleValue();
                    else if (key == "sustain")
                        currentInst.sustain = val.getDoubleValue();
                    else if (key == "release")
                        currentInst.release = val.getDoubleValue();
                }
            }
        }
    }
};

} // namespace vibc
