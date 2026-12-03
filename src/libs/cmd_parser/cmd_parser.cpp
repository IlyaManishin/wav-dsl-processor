#include "cmd_parser.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include <utility>

namespace cmd_parser
{
    void CommandParser::registerCommand(const std::string &name, int id, std::vector<std::size_t> numericArgs)
    {
        commandMap.insert_or_assign(name, CommandSpec{id, std::move(numericArgs)});
    }

    Command CommandParser::parse(int argc, char **argv) const
    {
        if (argc < 2)
            throw std::runtime_error("Missing command. Run sound_processor --help for usage.");

        auto it = commandMap.find(argv[1]);
        if (it == commandMap.end())
            throw std::runtime_error("Unknown command: " + std::string(argv[1]));

        const auto &spec = it->second;
        Command command{spec.id, {}};
        for (int i = 2; i < argc; ++i)
        {
            if (std::ranges::find(spec.numericArgs, command.args.size()) == spec.numericArgs.end())
            {
                command.args.emplace_back(argv[i]);
                continue;
            }

            char *end = nullptr;
            float number = std::strtof(argv[i], &end);
            if (end == argv[i] || *end != '\0' || !std::isfinite(number))
                throw std::runtime_error("Expected a finite number at argument " + std::to_string(i - 1));
            command.args.emplace_back(number);
        }
        return command;
    }
} // namespace cmd_parser
