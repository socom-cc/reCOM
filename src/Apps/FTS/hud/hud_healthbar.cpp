/* SOCOM 2: a new unit. The file's name is the user's decision of 2026-12-19, after the class (RTTI "CHealthBar");
 * the names of its functions are accepted ones, those of members, constants and colours are guesses */

#include "hud.h"
#include "gamez/zFTS/zfts.h"
#include "gamez/zNetwork/znet.h"
#include "gamez/zSeal/zseal.h"
#include "gamez/zTwoD/ztwod.h"
#include "gamez/zUtil/util_stable.h"

/* s2_proto 0x558f9c: new */
static float HEALTHBAR_TRANS = 78.5999985f; /* 0x429d3333 */
/* s2_proto 0x558fa0: new */
static float HEALTHBAR_LOST_TRANS = 78.5999985f; /* 0x429d3333 */
/* s2_proto 0x558fa4: new */
static float HEALTHBAR_LOSS_TRANS = 128.0f;
/* s2_proto 0x558fa8: new; how fast the flash fades: the whole way in a third of a second */
static float HEALTHBAR_FLASH_RATE = 3.0f;
/* s2_proto 0x558fac: new; seconds a loss stays whole */
static float HEALTHBAR_LOSS_DELAY = 0.600000024f; /* 0x3f19999a */
/* s2_proto 0x558fb0: new; the part of the bar's width by which it shrinks in a second */
static float HEALTHBAR_LOSS_RATE = 0.54054052f; /* 0x3f0a60dd */
/* s2_proto 0x558fb4: new; whether a flash that is asked for is shown */
static bool HEALTHBAR_FLASH = true;

/* s2_proto 0x608300: new; the unit's string table, its record 0x6082f0 */
/* s2_proto 0x6082f0: new */
static CSTable MultiplayerMsgStrings;

/* s2_proto 0x608320: new; filled by the unit's initialiser (0x552f90 (s2)), as the next four */
static const CPnt3D color_health(0.0f, 128.0f, 64.0f);
/* s2_proto 0x608330: new */
static const CPnt3D color_flash(128.0f, 128.0f, 128.0f);
/* s2_proto 0x608340: new */
static const CPnt3D color_lost(128.0f, 64.0f, 64.0f);
/* s2_proto 0x608350: new */
static const CPnt3D color_loss(128.0f, 128.0f, 64.0f);
/* s2_proto 0x608360: new; a spectator's whole bar */
static const CPnt3D color_spectator(100.0f, 100.0f, 100.0f);

/* s2_proto 0x4fda70: new */
CHealthBar::CHealthBar()
{
	m_health = -1.0f;
	m_posx = 0.0f;
	m_posy = 0.0f;
	m_width = 0.0f;
	m_height = 0.0f;

	m_bar.SetColor(color_health);
	m_bar.SetTrans(HEALTHBAR_TRANS);
	m_bar.SetHasTexture(false);
	m_bar.On();
	push_back(&m_bar);

	m_lost.SetColor(color_lost);
	m_lost.SetTrans(HEALTHBAR_LOST_TRANS);
	m_lost.SetHasTexture(false);
	m_lost.On();
	push_back(&m_lost);

	m_loss.SetColor(color_loss);
	m_loss.SetTrans(0.0f);
	m_loss.SetHasTexture(false);
	m_loss.On();
	push_back(&m_loss);

	m_flash_state = 0;
	m_unknown_1b1 = 0;
	m_loss_state = 0;
	m_centered = false;
	m_unknown_1b4 = 0;
	m_loss_delay = 0.0f;
	m_loss_shrunk = 0.0f;
	m_loss_posx = 0.0f;
	m_loss_width = 0.0f;
	m_seal = NULL;
}

/* s2_proto 0x4fd700: new; the bar's flash and the last loss */
void CHealthBar::Tick(float dT)
{
	switch (m_flash_state)
	{
	case 1:
		/* quirk of the target: nothing asks for a flash (no store of 1 into the member was found) */
		if (HEALTHBAR_FLASH)
		{
			m_bar.SetColor(color_flash);
			m_flash_state = 2;
		}
		else
			m_flash_state = 0;

		break;
	case 2:
	{
		CPnt3D color = m_bar.GetColor();
		CPnt3D step;
		color_flash.Sub(&color_health, &step);
		step.Scale(HEALTHBAR_FLASH_RATE * dT, &step);
		color.Sub(&step, &color);

		if (color.x < color_health.x)
		{
			color = color_health;
			m_flash_state = 0;
		}

		m_bar.SetColor(color);
		break;
	}
	default:
		break;
	}

	switch (m_loss_state)
	{
	case 1:
		/* Update has just placed it */
		m_loss_delay = HEALTHBAR_LOSS_DELAY;
		m_loss_shrunk = 0.0f;
		m_loss_posx = m_centered ? m_posx - 0.5f * m_width : m_posx;
		m_loss_width = (f32)m_loss.m_iWidth;
		m_loss_posx += m_width * m_health;
		m_loss.SetTrans(HEALTHBAR_LOSS_TRANS);
		m_loss_state = 2;
		break;
	case 2:
		if (m_loss_delay < 0.0f)
		{
			m_loss_shrunk += dT * (m_width * HEALTHBAR_LOSS_RATE);

			if (!(m_loss_shrunk <= m_loss_width))
			{
				m_loss_shrunk = m_loss_width;
				m_loss_state = 0;
			}

			m_loss.SetPos((s32)m_loss_posx, (s32)m_posy, (s32)(m_loss_posx + (m_loss_width - m_loss_shrunk)),
				(s32)(m_posy + m_height));
		}

		/* quirk of the target: a delay of exactly 0 neither counts on nor lets the loss shrink */
		if (!(m_loss_delay <= 0.0f))
			m_loss_delay -= dT;

		break;
	default:
		break;
	}
}

