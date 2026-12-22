/* Port compatibility header: the Sony EE USB keyboard library (libusbkb.a), which the
 * release links (0x43d578 - 0x43ea1c (release); docs/release/notes/zInput.md) and ps2sdk does
 * not have. Only what the game calls, with the layouts the release's GetKeyReadThisFrame
 * and InitKeyreadStuff use; the spellings are the SDK's as far as known (guess: the type
 * names). The calls are offline in the port: port/compat/usbkb_offline.c. */
#ifndef SOCOM_COMPAT_LIBUSBKB_H
#define SOCOM_COMPAT_LIBUSBKB_H

#ifdef __cplusplus
extern "C" {
#endif

#define USBKB_MAX_KEYCODES 64

/* sceUsbKbSync modes */
#define USBKB_WAIT 0
#define USBKB_NO_WAIT 1

/* sceUsbKbGetInfo's answer (136 bytes; the release clears it before the call) */
typedef struct
{
	int max_connect;
	int now_connect;
	unsigned char status[128]; /* one byte per keyboard: connected */
} USBKBINFO_t;

/* sceUsbKbRead's answer (the release's static at 0x4efd80 (release)) */
typedef struct
{
	int led;                                 /* +0x0: LED state (bit 1 caps lock) */
	int mkey;                                /* +0x4: modifier keys */
	int len;                                 /* +0x8: key codes in keycode */
	unsigned short keycode[USBKB_MAX_KEYCODES]; /* +0xc */
} USBKBDATA_t;

int sceUsbKbInit(int *max_connect);
int sceUsbKbGetInfo(USBKBINFO_t *info);
int sceUsbKbRead(unsigned int no, USBKBDATA_t *data);
int sceUsbKbSync(int mode, int *result);
int sceUsbKbSetCodeType(unsigned int no, int type);
int sceUsbKbSetRepeat(unsigned int no, int sta_time, int interval); /* SOCOM 2 */
int sceUsbKbEnd(void); /* SOCOM 2 */

#ifdef __cplusplus
}
#endif

#endif /* SOCOM_COMPAT_LIBUSBKB_H */
