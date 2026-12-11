#!/usr/bin/env bash
# Builds the Android APK with the engine linked as libgeneralsx.so.
#
#   scripts/android/build-apk.sh [debug|release]
#
# Requires JDK 17+, ANDROID_SDK_ROOT (or ANDROID_HOME) and the NDK version pinned in
# android/app/build.gradle.kts. Run scripts/android/setup-sdk.sh once to install them.
set -euo pipefail

ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
ANDROID_DIR="$ROOT/android"
SDK_ROOT="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
VARIANT="${1:-debug}"

case "$VARIANT" in
    debug|release) ;;
    *) echo "usage: $0 [debug|release]" >&2; exit 2 ;;
esac

[ -n "$SDK_ROOT" ] || {
    echo "Set ANDROID_SDK_ROOT (or ANDROID_HOME) to your Android SDK." >&2
    exit 1
}
[ -d "$SDK_ROOT" ] || { echo "Android SDK not found at $SDK_ROOT" >&2; exit 1; }
[ -x "$ANDROID_DIR/gradlew" ] || {
    echo "android/gradlew is missing. Run 'gradle wrapper' inside android/ first." >&2
    exit 1
}

printf 'sdk.dir=%s\n' "$SDK_ROOT" > "$ANDROID_DIR/local.properties"

cd "$ANDROID_DIR"
./gradlew --no-daemon ":app:testDebugUnitTest" ":app:assemble${VARIANT^}" -PgeneralsLinkEngine=ON

APK="$ANDROID_DIR/app/build/outputs/apk/$VARIANT/app-$VARIANT.apk"
if [ "$VARIANT" = "release" ] && [ ! -f "$APK" ]; then
    APK="$ANDROID_DIR/app/build/outputs/apk/release/app-release-unsigned.apk"
fi
echo "APK: $APK"

# Keep the CMake engine library next to the APK so it can be inspected or reused.
for ABI in arm64-v8a x86_64; do
    LIB=$(find "$ANDROID_DIR/app/build/intermediates/stripped_native_libs/$VARIANT" \
        -path "*/out/lib/$ABI/libgeneralsx.so" -print -quit)
    if [ -z "$LIB" ]; then
        LIB=$(find "$ANDROID_DIR/app/build/intermediates/merged_native_libs/$VARIANT" \
            -path "*/out/lib/$ABI/libgeneralsx.so" -print -quit)
    fi
    if [ -z "$LIB" ]; then
        echo "libgeneralsx.so missing for $ABI" >&2
        exit 1
    fi
    DEST="$ANDROID_DIR/app/build/outputs/native/$VARIANT/$ABI"
    mkdir -p "$DEST"
    cp "$LIB" "$DEST/libgeneralsx.so"
    echo "Engine: $DEST/libgeneralsx.so"
done

if [ -f "$APK" ]; then
    for ABI in arm64-v8a x86_64; do
        unzip -Z1 "$APK" | grep -F -x "lib/$ABI/libgeneralsx.so" > /dev/null || {
            echo "APK does not contain lib/$ABI/libgeneralsx.so" >&2
            exit 1
        }
    done
    echo "Install: adb install -r $APK"
fi
