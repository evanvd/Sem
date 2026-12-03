#include <fcntl.h>
#include <semaphore.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define N 20

int main (int argc, char* argv[])
{
    int use_sem = !(argc > 1 && strcmp(argv[1], "false") == 0);
    sem_t* s = NULL;

    if (use_sem)
    {
        s = sem_open("/my_sem_lock", O_CREAT, 0666, 1);
        if (s == SEM_FAILED)
        {
            perror("sem_open");
            return 1;
        }
    }

    for (int i = 0; i < N; i++)
    {
        pid_t pid = fork();
        if (pid == 0)
        {
            if (use_sem) sem_wait(s);
            char buf[64];
            int len = snprintf(buf, sizeof(buf), "pid %d ", getpid());
            write(STDOUT_FILENO, buf, (size_t)len);
            write(STDOUT_FILENO, "hello\n", 6);
            if (use_sem) sem_post(s);
            _exit(0);
        }
    }

    for (int i = 0; i < N; i++) wait(NULL);

    if (use_sem)
    {
        sem_close(s);
        sem_unlink("/my_sem_lock");
    }
    return 0;
}
