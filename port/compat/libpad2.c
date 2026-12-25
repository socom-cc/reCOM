/* Port compatibility: SOCOM 2's pad libraries (libdbc, libpad2, libvib; compat/include/) over
 * the libpad calls of port/compat/libpad.c. Not provider code; nothing here is evidence for the
 * matching lane.
 *
 * ps2sdk has no client for Sony's DBCMAN.IRX, so the port keeps the pad driver of the first
 * game, PADMAN, which SOCOM 2's RebootIOP no longer loads: ps2sdk's rpadman.irx, linked into the
 * ELF, because the disc has none. It is written for SIO2MAN 2.x (it imports 2.03, the disc has
 * 2.04); the PADMAN and XPADMAN of the console's own ROM do not link with that one (-200). The three modules RebootIOP loads
 * for the pads instead (DBCMAN, SIO2D, DS2U_S1) are not loaded in the port (sce_iop.c's offline
 * list): nothing would talk to them, and the pads would have two drivers.
 *
 *   sceDbcInit            loads PADMAN (the linked-in one; with an older SIO2MAN, SOCOM 1's
 *                         disc, that one does not link: then the disc's or a ROM copy)
 *                         and starts libpad. Without the driver libpad is not started (its padInit
 *                         waits for the driver for ever) and no socket opens.
 *   sceDbcEnd             nothing (scePad2End has ended libpad)
 *   scePad2Init           nothing (libpad is up)
 *   scePad2End            closes the open sockets and ends libpad
 *   scePad2CreateSocket   scePadPortOpen; option, number and name are not used. Then the set-up below is
 *                         run through at once (about a second, two at the most; a quarter without
 *                         a pad): Sony's driver does it by itself while the game loads, and the
 *                         first menu asks for the pad in its first tick
 *   scePad2GetState       libpad2's driver sets a pad up by itself. PADMAN does not, so each call
 *                         also moves the set-up one step on: analog mode and locked, the motors
 *                         assigned, pressure mode. It is the state machine CPad::Tick had before
 *                         SOCOM 2 (0x219aa0). While it runs the answer is "executing".
 *   scePad2Read           scePadRead without the two status bytes in front
 *   scePad2GetButtonInfo  until the pad has been read, a button is up (0) and a stick or pressure
 *                         -1. Sony's gives -1 for all until the profile is read, then takes the
 *                         game's cleared record for every button held. PADMAN needs many ticks to
 *                         set a pad up: with Sony's answers a movie would stop at once
 *                         (playPss tests != 0)
 *   the profiles          made up from the pad's mode and its number of motors
 *   sceVibSetActParam     scePadSetActDirect, when a value has changed
 *
 * libpad.c's scripted pad (SOCOM_PORT_FAKE_PAD) and the test hooks that wrap scePadRead work as
 * before, but the game now reads the pad every tick (it was every second tick). */
#include <libdbc.h>
#include <libpad.h>
#include <libpad2.h>
#include <libvib.h>
#include <timer.h>
#include <kernel.h>
#include <loadfile.h>
#include <sifdev.h>
#include <string.h>

void socom_port_trace(const char *fmt, ...);

/* rpadman.irx (SOCOM_PAD_IRX: its path in the SDK, from port/CMakeLists.txt) */
__asm__(".section .data\n\t.balign 64\n"
        "socom_pad_irx:\n\t.incbin \"" SOCOM_PAD_IRX "\"\n"
        "socom_pad_irx_end:\n\t.balign 64\n\t.previous\n");
extern unsigned char socom_pad_irx[], socom_pad_irx_end[];

#define SOCKETS 2
#define DATA_BYTES 18 /* two bytes of buttons, four of sticks, twelve pressures */

enum
{
    PHASE_START = 0,
    PHASE_MODE_TABLE = 40,
    PHASE_SET_MODE,
    PHASE_WAIT_MODE,
    PHASE_PRESS_MODE = 70,
    PHASE_ACT_FUNC,
    PHASE_ACT_SUB,
    PHASE_ACT_SIZE,
    PHASE_ACT_ALIGN,
    PHASE_ENTER_PRESS = 76,
    PHASE_WAIT_PRESS,
    PHASE_READY = 99
};

static int driver_ready;

static struct
{
    int used;
    int port, slot;
    int state; /* scePadGetState's last answer */
    int phase;
    int id;    /* the pad's mode: 4 digital, 7 analog */
    int motors; /* -1: not asked yet */
    int motor;
    int has_data; /* scePad2Read has answered since the profile was last asked for */
    unsigned char sent[2]; /* the motor values the pad has */
    unsigned char rdata[32] __attribute__((aligned(64)));
} sockets[SOCKETS];

static int is_socket(int number)
{
    return number >= 0 && number < SOCKETS && sockets[number].used;
}

static int is_ready(int state)
{
    return state == scePadStateStable || state == scePadStateFindCTP1;
}

