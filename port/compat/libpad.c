/* Port compatibility: the Sony EE libpad calls the game made before SOCOM 2 (scePadXxx, declared
 * in compat/include/libpad.h) as thin wrappers over ps2sdk's libpad (padXxx). SOCOM 2 has libpad2
 * instead, whose calls libpad2.c maps onto these. Both talk to the pad driver, SIO2MAN.IRX
 * (CIOPManager::RebootIOP) and PADMAN.IRX (sceDbcInit in libpad2.c); ps2sdk's
 * libpad binds the same RPC servers (0x80000100/0x80000101) the game's libpad does
 * (scePadInit 0x16fdf0), else the old driver's pair (0x8000010f/0x8000011f). The read data layout (rdata[0] status, [1] mode, [2..3] buttons
 * active low, [4..7] sticks) is the driver's and passes through unchanged.
 *
 * Test hook (off by default, never in the default build): configure a scratch build with
 * -DSOCOM_PORT_FAKE_PAD=<script> (port/CMakeLists.txt) and port 0 is a synthesized,
 * always-stable analog pad driven by the script (port/test-hooks/README.md "Pad scripts"):
 * comma-separated terms <when>:<what>.
 *  <when>  <read>                   the pad read count from boot (the old form: what it
 *                                   means moves with the boot length and the frame rate);
 *          <anchor>[.<k>]+<fields>  <fields> 60 Hz fields (vertical blanks) after the k-th
 *                                   time (default the 1st) the game reached <anchor>.
 *  Anchors: boot (scePadInit), menu (dlgMenu opened), brief (the m8 briefing
 *  dlgAlaska_mission3), any dialog by its file name without .rdr (dlgAlaskaCinematic,
 *  dlgOptions_Menu, ...), load (the load state on top), core (a mission reached), movie (a
 *  cinematic on top), start (the mission's play begins after its intro movie: the first camera
 *  frame), play (the briefing cameras have played and ended), debrief (the exit state on top).
 *  They are set by port/test/fake_pad_anchors.cpp (polled at every read) or by a hook
 *  (socom_fake_anchor). The fields come from a vertical-blank interrupt counter, so a time is
 *  real time whatever the frame rate.
 *  <what>  <BUTTON>[+<n>]          a button held, or
 *          <AXIS>=<value>[+<n>]     a stick (LX LY RX RY, raw 0..255, 128 centred; LY=0 is the
 *                                   left stick fully up) or a held button's pressure (CROSSP,
 *                                   R1P, ...) set,
 *          for <n> reads (read form, default 3) or <n> fields (field form, default 6 = the old
 *          three reads at 60 fps) from the first read at or after <when>, and on that read at
 *          least.
 * Buttons: START SELECT UP DOWN LEFT RIGHT CROSS CIRCLE SQUARE TRIANGLE L1 L2 R1 R2 L3 R3.
 * Held buttons read full pressure (255) unless a pressure term gives another value. */
#include <libpad.h> /* compat: the Sony declarations */
#include <string.h>

void socom_port_trace(const char *fmt, ...);

/* ps2sdk libpad (its libpad.h is shadowed by the compat one) */
struct padButtonStatus;
extern int padInit(int mode);
extern int padEnd(void);
extern int padPortOpen(int port, int slot, void *padArea);
extern int padPortClose(int port, int slot);
extern unsigned char padRead(int port, int slot, struct padButtonStatus *data);
extern int padGetState(int port, int slot);
extern unsigned char padGetReqState(int port, int slot);
extern int padInfoMode(int port, int slot, int infoMode, int index);
extern int padSetMainMode(int port, int slot, int mode, int lock);
extern int padInfoPressMode(int port, int slot);
extern int padEnterPressMode(int port, int slot);
extern unsigned char padInfoAct(int port, int slot, int actuator, int cmd);
extern int padSetActAlign(int port, int slot, const char actAlign[6]);
extern int padSetActDirect(int port, int slot, const char actAlign[6]);

