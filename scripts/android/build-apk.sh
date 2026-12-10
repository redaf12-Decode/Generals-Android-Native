#!/usr/bin/env bash
# Builds the Android bootstrap APK.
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
./gradlew --no-daemon ":app:testDebugUnitTest" ":app:assemble${VARIANT^}"

APK="$ANDROID_DIR/app/build/outputs/apk/$VARIANT/app-$VARIANT.apk"
echo "APK: $APK"
if [ -f "$APK" ]; then
    echo "Install: adb install -r $APK"
fi
