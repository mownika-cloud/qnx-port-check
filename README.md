# qnx-port-check

**Find the Linux-only code that will break on QNX 8.0 before you spend a day finding out the hard way.**

Porting open-source code to QNX usually fails late: it compiles, then `epoll_wait` or `eventfd`
is missing, or `fork()` quietly behaves differently. `qnx-port-check` scans a source tree and your
build files, and for every problem it tells you the line, why it is a problem, what to use on QNX
instead, and links the QNX page the advice comes from.

It is one small C99 file with no dependencies. The same source builds with `gcc` on Linux and with
`qcc` on QNX, so you can run it on your laptop *or* on the QNX target.

```
tests/fixtures/linux_server.c:13:14: error [QPC004] eventfd() has no QNX equivalent
    fix: QNX docs say to write a shim (a simple eventfd shim is linked from the docs). Shims can hide bugs; test them.
    doc: https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.qpg/topic/sysarch_Create_shim.html
...
scanned 1 file(s): 3 error(s), 4 warning(s), 0 note(s)
result: NOT ready - fix the errors above before building on QNX 8.0
```

## What it checks

Every rule comes from QNX's published documentation. If the docs do not cover something, we do not flag it.

| Rule | Finds | Severity | QNX guidance |
|---|---|---|---|
| QPC001 | `fork()` | warn | use `spawn()` / `spawnp()`; address space is not copied |
| QPC002 | `epoll_*` | warn | `poll()`/`select()`, or `ionotify()` + `InterruptWait()` |
| QPC003 | `inotify_*` | warn | moved to `libfsnotify.so` in 8.0 (link `-lfsnotify`); behaviour differs |
| QPC004 | `eventfd()` | error | no equivalent; write a shim |
| QPC005 | `signalfd()` | error | no direct equivalent; shim or redesign |
| QPC006 | `timerfd_*` | error | `TimerCreate()` with `SIGEV_PULSE` |
| QPC007 | `itoa`, `ltoa`, `lltoa`, `ultoa`, `ulltoa`, `utoa` | error | removed from `stdlib.h` in 8.0; use `snprintf()` |
| QPC008 | `_smalloc`, `_scalloc`, `_srealloc`, `_sfree` | error | removed from libc in 8.0 |
| QPC009 | `-std=c++11/14`, `CMAKE_CXX_STANDARD 11/14` | error | QNX 8.0 supports C++17 and C++20 only |

It ignores comments and string literals, matches whole words only, and only counts a function when
it is actually called.

## Use it

```sh
make                                   # native build
bin/qnx-port-check path/to/project     # human-readable
bin/qnx-port-check --json src/         # for CI or editors
bin/qnx-port-check --min-severity error .
make test                              # 17 checks
```

Exit status: `0` nothing blocking, `1` at least one error, `2` bad usage. Drop it in CI to stop new
Linux-only calls from sneaking into a code base you are porting.

### Build for QNX 8.0

```sh
source ~/qnx800/qnxsdp-env.sh
make QNX=x86_64        # or QNX=aarch64
```

This runs `qcc -V gcc_ntox86_64` (or `gcc_ntoaarch64le`). Copy `bin/qnx-port-check` to a QNX 8.0
image (QEMU works) and run it there.

## Honest status

- Built with gcc 13 (`-std=c99 -Wall -Wextra -Wpedantic`, no warnings) and all 17 tests pass on Linux.
- The QNX build uses only standard C99 and POSIX (`opendir`, `stat`, `fgets`), but see `SUBMISSION.md`
  for the exact state of the on-QNX run.
- It is a text scanner, not a compiler. It can miss calls hidden behind macros and it cannot know your
  intent. It reports what the QNX docs say, nothing more. A clean result is not a guarantee.
- Not covered because we found no documentation to base a rule on: `/proc` differences, and the full
  QNX 8.0 deprecation list.

## Learn by doing

`TUTORIAL.md` walks through porting the sample Linux server in `tests/fixtures/` step by step.

## Sources

- [System call replacement matrix](https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.qpg/topic/porting_Sys_call_replacement.html)
- [Creating shim files for porting Linux system calls](https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.qpg/topic/sysarch_Create_shim.html)
- [Migrating to QNX OS 8.0: C and C++ applications](https://qnx.com/developers/docs/8.0/com.qnx.doc.qnxsdp.migration/topic/c_apps.html)
- [Filesystem events (inotify)](https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.sys_arch/topic/fsys_events.html)

License: Apache-2.0.
