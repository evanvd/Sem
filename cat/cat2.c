#include <stdio.h>

int copy_file(FILE* f)
{
    char buf[1024];
    size_t bytes_read;

    while ((bytes_read = fread(buf, 1, sizeof(buf), f)) > 0)
    {
        if (fwrite(buf, 1, bytes_read, stdout) < bytes_read)
        {
            perror("fwrite");
            return -1;
        }
    }

    if (ferror(f))
    {
        perror("fread");
        return -1;
    }

    return 0;
}

int main (int argc, char* argv[])
{
    if (argc == 1)
    {
        if (copy_file(stdin) < 0)
        {
            return 1;
        }
        return 0;
    }

    int err = 0;
    for (int i = 1; i < argc; i++)
    {
        FILE* f = fopen(argv[i], "rb");
        if (!f)
        {
            perror(argv[i]);
            err = 1;
            continue;
        }
        if (copy_file(f) < 0)
        {
            err = 1;
        }
        fclose(f);
    }

    return err;
}