#ifdef SOCOM_PORT_FAKE_PAD
#include <kernel.h> /* AddIntcHandler, EnableIntc, INTC_VBLANK_S */

#define SOCOM_FAKE_STR(...) #__VA_ARGS__
#define SOCOM_FAKE_XSTR(...) SOCOM_FAKE_STR(__VA_ARGS__)

static const char socom_fake_script[] = SOCOM_FAKE_XSTR(SOCOM_PORT_FAKE_PAD);
static unsigned int socom_fake_reads;

/* the time base: vertical blanks (60 Hz fields) since scePadInit */
static volatile unsigned int socom_fake_vblanks;

static int socom_fake_vblank(int cause)
{
    (void)cause;
    socom_fake_vblanks++;
    return 0;
}

/* for the test hooks (port/tools/dev/hook_clock.h) */
unsigned int socom_fake_fields(void)
{
    return socom_fake_vblanks;
}

unsigned int socom_fake_read_count(void)
{
    return socom_fake_reads;
}

static const struct
{
    const char *name;
    unsigned short bit; /* the button's bit in the active-low rdata[2] << 8 | rdata[3] */
} socom_fake_buttons[] =
{
    { "SELECT", 0x0100 }, { "L3", 0x0200 }, { "R3", 0x0400 }, { "START", 0x0800 }, { "UP", 0x1000 }, { "RIGHT", 0x2000 },
    { "DOWN", 0x4000 }, { "LEFT", 0x8000 }, { "L2", 0x0001 }, { "R2", 0x0002 },
    { "L1", 0x0004 }, { "R1", 0x0008 }, { "TRIANGLE", 0x0010 }, { "CIRCLE", 0x0020 },
    { "CROSS", 0x0040 }, { "SQUARE", 0x0080 },
};

/* the stick axes by read data byte (rdata[4..7] = RX RY LX LY) */
static const struct
{
    const char *name;
    unsigned int byte;
} socom_fake_axes[] =
{
    { "RX", 4 }, { "RY", 5 }, { "LX", 6 }, { "LY", 7 },
    /* the pressure bytes (only while the button is held, see scePadRead) */
    { "RIGHTP", 8 }, { "LEFTP", 9 }, { "UPP", 10 }, { "DOWNP", 11 }, { "TRIANGLEP", 12 }, { "CIRCLEP", 13 },
    { "CROSSP", 14 }, { "SQUAREP", 15 }, { "L1P", 16 }, { "R1P", 17 }, { "L2P", 18 }, { "R2P", 19 },
};

/* ---- anchors: the field of the k-th time the game reached a named point ---- */
#define SOCOM_FAKE_ANCHORS 48
#define SOCOM_FAKE_OCCURRENCES 16

static struct
{
    char name[32];
    unsigned int count;
    unsigned int field[SOCOM_FAKE_OCCURRENCES];
} socom_fake_anchor_table[SOCOM_FAKE_ANCHORS];
static unsigned int socom_fake_nanchors;

static int socom_fake_anchor_index(const char *name, int create)
{
    unsigned int i;

    for (i = 0; i < socom_fake_nanchors; i++)
        if (strcmp(socom_fake_anchor_table[i].name, name) == 0)
            return (int)i;

    if (!create || socom_fake_nanchors >= SOCOM_FAKE_ANCHORS)
        return -1;

    strncpy(socom_fake_anchor_table[socom_fake_nanchors].name, name, sizeof(socom_fake_anchor_table[0].name) - 1);
    return (int)socom_fake_nanchors++;
}

/* the game (port/test/fake_pad_anchors.cpp) or a hook reached <name> at <field> (seen now) */
void socom_fake_anchor_at(const char *name, unsigned int field)
{
    int i = socom_fake_anchor_index(name, 1);

    if (i < 0)
        return;

    if (socom_fake_anchor_table[i].count < SOCOM_FAKE_OCCURRENCES)
        socom_fake_anchor_table[i].field[socom_fake_anchor_table[i].count] = field;

    socom_fake_anchor_table[i].count++;
    socom_port_trace("PAD: anchor %s.%u at field %u (seen at field %u, read %u)", name, socom_fake_anchor_table[i].count, field,
        socom_fake_vblanks, socom_fake_reads);
}

