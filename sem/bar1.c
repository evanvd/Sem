#include <stdio.h>
#include <string.h>
#include <sys/sem.h>
#include <sys/wait.h>
#include <unistd.h>

#define N 20

int main (int argc, char* argv[])
{
    int use_sem = !(argc > 1 && strcmp(argv[1], "false") == 0);
    int sid = -1;

    if (use_sem)
    {
        sid = semget(IPC_PRIVATE, 1, IPC_CREAT | 0666);
        struct sembuf init = {0, N, 0};
        semop(sid, &init, 1);
    }

    for (int i = 0; i < N; i++)
    {
        pid_t pid = fork();
        if (pid == 0)
        {
            write(STDOUT_FILENO, "ready\n", 6);
            if (use_sem)
            {
                struct sembuf dec = {0, -1, 0};
                struct sembuf wait0 = {0, 0, 0};
                semop(sid, &dec, 1);
                semop(sid, &wait0, 1);
            }
            write(STDOUT_FILENO, "run!\n", 5);
            _exit(0);
        }
    }

    for (int i = 0; i < N; i++) wait(NULL);
    if (use_sem) semctl(sid, 0, IPC_RMID);
    return 0;
}
