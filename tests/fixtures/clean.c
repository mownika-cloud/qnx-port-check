#include <stdio.h>
#include <poll.h>

/* mentions of fork() and epoll_wait() inside comments must be ignored */
int main(void) {
    const char *s = "fork() epoll_wait( itoa(";  /* strings must be ignored */
    struct pollfd p = {0, POLLIN, 0};
    int my_fork = 1;          /* identifier containing the word is not a call */
    int forked(void);         /* "forked" is a different word */
    puts(s);
    (void)p; (void)my_fork;
    return 0;
}
