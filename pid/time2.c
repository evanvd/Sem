#include <stdio.h>
#include <time.h>
#include <sys/resource.h>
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
    struct rusage usage;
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
        int status = 0;
        if (wait3(&status, 0, &usage) < 0)
        {
            perror("wait3");
            return 1;
        }
        clock_gettime(CLOCK_MONOTONIC, &t_end);

        double real_time = time_diff(&t_start, &t_end);
        double user_time = usage.ru_utime.tv_sec + 1e-6 * usage.ru_utime.tv_usec;
        double sys_time  = usage.ru_stime.tv_sec + 1e-6 * usage.ru_stime.tv_usec;

        fprintf(stderr, "real\t%.3fs\n", real_time);
        fprintf(stderr, "user\t%.3fs\n", user_time);
        fprintf(stderr, "sys\t%.3fs\n", sys_time);

        if (WIFEXITED(status))
        {
            fprintf(stderr, "exit %d\n", WEXITSTATUS(status));
        }
        else if (WIFSIGNALED(status))
        {
            fprintf(stderr, "signal %d\n", WTERMSIG(status));
        }
    }

    return 0;
}
