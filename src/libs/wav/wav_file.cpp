#include "wav_file.hpp"
#include "internal/config.hpp"
#include "internal/sound_effects/effects.hpp"
#include "internal/wav_utils.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <limits>

namespace wav_lib
{
    namespace
    {
        constexpr uint64_t maxRiffSize = std::numeric_limits<uint32_t>::max();

        class WavInterval final : public IWavInterval
        {
        public:
            WavInterval(const std::shared_ptr<std::fstream> &source, const std::string &sourcePath,
                        const TWavHeader &sourceFormat, std::streamoff startPos, uint32_t size,
                        float startSec, float endSec)
                : source(source), sourcePath(sourcePath), sourceFormat(sourceFormat),
                  startPos(startPos), size(size), startSec(startSec), endSec(endSec) {}

            void SetEffect(WavEffects value) override { effect = value; }
            void SetVolume(float) override {}
            bool IsChangedSound() override { return effect != WavEffects::NORMAL; }
            void Print(std::ostream &out) const override
            {
                out << "Interval: start=" << startSec << ", end=" << endSec;
            }

            std::shared_ptr<std::fstream> source;
            std::string sourcePath;
            TWavHeader sourceFormat;
            std::streamoff startPos;
            uint32_t size;
            float startSec;
            float endSec;
            WavEffects effect = WavEffects::NORMAL;
        };

        bool supported_format(uint16_t channels, uint32_t rate, uint16_t bits)
        {
            if (channels == 0 || rate == 0 || (bits != 8 && bits != 16 && bits != 24 && bits != 32))
                return false;

            uint32_t alignment = channels * (bits / 8);
            return alignment <= std::numeric_limits<uint16_t>::max() && uint64_t(rate) * alignment <= maxRiffSize;
        }

        uint64_t frame_byte_position(float seconds, const TWavHeader &header)
        {
            if (!std::isfinite(seconds) || seconds < 0)
                throw OperationExc("Audio position must be finite and nonnegative");

            const float bytes = seconds * static_cast<float>(header.byteRate);
            if (bytes >= static_cast<float>(maxRiffSize))
                return maxRiffSize;

            auto offset = static_cast<uint32_t>(bytes);
            return offset - offset % header.blockAlign;
        }
    }

    WavFile::WavFile(const std::string &path, bool create)
        : path(path), file(std::make_shared<std::fstream>())
    {
        auto mode = std::ios::in | std::ios::out | std::ios::binary;
        file->open(path, create ? mode | std::ios::trunc : mode);
        if (!create && !*file)
        {
            file->open(path, std::ios::in | std::ios::binary);
            writable = false;
        }
        if (!*file)
            throw WavException("Cannot open file", path);
    }

    IWavFileSPtr WavFile::Open(const std::string &path)
    {
        auto wav = std::shared_ptr<WavFile>(new WavFile(path, false));
        wav->readHeader();
        return wav;
    }

    IWavFileSPtr WavFile::Create(const std::string &path, uint16_t channels,
                               uint32_t sampleRate, uint16_t bitsPerSample)
    {
        if (!supported_format(channels, sampleRate, bitsPerSample))
            throw WavException("Unsupported PCM format", path);

        auto wav = std::shared_ptr<WavFile>(new WavFile(path, true));
        const auto align = static_cast<uint16_t>(channels * (bitsPerSample / 8));
        wav->header = {36, 1, channels, sampleRate, sampleRate * align, align, bitsPerSample, 0};
        wav->writeInitialHeader();
        return wav;
    }

