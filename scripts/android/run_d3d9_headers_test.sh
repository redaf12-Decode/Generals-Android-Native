#!/usr/bin/env bash
# Verifies the vendored D3D9-shaped Vulkan headers compile without Windows headers.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

cat > "$tmp/headers.cpp" <<'EOF'
#include "Platform/PosixD3D9/d3d9.h"
#include "Platform/PosixD3D9/d3d9caps.h"
#include "Platform/PosixD3D9/d3d9types.h"
int main() { return 0; }
EOF

"${CXX:-c++}" -std=c++17 -I "$root/Core/Libraries/Include" -fsyntax-only "$tmp/headers.cpp"
echo "D3D9-shaped Vulkan headers: OK"