/* ... reached <name> now */
void socom_fake_anchor(const char *name)
{
    socom_fake_anchor_at(name, socom_fake_vblanks);
}

/* the field of the k-th (1-based) time <name> was reached; -1 while it has not been */
int socom_fake_anchor_field(const char *name, unsigned int k)
{
    int i = socom_fake_anchor_index(name, 0);

    if (i < 0 || k == 0 || k > socom_fake_anchor_table[i].count || k > SOCOM_FAKE_OCCURRENCES)
        return -1;

    return (int)socom_fake_anchor_table[i].field[k - 1];
}

/* the game's progress, polled at every read: port/test/fake_pad_anchors.cpp (weak, so a build
 * without it still links) */
void socom_fake_poll(void) __attribute__((weak));

/* ---- the script, parsed once at scePadInit ---- */
#define SOCOM_FAKE_TERMS 640
#define SOCOM_FAKE_NOT_YET 0xffffffffu

static struct
{
    signed char anchor;       /* index into socom_fake_anchor_names; -1: read form */
    unsigned char occurrence; /* 1-based */
    unsigned char byte;       /* axis / pressure byte; 0: a button */
    unsigned char value;      /* axis / pressure value */
    unsigned short bit;       /* button bit */
    unsigned int at;          /* read, or fields after the anchor */
    unsigned int length;      /* reads (read form) or fields (field form) */
    unsigned int start;       /* the first read it is active at (field form: set when due) */
    unsigned int end_field;   /* field form: the field it ends at */
} socom_fake_terms[SOCOM_FAKE_TERMS];
static unsigned int socom_fake_nterms;
static char socom_fake_anchor_names[SOCOM_FAKE_ANCHORS][32];
static unsigned int socom_fake_nnames;

static unsigned int socom_fake_number(const char **pp)
{
    unsigned int v = 0;

    while (**pp >= '0' && **pp <= '9')
        v = v * 10 + (unsigned int)(*(*pp)++ - '0');

    return v;
}

