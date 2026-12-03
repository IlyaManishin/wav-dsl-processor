#include "test_files.hpp"
#include "wav_dsl/file_executor.hpp"
#include "wav_fixture.hpp"
#include "wav/wav.hpp"

#include <fstream>
#include <gtest/gtest.h>
#include <sstream>

using file_executor::FileExecutor;

TEST(DslIntegrationTest, ExecutesAnAudioScriptAndWritesExpectedPcm)
{
    TestFiles files;
    const auto input = files.path("input.wav");
    const auto output = files.path("output.wav");
    const auto script = files.path("audio.dsl");
    wav_fixture::write(input, {1000, -1000, 2000, -2000}, 44100, 2);
    std::ofstream(script) << "if exists(\"" << input << "\"):\n"
                          << "    source = open_wav(\"" << input << "\")\n"
                          << "    target = create_wav(\"" << output << "\")\n"
                          << "    zero = time(\"0:0:0\")\n"
                          << "    interval = source.get_interval(zero, 1)\n"
                          << "    interval.set_effect(\"bass\")\n"
                          << "    target.write_interval(interval, zero, False)\n"
                          << "    print(\"done\")\n"
                          << "else:\n"
                          << "    print(\"missing input\")\n";
    std::ostringstream log;
    FileExecutor::run_from_config_file(script, log);
    EXPECT_EQ(log.str(), "done\n");
    const auto header = wav_lib::WavReader().OpenWav(output)->GetHeader();
    EXPECT_EQ(header.sampleRate, 44100u);
    EXPECT_EQ(header.numChannels, 2u);
    EXPECT_EQ(header.subchunk2Size, 8u);
    EXPECT_EQ(wav_fixture::read_samples(output), (std::vector<int16_t>{300, -300, 840, -840}));
}

TEST(DslIntegrationTest, ReportsMissingFilesAndVoidAssignments)
{
    TestFiles files;
    std::ostringstream log;
    EXPECT_THROW(FileExecutor::run_from_config_file(files.path("missing.dsl"), log), std::runtime_error);
    const auto script = files.path("void.dsl");
    std::ofstream(script) << "value = print(\"hello\")\n";
    EXPECT_THROW(FileExecutor::run_from_config_file(script, log), std::runtime_error);
}

TEST(DslIntegrationTest, AcceptsAnEmptyScriptAndRejectsAnEmbeddedNull)
{
    TestFiles files;
    const auto script = files.path("empty.dsl");
    std::ofstream{script};
    std::ostringstream log;
    EXPECT_NO_THROW(FileExecutor::run_from_config_file(script, log));
    std::ofstream(script, std::ios::binary).write("print(1)\0garbage", 16);
    EXPECT_THROW(FileExecutor::run_from_config_file(script, log), std::runtime_error);
}

TEST(DslIntegrationTest, ReportsUnclosedStringsOnLongLines)
{
    TestFiles files;
    const auto script = files.path("long-invalid.dsl");
    std::ofstream(script) << "\nprint(\"" << std::string(4096, 'x');
    std::ostringstream log;
    try
    {
        FileExecutor::run_from_config_file(script, log);
        FAIL() << "Expected an unterminated string error";
    }
    catch (const std::runtime_error &error)
    {
        EXPECT_NE(std::string(error.what()).find("line 2"), std::string::npos);
    }
}
