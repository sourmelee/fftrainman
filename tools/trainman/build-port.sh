#!/usr/bin/env bash
# Run from the FFTrainman root. The portable packages contain the player only.
set -euo pipefail
platform=${1:?target}
repo=$PWD
sdk=${TRAINMAN_SDK_HELPERS:-$repo/local/seraph}
work="$repo/build/ports/$platform"
mkdir -p "$work" dist
stage=$(mktemp -d "$work/stage.XXXXXXXX")
folder=FFTrainman
build="$work/player"
target=fftrainman_game
version=$(tr -d '\r\n' < VERSION)
base=(-G Ninja -DCMAKE_BUILD_TYPE=Release)
args=(-DTRAINMAN_WITH_SDL2=ON -DBUILD_TESTING=OFF)
license=
static_sdl() {
    curl -fsSL --retry 3 https://codeload.github.com/libsdl-org/SDL/tar.gz/refs/tags/release-2.32.10 -o "$work/sdl.tgz"
    echo "03f9d7c191a837525c9cda6406af2f2e48be02b5e7eb03d949cc9f1e9ca41c8b  $work/sdl.tgz" | shasum -a 256 -c -
    tar -xzf "$work/sdl.tgz" -C "$work"
    license="$work/SDL-release-2.32.10/LICENSE.txt"
    cmake -S "$work/SDL-release-2.32.10" -B "$work/sdl-build" "${base[@]}" -DCMAKE_INSTALL_PREFIX="$work/sdl" \
      -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST=OFF -DSDL_TESTS=OFF -DSDL_DISABLE_INSTALL=OFF
    cmake --build "$work/sdl-build" --parallel 4 --target install
    args+=("-DSDL2_DIR=$work/sdl/lib/cmake/SDL2")
}
case "$platform" in
  macOS)
    base+=("-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0)
    static_sdl ;;
  New-3DS)
    export DEVKITARM="$DEVKITPRO/devkitARM"
    export PATH="$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH"
    base+=("-DCMAKE_TOOLCHAIN_FILE=$DEVKITPRO/cmake/3DS.cmake")
    static_sdl
    folder=3ds/FFTrainman
    target=fftrainman_game_3dsx ;;
  Switch)
    export DEVKITA64="$DEVKITPRO/devkitA64"
    export PATH="$DEVKITA64/bin:$DEVKITPRO/tools/bin:$PATH"
    base+=("-DCMAKE_TOOLCHAIN_FILE=$DEVKITPRO/cmake/Switch.cmake")
    args+=("-DSDL2_DIR=$DEVKITPRO/portlibs/switch/lib/cmake/SDL2")
    folder=switch/FFTrainman ;;
  WiiU)
    export DEVKITPPC="$DEVKITPRO/devkitPPC"
    export PATH="$DEVKITPPC/bin:$DEVKITPRO/tools/bin:$PATH"
    base+=("-DCMAKE_TOOLCHAIN_FILE=$DEVKITPRO/cmake/WiiU.cmake")
    args+=("-DSDL2_DIR=$DEVKITPRO/portlibs/wiiu/lib/cmake/SDL2")
    folder=wiiu/apps/FFTrainman ;;
  PSVita)
    export PATH="$VITASDK/bin:$PATH"
    export PKG_CONFIG_LIBDIR="$VITASDK/arm-vita-eabi/lib/pkgconfig:$VITASDK/arm-vita-eabi/share/pkgconfig"
    unset PKG_CONFIG_SYSROOT_DIR
    base+=("-DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake")
    args+=("-DTRAINMAN_SDK_HELPERS=$sdk" -DPKG_CONFIG_ARGN=--static)
    license="$VITASDK/arm-vita-eabi/share/licenses/SDL2/LICENSE.txt" ;;
  FreeBSD-*|Linux-arm64|ROCKNIX)
    source tools/trainman/cross-unix.sh ;;
  native) ;;
  *) echo "Unsupported platform $platform" >&2; exit 2 ;;
