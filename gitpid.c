#include <stdio.h>
#include <unistd.h>

int main ()
{    
    printf("hello ");
    pid_t pid = fork();
    printf("world\n");
    return 0;
}
