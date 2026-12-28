#!/bin/sh
# Copies Raptor's data files from the folder passed as the first argument into
# ../data, which Xcode copies into the app. The shareware version has
# FILE0000.GLB and FILE0001.GLB. The full version also has FILE0002.GLB through
# FILE0004.GLB.
set -eu

src=${1:?usage: import-data.sh /path/to/folder/with/FILE0000.GLB}
data=$(cd "$(dirname "$0")/.." && pwd)/data

for n in 0 1; do
	[ -f "$src/FILE000$n.GLB" ] || { echo "error: FILE000$n.GLB is missing from $src" >&2; exit 1; }
done

mkdir -p "$data"
for n in 0 1 2 3 4; do
	[ ! -f "$src/FILE000$n.GLB" ] || cp "$src/FILE000$n.GLB" "$data/"
done
echo "imported $(ls "$data" | wc -l | tr -d ' ') files into $data"
