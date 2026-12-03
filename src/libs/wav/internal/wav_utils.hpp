#pragma once

#include <cstddef>
#include <cstdint>
#include <fstream>

namespace wav_lib
{
    uint16_t read_uint16(std::fstream &file);
    uint32_t read_uint32(std::fstream &file);
    void write_uint16(std::fstream &file, uint16_t value);
    void write_uint32(std::fstream &file, uint32_t value);

    bool read_file_chunk(std::fstream &file, std::streamoff start, char *data, size_t size);
    bool write_file_chunk(std::fstream &file, std::streamoff start, const char *data, size_t size);
    bool move_file_range(std::fstream &file, std::streamoff source, std::streamoff dest, uint64_t size);
    bool fill_file_range(std::fstream &file, std::streamoff start, uint64_t size, char value);
    bool insert_empty_space(std::fstream &file, std::streamoff start, uint32_t size);
} // namespace wav_lib
