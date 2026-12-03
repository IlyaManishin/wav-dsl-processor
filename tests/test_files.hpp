#pragma once

#include <filesystem>
#include <random>
#include <stdexcept>
#include <string>

class TestFiles
{
public:
    TestFiles()
    {
        std::random_device random;
        for (int attempt = 0; attempt < 10; ++attempt)
        {
            directory = std::filesystem::temp_directory_path() /
                        ("wav-dsl-tests-" + std::to_string(random()) + "-" + std::to_string(random()));
            if (std::filesystem::create_directory(directory))
                return;
        }
        throw std::runtime_error("Cannot create a unique test directory");
    }

    TestFiles(const TestFiles &) = delete;
    TestFiles &operator=(const TestFiles &) = delete;

    ~TestFiles()
    {
        std::error_code error;
        std::filesystem::remove_all(directory, error);
    }

    std::string path(const std::string &name) const
    {
        return (directory / name).generic_string();
    }

private:
    std::filesystem::path directory;
};
