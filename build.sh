#!/usr/bin/env bash

set -e

BUILD_TYPE=Release

CC=clang
CFLAGS=( -Wall -Wextra -Iinclude )

BUILDIR=build
SRCDIR=src

OUTBIN=avm
SRCS=( main.c )

OBJS=()

if [[ "$BUILD_TYPE" = "Release" ]]; then
  CFLAGS+=(-O2 -flto -march=native -ffast-math -D__NO_LOG__ )
elif [[ "$BUILD_TYPE" = "Debug" ]]; then
  CFLAGS+=(-O0 -ggdb -fsanitize=address)
else
  echo "ERROR: Unknwon build type $BUILD_TYPE"
fi

if [[ ! -f "$BUILDIR" ]]; then
  mkdir -pv "$BUILDIR"
fi

echo "INFO: Compiling into obj"
for src in "${SRCS[@]}"; do
  OBJS+="$BUILDIR/$src.o "
  $CC -c -o "$BUILDIR/$src.o" "${CFLAGS[@]}" "$SRCDIR/$src"
done

echo "INFO: Compiling avm VM"
$CC -o "$BUILDIR/$OUTBIN" "${CFLAGS[@]}" ${OBJS[@]}

echo "INFO: Done -> $BUILDIR/$OUTBIN"
