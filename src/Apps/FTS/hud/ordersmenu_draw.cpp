/* SOCOM 2's ordersmenu_draw.cpp (the file's name: the user's decision): the orders menu's columns and the help text at the
 * picture's top. The columns stand from left to right, one for each number of the menu's path; a column's width comes and
 * goes with its ColumnAnim, all of them together slide in from the left */
#include "Apps/FTS/hud/hud.h"
#include "Apps/FTS/hud/ordersmenu.h"
#include "gamez/zUtil/util_stable.h"
#include "gamez/zVideo/zvid.h"

/* s2_proto 0x606b20: new; every unit with the HUD's headers has one */
static CSTable MultiplayerMsgStrings;

/* the names of all the words below: guesses */
/* the chosen item's colour at the pulse's start, and what the pulse adds */
/* s2_proto 0x5132f0: new; its three words */
static const PNT3D g_PulseColor = {85.0f, 130.0f, 130.0f};

/* s2_proto 0x513300: new; its three words */
static const PNT3D g_ChosenColor = {80.0f, 120.0f, 120.0f};

/* s2_proto 0x558dbc: new; the help text's box */
static f32 g_fHelpX = 20.0f;
/* s2_proto 0x558dc0: new */
static f32 g_fHelpY = 20.0f;
/* s2_proto 0x558dc4: new */
static f32 g_fHelpWidth = 600.0f;
/* s2_proto 0x558dc8: new */
static f32 g_fHelpHeight = 27.0f;
/* s2_proto 0x558dcc: new; the text in the box */
static f32 g_fHelpTextX = 10.0f;
/* s2_proto 0x558dd0: new */
static f32 g_fHelpTextY = 21.0f;
/* s2_proto 0x558dd4: new; the part of a width that the left picture takes, for the box and for an item */
static f32 g_fLeftPart = 0.60000003f /* 0x3f19999a */;
/* s2_proto 0x558dd8: new; the first row */
static f32 g_fRowY = 55.0f;
/* s2_proto 0x558ddc: new */
static f32 g_fItemWidth = 164.0f;
/* s2_proto 0x558de0: new */
static f32 g_fItemHeight = 22.0f;
/* s2_proto 0x558de4: new; between two columns */
static f32 g_fColumnGap = 20.0f;
/* s2_proto 0x558de8: new; between two rows: they overlap */
static f32 g_fRowGap = -2.0f;
/* s2_proto 0x558dec: new; the arrow behind an item with children */
static f32 g_fArrowX = 4.0f;
/* s2_proto 0x558df0: new */
static f32 g_fArrowWidth = 8.0f;
/* s2_proto 0x558df4: new */
static f32 g_fArrowHeight = 14.0f;
/* s2_proto 0x558df8: new */
static f32 g_fArrowY = 4.0f;
/* s2_proto 0x558dfc: new; an item's text */
static f32 g_fLabelX = 10.0f;
/* s2_proto 0x558e00: new */
static f32 g_fLabelY = 17.0f;
/* s2_proto 0x558e04: new; where the first column stands while the menu is shut */
static f32 g_fShutX = -256.0f;
/* s2_proto 0x558e08: new; pixels a second, in */
static f32 g_fSlideInSpeed = 600.0f;
/* s2_proto 0x558e0c: new; out */
static f32 g_fSlideOutSpeed = 600.0f;
/* s2_proto 0x558e10: new; a second, in */
static f32 g_fFadeInSpeed = 300.0f;
/* s2_proto 0x558e14: new; out */
static f32 g_fFadeOutSpeed = 300.0f;
/* s2_proto 0x558e18: new; seconds that the given order blinks */
static f32 g_fBlinkTime = 1.0f;
/* s2_proto 0x558e1c: new; a second */
static f32 g_fBlinkSpeed = 12.0f;
/* s2_proto 0x558e20: new; 1 or -1; it goes on from where the last blinking left it */
static f32 g_fBlinkDirection = 1.0f;
/* s2_proto 0x558e24: new; the text of an item without a callback and without children */
static f32 g_fDeadText = 32.0f;

/* s2_proto 0x606b50: new; the columns, from the left */
ColumnAnim g_ColumnAnims[ORDERS_COLUMNS];

/* s2_proto 0x606b40: new; the help text's box, its three words */
static f32 g_fBoxRed = 160.0f;
static f32 g_fBoxGreen = 250.0f;
static f32 g_fBoxBlue = 250.0f;
/* s2_proto 0x606b4c: new; its darkest */
static f32 g_fBoxTrans = 100.0f;

/* s2_proto 0x559fec: new; where the first column stands while the menu is open */
static f32 g_fOpenX = g_fHelpX;
/* s2_proto 0x559ff0: new; the way between the two */
static f32 g_fSlideWay = g_fHelpX - g_fShutX;
/* s2_proto 0x559ff4: new; 0 to 1 */
static f32 g_fBlink;

