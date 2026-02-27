# Vibc Music Compiler

Vibc is a domain-specific programming language for composing and generating music. You write code that defines instruments, tempos, key signatures, and notation, and the Vibc compiler will translate your code into both a playable MIDI file (`.mid`) and a synthesized audio waveform file (`.wav`).

NOTE: currently custom instruments (.vibi) don't convert properly into midi code if importing into a daw.

## Prerequisites

- **CMake** (3.15 or higher)
- **A C++ Compiler** (Clang, GCC, or MSVC)
- **Git** (to fetch the JUCE framework dependency during build)

## Building the Compiler

The project uses CMake and fetches the [JUCE framework](https://juce.com/) automatically. From the root of the project, run:

```bash
# 1. Create a build directory and configure CMake
cmake -B build

# 2. Compile the project
cmake --build build -j 8
```

This will produce the `VibcCompiler` executable located at:
`build/VibcCompiler_artefacts/VibcCompiler`

## Running the Compiler

To compile a `.vibc` file into `.mid` and `.wav` formats, simply pass the file path to the compiled executable:

```bash
./build/VibcCompiler_artefacts/VibcCompiler my_song.vibc -o ./outputs/
```

This command will output `my_song.mid` and `my_song.wav` into the provided directory. (if no directory is given, it'll output into the same directory as the input file)

## Language Overview

Vibc uses a clean, block-oriented syntax. Here is a quick breakdown of its core components:

### 1. Imports
At the top of the file, you declare the instruments you want to use. You can use standard GM (General MIDI) instruments or import custom synthesizers from `.vibi` files.

```vibc
import ElectricPiano1 ep;          // Standard built-in instrument
import Drums dr;                   // Built-in drum kit
import SawLead from "synths.vibi" as LeadSynth; // Custom synth loaded from a file
```

### 2. Header
Define the global metadata for your song, such as its title and tempo (Beats Per Minute).

```vibc
header {
    title: "My Awesome Track";
    tempo: 120;
}
```

### 3. Tracks
A track represents a single instrument's sequence. It requires an alias (defined in your imports), a time signature, and a key signature.

```vibc
track LeadSynth(4/4, Cmaj) {
    // Sequences go here
}
```

### 4. Notation & Sequences
Inside a track, you define arrays of notes inside brackets `[ ]`.
- **Pitch**: e.g., `C4`, `F#3`, `Kick`, `Snare`.
- **Duration**: Suffixed with a dot (`.q` = quarter note, `.e` = eighth, `.h` = half, `.w` = whole).
- **Chords**: Grouped using angle brackets `<C4, E4, G4>.w`.

You then declare how many times a sequence should repeat using `* N`, and map it to specific measures using `.for(Start...End)`.

```vibc
track LeadSynth(4/4, Cmaj) {
    // Play a quarter-note melody 1 time on measure 1
    [C4.q, E4.q, G4.q, B4.q] * 1 .for(1);
    
    // Hold a whole-note chord on measure 2
    [<C4, E4, G4>.w] * 1 .for(2);
}

track dr(4/4, Cmaj) {
    // Loop a drum beat 4 times across measures 1 through 4
    [Kick.q, Snare.q, Kick.q, Snare.q] * 4 .for(1...4);
}
```

## Custom Instruments (`.vibi` files)

You can design your own raw waveform synthesizers and ADSR (Attack, Decay, Sustain, Release) envelopes using `.vibi` files. 

Example `synths.vibi`:
```text
instrument SawLead {
    waveform: sawtooth
    attack: 0.05
    decay: 0.1
    sustain: 0.6
    release: 0.3
}
```
Available waveforms: `sine`, `sawtooth`, `square`, `triangle`.
