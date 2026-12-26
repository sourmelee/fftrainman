#!/usr/bin/env bash
# Open homebrew SDKs and SDL drivers from the pinned FFSeraph checkout.
# Packaging adapted from its build-{ps3,ps4,xbox360}.sh, GPL-3.0-or-later.
set -euo pipefail
device=${1:?ps3, ps4 or xbox360}
sdk=${TRAINMAN_SDK_HELPERS:-$PWD/local/seraph}
port="$sdk/ports/$device"
mkdir -p build/ports dist
work=$(mktemp -d "$PWD/build/ports/$device.XXXXXXXX")
sdl="$work/sdl"
base=(-G Ninja -DCMAKE_BUILD_TYPE=Release)
args=(-DTRAINMAN_WITH_SDL2=ON -DTRAINMAN_DEVICE=ON "-DTRAINMAN_SDK_HELPERS=$sdk" -DBUILD_TESTING=OFF)
case "$device" in
  ps3)
    export PS3DEV PS3_CXX_LIBRARY PSL1GHT="$PS3DEV"
    export PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PATH"
    base+=("-DCMAKE_TOOLCHAIN_FILE=$sdk/cmake/ps3-psl1ght.cmake")
    parts=(audio joystick render thread video) ;;
  ps4)
    export OO_PS4_TOOLCHAIN OO_LLVM_BIN=/usr/lib/llvm-18/bin
    base+=("-DCMAKE_TOOLCHAIN_FILE=$sdk/cmake/ps4-openorbis.cmake")
    args+=(-DTRAINMAN_OPENORBIS=ON)
    parts=(video audio joystick) ;;
  xbox360)
    base+=("-DCMAKE_TOOLCHAIN_FILE=$XSDK_FOLDER/cmake/xsdk.cmake" "-DXSDK_TOOLCHAIN=$XSDK_TOOLCHAIN")
    parts=(audio joystick render video) ;;
  *) exit 2 ;;
esac
prefix=${device^^}
source_name=${prefix}_SDL_SOURCE
ttf_name=${prefix}_TTF_SOURCE
cp -R "${!source_name}" "$sdl"
patch -d "$sdl" -p1 --quiet < "$port/sdl/SDL2-2.32.10-$device.patch"
for part in "${parts[@]}"; do cp -R "$port/sdl/$part" "$sdl/src/$part/$device"; done
cp "$port/sdl/SDL_config_$device.h" "$sdl/include/"
cmake -S "$port" -B "$work/libs" "${base[@]}" -DSDL_SOURCE="$sdl" -DTTF_SOURCE="${!ttf_name}"
cmake --build "$work/libs" --parallel 4 --target SDL2
cmake -S . -B "$work/player" "${base[@]}" "${args[@]}" -DCMAKE_PROJECT_INCLUDE="$port/player.cmake" \
    "-D${prefix}_LIBRARIES=$work/libs" "-D${prefix}_SDL=$sdl" "-D${prefix}_TTF=${!ttf_name}" '-DCMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG'
