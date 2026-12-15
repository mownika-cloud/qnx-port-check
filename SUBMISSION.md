# Devpost submission text (QNX Global Hackathon)

## Name
qnx-port-check

## Tagline
Find the Linux-only code that will break on QNX 8.0 before it does.

## Inspiration
Porting open-source code to QNX fails late. It compiles, then a missing `epoll_wait`, `eventfd` or
`timerfd` appears, or `fork()` behaves differently. The answers exist in QNX's docs, but they are spread
across several pages. We put them in one command that points at the exact line.

## What it does
Scans a source tree and its build files. For each Linux-only call it reports the line, why it is a
problem on QNX 8.0, what to use instead, and a link to the QNX doc page the rule comes from. It also
catches the QNX 8.0 changes that quietly break old code: the removed `itoa()` family, the removed
`_smalloc()` family, inotify moving to `libfsnotify.so`, and C++11/14 no longer being supported.
Exit status works in CI. `--json` output works for editors.

## How we built it
One C99 file, no dependencies, plain POSIX, so the same source builds with gcc on Linux and `qcc` for
`gcc_ntox86_64` / `gcc_ntoaarch64le`. A rule table maps each API to its documented QNX replacement and
source page. A comment/string-aware matcher avoids false positives. 17 automated tests.
Built with Claude Code.

## Challenges
Staying honest. We only encode rules we could trace to a QNX page, so some areas (for example `/proc`)
are deliberately not covered. A clean scan is not a guarantee.

## What we learned
How different QNX's microkernel model is from Linux: no `eventfd`, timers delivered as pulses, and
`fork()` replaced by `spawn()`.

## What's next
More rules as QNX documents them, macro-aware matching, and a GitHub Action.

## Category
Developer Tooling & Host Tools (a host-based tool that analyzes software targeting QNX 8.0, which the official rules list as eligible).

## Built with
C, POSIX, QNX SDP 8.0 (qcc), Claude Code

## Special categories to enter
- Best Codelab/Tutorial: see TUTORIAL.md
- Best use of QNX-specific Technologies: targets QNX 8.0 APIs (ionotify, TimerCreate/SIGEV_PULSE,
  spawn, libfsnotify). Enter this only if the on-QNX run below is done.

## Before you submit (only you can do these)
1. Install QNX SDP 8.0 (free non-commercial licence needs your own QNX account) and run
   `make QNX=x86_64`, then run the binary in QEMU. If it works, add the output to the README.
   If you cannot, say in the Devpost text that it was built and tested on Linux and targets QNX 8.0.
2. Record a video under 3 minutes (script below) and upload to YouTube as public.
3. Paste the public repo link and the video link into Devpost and submit.

## Video script (about 2:30)
0:00 The problem: Linux code compiles on QNX, then fails at runtime. (show a failing eventfd error)
0:20 Run `bin/qnx-port-check tests/fixtures/linux_server.c`. Walk through two findings and the doc link.
1:10 Open TUTORIAL.md. Replace `itoa` with `snprintf` and rescan: one fewer error.
1:50 Show it on QNX: build with `make QNX=x86_64` and run in QEMU (only if done).
2:15 Close: one file, no dependencies, every rule links to QNX docs. Built with Claude Code.
