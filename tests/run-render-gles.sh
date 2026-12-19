#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic -Ikernels tests/render-gles.c -lm -l:libEGL.so.1 -l:libGLESv2.so.2 -o "$tmp/check"
EGL_PLATFORM=${EGL_PLATFORM:-surfaceless} "$tmp/check"
