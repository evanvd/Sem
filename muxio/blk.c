#include <ctype.h>
#include <stdio.h>
#include <time.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

double time_diff(struct timespec* start, struct timespec* end)
{
    return (end->tv_sec - start->tv_sec) + 1e-9 * (end->tv_nsec - start->tv_nsec);
}

void count_fd(int fd, size_t* bytes, size_t* words, size_t* lines)
{
    char buf[4096];
    int in_w = 0;
    ssize_t bytes_read;
    while ((bytes_read = read(fd, buf, sizeof(buf))) > 0)
    {
        *bytes += (size_t)bytes_read;
        for (ssize_t i = 0; i < bytes_read; i++)
        {
            if (isspace((unsigned char)buf[i]))
            {
                if (buf[i] == '\n') (*lines)++;
                in_w = 0;
            }
            else if (!in_w)
            {
                (*words)++;
                in_w = 1;
            }
        }
    }
}

int main (int argc, char* argv[])
{
    if (argc < 2)
    {
        printf("incorrect usage of %s\n", argv[0]);
        return 1;
    }

    int out_fds[2], err_fds[2];
    pipe(out_fds);
    pipe(err_fds);

    struct timespec t_start, t_end;
    struct rusage usage;
    clock_gettime(CLOCK_MONOTONIC, &t_start);

    pid_t pid = fork();
    if (pid == 0)
    {
        close(out_fds[0]); dup2(out_fds[1], STDOUT_FILENO); close(out_fds[1]);
        close(err_fds[0]); dup2(err_fds[1], STDERR_FILENO); close(err_fds[1]);
        execvp(argv[1], argv + 1);
        perror("execvp");
        _exit(1);
    }

    close(out_fds[1]);
    close(err_fds[1]);

    size_t ob = 0, ow = 0, ol = 0, eb = 0, ew = 0, el = 0;
    count_fd(out_fds[0], &ob, &ow, &ol);
    count_fd(err_fds[0], &eb, &ew, &el);
    close(out_fds[0]);
    close(err_fds[0]);

    wait(NULL);
    clock_gettime(CLOCK_MONOTONIC, &t_end);
    getrusage(RUSAGE_CHILDREN, &usage);

    double real_time = time_diff(&t_start, &t_end);
    double user_time = usage.ru_utime.tv_sec + 1e-6 * usage.ru_utime.tv_usec;
    double sys_time  = usage.ru_stime.tv_sec + 1e-6 * usage.ru_stime.tv_usec;

    fprintf(stderr, "out: %zu %zu %zu\nerr: %zu %zu %zu\n", ob, ow, ol, eb, ew, el);
    fprintf(stderr, "real\t%.3fs\nuser\t%.3fs\nsys\t%.3fs\n", real_time, user_time, sys_time);
    return 0;
}
