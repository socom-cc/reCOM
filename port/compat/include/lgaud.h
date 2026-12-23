/* Functional port lane: the part of the Logitech USB headset library (lgAud, the EE client of LGAUD.IRX)
 * that SOCOM 2's voice class calls (src/gamez/zNetwork/zNetVoice.cpp). Provider interface, no debug
 * data: the shapes come from the calls in SOCOM 2's prototype (addresses given); the names are the
 * library's own where its messages give them, else guesses after them. The calls answer 0 or an
 * error (negative). headset.cpp declares the three calls it needs itself. */
#ifndef PORT_COMPAT_LGAUD_H
#define PORT_COMPAT_LGAUD_H

#ifdef __cplusplus
extern "C" {
#endif

/* what lgAudOpen is asked for (CZNetVoice::OpenHeadset 0x394c10: 16 bytes) */
typedef struct lgAudOpenParam
{
    unsigned char mode;               /* +0x0: 3: records and plays (guess) */
    unsigned char unk_01;
    unsigned char record_channels;    /* +0x2 */
    unsigned char record_bits;        /* +0x3 */
    unsigned short record_rate;       /* +0x4 */
    unsigned short record_buffer;     /* +0x6 */
    unsigned char play_channels;      /* +0x8 */
    unsigned char play_bits;          /* +0x9 */
    unsigned short play_rate;         /* +0xa */
    unsigned short play_buffer;       /* +0xc */
    unsigned short unk_0e;
} lgAudOpenParam;

int lgAudOpen(int index, lgAudOpenParam *param, int *handle);
int lgAudClose(int handle);
int lgAudEnumHint(int *hint);              /* 1 in hint: a device was plugged in */
int lgAudASync(int wait);                  /* whether the last asynchronous call is done */
int lgAudAEnumHint(int *hint);             /* lgAudEnumHint without waiting */
int lgAudStartRecording(int handle);
int lgAudStopRecording(int handle);
int lgAudStartPlayback(int handle);
int lgAudStopPlayback(int handle);
int lgAudRead(int handle, int mode, void *data, int *length);        /* length: asked for, then read */
int lgAudWrite(int handle, int mode, const void *data, int *length); /* length: given, then taken */
int lgAudSetPlaybackVolume(int handle, int channel, unsigned char volume);  /* 0 .. 100 */
int lgAudSetRecordingVolume(int handle, int channel, unsigned char volume);

#ifdef __cplusplus
}
#endif

#endif
