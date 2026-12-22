#!/usr/bin/env bash
set -euo pipefail
root=${1:?Usage: bash pahole.sh TOOLCHAIN_DIR}
ver=v1.29
commit=4ef47f84324e925051a55de10f9a4f44ef1da844
mkdir -p "$root"
dir=$(cd "$root" && pwd)/pahole-$ver

if [[ ! -x "$dir/bin/pahole" ]] || ! grep -Fxq "$commit" "$dir/.source-commit" 2>/dev/null; then
  rm -rf "$dir"
  tmp=$(mktemp -d)
  trap 'rm -rf "$tmp"' EXIT
  git clone --depth=1 --branch "$ver" --recurse-submodules --shallow-submodules \
    https://github.com/acmel/dwarves.git "$tmp/src"
  test "$(git -C "$tmp/src" rev-parse HEAD)" = "$commit"
  cmake -S "$tmp/src" -B "$tmp/build" \
    -DCMAKE_C_COMPILER=/usr/bin/cc \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_SHARED_LIBS=OFF \
    -D__LIB=lib \
    -DCMAKE_INSTALL_PREFIX="$dir"
  cmake --build "$tmp/build" -j"$(nproc)" --target pahole
  mkdir -p "$dir/bin"
  install -m 0755 "$tmp/build/pahole" "$dir/bin/pahole"
  echo "$commit" > "$dir/.source-commit"
  rm -rf "$tmp"
  trap - EXIT
fi

grep -Fx "$commit" "$dir/.source-commit"
test "$("$dir/bin/pahole" --version)" = "$ver"
"$dir/bin/pahole" --version
