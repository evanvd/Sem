#include <fcntl.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

void copy_fd(int in, int out)
{
    char buf[1024];
    ssize_t bytes_read;
    while ((bytes_read = read(in, buf, sizeof(buf))) > 0)
    {
        ssize_t off = 0;
        while (off < bytes_read)
        {
            ssize_t w = write(out, buf + off, (size_t)(bytes_read - off));
            if (w < 0) return;
            off += w;
        }
    }
}

int main (int argc, char* argv[])
{
    int fds[2];
    if (pipe(fds) == -1)
    {
        perror("pipe");
        return 1;
    }

    pid_t pid = fork();
    if (pid == 0)
    {
        close(fds[0]);
        if (argc == 1)
        {
            copy_fd(STDIN_FILENO, fds[1]);
        }
        else
        {
            for (int i = 1; i < argc; i++)
            {
                int fd = open(argv[i], O_RDONLY);
                if (fd < 0) { perror(argv[i]); continue; }
                copy_fd(fd, fds[1]);
                close(fd);
            }
        }
        close(fds[1]);
        _exit(0);
    }
    else
    {
        close(fds[1]);
        copy_fd(fds[0], STDOUT_FILENO);
        close(fds[0]);
        wait(NULL);
    }

    return 0;
}
