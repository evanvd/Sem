#include <string.h>
#include <unistd.h>

int main (int argc, char* argv[])
{
    int no_nl = 0;
    int i = 1;

    while (i < argc && strcmp(argv[i], "-n") == 0)
    {
        no_nl = 1;
        i++;
    }

    for (; i < argc; i++)
    {
        write(STDOUT_FILENO, argv[i], strlen(argv[i]));
        if (i + 1 < argc)
        {
            write(STDOUT_FILENO, " ", 1);
        }
    }

    if (!no_nl)
    {
        write(STDOUT_FILENO, "\n", 1);
    }

    return 0;
}
