# Examples

Sample scripts and workflow for `sound_processor`.

---

## Files

- [**`mix_audio.dsl`**](mix_audio.dsl) — opens files, extracts an interval, and mixes it into a new WAV file.
- [**`apply_effects.dsl`**](apply_effects.dsl) — applies audio effects (`bass`, `raise_high`, `distortion`).
- [**`workflow_demo.sh`**](workflow_demo.sh) — demo bash script running basic CLI commands and DSL scripts.

---

## How to Run

Run the commands below from the repository root. See the [build instructions](../README.md#building-and-testing) for the WAV inputs.

Build the project first:

```bash
cmake -B build -S . && cmake --build build
```

Run a DSL script:

```bash
./build/bin/sound_processor config examples/mix_audio.dsl
```

Or run the full demo script:

```bash
./examples/workflow_demo.sh
```
