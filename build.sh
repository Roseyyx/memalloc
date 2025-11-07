#!/bin/bash

set -eu
script_path="$(realpath "$0")"
root="$(dirname "$script_path")"

pushd "$(dirname "$0")"

compiler=${CC:-gcc}

src_files=(
  src/main.c
)

mkdir -p build
pushd build >>/dev/null

all_src=""
for p in "${src_files[@]}"; do
  all_src+=" ../${p}"
done

common_opts="-I$root/src -Wall -lz"
debug_opts="--debug -g --optimize -DDEBUG $common_opts"

compile="$compiler -o memalloc.so -fPIC -shared $all_src $debug_opts"

echo "$compile"
$compile

popd >>/dev/null
popd >>/dev/null
