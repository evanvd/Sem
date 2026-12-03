#include "sh.h"

int main (int argc, char* argv[])
{
    if (argc <= 1)
    {
        return run_interactive_loop();
    }
    return run_single_command(argv + 1);
}
