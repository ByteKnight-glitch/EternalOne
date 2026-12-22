#!/usr/bin/env bash
set -euo pipefail

CLANG=/home/ianro/EternityROM/out/kernel_tmp-exynos9820/toolchain/neutron_18/bin/clang
LLD=/home/ianro/EternityROM/out/kernel_tmp-exynos9820/toolchain/neutron_18/bin/ld.lld
SYSLIB=/home/ianro/EternityROM/out/target/d2s/work_dir/system/system/lib64
SCRATCH=/mnt/c/Users/Ianro/.gemini/antigravity/brain/d21462f9-3b68-47f6-a945-ea29eef62cd5/scratch

mkdir -p /tmp/face_bridge_build
"$CLANG" --target=aarch64-linux-android35 -fPIC -O2 -nostdinc -Wall -Wextra -c \
    "$SCRATCH/face_bridge.c" \
    -o /tmp/face_bridge_build/face_bridge.o

"$LLD" -shared -soname libFaceService.so \
    /tmp/face_bridge_build/face_bridge.o \
    "$SYSLIB/liblog.so" \
    "$SYSLIB/bootstrap/libdl.so" \
    "$SYSLIB/bootstrap/libc.so" \
    -o "$SCRATCH/libFaceService.so"

cp -f /home/ianro/EternityROM/out/fw/SM-N975F_BTU/system/system/lib64/libsecfr_engine.so "$SCRATCH/libsecfr_engine.so"
cp -f /home/ianro/EternityROM/out/fw/SM-N975F_BTU/system/system/lib64/libsecfr_model.so "$SCRATCH/libsecfr_model.so"

readelf -d "$SCRATCH/libFaceService.so" | grep -E 'NEEDED|SONAME'
nm -D "$SCRATCH/libFaceService.so" | grep ' T '
ls -lh "$SCRATCH/libFaceService.so" "$SCRATCH/libsecfr_engine.so" "$SCRATCH/libsecfr_model.so"
