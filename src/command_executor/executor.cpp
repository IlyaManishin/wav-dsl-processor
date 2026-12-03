#include "cmd_commands.hpp"
#include "cmd_parser/cmd_parser.hpp"
#include "command_executor.hpp"

#include <exception>
#include <iostream>
#include <unordered_map>

namespace executor
{
    namespace
    {
        enum class COMMANDS
        {
            FROM_FILE,
            HELP,
            INFO,
            CREATE,
            MIX,
            EFFECT,
        };

        using command_run_func = bool (*)(const cmd_parser::Args &);

        const std::unordered_map<COMMANDS, command_run_func> commands = {
            {COMMANDS::FROM_FILE, cmd_run_from_config_file},
            {COMMANDS::HELP, cmd_help},
            {COMMANDS::INFO, cmd_info},
            {COMMANDS::CREATE, cmd_create_wav},
            {COMMANDS::MIX, cmd_mix},
            {COMMANDS::EFFECT, cmd_sound_effect},
        };
    }

    bool run_from_cmd_args(int argc, char **argv)
    {
        cmd_parser::CommandParser parser;
        parser.registerCommand("config", static_cast<int>(COMMANDS::FROM_FILE));
        parser.registerCommand("help", static_cast<int>(COMMANDS::HELP));
        parser.registerCommand("--help", static_cast<int>(COMMANDS::HELP));
        parser.registerCommand("-h", static_cast<int>(COMMANDS::HELP));
        parser.registerCommand("info", static_cast<int>(COMMANDS::INFO));
        parser.registerCommand("create", static_cast<int>(COMMANDS::CREATE));
        parser.registerCommand("mix", static_cast<int>(COMMANDS::MIX), {1, 3, 4});
        parser.registerCommand("effect", static_cast<int>(COMMANDS::EFFECT), {2, 3});
        try
        {
            const auto command = parser.parse(argc, argv);
            return commands.at(static_cast<COMMANDS>(command.commandId))(command.args);
        }
        catch (const std::exception &error)
        {
            std::cerr << error.what() << '\n';
            return false;
        }
    }
} // namespace executor