static void socom_fake_parse(void)
{
    const char *p = socom_fake_script;

    while (*p != '\0')
    {
        char word[32];
        unsigned int n = 0;
        int anchor = -1;
        int ok = 1;
        unsigned int occurrence = 1;
        unsigned int at;
        unsigned int i;

        while (*p == ' ' || *p == ',')
            p++;

        if (*p == '\0')
            break;

        if (!(*p >= '0' && *p <= '9'))
        {
            /* <anchor>[.<k>]+<fields> */
            while (*p != '\0' && *p != '.' && *p != '+' && *p != ':' && *p != ',' && n < sizeof(word) - 1)
                word[n++] = *p++;

            word[n] = '\0';

            for (i = 0; i < socom_fake_nnames; i++)
                if (strcmp(socom_fake_anchor_names[i], word) == 0)
                    break;

            if (i == socom_fake_nnames)
            {
                if (socom_fake_nnames < SOCOM_FAKE_ANCHORS)
                    strcpy(socom_fake_anchor_names[socom_fake_nnames++], word);
                else
                    ok = 0;
            }

            anchor = (int)i;

            if (*p == '.')
            {
                p++;
                occurrence = socom_fake_number(&p);
            }

            if (*p == '+')
                p++;
        }

        at = socom_fake_number(&p);

        if (*p == ':')
            p++;

        n = 0;

        while (*p != '\0' && *p != ',' && *p != ' ' && *p != '=' && *p != '+' && n < sizeof(word) - 1)
            word[n++] = *p++;

        word[n] = '\0';

        if (ok && socom_fake_nterms < SOCOM_FAKE_TERMS)
        {
            unsigned int k = socom_fake_nterms;
            int known = 0;

            socom_fake_terms[k].anchor = (signed char)anchor;
            socom_fake_terms[k].occurrence = (unsigned char)(occurrence == 0 ? 1 : occurrence);
            socom_fake_terms[k].at = at;
            socom_fake_terms[k].start = anchor < 0 ? at : SOCOM_FAKE_NOT_YET;
            socom_fake_terms[k].end_field = 0;
            socom_fake_terms[k].byte = 0;
            socom_fake_terms[k].bit = 0;
            socom_fake_terms[k].value = 0x80;
            socom_fake_terms[k].length = 3;

            if (*p == '=')
            {
                unsigned int v;

                p++;
                v = socom_fake_number(&p);
                socom_fake_terms[k].value = (unsigned char)(v > 255 ? 255 : v);

                if (anchor >= 0)
                    socom_fake_terms[k].length = 6;

                if (*p == '+')
                {
                    p++;
                    socom_fake_terms[k].length = socom_fake_number(&p);
                }

                for (i = 0; i < sizeof(socom_fake_axes) / sizeof(socom_fake_axes[0]); i++)
                    if (strcmp(word, socom_fake_axes[i].name) == 0)
                    {
                        socom_fake_terms[k].byte = (unsigned char)socom_fake_axes[i].byte;
                        known = 1;
                    }
            }
            else
            {
                if (anchor >= 0)
                    socom_fake_terms[k].length = 6;

                if (*p == '+')
                {
                    p++;
                    socom_fake_terms[k].length = socom_fake_number(&p);
                }

                for (i = 0; i < sizeof(socom_fake_buttons) / sizeof(socom_fake_buttons[0]); i++)
                    if (strcmp(word, socom_fake_buttons[i].name) == 0)
                    {
                        socom_fake_terms[k].bit = socom_fake_buttons[i].bit;
                        known = 1;
                    }
            }

            if (known)
                socom_fake_nterms++;
            else
                socom_port_trace("PAD: test hook script: unknown term '%s' ignored", word);
        }

        while (*p != '\0' && *p != ',' && *p != ' ')
            p++;
    }

    socom_port_trace("PAD: test hook script: %u terms, %u anchors named", socom_fake_nterms, socom_fake_nnames);
}

/* field-form terms that fall due at this read start now */
static void socom_fake_due(unsigned int read)
{
    unsigned int fields = socom_fake_vblanks;
    unsigned int k;

    for (k = 0; k < socom_fake_nterms; k++)
    {
        int base;

        if (socom_fake_terms[k].anchor < 0 || socom_fake_terms[k].start != SOCOM_FAKE_NOT_YET)
            continue;

        base = socom_fake_anchor_field(socom_fake_anchor_names[(int)socom_fake_terms[k].anchor], socom_fake_terms[k].occurrence);

        if (base >= 0 && fields >= (unsigned int)base + socom_fake_terms[k].at)
        {
            socom_fake_terms[k].start = read;
            socom_fake_terms[k].end_field = (unsigned int)base + socom_fake_terms[k].at + socom_fake_terms[k].length;
        }
    }
}

/* the term is active at this read */
static int socom_fake_active(unsigned int k, unsigned int read)
{
    unsigned int start = socom_fake_terms[k].start;

    if (start == SOCOM_FAKE_NOT_YET || read < start)
        return 0;

    if (socom_fake_terms[k].anchor < 0)
        return read < start + socom_fake_terms[k].length; /* read form: <n> reads */

    return read == start || socom_fake_vblanks < socom_fake_terms[k].end_field; /* field form */
}

/* the raw value the script gives a stick / pressure byte at this read (0x80 when none; the
 * last active term wins) */
static unsigned char socom_fake_axis(unsigned int read, unsigned int byte)
{
    unsigned char value = 0x80;
    unsigned int k;

    for (k = 0; k < socom_fake_nterms; k++)
        if (socom_fake_terms[k].byte == byte && socom_fake_active(k, read))
            value = socom_fake_terms[k].value;

    return value;
}

