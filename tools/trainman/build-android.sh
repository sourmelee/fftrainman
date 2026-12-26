#!/usr/bin/env bash
# Debug package only. No signing secrets or game data.
set -euo pipefail
sdk=${ANDROID_HOME:?Android SDK}
ndk=${ANDROID_NDK:-$sdk/ndk/27.2.12479018}
tools="$sdk/build-tools/34.0.0"
platform="$sdk/platforms/android-34/android.jar"
mkdir -p build/ports dist
stage=$(mktemp -d "$PWD/build/ports/android.XXXXXXXX")
mkdir -p "$stage"/{classes,apk,assets/licenses}
curl -fsSL --retry 3 https://github.com/libsdl-org/SDL/releases/download/release-2.30.11/SDL2-2.30.11.tar.gz -o "$stage/sdl.tar.gz"
echo "8b8d4aef2038533da814965220f88f77d60dfa0f32685f80ead65e501337da7f  $stage/sdl.tar.gz" | sha256sum -c -
tar -C "$stage" -xzf "$stage/sdl.tar.gz"
sdl="$stage/SDL2-2.30.11"
case "${1:?ARM or Intel}" in
    ARM) abis=(arm64-v8a armeabi-v7a) ;;
    Intel) abis=(x86_64 x86) ;;
    *) exit 2 ;;
esac
for abi in "${abis[@]}"; do
    build="$stage/$abi"
    cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DTRAINMAN_WITH_SDL2=ON -DBUILD_TESTING=OFF \
        -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" -DANDROID_ABI="$abi" \
        -DANDROID_PLATFORM=android-24 -DANDROID_STL=c++_static -DSDL2_SOURCE_DIR="$sdl"
    cmake --build "$build" --target fftrainman_game --parallel 4
    mkdir -p "$stage/apk/lib/$abi"
    for lib in libSDL2.so libmain.so; do
        source_file=$(find "$build" -name "$lib" -type f -print -quit)
        "$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip" --strip-unneeded -o "$stage/apk/lib/$abi/$lib" "$source_file"
    done
done
mapfile -t java < <(find "$sdl/android-project/app/src/main/java" packaging/android -name '*.java')
javac -encoding UTF-8 -source 1.8 -target 1.8 -bootclasspath "$platform:$tools/core-lambda-stubs.jar" -classpath "$platform" -d "$stage/classes" "${java[@]}"
mapfile -t classes < <(find "$stage/classes" -name '*.class')
"$tools/d8" --release --min-api 24 --lib "$platform" --output "$stage/apk" "${classes[@]}"
cp third_party/pixelmplus/PixelMplus12-Regular.ttf "$stage/assets/"
cp LICENSE NOTICE.md third_party/pixelmplus/LICENSE_E "$sdl/LICENSE.txt" "$stage/assets/licenses/"
"$tools/aapt2" link -o "$stage/base.apk" -I "$platform" --manifest packaging/android/AndroidManifest.xml \
    -A "$stage/assets" --min-sdk-version 24 --target-sdk-version 34 --version-code "$(awk -F. '{print $1*1000000+$2*1000+$3}' VERSION)" --version-name "$(cat VERSION)"
(cd "$stage/apk" && zip -qr "$stage/base.apk" lib classes.dex)
"$tools/zipalign" -p -f 4 "$stage/base.apk" "$stage/aligned.apk"
keytool -genkeypair -keystore "$stage/debug.keystore" -storepass android -keypass android -alias debug \
    -keyalg RSA -keysize 2048 -validity 365 -dname "CN=FFTrainman Debug"
apk="dist/FFTrainman-$1-debug.apk"
"$tools/apksigner" sign --ks "$stage/debug.keystore" --ks-pass pass:android --out "$apk" "$stage/aligned.apk"
"$tools/apksigner" verify "$apk"
cp docs/trainman/PORTS.md dist/
