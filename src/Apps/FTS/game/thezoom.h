#ifndef APPS_FTS_GAME_THEZOOM_H
#define APPS_FTS_GAME_THEZOOM_H

/* SOCOM 2: the lens effects and what else of thezoom.cpp is called from outside; CameraZoom itself is in zcam.h.
 * guess: that there is such a header */

#include "gamez/zSystem/zsys.h"

class CZAnim;

/* the lens effects, in the order of their anims (0x5fce90 (s2)); guess: the names, after the anims' own */
enum LENS_EFFECT
{
	LENS_INIT,            /* "init_lens_fx" */
	LENS_NONE,            /* "to_no_lens_fx" */
	LENS_THERMAL,         /* "to_thermal_lens_fx" */
	LENS_NVG,             /* "to_nvg_lens_fx" */
	LENS_STARLIGHT_SCOPE, /* "to_starlight_scope_lens_fx" */
	LENS_SCOPE,           /* "to_scope_lens_fx" */
	LENS_BINOCS,          /* "to_binocs_lens_fx" */
	LENS_FIRST_PERSON,    /* "to_first_person_lens_fx" */
	LENS_THIRD_PERSON,    /* "to_third_person_lens_fx" */
	NUM_LENS_EFFECTS,
	LENS_SUSPENDED = NUM_LENS_EFFECTS
};

void SetLensEffectInstance(CZAnim* anim);
bool HasLensAnims(); /* off: whoever sets an effect sets the tint too (CZKit::Apply_LensEffects) */
void SuspendLensEffects(u8 who); /* one bit for each who can */
void ResumeLensEffects(u8 who);
void SetLensEffect(u8 effect);
void UnloadLensEffects();
void LoadLensEffects();
void SeeFarther(bool on, float dist);
void RestoreSeeFarther();
void ResetZoom();

#endif
