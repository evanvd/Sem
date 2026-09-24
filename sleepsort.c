#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/wait.h>

int main (int argc, char* argv[])
{
    if (argc < 2) 
    {                                                                                                                            
            printf("incorrect usage of %s \n", argv[0]);
            return 1;
    }

    int n = argc - 1;                                                                                                
    for (int i = 1; i < argc; i++) 
    {                                                                                                           
        int val = atoi(argv[i]);                                                                                                                  
        pid_t pid = fork();                                                                                                                    
        if (pid == 0) 
        {                                                                                                                                                                                           
            usleep(val * 100000);
            printf("%d ", val);
            fflush(stdout);
            _exit(0); 
        }
    }
    for (int i = 0; i < n; i++) 
    {
        wait(NULL);
    }
    
    return 0;
}

