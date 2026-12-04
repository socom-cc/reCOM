/* Port compatibility header: the Sony EE system-configuration library (libscf; provider code at
 * 0x3c9c38..0x3ca278 in the release SCUS-971.34, the same functions in the prototype). Only the
 * call the game source makes: the release's _SaveSavedGame (zanim_menu.cpp, 0x1d7180 (release))
 * turns the CD clock into local time. ps2sdk has no such library. Offline stand-in:
 * port/compat/libscf_offline.c. */
#ifndef SOCOM_COMPAT_LIBSCF_H
#define SOCOM_COMPAT_LIBSCF_H

#include <libcdvd.h> /* sceCdCLOCK */

#ifdef __cplusplus
extern "C" {
#endif

/* 0x3ca230 (release): the RTC's time (Japan time, BCD) moved to the console's time zone and
 * summer time (AdjustTime with zone + summer * 60 - 540 minutes) */
int sceScfGetLocalTimefromRTC(sceCdCLOCK *rtc);

#ifdef __cplusplus
}
#endif

#endif /* SOCOM_COMPAT_LIBSCF_H */
