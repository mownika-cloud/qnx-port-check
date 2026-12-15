/* Sample Linux-only program used to test qnx-port-check. */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/inotify.h>
#include <sys/timerfd.h>

int main(void) {
    char buf[32];
    int ep = epoll_create1(0);            /* line 12: epoll */
    int ev = eventfd(0, 0);               /* line 13: eventfd */
    int tf = timerfd_create(1, 0);        /* line 14: timerfd */
    int in = inotify_init();              /* line 15: inotify */
    itoa(42, buf, 10);                    /* line 16: removed in 8.0 */
    if (fork() == 0) { _exit(0); }        /* line 17: fork */
    epoll_wait(ep, NULL, 0, -1);          /* line 18: epoll_wait */
    (void)ev; (void)tf; (void)in;
    return 0;
}
