#include "wav_fixture.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace wav_fixture
{
    namespace
    {
        void append_le(std::string &bytes, uint32_t number, unsigned width)
        {
            for (unsigned byte = 0; byte < width; ++byte)
                bytes += static_cast<char>(number >> (8 * byte));
        }

        uint32_t read_le(const std::vector<char> &bytes, size_t offset, unsigned width)
        {
            uint32_t number = 0;
            for (unsigned byte = 0; byte < width; ++byte)
                number |= uint32_t(static_cast<unsigned char>(bytes.at(offset + byte))) << (8 * byte);
            return number;
        }
    }

    void write(const std::string &path, const std::vector<int16_t> &samples,
               uint32_t rate, uint16_t channels, bool metadata)
    {
        std::string wave = "WAVEfmt ";
        append_le(wave, 16, 4);
        append_le(wave, 1, 2);
        append_le(wave, channels, 2);
        append_le(wave, rate, 4);
        append_le(wave, rate * channels * 2, 4);
        append_le(wave, channels * 2, 2);
        append_le(wave, 16, 2);

        if (metadata)
        {
            wave += "JUNK";
            append_le(wave, 3, 4);
            wave.append("abc\0", 4);
        }
        wave += "data";
        append_le(wave, static_cast<uint32_t>(2 * samples.size()), 4);
        for (const int16_t sample : samples)
            append_le(wave, static_cast<uint16_t>(sample), 2);
        if (metadata)
        {
            wave += "LIST";
            append_le(wave, 4, 4);
            wave += "INFO";
        }

        std::string bytes = "RIFF";
        append_le(bytes, static_cast<uint32_t>(wave.size()), 4);
        bytes += wave;
        std::ofstream out(path, std::ios::binary);
        if (!out.write(bytes.data(), static_cast<std::streamsize>(bytes.size())))
            throw std::runtime_error("Could not write synthetic WAV");
    }

    std::vector<char> read_bytes(const std::string &path)
    {
        std::ifstream in(path, std::ios::binary);
        if (!in)
            throw std::runtime_error("Could not open WAV fixture");
        return {std::istreambuf_iterator<char>(in), {}};
    }

    std::vector<int16_t> read_samples(const std::string &path)
    {
        const auto bytes = read_bytes(path);
        if (read_le(bytes, 4, 4) + 8 != bytes.size())
            throw std::runtime_error("Unexpected RIFF size");
        for (size_t offset = 12; offset + 8 <= bytes.size();)
        {
            const auto length = read_le(bytes, offset + 4, 4);
            if (std::equal(bytes.data() + offset, bytes.data() + offset + 4, "data"))
            {
                std::vector<int16_t> samples;
                for (uint32_t index = 0; index < length; index += 2)
                    samples.push_back(static_cast<int16_t>(read_le(bytes, offset + 8 + index, 2)));
                return samples;
            }
            offset += 8 + length + (length % 2);
        }
        throw std::runtime_error("Missing WAV data chunk");
    }
}
