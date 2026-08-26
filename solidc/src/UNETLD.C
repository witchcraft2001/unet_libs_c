/*
 * UNETLD.C - UNET backend selector and loader (Solid C port).
 *
 * See UNETLD.H and docs/UNETLD-C.md for the API, and
 * sprinter_unet_libs_core's docs/UNETLD-SPEC.md for the behavior contract
 * this file implements (shared with unet_libs_asm/include/unetld.asm and
 * unet_libs_pascal/src/UNETLD.PAS).
 *
 * unetlod() (window-parameterized DLL load) is implemented in
 * UNETLDW.ASM, not here - see that file for why loaddll() cannot be used.
 */
#include <stdlib.h>
#include <string.h>
#include "UNETLD.H"

int  u_hndl;
unsigned u_caps;
unsigned u_abi;
char u_err;
char u_stat;
char u_flag;
char u_tag[5];
char u_dll[13];
char u_info[32];
char u_env[80];

extern int unetlod();          /* (name, win) - UNETLDW.ASM */

void unetrst()
{
    int i;
    u_hndl = -1;
    u_caps = 0;
    u_abi = 0;
    u_err = 0;
    u_stat = 0;
    u_flag = 0;
    u_tag[0] = 0;
    u_dll[0] = 0;
    u_env[0] = 0;
    for (i = 0; i < 32; i++) u_info[i] = 0;
}

static char upcase(c)
char c;
{
    if (c >= 'a' && c <= 'z') return c - 32;
    return c;
}

/* Alias table: exceptions where NET's value differs from the DLL tag. The
   one built-in entry mirrors unetld.asm's ALIAS_TABLE (WIFI -> ESP, for
   NETUP's NET=WIFI). Add further "if (strcmp(value,"X")==0) return "Y";"
   branches here to extend it - and keep unet_libs_asm and
   unet_libs_pascal's tables in sync. */
static char *resolvealias(value)
char *value;
{
    if (strcmp(value, "WIFI") == 0) return "ESP";
    return value;
}

int unetsel()
{
    char *raw;
    int len, i;
    char c;

    u_env[0] = 0;
    raw = getenv("NET");
    if (raw == 0 || raw[0] == 0) {
        u_err = UNETLD_E_NOENV;
        return -1;
    }

    len = strlen(raw);
    if (len > 79) len = 79;        /* clamp to u_env's capacity */
    for (i = 0; i < len; i++) u_env[i] = upcase(raw[i]);
    u_env[len] = 0;

    if (len < 3 || len > 4) {
        u_err = UNETLD_E_BADVALUE;
        return -1;
    }
    for (i = 0; i < len; i++) {
        c = u_env[i];
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z'))) {
            u_err = UNETLD_E_BADVALUE;
            return -1;
        }
    }

    strcpy(u_tag, resolvealias(u_env));
    strcpy(u_dll, "UNET");
    strcat(u_dll, u_tag);
    strcat(u_dll, ".DLL");
    u_err = 0;
    return 0;
}

int unetopn(win)
int win;
{
    int h, i, ok;
    union REGS regs;

    h = unetlod(u_dll, win);
    if (h < 0) {
        u_err = UNETLD_E_LOAD;
        return -1;
    }
    u_hndl = h;
    u_flag |= UNETLD_F_LOADED;

    if (infodll(u_hndl, u_info) < 0) {
        u_err = UNETLD_E_INFO;
        return -1;
    }

    /* Validate the L1 name at header offset 16: "UNET" + u_tag. Prefix
       only - the version suffix is intentionally not checked (see
       UNETLD-SPEC.md). */
    ok = (u_info[16] == 'U' && u_info[17] == 'N' &&
          u_info[18] == 'E' && u_info[19] == 'T');
    if (ok) {
        for (i = 0; u_tag[i] != 0; i++)
            if (u_info[20 + i] != u_tag[i]) ok = 0;
    }
    if (!ok) {
        u_err = UNETLD_E_NAME;
        return -1;
    }

    regs.h.a = 0; regs.x.de = 0; regs.x.ix = 0; regs.x.iy = 0;
    if (unetcal(UNET_FN_GETCAPS, &regs) < 0) {
        u_err = UNETLD_E_CALL;
        return -1;
    }
    u_stat = regs.h.a;
    if (regs.h.a != NERR_OK) {
        u_err = UNETLD_E_CALL;
        return -1;
    }
    u_caps = regs.x.de;
    u_abi = regs.x.ix;

    if (((u_abi / 256) & 0xFF) != ((UNET_ABI_VERSION / 256) & 0xFF)) {
        u_err = UNETLD_E_ABI;
        return -1;
    }

    u_err = 0;
    return 0;
}

int unetcal(func, regs)
int func;
union REGS *regs;
{
    return calldll(u_hndl, func, regs);
}

int unetgo()
{
    union REGS regs;

    regs.h.a = 0xFF; regs.x.de = 0; regs.x.ix = 0; regs.x.iy = 0;
    if (unetcal(UNET_FN_STATUS, &regs) < 0) {
        u_err = UNETLD_E_CALL;
        return -1;
    }
    u_stat = regs.h.a;
    if (regs.h.a != NERR_OK && regs.h.a != NERR_NONET) {
        u_err = UNETLD_E_STATUS;
        return -1;
    }

    regs.h.a = 0; regs.x.de = 0; regs.x.ix = 0; regs.x.iy = 0;
    if (unetcal(UNET_FN_NETINIT, &regs) < 0) {
        u_err = UNETLD_E_CALL;
        return -1;
    }
    u_stat = regs.h.a;
    if (regs.h.a != NERR_OK) {
        u_err = UNETLD_E_NETINIT;
        return -1;
    }

    u_flag |= UNETLD_F_NETINIT;
    u_err = 0;
    return 0;
}

int unetreq(mask)
unsigned mask;
{
    if ((u_caps & mask) == mask) return 0;
    return -1;
}

void unetoff()
{
    union REGS regs;

    if (u_flag & UNETLD_F_NETINIT) {
        regs.h.a = 0; regs.x.de = 0; regs.x.ix = 0; regs.x.iy = 0;
        unetcal(UNET_FN_NETDONE, &regs);
    }
    if (u_flag & UNETLD_F_LOADED) {
        freedll(u_hndl);
    }
    unetrst();
}
