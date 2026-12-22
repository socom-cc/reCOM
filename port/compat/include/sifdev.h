/* Port compatibility header: the Sony EE sifdev.h (IOP file I/O and module/IOP control).
 * Implemented in port/compat/sce_iop.c on ps2sdk fileio, loadfile, iopheap and
 * iopcontrol. Prototypes follow the game's call sites. Shared and append-only: add
 * declarations, never rewrite or reorder others' lines. */
#ifndef SOCOM_COMPAT_SIFDEV_H
#define SOCOM_COMPAT_SIFDEV_H

/* Open flags (same values as the IOP ioman flags ps2sdk fioOpen takes). */
#define SCE_RDONLY 0x0001
#define SCE_WRONLY 0x0002
#define SCE_RDWR 0x0003
#define SCE_APPEND 0x0100
#define SCE_CREAT 0x0200
#define SCE_TRUNC 0x0400
#define SCE_EXCL 0x0800

#define SCE_SEEK_SET 0
#define SCE_SEEK_CUR 1
#define SCE_SEEK_END 2

#ifdef __cplusplus
extern "C" {
#endif

int sceOpen(const char *filename, int flag, ...);
int sceClose(int fd);
int sceRead(int fd, void *buf, int nbyte);
int sceWrite(int fd, const void *buf, int nbyte);
int sceLseek(int fd, int offset, int whence);

int sceSifLoadModule(const char *filename, int args, const char *argp);
int sceSifRebootIop(const char *imgname);
int sceSifSyncIop(void);
int sceSifInitIopHeap(void);
void sceSifLoadFileReset(void);
void sceFsReset(void);

/* Movie player (src/gamez/zMPEG): non-blocking read status, IOP heap and EE->IOP SIF DMA.
 * sceIoctl(fd, SCE_FS_EXECUTING, &status) answers status 0 (port reads are blocking). */
#define SCE_FS_EXECUTING 0x1
#define SCE_NOWAIT 0x8000
int sceIoctl(int fd, int req, void *arg);
void *sceSifAllocIopHeap(unsigned int size);
int sceSifFreeIopHeap(void *addr);

/* Module unload (zSysUnloadIRX 0x2f4d20) and device control (TRC power-off,
 * zsys_trc.cpp): implemented in port/compat/sce_iop.c. */
int sceSifStopModule(int modid, int args, const char *argp, int *result);
int sceSifUnloadModule(int modid);
int sceSifSearchModuleByName(const char *name); /* the module's id, below 0 when it is not loaded */
int sceUmount(const char *name);
int sceDevctl(const char *name, int cmd, const void *arg, unsigned int arglen, void *bufp, unsigned int buflen);

/* Port only: 1 when the module (base name, "USBKB.IRX") is offline in the port (never loaded),
 * so game code can skip binding an RPC server that will never appear. */
int socom_port_module_offline(const char *base);

#ifdef __cplusplus
}
#endif

/* EE -> IOP SIF DMA: ps2sdk has the Sony entry points (sifdma.h: sceSifSetDma, sceSifDmaStat
 * on SifDmaTransfer_t, the same layout); sceSifDmaData spells the Sony member names. */
#include <sifdma.h>
typedef struct {
	unsigned int data; /* EE source */
	unsigned int addr; /* IOP destination */
	unsigned int size;
	unsigned int mode;
} sceSifDmaData;
#ifdef __cplusplus
static inline unsigned int sceSifSetDma(sceSifDmaData *sdd, int len)
{
	return (unsigned int)sceSifSetDma((SifDmaTransfer_t *)sdd, len);
}
#endif

#endif /* SOCOM_COMPAT_SIFDEV_H */
