#pragma once

#include "wav/wav.hpp"

namespace wav_lib
{
    class WavFile : public IWavFile
    {
    public:
        static IWavFileSPtr Open(const std::string &path);
        static IWavFileSPtr Create(const std::string &path, uint16_t channels,
                                  uint32_t sampleRate, uint16_t bitsPerSample);

        WavFile(const WavFile &) = delete;
        WavFile &operator=(const WavFile &) = delete;

        void PrintInfo(std::ostream &out) const noexcept override;
        TWavHeader GetHeader() const override { return header; }
        double GetDurationSec() const override;
        void Save() override;
        IWavIntervalSPtr GetInterval(float startSec, float endSec) override;
        void WriteInterval(IWavIntervalSPtr interval, float destSec, bool insert) override;
        ~WavFile() override;

    private:
        WavFile(const std::string &path, bool create);
        void readHeader();
        void writeInitialHeader();

        std::string path;
        // An interval can still read this stream after the source WavFile is destroyed.
        std::shared_ptr<std::fstream> file;
        TWavHeader header{};
        std::streamoff dataStart = 0;
        std::streamoff fileEnd = 0;
        bool writable = true;
        bool changed = false;
    };
} // namespace wav_lib