int sceDbcInit(void)
{
    int id;

    if (driver_ready)
        return 1;

    id = sceSifSearchModuleByName("padman");

    if (id < 0)
    {
        id = SifExecModuleBuffer(socom_pad_irx, (unsigned int)(socom_pad_irx_end - socom_pad_irx), 0, NULL, NULL);
        socom_port_trace("PAD: linked-in pad driver -> %d", id);
    }

    if (id < 0)
        id = sceSifLoadModule("cdrom0:\\RUN\\IRX\\PADMAN.IRX;1", 0, NULL);

    if (id < 0)
    {
        socom_port_trace("PAD: no pad driver (%d): the game runs without a pad", id);
#ifdef SOCOM_PORT_FAKE_PAD
        scePadInit(-1); /* the scripted pad needs none */
        driver_ready = 1;
        return 1;
#else
        return 0;
#endif
    }

    id = scePadInit(0);

    if (id < 0)
    {
        socom_port_trace("PAD: libpad did not start (%d): the game runs without a pad", id);
        return 0;
    }

    driver_ready = 1;
    return 1;
}

int sceDbcEnd(void)
{
    return 1;
}

int scePad2Init(int mode)
{
    (void)mode;
    return 1;
}

int scePad2End(void)
{
    int i;

    for (i = 0; i < SOCKETS; i++)
        scePad2DeleteSocket(i);

    if (driver_ready)
        scePadEnd();

    driver_ready = 0;
    return 1;
}

static void wait_for_set_up(int number);

int scePad2CreateSocket(const scePad2SocketParam *param, void *addr)
{
    int i;

    if (!driver_ready)
        return -1;

    for (i = 0; i < SOCKETS; i++)
    {
        if (sockets[i].used)
            continue;

        if (scePadPortOpen(param->port, param->slot, addr) == 0)
            return -1;

        memset(&sockets[i], 0, sizeof(sockets[i]));
        sockets[i].used = 1;
        sockets[i].port = param->port;
        sockets[i].slot = param->slot;
        sockets[i].motors = -1;
        wait_for_set_up(i);
        return i;
    }

    return -1;
}

int scePad2DeleteSocket(int number)
{
    if (!is_socket(number))
        return -1;

    sockets[number].used = 0;
    return scePadPortClose(sockets[number].port, sockets[number].slot);
}

/* one step of the pad's set-up; the phases and their tests are CPad::Tick's (0x219aa0) */
static void set_up(int number)
{
    int port = sockets[number].port;
    int slot = sockets[number].slot;
    int ready = is_ready(sockets[number].state);
    int id, i;

    switch (sockets[number].phase)
    {
    case PHASE_START:
        if (!ready)
            break;

        id = scePadInfoMode(port, slot, InfoModeCurID, 0);

        if (id == 0)
            break;

        i = scePadInfoMode(port, slot, InfoModeCurExID, 0);

        if (i > 0)
            id = i;

        sockets[number].id = id;
        sockets[number].phase = id == 7 ? PHASE_PRESS_MODE : id == 4 ? PHASE_MODE_TABLE : PHASE_READY;

        if (sockets[number].motors == -1)
            sockets[number].motors = scePadInfoAct(port, slot, -1, 0);
        break;

    case PHASE_MODE_TABLE:
        sockets[number].phase = scePadInfoMode(port, slot, InfoModeIdTable, -1) == 0 ? PHASE_READY : PHASE_SET_MODE;
        break;

    case PHASE_SET_MODE:
        if (scePadSetMainMode(port, slot, 1, 3) == 1)
            sockets[number].phase = PHASE_WAIT_MODE;
        break;

    case PHASE_WAIT_MODE:
        i = scePadGetReqState(port, slot);

        if (i == scePadReqStateFaild)
            sockets[number].phase = PHASE_SET_MODE;
        else if (i == scePadReqStateComplete)
            sockets[number].phase = PHASE_START;
        break;

    case PHASE_PRESS_MODE:
        sockets[number].phase = scePadInfoPressMode(port, slot) == 1 ? PHASE_ACT_FUNC : PHASE_READY;
        break;

    case PHASE_ACT_FUNC:
        if (ready)
            sockets[number].phase = scePadInfoAct(port, slot, sockets[number].motor, InfoActFunc) > 0 ? PHASE_ACT_SUB : PHASE_READY;
        break;

    case PHASE_ACT_SUB:
        if (ready)
            sockets[number].phase = scePadInfoAct(port, slot, sockets[number].motor, InfoActSub) > 0 ? PHASE_ACT_SIZE : PHASE_READY;
        break;

    case PHASE_ACT_SIZE:
        if (!ready)
            break;

        if (scePadInfoAct(port, slot, sockets[number].motor, InfoActSize) < 0)
        {
            sockets[number].phase = PHASE_READY;
            break;
        }

        sockets[number].motor++;
        sockets[number].phase = sockets[number].motor < sockets[number].motors ? PHASE_ACT_FUNC : PHASE_ACT_ALIGN;
        break;

    case PHASE_ACT_ALIGN:
    {
        unsigned char align[6];

        for (i = 0; i < 6; i++)
            align[i] = i < sockets[number].motors ? (unsigned char)i : 0xff;

        sockets[number].phase = scePadSetActAlign(port, slot, align) == 1 ? PHASE_ENTER_PRESS : PHASE_READY;
        break;
    }

    case PHASE_ENTER_PRESS:
        if (scePadEnterPressMode(port, slot) == 1)
            sockets[number].phase = PHASE_WAIT_PRESS;
        break;

    case PHASE_WAIT_PRESS:
        i = scePadGetReqState(port, slot);

        if (i == scePadReqStateFaild)
            sockets[number].phase = PHASE_ENTER_PRESS;
        else if (i == scePadReqStateComplete)
            sockets[number].phase = PHASE_READY;
        break;

    default:
        break;
    }
}

