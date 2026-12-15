# Tutorial: port a Linux program to QNX 8.0 with qnx-port-check

Time: about 20 minutes. You need a C compiler and, for the last step, the QNX SDP 8.0 toolchain.

## 1. Build the scanner

```sh
make
```

## 2. Scan the sample Linux program

```sh
bin/qnx-port-check tests/fixtures/linux_server.c
```

You get seven findings. Work through them in this order: errors first, because they will not
compile or run at all.

## 3. Fix the errors

| Line | Problem | What to do |
|---|---|---|
| 13 | `eventfd()` has no QNX equivalent | Write a small shim, or restructure so you do not need a counter fd. The QNX shim page links an example. |
| 14 | `timerfd_create()` | Create a timer with `TimerCreate()` and deliver it with `SIGEV_PULSE`. You receive a pulse on a channel, not a readable fd. |
| 16 | `itoa()` removed in 8.0 | `snprintf(buf, sizeof buf, "%d", 42);` |

## 4. Review the warnings

| Line | Problem | What to do |
|---|---|---|
| 12, 18 | `epoll_*` | For a handful of fds, `poll()` is the simplest swap. For a real event loop use `ionotify()` with `InterruptWait()`. |
| 15 | `inotify_init()` | It works on QNX 8.0 but lives in `libfsnotify.so`. Add `-lfsnotify` and retest: behaviour differs from Linux. |
| 17 | `fork()` | Use `spawn()`/`spawnp()`. The child does not get a copy of your memory. |

## 5. Check C++ settings

If your project is C++, set the standard to 17 or 20. The scanner flags `-std=c++11/14` and
`CMAKE_CXX_STANDARD 11/14` because QNX 8.0 dropped them.

## 6. Re-scan, then build with qcc

```sh
bin/qnx-port-check --min-severity error .     # want exit status 0
source ~/qnx800/qnxsdp-env.sh
qcc -V gcc_ntox86_64 -o myprog myprog.c -lfsnotify
```

## 7. Test on the target

Scanning only proves the documented problems are gone. Run your program on a QNX 8.0 image
(QEMU is fine) and test the behaviour that differs: process creation, file watching, timers.

## Why trust the advice?

Each message ends with a link to the exact QNX page the rule comes from. Read it before you
change code that matters.
