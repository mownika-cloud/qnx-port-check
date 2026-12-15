# Native Linux/macOS build:      make
# Cross-build for QNX 8.0:       source ~/qnx800/qnxsdp-env.sh
#                                make QNX=x86_64     (or QNX=aarch64)
CC ?= cc
CFLAGS ?= -std=c99 -O2 -Wall -Wextra

ifdef QNX
  ifeq ($(QNX),aarch64)
    CC = qcc -V gcc_ntoaarch64le
  else
    CC = qcc -V gcc_ntox86_64
  endif
endif

bin/qnx-port-check: src/main.c src/rules.h
	@mkdir -p bin
	$(CC) $(CFLAGS) -o $@ src/main.c

test: bin/qnx-port-check
	sh tests/run.sh bin/qnx-port-check

clean:
	rm -rf bin

.PHONY: test clean
