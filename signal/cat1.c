#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static pid_t tx_pid, rx_pid;
static char** files;
static int nfiles, fidx, cur_fd = -1;
static char buf[1024];
static int len = 0, pos = 0, bit = 0;

void tx_handler(int sig)
{
    if (sig != SIGUSR1) return;

    while (cur_fd < 0)
    {
        if (fidx >= nfiles)
        {
            kill(rx_pid, SIGTERM);
            _exit(0);
        }
        cur_fd = open(files[fidx++], O_RDONLY);
    }

    if (len == 0)
    {
        ssize_t n = read(cur_fd, buf, sizeof(buf));
        while (n == 0)
        {
            close(cur_fd);
            cur_fd = -1;
            if (fidx >= nfiles)
            {
                kill(rx_pid, SIGTERM);
                _exit(0);
            }
            cur_fd = open(files[fidx++], O_RDONLY);
            if (cur_fd >= 0) n = read(cur_fd, buf, sizeof(buf));
        }
        if (n < 0)
        {
            kill(rx_pid, SIGTERM);
            _exit(1);
        }
        len = (int)n;
        pos = 0;
    }

    int s = (buf[pos] & (1 << (7 - bit))) ? SIGUSR2 : SIGUSR1;
    bit++;
    if (bit == 8)
    {
        bit = 0;
        pos++;
    }
    if (pos >= len)
    {
        len = 0;
        pos = 0;
    }
    kill(rx_pid, s);
}

void rx_handler(int sig)
{
    if (sig == SIGTERM)
    {
        if (pos > 0) write(STDOUT_FILENO, buf, (size_t)pos);
        _exit(0);
    }

    if (sig == SIGUSR2) buf[pos] |= (char)(1 << (7 - bit));
    bit++;
    if (bit == 8)
    {
        bit = 0;
        pos++;
    }
    if (pos == (int)sizeof(buf))
    {
        write(STDOUT_FILENO, buf, sizeof(buf));
        pos = 0;
        memset(buf, 0, sizeof(buf));
    }
    kill(tx_pid, SIGUSR1);
}

int main (int argc, char* argv[])
{
    if (argc < 2)
    {
        printf("incorrect usage of %s\n", argv[0]);
        return 1;
    }

    files = argv + 1;
    nfiles = argc - 1;
    tx_pid = getpid();
    signal(SIGUSR1, tx_handler);

    rx_pid = fork();
    if (rx_pid == 0)
    {
        signal(SIGUSR1, rx_handler);
        signal(SIGUSR2, rx_handler);
        signal(SIGTERM, rx_handler);
        kill(tx_pid, SIGUSR1);
        while (1) pause();
    }

    wait(NULL);
    return 0;
}
