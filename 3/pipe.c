/* int fds[2];
// int pipe(int fds[2])
// if(pipe(fds)<0) {perror("pipe");}
|     |           ---> 
|  .--|---->w |   fifo    |R->|
|  .--|----------------------| */
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>

int main(){

    int fds[2];
    if (pipe(fds) == -1) 
    {
        perror("pipe");
        return 1;
    }
    int pipe(int fds[2]);    
    
    pid_t pid = fork();

    if (pid == 0)
    {
        close(fds[1]);
        char buf[128];
        read(fds[0],buf,sizeof(buf) - 1);
        buf[sizeof(buf)] = '\0';
        printf(buf);
    }
    else
    {
        const char msg[] = "Hello world";
        write(fds[1], msg, strlen(msg));
        close(fds[0]);  
        wait(NULL);
    }
}