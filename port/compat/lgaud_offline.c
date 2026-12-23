/* Functional port lane: offline stand-ins for the Logitech USB headset audio library (lgAud, the EE
 * client of LGAUD.IRX; provider code in the release). Not provider code; nothing here is evidence
 * for the matching lane. The port has no USB audio: LGAUD.IRX and HEADSETO.IRX are offline modules
 * (port/compat/sce_iop.c), so there is no lgAud server to bind. The SOCOM 1
 * release calls two of them from its headset helpers (src/gamez/zSystem/zsys_bench.cpp) and reads no
 * result; SOCOM 2's voice (src/gamez/zNetwork/zNetVoice.cpp) calls the others, below:
 *   - lgAudInit (release 0x3d4f40, tail-called by HeadsetAudioInit 0x30ad30 (release)): the real
 *     one binds the RPC server, checks the module version (1.06) and creates its semaphore,
 *     returns 0 and halts the system on any failure; offline nothing is started and the answer
 *     is the library's error value 0x80000000;
 *   - lgAudPrepareForReboot (release 0x3d6350, called by HeadsetAudioShutdown 0x30ad00 (release)
 *     when its flag is set): the real one makes RPC call 0x14 and returns the server's answer, or
 *     0x80000000 when the call fails; offline there is no server: 0x80000000. */

int lgAudInit(void)
{
    return (int)0x80000000;
}

int lgAudPrepareForReboot(void)
{
    return (int)0x80000000;
}

/* lgAudEnumerate (release 0x3d5260, exact pair with the prototype's 0x3b5c78; called by
 * Headset::FindDevice 0x30ab10 (release), src/Apps/FTS/game/headset.cpp): the real one asks the
 * server for the device at the index and fills its record, answering 0 while there is one;
 * offline there is no USB audio device: the library's error value, and the record is left as it
 * is (FindDevice reads it only after a 0). */
int lgAudEnumerate(int index, void *desc)
{
    (void)index;
    (void)desc;
    return (int)0x80000000;
}

/* the calls of SOCOM 2's voice class (include/lgaud.h; src/gamez/zNetwork/zNetVoice.cpp): without a
 * device none is opened, so only the two hint calls and lgAudASync are ever reached, and they
 * report nothing new. */
#include <lgaud.h>

#define LGAUD_OFFLINE_ERROR ((int)0x80000000)

int lgAudOpen(int index, lgAudOpenParam *param, int *handle)
{
    (void)index; (void)param; (void)handle;
    return LGAUD_OFFLINE_ERROR;
}

int lgAudClose(int handle)
{
    (void)handle;
    return LGAUD_OFFLINE_ERROR;
}

int lgAudEnumHint(int *hint)
{
    (void)hint;
    return LGAUD_OFFLINE_ERROR;
}

int lgAudASync(int wait)
{
    (void)wait;
    return LGAUD_OFFLINE_ERROR;
}

int lgAudAEnumHint(int *hint)
{
    (void)hint;
    return LGAUD_OFFLINE_ERROR;
}

int lgAudStartRecording(int handle)
{
    (void)handle;
    return LGAUD_OFFLINE_ERROR;
}

int lgAudStopRecording(int handle)
{
    (void)handle;
    return LGAUD_OFFLINE_ERROR;
}

int lgAudStartPlayback(int handle)
{
    (void)handle;
    return LGAUD_OFFLINE_ERROR;
}

int lgAudStopPlayback(int handle)
{
    (void)handle;
    return LGAUD_OFFLINE_ERROR;
}

int lgAudRead(int handle, int mode, void *data, int *length)
{
    (void)handle; (void)mode; (void)data;
    *length = 0;
    return LGAUD_OFFLINE_ERROR;
}

int lgAudWrite(int handle, int mode, const void *data, int *length)
{
    (void)handle; (void)mode; (void)data;
    *length = 0; /* nothing taken: the caller stops */
    return LGAUD_OFFLINE_ERROR;
}

int lgAudSetPlaybackVolume(int handle, int channel, unsigned char volume)
{
    (void)handle; (void)channel; (void)volume;
    return LGAUD_OFFLINE_ERROR;
}

int lgAudSetRecordingVolume(int handle, int channel, unsigned char volume)
{
    (void)handle; (void)channel; (void)volume;
    return LGAUD_OFFLINE_ERROR;
}
