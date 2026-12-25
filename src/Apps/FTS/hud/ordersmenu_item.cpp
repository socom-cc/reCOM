/* SOCOM 2's ordersmenu_item.cpp (the file's name stands in the program): one item of the orders menu, its
 * children and its pictures and texts */
#include <string.h>
#include <strings.h>

#include "Apps/FTS/hud/ordersmenu.h"
#include "gamez/zFTS/zfts.h" /* ftsGetPlayer */
#include "gamez/zSystem/zsys.h"
#include "gamez/zUtil/util_stable.h"

/* s2_proto 0x606bb0: new; every unit with the HUD's headers has one */
static CSTable MultiplayerMsgStrings;

/* s2_proto 0x4effc0: new; asks the item's order whether it may be shown, and the children's; an item
 * whose children are all hidden is hidden too */
bool OrdersMenuItem::UpdateHidden(bool recurse)
{
	if (m_command != NULL && m_command->m_test != NULL)
	{
		SetCurrentItem(this);
		m_hidden = m_command->m_test(ftsGetPlayer(), m_command->m_test_arg);
		ClearCurrentItem();
	}
	else
	{
		m_hidden = false;
	}

	if (!m_hidden && recurse)
	{
		u32 count = size();

		if (count != 0)
		{
			for (u32 i = 0; i < count; i++)
				(*this)[i]->UpdateHidden(recurse);
		}
	}

	if (!m_hidden)
	{
		u32 count = size();
		bool shown = false;

		if (count != 0)
		{
			for (u32 i = 0; i < count && !shown; i++)
			{
				if (!(*this)[i]->m_hidden)
					shown = true;
			}

			if (!shown)
				m_hidden = true;
		}
	}

	return m_hidden;
}

/* s2_proto 0x4f0130: new; the item and everything below it off the picture (the compiler put four
 * levels of the recursion in line) */
void OrdersMenuItem::HideChildren()
{
	m_2d.Off();
	u32 count = size();

	for (u32 i = 0; i < count; i++)
		(*this)[i]->HideChildren();
}

/* s2_proto 0x4f0370: new; Get2D, in the header */

/* s2_proto 0x4f03d0: new; the children, with `recurse` all below, whose shown text is `label`; appended
 * to `found`, their number returned */
int OrdersMenuItem::FindChildren(const char* label, std::vector<OrdersMenuItem*>* found, bool recurse)
{
	int num = 0;

	if (label != NULL)
	{
		u32 count = size();

		for (u32 i = 0; i < count; i++)
		{
			const char* text = (*this)[i]->GetLabel();

			if (text != NULL && strcasecmp(text, label) == 0)
			{
				found->push_back((*this)[i]);
				num++;
			}
		}

		if (recurse)
		{
			for (u32 i = 0; i < count; i++)
				num += (*this)[i]->FindChildren(label, found, recurse);
		}
	}

	return num;
}

/* s2_proto 0x4f0510: new */
OrdersMenuItem* OrdersMenuItem::AddChild(OrdersMenuItem* child)
{
	push_back(child);
	child->m_parent = this;
	return child;
}

/* s2_proto 0x4f0560: new */
void OrdersMenuItem::DeleteChildren()
{
	while (size() != 0)
	{
		delete back();
		pop_back();
	}
}

/* s2_proto 0x4f05c0: new. The target's faults are kept: the children behind the one taken out are all copied
 * into its one place, so that the last of them stands there twice; and the parent it clears is the one of
 * `found`, NULL at that moment. The only caller, the destructor, asks an item for itself among its own
 * children, so nothing is ever found */
void OrdersMenuItem::RemoveChild(OrdersMenuItem* child)
{
	OrdersMenuItem* found = NULL;
	u32 count = size();

	for (u32 i = 0; i < count && found == NULL; i++)
	{
		if ((*this)[i] == child)
		{
			if (i != count - 1)
			{
				for (u32 j = i + 1; j < count; j++)
					(*this)[i] = (*this)[j];

#ifndef SOCOM_PORT /* port: a store to address 12 */
				found->m_parent = NULL;
#endif
				found = child;
			}

			pop_back();
		}
	}
}

/* s2_proto 0x4f0670: new */
void OrdersMenuItem::SetDescription(const char* text)
{
	m_description.SetString(text, true);
}

/* s2_proto 0x4f0690: new */
void OrdersMenuItem::SetName(const char* name)
{
	if (m_name != NULL)
	{
		_zfree(m_name, "ordersmenu_item.cpp", 145);
		m_name = NULL;
	}

	if (name != NULL)
		m_name = _zstrdup(name, "ordersmenu_item.cpp", 147);
}

