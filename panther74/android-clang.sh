#!/usr/bin/env bash
set -euo pipefail
root=${1:?Usage: bash android-clang.sh TOOLCHAIN_DIR}
pin=f1968cd2a867012b7c64ed58bd8c5d7a2372ecc3
name=clang-r639965
url="https://android.googlesource.com/platform/prebuilts/clang/host/linux-x86/+archive/$pin/$name.tar.gz"
if [[ ! -f "$root/$name/.source-commit" ]]; then
  rm -rf "$root/$name"
  mkdir -p "$root/$name"
  curl -fsSL --retry 3 --retry-delay 5 "$url" | tar -xz -C "$root/$name"
  echo "$pin" > "$root/$name/.source-commit"
fi
cd "$root/$name"
grep -Fx "$pin" .source-commit
grep -Fx "24.0.1" AndroidVersion.txt
grep -Fx "based on r639965" AndroidVersion.txt
for tool in clang clang++ ld.lld llvm-ar llvm-nm llvm-objcopy llvm-objdump llvm-readelf llvm-strip; do
  test -x "bin/$tool" || { echo "Missing $tool" >&2; exit 1; }
done
bin/clang --version
bin/ld.lld --version
