# WAV DSL Processor

[![Build and test](https://github.com/IlyaManishin/wav-dsl-processor/actions/workflows/ci.yml/badge.svg)](https://github.com/IlyaManishin/wav-dsl-processor/actions/workflows/ci.yml)

WAV DSL Processor edits uncompressed PCM audio from a command line or an indentation-based scripting language. A C lexer feeds a C++ recursive-descent parser, and a tree-walk interpreter executes the resulting AST against the WAV engine.

## Features

- Assignments, numeric and string literals, booleans, function and method calls, and nested `if/else` blocks.
- WAV inspection and creation, interval extraction, overwrite and insertion, and silence padding.
- Bass boost, high-frequency boost, aggressive bass, and soft-clipping distortion.
- RIFF/WAVE PCM at 8, 16, 24, or 32 bits per sample. Transfers require matching sample rates, channel counts, and sample widths.
- Script output to stdout or a log file. Syntax and runtime diagnostics go to stderr with a nonzero exit status.

## Architecture

```text
CLI ── config ──> C lexer ──> recursive-descent parser ──> AST
 │                                                         │
 └─ info / create / mix / effect ──> WAV engine <── tree-walk interpreter
```

The lexer tracks indentation and source positions. The parser builds the AST for statements, calls, and arguments. The interpreter resolves variables and dispatches built-ins. The WAV engine validates RIFF chunks, moves sample frames, and applies effects in blocks. It preserves ancillary chunks when editing a file in place.

The public headers in [include/](include/) expose script execution and WAV operations through the `sound_processor_core` CMake target. The `sound_processor` executable adds argument parsing and command dispatch.

## DSL syntax and examples

[apply_effects.dsl](examples/apply_effects.dsl) opens a WAV, extracts its first half-second, applies a bass filter, and writes the frames to a fresh output file.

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

Use four spaces per block level. Times are in seconds, and `time()` also accepts an `H:M:S` string. The final argument to `write_interval` selects overwrite (`False`) or insertion (`True`). New files created by the CLI and DSL use stereo 16-bit PCM at 44.1 kHz. The DSL accepts both `distortion` and the original `distorsion` spelling.

## Build and run

Use CMake 3.20 or newer, a C11 compiler, and a C++20 compiler. CMake uses an installed GoogleTest package or downloads the pinned source archive on first configure. Set `-DBUILD_TESTING=OFF` for a dependency-free CLI build.

Run from the repository root with a single-config generator such as Ninja or Unix Makefiles.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/bin/sound_processor --help
```

Generate a short test tone with Python 3 and run the example.

```sh
python3 examples/generate_tone.py tone.wav
./build/bin/sound_processor config examples/apply_effects.dsl
./build/bin/sound_processor info processed.wav
```

See [examples/](examples/) for interval assembly and an isolated CLI and DSL demo.

## Running tests

```sh
ctest --test-dir build --output-on-failure
```

Tests cover parser diagnostics, command-line errors, RIFF validation and chunk preservation, sample-level overwrite, insertion and effects, and execution of a complete DSL script. The audio fixtures are generated during the tests.
