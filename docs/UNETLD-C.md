Read this in Russian: [UNETLD-CRU.md](UNETLD-CRU.md).

# UNETLD reference (Solid C)

`solidc/src/UNETLD.C` (+ `solidc/src/UNETLDW.ASM`) is a Solid C port of the
UNETLD loader/selector for the Sprinter Solid C toolchain
([solid_c-src](https://github.com/witchcraft2001/solid_c-src)). This
document covers the **Solid-C-specific** parts: the window-3 workaround,
the API, and several real compiler quirks discovered while writing and
verifying this port against the actual toolchain (every claim below was
checked by actually running `CC1.EXE`/`CC2.EXE`/`AS.EXE`/`LD.EXE` and
executing the result under `solid_c-src`'s Z80/DSS test harness, not just
read from documentation).

For the language-neutral *behavior* (the backend-selection algorithm, the
two independent failure planes, what each entry point does and why, the
`UNETLD_E_*`/`UNETLD_F_*` codes) see
[UNETLD-SPEC.md in sprinter_unet_libs_core](https://github.com/witchcraft2001/sprinter_unet_libs_core/blob/main/docs/UNETLD-SPEC.md) -
that document is the contract this Solid C port, the asm original and the
Pascal port all satisfy identically.

## Why `loaddll()` doesn't work, and what `UNETLDW.ASM` does instead

Solid C's stock `loaddll()` (`LOADDLL_` in `solid_c-src/tools/build_libman.py`)
hard-codes the load window to 3 (`LD A,3`). UNET forbids window 3 - the ESP
backend maps hardware there during every call (see the memory-map rules in
[core's README](https://github.com/witchcraft2001/sprinter_unet_libs_core#memory-map-rules)).
`UNETLDW.ASM` is a small hand-written wrapper, assembled with the same
`AS.EXE`, that calls the exact same `L_LOAD` entry point from `LIBMAN.IRL`
that `loaddll()` does - only the window byte comes from the caller instead
of being fixed. `unetopn()` calls it, always with window 2 (see below).

`calldll()` (used for every UNET function *dispatch*, not loading) has no
such problem - its wrapper never touches a window register at all; the
window is bound once at load time and stored per-handle by libman itself.
So `UNETLD.C` uses the stock `calldll()` for `unetcal()`, and only load
needed a replacement.

## The window 2 constraint

Solid C programs load at `0x4100` (window 1 - confirmed from real `LD.EXE`
output: `CODE SEGMENT: 4319h` for both examples, i.e. just past `0x4100`).
Per the memory-map rules, that means the UNET DLL must go into **window
2** - `unetopn()`'s `win` argument is a real parameter (matching the asm
and Pascal ports' shape) but in practice only `2` is correct for this
toolchain; both examples pass `UNET_WINDOW` (`= 2`).

## API

Public names are kept to 7 visible characters - see "Compiler quirks"
below for why.

| Name | Signature | Behavior |
| --- | --- | --- |
| `unetrst` | `void unetrst();` | Zero the entire state block. Always safe. |
| `unetsel` | `int unetsel();` | Read `NET`, resolve `u_tag`/`u_dll`. `0` / `-1` (`u_err` set on `-1`). |
| `unetopn` | `int unetopn(win);` | Load + validate the DLL. Pass `2`. `0` / `-1`. |
| `unetcal` | `int unetcal(func, regs);` | Dispatch one UNET function (`union REGS *regs`). `>=0` dispatch ok (check `regs->h.a`); `-1` dispatch failed. |
| `unetgo` | `int unetgo();` | Check config, then `NETINIT`. `0` / `-1`. |
| `unetreq` | `int unetreq(mask);` | Capability gate against `u_caps`. `0` if satisfied, else `-1`. |
| `unetoff` | `void unetoff();` | Idempotent teardown. |

State (read-only globals, short names - see "Compiler quirks"):
`u_hndl` (`int`, libman handle, `-1` = none), `u_caps`/`u_abi`
(`unsigned`), `u_err`/`u_stat`/`u_flag` (`char`), `u_tag[5]`, `u_dll[13]`,
`u_info[32]`, `u_env[80]`. See `UNETLD.H`'s own comment for the exact
`u_*` <-> asm-name correspondence, and UNETLD-SPEC.md for what each one
means.

`unetcal()`'s `regs` parameter is a plain `union REGS *` from `<dos.h>`
(the classic `WORDREGS`/`BYTEREGS` register-block union already used
elsewhere in this codebase, e.g. `intdos()`) - set `regs.h.a` /
`regs.x.de` / `regs.x.ix` / `regs.x.iy` before the call per the UNET
function's contract in
[UNETAPI.md](https://github.com/witchcraft2001/sprinter_unet_libs_core/blob/main/docs/UNETAPI.md),
read them back the same way afterwards.

## Compiler quirks discovered while building this (verified, not guessed)

Each of these was found by actually running the real toolchain and reading
its output - see the commit history of this file for the investigation.

1. **Public symbol names truncate to 8 characters by default** (`as/ASM1.ASM`'s
   `putlensym`), and Solid C's compiler appends a trailing `_` to every
   external C identifier (function or global variable) - confirmed from
   real `CC2`-generated `.ASM` (`main_`, `open_`, `close_`, ...). That
   leaves **7 visible characters** for any name that crosses a `.C`/`.ASM`
   file boundary - not just functions. `UNETLD.C`'s state variables
   (`u_hndl`, `u_caps`, ...) are externally visible (the example programs
   read them), so they get the same short-name treatment as the `unet*`
   function names, not just the loader entry points.

2. **`dos.h` has no self-include-guard.** Its `#ifndef _DOS_H_` wrapper (as
   used by `libman.h`) never actually fires, because `dos.h` itself never
   defines `_DOS_H_`. Including it twice in one translation unit (directly,
   *and* transitively via `<libman.h>`) produces `duplicate tag "WORDREGS"`
   and similar errors. Fix: never `#include <dos.h>` directly in this repo
   - `UNETLD.H` pulls it in exactly once, transitively, via `<libman.h>`
   (which *is* correctly self-guarded by `_LIBMAN_H_`).

3. **Even a correctly-guarded redundant `#include` can blow the compiler's
   fixed-size hash table.** `UNETLD.C` originally had its own (redundant,
   since `UNETLD.H` already pulls it in) `#include <libman.h>` line, and
   with it, compiling the full file failed with `hash table overflow`
   (`hash 1744/1744`) partway through - a hard, fixed-size resource limit
   of this vintage compiler shared across the whole translation unit
   (headers + code). Removing the redundant include (and an unused
   `#include <stdio.h>`) fixed it with room to spare. Lesson: keep each
   `.C` file's `#include` list minimal and non-redundant - this compiler's
   guards prevent *semantic* duplication but not necessarily the resource
   cost of reopening a file.

4. **A `char` global declared in one `.C` file, read via `extern` in
   another, is NOT correctly integer-promoted when passed directly to a
   variadic function.** `printf("%d", some_extern_char)` printed garbage
   (e.g. `19201` for a value of `1`) in a real, minimal, reproduced test;
   `printf("%d", (int)some_extern_char)` printed correctly. A `char` local
   to the *same* file passed the same way promotes fine - the bug is
   specific to cross-module `extern char`. **Rule applied throughout
   `NETINFO.C`/`PING.C`: always cast a `u_err`/`u_stat`/`u_flag`/
   `regs.h.a`-style byte to `(int)` before handing it to `printf()`.**

5. **`AS.EXE` silently emits an empty `.REL` from LF-only source** (no
   error) - it wants DOS/CRLF line endings. `solidc/tools/build.sh`
   normalizes every `.ASM` file (both the hand-written `UNETLDW.ASM` and
   every `CC2`-generated one) to CRLF right before assembling it.

6. **A literal `*/` inside a `/* ... */` block comment's prose ends the
   comment early**, exactly like `{ }` comments in the DSS Pascal dialect
   (see `unet_libs_pascal`'s docs for that sibling bug) - there is no
   comment nesting. Watch for accidentally writing `SOMETHING_*` directly
   followed by `/SOMETHING_ELSE` in a comment (`UNETLD_E_*/UNETLD_F_*`,
   for instance - written with a space instead: `UNETLD_E_* / UNETLD_F_*`).

7. **This is a K&R (pre-ANSI) compiler**: function definitions use the old
   `name(args) argtype-decls { ... }` form (see `UNETLD.C`'s `unetopn`,
   `unetcal`, ...), and header prototypes are empty-parenthesis
   (`int unetopn();`, matching `LIBMAN.H`'s own `int loaddll();` style) -
   there is no ANSI parameter-typed prototype form.

## Verified against the real compiler

`solidc/tools/build.sh` is not aspirational - it has been run end to end
against the real `solid_c-src` `CC1.EXE`/`CC2.EXE`/`AS.EXE`/`LD.EXE`
toolchain: both examples compile, assemble, link (`CODE SEGMENT: 4319h`,
confirming window 1 placement), and run cleanly under `solid_c-src`'s
`ld/test/dss-exe.js` harness (`NETINFO` and `PING` both print their
expected "unetld error 1 (net=)" message and exit with code 4 when `NET`
is unset - matching `UNETLD_E_NOENV`/`EXIT_CONFIG`; `PING` with no
argument prints "Usage: PING &lt;host&gt;" and also exits 4). Testing
against a live UNET backend (an actual ESP or RTL card) still needs MAME
or real hardware - that part is out of scope for this host-only check.

The linker prints `Multiple definition: ERRNO_` for every program here (a
harmless old-style "common symbol" collision from `<stdlib.h>`'s
non-`extern` `char errno;` declaration being pulled into more than one
`.C` file) - it is a warning, not a link failure; every example still
links and runs correctly despite it.
