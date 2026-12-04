#!/usr/bin/env bash
# Steam Deck build in WSL (after setup_deck_build.sh): syncs the Windows checkout into the Linux-side tree, builds
# build/linux with the Deck's CPU tuning and ThinLTO, precompiles the shaders and packages
# dist/viblivion-<version>-linux-x86_64.tar.gz.
#   deck_build.sh <windows checkout as /mnt/... path> <version> [generic|deck|pgo-gen|pgo-use <profdata>]
# generic: the release configuration (no CPU tuning, no LTO); deck (default): znver2 + ThinLTO; pgo-gen: deck plus
# instrumentation (profiles written to ./pgo-profraw beside the binary); pgo-use: deck optimised with a profile.
set -euo pipefail
SRC=${1:?usage: deck_build.sh /mnt/.../viblivion <version> [generic|deck|pgo-gen|pgo-use FILE]}
VERSION=${2:?version}
MODE=${3:-deck}
TREE=${DECK_TREE:-$HOME/viblivion}
export PATH="$HOME/.deck-bin:$PATH"

rsync -a --exclude .git --exclude build/ --exclude toolchain/deps/ --exclude 'toolchain/ffmpeg-*' --exclude dist/ \
    "$SRC/" "$TREE/"
cd "$TREE"

FLAGS=(-DTES4_CPU= -DTES4_LTO=OFF -DTES4_PGO_GENERATE= -DTES4_PGO_USE=)
case $MODE in
generic) ;;
deck) FLAGS=(-DTES4_CPU=znver2 -DTES4_LTO=ON -DTES4_PGO_GENERATE= -DTES4_PGO_USE=) ;;
pgo-gen) FLAGS=(-DTES4_CPU=znver2 -DTES4_LTO=ON "-DTES4_PGO_GENERATE=pgo-profraw" -DTES4_PGO_USE=) ;;
pgo-use)
    PROF=$(realpath "${4:?pgo-use needs a .profdata}")
    FLAGS=(-DTES4_CPU=znver2 -DTES4_LTO=ON -DTES4_PGO_GENERATE= "-DTES4_PGO_USE=$PROF") ;;
*) echo "unknown mode $MODE" >&2; exit 2 ;;
esac

GAME_DIR=${OBLIVION_DIR:-$(dirname "$SRC")/Oblivion}
cmake -G Ninja -B build/linux -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
    -DTES4_STATIC_DEPS="$TREE/build/linux-deps" -DTES4_GAME_DIR="$GAME_DIR" "${FLAGS[@]}" >/dev/null
ninja -C build/linux Oblivion VkShaders
# The precompiled shaders come from the local game data: fine for a test build, never in a public archive.
python3 -I toolchain/tools/package_release.py linux-x86_64 "$VERSION" --out dist --vkshaders build/linux/VkShaders
ls -l dist/viblivion-"$VERSION"-linux-x86_64.tar.gz
