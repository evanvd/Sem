#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main (int argc, char* argv[])
{
    if (argc < 2)
    {
        printf("incorrect usage of %s\n", argv[0]);
        return 1;
    }

    int fds[2];
    if (pipe(fds) == -1)
    {
        perror("pipe");
        return 1;
    }

    pid_t pid = fork();
    if (pid < 0)
    {
        perror("fork");
        return 1;
    }

    if (pid == 0)
    {
        close(fds[0]);
        dup2(fds[1], STDOUT_FILENO);
        close(fds[1]);
        execvp(argv[1], argv + 1);
        perror("execvp");
        _exit(1);
    }
    else
    {
        close(fds[1]);
        char buf[256];
        ssize_t bytes_read;
        while ((bytes_read = read(fds[0], buf, sizeof(buf))) > 0)
        {
            write(STDOUT_FILENO, buf, (size_t)bytes_read);
        }
        close(fds[0]);
        wait(NULL);
    }

    return 0;
}
