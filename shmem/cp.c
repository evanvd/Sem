#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

int main (int argc, char* argv[])
{
    if (argc < 3)
    {
        printf("incorrect usage of %s\n", argv[0]);
        return 1;
    }

    int src = open(argv[1], O_RDONLY);
    int dst = open(argv[2], O_CREAT | O_RDWR | O_TRUNC, 0666);
    if (src < 0 || dst < 0)
    {
        perror("open");
        return 1;
    }

    struct stat st;
    if (fstat(src, &st) < 0)
    {
        perror("fstat");
        return 1;
    }

    if (st.st_size > 0)
    {
        ftruncate(dst, st.st_size);
        void* s = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, src, 0);
        void* d = mmap(NULL, (size_t)st.st_size, PROT_WRITE, MAP_SHARED, dst, 0);
        if (s == MAP_FAILED || d == MAP_FAILED)
        {
            perror("mmap");
            return 1;
        }
        memcpy(d, s, (size_t)st.st_size);
        munmap(d, (size_t)st.st_size);
        munmap(s, (size_t)st.st_size);
    }

    close(dst);
    close(src);
    return 0;
}
