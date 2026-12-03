#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace cmd_parser
{
    using Arg = std::variant<float, std::string>;
    using Args = std::vector<Arg>;

    struct Command
    {
        int commandId;
        Args args;
    };

    class CommandParser
    {
    public:
        void registerCommand(const std::string &name, int id, std::vector<std::size_t> numericArgs = {});
        Command parse(int argc, char **argv) const;

    private:
        struct CommandSpec
        {
            int id;
            std::vector<std::size_t> numericArgs;
        };
        std::unordered_map<std::string, CommandSpec> commandMap;
    };
} // namespace cmd_parser