esac
cmake -S . -B "$build" "${base[@]}" "${args[@]}" '-DCMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG'
cmake --build "$build" --parallel 4 --target "$target" -- -k 0
player="$build/foundation/fftrainman_game"
out="$stage/$folder"
mkdir -p "$out/game" "$out/licenses"
cp LICENSE NOTICE.md "$out"
cp docs/trainman/PORTS.md "$out/README-RELEASE.txt"
cp third_party/pixelmplus/PixelMplus12-Regular.ttf "$out"
cp third_party/pixelmplus/LICENSE_E "$out/licenses/PixelMplus.txt"
echo 'Copy your .sp files and Final_Fantasy_Legends.jar here.' > "$out/game/README.txt"
if [[ -f "$license" ]]; then cp "$license" "$out/licenses/SDL2.txt"; fi
case "$platform" in
  New-3DS) cp "$build/foundation/FFTrainman.3dsx" "$out/" ;;
  Switch)
    nacptool --create FFTrainman FFTrainman "$version" "$work/player.nacp"
    elf2nro "$player.elf" "$out/FFTrainman.nro" --nacp="$work/player.nacp" ;;
  WiiU)
    elf2rpl "$player.elf" "$out/FFTrainman.rpx"
    python3 "$sdk/tools/set_wiiu_stack.py" "$out/FFTrainman.rpx" 0x200000 ;;
  PSVita)
    vita-elf-create "$player" "$work/player.velf"
    vita-make-fself -c -s "$work/player.velf" "$work/eboot.bin"
    vita-mksfoex -s TITLE_ID=FFTR00001 -d ATTRIBUTE2=12 FFTrainman "$work/param.sfo"
    convert packaging/linux/fftrainman.png -resize 128x128! -depth 8 PNG8:"$work/icon0.png"
    vita-pack-vpk -s "$work/param.sfo" -b "$work/eboot.bin" \
      -a "$out/PixelMplus12-Regular.ttf=PixelMplus12-Regular.ttf" -a "$work/icon0.png=sce_sys/icon0.png" "$out/FFTrainman.vpk"
    unzip -tq "$out/FFTrainman.vpk" ;;
  *)
    install -m 755 "$player" "$out/fftrainman_game"
    install -m 755 packaging/linux/play-fftrainman.sh "$out/FFTrainman.command"
    if [[ $platform == macOS ]]; then
        lipo "$player" -verify_arch arm64 x86_64
        codesign --force --sign - "$out/fftrainman_game"
        codesign --verify "$out/fftrainman_game"
    elif [[ $platform == Linux-arm64 || $platform == ROCKNIX ]]; then
        mkdir "$out/lib"
        cp "$deps/wheel/sdl2dll/dll/libSDL2-2.0.so" "$out/lib/libSDL2-2.0.so.0"
        cp -R "$deps"/wheel/pysdl2_dll-*.dist-info/licenses/libs/SDL2 "$out/licenses/"
        printf '%s\n' '#!/bin/sh' 'cd "$(dirname "$0")/FFTrainman" || exit 1' 'exec ./FFTrainman.command "$@"' > "$stage/FFTrainman.sh"
        chmod +x "$stage/FFTrainman.sh"
    elif [[ $platform == FreeBSD-* ]]; then
        file "$player" | grep FreeBSD
    fi ;;
esac
archive="$repo/dist/FFTrainman-$version-$platform"
case "$platform" in
  Switch|New-3DS|WiiU|PSVita|ROCKNIX)
    (cd "$stage" && zip -qr "$stage.zip" .)
    unzip -tq "$stage.zip"
    cp "$stage.zip" "$archive.zip" ;;
  *)
    tar -C "$stage" -czf "$archive.tar.gz" .
    tar -tzf "$archive.tar.gz" ;;
esac
