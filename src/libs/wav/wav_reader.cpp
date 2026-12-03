#include "wav_file.hpp"

#include <filesystem>
#include <limits>

namespace wav_lib
{
    IWavFileSPtr WavReader::OpenWav(const std::string &path) const
    {
        return WavFile::Open((std::filesystem::path(wavDir) / path).string());
    }

    IWavFileSPtr WavReader::CreateWav(const std::string &destPath, int channels,
                                     uint32_t sampleRate, uint32_t bitsPerSample) const
    {
        if (channels <= 0 || channels > std::numeric_limits<uint16_t>::max() ||
            bitsPerSample > std::numeric_limits<uint16_t>::max())
            throw WavException("Unsupported PCM format", destPath);
        return WavFile::Create((std::filesystem::path(wavDir) / destPath).string(),
                               static_cast<uint16_t>(channels), sampleRate,
                               static_cast<uint16_t>(bitsPerSample));
    }

    bool WavReader::IsExistsWav(const std::string &path) const
    {
        try
        {
            OpenWav(path);
            return true;
        }
        catch (const WavException &)
        {
            return false;
        }
    }
} // namespace wav_lib
