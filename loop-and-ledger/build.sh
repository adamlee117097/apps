#!/bin/sh
# Builds the Windows game (and, on Linux, the test harness).
#   Linux:          apt install gcc-mingw-w64-x86-64, then ./build.sh
#   Windows/MSYS2:  pacman -S mingw-w64-ucrt-x86_64-gcc, then ./build.sh in the UCRT64 shell
# Needs a CPU with AVX2 (any Ryzen, or Intel from 2013 on).
set -e
cd "$(dirname "$0")"; mkdir -p build
CF="-std=gnu11 -O3 -march=x86-64-v3 -ffast-math -fno-finite-math-only -Wall -Wextra -Wno-unused-function -Wno-misleading-indentation -Wno-unused-variable -Wno-format-truncation -Isrc -Itools"
P=x86_64-w64-mingw32-
case "$(uname -s)" in MINGW*|MSYS*|CYGWIN*) P="";; esac
if [ "$1" != "test" ]; then
  (cd src && ${P}windres app.rc -O coff -o ../build/app.res)
  ${P}gcc $CF -mwindows -static -o build/LoopAndLedger.exe src/main_win.c build/app.res -lgdi32 -luser32 -lwinmm -lshell32 -ldwmapi -lpthread
  echo "built build/LoopAndLedger.exe"
fi
if [ "$1" = "test" ] || [ "$1" = "all" ]; then
  gcc $CF -g -static -o build/headless tools/headless.c -lm -lpthread
  echo "built build/headless"
fi
