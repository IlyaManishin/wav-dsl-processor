if exists("tone.wav"):
    source = open_wav("tone.wav")
    output = create_wav("mixed.wav")
    first = source.get_interval(0, 0.25)
    second = source.get_interval(0.5, 0.75)
    output.write_interval(first, 0, False)
    output.write_interval(second, 0.25, False)
    print("Wrote mixed.wav")
else:
    print("Generate tone.wav before running this script.")
