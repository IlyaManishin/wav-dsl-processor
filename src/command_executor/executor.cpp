#include "cmd_commands.hpp"
#include "cmd_parser/cmd_parser.hpp"
#include "command_executor.hpp"

#include <exception>
#include <iostream>

namespace executor
{
    bool run_from_cmd_args(int argc, char **argv)
    {
        using Handler = bool (*)(const cmd_parser::Args &);
        const Handler handlers[] = {
            cmd_run_from_config_file, cmd_help, cmd_info,
            cmd_create_wav, cmd_mix, cmd_sound_effect
        };
        cmd_parser::CommandParser parser;
        parser.registerCommand("config", 0);
        parser.registerCommand("help", 1);
        parser.registerCommand("--help", 1);
        parser.registerCommand("-h", 1);
        parser.registerCommand("info", 2);
        parser.registerCommand("create", 3);
        parser.registerCommand("mix", 4, {1, 3, 4});
        parser.registerCommand("effect", 5, {2, 3});
        try
        {
            const auto command = parser.parse(argc, argv);
            return handlers[command.commandId](command.args);
        }
        catch (const std::exception &error)
        {
            std::cerr << error.what() << '\n';
            return false;
        }
    }
} // namespace executor
