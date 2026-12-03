#include <stdio.h>
#include <time.h>
#include <sys/wait.h>
#include <unistd.h>

double time_diff(struct timespec* start, struct timespec* end)
{
    return (end->tv_sec - start->tv_sec) + 1e-9 * (end->tv_nsec - start->tv_nsec);
}

int main (int argc, char* argv[])
{
    if (argc < 2)
    {
        printf("incorrect usage of %s\n", argv[0]);
        return 1;
    }

    struct timespec t_start, t_end;
    clock_gettime(CLOCK_MONOTONIC, &t_start);

    pid_t pid = fork();
    if (pid < 0)
    {
        perror("fork");
        return 1;
    }

    if (pid == 0)
    {
        execvp(argv[1], argv + 1);
        perror("execvp");
        _exit(1);
    }
    else
    {
        wait(NULL);
        clock_gettime(CLOCK_MONOTONIC, &t_end);
        printf("real\t%.3fs\n", time_diff(&t_start, &t_end));
    }

    return 0;
}