/* s2_proto 0x4eef50: new; places and colours the column `depth` and those to its right. `x` is the first column's place, `spread` 0 to 1
 * how far the columns stand apart, `blink` the given order's blinking or -1, `current` the item at the path's end */
void OrdersMenu::LayoutColumn(f32 x, f32 spread, f32 blink, OrdersMenuItem* current, u32 depth, bool no_arrows)
{
	OrdersMenuItem* column = GetItemAtDepth(depth);

	if (column != NULL && column->size() != 0)
	{
		C2DFont* font = theHUD->m_myfont;
		u32 count = column->size();
		f32 left = x + spread * ((f32)depth * (g_fItemWidth + g_fColumnGap));
		f32 row = 0.0f;

		for (u32 i = 0; i < count; i++)
		{
			OrdersMenuItem* item = (*column)[i];

			if (item->m_hidden || item->m_voice_only)
			{
				item->m_2d.Off();
				continue;
			}

			item->m_2d.On();
			f32 top = row * (g_fItemHeight + g_fRowGap) * g_ColumnAnims[depth].m_progress + g_fRowY;
			f32 middle = left + g_fItemWidth * g_fLeftPart;
			item->m_left.SetPos(left, top, left, top + g_fItemHeight, middle, top + g_fItemHeight, middle, top);
			middle = left + g_fItemWidth * g_fLeftPart;
			item->m_right.SetPos(middle, top, middle, top + g_fItemHeight, left + g_fItemWidth, top + g_fItemHeight,
				left + g_fItemWidth, top);
			item->m_label.SetFont(font);
			item->m_label.SetPos((int)(left + g_fLabelX), (int)(top + g_fLabelY));

			if (blink == -1.0f)
			{
				if (item->size() == 0 && item->m_command != NULL && item->m_command->m_execute == NULL)
				{
					f32 grey = g_fDeadText;
					item->m_label.m_color.x = grey;
					item->m_label.m_color.y = grey;
					item->m_label.m_color.z = grey;
					item->m_label.m_color.w = 80.0f;
				}
				else
				{
					item->m_label.m_color = CHUD::m_hud_textcolor;
				}
			}
			else
			{
				/* s2_proto 0x606b90: new; its three words; built at the first blink (the byte 0x559ff8) */
				static CPnt3D blinkColor(128.0f, 128.0f, 64.0f);

				item->m_label.m_color.x = blinkColor.x;
				item->m_label.m_color.y = blinkColor.y;
				item->m_label.m_color.z = blinkColor.z + blinkColor.z * blink;
			}

			item->m_left.SetTrans(g_ColumnAnims[depth].m_progress * 100.0f);
			item->m_right.SetTrans(g_ColumnAnims[depth].m_progress * 100.0f, 0);
			item->m_right.SetTrans(g_ColumnAnims[depth].m_progress * 100.0f, 1);
			item->m_label.SetTrans(g_ColumnAnims[depth].m_progress * 80.0f);
			item->m_arrow.SetTrans(g_ColumnAnims[depth].m_progress * 100.0f);

			if (item->size() == 0 || no_arrows)
			{
				item->m_arrow.Off();
			}
			else
			{
				f32 arrow = g_fArrowX + left + g_fItemWidth;
				item->m_arrow.On();
				f32 bottom = top + g_fArrowY + g_fArrowHeight;
				item->m_arrow.SetPos(arrow, top + g_fArrowY, arrow, bottom, arrow + g_fArrowWidth, bottom,
					arrow + g_fArrowWidth, top + g_fArrowY);
			}

			if (item == current)
			{
				item->m_description.On();
				item->m_left.SetColor(g_ChosenColor.x + g_PulseColor.x * m_pulse, g_ChosenColor.y + g_PulseColor.y * m_pulse,
					g_ChosenColor.z + g_PulseColor.z * m_pulse);
				item->m_right.SetColor(g_ChosenColor.x + g_PulseColor.x * m_pulse, g_ChosenColor.y + g_PulseColor.y * m_pulse,
					g_ChosenColor.z + g_PulseColor.z * m_pulse);
				item->m_left.SetTrans(100.0f);
				item->m_right.SetTrans(100.0f, 0);
				item->m_right.SetTrans(100.0f, 1);
				item->m_label.SetTrans(80.0f);
			}
			else if (i == m_path[depth])
			{
				/* the way to the chosen item; it pulses only while an order blinks */
				f32 pulse = blink == -1.0f ? 0.0f : m_pulse;
				item->m_description.Off();
				item->m_left.SetColor(g_ChosenColor.x + g_PulseColor.x * pulse, g_ChosenColor.y + g_PulseColor.y * pulse,
					g_ChosenColor.z + g_PulseColor.z * pulse);
				item->m_right.SetColor(g_ChosenColor.x + g_PulseColor.x * pulse, g_ChosenColor.y + g_PulseColor.y * pulse,
					g_ChosenColor.z + g_PulseColor.z * pulse);
				item->m_left.SetTrans(100.0f);
				item->m_right.SetTrans(100.0f, 0);
				item->m_right.SetTrans(100.0f, 1);
				item->m_arrow.SetTrans(100.0f);
				item->m_label.SetTrans(80.0f);
			}
			else
			{
				item->m_left.SetColor(128.0f, 128.0f, 128.0f);
				item->m_right.SetColor(128.0f, 128.0f, 128.0f);
				item->m_description.Off();
			}

			row += 1.0f;
		}
	}

	if (depth < m_path.size())
		LayoutColumn(x, spread, blink, current, depth + 1, false);
}

