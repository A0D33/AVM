#!/usr/bin/env bash

set -e

AVM_POISON=${AVM_POISON:-1}
TARGET_OS=${TARGET_OS:-Linux}
BUILD_TYPE=${BUILD_TYPE:-Release}
CC=clang

read -ra USER_CFLAGS <<< "${CFLAGS-}"
CFLAGS=(-Wall -Wextra "${USER_CFLAGS[@]}")
read -ra LDFLAGS <<< "${LDFLAGS-}"

BUILDIR=build
SRCDIR=src

OUTBIN=avm
SRCS=( main.c )

OBJS=()

if [[ $AVM_POISON == 1 ]]; then
  CFLAGS+=( -DAVM_POISON )
  echo "INFO: Using poison"
fi

if [[ "$TARGET_OS" = "Android" ]]; then
  ANDROID_API=29
  CC="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android$ANDROID_API-clang"
  NATIVE_GLUE="$ANDROID_NDK_HOME/sources/android/native_app_glue/"
  CFLAGS+=( -fPIC -Iraylib/src -I$NATIVE_GLUE -Iinclude )
  LDFLAGS+=(
    -fPIC -shared -llog -landroid -lGLESv2 -lEGL -lm
    -Wl,--no-undefined -Wl,--wrap=fopen $NATIVE_GLUE/android_native_app_glue.o
    -Lraylib/src -l:libraylib.a
  )
elif [[ "$TARGET_OS" = "Linux" ]]; then
  CFLAGS+=( -fPIC -Iinclude )
  LDFLAGS+=( -fPIC -lm -lraylib )
else
  echo "ERROR: Unknown target os $TARGET_OS"
  exit 1
fi

echo "INFO: Targeting OS \"$TARGET_OS\""
echo "INFO: Build type \"$BUILD_TYPE\""

if [[ "$BUILD_TYPE" = "Release" ]]; then
  CFLAGS+=( -O2 -flto -march=native -ffast-math -D__NO_LOG__ )
  LDFLAGS+=( -s )
elif [[ "$BUILD_TYPE" = "Debug" ]]; then
  CFLAGS+=( -O0 -ggdb -fsanitize=address )
else
  echo "ERROR: Unknown build type $BUILD_TYPE"
  exit 1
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
$CC -o "$BUILDIR/$OUTBIN" "${CFLAGS[@]}" ${OBJS[@]} "${LDFLAGS[@]}"

echo "INFO: Done -> $BUILDIR/$OUTBIN"
