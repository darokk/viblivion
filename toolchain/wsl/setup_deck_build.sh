#!/usr/bin/env bash
# One-time WSL (Ubuntu 24.04) setup for Steam Deck builds: system packages, clang/lld on PATH, FFmpeg, static SDL2 /
# OpenAL Soft / glslang. The build tree lives in the Linux file system ($DECK_TREE, default ~/viblivion), synced from
# the Windows checkout by deck_build.sh. Usage: setup_deck_build.sh <windows checkout as /mnt/... path>
set -euo pipefail
SRC=${1:?usage: setup_deck_build.sh /mnt/e/.../viblivion}
TREE=${DECK_TREE:-$HOME/viblivion}
LLVM=${DECK_LLVM:-18}

export DEBIAN_FRONTEND=noninteractive
sudo -n apt-get update -qq
sudo -n apt-get install -y -qq --no-install-recommends ca-certificates curl xz-utils file binutils gcc g++ python3 \
    ninja-build cmake nasm pkg-config make rsync clang-$LLVM lld-$LLVM llvm-$LLVM \
    libasound2-dev libpulse-dev libpipewire-0.3-dev libdbus-1-dev libudev-dev \
    libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev libxss-dev libxkbcommon-dev \
    libwayland-dev wayland-protocols libdecor-0-dev libdrm-dev libgbm-dev libegl1-mesa-dev >/dev/null

# clang, clang++, ld.lld, llvm-profdata as the scripts call them, without touching the system alternatives.
mkdir -p "$HOME/.deck-bin"
for t in clang clang++ ld.lld llvm-profdata llvm-ar llvm-ranlib; do
    ln -sf "/usr/bin/$t-$LLVM" "$HOME/.deck-bin/$t"
done
export PATH="$HOME/.deck-bin:$PATH"

mkdir -p "$TREE"
rsync -a --delete --exclude .git --exclude build/ --exclude toolchain/deps/ --exclude 'toolchain/ffmpeg-*' \
    "$SRC/" "$TREE/"
cd "$TREE"
[ -d toolchain/ffmpeg-linux-x86_64/lib ] || bash toolchain/tools/build_ffmpeg.sh linux-x86_64 "$TREE/toolchain/ffmpeg-linux-x86_64"
python3 -I toolchain/tools/get_deps.py
[ -f build/linux-deps/lib/libSDL2.a ] || sh toolchain/tools/build_deps.sh linux
echo "setup done: $TREE"