/* s2_proto 0x4ef6f0: new; the shut menu's column to its place left of the picture, unless it stands there */
void OrdersMenu::ResetColumn(OrdersMenuItem* current)
{
	f32 x = g_fShutX - 99.900002f /* 0x42c7cccd */;
	OrdersMenuItem* column = GetItemAtDepth(0);

	if (column != NULL && column->size() != 0)
	{
		u32 count = column->size();

		for (u32 i = 0; i < count; i++)
		{
			OrdersMenuItem* item = (*column)[i];

			if (!item->m_hidden && !item->m_voice_only)
			{
				x = item->m_left.m_tris[0].m_vertex[0][0];
				break;
			}
		}
	}

	if (x != g_fShutX)
		LayoutColumn(g_fShutX, 0.0f, -1.0f, current, 0, false);
}

/* s2_proto 0x4ef7d0: new; one step of the menu's way in or out; 1 at its end. Without a visible item, out ends at
 * once, and in never ends */
bool OrdersMenu::SlideColumn(f32 dT, OrdersMenuItem* current, bool out)
{
	bool done = false;
	f32 x = g_fShutX - 99.900002f /* 0x42c7cccd */;
	OrdersMenuItem* column = GetItemAtDepth(0);

	if (column != NULL && column->size() != 0)
	{
		u32 count = column->size();

		for (u32 i = 0; i < count; i++)
		{
			OrdersMenuItem* item = (*column)[i];

			if (!item->m_hidden && !item->m_voice_only)
			{
				f32 direction = out ? -1.0f : 1.0f;
				f32 speed = out ? g_fSlideOutSpeed : g_fSlideInSpeed;
				x = item->m_left.m_tris[0].m_vertex[0][0] + direction * (dT * speed);
				break;
			}
		}
	}

	if (out && x < g_fShutX)
	{
		done = true;
		x = g_fShutX;
	}
	else if (!out && x > g_fOpenX)
	{
		done = true;
		x = g_fOpenX;
	}

	f32 spread = 0.0f;

	if (x - g_fShutX > 0.0f)
		spread = x / g_fSlideWay; /* as in the target: the place, not the way gone */

	LayoutColumn(x, spread, -1.0f, current, 0, true);
	return done;
}

/* s2_proto 0x4ef970: new; the chosen item's help text and the box behind it */
void OrdersMenu::LayoutHelpBox(OrdersMenuItem* current)
{
	m_help_left.SetColor(g_fBoxRed, g_fBoxGreen, g_fBoxBlue);
	m_help_right.SetColor(g_fBoxRed, g_fBoxGreen, g_fBoxBlue);
	m_help_screen.SetPos(0.0f, 0.0f, (f32)(int)zVid.renderWidth, (f32)(int)zVid.renderHeight);
	f32 middle = g_fHelpX + g_fHelpWidth * g_fLeftPart;
	m_help_left.SetPos(g_fHelpX, g_fHelpY, g_fHelpX, g_fHelpY + g_fHelpHeight, middle, g_fHelpY + g_fHelpHeight, middle, g_fHelpY);
	middle = g_fHelpX + g_fHelpWidth * g_fLeftPart;
	m_help_right.SetPos(middle, g_fHelpY, middle, g_fHelpY + g_fHelpHeight, g_fHelpX + g_fHelpWidth, g_fHelpY + g_fHelpHeight,
		g_fHelpX + g_fHelpWidth, g_fHelpY);
	current->m_description.SetFont(theHUD->m_myfont);
	current->m_description.m_scale = 1.0f;
	current->m_description.m_color = CHUD::m_hud_textcolor;
	current->m_description.SetPos((int)(g_fHelpX + g_fHelpTextX), (int)(g_fHelpY + g_fHelpTextY));
	current->m_description.SetTrans(m_help_fade * 80.0f);
}

