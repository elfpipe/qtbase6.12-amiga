// libctest.c
#include <stdio.h>
#include <unistd.h>
#include <poll.h>
#include <time.h>
#include <fcntl.h>

int main(void)
{
    int fds[2];
    if (pipe(fds)) { perror("pipe"); return 1; }
    fcntl(fds[0], F_SETFL, O_NONBLOCK);

    struct timespec a, b;
    clock_gettime(CLOCK_MONOTONIC, &a);

    struct pollfd p = { fds[0], POLLIN, 0 };
    int r = poll(&p, 1, 500);             // should time out after ~500 ms
    clock_gettime(CLOCK_MONOTONIC, &b);
    printf("poll timeout: r=%d elapsed=%ld ms\n", r,
           (b.tv_sec - a.tv_sec) * 1000 + (b.tv_nsec - a.tv_nsec) / 1000000);

    write(fds[1], "x", 1);
    r = poll(&p, 1, 500);                 // should return 1 immediately
    printf("poll after write: r=%d revents=0x%x\n", r, p.revents);
    return 0;
}