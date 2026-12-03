#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/epoll.h>
#include <sys/wait.h>
#include <unistd.h>

#define WORKERS 10
#define BUF_SZ  16384

typedef struct {
    int rfd, wfd;
    char buf[BUF_SZ];
    size_t head, tail, cnt;
    int r_on, w_on, eof, closed;
} Hop;

void set_nb(int fd)
{
    fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
}

void pump(int in, int out)
{
    char b[4096];
    ssize_t n;
    while ((n = read(in, b, sizeof(b))) > 0)
    {
        ssize_t off = 0;
        while (off < n)
        {
            ssize_t w = write(out, b + off, (size_t)(n - off));
            if (w <= 0) return;
            off += w;
        }
    }
}

void sync_ep(int ep, Hop* h, int idx)
{
    int want_r = !h->eof && h->cnt < BUF_SZ && h->rfd >= 0;
    if (want_r && !h->r_on)
    {
        struct epoll_event ev = {.events = EPOLLIN, .data.u32 = (uint32_t)(idx * 2)};
        epoll_ctl(ep, EPOLL_CTL_ADD, h->rfd, &ev);
        h->r_on = 1;
    }
    else if (!want_r && h->r_on)
    {
        epoll_ctl(ep, EPOLL_CTL_DEL, h->rfd, NULL);
        h->r_on = 0;
    }

    int want_w = !h->closed && h->cnt > 0 && h->wfd >= 0;
    if (want_w && !h->w_on)
    {
        struct epoll_event ev = {.events = EPOLLOUT, .data.u32 = (uint32_t)(idx * 2 + 1)};
        epoll_ctl(ep, EPOLL_CTL_ADD, h->wfd, &ev);
        h->w_on = 1;
    }
    else if (!want_w && h->w_on)
    {
        epoll_ctl(ep, EPOLL_CTL_DEL, h->wfd, NULL);
        h->w_on = 0;
    }
}

void close_r(int ep, Hop* h)
{
    if (h->r_on) { epoll_ctl(ep, EPOLL_CTL_DEL, h->rfd, NULL); h->r_on = 0; }
    if (h->rfd >= 0) { close(h->rfd); h->rfd = -1; }
}

void close_w(int ep, Hop* h)
{
    if (h->w_on) { epoll_ctl(ep, EPOLL_CTL_DEL, h->wfd, NULL); h->w_on = 0; }
    if (h->wfd >= 0) { close(h->wfd); h->wfd = -1; }
    h->closed = 1;
}

int main (int argc, char* argv[])
{
    int pairs = WORKERS - 1;
    int up[WORKERS - 1][2], dn[WORKERS - 1][2];

    for (int i = 0; i < pairs; i++)
    {
        pipe(up[i]);
        pipe(dn[i]);
    }

    for (int i = 0; i < WORKERS; i++)
    {
        pid_t pid = fork();
        if (pid == 0)
        {
            int in = (i == 0) ? STDIN_FILENO : dn[i - 1][0];
            int out = (i == WORKERS - 1) ? STDOUT_FILENO : up[i][1];
            for (int k = 0; k < pairs; k++)
            {
                if (up[k][0] != in && up[k][0] != out) close(up[k][0]);
                if (up[k][1] != in && up[k][1] != out) close(up[k][1]);
                if (dn[k][0] != in && dn[k][0] != out) close(dn[k][0]);
                if (dn[k][1] != in && dn[k][1] != out) close(dn[k][1]);
            }
            if (i == 0 && argc > 1)
            {
                for (int a = 1; a < argc; a++)
                {
                    int fd = open(argv[a], O_RDONLY);
                    if (fd >= 0) { pump(fd, out); close(fd); }
                }
            }
            else
            {
                pump(in, out);
            }
            if (in != STDIN_FILENO) close(in);
            if (out != STDOUT_FILENO) close(out);
            _exit(0);
        }
    }

    int ep = epoll_create1(0);
    Hop hops[WORKERS - 1];
    for (int k = 0; k < pairs; k++)
    {
        close(up[k][1]);
        close(dn[k][0]);
        hops[k] = (Hop){.rfd = up[k][0], .wfd = dn[k][1]};
        set_nb(hops[k].rfd);
        set_nb(hops[k].wfd);
        sync_ep(ep, &hops[k], k);
    }

    struct epoll_event evs[32];
    int active = pairs;
    while (active > 0)
    {
        int nfds = epoll_wait(ep, evs, 32, -1);
        if (nfds < 0)
        {
            if (errno == EINTR) continue;
            break;
        }
        for (int i = 0; i < nfds; i++)
        {
            int idx = (int)(evs[i].data.u32 / 2);
            int is_wr = (int)(evs[i].data.u32 % 2);
            Hop* h = &hops[idx];

            if (!is_wr)
            {
                while (h->cnt < BUF_SZ && !h->eof)
                {
                    size_t span = (h->head >= h->tail) ? (BUF_SZ - h->head) : (h->tail - h->head);
                    ssize_t n = read(h->rfd, h->buf + h->head, span);
                    if (n > 0)
                    {
                        h->head = (h->head + (size_t)n) % BUF_SZ;
                        h->cnt += (size_t)n;
                    }
                    else if (n == 0)
                    {
                        h->eof = 1;
                        close_r(ep, h);
                        break;
                    }
                    else if (errno == EAGAIN || errno == EWOULDBLOCK)
                    {
                        break;
                    }
                    else
                    {
                        h->eof = 1;
                        close_r(ep, h);
                        break;
                    }
                }
            }
            else
            {
                while (h->cnt > 0 && !h->closed)
                {
                    size_t span = (h->tail < h->head) ? (h->head - h->tail) : (BUF_SZ - h->tail);
                    ssize_t n = write(h->wfd, h->buf + h->tail, span);
                    if (n > 0)
                    {
                        h->tail = (h->tail + (size_t)n) % BUF_SZ;
                        h->cnt -= (size_t)n;
                    }
                    else if (errno == EAGAIN || errno == EWOULDBLOCK)
                    {
                        break;
                    }
                    else
                    {
                        h->cnt = 0;
                        close_w(ep, h);
                        break;
                    }
                }
            }
        }

        active = 0;
        for (int k = 0; k < pairs; k++)
        {
            Hop* h = &hops[k];
            if (h->eof && h->cnt == 0 && !h->closed) close_w(ep, h);
            sync_ep(ep, h, k);
            if (!(h->eof && h->cnt == 0 && h->closed)) active++;
        }
    }

    close(ep);
    for (int i = 0; i < WORKERS; i++) wait(NULL);
    return 0;
}