    void WavFile::readHeader()
    {
        file->seekg(0, std::ios::end);
        fileEnd = file->tellg();
        file->seekg(0);
        char id[4];
        if (!file->read(id, 4) || std::memcmp(id, "RIFF", 4) != 0)
            throw WavException("Expected a RIFF header", path);
        header.chunkSize = read_uint32(*file);
        if (!file->read(id, 4) || std::memcmp(id, "WAVE", 4) != 0)
            throw WavException("Expected a WAVE header", path);

        std::streamoff riffEnd = std::streamoff(header.chunkSize) + 8;
        // The original writer counted four extra bytes in the RIFF length.
        if (riffEnd == fileEnd + 4)
            riffEnd = fileEnd;
        if (riffEnd < 12 || riffEnd > fileEnd)
            throw WavException("Truncated RIFF container", path);

        bool hasFormat = false;
        bool hasData = false;
        for (std::streamoff offset = 12; offset + 8 <= riffEnd;)
        {
            file->seekg(offset);
            if (!file->read(id, 4))
                throw WavException("Truncated WAV chunk header", path);
            const uint32_t size = read_uint32(*file);
            const std::streamoff payload = offset + 8;
            const std::streamoff end = payload + size;
            if (end > riffEnd)
                throw WavException("Truncated WAV chunk", path);

            if (!hasFormat && std::memcmp(id, "fmt ", 4) == 0)
            {
                if (size < 16)
                    throw WavException("Incomplete PCM format chunk", path);
                header.audioFormat = read_uint16(*file);
                header.numChannels = read_uint16(*file);
                header.sampleRate = read_uint32(*file);
                header.byteRate = read_uint32(*file);
                header.blockAlign = read_uint16(*file);
                header.bitsPerSample = read_uint16(*file);
                hasFormat = true;
            }
            else if (!hasData && std::memcmp(id, "data", 4) == 0)
            {
                dataStart = payload;
                header.subchunk2Size = size;
                hasData = true;
            }
            if (hasFormat && hasData)
                break;
            offset = end + (size % 2);
        }

        if (!hasFormat || !hasData)
            throw WavException("Missing format or audio data chunk", path);
        if (header.audioFormat != 1 || !supported_format(header.numChannels, header.sampleRate, header.bitsPerSample))
            throw WavException("Unsupported PCM format", path);
        if (header.blockAlign != header.numChannels * (header.bitsPerSample / 8) ||
            header.byteRate != header.sampleRate * uint32_t(header.blockAlign) ||
            header.subchunk2Size % header.blockAlign != 0)
            throw WavException("Invalid PCM frame alignment or byte rate", path);
    }

    void WavFile::writeInitialHeader()
    {
        file->write("RIFF", 4);
        write_uint32(*file, header.chunkSize);
        file->write("WAVEfmt ", 8);
        write_uint32(*file, 16);
        write_uint16(*file, header.audioFormat);
        write_uint16(*file, header.numChannels);
        write_uint32(*file, header.sampleRate);
        write_uint32(*file, header.byteRate);
        write_uint16(*file, header.blockAlign);
        write_uint16(*file, header.bitsPerSample);
        file->write("data", 4);
        write_uint32(*file, 0);
        file->flush();
        if (!*file)
            throw WavException("Cannot write WAV header", path);
        dataStart = fileEnd = file->tellp();
    }

    void WavFile::PrintInfo(std::ostream &out) const noexcept
    {
        out << "File: " << path << "\n"
            << "Channels: " << header.numChannels << "\n"
            << "Sample rate: " << header.sampleRate << " Hz\n"
            << "Bits per sample: " << header.bitsPerSample << "\n"
            << "Byte rate: " << header.byteRate << "\n"
            << "Data size: " << header.subchunk2Size << " bytes\n"
            << "Duration: " << std::to_string(GetDurationSec()) << " sec";
    }

    double WavFile::GetDurationSec() const
    {
        return static_cast<double>(header.subchunk2Size) / header.byteRate;
    }

    void WavFile::Save()
    {
        if (!changed)
            return;
        file->clear();
        file->seekp(4);
        write_uint32(*file, static_cast<uint32_t>(fileEnd - 8));
        file->seekp(dataStart - 4);
        write_uint32(*file, header.subchunk2Size);
        file->flush();
        if (!*file)
            throw WavException("Cannot update WAV sizes", path);
        header.chunkSize = static_cast<uint32_t>(fileEnd - 8);
        changed = false;
    }

    IWavIntervalSPtr WavFile::GetInterval(float startSec, float endSec)
    {
        if (startSec > endSec)
            throw OperationExc("Audio interval start is after its end");
        auto start = std::min<uint64_t>(frame_byte_position(startSec, header), header.subchunk2Size);
        auto end = std::min<uint64_t>(frame_byte_position(endSec, header), header.subchunk2Size);
        return std::make_shared<WavInterval>(file, path, header, dataStart + std::streamoff(start),
                                             static_cast<uint32_t>(end - start), startSec, endSec);
    }

