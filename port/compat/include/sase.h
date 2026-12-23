/* Functional port lane: the part of the speech coder with voice fonts that SOCOM 2's voice class calls
 * (its wrappers VoiceCodec... and Sase... 0x3950e0 .. 0x395670 in src/gamez/zNetwork/zNetVoice.cpp).
 * Provider interface, no debug data: the shapes come from those calls in SOCOM 2's prototype
 * (addresses given); every name is a guess after the wrappers' names and what they do with it. */
#ifndef PORT_COMPAT_SASE_H
#define PORT_COMPAT_SASE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SaseEncoder SaseEncoder;
typedef struct SaseDecoder SaseDecoder;

/* a frame of samples and its packet (VoiceCodec +0x8 and +0x20) */
typedef struct SaseFrame
{
    short *samples;               /* +0x0 */
    unsigned short sample_count;  /* +0x4 */
    char *packet;                 /* +0x8 */
    unsigned short packet_size;   /* +0xc */
    unsigned short unk_0e;
    unsigned char unk_10;
    unsigned short length;        /* +0x12: the bytes written */
    unsigned char more;           /* +0x14: a byte behind the packet starts the next one */
} SaseFrame;

typedef struct SaseParams
{
    unsigned char unk_00[0x3c];
    unsigned short frame_samples; /* +0x3c */
    unsigned char unk_3e[0x22];
    unsigned long long frame_bits; /* +0x60 */
    unsigned char unk_68[8];      /* guess: the end; the caller's block has 0x70 bytes */
} SaseParams;

int saseSetMalloc(void *(*allocate)(unsigned int, unsigned int));                        /* 0x4afc08 */
int saseSetFree(void (*release)(void *));                                  /* 0x4afc28 */
int saseGetDefaultParams(SaseParams *params);                              /* 0x4ae728 */
int saseDecoderCreate(SaseDecoder **decoder);                              /* 0x4ae890 */
int saseDecoderDestroy(SaseDecoder **decoder);                             /* 0x4ae928 */
int saseDecode(SaseDecoder *decoder, SaseFrame *frame);                    /* 0x4ae828: the packet to samples, a part a call */
int saseDecoderIsDone(SaseDecoder *decoder, unsigned char *done);          /* 0x4ae9b8: 1: the packet is used up */
int saseEncoderCreate(SaseEncoder **encoder);                              /* 0x4a8650 */
int saseEncoderDestroy(SaseEncoder **encoder);                             /* 0x4a86f0 */
int saseEncode(SaseEncoder *encoder, SaseFrame *frame);                    /* 0x4a8548: the samples to a packet */
int saseSetPitch(SaseEncoder *encoder, float value);                       /* 0x4a81d8: a voice font's first value */
int saseSetPitchRange(SaseEncoder *encoder, float value);                  /* 0x4a8228: its second */
int saseSetTract(SaseEncoder *encoder, float value);                       /* 0x4a8278: its third */
int saseWhisperOn(SaseEncoder *encoder, float value);                      /* 0x4a82c8: its sixth */
int saseWhisperOff(SaseEncoder *encoder);                                  /* 0x4a84f8 */
int saseRoboOn(SaseEncoder *encoder, float a, float b);                    /* 0x4a8318: its fourth and fifth */
int saseRoboOff(SaseEncoder *encoder);                                     /* 0x4a8458 */
int saseFontOn(SaseEncoder *encoder);                                      /* 0x4a8368 */
int saseFontOff(SaseEncoder *encoder);                                     /* 0x4a83b8 */
int saseVadOn(SaseEncoder *encoder);                                       /* 0x4ab408 */
int saseVadOff(SaseEncoder *encoder);                                      /* 0x4ab4b8 */
int saseGainOn(SaseEncoder *encoder);                                      /* 0x4ab6d0 */
int saseGainOff(SaseEncoder *encoder);                                     /* 0x4ab720 */
int saseVadSetA(SaseEncoder *encoder, short value);                        /* 0x4ab540: 0x1e */
int saseVadSetB(SaseEncoder *encoder, short value);                        /* 0x4ab5e0: 0x96 */
int saseVadSetC(SaseEncoder *encoder, short value);                        /* 0x4ab810: 0 */
int saseVadSetThreshold(SaseEncoder *encoder, short value);                /* 0x4ab770 */
int saseGetLevel(SaseEncoder *encoder, short *value);                      /* 0x4ab680 */
int saseGetGainHint(SaseEncoder *encoder, short *value);                   /* 0x4ab860: below 0: too loud, above: too quiet */

#ifdef __cplusplus
}
#endif

#endif
