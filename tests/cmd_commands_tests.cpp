#include "command_executor/cmd_commands.hpp"

#include "cmd_parser/cmd_parser.hpp"
#include "test_files.hpp"
#include "wav_fixture.hpp"
#include "wav/wav.hpp"

#include <filesystem>
#include <gtest/gtest.h>
#include <string>
#include <variant>

using namespace wav_lib;
using namespace cmd_parser;
using namespace executor;

TEST(CmdCreateWavTest, CreateEmptyWavFile)
{
    TestFiles files;
    const auto path = files.path("empty.wav");

    Args args;
    args.emplace_back(path);

    bool result = cmd_create_wav(args);
    EXPECT_TRUE(result);
    EXPECT_TRUE(std::filesystem::exists(path));

    WavReader reader;
    IWavFileSPtr created = reader.OpenWav(path);

    EXPECT_FLOAT_EQ(created->GetDurationSec(), 0.0f);

}

TEST(CmdMixTest, TwoIntervalsTotalDuration30Sec)
{
    TestFiles files;
    const auto srcPath = files.path("source.wav");
    const auto dstPath = files.path("output.wav");
    wav_fixture::write(srcPath, std::vector<int16_t>(40, 100), 1);

    WavReader reader;
    auto src = reader.OpenWav(srcPath);
    ASSERT_TRUE(src);

    auto header = src->GetHeader();
    reader.CreateWav(dstPath, header.numChannels, header.sampleRate, header.bitsPerSample);

    Args args;

    args.push_back(dstPath);
    args.push_back(0.0f);
    args.push_back(srcPath);
    args.push_back(0.0f);
    args.push_back(10.0f);

    EXPECT_TRUE(cmd_mix(args));

    args.clear();
    args.push_back(dstPath);
    args.push_back(10.0f);
    args.push_back(srcPath);
    args.push_back(20.0f);
    args.push_back(40.0f);

    EXPECT_TRUE(cmd_mix(args));

    auto result = reader.OpenWav(dstPath);
    ASSERT_TRUE(result);

    EXPECT_DOUBLE_EQ(result->GetDurationSec(), 30.0);
    EXPECT_EQ(wav_fixture::read_samples(dstPath), std::vector<int16_t>(30, 100));
}
