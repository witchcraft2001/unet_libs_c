# sdcc (planned)

Placeholder for a future SDCC-based UNETLD port, as a second C dialect
alongside `solidc/`. Not implemented yet - `sdcc-sprinter-sdk` doesn't have
libman support at the time this repo was created.

SDCC C code on Sprinter conventionally loads at `0x8100` (window 2), so per
the memory-map rules in
[sprinter_unet_libs_core's README](https://github.com/witchcraft2001/sprinter_unet_libs_core#memory-map-rules)
its UNET DLL would load into **window 1** - the opposite of `solidc/`'s
window 2 (Solid C loads at `0x4100`, window 1). Whether SDCC's own DLL
loader has a window-3-only or similar hardcoding problem (like Solid C's
`loaddll()` - see `../docs/UNETLD-C.md`) needs checking against
`sdcc-sprinter-sdk`'s own libman binding once one exists, before assuming
`solidc/src/UNETLDW.ASM`'s approach transfers directly.

When this lands, it should follow the same shape as `solidc/`: its own
`include/`, `src/UNETLD.C` (+ any window-workaround assembly it turns out
to need), `examples/`, `tools/build.sh` - not a new top-level repo, per the
project family's design (see the root README's "Repo family" section).
