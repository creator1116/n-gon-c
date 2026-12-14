#!/bin/sh
# Compile the 3DS build's sources with arm-none-eabi-gcc against the devkitPro headers (no devkitARM here: no link, no
# .3dsx; the user builds with Makefile.3ds). Headers come from GitHub:
#   git clone --depth 1 https://github.com/devkitPro/libctru.git  /tmp/ctru_ref
#   git clone --depth 1 https://github.com/devkitPro/citro3d.git  /tmp/c3d_ref
#   git clone --depth 1 https://github.com/devkitPro/citro2d.git  /tmp/c2d_ref
# Needs arm-none-eabi-gcc (apt: gcc-arm-none-eabi libnewlib-arm-none-eabi).
set -e
CTRU=${CTRU:-/tmp/ctru_ref/libctru/include}; C3D=${C3D:-/tmp/c3d_ref/include}; C2D=${C2D:-/tmp/c2d_ref/include}
cd "$(dirname "$0")/.."
FILES="jsmath.c storage.c zenith.c matter.c engine.c physics.c player.c level.c simulation.c bullet.c tech.c mob.c spawn.c powerup.c lore.c canvas.c ui_logic.c sight.c sound.c image.c images_gen.c index.c jssort.c tech_kw_gen.c render_common.c render_3ds.c platform_3ds.c main.c"
mkdir -p /tmp/o3ds; fail=0
for f in $FILES; do
    arm-none-eabi-gcc -std=gnu99 -c -O2 -Wall -Werror=implicit-function-declaration -Werror=implicit-int -D__3DS__ -DARM11 \
        -march=armv6k+fp -mtune=mpcore -mfloat-abi=hard -mtp=soft -mword-relocations -ffunction-sections \
        -I"$CTRU" -I"$C3D" -I"$C2D" -Isrc src/$f -o /tmp/o3ds/${f%.c}.o 2>/tmp/o3ds/${f%.c}.log || { echo "FAIL $f"; cat /tmp/o3ds/${f%.c}.log | grep -E "error" | head -20; fail=1; }
done
[ $fail = 0 ] && echo "3ds compile check: ok ($(echo $FILES | wc -w) files)"
exit $fail
