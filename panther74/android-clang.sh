#!/usr/bin/env bash
set -euo pipefail
root=${1:?Usage: bash android-clang.sh TOOLCHAIN_DIR}
pin=f1968cd2a867012b7c64ed58bd8c5d7a2372ecc3
name=clang-r639965
if [[ ! -f "$root/$name/.source-commit" ]]; then
  git init -q "$root"
  git -C "$root" config remote.origin.url https://android.googlesource.com/platform/prebuilts/clang/host/linux-x86
  git -C "$root" config remote.origin.promisor true
  git -C "$root" config remote.origin.partialclonefilter blob:none
  git -C "$root" fetch --depth=1 --no-tags --filter=blob:none origin "$pin"
  test "$(git -C "$root" rev-parse "$pin:$name")" = 0f2cddc4a27b4e82e5b8e157cb556943d651d5c6
  git -C "$root" checkout "$pin" -- "$name"
  echo "$pin" > "$root/$name/.source-commit"
fi
cd "$root/$name"
grep -Fx "$pin" .source-commit
grep -Fx "based on r639965" AndroidVersion.txt
for tool in clang clang++ ld.lld llvm-ar llvm-nm llvm-objcopy llvm-objdump llvm-readelf llvm-strip; do
  test -x "bin/$tool" || { echo "Missing $tool" >&2; exit 1; }
done
bin/clang --version
bin/ld.lld --version
