#include <stdio.h>
#include <sys/sem.h>
#include <sys/wait.h>
#include <unistd.h>

#define N    100
#define LAPS 3

int main ()
{
    int sid = semget(IPC_PRIVATE, 2, IPC_CREAT | 0666);
    struct sembuf init_ready = {0, N, 0};
    semop(sid, &init_ready, 1);

    for (int i = 0; i < N; i++)
    {
        pid_t pid = fork();
        if (pid == 0)
        {
            for (int l = 0; l < LAPS; l++)
            {
                struct sembuf wait_done = {1, 0, 0};
                struct sembuf dec_ready = {0, -1, 0};
                struct sembuf wait_ready = {0, 0, 0};
                struct sembuf inc_done = {1, 1, 0};

                semop(sid, &wait_done, 1);
                write(STDOUT_FILENO, "ready\n", 6);
                semop(sid, &dec_ready, 1);
                semop(sid, &wait_ready, 1);
                write(STDOUT_FILENO, "run!\n", 5);
                semop(sid, &inc_done, 1);
            }
            _exit(0);
        }
    }

    for (int l = 0; l < LAPS; l++)
    {
        struct sembuf reset_done = {1, -N, 0};
        semop(sid, &reset_done, 1);
        semop(sid, &init_ready, 1);
    }

    for (int i = 0; i < N; i++) wait(NULL);
    semctl(sid, 0, IPC_RMID);
    return 0;
}
