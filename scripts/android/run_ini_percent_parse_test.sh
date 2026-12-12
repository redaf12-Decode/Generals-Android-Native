#!/usr/bin/env bash
# Verifies the Android INI number scanner accepts retail percent values.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

python3 - "$root/Core/GameEngine/Source/Common/INI/INI.cpp" "$tmp/test.cpp" <<'PY'
import sys
from pathlib import Path

source = Path(sys.argv[1]).read_text()
start = source.index("template <typename Type>")
end = source.index("\n}\n\n#endif", start) + 3
scan_type = source[start:end].replace("throw INI_INVALID_DATA;", 'throw std::invalid_argument("bad");')

program = r'''#define __ANDROID__ 1
#include <charconv>
#include <string>
#include <string_view>
#include <type_traits>
#include <stdexcept>
#include <cstdlib>
#include <cstdio>
#include <cmath>
using Int64 = long long;
#define DEBUG_ASSERTCRASH(c, m) ((void)0)
''' + scan_type + r'''
int main() {
    int failures = 0;
    auto expect = [&](bool condition, const char* message) {
        if (!condition) {
            std::fprintf(stderr, "FAIL: %s\n", message);
            ++failures;
        }
    };

    expect(std::fabs(scanType<double>("150%") - 150.0) < 1e-9, "150%");
    expect(std::fabs(scanType<double>("50.0%") - 50.0) < 1e-9, "50.0%");
    expect(std::fabs(scanType<double>("0.3%") - 0.3) < 1e-9, "0.3%");
    expect(std::fabs(scanType<double>("100f") - 100.0) < 1e-9, "100f");
    expect(std::fabs(scanType<double>("200F") - 200.0) < 1e-9, "200F");
    expect(std::fabs(scanType<double>("0.5") - 0.5) < 1e-9, "0.5");
    expect(std::fabs(scanType<double>("-12.25") + 12.25) < 1e-9, "-12.25");
    expect(scanType<int>("42") == 42, "int 42");

    for (const char* invalid : {"abc", "%", "12abc", "1.0x"}) {
        bool threw = false;
        try {
            (void)scanType<double>(invalid);
        } catch (...) {
            threw = true;
        }
        expect(threw, invalid);
    }

    if (failures) {
        return 1;
    }
    std::puts("INI percent parsing: OK");
    return 0;
}
'''
Path(sys.argv[2]).write_text(program)
PY

"${CXX:-c++}" -std=c++17 -Wall -Wextra -o "$tmp/test" "$tmp/test.cpp"
"$tmp/test"
