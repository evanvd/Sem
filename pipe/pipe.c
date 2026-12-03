#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main ()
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
        close(fds[1]);
        char buf[128] = {0};
        read(fds[0], buf, sizeof(buf) - 1);
        close(fds[0]);
        printf("%s\n", buf);
    }
    else
    {
        const char msg[] = "Hello world";
        write(fds[1], msg, strlen(msg));
        close(fds[0]);
        close(fds[1]);
        wait(NULL);
    }

    return 0;
}
