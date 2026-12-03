#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>


#define FIFO_PATH "/tmp/my_echo_fifo"

int run_writer(int n);
int run_reader();

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("incorrect usage of %s\n", argv[0]);
        return 1;
    }
    if (strcmp(argv[1], "writer") == 0)
    {
        if (argc < 3)
        {
            printf("incorrect usage of %s\n", argv[0]);
            return 1;
        }
        int n = atoi(argv[2]);
        if (n < 0) n = 0;
        return run_writer(n);
    }
    else if (strcmp(argv[1], "reader") == 0)
    {
        return run_reader();
    }
    else
    {
        printf("incorrect usage of %s\n", argv[0]);
        return 1;
    }
}

int run_writer(int n)
{
    mkfifo(FIFO_PATH, 0666);

    int fd = open(FIFO_PATH, O_WRONLY);
    
    for (int i = 0; i < n; i++)
    {
        char buffer[100];
        snprintf(buffer, sizeof(buffer), "Message %d, HI\n", i + 1);
        write(fd, buffer, strlen(buffer));
    }
    close(fd);
    return 0;
}

int run_reader()
{
    mkfifo(FIFO_PATH, 0666);
    int fd = open(FIFO_PATH, O_RDONLY);    
    FILE* f = fdopen(fd, "r");
    char line[256];
    int num = 1;
    while (fgets(line, sizeof(line), f) != NULL)
    {
        printf("%d: %s", num++, line);
    }

    fclose(f);    
    unlink(FIFO_PATH);
    return 0;
}