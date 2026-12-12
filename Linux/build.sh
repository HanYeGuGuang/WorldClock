#!/bin/bash
# 静态编译,无运行时依赖。需要 gcc 和 glibc 静态库(libc.a)。
set -e; cd "$(dirname "$0")"
gcc -O2 -Wall -Wextra -static -pthread -o worldclock worldclock.c
strip worldclock; ls -l worldclock
