#!/usr/bin/env bash
# Host compile-check: compiles src/UNETLD.C + src/UNETLDW.ASM + examples/*.C
# with the real Solid C toolchain (CC1 -> CC2 -> AS, then AS for the asm
# wrapper, then LD), producing build/*.EXE. There is no Sprinter
# hardware/emulator involved beyond the toolchain's own host harness - this
# only proves the C/asm compiles, assembles and links; run the resulting
# EXEs on MAME or real hardware to test them against an actual UNET backend.
#
# Requires a sibling checkout (not vendored as a submodule - see README):
#   SOLIDC_ROOT   solid_c-src checkout (default: ../../../solid_c-src)
#                 needs distr/{CC1,CC2,AS,LD}.EXE, distr/CLIB.IRL,
#                 distr/LIBMAN.IRL, distr/INCLUDE/*.H, ld/test/dss-exe.js,
#                 tools/run_dss_tool.js.
#
# Usage: tools/build.sh [all|netinfo|ping]
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
solidc_dir="$(cd "$script_dir/.." && pwd)"
repo_root="$(cd "$solidc_dir/.." && pwd)"
target="${1:-all}"

SOLIDC_ROOT="${SOLIDC_ROOT:-$repo_root/../../../solid_c-src}"

cc1="$SOLIDC_ROOT/distr/CC1.EXE"
cc2="$SOLIDC_ROOT/distr/CC2.EXE"
as_dss="$SOLIDC_ROOT/distr/AS.EXE"
ld_dss="$SOLIDC_ROOT/distr/LD.EXE"
clib_irl="$SOLIDC_ROOT/distr/CLIB.IRL"
libman_irl="$SOLIDC_ROOT/distr/LIBMAN.IRL"
dss_harness="$SOLIDC_ROOT/ld/test/dss-exe.js"
dss_tool="$SOLIDC_ROOT/tools/run_dss_tool.js"

for f in "$cc1" "$cc2" "$as_dss" "$ld_dss" "$clib_irl" "$libman_irl" "$dss_harness" "$dss_tool"; do
  if [[ ! -e "$f" ]]; then
    echo "Error: $f not found (SOLIDC_ROOT=$SOLIDC_ROOT)" >&2
    exit 1
  fi
done

core_unet_h="$repo_root/extern/core/bindings/solidc/UNET.H"
if [[ ! -f "$core_unet_h" ]]; then
  echo "Error: $core_unet_h not found." >&2
  echo "Run: git submodule update --init --recursive" >&2
  exit 1
fi

build_dir="$solidc_dir/build"
inc_dir="$build_dir/INCLUDE"
examples_dir="$build_dir/EXAMPLES"
rm -rf "$build_dir"
mkdir -p "$inc_dir" "$examples_dir"

cp "$SOLIDC_ROOT/distr/INCLUDE/"*.H "$inc_dir/"
cp "$core_unet_h" "$inc_dir/UNET.H"
cp "$solidc_dir/include/UNETLD.H" "$inc_dir/UNETLD.H"

declare -a include_args=()
for header in "$inc_dir"/*.H; do
  include_args+=(--in "$header:INCLUDE/$(basename "$header")")
done

# AS.EXE silently emits an empty .REL from LF-only source - normalize to
# CRLF before feeding it anything (verified against the real toolchain;
# see docs/UNETLD-C.md).
to_crlf() {
  awk '{ sub(/\r$/, ""); printf "%s\r\n", $0 }' "$1" > "$1.crlf"
  mv "$1.crlf" "$1"
}

assemble() {
  local name="$1" src="$2"
  cp "$src" "$build_dir/$name.ASM"
  to_crlf "$build_dir/$name.ASM"
  node "$dss_tool" --harness "$dss_harness" \
    --in "$build_dir/$name.ASM:$name.ASM" --out "$name.REL:$build_dir/$name.REL" \
    "$as_dss" "$name.ASM" >/dev/null
  echo "$build_dir/$name.REL: ok"
}

compile_c() {
  local name="$1" src="$2"
  cp "$src" "$examples_dir/$name.C"
  node "$dss_tool" --harness "$dss_harness" --cwd EXAMPLES "${include_args[@]}" \
    --in "$examples_dir/$name.C:EXAMPLES/$name.C" \
    --out "EXAMPLES/$name.TMC:$build_dir/$name.TMC" \
    "$cc1" "-a -I..\\INCLUDE $name.C"
  node "$dss_tool" --harness "$dss_harness" \
    --in "$build_dir/$name.TMC:$name.TMC" \
    --out "$name.ASM:$build_dir/$name.ASM" \
    "$cc2" "-k $name.TMC"
  to_crlf "$build_dir/$name.ASM"
  node "$dss_tool" --harness "$dss_harness" \
    --in "$build_dir/$name.ASM:$name.ASM" --out "$name.REL:$build_dir/$name.REL" \
    "$as_dss" "$name.ASM" >/dev/null
}

echo "assembling UNETLDW.ASM..."
assemble UNETLDW "$solidc_dir/src/UNETLDW.ASM"

echo "compiling UNETLD.C..."
compile_c UNETLD "$solidc_dir/src/UNETLD.C"

link_example() {
  local name="$1"
  echo "compiling $name.C..."
  compile_c "$name" "$solidc_dir/examples/$name.C"
  echo "linking $name.EXE..."
  node "$dss_tool" --harness "$dss_harness" --cwd EXAMPLES --exe-dir 'C:\WORK' \
    --in "$build_dir/$name.REL:EXAMPLES/$name.REL" \
    --in "$build_dir/UNETLD.REL:EXAMPLES/UNETLD.REL" \
    --in "$build_dir/UNETLDW.REL:EXAMPLES/UNETLDW.REL" \
    --in "$clib_irl:CLIB.IRL" \
    --in "$libman_irl:LIBMAN.IRL" \
    --out "EXAMPLES/$name.EXE:$build_dir/$name.EXE" \
    "$ld_dss" "$name=$name.REL,UNETLD.REL,UNETLDW.REL,LIBMAN.IRL/L,CLIB.IRL/L/GXMAIN/X"
  echo "$build_dir/$name.EXE: ok"
}

case "$target" in
  netinfo) link_example NETINFO ;;
  ping)    link_example PING ;;
  all)
    link_example NETINFO
    link_example PING
    ;;
  *)
    echo "Usage: $0 [all|netinfo|ping]" >&2
    exit 2
    ;;
esac
