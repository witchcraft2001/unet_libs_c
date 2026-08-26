/*
 * UNETLD.H - Solid C bindings for the UNET backend selector/loader.
 *
 * Behavioral port of unet_libs_asm/include/unetld.asm and
 * unet_libs_pascal/src/UNETLD.PAS. The exact algorithm, error conditions
 * and UNETLD_E_* / UNETLD_F_* codes are specified language-neutrally in
 * docs/UNETLD-SPEC.md (and its RU mirror) in sprinter_unet_libs_core - all
 * three ports satisfy that same contract. See docs/UNETLD-C.md in this
 * repo for the C-specific API summary and the window-3 workaround.
 *
 * Public names are kept to 7 visible characters: AS.EXE truncates external
 * symbols to 8 by default, and Solid C's compiler appends a trailing "_"
 * to every external C identifier (function or global variable).
 */
#ifndef _UNETLD_H_
#define _UNETLD_H_

#ifndef _C_TYPES_
#include <types.h>
#endif
/* dos.h (for union REGS, used by unetcal()'s callers) has no self-guard in
   this clib - pull it in exactly once, transitively, via libman.h's own
   (correctly guarded) include instead of including it here directly. */
#ifndef _LIBMAN_H_
#include <libman.h>
#endif
#include "UNET.H"

/* State (read-only from outside UNETLD.C) - see UNETLD-SPEC.md for what
   each one means; short names for the reason above.
     u_hndl  <-> HANDLE        u_dll   <-> DLL_NAME
     u_caps  <-> CAPS          u_info  <-> DLL_INFO
     u_abi   <-> ABI           u_env   <-> ENV_VALUE
     u_err   <-> ERROR         u_stat  <-> LAST_STATUS
     u_flag  <-> FLAGS         u_tag   <-> NET_TAG
*/
extern int  u_hndl;            /* libman handle, -1 = none */
extern unsigned u_caps;        /* GETCAPS capability bitmask */
extern unsigned u_abi;         /* GETCAPS ABI word (major<<8|minor) */
extern char u_err;             /* last UNETLD_E_* code, 0 = none */
extern char u_stat;            /* last NERR_* from STATUS/NETINIT */
extern char u_flag;            /* UNETLD_F_* bits */
extern char u_tag[5];          /* resolved tag, up to 4 chars + NUL */
extern char u_dll[13];         /* "UNETxxxx.DLL",0 */
extern char u_info[32];        /* libman l_info destination */
extern char u_env[80];         /* raw/upper-cased NET value */

void unetrst();                 /* zero the state block */
int  unetsel();                 /* read NET, resolve u_tag/u_dll. 0/-1, u_err set on -1 */
int  unetopn();                 /* (win) load + validate. 0/-1, u_err set on -1 */
int  unetcal();                 /* (func, regs) dispatch. >=0 dispatch ok (check regs->h.a); -1 dispatch failed */
int  unetgo();                  /* () NETSTART. 0/-1, u_err set on -1 */
int  unetreq();                 /* (mask) capability gate. 0 if all bits set, else -1 */
void unetoff();                 /* () idempotent teardown */

#endif
