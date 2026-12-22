/* Port compatibility header: the Sony EE libpad2.h, SOCOM 2's pad library (it replaced
 * libpad). Declared from the call sites in zin_main.cpp and from what the library's code
 * does with its arguments (0x4537e8 .. 0x454068 (s2)); the function, type and constant names
 * are guesses. The port's bodies are in port/compat/libpad2.c. */
#ifndef SOCOM_COMPAT_LIBPAD2_H
#define SOCOM_COMPAT_LIBPAD2_H

#ifdef __cplusplus
extern "C" {
#endif

/* scePad2CreateSocket's argument (32 bytes) */
typedef struct
{
	unsigned int option;    /* +0x0 */
	int port;               /* +0x4 */
	int slot;               /* +0x8 */
	int number;             /* +0xc */
	unsigned char name[16]; /* +0x10 */
} scePad2SocketParam;

/* scePad2Read's answer: the digital buttons, active low, in data[0] and data[1] (ids 0..15),
 * then a byte for each analog id from 16 on. The game keeps 256 bytes for it. */
typedef struct
{
	unsigned char data[256];
} scePad2ButtonState;

/* scePad2GetState */
#define scePad2StateNoLink  0
#define scePad2StateStable  1
#define scePad2StateExecCmd 2
#define scePad2StateError   3

/* scePad2GetButtonInfo's buttons */
enum
{
	SCE_PAD2_SELECT,
	SCE_PAD2_L3,
	SCE_PAD2_R3,
	SCE_PAD2_START,
	SCE_PAD2_UP,
	SCE_PAD2_RIGHT,
	SCE_PAD2_DOWN,
	SCE_PAD2_LEFT,
	SCE_PAD2_L2,
	SCE_PAD2_R2,
	SCE_PAD2_L1,
	SCE_PAD2_R1,
	SCE_PAD2_TRIANGLE,
	SCE_PAD2_CIRCLE,
	SCE_PAD2_CROSS,
	SCE_PAD2_SQUARE,
	SCE_PAD2_STICK_RX, /* 16: 0..255, 128 centred */
	SCE_PAD2_STICK_RY,
	SCE_PAD2_STICK_LX,
	SCE_PAD2_STICK_LY,
	SCE_PAD2_P_RIGHT,  /* 20: the pressures, 0..255 */
	SCE_PAD2_P_LEFT,
	SCE_PAD2_P_UP,
	SCE_PAD2_P_DOWN,
	SCE_PAD2_P_TRIANGLE,
	SCE_PAD2_P_CIRCLE,
	SCE_PAD2_P_CROSS,
	SCE_PAD2_P_SQUARE,
	SCE_PAD2_P_L1,
	SCE_PAD2_P_R1,
	SCE_PAD2_P_L2,
	SCE_PAD2_P_R2
};

int scePad2Init(int mode);
int scePad2End(void);
int scePad2CreateSocket(const scePad2SocketParam *param, void *addr); /* addr: 256 bytes, 64-aligned; the socket's number or negative */
int scePad2DeleteSocket(int socket_number);
int scePad2GetState(int socket_number);
int scePad2Read(int socket_number, scePad2ButtonState *data); /* the bytes read; negative: failed */
int scePad2GetButtonProfile(int socket_number, unsigned char *profile);
int scePad2GetButtonInfo(int socket_number, const scePad2ButtonState *data, int button); /* a digital button 0 / 1, an analog one its byte; -1: the pad has no such button */

#ifdef __cplusplus
}
#endif

#endif /* SOCOM_COMPAT_LIBPAD2_H */
