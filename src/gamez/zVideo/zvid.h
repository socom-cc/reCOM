#ifndef ZVIDEO_H
#define ZVIDEO_H

#include "gamez/zMath/zmath.h"

class _zvid_public;

class CValve;
class CWindow;
class CRdrFile;

enum _zvid_mode
{
	ZVID_MODE_NTSC,
	ZVID_MODE_PAL,
	ZVID_MODE_DTV480P,
	ZVID_MODE_NUM
};

void zVid_Init(_zvid_mode mode);
void zVid_Uninit();
void zVid_Open();
/* In the release a second bool (0x31eed0 (release)): kickFrame starts the VIF1 FIFO and kicks the
 * next frame's set-up packet (or the movie packets); RebootIOP's loading-screen swap passes
 * false, every other caller true. guess: the parameter's name */
void zVid_Swap(bool doSwap, bool kickFrame);
void zVid_KickFinalPacket(bool fifo); /* SOCOM 2 */
void zVid_FrameRestore();
void zVid_SetOffset(int x0, int y0, int x1, int y1); /* release 0x31f630; name: the user's decision (new-function-names-2.md row 401) */
void zVid_SetScissorRect(int u0, int v0, int u1, int v1); /* release 0x31f6c0; name: the user's decision (row 402) */
void zVid_ClearColor(u32* color); /* port: binary has only zVid_ClearColor__FPUi */
void SetGSReg(short reg, u64 value); /* port: SetGSReg__FsUl (0x308500); MW unsigned long is 64-bit */
void zVid_Sync0();
void zVid_ZTestOn();
void zVid_ZTestOff();
void zVid_ZTestOnWriteSet(bool set);

void zvid_MpegReset(bool fifo); /* release: the bool is new (0x31f730 (release)): through the MFIFO, else by GIF DMA. guess: its name */
void zvid_SetVideoMode(_zvid_mode mode, bool sync); /* port: zvid_SetVideoMode__F10_zvid_modeb */

void uninitPssAudio();

extern _zvid_public zVid;

#include <libgraph.h> /* sceGsDBuff */

/* port: no DWARF type for zvid (624 bytes at 0x511040); layout from its accesses in
 * zvid_SetVideoMode (0x3087e0), zVid_Init (0x308690), zVid_Open (0x308590) and
 * zVid_Swap (0x307bc0). Member names are invented. */
struct _zvid_private
{
	sceGsDBuff db;                /* 0x000: sceGsSetDefDBuff target */
	u32 vsync_odd;                /* 0x230: !sceGsSyncV() of the last swap */
	u16* frame_fbp;               /* 0x234: framecode FBP field (framecode + 0x30) */
	u16* frame_fbmsk;             /* 0x238: framecode + 0x44, set to 0x7200 each swap */
	u32 pad_23c[2];
	u16* frame_restore;           /* 0x244: framecode + 0x80; release: framecode + 0xb0 (the clear's RGBAQ in the second packet) */
	u32 interlace;                /* 0x248: sceGsResetGraph inter */
	u32 field_mode;               /* 0x24c: sceGsResetGraph ffmode (SMODE2.FFMD) */
	u32 output_mode;              /* 0x250: sceGsResetGraph omode */
	u32 draw_psm;                 /* 0x254: sceGsSetDefDBuff psm */
	u32 disp_psm;                 /* 0x258: DISPFB PSM */
	u32 display_height;           /* 0x25c */
	u32 bgcolor;                  /* 0x260: RGBA; alpha 0xff selects PMODE 0x62 */
	u32 pad_264[3];
};

extern _zvid_private zvid;

extern CValve* lodLevel;

class _zvid_public
{
public:
	u32 wireFrameFlag; /* +0x0, DWARF name (was wideFrameFlag) */

	s32 showTextureBuffer;       /* +0x4, DWARF sint */
	s32 showTextureBufferFormat; /* +0x8, DWARF sint; frameNumber follows at +0x10 as in DWARF */

	s64 frameNumber;
	u32 frameRate;
	f32 frameTime;
	f32 runTime;
	f32 procTime;

	f32 aspect[2];
	u32 displayBuf; /* DWARF uint: GS frame buffer page (FBP) */
	u32 renderBuf;
	u32 renderWidth;
	u32 renderHeight;
	f32 minZ;
	f32 maxZ;

	u32 textureBaseAddr;
	u32 textureEndAddr;

	_zvid_mode videoMode;
	_zvid_mode vidMode;

	f32 hblnkRate;

	bool doMpeg224;

	bool pcrtcDo;
	IPNT2D pcrtcOffset;

	bool blankDisplay; /* release: new member at +0x64: when set, a frame that is not swapped turns both read circuits off (PMODE 0x60, zVid_Swap 0x31f2dc (release)); zVid_Init clears it, CCinematicState::UnInit sets it, CCoreState::Tick clears it after a skipped swap. name: the user's decision, row M242 */

	u16* ztest_on; /* DWARF uint16 * (VIF packets ztest_on_vif / ztest_off_vif); release: moved from +0x64 to +0x68 */
	u16* ztest_off; /* release: moved from +0x68 to +0x6c */

	s64 dmaFrameRestore;
};

class CVideo
{
public:
	static void Clear(u8 r, u8 g, u8 b, u8 a);
	static s32 MaxFrameRate(s32 fr); /* 0x308f20 returns the previous cap (int) */

	static s32 m_defaultFrameRate;
	static s32 m_maxFrameRate; /* .sdata 0x4753dc */
	static u32 m_brightness; /* .sdata 0x4753e0 (128): Brightness's sprite alpha; in the release also ApplyBrightness's test */
	static void ApplyBrightness(); /* release 0x31eb20 (zvid_video.cpp); name: the user's decision (new-function-names-2.md row 467) */
	/* @socom-skeleton decl 6CVideo */
public:
	static void Fade(float, unsigned char, unsigned char, unsigned char); /* static: 0x308ed0 uses no object */
	static void RestoreImage(char *);
	static void ReadGsMemory(unsigned int, unsigned __int128 *, unsigned int); /* static: 0x308ac0 uses no object */
	static void WriteGsMemory(unsigned int, unsigned __int128 *, unsigned int); /* static: 0x308a00 uses no object */
	static void Brightness(float); /* static: 0x307790 uses no object (CBrightnessTuner calls it with its own a0) */
	/* @socom-skeleton end 6CVideo */
};
#endif