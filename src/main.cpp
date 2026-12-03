#include "command_executor/command_executor.hpp"

#include <cstdlib>

int main(int argc, char **argv)
{
    bool res = executor::run_from_cmd_args(argc, argv);
    return res ? EXIT_SUCCESS : EXIT_FAILURE;
}
