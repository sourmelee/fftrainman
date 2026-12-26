# Sourced by build-port.sh on Linux. Adapted from FFSeraph 00ab0ca
# build-freebsd.sh and build-linux-device.sh (GPL-3.0-or-later).
deps=$(mktemp -d "$work/deps.XXXXXXXX")
mkdir -p "$deps"/{bin,lib,include,pc}
case "$platform" in
  FreeBSD-x86_64) triple=x86_64-freebsd.14.0; processor=amd64 ;;
  FreeBSD-arm64) triple=aarch64-freebsd.14.0; processor=aarch64 ;;
  FreeBSD-x86) triple=x86-freebsd.14.0; processor=i386 ;;
  Linux-arm64|ROCKNIX) triple=aarch64-linux-gnu.2.27; processor=aarch64 ;;
  *) exit 2 ;;
esac
python3 -m pip install --quiet --target "$deps/zig" ziglang==0.17.1
zig="$deps/zig/ziglang/zig"
cpu=
if [[ $platform == ROCKNIX ]]; then cpu=-mcpu=cortex_a35; fi
for tool in cc c++; do
    printf '#!/bin/sh\nexec "%s" %s -target %s %s "$@"\n' "$zig" "$tool" "$triple" "$cpu" > "$deps/bin/zig-$tool"
done
for tool in ar ranlib; do printf '#!/bin/sh\nexec "%s" %s "$@"\n' "$zig" "$tool" > "$deps/bin/zig-$tool"; done
chmod +x "$deps"/bin/zig-*
cp -R "$(pkg-config --variable=includedir sdl2)/SDL2" "$deps/include/"
sed 's|^#define HAVE_IMMINTRIN_H 1|/* #undef HAVE_IMMINTRIN_H */|' /usr/include/*-linux-gnu/SDL2/_real_SDL_config.h > "$deps/include/SDL2/_real_SDL_config.h"
if [[ $platform == FreeBSD-* ]]; then
    system=FreeBSD
    # Link by SONAME only. The target's installed SDL2 provides the actual functions.
    cat "$deps"/include/SDL2/SDL*.h | tr '\n' ' ' | grep -oE 'SDLCALL[[:space:]]+SDL_[A-Za-z0-9_]+' |
        grep -oE 'SDL_[A-Za-z0-9_]+' | sort -u | sed 's/.*/void &(void){}/' > "$deps/SDL2.c"
    "$deps/bin/zig-cc" -shared -fPIC -fno-builtin -w -Wl,-soname,libSDL2-2.0.so.0 -o "$deps/lib/libSDL2.so" "$deps/SDL2.c"
    args+=(-DCMAKE_SYSTEM_VERSION=14.0)
else
    system=Linux
    echo 'pysdl2-dll==2.32.10 --hash=sha256:248b1c6c6ba1f43e964f2f9bc723ee4ce39892aca840aee6de25da90c46f685d' > "$deps/sdl.txt"
    python3 -m pip download --no-deps --only-binary=:all: --platform manylinux_2_28_aarch64 --require-hashes -r "$deps/sdl.txt" -d "$deps"
    python3 -m zipfile -e "$deps"/pysdl2_dll-*.whl "$deps/wheel"
    ln -s "$deps/wheel/sdl2dll/dll/libSDL2-2.0.so" "$deps/lib/libSDL2.so"
    args+=(-DCMAKE_BUILD_WITH_INSTALL_RPATH=ON '-DCMAKE_INSTALL_RPATH=$ORIGIN/lib')
fi
printf 'Name: sdl2\nDescription: SDL2\nVersion: 2\nLibs: -L%s/lib -lSDL2\nCflags: -I%s/include -I%s/include/SDL2 -D_REENTRANT\n' \
    "$deps" "$deps" "$deps" > "$deps/pc/sdl2.pc"
export PKG_CONFIG_LIBDIR="$deps/pc"
cat > "$deps/toolchain.cmake" <<EOF
set(CMAKE_SYSTEM_NAME $system)
set(CMAKE_SYSTEM_PROCESSOR $processor)
set(CMAKE_C_COMPILER "$deps/bin/zig-cc")
set(CMAKE_CXX_COMPILER "$deps/bin/zig-c++")
set(CMAKE_AR "$deps/bin/zig-ar")
set(CMAKE_RANLIB "$deps/bin/zig-ranlib")
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
set(CMAKE_FIND_ROOT_PATH "$deps")
EOF
args+=("-DCMAKE_TOOLCHAIN_FILE=$deps/toolchain.cmake" -DCMAKE_DISABLE_FIND_PACKAGE_SDL2=ON -DCMAKE_EXE_LINKER_FLAGS=-s)
