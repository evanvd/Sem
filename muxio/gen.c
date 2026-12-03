#include <stdio.h>
#include <stdlib.h>

int main (int argc, char* argv[])
{
    if (argc < 3)
    {
        printf("incorrect usage of %s\n", argv[0]);
        return 1;
    }

    int n_out = atoi(argv[1]);
    int n_err = atoi(argv[2]);

    for (int i = 0; i < n_out; i++)
    {
        fprintf(stdout, "out %d\n", i);
    }
    for (int i = 0; i < n_err; i++)
    {
        fprintf(stderr, "err %d\n", i);
    }
    return 0;
}
