/*
 * PING.C - ping a host through the configured UNET backend (Solid C port
 * of unet_libs_asm/examples/ping/ping.asm).
 *
 * Usage: PING <host>
 *
 * This program's own code runs in window 1 (0x4100 - Solid C's normal
 * load address), so the UNET DLL is loaded into window 2 - see the
 * memory-map rules in sprinter_unet_libs_core's README.
 *
 * Note: char/byte UNETLD state fields must be cast to (int) before
 * passing to printf() - see docs/UNETLD-C.md for why.
 */
#include <stdio.h>
#include "UNETLD.H"

#define EXIT_OK        0
#define EXIT_DLL       2
#define EXIT_NETWORK   3
#define EXIT_CONFIG    4
#define UNET_WINDOW    2
#define PING_COUNT     4
#define PING_TIMEOUT_MS 4000

static void printerr()
{
    printf("unetld error %d (net=%s)\n", (int)u_err, u_env);
}

int main(argc, argv)
int argc;
char **argv;
{
    char *host;
    union REGS regs;
    int i;

    printf("PING - UNET ping tool\n");

    if (argc < 2) {
        printf("Usage: PING <host>\n");
        return EXIT_CONFIG;
    }
    host = argv[1];

    unetrst();
    if (unetsel() < 0) {
        printerr();
        unetoff();
        return EXIT_CONFIG;
    }

    if (unetopn(UNET_WINDOW) < 0) {
        printerr();
        unetoff();
        return EXIT_DLL;
    }

    if (unetreq(UNET_CAP_PING) < 0) {
        printf("This backend does not support PING.\n");
        unetoff();
        return EXIT_NETWORK;
    }

    if (unetgo() < 0) {
        printerr();
        unetoff();
        return EXIT_NETWORK;
    }

    printf("Pinging %s\n", host);
    for (i = 0; i < PING_COUNT; i++) {
        regs.h.a = 0;
        regs.x.de = (int)host;
        regs.x.ix = 0;
        regs.x.iy = PING_TIMEOUT_MS;
        if (unetcal(UNET_FN_PING, &regs) < 0) {
            printf("  dispatch error (libman/DSS)\n");
        } else if (regs.h.a == NERR_OK) {
            printf("  time=%d ms\n", regs.x.de);
        } else if (regs.h.a == NERR_CANCEL) {
            break;
        } else if (regs.h.a == NERR_TIMEOUT) {
            printf("  timeout\n");
        } else if (regs.h.a == NERR_DNS) {
            printf("  host name could not be resolved\n");
        } else {
            printf("  failed, status=0x%02X\n", (int)regs.h.a & 0xFF);
        }
    }

    unetoff();
    return EXIT_OK;
}
