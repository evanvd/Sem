#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

int main (int argc, char* argv[])
{
    if (argc < 2) 
    {                                                                                                                            
            printf("Использование: %s <количество_процессов>\n", argv[0]);
            return 1;
    }
    for (int i = 0; i < atoi(argv[1]); i++) 
    {
        pid_t pid = fork();
        if (pid == 0)
        {
            printf("child %d\n", getpid());
            sleep(1);
            _exit(0);
        }  
        else
        {
            printf("parent %d\n", getpid());
            sleep(1);
        }
    }
    return(0);
}
