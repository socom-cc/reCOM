/* Functional port lane: offline stand-ins for the Sony EE USB keyboard library (libusbkb.a, the
 * EE client of USBKB.IRX; provider code in the release, 0x43d578 - 0x43ea1c (release)). Not
 * provider code; nothing here is evidence for the matching lane. The port has no USB keyboard:
 * USBKB.IRX is an offline module (port/compat/sce_iop.c), so there is no server to bind. The
 * game's callers are zin_keyboard.cpp's InitKeyreadStuff and GetKeyReadThisFrame (the soft
 * keyboard), which in the release call:
 *   - sceUsbKbInit (0x43d578 (release)): the real one binds RPC 0x80000211, creates its
 *     semaphore, reads the keyboard count into *max_connect and installs an interrupt handler;
 *     offline nothing is started, *max_connect is left as the caller set it, and 0 is returned
 *     (the caller ignores the result);
 *   - sceUsbKbSetCodeType (0x43dc50 (release)): stores the code type of keyboard `no`; offline
 *     there is no record: 0;
 *   - sceUsbKbGetInfo (0x43d808 (release)): RPC 1; offline the answer is no keyboard connected
 *     (the caller cleared it already), 0;
 *   - sceUsbKbRead (0x43d8a8 (release)): RPC 2; offline no data, 0 (not reached: no keyboard is
 *     connected);
 *   - sceUsbKbSync (0x43dcf0 (release)): waits for or polls the last request and writes its
 *     result; offline the request is done at once with result 0.
 * SOCOM 2 also calls
 *   - sceUsbKbSetRepeat (InitKeyreadStuff 0x24f510 (s2)): the key repeat of keyboard `no`; offline
 *     there is no record: 0;
 *   - sceUsbKbEnd (0x42e5a8 (s2), UninitKeyreadStuff): ends the client; offline nothing runs: 0. */
#include <libusbkb.h>

int sceUsbKbInit(int *max_connect)
{
    (void)max_connect;
    return 0;
}

int sceUsbKbSetCodeType(unsigned int no, int type)
{
    (void)no;
    (void)type;
    return 0;
}

int sceUsbKbSetRepeat(unsigned int no, int sta_time, int interval)
{
    (void)no;
    (void)sta_time;
    (void)interval;
    return 0;
}

int sceUsbKbEnd(void)
{
    return 0;
}

int sceUsbKbGetInfo(USBKBINFO_t *info)
{
    info->now_connect = 0;
    info->status[0] = 0;
    return 0;
}

int sceUsbKbRead(unsigned int no, USBKBDATA_t *data)
{
    (void)no;
    data->len = 0;
    return 0;
}

int sceUsbKbSync(int mode, int *result)
{
    (void)mode;
    *result = 0;
    return 0;
}
