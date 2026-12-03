#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int main (int argc, char* argv[])
{
    if (argc < 2)
    {
        printf("incorrect usage of %s\n", argv[0]);
        return 1;
    }

    int n = argc - 1;
    for (int i = 1; i < argc; i++)
    {
        int val = atoi(argv[i]);
        if (val < 0)
        {
            val = 0;
        }
        pid_t pid = fork();
        if (pid == 0)
        {
            usleep((useconds_t)val * 1000);
            _exit(val);
        }
    }

    for (int i = 0; i < n; i++)
    {
        int st = 0;
        wait(&st);
        if (WIFEXITED(st))
        {
            printf("%d ", WEXITSTATUS(st));
        }
    }
    printf("\n");

    return 0;
}
