/* qnx-port-check: rule table.
 *
 * Every rule below comes from QNX's published documentation (URLs in
 * `doc`). Nothing here is guessed: if the docs do not cover an API we do
 * not flag it. Severity:
 *   ERROR   - no direct QNX equivalent, code will not work as written
 *   WARN    - exists on QNX but behaves differently or needs a different
 *             link line / replacement call
 *   INFO    - build-level notice
 */
#ifndef QPC_RULES_H
#define QPC_RULES_H

typedef enum { SEV_INFO = 0, SEV_WARN = 1, SEV_ERROR = 2 } qpc_sev;

typedef struct {
    const char *id;       /* stable rule id */
    const char *token;    /* identifier to look for (whole word) */
    int         needs_call; /* 1: must be followed by '(' to count */
    qpc_sev     sev;
    const char *title;
    const char *fix;      /* what to do on QNX */
    const char *doc;      /* source of the rule */
} qpc_rule;

#define D_MATRIX "https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.qpg/topic/porting_Sys_call_replacement.html"
#define D_SHIM   "https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.qpg/topic/sysarch_Create_shim.html"
#define D_MIGR   "https://qnx.com/developers/docs/8.0/com.qnx.doc.qnxsdp.migration/topic/c_apps.html"
#define D_INOT   "https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.sys_arch/topic/fsys_events.html"

static const qpc_rule QPC_RULES[] = {
    {"QPC001", "fork", 1, SEV_WARN,
     "fork() does not copy the whole address space on QNX",
     "Use spawn() or spawnp(). Re-check any code that relies on a forked copy of memory.", D_MATRIX},

    {"QPC002", "epoll_create", 1, SEV_WARN,
     "epoll is not available; QNX uses ionotify()",
     "Replace with poll()/select(), or ionotify() with InterruptWait() (needs an event server setup).", D_MATRIX},
    {"QPC002", "epoll_create1", 1, SEV_WARN,
     "epoll is not available; QNX uses ionotify()",
     "Replace with poll()/select(), or ionotify() with InterruptWait() (needs an event server setup).", D_MATRIX},
    {"QPC002", "epoll_ctl", 1, SEV_WARN,
     "epoll is not available; QNX uses ionotify()",
     "Replace with poll()/select(), or ionotify() with InterruptWait() (needs an event server setup).", D_MATRIX},
    {"QPC002", "epoll_wait", 1, SEV_WARN,
     "epoll_wait() maps to ionotify() and InterruptWait() on QNX",
     "Replace with poll()/select(), or ionotify() with InterruptWait() (needs an event server setup).", D_MATRIX},
    {"QPC002", "epoll_pwait", 1, SEV_WARN,
     "epoll is not available; QNX uses ionotify()",
     "Replace with poll()/select(), or ionotify() with InterruptWait() (needs an event server setup).", D_MATRIX},

    {"QPC003", "inotify_init", 1, SEV_WARN,
     "inotify lives in libfsnotify.so on QNX 8.0 and behaves differently from Linux",
     "Link with -lfsnotify. Semantics follow Linux but differ because of the kernel and filesystem model; retest.", D_MIGR},
    {"QPC003", "inotify_init1", 1, SEV_WARN,
     "inotify lives in libfsnotify.so on QNX 8.0 and behaves differently from Linux",
     "Link with -lfsnotify. Semantics follow Linux but differ because of the kernel and filesystem model; retest.", D_MIGR},
    {"QPC003", "inotify_add_watch", 1, SEV_WARN,
     "inotify lives in libfsnotify.so on QNX 8.0 and behaves differently from Linux",
     "Link with -lfsnotify. Semantics follow Linux but differ because of the kernel and filesystem model; retest.", D_INOT},
    {"QPC003", "inotify_rm_watch", 1, SEV_WARN,
     "inotify lives in libfsnotify.so on QNX 8.0 and behaves differently from Linux",
     "Link with -lfsnotify. Semantics follow Linux but differ because of the kernel and filesystem model; retest.", D_INOT},

    {"QPC004", "eventfd", 1, SEV_ERROR,
     "eventfd() has no QNX equivalent",
     "QNX docs say to write a shim (a simple eventfd shim is linked from the docs). Shims can hide bugs; test them.", D_SHIM},
    {"QPC005", "signalfd", 1, SEV_ERROR,
     "signalfd() has no direct QNX equivalent",
     "QNX docs list it as needing a shim or a redesign around signals/pulses.", D_SHIM},
    {"QPC006", "timerfd_create", 1, SEV_ERROR,
     "timerfd is replaced by TimerCreate() with SIGEV_PULSE",
     "Use TimerCreate() and SIGEV_PULSE. QNX delivers a message/pulse, not a file descriptor.", D_MATRIX},
    {"QPC006", "timerfd_settime", 1, SEV_ERROR,
     "timerfd is replaced by TimerCreate() with SIGEV_PULSE",
     "Use TimerCreate() and SIGEV_PULSE. QNX delivers a message/pulse, not a file descriptor.", D_MATRIX},

    {"QPC007", "itoa", 1, SEV_ERROR,
     "itoa() was removed from stdlib.h in QNX 8.0",
     "Use snprintf().", D_MIGR},
    {"QPC007", "ltoa", 1, SEV_ERROR,
     "ltoa() was removed from stdlib.h in QNX 8.0", "Use snprintf().", D_MIGR},
    {"QPC007", "lltoa", 1, SEV_ERROR,
     "lltoa() was removed from stdlib.h in QNX 8.0", "Use snprintf().", D_MIGR},
    {"QPC007", "ultoa", 1, SEV_ERROR,
     "ultoa() was removed from stdlib.h in QNX 8.0", "Use snprintf().", D_MIGR},
    {"QPC007", "ulltoa", 1, SEV_ERROR,
     "ulltoa() was removed from stdlib.h in QNX 8.0", "Use snprintf().", D_MIGR},
    {"QPC007", "utoa", 1, SEV_ERROR,
     "utoa() was removed from stdlib.h in QNX 8.0", "Use snprintf().", D_MIGR},

    {"QPC008", "_smalloc", 1, SEV_ERROR,
     "_smalloc() was removed from libc in QNX 8.0", "Use malloc().", D_MIGR},
    {"QPC008", "_scalloc", 1, SEV_ERROR,
     "_scalloc() was removed from libc in QNX 8.0", "Use calloc().", D_MIGR},
    {"QPC008", "_srealloc", 1, SEV_ERROR,
     "_srealloc() was removed from libc in QNX 8.0", "Use realloc().", D_MIGR},
    {"QPC008", "_sfree", 1, SEV_ERROR,
     "_sfree() was removed from libc in QNX 8.0", "Use free().", D_MIGR},
};

#define QPC_NRULES ((int)(sizeof(QPC_RULES) / sizeof(QPC_RULES[0])))

/* Build-file rule: C++ standard flags that QNX 8.0 no longer supports. */
#define QPC_CXX_ID  "QPC009"
#define QPC_CXX_DOC D_MIGR

#endif
