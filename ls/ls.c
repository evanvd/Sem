#include <dirent.h>
#include <errno.h>
#include <getopt.h>
#include <grp.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    int one;
    int long_fmt;
    int inode;
    int num_ids;
    int all;
    int rec;
} Opts;

int cmp_str(const void* a, const void* b)
{
    return strcmp(*(const char* const*)a, *(const char* const*)b);
}

void print_perms(mode_t m)
{
    putchar(S_ISDIR(m) ? 'd' : S_ISLNK(m) ? 'l' : '-');
    putchar((m & S_IRUSR) ? 'r' : '-');
    putchar((m & S_IWUSR) ? 'w' : '-');
    putchar((m & S_IXUSR) ? 'x' : '-');
    putchar((m & S_IRGRP) ? 'r' : '-');
    putchar((m & S_IWGRP) ? 'w' : '-');
    putchar((m & S_IXGRP) ? 'x' : '-');
    putchar((m & S_IROTH) ? 'r' : '-');
    putchar((m & S_IWOTH) ? 'w' : '-');
    putchar((m & S_IXOTH) ? 'x' : '-');
}

void print_long(const char* path, const char* name, const struct stat* st, const Opts* o)
{
    if (o->inode)
    {
        printf("%llu ", (unsigned long long)st->st_ino);
    }
    print_perms(st->st_mode);
    printf(" %lu", (unsigned long)st->st_nlink);

    if (o->num_ids)
    {
        printf(" %u %u", st->st_uid, st->st_gid);
    }
    else
    {
        struct passwd* pw = getpwuid(st->st_uid);
        struct group* gr = getgrgid(st->st_gid);
        if (pw) printf(" %s", pw->pw_name);
        else printf(" %u", st->st_uid);
        if (gr) printf(" %s", gr->gr_name);
        else printf(" %u", st->st_gid);
    }

    char tbuf[64] = "??? ?? ??:??";
    struct tm tm_info;
    if (localtime_r(&st->st_mtime, &tm_info))
    {
        strftime(tbuf, sizeof(tbuf), "%b %e %H:%M", &tm_info);
    }

    printf(" %lld %s %s", (long long)st->st_size, tbuf, name);

    if (S_ISLNK(st->st_mode))
    {
        char link[4096];
        ssize_t n = readlink(path, link, sizeof(link) - 1);
        if (n >= 0)
        {
            link[n] = '\0';
            printf(" -> %s", link);
        }
    }
    putchar('\n');
}

void show_dir(const char* path, const Opts* o, int header)
{
    DIR* d = opendir(path);
    if (!d)
    {
        fprintf(stderr, "cannot open %s: %s\n", path, strerror(errno));
        return;
    }

    if (header)
    {
        printf("%s:\n", path);
    }

    size_t cap = 64, cnt = 0;
    char** names = malloc(cap * sizeof(char*));
    struct dirent* ent;

    while ((ent = readdir(d)) != NULL)
    {
        if (!o->all && ent->d_name[0] == '.')
        {
            continue;
        }
        if (cnt == cap)
        {
            cap *= 2;
            names = realloc(names, cap * sizeof(char*));
        }
        names[cnt++] = strdup(ent->d_name);
    }
    closedir(d);

    qsort(names, cnt, sizeof(char*), cmp_str);

    int inline_printed = 0;
    for (size_t i = 0; i < cnt; i++)
    {
        char full[4096];
        snprintf(full, sizeof(full), "%s/%s", path, names[i]);
        struct stat st;
        if (lstat(full, &st) < 0)
        {
            perror(full);
            continue;
        }
        if (o->long_fmt)
        {
            print_long(full, names[i], &st, o);
        }
        else
        {
            if (o->inode)
            {
                printf("%llu ", (unsigned long long)st.st_ino);
            }
            printf("%s%c", names[i], o->one ? '\n' : ' ');
            if (!o->one) inline_printed = 1;
        }
    }
    if (!o->long_fmt && !o->one && inline_printed)
    {
        putchar('\n');
    }

    if (o->rec)
    {
        for (size_t i = 0; i < cnt; i++)
        {
            if (strcmp(names[i], ".") == 0 || strcmp(names[i], "..") == 0)
            {
                continue;
            }
            char full[4096];
            snprintf(full, sizeof(full), "%s/%s", path, names[i]);
            struct stat st;
            if (lstat(full, &st) == 0 && S_ISDIR(st.st_mode))
            {
                putchar('\n');
                show_dir(full, o, 1);
            }
        }
    }

    for (size_t i = 0; i < cnt; i++)
    {
        free(names[i]);
    }
    free(names);
}

int main (int argc, char* argv[])
{
    Opts o = {0};
    int c;
    while ((c = getopt(argc, argv, "1linaR")) != -1)
    {
        if (c == '1') o.one = 1;
        else if (c == 'l') o.long_fmt = 1;
        else if (c == 'i') o.inode = 1;
        else if (c == 'n') { o.num_ids = 1; o.long_fmt = 1; }
        else if (c == 'a') o.all = 1;
        else if (c == 'R') o.rec = 1;
        else return 1;
    }

    if (optind == argc)
    {
        show_dir(".", &o, o.rec);
        return 0;
    }

    int multi = (argc - optind) > 1;
    for (int i = optind; i < argc; i++)
    {
        struct stat st;
        if (lstat(argv[i], &st) < 0)
        {
            perror(argv[i]);
            continue;
        }
        if (S_ISDIR(st.st_mode))
        {
            if (i > optind) putchar('\n');
            show_dir(argv[i], &o, multi || o.rec);
        }
        else if (o.long_fmt)
        {
            print_long(argv[i], argv[i], &st, &o);
        }
        else
        {
            if (o.inode) printf("%llu ", (unsigned long long)st.st_ino);
            printf("%s\n", argv[i]);
        }
    }
    return 0;
}
