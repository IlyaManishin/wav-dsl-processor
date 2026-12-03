#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace wav_fixture
{
    void write(const std::string &path, const std::vector<int16_t> &samples,
               uint32_t rate = 4, uint16_t channels = 1, bool metadata = false);
    std::vector<int16_t> read_samples(const std::string &path);
    std::vector<char> read_bytes(const std::string &path);
}
