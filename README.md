# WAV DSL Processor

[![Build and test](https://github.com/IlyaManishin/wav-dsl-processor/actions/workflows/ci.yml/badge.svg)](https://github.com/IlyaManishin/wav-dsl-processor/actions/workflows/ci.yml)

WAV DSL Processor edits PCM WAV files from the command line. Use its small scripting language to run several edits together.

## What it can do

- **Edit WAV files.** Create files, check their format and duration, and copy, overwrite, or insert clips.
- **Apply effects.** Choose bass boost, strong bass boost, high-frequency boost, or soft-clipping distortion.
- **Script your edits.** Use variables, numbers, strings, booleans, function and method calls, and nested `if/else` blocks.

The processor supports 8-, 16-, 24-, and 32-bit PCM WAV. Files must have the same sample rate, channel count, and bit depth to copy clips between them. Writing past the end of a file fills the gap with silence.

## DSL example

This script takes the first half-second of `tone.wav`, boosts the bass, and saves the clip as `processed.wav`. [Full example](examples/apply_effects.dsl)

```python
if exists("tone.wav"):
    source = open_wav("tone.wav")
    output = create_wav("processed.wav")
    start = time("0:0:0")
    clip = source.get_interval(start, 0.5)
    clip.set_effect("bass")
    output.write_interval(clip, start, False)
    print("Wrote processed.wav")
else:
    print("Generate tone.wav before running this script.")
```

- Indent four spaces for each block level.
- Use seconds for audio positions. `time()` converts an `H:M:S` string to seconds.
- Pass `False` to `write_interval` to overwrite audio or `True` to insert it.
- Both `distortion` and the original `distorsion` spelling work in scripts.

## Build and run

You need CMake 3.20 or newer, a C11 compiler, and a C++20 compiler. Run these commands from the repository root with Ninja or Unix Makefiles.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/bin/sound_processor --help
```

### Run the example

Generate a tone with Python 3, then run the script.

```sh
python3 examples/generate_tone.py tone.wav
./build/bin/sound_processor config examples/apply_effects.dsl
./build/bin/sound_processor info processed.wav
```

The output is a half-second WAV. The CLI and DSL create stereo, 16-bit files at 44.1 kHz by default.

Script output goes to the terminal or to a log file passed after the script path. Errors go to stderr, and the CLI returns a nonzero exit code. [More examples](examples/)

## How it works

```text
DSL script → C lexer → C++ parser → AST → Interpreter → WAV engine
```

1. The lexer reads the script and keeps track of indentation and source positions.
2. The recursive-descent parser turns tokens into an abstract syntax tree (AST).
3. The interpreter walks the tree, reads and sets variables, and calls built-in functions.

The `config` command runs a script. Commands such as `info` and `mix` use the WAV engine directly.

The engine checks RIFF chunks, moves sample frames, and applies effects in blocks. It keeps metadata chunks when editing a file in place.

The `sound_processor_core` library exposes the WAV and script APIs. The `sound_processor` executable adds the command-line interface. [Public headers](include/)

## Tests

```sh
ctest --test-dir build --output-on-failure
```

The tests generate their own WAV files. They check copy and insert operations, effects at the sample level, WAV validation and metadata, parser and CLI errors, and a full script from input WAV to output WAV.

CMake uses an installed GoogleTest package or downloads a pinned release. Set `-DBUILD_TESTING=OFF` to build the core and CLI without GoogleTest.
