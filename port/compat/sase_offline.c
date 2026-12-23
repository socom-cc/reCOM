/* Functional port lane: offline stand-ins for the speech coder with voice fonts (include/sase.h). Not
 * provider code; nothing here is evidence for the matching lane. No voice goes out or comes in
 * without a network, so nothing is coded: no coder is made (its handle stays NULL, for which the
 * callers skip their settings), a packet is empty and at once used up. */
#include <string.h>
#include <sase.h>

#define SASE_OFFLINE_ERROR (-1)

int saseSetMalloc(void *(*allocate)(unsigned int, unsigned int))
{
    (void)allocate;
    return 0;
}

int saseSetFree(void (*release)(void *))
{
    (void)release;
    return 0;
}

int saseGetDefaultParams(SaseParams *params)
{
    memset(params, 0, sizeof(*params));
    params->frame_samples = 160; /* VoiceCodecEncode copies 320 bytes */
    params->frame_bits = 64;     /* VoiceCodecDecode takes 8 bytes */
    return 0;
}

int saseDecoderCreate(SaseDecoder **decoder)
{
    *decoder = NULL;
    return SASE_OFFLINE_ERROR;
}

int saseDecoderDestroy(SaseDecoder **decoder)
{
    (void)decoder;
    return SASE_OFFLINE_ERROR;
}

int saseDecode(SaseDecoder *decoder, SaseFrame *frame)
{
    (void)decoder;
    frame->sample_count = 0;
    return SASE_OFFLINE_ERROR;
}

int saseDecoderIsDone(SaseDecoder *decoder, unsigned char *done)
{
    (void)decoder;
    *done = 1; /* else VoiceCodecDecode never ends */
    return SASE_OFFLINE_ERROR;
}

int saseEncoderCreate(SaseEncoder **encoder)
{
    *encoder = NULL;
    return SASE_OFFLINE_ERROR;
}

int saseEncoderDestroy(SaseEncoder **encoder)
{
    (void)encoder;
    return SASE_OFFLINE_ERROR;
}

int saseEncode(SaseEncoder *encoder, SaseFrame *frame)
{
    (void)encoder;
    frame->length = 0;
    return SASE_OFFLINE_ERROR;
}

int saseSetPitch(SaseEncoder *encoder, float value)
{
    (void)encoder; (void)value;
    return SASE_OFFLINE_ERROR;
}

int saseSetPitchRange(SaseEncoder *encoder, float value)
{
    (void)encoder; (void)value;
    return SASE_OFFLINE_ERROR;
}

int saseSetTract(SaseEncoder *encoder, float value)
{
    (void)encoder; (void)value;
    return SASE_OFFLINE_ERROR;
}

int saseWhisperOn(SaseEncoder *encoder, float value)
{
    (void)encoder; (void)value;
    return SASE_OFFLINE_ERROR;
}

int saseWhisperOff(SaseEncoder *encoder)
{
    (void)encoder;
    return SASE_OFFLINE_ERROR;
}

int saseRoboOn(SaseEncoder *encoder, float a, float b)
{
    (void)encoder; (void)a; (void)b;
    return SASE_OFFLINE_ERROR;
}

int saseRoboOff(SaseEncoder *encoder)
{
    (void)encoder;
    return SASE_OFFLINE_ERROR;
}

int saseFontOn(SaseEncoder *encoder)
{
    (void)encoder;
    return SASE_OFFLINE_ERROR;
}

int saseFontOff(SaseEncoder *encoder)
{
    (void)encoder;
    return SASE_OFFLINE_ERROR;
}

int saseVadOn(SaseEncoder *encoder)
{
    (void)encoder;
    return SASE_OFFLINE_ERROR;
}

int saseVadOff(SaseEncoder *encoder)
{
    (void)encoder;
    return SASE_OFFLINE_ERROR;
}

int saseGainOn(SaseEncoder *encoder)
{
    (void)encoder;
    return SASE_OFFLINE_ERROR;
}

int saseGainOff(SaseEncoder *encoder)
{
    (void)encoder;
    return SASE_OFFLINE_ERROR;
}

int saseVadSetA(SaseEncoder *encoder, short value)
{
    (void)encoder; (void)value;
    return SASE_OFFLINE_ERROR;
}

int saseVadSetB(SaseEncoder *encoder, short value)
{
    (void)encoder; (void)value;
    return SASE_OFFLINE_ERROR;
}

int saseVadSetC(SaseEncoder *encoder, short value)
{
    (void)encoder; (void)value;
    return SASE_OFFLINE_ERROR;
}

int saseVadSetThreshold(SaseEncoder *encoder, short value)
{
    (void)encoder; (void)value;
    return SASE_OFFLINE_ERROR;
}

int saseGetLevel(SaseEncoder *encoder, short *value)
{
    (void)encoder;
    *value = 0;
    return SASE_OFFLINE_ERROR;
}

int saseGetGainHint(SaseEncoder *encoder, short *value)
{
    (void)encoder;
    *value = 0;
    return SASE_OFFLINE_ERROR;
}