/* s2_proto 0x4fd370: new; the bar for this seal's health; NULL shows an empty one. Another seal, more health or a
 * spectator takes the loss away; less health, or a bar that moved, shows it */
void CHealthBar::Update(CZSealBody* seal)
{
	bool hideloss = false;
	bool showloss = false;
	bool spectator = false;
	f32 health = seal != NULL ? seal->m_health : 0.0f;

	if (theNetwork.m_bNetwork && CZPersonaState::IsSpectator(seal))
	{
		spectator = true;
		health = 0.0f;
		hideloss = true;
	}
	else if (m_seal != seal)
		hideloss = true;
	else if (seal != NULL)
	{
		if (m_health < health)
			hideloss = true;
		else if (!(m_health <= health))
			showloss = true;
	}

	/* quirk of the target: a centred bar's bitmap never stands at m_posx, so its loss is always "shown" */
	if (m_posx != (f32)m_bar.m_x || m_posy != (f32)m_bar.m_y)
	{
		showloss = true;

		if (m_loss_state != 0)
		{
			m_loss_posx = m_centered ? m_posx - 0.5f * m_width : m_posx;
			m_loss_posx += m_width * m_health;
		}
	}

	m_lost.SetColor(spectator ? color_spectator : color_lost);

	if (hideloss || showloss)
	{
		f32 left = m_centered ? m_posx - 0.5f * m_width : m_posx;
		f32 top = m_posy;
		s32 y = (s32)top;
		s32 x = (s32)(left + m_width * health);
		m_bar.SetPos((s32)left, y, x, (s32)(top + m_height));
		m_lost.SetPos(x, y, (s32)(left + m_width), (s32)(top + m_height));

		if (showloss)
		{
			if (m_loss_state == 0)
			{
				m_loss.SetPos(x, y, (s32)(left + m_width * m_health), (s32)(top + m_height));
				m_loss_state = 1;
			}
			else
			{
				/* the loss grows to the new end of the bar */
				f32 end = left + m_width * health;
				m_loss_width += m_loss_posx - end;
				m_loss_posx = end;
				m_loss.SetPos((s32)m_loss_posx, (s32)m_posy, (s32)(m_loss_posx + (m_loss_width - m_loss_shrunk)),
					(s32)(m_posy + m_height));
			}

			m_loss.On();
		}

		if (hideloss)
		{
			m_loss_state = 0;
			m_loss.Off();
		}
	}

	if (!showloss && m_loss_state == 0)
		m_loss.Off();

	m_seal = seal;
	m_health = health;
}

/* s2_proto 0x4fd360: new */
void CHealthBar::SetSize(float width, float height)
{
	m_width = width;
	m_height = height;
}

/* s2_proto 0x4fd350: new */
void CHealthBar::SetPos(float x, float y)
{
	m_posx = x;
	m_posy = y;
}

/* s2_proto 0x4fd2e0: new */
void CHealthBar::SetTrans(float trans)
{
	m_bar.SetTrans(trans);
	m_lost.SetTrans(trans);
	m_loss.SetTrans(trans);
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x4fd9a0: new; ~CHealthBar, empty */
/* s2_proto 0x552f90: new; the unit's initialiser */
/* s2_proto 0x5578b0: new; CHealthBar's table: C2D's with its own destructor, SetTrans and Tick */
/* s2_proto 0x608324: new; color_health, its y */
/* s2_proto 0x608328: new; color_health, its z */
/* s2_proto 0x608334: new; color_flash, its y */
/* s2_proto 0x608338: new; color_flash, its z */
/* s2_proto 0x608344: new; color_lost, its y */
/* s2_proto 0x608348: new; color_lost, its z */
/* s2_proto 0x608354: new; color_loss, its y */
/* s2_proto 0x608358: new; color_loss, its z */
/* s2_proto 0x608364: new; color_spectator, its y */
/* s2_proto 0x608368: new; color_spectator, its z */
