#include <stdio.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <unistd.h>

#define PROCS 10
#define ITERS 100000

int main ()
{
    int shmid = shmget(IPC_PRIVATE, sizeof(int), IPC_CREAT | 0666);
    int semid = semget(IPC_PRIVATE, 1, IPC_CREAT | 0666);
    int* cnt = shmat(shmid, NULL, 0);
    *cnt = 0;

    struct sembuf init = {0, 1, 0};
    semop(semid, &init, 1);

    for (int i = 0; i < PROCS; i++)
    {
        pid_t pid = fork();
        if (pid == 0)
        {
            struct sembuf p = {0, -1, 0};
            struct sembuf v = {0, 1, 0};
            for (int j = 0; j < ITERS; j++)
            {
                semop(semid, &p, 1);
                (*cnt)++;
                semop(semid, &v, 1);
            }
            shmdt(cnt);
            _exit(0);
        }
    }

    for (int i = 0; i < PROCS; i++) wait(NULL);
    printf("Counter: %d\n", *cnt);

    shmdt(cnt);
    shmctl(shmid, IPC_RMID, NULL);
    semctl(semid, 0, IPC_RMID);
    return 0;
}
