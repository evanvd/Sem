#include <stdio.h>
#include <stdlib.h>
#include <sys/msg.h>
#include <sys/wait.h>
#include <unistd.h>

#define MSG_DONE  1
#define MSG_REG   2
#define MSG_BATON 3

void referee(int qid, int n)
{
    long type;
    for (int i = 0; i < n; i++)
    {
        msgrcv(qid, &type, 0, MSG_REG, 0);
        printf("referee: runner %d/%d ready\n", i + 1, n);
    }
    type = MSG_BATON;
    msgsnd(qid, &type, 0, 0);
    msgrcv(qid, &type, 0, MSG_DONE, 0);
    printf("referee: finish\n");
}

void runner(int qid, int id, int n)
{
    long type = MSG_REG;
    msgsnd(qid, &type, 0, 0);

    msgrcv(qid, &type, 0, MSG_BATON + id - 1, 0);
    printf("runner %d/%d running\n", id, n);

    type = (id < n) ? (MSG_BATON + id) : MSG_DONE;
    msgsnd(qid, &type, 0, 0);
}

int main (int argc, char* argv[])
{
    if (argc < 2)
    {
        printf("incorrect usage of %s\n", argv[0]);
        return 1;
    }

    int n = atoi(argv[1]);
    if (n <= 0) return 0;

    int qid = msgget(IPC_PRIVATE, IPC_CREAT | 0600);
    if (qid < 0)
    {
        perror("msgget");
        return 1;
    }

    pid_t pid = fork();
    if (pid == 0)
    {
        referee(qid, n);
        _exit(0);
    }

    for (int i = 1; i <= n; i++)
    {
        pid = fork();
        if (pid == 0)
        {
            runner(qid, i, n);
            _exit(0);
        }
    }

    for (int i = 0; i < n + 1; i++) wait(NULL);
    msgctl(qid, IPC_RMID, NULL);
    return 0;
}
