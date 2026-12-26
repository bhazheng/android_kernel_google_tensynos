#!/usr/bin/env bash
set -euo pipefail

tree=${1:?Usage: bash apply-ack73.sh PATH_TO_KERNEL}
dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/ack73" && pwd)
patches=()
while IFS= read -r name || [[ -n $name ]]; do
  [[ -z $name || $name == \#* ]] && continue
  [[ $name =~ ^[0-9]{4}-[a-zA-Z0-9._-]+\.patch$ && -f $dir/$name ]] ||
    { echo "Invalid series entry: $name" >&2; exit 1; }
  patches+=("$dir/$name")
done < "$dir/series"
(( ${#patches[@]} > 0 ))
# Later commits can modify lines introduced by earlier ones. A single
# --check reads the original files for every patch, so replay the series
# on a disposable copy of just the affected files before touching the tree.
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
(
  cd "$tree"
  git apply --numstat -z "${patches[@]}" |
    while IFS=$'\t' read -r -d '' added removed path; do
      if [[ -f $path && ! -e $scratch/$path ]]; then
        cp --parents -- "$path" "$scratch/"
      fi
    done
)
git -c core.autocrlf=false -C "$scratch" apply --whitespace=error "${patches[@]}"
git -c core.autocrlf=false -C "$tree" apply --whitespace=error "${patches[@]}"
echo "Applied ${#patches[@]} ACK 7.3 patches"
