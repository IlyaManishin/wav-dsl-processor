#include "test_files.hpp"
#include "wav_fixture.hpp"
#include "wav/internal/wav_utils.hpp"
#include "wav/wav.hpp"

#include <filesystem>
#include <gtest/gtest.h>
#include <limits>

using namespace wav_lib;

TEST(WavFileTest, OverwritesAndPadsWithSilentFrames)
{
    TestFiles files;
    const auto srcPath = files.path("source.wav");
    const auto dstPath = files.path("destination.wav");
    wav_fixture::write(srcPath, {100, 200, 300, 400});
    wav_fixture::write(dstPath, {7, 8});
    const WavReader reader;
    auto src = reader.OpenWav(srcPath);
    auto dest = reader.OpenWav(dstPath);
    dest->WriteInterval(src->GetInterval(0.25f, 0.75f), 1.0f);
    dest->WriteInterval(src->GetInterval(0.0f, 0.25f), 0.25f);
    dest->Save();
    EXPECT_EQ(wav_fixture::read_samples(dstPath), (std::vector<int16_t>{7, 100, 0, 0, 200, 300}));
    EXPECT_DOUBLE_EQ(reader.OpenWav(dstPath)->GetDurationSec(), 1.5);
}

TEST(WavFileTest, PreservesFractionalFrameBoundaries)
{
    TestFiles files;
    const auto source = files.path("source.wav");
    const auto output = files.path("output.wav");
    wav_fixture::write(source, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, 10);
    auto wav = WavReader().OpenWav(source);
    auto dest = WavReader().CreateWav(output, 1, 10);
    dest->WriteInterval(wav->GetInterval(0.7f, 0.8f), 0);
    dest->Save();
    EXPECT_EQ(wav_fixture::read_samples(output), (std::vector<int16_t>{7}));
}

TEST(WavFileTest, InsertsAnOverlappingIntervalAndPreservesMetadata)
{
    TestFiles files;
    const auto path = files.path("with-metadata.wav");
    wav_fixture::write(path, {1, 2, 3, 4}, 4, 1, true);
    auto wav = WavReader().OpenWav(path);
    wav->WriteInterval(wav->GetInterval(0.0f, 0.75f), 0.25f, true);
    wav->Save();
    EXPECT_EQ(wav_fixture::read_samples(path), (std::vector<int16_t>{1, 1, 2, 3, 2, 3, 4}));
    const auto bytes = wav_fixture::read_bytes(path);
    EXPECT_EQ(std::string(bytes.begin() + 36, bytes.begin() + 40), "JUNK");
    EXPECT_EQ(std::string(bytes.end() - 4, bytes.end()), "INFO");
}

TEST(WavFileTest, AppliesAnEffectToSyntheticSamples)
{
    TestFiles files;
    const auto path = files.path("signal.wav");
    wav_fixture::write(path, {1000, 2000, -1000});
    auto wav = WavReader().OpenWav(path);
    const auto interval = wav->GetInterval(0, 1);
    interval->SetEffect(WavEffects::BASS);
    wav->WriteInterval(interval, 0);
    wav->Save();
    EXPECT_EQ(wav_fixture::read_samples(path), (std::vector<int16_t>{300, 840, 372}));
}

TEST(WavFileTest, RejectsIncompatibleFormatsBeforeWriting)
{
    TestFiles files;
    const auto path = files.path("destination.wav");
    wav_fixture::write(path, {10, 20});
    auto dest = WavReader().OpenWav(path);
    const auto bytes = wav_fixture::read_bytes(path);
    for (const auto &[rate, channels] : {std::pair{8u, uint16_t{1}}, std::pair{4u, uint16_t{2}}})
    {
        const auto source = files.path("source.wav");
        wav_fixture::write(source, {40, 50}, rate, channels);
        auto interval = WavReader().OpenWav(source)->GetInterval(0, 1);
        EXPECT_THROW(dest->WriteInterval(interval, 3, true), OperationExc);
        EXPECT_EQ(wav_fixture::read_bytes(path), bytes);
    }
}

TEST(WavFileTest, RejectsTruncatedAndMisalignedAudio)
{
    TestFiles files;
    const auto path = files.path("broken.wav");
    wav_fixture::write(path, {1, 2, 3});
    std::filesystem::resize_file(path, std::filesystem::file_size(path) - 2);
    EXPECT_THROW(WavReader().OpenWav(path), WavException);

    wav_fixture::write(path, {1, 2, 3});
    std::fstream raw(path, std::ios::binary | std::ios::in | std::ios::out);
    raw.seekp(40);
    write_uint32(raw, 5);
    raw.close();
    EXPECT_THROW(WavReader().OpenWav(path), WavException);
}

TEST(WavFileTest, ReadsIntervalAfterWavFileDestruction)
{
    TestFiles files;
    const auto path = files.path("source.wav");
    const auto output = files.path("output.wav");
    wav_fixture::write(path, {50, 60});
    auto wav = WavReader().OpenWav(path);
    EXPECT_THROW(wav->GetInterval(-1, 2), OperationExc);
    EXPECT_THROW(wav->GetInterval(0, std::numeric_limits<float>::quiet_NaN()), OperationExc);
    EXPECT_THROW(wav->WriteInterval(wav->GetInterval(0, 1), -1), OperationExc);
    EXPECT_THROW(wav->WriteInterval(wav->GetInterval(0, 1), std::numeric_limits<float>::max()), OperationExc);

    auto empty = wav->GetInterval(3, 4);
    auto interval = wav->GetInterval(0, 1);
    const std::weak_ptr<IWavFile> sourceFile = wav;
    wav.reset();
    EXPECT_TRUE(sourceFile.expired());
    auto dest = WavReader().CreateWav(output, 1, 4);
    dest->WriteInterval(empty, 10);
    EXPECT_DOUBLE_EQ(dest->GetDurationSec(), 0);
    dest->WriteInterval(interval, 0);
    dest->Save();
    EXPECT_EQ(wav_fixture::read_samples(output), (std::vector<int16_t>{50, 60}));
}

TEST(WavFileTest, UsesUnsignedMidpointForEightBitSilence)
{
    TestFiles files;
    const auto source = files.path("source.wav");
    const auto dest = files.path("destination.wav");
    WavReader().CreateWav(source, 1, 4, 8);
    {
        std::fstream raw(source, std::ios::binary | std::ios::in | std::ios::out);
        raw.seekp(4);
        write_uint32(raw, 38);
        raw.seekp(40);
        write_uint32(raw, 1);
        raw.put(static_cast<char>(255));
        raw.put('\0');
    }
    auto output = WavReader().CreateWav(dest, 1, 4, 8);
    output->WriteInterval(WavReader().OpenWav(source)->GetInterval(0, 1), 0.5f);
    output->Save();
    const auto bytes = wav_fixture::read_bytes(dest);
    ASSERT_EQ(bytes.size(), 48u);
    EXPECT_EQ(static_cast<unsigned char>(bytes[44]), 128);
    EXPECT_EQ(static_cast<unsigned char>(bytes[45]), 128);
    EXPECT_EQ(static_cast<unsigned char>(bytes[46]), 255);
    EXPECT_EQ(bytes[47], '\0');
}