int scePad2GetState(int number)
{
    int before;

    if (!is_socket(number))
        return scePad2StateNoLink;

    before = sockets[number].state;
    sockets[number].state = scePadGetState(sockets[number].port, sockets[number].slot);

    if (sockets[number].state == scePadStateDisconn)
        return scePad2StateNoLink;

    if (before == scePadStateDisconn)
    {
        /* a pad was plugged in */
        sockets[number].phase = PHASE_START;
        sockets[number].motors = -1;
        sockets[number].motor = 0;
        sockets[number].sent[0] = 0;
        sockets[number].sent[1] = 0;
    }

    if (sockets[number].phase != PHASE_READY)
    {
        int before_phase = sockets[number].phase;

        set_up(number);

        if (sockets[number].phase == PHASE_READY)
            socom_port_trace("PAD: socket %d set up: mode %d, %d motors, pressure %s", number, sockets[number].id, sockets[number].motors,
                before_phase == PHASE_WAIT_PRESS ? "on" : "off");

        return scePad2StateExecCmd;
    }

    if (sockets[number].state == scePadStateError)
        return scePad2StateError;

    return is_ready(sockets[number].state) ? scePad2StateStable : scePad2StateExecCmd;
}

/* the set-up from start to end, one step a field; gives up without a pad or after two seconds */
static void wait_for_set_up(int number)
{
    int field;

    for (field = 0; field < 120 && sockets[number].phase != PHASE_READY; field++)
    {
        unsigned int start = cpu_ticks();

        while (cpu_ticks() - start < 294912000u / 60)
            ;

        scePad2GetState(number);

        if (field >= 15 && sockets[number].state == scePadStateDisconn)
            break;
    }
}

int scePad2Read(int number, scePad2ButtonState *data)
{
    if (!is_socket(number))
        return -1;

    if (scePadRead(sockets[number].port, sockets[number].slot, sockets[number].rdata) <= 0)
        return 0;

    sockets[number].has_data = 1;
    memcpy(data->data, sockets[number].rdata + 2, DATA_BYTES);
    return DATA_BYTES;
}

int scePad2GetButtonProfile(int number, unsigned char *profile)
{
    if (!is_socket(number))
        return -1;

    sockets[number].has_data = 0;
    /* one bit for each button id: a digital pad (mode 4) has the first sixteen */
    profile[0] = 0xff;
    profile[1] = 0xff;
    profile[2] = sockets[number].id == 4 ? 0 : 0xff;
    profile[3] = profile[2];
    return 4;
}

int scePad2GetButtonInfo(int number, const scePad2ButtonState *data, int button)
{
    if (button < 0 || button > SCE_PAD2_P_R2)
        return -1;

    if (!is_socket(number) || !sockets[number].has_data)
        return button < SCE_PAD2_STICK_RX ? 0 : -1;

    if (button < SCE_PAD2_STICK_RX)
        return (data->data[button >> 3] >> (button & 7) & 1) == 0;

    /* ELF quirk kept: the sticks of a digital pad are -1 too, which CPad::Tick takes for 255 */
    if (sockets[number].id == 4)
        return -1;

    return data->data[2 + button - SCE_PAD2_STICK_RX];
}

int sceVibGetProfile(int number, unsigned char *profile)
{
    if (!is_socket(number))
        return -1;

    profile[0] = sockets[number].motors >= 2 ? 3 : sockets[number].motors == 1 ? 1 : 0;
    return 1;
}

int sceVibSetActParam(int number, int profile_size, unsigned char *profile, int data_size, unsigned char *data)
{
    unsigned char act[6] = { 0, 0, 0, 0, 0, 0 };

    (void)profile;

    if (!is_socket(number) || profile_size < 1 || data_size < 2)
        return -1;

    act[0] = data[0] & 1;
    act[1] = (unsigned char)(data[0] >> 1 | data[1] << 7);

    if (act[0] == sockets[number].sent[0] && act[1] == sockets[number].sent[1])
        return 1;

    if (scePadSetActDirect(sockets[number].port, sockets[number].slot, act) != 1)
        return -1;

    sockets[number].sent[0] = act[0];
    sockets[number].sent[1] = act[1];
    return 1;
}
