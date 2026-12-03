# Examples

Generate a one-second PCM input from the repository root.

```sh
python3 examples/generate_tone.py tone.wav
```

- [mix_audio.dsl](mix_audio.dsl) assembles two quarter-second excerpts into one output.
- [apply_effects.dsl](apply_effects.dsl) applies bass filtering to a half-second excerpt.
- [workflow_demo.sh](workflow_demo.sh) generates input and runs CLI and DSL commands in a temporary directory.

```sh
./build/bin/sound_processor config examples/mix_audio.dsl
./build/bin/sound_processor config examples/apply_effects.dsl
./examples/workflow_demo.sh ./build/bin/sound_processor
```

The first two commands resolve WAV paths from the current directory and write `mixed.wav` and `processed.wav` there.
