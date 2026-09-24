#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <sys/wait.h>
#include <sys/resource.h>

double time_diff(struct timespec *start, struct timespec *end) 
{
    return (end->tv_sec - start->tv_sec) + 1e-9 * (end->tv_nsec - start->tv_nsec);
}

int main(int argc, char* argv[]) 
{
    struct timespec t_start, t_end;
    struct rusage usage;

    if (argc < 2) {
        printf("incorrect usage of %s\n", argv[0]);
        return 1;
    }

    int fds[2]; // A
    if (pipe(fds) == -1) {
        perror("pipe");
        return 1;
    }

    clock_gettime(CLOCK_MONOTONIC, &t_start);

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        close(fds[0]);
        close(fds[1]);
        return 1;
    }

    if (pid == 0) {
        close(fds[0]); // C
        if (dup2(fds[1], STDOUT_FILENO) == -1) {
            close(fds[1]);
            _exit(1);
        }
        close(fds[1]);

        execvp(argv[1], argv + 1);
        perror("execvp");
        _exit(1);
    } else {
        close(fds[1]);

        char buf[512];
        ssize_t bytes_read;
        size_t total_bytes = 0;
        size_t total_lines = 0;

        while ((bytes_read = read(fds[0], buf, sizeof(buf))) > 0) {
            write(STDOUT_FILENO, buf, bytes_read);
            total_bytes += bytes_read;
            for (ssize_t i = 0; i < bytes_read; ++i) {
                if (buf[i] == '\n') {
                    total_lines++;
                }
            }
        } // B
        close(fds[0]);

        wait(NULL);
        clock_gettime(CLOCK_MONOTONIC, &t_end);

        getrusage(RUSAGE_CHILDREN, &usage);

        double real_time = time_diff(&t_start, &t_end);
        double user_time = usage.ru_utime.tv_sec + 1e-6 * usage.ru_utime.tv_usec;
        double sys_time  = usage.ru_stime.tv_sec + 1e-6 * usage.ru_stime.tv_usec;

        printf("\n--- stats ---\n");
        printf("count: %zu \n", total_bytes);
        printf("real\t%.3fs\n", real_time);
        printf("user\t%.3fs\n", user_time);
        printf("sys\t%.3fs\n", sys_time);
    }

    return 0;
}