/* s2_proto 0x4f0710: new; with `maxChars` the text is cut to that many bytes less one, the last a "-" */
void OrdersMenuItem::SetLabel(const char* text, int maxChars)
{
	if (maxChars == 0)
	{
		m_label.SetString(text, true);
	}
	else if (text != NULL && strlen(text) != 0)
	{
		char buffer[128];
		strncpy(buffer, text, maxChars);

		if (strlen(buffer) > (u32)(maxChars - 1))
		{
			buffer[maxChars - 2] = '-';
			buffer[maxChars - 1] = '\0';
		}

		m_label.SetString(buffer, true);
	}
}

/* s2_proto 0x4f07d0: new */
void OrdersMenuItem::SetCommand(CommandRecord* command)
{
	m_command = command;
}

/* s2_proto 0x4f07e0: new; until the time is over the item's order does nothing (ActExecSendMessage,
 * ActExecCharacterTaunt). A longer time that runs already stays */
void OrdersMenuItem::StartTimer(f32 seconds)
{
	if (m_timer < seconds)
	{
		m_timer = seconds;
		m_timer_done = false;
	}
}

/* s2_proto 0x4f0800: new; the item's timer and those of everything below it (two levels of the recursion in
 * line) */
void OrdersMenuItem::TickTimers(f32 dT)
{
	if (IsTimerRunning())
	{
		m_timer -= dT;

		if (m_timer < 0.0f)
		{
			m_timer = 0.0f;
			m_timer_done = true;
		}
	}

	if (!empty())
	{
		u32 count = size();

		for (u32 i = 0; i < count; i++)
			(*this)[i]->TickTimers(dT);
	}
}

/* s2_proto 0x4f0a10: new; IsTimerRunning, in the header */

/* s2_proto 0x4f0a30: new */
OrdersMenuItem::~OrdersMenuItem()
{
	/* the parent keeps the item in its list: see RemoveChild */
	if (m_parent != NULL)
		RemoveChild(this);

	DeleteChildren();

	if (m_name != NULL)
		_zfree(m_name, "ordersmenu_item.cpp", 61);

	m_name = NULL;
	m_command = NULL;
	m_unknown_72c = -1;
}

/* s2_proto 0x4f0c00: new */
OrdersMenuItem::OrdersMenuItem()
{
	m_parent = NULL;
	m_command = NULL;
	m_name = NULL;
	m_unknown_72c = -1;
	m_hidden = true;

	m_2d.push_back(&m_left);
	m_2d.push_back(&m_right);
	m_2d.push_back(&m_label);
	m_2d.push_back(&m_description);
	m_2d.push_back(&m_arrow);

	m_left.SetHasTexture(false);
	m_left.SetIsTrans(true);
	m_left.SetTrans(100.0f);
	m_left.SetColor(0.0f, 0.0f, 0.0f);

	m_right.SetHasTexture(false);
	m_right.SetIsTrans(true);
	m_right.SetTrans(100.0f, 0);
	m_right.SetTrans(100.0f, 1);
	m_right.SetTrans(0.0f, 2);
	m_right.SetTrans(0.0f, 3);
	m_right.SetColor(0.0f, 0.0f, 0.0f);

	m_label.m_scale = 0.9f /* 0x3f666666 */;
	m_description.m_scale = 0.9f /* 0x3f666666 */;
	m_timer = 0.0f;
	m_timer_done = true;
	m_voice_only = false;
	m_node_action = NULL;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x4f0360: new; library instance; std::vector<OrdersMenuItem*>::size */
/* s2_proto 0x4f0380: new; library instance; std::vector<OrdersMenuItem*>::operator[] */
/* s2_proto 0x4f0390: new; library instance; std::vector<OrdersMenuItem*>::size */
/* s2_proto 0x4f03a0: new; library instance; std::vector<OrdersMenuItem*>::operator[] */
/* s2_proto 0x4f03b0: new; library instance; std::vector<OrdersMenuItem*>::size */
/* s2_proto 0x4f03c0: new; library instance; std::vector<OrdersMenuItem*>::operator[] */
/* s2_proto 0x4f0a00: new; library instance; std::vector<OrdersMenuItem*>::empty */
/* s2_proto 0x4f0a20: new; library instance; std::vector<OrdersMenuItem*>::empty */
/* s2_proto 0x552990: new; __sinit_ordersmenu_item.cpp, compiler-generated: MultiplayerMsgStrings with 0x400 bytes */
/* s2_proto 0x548620: new; the string "ordersmenu_item.cpp" */
/* s2_proto 0x606ba0: new; the register record of the destructor of MultiplayerMsgStrings */
