#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <time.h>
#include <sys/resource.h>
#include <sys/select.h>
#include <sys/wait.h>
#include <unistd.h>

double time_diff(struct timespec* start, struct timespec* end)
{
    return (end->tv_sec - start->tv_sec) + 1e-9 * (end->tv_nsec - start->tv_nsec);
}

int step_read(int fd, size_t* bytes, size_t* words, size_t* lines, int* in_w)
{
    char buf[4096];
    while (1)
    {
        ssize_t bytes_read = read(fd, buf, sizeof(buf));
        if (bytes_read > 0)
        {
            *bytes += (size_t)bytes_read;
            for (ssize_t i = 0; i < bytes_read; i++)
            {
                if (isspace((unsigned char)buf[i]))
                {
                    if (buf[i] == '\n') (*lines)++;
                    *in_w = 0;
                }
                else if (!*in_w)
                {
                    (*words)++;
                    *in_w = 1;
                }
            }
        }
        else if (bytes_read == 0)
        {
            return 1;
        }
        else if (errno == EAGAIN || errno == EWOULDBLOCK)
        {
            return 0;
        }
        else
        {
            return 1;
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
    fcntl(out_fds[0], F_SETFL, fcntl(out_fds[0], F_GETFL, 0) | O_NONBLOCK);
    fcntl(err_fds[0], F_SETFL, fcntl(err_fds[0], F_GETFL, 0) | O_NONBLOCK);

    size_t ob = 0, ow = 0, ol = 0, eb = 0, ew = 0, el = 0;
    int ow_st = 0, ew_st = 0, done_out = 0, done_err = 0;
    int maxfd = (out_fds[0] > err_fds[0] ? out_fds[0] : err_fds[0]) + 1;

    while (!done_out || !done_err)
    {
        fd_set rfds;
        FD_ZERO(&rfds);
        if (!done_out) FD_SET(out_fds[0], &rfds);
        if (!done_err) FD_SET(err_fds[0], &rfds);

        if (select(maxfd, &rfds, NULL, NULL, NULL) < 0)
        {
            if (errno == EINTR) continue;
            perror("select");
            break;
        }
        if (!done_out && FD_ISSET(out_fds[0], &rfds))
        {
            done_out = step_read(out_fds[0], &ob, &ow, &ol, &ow_st);
        }
        if (!done_err && FD_ISSET(err_fds[0], &rfds))
        {
            done_err = step_read(err_fds[0], &eb, &ew, &el, &ew_st);
        }
    }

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
