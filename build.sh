#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
SDK="${MAC_KERNEL_SDK:-$ROOT/MacKernelSDK}"
LILU="${LILU_RESOURCES:-$ROOT/Lilu.kext/Contents/Resources}"
OUT="${OUT_DIR:-$ROOT/build}"
KEXT="$OUT/AngleModelFix.kext"

mkdir -p "$OUT/obj" "$KEXT/Contents/MacOS"
cp "$ROOT/Info.plist" "$KEXT/Contents/Info.plist"

clang++ -arch x86_64 -mmacosx-version-min=12.0 \
    -mkernel -fapple-kext -fno-builtin -fno-common -fno-exceptions -fno-rtti \
    -nostdinc -nostdlib -O2 -Wall -Wextra \
    -DKERNEL -DKERNEL_PRIVATE -DDRIVER_PRIVATE -DAPPLE -DNeXT -DDEBUG=1 \
    -DPRODUCT_NAME=AngleModelFix -DMODULE_VERSION=1.0.0 \
    -isystem "$SDK/Headers" \
    -I"$LILU" \
    -I"$LILU/Headers" \
    -c "$ROOT/src/AngleModelFix.cpp" -o "$OUT/obj/AngleModelFix.o"

clang++ -arch x86_64 -mmacosx-version-min=12.0 \
    -mkernel -fapple-kext -fno-builtin -fno-common -fno-exceptions -fno-rtti \
    -nostdinc -nostdlib -O2 \
    -DKERNEL -DKERNEL_PRIVATE -DDRIVER_PRIVATE -DAPPLE -DNeXT -DDEBUG=1 \
    -DPRODUCT_NAME=AngleModelFix -DMODULE_VERSION=1.0.0 \
    -isystem "$SDK/Headers" \
    -I"$LILU" \
    -I"$LILU/Headers" \
    -c "$LILU/Library/plugin_start.cpp" -o "$OUT/obj/plugin_start.o"

clang -arch x86_64 -mmacosx-version-min=12.0 \
    -mkernel -fno-builtin -fno-common \
    -nostdinc -nostdlib -O2 \
    -DKERNEL -DKERNEL_PRIVATE -DDRIVER_PRIVATE -DAPPLE -DNeXT \
    -isystem "$SDK/Headers" \
    -c "$ROOT/src/kmod_info.c" -o "$OUT/obj/kmod_info.o"

clang++ -arch x86_64 -mmacosx-version-min=12.0 \
    -mkernel -fapple-kext -nostdlib \
    -Xlinker -kext \
    -L"$SDK/Library" \
    "$OUT/obj/AngleModelFix.o" "$OUT/obj/plugin_start.o" "$OUT/obj/kmod_info.o" \
    -lkmodc++ -lkmod -lcc_kext \
    -o "$KEXT/Contents/MacOS/AngleModelFix"

codesign -f -s - "$KEXT"
codesign -vv "$KEXT"
echo "Built $KEXT"
