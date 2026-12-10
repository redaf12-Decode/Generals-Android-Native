#!/usr/bin/env bash
# Installs the Android SDK packages this port needs. Idempotent.
#
#   scripts/android/setup-sdk.sh
#
# Override the destination with ANDROID_SDK_ROOT (default: $HOME/Android/Sdk).
set -euo pipefail

SDK_ROOT="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-$HOME/Android/Sdk}}"
CMDLINE_TOOLS_VERSION="11076708"
NDK_VERSION="${ANDROID_NDK_VERSION:-27.2.12479018}"
COMPILE_SDK="${ANDROID_COMPILE_SDK:-35}"
BUILD_TOOLS="${ANDROID_BUILD_TOOLS:-35.0.0}"

say() { printf '[android-sdk] %s\n' "$*"; }
fail() { printf '[android-sdk] ERROR: %s\n' "$*" >&2; exit 1; }

for tool in curl unzip java; do
    command -v "$tool" >/dev/null 2>&1 || fail "missing '$tool' (install JDK 17+ and unzip)"
done

SDKMANAGER="$SDK_ROOT/cmdline-tools/latest/bin/sdkmanager"
if [ ! -x "$SDKMANAGER" ]; then
    say "downloading Android command-line tools into $SDK_ROOT"
    mkdir -p "$SDK_ROOT/cmdline-tools"
    tmp=$(mktemp -d)
    trap 'rm -rf "$tmp"' EXIT
    curl -fsSL -o "$tmp/cmdtools.zip" \
        "https://dl.google.com/android/repository/commandlinetools-linux-${CMDLINE_TOOLS_VERSION}_latest.zip"
    unzip -q "$tmp/cmdtools.zip" -d "$tmp"
    rm -rf "$SDK_ROOT/cmdline-tools/latest"
    mv "$tmp/cmdline-tools" "$SDK_ROOT/cmdline-tools/latest"
fi

export ANDROID_SDK_ROOT="$SDK_ROOT"
export ANDROID_HOME="$SDK_ROOT"

yes | "$SDKMANAGER" --licenses >/dev/null
"$SDKMANAGER" --install \
    "platform-tools" \
    "platforms;android-${COMPILE_SDK}" \
    "build-tools;${BUILD_TOOLS}" \
    "ndk;${NDK_VERSION}" \
    "cmake;3.22.1"

say "installed"
say "export ANDROID_SDK_ROOT=$SDK_ROOT"
say "export ANDROID_HOME=$SDK_ROOT"
say "export ANDROID_NDK_HOME=$SDK_ROOT/ndk/$NDK_VERSION"
