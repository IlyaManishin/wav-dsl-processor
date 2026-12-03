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
