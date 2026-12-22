#ifndef ZVIDEO_H
#define ZVIDEO_H

#include "gamez/zMath/zmath.h"
#include <libgraph.h> /* sceGsDBuff, sceGsStoreImage */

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

/* SOCOM 2: what zVid_Swap does while a movie runs (_zvid_public::mpegMode); one byte, as _zvid_mode.
 * guess: the names */
enum _zvid_mpeg_mode
{
	ZVID_MPEG_NONE,
	ZVID_MPEG_FRAME, /* whole pictures: drawn into the render buffer, copied into the shown one (finalcode) */
	ZVID_MPEG_224    /* 224 lines, the buffers swapped each time; DTV480P copies, as ZVID_MPEG_FRAME */
};

void zVid_Init(_zvid_mode mode);
void zVid_Uninit();
void zVid_Open();
/* In the release a second bool (0x31eed0 (release)): kickFrame starts the VIF1 FIFO and kicks the
 * next frame's set-up packet (or the movie packets); RebootIOP's loading-screen swap passes
 * false, every other caller true. guess: the parameter's name */
void zVid_Swap(bool doSwap, bool kickFrame);
void zVid_KickFinalPacket(bool fifo); /* SOCOM 2 */
void zVid_KickFramePacket(bool fifo); /* SOCOM 2 */
void zVid_KickBlurPacket(int count); /* SOCOM 2 */
void zVid_SetBlurAlpha(u64 alpha); /* SOCOM 2: a GS ALPHA value */
void zVid_SetBlurColor(u32 color); /* SOCOM 2: a GS RGBA value */
bool zVid_ReadZBuffer(const CPnt4D* pos, u32* z); /* SOCOM 2 */
void zVid_SyncV(); /* SOCOM 2 */
void zVid_FrameRestore();
void zVid_SetOffset(int x0, int y0, int x1, int y1); /* release 0x31f630; name: the user's decision (new-function-names-2.md row 401) */
void zVid_SetOffset(const IRECT* rect); /* SOCOM 2: width and height are the far corner here */
void zVid_SetScissorRect(int u0, int v0, int u1, int v1); /* release 0x31f6c0; name: the user's decision (row 402) */
void zVid_SetScissorRect(const IRECT* rect); /* SOCOM 2: likewise */
void zVid_ClearColor(u32* color); /* port: binary has only zVid_ClearColor__FPUi */
void SetGSReg(short reg, u64 value); /* port: SetGSReg__FsUl (0x308500); MW unsigned long is 64-bit */
void zVid_Sync0();
void zVid_ZTestOnWriteSet(bool set);

void zvid_KickPacket(unsigned long long *packet, int qwc, bool fifo, bool copy); /* SOCOM 2: copy is new */
void zvid_MpegReset(bool fifo); /* release: the bool is new (0x31f730 (release)): through the MFIFO, else by GIF DMA. guess: its name */
void zvid_SetVideoMode(_zvid_mode mode); /* SOCOM 2: the bool sync, never read, is gone */

/* The picture's mean brightness (SOCOM 2, zvid_draw.cpp) */
void zVid_InitLuminanceThread();
f32 zVid_GetAvgLuminance(u32 count);
int zVid_ExecStoreImage(sceGsStoreImage* image, unsigned __int128* dst);
extern int luminanceThreadId;  /* 0x558a18 (s2): the render pipe wakes the thread */
extern u32 luminanceWeighted;  /* 0x5599e0 (s2): set by CCamIris::Tick, one of its settings */

void uninitPssAudio();

extern _zvid_public zVid;

/* port: no DWARF type for zvid (624 bytes at 0x511040); layout from its accesses in
 * zvid_SetVideoMode (0x3087e0), zVid_Init (0x308690), zVid_Open (0x308590) and
 * zVid_Swap (0x307bc0). Member names are invented.
 * SOCOM 2 (0x5c7dc0 (s2)): draw_psm and disp_psm moved to _zvid_public; bgcolor is the whole 64-bit register
 * value; the transfer that reads the picture back stands at the end (guess: that it belongs to this object). */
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
	u32 display_height;           /* 0x254 */
	u64 bgcolor;                  /* 0x258: RGB, and at +3 the blend level: 0xff selects PMODE 0x62 */
	sceGsStoreImage store_image;  /* 0x260: one pixel of the render buffer (LuminanceThread) */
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
	u32 zBuf;    /* SOCOM 2 +0x38: the depth buffer's page (0x118) */
	u32 dispPsm; /* SOCOM 2 +0x3c: DISPFB PSM; was _zvid_private's disp_psm */
	u32 drawPsm; /* SOCOM 2 +0x40: sceGsSetDefDBuff psm; was _zvid_private's draw_psm */
	u32 renderWidth;
	u32 renderHeight;

	/* SOCOM 2 +0x4c: the picture's edges in GS coordinates (1728, 1824, 2368, 2272) */
	s32 screenLeft;
	s32 screenTop;
	s32 screenRight;
	s32 screenBottom;

	f32 minZ;
	f32 maxZ;
	s32 minZInt; /* SOCOM 2 +0x64: 10 and 65535, which minZ and maxZ are made from */
	s32 maxZInt;

	u32 textureBaseAddr;
	u32 textureEndAddr;

	_zvid_mode videoMode;
	_zvid_mode vidMode;

	f32 hblnkRate;

	_zvid_mpeg_mode mpegMode; /* SOCOM 2 +0x7c: three values; the release's bool doMpeg224 */

	bool pcrtcDo;
	IPNT2D pcrtcOffset;
	IPNT2D displayOffset; /* SOCOM 2 +0x88: moves the shown picture: x in pixels (times pcrtcOffset.x, the clocks of one), y in lines (18 in DTV480P) */

	bool blankDisplay; /* release: new member at +0x64: when set, a frame that is not swapped turns both read circuits off (PMODE 0x60, zVid_Swap 0x31f2dc (release)); zVid_Init clears it, CCinematicState::UnInit sets it, CCoreState::Tick clears it after a skipped swap. name: the user's decision, row M242 */
	bool clearOnSwap;   /* SOCOM 2 +0x91: zVid_Swap sends framecode's second packet (the clear) too; CCoreState turns it off while it runs, the two exit states turn it on */
	bool finalBilinear; /* SOCOM 2 +0x92: finalcode's copy smooths (TEX1_1 0x60); pcrtcDo no longer does */

	u16* ztest_on; /* DWARF uint16 * (VIF packets ztest_on_vif / ztest_off_vif); release: moved from +0x64 to +0x68 */
	u16* ztest_off; /* release: moved from +0x68 to +0x6c */

	s64 dmaFrameRestore;
};

class CVideo
{
public:
	static void Clear(bool all, u8 r, u8 g, u8 b, u8 a); /* SOCOM 2: `all` (guess: its name) clears the whole of GS memory */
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
	static void ReadGsRect(unsigned int gsaddr, const IPNT2D* pos, const IPNT2D* size, int psm, unsigned __int128* buf); /* SOCOM 2 */
	static void WriteGsMemory(unsigned int, unsigned __int128 *, unsigned int); /* static: 0x308a00 uses no object */
	static void Brightness(float); /* static: 0x307790 uses no object (CBrightnessTuner calls it with its own a0) */
	/* @socom-skeleton end 6CVideo */
};
#endif