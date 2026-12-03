#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/sendfile.h>
#include <unistd.h>

int send_fd(int fd)
{
    off_t off = 0;
    while (1)
    {
        ssize_t n = sendfile(STDOUT_FILENO, fd, &off, 4096);
        if (n == 0) return 0;
        if (n < 0)
        {
            if (errno == ESPIPE)
            {
                fprintf(stderr, "sendfile not supported on pipe/stdin\n");
                return 0;
            }
            perror("sendfile");
            return 1;
        }
    }
}

int main (int argc, char* argv[])
{
    if (argc == 1)
    {
        return send_fd(STDIN_FILENO);
    }

    int err = 0;
    for (int i = 1; i < argc; i++)
    {
        int fd = open(argv[i], O_RDONLY);
        if (fd < 0)
        {
            perror(argv[i]);
            err = 1;
            continue;
        }
        if (send_fd(fd)) err = 1;
        close(fd);
    }
    return err;
}
