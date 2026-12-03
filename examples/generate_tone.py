"""Generate one second of stereo 16-bit PCM for the example scripts."""

import argparse
import math
import struct
import wave


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", help="Path to the generated WAV file")
    args = parser.parse_args()
    sample_rate = 44100
    frames = bytearray()
    for frame in range(sample_rate):
        time = frame / sample_rate
        sample = round(10000 * math.sin(math.tau * 220 * time))
        frames.extend(struct.pack("<hh", sample, sample))
    with wave.open(args.output, "wb") as output:
        output.setparams((2, 2, sample_rate, 0, "NONE", "not compressed"))
        output.writeframes(frames)


if __name__ == "__main__":
    main()
