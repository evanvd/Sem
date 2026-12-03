#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main (int argc, char* argv[])
{
    if (argc < 2)
    {
        printf("incorrect usage of %s\n", argv[0]);
        return 1;
    }

    printf("main pid=%d ppid=%d\n", getpid(), getppid());
    int n = atoi(argv[1]);

    for (int i = 0; i < n; i++)
    {
        pid_t pid = fork();
        if (pid == 0)
        {
            printf("child %d: pid=%d ppid=%d\n", i, getpid(), getppid());
            _exit(0);
        }
    }

    return 0;
}
