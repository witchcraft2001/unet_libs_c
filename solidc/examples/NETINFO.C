/*
 * NETINFO.C - UNET backend smoke test (Solid C port of
 * unet_libs_asm/examples/netinfo/netinfo.asm).
 *
 * Selects and loads the DLL named by NET, prints its capabilities and ABI,
 * then walks the UNET GETINFO fields and prints the ones the backend has a
 * value for. Takes no arguments.
 *
 * This program's own code runs in window 1 (0x4100 - Solid C's normal load
 * address), so the UNET DLL is loaded into window 2 - see the memory-map
 * rules in sprinter_unet_libs_core's README.
 *
 * Note: char/byte UNETLD state fields (u_err, u_stat, u_flag, and the
 * union REGS byte field .h.a) must be cast to (int) before passing to
 * printf() - see docs/UNETLD-C.md for why (a real compiler quirk with
 * cross-module extern char arguments to variadic functions).
 */
#include <stdio.h>
#include "UNETLD.H"

#define EXIT_OK      0
#define EXIT_DLL     2
#define EXIT_NETWORK 3
#define EXIT_CONFIG  4
#define UNET_WINDOW  2

static void printerr()
{
    printf("unetld error %d (net=%s)\n", (int)u_err, u_env);
}

static void hexword(w, out)
unsigned w;
char *out;
{
    static char digits[] = "0123456789ABCDEF";
    out[0] = digits[(w >> 12) & 0xF];
    out[1] = digits[(w >> 8) & 0xF];
    out[2] = digits[(w >> 4) & 0xF];
    out[3] = digits[w & 0xF];
    out[4] = 0;
}

static void printcaps()
{
    char buf[5];
    hexword(u_caps, buf);
    printf("Capabilities: 0x%s ", buf);
    if (u_caps & UNET_CAP_TCP) printf("TCP ");
    if (u_caps & UNET_CAP_UDP) printf("UDP ");
    if (u_caps & UNET_CAP_RESOLVE) printf("RESOLVE ");
    if (u_caps & UNET_CAP_PING) printf("PING ");
    if (u_caps & UNET_CAP_MULTICHAN) printf("MULTICHAN ");
    if (u_caps & UNET_CAP_LISTEN) printf("LISTEN ");
    if (u_caps & UNET_CAP_RAWETH) printf("RAWETH ");
    if (u_caps & UNET_CAP_TRANSPARENT) printf("TRANSPARENT ");
    if (u_caps & UNET_CAP_RXFLOW) printf("RXFLOW ");
    if (u_caps & UNET_CAP_ASYNCSEND) printf("ASYNCSEND ");
    printf("\n");
}

static void printinfo(id, label)
int id;
char *label;
{
    union REGS regs;
    char buf[40];

    regs.h.a = id;
    regs.x.de = (int)buf;
    regs.x.ix = 40;
    regs.x.iy = 0;
    if (unetcal(UNET_FN_GETINFO, &regs) < 0) return;
    if (regs.h.a != NERR_OK) return;
    if (buf[0] == 0) return;
    printf("%s: %s\n", label, buf);
}

int main()
{
    char buf[5];

    printf("NETINFO - UNET backend smoke test\n");

    unetrst();
    if (unetsel() < 0) {
        printerr();
        unetoff();
        return EXIT_CONFIG;
    }
    printf("NET selected: %s\n", u_dll);

    if (unetopn(UNET_WINDOW) < 0) {
        printerr();
        unetoff();
        return EXIT_DLL;
    }

    if (unetgo() < 0) {
        printerr();
        unetoff();
        return EXIT_NETWORK;
    }

    printcaps();
    hexword(u_abi, buf);
    printf("ABI version: 0x%s\n", buf);

    printinfo(UNET_IF_BACKEND, "Backend");
    printinfo(UNET_IF_IP, "IP");
    printinfo(UNET_IF_MASK, "Netmask");
    printinfo(UNET_IF_GW, "Gateway");
    printinfo(UNET_IF_MAC, "MAC");
    printinfo(UNET_IF_DNS1, "DNS1");
    printinfo(UNET_IF_DNS2, "DNS2");
    printinfo(UNET_IF_IPSRC, "IP source");
    printinfo(UNET_IF_SSID, "SSID");
    printinfo(UNET_IF_BAUD, "Baud");
    printinfo(UNET_IF_NTP, "NTP");
    printinfo(UNET_IF_TZ, "TZ");
    printinfo(UNET_IF_HW, "Hardware");

    unetoff();
    return EXIT_OK;
}
