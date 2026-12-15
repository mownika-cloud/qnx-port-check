#!/bin/sh
# Tiny test runner: plain sh so it also runs on a QNX target.
BIN=${1:-bin/qnx-port-check}
FIX=$(dirname "$0")/fixtures
fail=0
check() { # name, expected, actual
  if [ "$2" = "$3" ]; then echo "ok   - $1"; else echo "FAIL - $1 (expected '$2', got '$3')"; fail=1; fi
}
count() { grep -c "$2" "$1" 2>/dev/null; }

out=$($BIN "$FIX/linux_server.c"); rc=$?
check "linux_server exits 1 (has errors)" 1 "$rc"
for rule in QPC001 QPC002 QPC003 QPC004 QPC006 QPC007; do
  n=$(printf '%s\n' "$out" | grep -c "\[$rule\]")
  [ "$n" -ge 1 ] && echo "ok   - $rule reported" || { echo "FAIL - $rule missing"; fail=1; }
done
check "epoll_create1 + epoll_wait = 2 QPC002" 2 "$(printf '%s\n' "$out" | grep -c '\[QPC002\]')"
printf '%s\n' "$out" | grep -q 'linux_server.c:17:' && echo "ok   - fork on line 17" || { echo "FAIL - fork line"; fail=1; }

out=$($BIN "$FIX/clean.c"); rc=$?
check "clean.c exits 0" 0 "$rc"
check "clean.c has no findings" 0 "$(printf '%s\n' "$out" | grep -c '\[QPC')"

out=$($BIN "$FIX/CMakeLists.txt"); rc=$?
check "CMake C++14 flagged" 1 "$(printf '%s\n' "$out" | grep -c '\[QPC009\]')"
out=$($BIN "$FIX/legacy.mk")
check "-std=c++11 flagged" 1 "$(printf '%s\n' "$out" | grep -c '\[QPC009\]')"
out=$($BIN "$FIX/cxx17"); rc=$?
check "-std=c++17 accepted" 0 "$rc"

out=$($BIN --json "$FIX/linux_server.c")
printf '%s\n' "$out" | head -1 | grep -q '^\[' && echo "ok   - json starts with [" || { echo "FAIL - json"; fail=1; }
$BIN --min-severity error "$FIX/linux_server.c" | grep -q 'warn \[' && { echo "FAIL - min-severity"; fail=1; } || echo "ok   - min-severity error hides warnings"
$BIN >/dev/null 2>&1; check "no args exits 2" 2 "$?"

[ $fail -eq 0 ] && echo "ALL PASSED" || echo "SOME FAILED"
exit $fail
