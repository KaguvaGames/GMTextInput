#!/bin/bash
# Builds and runs the core's tests on Linux or macOS: tests/run.sh [folder with Unicode's test files]
set -e
cd "$(dirname "$0")"
E=../source/GMTextInput_gml/extensions/GMTextInput/source
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT
CC=${CC:-cc}; CXX=${CXX:-c++}
$CC -O1 -g -fsanitize=address,undefined -I$E/third_party/sheenbidi/Headers -c $E/third_party/gmtextinput_sheenbidi.c -o "$OUT/sb.o"
for f in $E/src/core/*.cpp core_test.cpp; do
  $CXX -std=c++17 -O1 -g -Wall -Wextra -Wshadow -Wconversion -fsanitize=address,undefined -I$E/third_party -I$E/third_party/sheenbidi/Headers -I$E/src/core \
    -c $f -o "$OUT/$(basename $f).o" &
done
wait
$CXX -fsanitize=address,undefined "$OUT"/*.o -o "$OUT/core_test"
UBSAN_OPTIONS=halt_on_error=1 "$OUT/core_test" "$@"
