; ============================================================================
; UNETLDW.ASM - window-parameterized DLL load, for AS.EXE.
;
; loaddll() (Solid C's stock wrapper, LIBMAN.H) hard-codes window 3 - see
; tools/build_libman.py's LOADDLL_ body ("LD A,3 / CALL L_LOAD##") in
; solid_c-src. UNET forbids window 3 (the ESP backend maps hardware there
; during every call - see the memory-map rules in sprinter_unet_libs_core's
; README), so UNETLD cannot use loaddll() and needs this small wrapper
; instead. It calls the exact same L_LOAD entry point from LIBMAN.IRL that
; loaddll() does - only the window byte differs, taken from the caller.
;
; C prototype (see UNETLD.H): int unetlod(char *name, int win);
; Solid C's calling convention for a 2-argument function is HL = 1st arg,
; DE = 2nd arg (verified against real CC2-generated call sites - no stack
; push for up to 3 fixed arguments). Only E (win is 1 or 2, NEVER 3) is
; used; L_LOAD wants the window in A.
; Returns: HL = handle (>=0) on success, -1 (0FFFFh) on failure.
; ============================================================================
        NAME    ('UNETLDW')
        CSEG
        PUBLIC  UNETLOD_
        EXTRN   L_LOAD
UNETLOD_:
        LD      A,E
        CALL    L_LOAD##
        RET     NC
        LD      HL,0FFFFh
        RET
        END
