/* Port compatibility header: the Sony EE libvib.h (a pad's motors, by libpad2 socket). Only
 * what CPad::Tick (0x24dfe0 (s2)) calls; the names are guesses. The port's bodies are in
 * port/compat/libpad2.c. */
#ifndef SOCOM_COMPAT_LIBVIB_H
#define SOCOM_COMPAT_LIBVIB_H

#ifdef __cplusplus
extern "C" {
#endif

/* the motors the pad has, one bit each; negative: failed */
int sceVibGetProfile(int socket_number, unsigned char *profile); /* 0x453678 (s2) */

/* the motors' values as a bit string: bit 0 the small motor, bits 1..8 the big one */
int sceVibSetActParam(int socket_number, int profile_size, unsigned char *profile, int data_size, unsigned char *data); /* 0x4536f8 (s2) */

#ifdef __cplusplus
}
#endif

#endif /* SOCOM_COMPAT_LIBVIB_H */
