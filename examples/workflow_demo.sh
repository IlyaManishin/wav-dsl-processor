#!/usr/bin/env bash
set -euo pipefail

examples_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
binary="${1:-"${examples_dir}/../build/bin/sound_processor"}"
if [[ ! -x "$binary" ]]; then
    printf 'Executable unavailable at %s. Build it or pass its path.\n' "$binary" >&2
    exit 1
fi
binary="$(cd "$(dirname "$binary")" && pwd)/$(basename "$binary")"

working_dir="$(mktemp -d)"
trap 'rm -rf -- "$working_dir"' EXIT
cd "$working_dir"

python3 "$examples_dir/generate_tone.py" tone.wav
"$binary" create cli.wav
"$binary" mix cli.wav 0 tone.wav 0 0.25
"$binary" effect distortion cli.wav 0 0.25
"$binary" info cli.wav
printf '\n\n'

"$binary" config "$examples_dir/mix_audio.dsl" mix.log
cat mix.log
"$binary" info mixed.wav
printf '\n\n'
"$binary" config "$examples_dir/apply_effects.dsl"
"$binary" info processed.wav
printf '\n'
