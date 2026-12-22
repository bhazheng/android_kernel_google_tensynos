#!/usr/bin/env bash
set -euo pipefail
root=${1:?Usage: bash neutron-clang.sh TOOLCHAIN_DIR}
tag=06092026
name="neutron-clang-$tag"
url="https://github.com/Neutron-Toolchains/clang-build-catalogue/releases/download/$tag/$name.tar.zst"
sha256="531083928c8e37f6b31e324dbfd0b5a8323f989b1c57ff2c1368b889b5b1bd30"
mkdir -p "$root"
dir=$(cd "$root" && pwd)/$name

if [[ ! -f "$dir/.source-sha256" ]] || ! grep -Fxq "$sha256" "$dir/.source-sha256"; then
  rm -rf "$dir"
  mkdir -p "$dir"
  archive=$(mktemp)
  trap 'rm -f "$archive"' EXIT
  curl -fsSL --retry 3 --retry-delay 5 -o "$archive" "$url"
  echo "$sha256  $archive" | sha256sum -c -
  tar --zstd -xf "$archive" -C "$dir"
  rm -f "$archive"
  trap - EXIT
  echo "$sha256" > "$dir/.source-sha256"
fi

if ! "$dir/bin/clang" --version >/dev/null 2>&1; then
  glibc_dir="$dir/.glibc"
  if [[ ! -x "$glibc_dir/usr/lib/ld-linux-x86-64.so.2" ]]; then
    rm -rf "$glibc_dir"
    mkdir -p "$glibc_dir"
    for pkg in glibc gcc-libs; do
      curl -fsSL --retry 3 --retry-delay 5 \
        "https://archlinux.org/packages/core/x86_64/$pkg/download/" |
        tar --zstd -xf - -C "$glibc_dir"
    done
    ln -sfn "$glibc_dir/usr/lib" "$glibc_dir/usr/lib64"
  fi
  rpath="$dir/lib:$glibc_dir/usr/lib"
  interp="$glibc_dir/usr/lib/ld-linux-x86-64.so.2"
  while IFS= read -r -d '' bin; do
    if patchelf --print-interpreter "$bin" >/dev/null 2>&1; then
      patchelf --set-rpath "$rpath" --force-rpath --set-interpreter "$interp" "$bin"
    fi
  done < <(find "$dir" -type f -executable -print0)
fi

cd "$dir"
grep -Fx "$sha256" .source-sha256
for tool in clang clang++ ld.lld llvm-ar llvm-nm llvm-objcopy llvm-objdump llvm-readelf llvm-strip; do
  test -x "bin/$tool" || { echo "Missing $tool" >&2; exit 1; }
done
bin/clang --version
bin/ld.lld --version
printf 'int ok(void){return 0;}\n' | bin/clang --target=aarch64-linux-gnu -x c -c - -o /dev/null