cmake --build "$work/player" --parallel 4 --target fftrainman_game
player="$work/player/foundation/fftrainman_game"
out="$work/archive/FFTrainman"
app="$work/app"
mkdir -p "$out/licenses" "$out/game"
cp LICENSE NOTICE.md docs/trainman/PORTS.md "$out/"
cp third_party/pixelmplus/LICENSE_E "$out/licenses/PixelMplus.txt"
cp "$sdl/LICENSE.txt" "$out/licenses/SDL2.txt"
font=third_party/pixelmplus/PixelMplus12-Regular.ttf
icon=packaging/linux/fftrainman.png
version=$(tr -d '\r\n' < VERSION)
IFS=. read -r major minor patch <<< "$version"
system_version=$(printf '%02d.%02d' "$((major * 10 + minor))" "$patch")
case "$device" in
  ps3)
    content=UP0001-FFTR00001_00-FFTRAINMAN000000
    mkdir -p "$app/USRDIR"
    ppu-strip "$player" -o "$work/player.elf"
    sprxlinker "$work/player.elf"
    make_self_npdrm "$work/player.elf" "$app/USRDIR/EBOOT.BIN" "$content"
    sed -e "s/@VERSION@/$system_version/g" -e 's/FFSeraph/FFTrainman/g;s/FFSE00001/FFTR00001/g' \
        "$sdk/packaging/ps3/PARAM.xml" > "$work/PARAM.xml"
    sfo --fromxml "$work/PARAM.xml" "$app/PARAM.SFO"
    convert "$icon" -resize 320x176 -gravity center -background transparent -extent 320x176 PNG32:"$app/ICON0.PNG"
    cp "$font" "$app/USRDIR/"
    pkg --contentid "$content" "$app/" "$out/FFTrainman.pkg"
    package_finalize "$out/FFTrainman.pkg"
    python3 -c 'import sys; d=open(sys.argv[1],"rb").read(84); assert d[:4]==b"\x7fPKG" and d[48:84]==sys.argv[2].encode()' "$out/FFTrainman.pkg" "$content"
    cp "$PS3DEV/PSL1GHT-LICENSE.txt" "$out/licenses/" ;;
  ps4)
    title=FFTR00001
    content=IV0000-${title}_00-FFTRAINMAN000000
    mkdir -p "$app/sce_sys/about" "$app/sce_module"
    "$OO_PS4_TOOLCHAIN/bin/linux/create-fself" -in "$player" -out "$work/player.oelf" --eboot "$app/eboot.bin" --paid 0x3800000000000011
    cp "$font" "$app/"
    convert "$icon" -resize 512x512! PNG32:"$app/sce_sys/icon0.png"
    cp "$OO_PS4_TOOLCHAIN/src/modules/"{libc,libSceFios2}.prx "$app/sce_module/"
    cp "$OO_PS4_TOOLCHAIN/src/modules/right.sprx" "$app/sce_sys/about/"
    package_tool() {
        DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1 LD_LIBRARY_PATH="$PS4_OPENSSL_LIB" "$OO_PS4_TOOLCHAIN/bin/linux/PkgTool.Core" "$@"
    }
    sfo="$app/sce_sys/param.sfo"
    package_tool sfo_new "$sfo"
    entry() { package_tool sfo_setentry "$sfo" "$1" --type "$2" --maxsize "$3" --value "$4"; }
    entry APP_TYPE Integer 4 1
    entry APP_VER Utf8 8 "$system_version"
    entry ATTRIBUTE Integer 4 0
    entry CATEGORY Utf8 4 gd
    entry CONTENT_ID Utf8 48 "$content"
    entry DOWNLOAD_DATA_SIZE Integer 4 0
    entry SYSTEM_VER Integer 4 0
    entry TITLE Utf8 128 FFTrainman
    entry TITLE_ID Utf8 12 "$title"
    entry VERSION Utf8 8 "$system_version"
    (
        cd "$app"
        "$OO_PS4_TOOLCHAIN/bin/linux/create-gp4" -out project.gp4 --content-id="$content" --files \
            "eboot.bin PixelMplus12-Regular.ttf sce_sys/param.sfo sce_sys/icon0.png sce_sys/about/right.sprx sce_module/libc.prx sce_module/libSceFios2.prx"
        package_tool pkg_build project.gp4 "$work"
    )
    cp "$work/$content.pkg" "$out/FFTrainman.pkg"
    package_tool pkg_validate "$out/FFTrainman.pkg" | tee "$work/validation.txt"
    grep -q '\[OK\]' "$work/validation.txt"
    if grep -Eq '\[(ERROR|FAIL)' "$work/validation.txt"; then exit 1; fi
    cp "$OO_PS4_TOOLCHAIN/LICENSE" "$out/licenses/OpenOrbis.txt" ;;
  xbox360)
    cp "$player.xex" "$out/default.xex"
    test "$(head -c4 "$out/default.xex")" = XEX2
    cp "$font" "$out/"
    cp "$XSDK_FOLDER/LICENSE" "$out/licenses/xsdk.txt"
    cp "$XSDK_FOLDER/THIRD_PARTY_NOTICES.md" "$out/licenses/" ;;
esac
archive="$PWD/dist/FFTrainman-$version-$device.zip"
(cd "$work/archive" && zip -qr "$work/player.zip" FFTrainman)
unzip -tq "$work/player.zip"
cp "$work/player.zip" "$archive"