/* s2_proto 0x4efb60: new; one step of the box's way in or out; 1 at its end */
bool OrdersMenu::FadeHelpBox(f32 dT, OrdersMenuItem* current, bool in)
{
	bool done = false;
	f32 trans = m_help_left.GetTrans();
	f32 direction = in ? 1.0f : -1.0f;
	f32 speed = in ? g_fFadeInSpeed : g_fFadeOutSpeed;
	trans += direction * (dT * speed);

	if (!in && trans < 0.0f)
	{
		trans = 0.0f;
		done = true;
	}
	else if (in && trans > g_fBoxTrans)
	{
		done = true;
		trans = g_fBoxTrans;
	}

	m_help_screen.SetTrans(trans, 0);
	m_help_screen.SetTrans(trans, 3);
	m_help_left.SetTrans(trans);
	m_help_right.SetTrans(trans, 0);
	m_help_right.SetTrans(trans, 1);
	LayoutHelpBox(current);
	return done;
}

/* s2_proto 0x4efcb0: new; once a frame, by the menu's state */
void OrdersMenu::RefreshDisplay(f32 dT)
{
	OrdersMenuItem* current = GetCurrentItem();

	switch (m_state.m_state)
	{
	case OrdersMenuState::STATE_OPENING:
	{
		bool faded = FadeHelpBox(dT, current, true);
		bool slid = SlideColumn(dT, current, false);

		if (faded && slid)
			m_state.Set(OrdersMenuState::STATE_OPEN);
		break;
	}
	case OrdersMenuState::STATE_OPEN:
	case OrdersMenuState::STATE_TALK:
	case OrdersMenuState::STATE_LISTEN:
		LayoutHelpBox(current);
		LayoutColumn(g_fOpenX, 1.0f, -1.0f, current, 0, false);
		break;
	case OrdersMenuState::STATE_CLOSING:
	case OrdersMenuState::STATE_CLOSING_FAST:
	{
		/* first the columns fold up (Disable), then the order blinks, then all goes */
		bool folded = true;

		for (u32 i = 0; i < ORDERS_COLUMNS && folded; i++)
		{
			if (g_ColumnAnims[i].m_progress != 0.0f)
				folded = false;
		}

		if (!folded)
		{
			LayoutColumn(g_fOpenX, 1.0f, -1.0f, current, 0, false);
		}
		else if (m_blink)
		{
			m_blink_time += dT;

			if (m_blink_time > g_fBlinkTime)
			{
				m_blink = false;
				m_blink_time = g_fBlinkTime;
			}

			g_fBlink += dT * g_fBlinkSpeed * g_fBlinkDirection;

			if (g_fBlink > 1.0f)
			{
				g_fBlink = 1.0f;
				g_fBlinkDirection *= -1.0f;
			}
			else if (g_fBlink < 0.0f)
			{
				g_fBlink = 0.0f;
				g_fBlinkDirection *= -1.0f;
			}

			LayoutColumn(g_fOpenX, 1.0f, g_fBlink, current, 0, false);
		}
		else
		{
			bool faded = FadeHelpBox(dT, current, false);
			bool slid = SlideColumn(dT, current, true);

			if (faded && slid)
			{
				if (m_state.m_state == OrdersMenuState::STATE_CLOSING)
				{
					m_state.Set(OrdersMenuState::STATE_CLOSING_FAST);
				}
				else
				{
					m_state.Set(OrdersMenuState::STATE_CLOSED);
					m_path.clear();
					HideChildren();
				}
			}
		}
		break;
	}
	case OrdersMenuState::STATE_CLOSED:
		ResetColumn(current);
		break;
	}
}

/* s2_proto 0x4effa0: new */
ColumnAnim::ColumnAnim()
{
	m_direction = 1.0f;
	m_progress = 0.0f;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x5528e0: new; __sinit_ordersmenu_draw.cpp, compiler-generated: MultiplayerMsgStrings with 0x400 bytes, the box colour, the way of the first column and the columns */
/* s2_proto 0x5132f4: new; second word of the colour at 0x5132f0 */
/* s2_proto 0x5132f8: new; third word of the colour at 0x5132f0 */
/* s2_proto 0x513304: new; second word of the colour at 0x513300 */
/* s2_proto 0x513308: new; third word of the colour at 0x513300 */
/* s2_proto 0x548600: new; jump table of RefreshDisplay, by the item's state */
/* s2_proto 0x559ff8: new; the first-pass byte of the colour at 0x606b90 */
/* s2_proto 0x606b10: new; the register record of the destructor of MultiplayerMsgStrings */
/* s2_proto 0x606b44: new; second word of the colour at 0x606b40 */
/* s2_proto 0x606b48: new; third word of the colour at 0x606b40; StepIn takes it for the column before the first */
/* s2_proto 0x606b94: new; second word of the colour at 0x606b90 */
/* s2_proto 0x606b98: new; third word of the colour at 0x606b90 */
