#!/usr/bin/env bash

# Regenerate the checked-in C++ for the builtin schema files.
# sharkc is compiled from these files, so CMake cannot generate them.

set -eu

root=$(cd "$(dirname "$0")" && pwd)
cd "$root"

schema_files=(
  shark/schema/types.shark
  shark/schema/std.shark
  shark/schema/schema.shark
)

for schema in "${schema_files[@]}"; do
  if [[ ! -f "$schema" ]]; then
    echo "Could not find $schema. Run this script from the repository." >&2
    exit 1
  fi
done

build_dir=build-upgrade
sharkc="$build_dir/shark/sharkc"

cmake --preset=vcpkg-upgrade

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

round=1
while true; do
  echo "Round $round"
  cmake --build "$build_dir" --target sharkc

  for schema in "${schema_files[@]}"; do
    "$sharkc" -F "$schema" -I . -o "$tmp" -l cpp
  done

  changed=0
  for schema in "${schema_files[@]}"; do
    base=${schema%.shark}
    if ! cmp -s "$base.sk.h" "$tmp/$base.sk.h" || ! cmp -s "$base.sk.cc" "$tmp/$base.sk.cc"; then
      cp "$tmp/$base.sk.h" "$base.sk.h"
      cp "$tmp/$base.sk.cc" "$base.sk.cc"
      changed=1
    fi
  done

  if [[ $changed -eq 0 ]]; then
    echo "Builtin schema files are up to date."
    break
  fi

  round=$((round + 1))
  if [[ $round -gt 5 ]]; then
    echo "Builtin schema files were still changing after 5 rounds." >&2
    exit 1
  fi
done
