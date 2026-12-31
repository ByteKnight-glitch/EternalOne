#!/usr/bin/env bash
set -euo pipefail

CLANG=/home/ianro/EternityROM/out/kernel_tmp-exynos9820/toolchain/neutron_18/bin/clang
LLD=/home/ianro/EternityROM/out/kernel_tmp-exynos9820/toolchain/neutron_18/bin/ld.lld
SYSLIB=/home/ianro/EternityROM/out/target/d2s/work_dir/system/system/lib64
SCRATCH=/mnt/c/Users/Ianro/.gemini/antigravity/brain/d21462f9-3b68-47f6-a945-ea29eef62cd5/scratch

mkdir -p /tmp/face_cam_build
# Minimal crt0 for Android PIE executable (_start -> __libc_init)
cat <<'EOF' > /tmp/face_cam_build/crt0.S
.text
.global _start
_start:
    mov x0, sp
    mov x1, #0
    adrp x2, main
    add x2, x2, :lo12:main
    adrp x3, _structors
    add x3, x3, :lo12:_structors
    b __libc_init
.section .rodata
.align 3
_structors:
    .quad 0, 0, 0, 0
EOF

"$CLANG" --target=aarch64-linux-android35 -fPIE -O2 -nostdinc -Wall -Wextra -c \
    "$SCRATCH/face_cam_helper.c" -o /tmp/face_cam_build/face_cam_helper.o
"$CLANG" --target=aarch64-linux-android35 -fPIE -c \
    /tmp/face_cam_build/crt0.S -o /tmp/face_cam_build/crt0.o

"$LLD" -pie --dynamic-linker=/system/bin/linker64 \
    /tmp/face_cam_build/crt0.o \
    /tmp/face_cam_build/face_cam_helper.o \
    "$SYSLIB/libcamera2ndk.so" \
    "$SYSLIB/libmediandk.so" \
    "$SYSLIB/libbinder_ndk.so" \
    "$SYSLIB/liblog.so" \
    "$SYSLIB/bootstrap/libc.so" \
    -o "$SCRATCH/face_cam_helper"

ls -lh "$SCRATCH/face_cam_helper"