/* the buttons the script holds down at this read */
static unsigned short socom_fake_pressed(unsigned int read)
{
    unsigned short pressed = 0;
    unsigned int k;

    for (k = 0; k < socom_fake_nterms; k++)
        if (socom_fake_terms[k].bit != 0 && socom_fake_active(k, read))
            pressed |= socom_fake_terms[k].bit;

    return pressed;
}

#define SOCOM_FAKE_PORT(port) ((port) == 0)
#else
#define SOCOM_FAKE_PORT(port) 0
#endif

#ifdef SOCOM_PORT_FAKE_PAD
static int socom_fake_no_driver;
#endif

int scePadInit(int mode)
{
#ifdef SOCOM_PORT_FAKE_PAD
    socom_port_trace("PAD: test hook SOCOM_PORT_FAKE_PAD=%s (port 0 is synthesized)", socom_fake_script);
    socom_fake_parse();
    AddIntcHandler(INTC_VBLANK_S, socom_fake_vblank, 0);
    EnableIntc(INTC_VBLANK_S);
    socom_fake_anchor("boot");

    if (mode < 0)
    {
        /* no pad driver (libpad2.c): padInit would wait for it for ever */
        socom_fake_no_driver = 1;
        return 1;
    }

    socom_fake_no_driver = 0;
#endif
    return padInit(mode);
}

int scePadEnd(void)
{
#ifdef SOCOM_PORT_FAKE_PAD
    if (socom_fake_no_driver)
        return 1;
#endif
    return padEnd();
}

int scePadPortOpen(int port, int slot, void *addr)
{
    int result;

#ifdef SOCOM_PORT_FAKE_PAD
    if (socom_fake_no_driver)
        return SOCOM_FAKE_PORT(port) ? 1 : 0;
#endif
    result = padPortOpen(port, slot, addr);

    socom_port_trace("PAD: scePadPortOpen(%d, %d) -> %d", port, slot, result);

    if (SOCOM_FAKE_PORT(port))
        return 1;

    return result;
}

int scePadPortClose(int port, int slot)
{
#ifdef SOCOM_PORT_FAKE_PAD
    if (socom_fake_no_driver)
        return 1;
#endif
    return padPortClose(port, slot);
}

int scePadRead(int port, int slot, unsigned char *rdata)
{
#ifdef SOCOM_PORT_FAKE_PAD
    if (SOCOM_FAKE_PORT(port))
    {
        static unsigned short last_pressed;
        unsigned short pressed;

        if (socom_fake_poll)
            socom_fake_poll();

        socom_fake_due(socom_fake_reads);
        pressed = socom_fake_pressed(socom_fake_reads);

        if (pressed != 0 && last_pressed != pressed)
            socom_port_trace("PAD: test hook read %u field %u presses %04x", socom_fake_reads, socom_fake_vblanks, pressed);

        last_pressed = pressed;

        socom_fake_reads++;
        memset(rdata, 0, 32);
        rdata[1] = 0x73; /* analog, 3 words */
        rdata[2] = (unsigned char)~(pressed >> 8);
        rdata[3] = (unsigned char)~pressed;
        /* the sticks: centred unless the script moves them */
        rdata[4] = socom_fake_axis(socom_fake_reads - 1, 4);
        rdata[5] = socom_fake_axis(socom_fake_reads - 1, 5);
        rdata[6] = socom_fake_axis(socom_fake_reads - 1, 6);
        rdata[7] = socom_fake_axis(socom_fake_reads - 1, 7);

        /* the pressure bytes (rdata[8..19]: right, left, up, down, triangle, circle, cross,
         * square, L1, R1, L2, R2) are full for held buttons: the game reads them directly
         * (CCtrlrConfigs::GetFireButtonPressure: the throw power, d-pad peeks) */
        {
            static const unsigned short pressure_bits[12] =
            {
                0x2000, 0x8000, 0x1000, 0x4000, 0x0010, 0x0020, 0x0040, 0x0080, 0x0004, 0x0008, 0x0001, 0x0002,
            };
            unsigned int i;

            for (i = 0; i < 12; i++)
            {
                /* a held button's pressure can be lowered by a term <when>:<BUTTON>P=<value>[+<n>]
                 * (e.g. 800:R1P=100+40; 128 reads as "no term") */
                unsigned char level = socom_fake_axis(socom_fake_reads - 1, 8 + i);
                rdata[8 + i] = (pressed & pressure_bits[i]) == 0 ? 0x00 : level != 0x80 ? level : 0xff;
            }
        }

        if (rdata[4] != 0x80 || rdata[5] != 0x80 || rdata[6] != 0x80 || rdata[7] != 0x80)
        {
            static unsigned int traced;

            if (traced++ % 60 == 0)
                socom_port_trace("PAD: test hook read %u field %u sticks RX %u RY %u LX %u LY %u", socom_fake_reads - 1, socom_fake_vblanks,
                    rdata[4], rdata[5], rdata[6], rdata[7]);
        }

        return 32;
    }
#endif
    return padRead(port, slot, (struct padButtonStatus *)rdata);
}

