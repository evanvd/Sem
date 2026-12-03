#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int copy_fd(int fd)
{
    char buf[1024];
    ssize_t bytes_read;

    while ((bytes_read = read(fd, buf, sizeof(buf))) > 0)
    {
        ssize_t offset = 0;
        while (offset < bytes_read)
        {
            ssize_t w = write(STDOUT_FILENO, buf + offset, (size_t)(bytes_read - offset));
            if (w < 0)
            {
                perror("write");
                return -1;
            }
            offset += w;
        }
    }

    if (bytes_read < 0)
    {
        perror("read");
        return -1;
    }

    return 0;
}

int main (int argc, char* argv[])
{
    if (argc == 1)
    {
        if (copy_fd(STDIN_FILENO) < 0)
        {
            return 1;
        }
        return 0;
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
        if (copy_fd(fd) < 0)
        {
            err = 1;
        }
        close(fd);
    }

    return err;
}
