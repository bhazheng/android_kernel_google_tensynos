#!/usr/bin/env bash
set -euo pipefail

tree=${1:?Usage: bash apply-ack73.sh PATH_TO_KERNEL}
dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/ack73" && pwd)
patches=()
while IFS= read -r name || [[ -n $name ]]; do
  [[ $name =~ ^[0-9]{4}-[a-zA-Z0-9._-]+\.patch$ && -f $dir/$name ]] ||
    { echo "Invalid series entry: $name" >&2; exit 1; }
  patches+=("$dir/$name")
done < "$dir/series"
(( ${#patches[@]} > 0 ))
git -c core.autocrlf=false -C "$tree" apply --whitespace=error --check "${patches[@]}"
git -c core.autocrlf=false -C "$tree" apply --whitespace=error "${patches[@]}"
echo "Applied ${#patches[@]} ACK 7.3 patches"
