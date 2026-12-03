#include "commands_impl.hpp"

#include "cmd_parser/cmd_parser.hpp"
#include "command_executor.hpp"
#include "wav_dsl/file_executor.hpp"
#include "wav/wav.hpp"

#include <iostream>
#include <variant>
#include <vector>

using namespace wav_lib;
using namespace cmd_parser;

namespace executor
{
    template <typename T>
    static bool get_arg(const Args &args, size_t i, T &out)
    {
        if (i >= args.size())
            return false;

        if (auto val = std::get_if<T>(&args[i]))
        {
            out = *val;
            return true;
        }

        std::cerr << "Invalid argument type at #" << i << "\n";
        return false;
    }

    static IWavFileSPtr try_read_wav(const WavReader &reader, const std::string &path)
    {
        try
        {
            IWavFileSPtr wavFile = reader.OpenWav(path);
            return wavFile;
        }
        catch (const std::exception &e)
        {
            std::cerr << e.what() << "\n";
            return nullptr;
        }
    }

    bool cmd_run_from_config_file(const Args &args)
    {
        std::string configPath, loggingPath;
        std::ostream *out = &std::cout;
        std::ofstream logger;

        if (args.empty() || args.size() > 2 || !get_arg(args, 0, configPath))
        {
            std::cerr << "Usage: config <script.dsl> [log-file]\n";
            return false;
        }
        if (get_arg(args, 1, loggingPath))
        {
            logger.open(loggingPath);
            if (!logger)
            {
                std::cerr << "Cannot open log file: " << loggingPath << '\n';
                return false;
            }
            out = &logger;
        }

        try
        {
            file_executor::FileExecutor::run_from_config_file(configPath, *out);
            out->flush();
            if (!*out)
                throw std::runtime_error("Cannot write script output");
            return true;
        }
        catch (const std::exception &exc)
        {
            std::cerr << exc.what() << '\n';
            return false;
        }
    }

    bool cmd_help(const Args &)
    {
        std::cout << "Usage: sound_processor <command> [arguments]\n"
                     "  help | --help | -h\n"
                     "  config <script.dsl> [log-file]\n"
                     "  info <file.wav>\n"
                     "  create <file.wav>\n"
                     "  mix <output.wav> <position> <input.wav> <start> <end>\n"
                     "  effect <name> <file.wav> [<start> <end>]\n"
                     "All numeric audio positions are in seconds.\n";
        return true;
    }

    bool cmd_create_wav(const cmd_parser::Args &args)
    {
        const std::string usage = "Usage: create <wavfile>\n";

        std::string path;
        if (args.size() != 1 || !get_arg(args, 0, path))
        {
            std::cerr << usage;
            return false;
        }

        WavReader reader;
        try
        {
            reader.CreateWav(path);
            return true;
        }
        catch (const std::exception &e)
        {
            std::cerr << "Create wav error: \n"
                      << e.what() << "\n";
            return false;
        }
    }

    bool cmd_mix(const Args &args)
    {
        std::string outputPath, inputFile;
        float outStart = 0, inStart = 0, inEnd = 0;

        if (args.size() != 5 || !get_arg(args, 0, outputPath) ||
            !get_arg(args, 1, outStart) ||
            !get_arg(args, 2, inputFile) ||
            !get_arg(args, 3, inStart) ||
            !get_arg(args, 4, inEnd))
        {
            std::cerr << "Usage: mix <output> <outStart> <input> <inStart> <inEnd>\n";
            return false;
        }

        WavReader reader;
        IWavFileSPtr outFile = try_read_wav(reader, outputPath);
        if (!outFile)
        {
            return false;
        }
        IWavFileSPtr inFile = try_read_wav(reader, inputFile);
        if (!inFile)
        {
            return false;
        }

        try
        {
            cmd_wav_mix_impl(outFile, outStart, inFile, inStart, inEnd);
            return true;
        }
        catch (const std::exception &e)
        {
            std::cerr << "Mix error: \n"
                      << e.what() << "\n";
            return false;
        }
    }

    bool cmd_sound_effect(const cmd_parser::Args &args)
    {
        std::string usage = "Usage: effect <effect_name> <wavfile> [<start> <end>]\n";
        usage += "Available effects:\n";
        usage += "  normal        no effect\n";
        usage += "  bass          boost low frequencies\n";
        usage += "  hach_lada     aggressive bass effect\n";
        usage += "  raise_high    boost high frequencies\n";
        usage += "  distortion    signal distortion\n";

        std::string effect, wavPath;
        float start = 0, end = -1;

        if (!get_arg(args, 0, effect) ||
            !get_arg(args, 1, wavPath))
        {
            std::cerr << usage;
            return false;
        }
        if (args.size() > 2)
        {
            if (args.size() != 4 ||
                (!get_arg(args, 2, start) || !get_arg(args, 3, end)))
            {
                std::cerr << usage;
                return false;
            }
        }

        WavReader reader;
        IWavFileSPtr wavFile = try_read_wav(reader, wavPath);
        if (!wavFile)
            return false;

        if (end < 0.0f)
            end = wavFile->GetDurationSec();

        if (start < 0 || start > end || end > wavFile->GetDurationSec())
        {
            std::cerr << "Invalid effect interval\n";
            return false;
        }

        try
        {
            cmd_set_effect_impl(wavFile, effect, start, end);
            return true;
        }
        catch (const std::exception &e)
        {
            std::cerr << "Effect error: \n"
                      << e.what() << "\n";
            return false;
        }
    }

    bool cmd_info(const Args &args)
    {
        std::string wavPath;
        if (!get_arg(args, 0, wavPath))
        {
            std::cerr << "Usage: info <wavfile>\n";
            return false;
        }
        WavReader reader;
        IWavFileSPtr wavFile = try_read_wav(reader, wavPath);
        if (!wavFile)
        {
            return false;
        }

        try
        {
            cmd_wav_info_impl(wavFile);
            return true;
        }
        catch (const std::exception &e)
        {
            std::cerr << "Wav info error: \n"
                      << e.what() << '\n';
            return false;
        }
    }

} // namespace executor
