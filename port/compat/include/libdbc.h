/* Port compatibility header: the Sony EE libdbc.h (the controller driver under libpad2 and
 * libvib: DBCMAN.IRX and its device modules). Only what the game calls
 * (CInput::OpenPadIO 0x24f330, ClosePadIO 0x24f300 (s2)); the names are guesses. The port's
 * bodies are in port/compat/libpad2.c. */
#ifndef SOCOM_COMPAT_LIBDBC_H
#define SOCOM_COMPAT_LIBDBC_H

#ifdef __cplusplus
extern "C" {
#endif

int sceDbcInit(void); /* 0x4527c0 (s2) */
int sceDbcEnd(void);  /* 0x452a00 (s2) */

#ifdef __cplusplus
}
#endif

#endif /* SOCOM_COMPAT_LIBDBC_H */
