#include <fcntl.h>
#include <semaphore.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#define BUF_SZ 1024
#define SLOTS  8

typedef struct {
    char buf[SLOTS][BUF_SZ];
    size_t len[SLOTS];
    size_t head;
    size_t tail;
    sem_t free_sem;
    sem_t used_sem;
} Ring;

void send_fd(int fd, Ring* r)
{
    char tmp[BUF_SZ];
    ssize_t bytes_read;
    while ((bytes_read = read(fd, tmp, sizeof(tmp))) > 0)
    {
        sem_wait(&r->free_sem);
        memcpy(r->buf[r->head], tmp, (size_t)bytes_read);
        r->len[r->head] = (size_t)bytes_read;
        r->head = (r->head + 1) % SLOTS;
        sem_post(&r->used_sem);
    }
}

int main (int argc, char* argv[])
{
    Ring* r = mmap(NULL, sizeof(Ring), PROT_READ | PROT_WRITE,
                   MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (r == MAP_FAILED)
    {
        perror("mmap");
        return 1;
    }

    r->head = 0;
    r->tail = 0;
    sem_init(&r->free_sem, 1, SLOTS);
    sem_init(&r->used_sem, 1, 0);

    pid_t pid = fork();
    if (pid == 0)
    {
        if (argc <= 1)
        {
            send_fd(STDIN_FILENO, r);
        }
        else
        {
            for (int i = 1; i < argc; i++)
            {
                int fd = open(argv[i], O_RDONLY);
                if (fd < 0) { perror(argv[i]); continue; }
                send_fd(fd, r);
                close(fd);
            }
        }
        sem_wait(&r->free_sem);
        r->len[r->head] = 0;
        r->head = (r->head + 1) % SLOTS;
        sem_post(&r->used_sem);
        _exit(0);
    }

    while (1)
    {
        sem_wait(&r->used_sem);
        size_t n = r->len[r->tail];
        if (n == 0)
        {
            sem_post(&r->free_sem);
            break;
        }
        write(STDOUT_FILENO, r->buf[r->tail], n);
        r->tail = (r->tail + 1) % SLOTS;
        sem_post(&r->free_sem);
    }

    waitpid(pid, NULL, 0);
    sem_destroy(&r->used_sem);
    sem_destroy(&r->free_sem);
    munmap(r, sizeof(Ring));
    return 0;
}
