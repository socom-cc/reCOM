/* Functional port lane: offline stand-in for the Sony EE system-configuration library (libscf;
 * provider code in both executables, 0x3ca230 (release) the one function the game source calls).
 * Not Sony code; nothing here is evidence for the matching lane. The port reads no system
 * configuration (time zone, summer time):
 *   - sceScfGetLocalTimefromRTC (0x3ca230 (release)): the release moves the clock from Japan
 *     time to the console's zone; offline the clock is left as sceCdReadClock gave it, and 0 is
 *     returned (the caller, the release's _SaveSavedGame, ignores the result). The saved game's
 *     date then shows the clock's own time.
 *   - sceScfGetLanguage: English, as a console that was never set up. */
#include <libscf.h>

int sceScfGetLocalTimefromRTC(sceCdCLOCK *rtc)
{
    (void)rtc;
    return 0;
}

int sceScfGetLanguage(void)
{
    return SCE_ENGLISH_LANGUAGE;
}