int scePadGetState(int port, int slot)
{
    static int traced[2] = { -1, -1 };
    int state;

#ifdef SOCOM_PORT_FAKE_PAD
    if (socom_fake_no_driver)
        return SOCOM_FAKE_PORT(port) ? scePadStateStable : scePadStateDisconn;
#endif
    state = padGetState(port, slot);

    if (port >= 0 && port < 2 && state != traced[port])
    {
        traced[port] = state;
        socom_port_trace("PAD: port %d state %d", port, state);
    }

    if (SOCOM_FAKE_PORT(port))
        return scePadStateStable;

    return state;
}

int scePadGetReqState(int port, int slot)
{
    if (SOCOM_FAKE_PORT(port))
        return scePadReqStateComplete;

    return padGetReqState(port, slot);
}

int scePadInfoMode(int port, int slot, int term, int offs)
{
    if (SOCOM_FAKE_PORT(port))
        return term == InfoModeCurID ? 7 : 0; /* an analog pad, no extended id or table */

    return padInfoMode(port, slot, term, offs);
}

int scePadSetMainMode(int port, int slot, int offs, int lock)
{
    if (SOCOM_FAKE_PORT(port))
        return 1;

    return padSetMainMode(port, slot, offs, lock);
}

int scePadInfoAct(int port, int slot, int actno, int term)
{
    if (SOCOM_FAKE_PORT(port))
        return 0; /* no actuators */

    /* ps2sdk's padInfoAct indexes the actuator's four bytes (function, sub-type, size, current)
     * from 0 although its header numbers them 1..4 like Sony's InfoActFunc..InfoActCurr: measured
     * on a DualShock 2's small motor, term 1 gave 2 (the sub-type) and term 2 gave 0 (the size).
     * CPad's set-up stops at a sub-type of 0, so the pad never entered pressure mode and the
     * pressure bytes stayed 0 (no lean: CSealCtrl wants the D-pad's pressure above 3%). */
    return padInfoAct(port, slot, actno, actno >= 0 && term >= 1 ? term - 1 : term);
}

int scePadSetActAlign(int port, int slot, const unsigned char *data)
{
    if (SOCOM_FAKE_PORT(port))
        return 1;

    return padSetActAlign(port, slot, (const char *)data);
}

int scePadSetActDirect(int port, int slot, const unsigned char *data)
{
    if (SOCOM_FAKE_PORT(port))
        return 1;

    return padSetActDirect(port, slot, (const char *)data);
}

int scePadInfoPressMode(int port, int slot)
{
    if (SOCOM_FAKE_PORT(port))
        return 0;

    return padInfoPressMode(port, slot);
}

int scePadEnterPressMode(int port, int slot)
{
    if (SOCOM_FAKE_PORT(port))
        return 1;

    return padEnterPressMode(port, slot);
}
