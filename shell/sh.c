#include "sh.h"

#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_CMDS 32
#define MAX_ARGS 64

static volatile sig_atomic_t child_pid = -1;

void on_sigint(int sig)
{
    (void)sig;
    if (child_pid > 0)
    {
        kill((pid_t)child_pid, SIGINT);
    }
    else
    {
        write(STDOUT_FILENO, "\n", 1);
    }
}

int parse_cmds(char* line, char* cmds[MAX_CMDS][MAX_ARGS])
{
    int ncmds = 0, nargs = 0;
    char* p = line;

    while (*p)
    {
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p) break;

        if (*p == '|')
        {
            if (nargs == 0)
            {
                fprintf(stderr, "syntax error near '|'\n");
                return -1;
            }
            cmds[ncmds][nargs] = NULL;
            ncmds++;
            nargs = 0;
            if (ncmds >= MAX_CMDS) return -1;
            p++;
            continue;
        }

        if (nargs >= MAX_ARGS - 1) return -1;
        cmds[ncmds][nargs++] = p;
        while (*p && !isspace((unsigned char)*p) && *p != '|') p++;
        if (*p == '|')
        {
            cmds[ncmds][nargs] = NULL;
            ncmds++;
            nargs = 0;
            if (ncmds >= MAX_CMDS) return -1;
            *p++ = '\0';
        }
        else if (*p)
        {
            *p++ = '\0';
        }
    }

    if (nargs == 0 && ncmds > 0)
    {
        fprintf(stderr, "trailing '|'\n");
        return -1;
    }
    if (nargs == 0) return 0;

    cmds[ncmds][nargs] = NULL;
    return ncmds + 1;
}

int exec_chain(char* cmds[MAX_CMDS][MAX_ARGS], int n)
{
    struct sigaction sa = {0}, old = {0};
    sa.sa_handler = on_sigint;
    sa.sa_flags = SA_RESTART;
    sigaction(SIGINT, &sa, &old);

    int prev_rd = -1;
    for (int i = 0; i < n; i++)
    {
        int fds[2] = {-1, -1};
        if (i + 1 < n && pipe(fds) < 0)
        {
            perror("pipe");
            if (prev_rd >= 0) close(prev_rd);
            sigaction(SIGINT, &old, NULL);
            return 1;
        }

        pid_t pid = fork();
        if (pid == 0)
        {
            sigaction(SIGINT, &old, NULL);
            if (prev_rd >= 0)
            {
                dup2(prev_rd, STDIN_FILENO);
                close(prev_rd);
            }
            if (fds[1] >= 0)
            {
                close(fds[0]);
                dup2(fds[1], STDOUT_FILENO);
                close(fds[1]);
            }
            execvp(cmds[i][0], cmds[i]);
            perror(cmds[i][0]);
            _exit(127);
        }

        if (prev_rd >= 0) close(prev_rd);
        if (fds[1] >= 0) close(fds[1]);
        prev_rd = fds[0];
        if (n == 1) child_pid = pid;
    }

    for (int i = 0; i < n; i++) wait(NULL);
    child_pid = -1;
    sigaction(SIGINT, &old, NULL);
    return 0;
}

int run_single_command(char** argv)
{
    if (!argv || !argv[0]) return 0;
    char* cmds[MAX_CMDS][MAX_ARGS];
    int i = 0;
    while (argv[i] && i < MAX_ARGS - 1)
    {
        cmds[0][i] = argv[i];
        i++;
    }
    cmds[0][i] = NULL;
    return exec_chain(cmds, 1);
}

int run_interactive_loop()
{
    char* line = NULL;
    size_t cap = 0;
    char* cmds[MAX_CMDS][MAX_ARGS];

    while (1)
    {
        printf("$ ");
        fflush(stdout);
        if (getline(&line, &cap, stdin) < 0)
        {
            if (feof(stdin)) putchar('\n');
            break;
        }
        int n = parse_cmds(line, cmds);
        if (n <= 0) continue;
        if (n == 1 && strcmp(cmds[0][0], "exit") == 0) break;
        exec_chain(cmds, n);
    }

    free(line);
    return 0;
}
