#!/usr/bin/env sh
# Build out/rom.bin with the local SGDK and Java in ../../tools.
set -e
cd "$(dirname "$0")"
root="$(cd ../.. && (pwd -W 2>/dev/null || pwd))"
export GDK="${GDK:-$root/tools/sgdk}"
jre="$(echo "$root"/tools/jre/*)"
if [ -d "$jre/bin" ]; then PATH="$(cd "$jre/bin" && pwd):$PATH"; fi
# Start clean: stale objects can survive changes to the art.
if [ $# -eq 0 ]; then rm -rf out res/resources.h; fi
python tools/make_assets.py
python tools/check_level.py
"$GDK/bin/make" -f "$GDK/makefile.gen" "$@"
# A plain build also refreshes the ready-made ROM kept in the repository.
if [ $# -eq 0 ]; then mkdir -p release; cp out/rom.bin release/scarletscarf.bin; fi
