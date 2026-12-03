#include "wav_utils.hpp"
#include "config.hpp"
#include "types.hpp"
#include "wav/exceptions.hpp"

#include <algorithm>

namespace wav_lib
{
    namespace
    {
        template<typename UInt>
        UInt read_le(std::fstream &file)
        {
            unsigned char bytes[sizeof(UInt)];
            if (!file.read(reinterpret_cast<char *>(bytes), sizeof(bytes)))
                throw WavException("Unexpected end of WAV header");
            UInt value = 0;
            for (size_t i = 0; i < sizeof(bytes); ++i)
                value |= static_cast<UInt>(bytes[i]) << (8 * i);
            return value;
        }

        template<typename UInt>
        void write_le(std::fstream &file, UInt value)
        {
            unsigned char bytes[sizeof(UInt)];
            for (size_t i = 0; i < sizeof(bytes); ++i)
                bytes[i] = static_cast<unsigned char>(value >> (8 * i));
            file.write(reinterpret_cast<const char *>(bytes), sizeof(bytes));
        }
    }

    uint16_t read_uint16(std::fstream &file) { return read_le<uint16_t>(file); }
    uint32_t read_uint32(std::fstream &file) { return read_le<uint32_t>(file); }
    void write_uint16(std::fstream &file, uint16_t value) { write_le(file, value); }
    void write_uint32(std::fstream &file, uint32_t value) { write_le(file, value); }

    bool read_file_chunk(std::fstream &file, std::streamoff start, char *data, size_t size)
    {
        file.seekg(start);
        return static_cast<bool>(file.read(data, static_cast<std::streamsize>(size)));
    }

    bool write_file_chunk(std::fstream &file, std::streamoff start, const char *data, size_t size)
    {
        file.seekp(start);
        return static_cast<bool>(file.write(data, static_cast<std::streamsize>(size)));
    }

    bool move_file_range(std::fstream &file, std::streamoff source, std::streamoff dest, uint64_t size)
    {
        if (size == 0)
            return true;
        ByteVector buffer(std::min<uint64_t>(config::FILE_BUFFER_SIZE, size));
        // Both callers move data to the right, so copy from the end to handle overlap.
        while (size != 0)
        {
            size_t chunk = std::min<uint64_t>(size, buffer.size());
            size -= chunk;
            if (!read_file_chunk(file, source + std::streamoff(size), buffer.data(), chunk) ||
                !write_file_chunk(file, dest + std::streamoff(size), buffer.data(), chunk))
                return false;
        }
        return true;
    }

    bool fill_file_range(std::fstream &file, std::streamoff start, uint64_t size, char value)
    {
        if (size == 0)
            return true;
        const ByteVector buffer(std::min<uint64_t>(config::FILE_BUFFER_SIZE, size), value);
        file.seekp(start);
        while (size != 0)
        {
            size_t chunk = std::min<uint64_t>(size, buffer.size());
            if (!file.write(buffer.data(), static_cast<std::streamsize>(chunk)))
                return false;
            size -= chunk;
        }
        return true;
    }

    bool insert_empty_space(std::fstream &file, std::streamoff start, uint32_t size)
    {
        file.seekg(0, std::ios::end);
        std::streamoff end = file.tellg();
        return start >= 0 && start <= end &&
               move_file_range(file, start, start + size, end - start) &&
               fill_file_range(file, start, size, '\0');
    }
} // namespace wav_lib
