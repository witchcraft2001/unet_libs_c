# sprinter_unet_libs_c

C bindings and examples for UNET network support on Sprinter. Currently
covers **Solid C** (`solidc/`); a future **SDCC** dialect (`sdcc/`, not
implemented yet - see [sdcc/README.md](sdcc/README.md)) will live
alongside it in this same repo rather than as a separate one. The backend
DLLs, the frozen ABI and the API reference live in
[sprinter_unet_libs_core](https://github.com/witchcraft2001/sprinter_unet_libs_core)
(pulled in as `extern/core`).

## solidc/

- `solidc/src/UNETLD.C` + `solidc/src/UNETLDW.ASM` - a port of the asm
  loader/selector (`unetld.asm`). `UNETLDW.ASM` exists specifically to work
  around Solid C's stock `loaddll()` hard-coding window 3, which UNET
  forbids - see [docs/UNETLD-C.md](docs/UNETLD-C.md), **read this first**:
  it documents several real Solid C compiler quirks (an unguarded
  `dos.h`, a fixed-size compiler hash table, a cross-module `extern char`
  varargs-promotion bug, `AS.EXE`'s CRLF requirement, ...) discovered and
  verified while building this port, that will bite you if you extend it;
- two runnable examples (`NETINFO`, `PING`), verified to compile, assemble
  and link against the real Solid C toolchain (see
  [docs/UNETLD-C.md](docs/UNETLD-C.md#verified-against-the-real-compiler)).

Target toolchain: [solid_c-src](https://github.com/witchcraft2001/solid_c-src)
(`CC1.EXE`/`CC2.EXE`/`AS.EXE`/`LD.EXE`). Asm and Pascal bindings live in
their own sibling repos,
[sprinter_unet_libs_asm](https://github.com/witchcraft2001/sprinter_unet_libs_asm)
and [sprinter_unet_libs_pascal](https://github.com/witchcraft2001/sprinter_unet_libs_pascal).

Every document here exists in both languages - Russian versions carry an
`RU` suffix: [READMERU.md](READMERU.md),
[docs/UNETLD-CRU.md](docs/UNETLD-CRU.md).

## Using this as a submodule

```sh
git submodule add https://github.com/witchcraft2001/sprinter_unet_libs_c.git extern/unet_libs_c
```

Clone (or update) recursively so the nested `core` submodule comes along
too:

```sh
git clone --recursive <your-repo>
# or, in an existing checkout:
git submodule update --init --recursive
```

libman itself is **not** vendored here or pulled in transitively - Solid C
programs get it from `solid_c-src/distr/LIBMAN.IRL` at link time. Point
your own build at wherever your project keeps a `solid_c-src` checkout.

## Build integration (solidc)

```c
#include <stdio.h>
#include "UNETLD.H"

int main()
{
    unetrst();
    if (unetsel() < 0) { /* u_err set, u_env has the raw NET value */ }
    if (unetopn(2) < 0) { /* window 2 - see docs/UNETLD-C.md */ }
    if (unetgo() < 0)   { /* NETSTART */ }
    /* ... unetcal(UNET_FN_*, &regs) ... */
    unetoff();
    return 0;
}
```

Link `UNETLD.REL`, `UNETLDW.REL`, `LIBMAN.IRL` and `CLIB.IRL` together (see
`solidc/tools/build.sh` for the exact `LD.EXE` module list). Header search
path needs `extern/core/bindings/solidc` (for `UNET.H`) and
`solidc/include` (for `UNETLD.H`).

```sh
SOLIDC_ROOT=/path/to/solid_c-src solidc/tools/build.sh all
```

Default assumes `solid_c-src` is three directories up from this repo (see
the script for the exact default path) - override with `SOLIDC_ROOT` if
yours lives elsewhere.

## Environment variables and memory-map rules

Both are properties of the UNET ABI itself, not this repo - see
[core's README](https://github.com/witchcraft2001/sprinter_unet_libs_core#environment-variables)
for the `NET` selection rules and bring-up tools, and
[core's memory-map rules](https://github.com/witchcraft2001/sprinter_unet_libs_core#memory-map-rules)
for the window/buffer constraints.

## Building and running the examples

```sh
make            # host compile-check: CC1 -> CC2 -> AS -> LD for both examples
make netinfo    # or just one
```

See [docs/UNETLD-C.md](docs/UNETLD-C.md#verified-against-the-real-compiler)
for what this actually verifies (compiles/assembles/links/runs cleanly
under the Solid C test harness) versus what it does not (there is no UNET
backend in that harness, so the network paths themselves need MAME or real
hardware to exercise).

## License

BSD 3-Clause, see [LICENSE](LICENSE).