    void WavFile::WriteInterval(IWavIntervalSPtr interval, float destSec, bool insert)
    {
        const auto clip = std::dynamic_pointer_cast<WavInterval>(interval);
        if (!clip)
            throw OperationExc("Invalid interval");
        if (!writable)
            throw WavException("File is read-only", path);

        const auto &input = clip->sourceFormat;
        if (input.numChannels != header.numChannels || input.sampleRate != header.sampleRate ||
            input.bitsPerSample != header.bitsPerSample)
            throw OperationExc("Source and destination WAV formats must have matching sample rate, channels and bit depth");

        const uint64_t position = frame_byte_position(destSec, header);
        const uint64_t oldSize = header.subchunk2Size;
        if (clip->size == 0)
            return;
        insert = insert && position < oldSize;
        const uint64_t newSize = insert ? oldSize + clip->size : std::max(oldSize, position + clip->size);
        const auto oldPaddedEnd = std::min(fileEnd, dataStart + std::streamoff(oldSize + oldSize % 2));
        const auto growth = dataStart + std::streamoff(newSize + newSize % 2) - oldPaddedEnd;
        if (newSize > maxRiffSize || uint64_t(fileEnd + growth - 8) > maxRiffSize)
            throw OperationExc("Result exceeds the RIFF/WAV size limit");

        std::error_code fileError;
        const bool sameFile = file == clip->source || std::filesystem::equivalent(clip->sourcePath, path, fileError);
        ByteVector snapshot;
        if (sameFile)
        {
            // Capture the source before writes can move or overwrite overlapping frames.
            snapshot.resize(clip->size);
            if (!read_file_chunk(*clip->source, clip->startPos, snapshot.data(), snapshot.size()))
                throw WavException("Cannot read source interval", clip->sourcePath);
        }

        if (growth != 0 && !insert_empty_space(*file, oldPaddedEnd, static_cast<uint32_t>(growth)))
            throw WavException("Cannot grow audio data", path);
        fileEnd += growth;
        const auto target = dataStart + std::streamoff(position);
        if (insert && !move_file_range(*file, target, target + clip->size, oldSize - position))
            throw WavException("Cannot move audio for insertion", path);
        if (position > oldSize)
        {
            // Unsigned 8-bit PCM encodes silence at its midpoint.
            auto silence = header.bitsPerSample == 8 ? static_cast<char>(128) : '\0';
            if (!fill_file_range(*file, dataStart + std::streamoff(oldSize), position - oldSize, silence))
                throw WavException("Cannot pad audio gap", path);
        }
        if (newSize % 2 != 0 && !fill_file_range(*file, dataStart + std::streamoff(newSize), 1, '\0'))
            throw WavException("Cannot write RIFF padding byte", path);

        const size_t blockSize = clip->IsChangedSound() ? config::SAMPLE_BUFFER_SIZE * header.blockAlign
                                                       : config::FILE_BUFFER_SIZE;
        ByteVector buffer(std::min<size_t>(blockSize, clip->size));
        for (uint32_t offset = 0; offset < clip->size;)
        {
            buffer.resize(std::min<size_t>(blockSize, clip->size - offset));
            if (sameFile)
                std::copy_n(snapshot.data() + offset, buffer.size(), buffer.data());
            else if (!read_file_chunk(*clip->source, clip->startPos + offset, buffer.data(), buffer.size()))
                throw WavException("Cannot read source interval", clip->sourcePath);
            apply_effect(buffer, clip->effect, header.numChannels, header.bitsPerSample / 8);
            if (!write_file_chunk(*file, target + offset, buffer.data(), buffer.size()))
                throw WavException("Cannot write audio interval", path);
            offset += static_cast<uint32_t>(buffer.size());
        }

        header.subchunk2Size = static_cast<uint32_t>(newSize);
        changed = true;
        file->flush();
        if (!*file)
            throw WavException("Cannot flush audio data", path);
    }

    WavFile::~WavFile()
    {
        try
        {
            Save();
        }
        catch (const std::exception &)
        {
            // Explicit Save() reports I/O errors to the caller.
        }
    }
} // namespace wav_lib
