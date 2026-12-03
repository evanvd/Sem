#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static volatile sig_atomic_t got_ack = 0;
static volatile sig_atomic_t rx_bit = -1;
static volatile sig_atomic_t got_term = 0;

void on_ack(int sig)
{
    (void)sig;
    got_ack = 1;
}

void on_bit(int sig)
{
    if (sig == SIGUSR1) rx_bit = 0;
    else if (sig == SIGUSR2) rx_bit = 1;
    else if (sig == SIGTERM) got_term = 1;
}

int send_all(pid_t dst, int fd, const sigset_t* wmask)
{
    unsigned char buf[1024];
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf))) != 0)
    {
        if (n < 0)
        {
            if (errno == EINTR) continue;
            perror("read");
            return -1;
        }
        for (ssize_t i = 0; i < n; i++)
        {
            for (int b = 7; b >= 0; b--)
            {
                int s = ((buf[i] >> b) & 1) ? SIGUSR2 : SIGUSR1;
                if (kill(dst, s) < 0) return -1;
                while (!got_ack)
                    sigsuspend(wmask);
                got_ack = 0;
            }
        }
    }
    return 0;
}

int run_sender(int argc, char* argv[], pid_t rx)
{
    sigset_t blk, wmask;
    sigemptyset(&blk);
    sigaddset(&blk, SIGUSR1);
    sigprocmask(SIG_BLOCK, &blk, NULL);

    struct sigaction sa = {0};
    sa.sa_handler = on_ack;
    sa.sa_mask = blk;
    sigaction(SIGUSR1, &sa, NULL);

    sigemptyset(&wmask);
    while (!got_ack) sigsuspend(&wmask);
    got_ack = 0;

    int err = 0;
    if (argc <= 1)
    {
        if (send_all(rx, STDIN_FILENO, &wmask) < 0) err = 1;
    }
    else
    {
        for (int i = 1; i < argc && !err; i++)
        {
            int fd = open(argv[i], O_RDONLY);
            if (fd < 0) { perror(argv[i]); err = 1; break; }
            if (send_all(rx, fd, &wmask) < 0) err = 1;
            close(fd);
        }
    }

    kill(rx, SIGTERM);
    return err;
}

int run_receiver(pid_t tx)
{
    sigset_t blk, wmask;
    sigemptyset(&blk);
    sigaddset(&blk, SIGUSR1);
    sigaddset(&blk, SIGUSR2);
    sigaddset(&blk, SIGTERM);
    sigprocmask(SIG_BLOCK, &blk, NULL);

    struct sigaction sa = {0};
    sa.sa_handler = on_bit;
    sa.sa_mask = blk;
    sigaction(SIGUSR1, &sa, NULL);
    sigaction(SIGUSR2, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    sigemptyset(&wmask);
    kill(tx, SIGUSR1);

    unsigned char out[1024];
    int pos = 0, bit = 7;
    unsigned char ch = 0;

    while (1)
    {
        while (rx_bit == -1 && !got_term)
            sigsuspend(&wmask);

        if (got_term)
        {
            if (pos > 0) write(STDOUT_FILENO, out, (size_t)pos);
            return 0;
        }

        if (rx_bit == 1) ch |= (unsigned char)(1U << bit);
        rx_bit = -1;
        bit--;

        if (bit < 0)
        {
            out[pos++] = ch;
            ch = 0;
            bit = 7;
            if (pos == (int)sizeof(out))
            {
                write(STDOUT_FILENO, out, sizeof(out));
                pos = 0;
            }
        }
        kill(tx, SIGUSR1);
    }
}

int main (int argc, char* argv[])
{
    sigset_t init, old;
    sigemptyset(&init);
    sigaddset(&init, SIGUSR1);
    sigprocmask(SIG_BLOCK, &init, &old);

    pid_t tx = getpid();
    pid_t pid = fork();
    if (pid < 0)
    {
        perror("fork");
        return 1;
    }
    if (pid == 0)
    {
        sigprocmask(SIG_SETMASK, &old, NULL);
        _exit(run_receiver(tx));
    }

    sigprocmask(SIG_SETMASK, &old, NULL);
    int rc = run_sender(argc, argv, pid);
    waitpid(pid, NULL, 0);
    return rc;
}
