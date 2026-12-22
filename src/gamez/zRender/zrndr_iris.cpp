/* The camera's iris: new in SOCOM 2. A translation unit of its own (its static initialiser 0x54bd20 (s2)
 * stands between zrndr_pipe.cpp's and char_type.cpp's); the file's name is the user's decision, after the
 * zAnim command IRIS_EFFECT. The class is in zrender.h. */

#include <math.h> /* cosf, sinf */

#include "gamez/zMath/zmath.h" /* _decay */
#include "gamez/zRender/zrender.h"
#include "gamez/zVideo/zvid.h" /* zVid_GetAvgLuminance, luminanceWeighted */

#ifndef SOCOM_PORT /* port: MSL <iostream> per-unit init objects; libstdc++ has no std::__msl_ios_base_* */
std::__nInit std::__msl_ios_base_ninit;
std::__wInit std::__msl_ios_base_winit;
#endif

/* s2_proto 0x5599dc: new; the iris is on: CCamIris::SetEnabled's argument, m_enabled's double; guess: the name */
static bool irisEnabled;

/* s2_proto 0x281680: new */
void CCamIris::SetEnabled(bool on)
{
	/* the zAnim command IRIS_EFFECT (0x1e0f10 (s2)) */
	m_enabled = on;
	irisEnabled = on;
}

/* s2_proto 0x2812f0: new */
void CCamIris::Tick()
{
	/* CCoreState::Tick (0x4b1768 (s2)) calls it each frame that is not paused, after the world is
	   drawn. The mean brightness of the last pictures gives a goal, m_value eases toward it, and
	   the mean of its last three values is the strength of the sprite CPipe::RenderIris draws. */
	if (!m_enabled)
	{
		thePipe.m_iris.m_blend.m_passes = 0; /* the target stores to thePipe's member by address, not through this; there is no other iris */
		return;
	}

	if (irisEnabled)
	{
		luminanceWeighted = m_weighted;
		thePipe.FIFO_WakeupThread();
	}

	f32 average = zVid_GetAvgLuminance(m_samples);

	/* original quirks: goal keeps whatever the stack holds when the average equals the middle level
	   (or is above it with m_two_sided off), and above it the goal is negative while m_level_low is 0 */
	f32 goal
#ifdef SOCOM_PORT
		= 0.0f /* port: a defined value, that of a picture that needs no help; guess */
#endif
		;

	if (m_two_sided && !(average <= m_level_mid))
		goal = (average - m_level_mid) / (m_level_low - average);
	else if (average < m_level_mid)
		goal = (m_level_mid - average) / (m_level_mid - m_level_low);

	f32 passes = (f32)(u32)m_passes;

	if (m_value < goal)
		_decay(m_value, goal, m_open_rate, zVid.frameTime);
	else if (!(m_value <= goal))
		_decay(m_value, goal, m_close_rate, zVid.frameTime);

	/* s2_proto 0x5bcb70: new; the last three values, for all objects; guess: the name */
	/* s2_proto 0x5bcb74: new; the second */
	/* s2_proto 0x5bcb78: new; the third */
	static f32 history[3];
	/* s2_proto 0x55957c: new; where the next one goes; guess: the name */
	static u32 historyIndex;

	history[historyIndex] = m_value;
	historyIndex++;

	if (historyIndex >= 3)
		historyIndex = 0;

	f32 mean = (history[0] + history[1] + history[2]) / 3.0f;
	f32 strength;

	if (!(m_curve <= 0.0f))
	{
		/* s2_proto 0x51db70: new; set at the first use although it is among the constants; guess: the name */
		/* s2_proto 0x559580: new; its guard */
		static const f32 curveScale = cosf(0.78539819f /* 0x3f490fdb */) - 0.5f;

		/* half a cosine wave from 0 to 1; m_curve above 1 bends it with a second harmonic */
		f32 angle = 3.14159275f * (1.0f - mean);
		f32 bend = curveScale * ((m_curve - 1.0f) * sinf(2.0f * angle));
		strength = (f32)(s32)(0.5f + (0.5f * (1.0f + (cosf(angle) - bend))) * m_max_alpha);
	}
	else
		strength = (f32)(s32)(0.5f + mean * m_max_alpha);

	if (!(strength <= 255.0f))
		strength = 255.0f;

	CScreenBlend* blend = &thePipe.m_iris.m_blend;
	blend->m_alpha_reg = (u64)(u32)m_alpha_reg | ((u64)(u32)strength << 32); /* FIX */
	blend->m_passes = (u32)passes;
	blend->m_color = m_color;
}

/* s2_proto 0x281690: new; the empty destructor (zrender.h) */

/* s2_proto 0x2816e0: new */
CCamIris::CCamIris()
{
	m_passes = 2;
	m_level_mid = 0.35f;
	m_level_low = 0.0f;
	m_max_alpha = 100.0f;
	m_curve = 0.0f;
	m_samples = 16;
	m_close_rate = -5.0f;
	m_open_rate = -0.66666669f; /* 0xbf2aaaab: 1.5 seconds */
	m_color = 0x80808080;
	m_value = 0.0f;
	m_unused = 0;
	m_enabled = false;
	m_two_sided = false;
	m_weighted = false;
	m_alpha_reg = 0x8000000069ull; /* A = Cd, B = 0, C = FIX (128), D = Cd: the picture times 1 + FIX / 128 */
}

/* _decay<f> (0x281760 (s2), an exact pair) is emitted with this unit; the template is in zmath.h */
/* s2_proto 0x54bd20: new; the unit's static initialiser: the two stream objects only */

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x559574: new; the unit's char stream object (__msl_ios_base_ninit) */
/* s2_proto 0x559578: new; the unit's wide stream object (__msl_ios_base_winit) */
/* s2_proto 0x5599e0: new; luminanceWeighted; it stands in zVideo/zvid_draw.cpp, whose LuminanceThread is its other user */
/* s2_proto 0x5bcb50: new; the record of a static destructor's registration (the char stream object's) */
/* s2_proto 0x5bcb60: new; the record of a static destructor's registration (the wide stream object's) */
