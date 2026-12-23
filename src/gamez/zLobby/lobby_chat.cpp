/* SOCOM 2's lobby_chat.cpp (the file's name: the user's decision): the lobby's chat. What SOCOM 1 had of it
 * (SendChat, cbFilterChat, Censor, cbCensor, cbChatMessage) stands in
 * gamez/zNetwork/zNetMedius.cpp; here is what is new */
#include <stdio.h>
#include <string.h>

#include "gamez/zReader/zrdr_local.h"

#include "lobby_local.h"

/* s2_proto 0x5e9100: new; guess: the names of the two queues */
LobbyChatQueue ChatCensorQueue;

/* s2_proto 0x5e9130: new */
LobbyChatQueue ChatPlayerQueue;

/* in line in the static initialiser 0x5501e0 (s2): room for four lines made by filling and emptying it */
LobbyChatQueue::LobbyChatQueue()
{
	ChatEntry entry;
	memset(&entry, 0, sizeof(entry)); /* port: the ELF leaves it unset */

	for (int i = 0; i < 4; i++)
		push(entry);

	while (!empty())
		pop();
}

/* s2_proto 0x443dd0: new; the lobby's chat filter request, made and not sent (name: the user's decision) */
void LobbyToggleChatFilter(int off)
{
	/* what SOCOM 1's LobbyReadyToConnectStateHandler did in place (MediusChatToggleFilter). The library's call is gone,
	 * so nothing reads the request. Its two callers are in that handler (0x43ed60 with 0, 0x43f110 with 1) */
	MediusChatToggleRequest request;
	LobbyRequest(request);
	request.ChatToggle = off == 0;
	CheckMediusRequestResult(0);
}

/* s2_proto 0x443460: new; the player a line is for was found, or not: the line goes on to the text filter */
void cbFindChatPlayerID(int, int, int, MediusFindPlayerResponse* response)
{
	if (!CheckMediusCallbackStatus("FindChatPlayerID", response->StatusCode))
	{
		ChatPlayerQueue.pop();
		LobbyEvent("MP_PLAYER_NOT_FOUND");
		return;
	}

	ChatEntry entry = ChatPlayerQueue.front();
	ChatPlayerQueue.pop();
	entry.TargetID = response->AccountID;
	ChatCensorQueue.push(entry);
	theLobby.Censor(entry.Message, cbFilterChat, NULL); /* in line in the ELF */
}

/* s2_proto 0x443890: new; a line that goes to the server as it is, for one player (type 1) */
void SendInviteChatMessage(CZOnlineLobby*, int target, int type, const char* text)
{
	MediusChatMessageRequest request;
	LobbyRequest(request);
	request.TargetID = target;

	if (text != NULL)
		memcpy(request.Message, text, sizeof(request.Message)); /* 64 bytes whatever the text's length */

	request.Message[63] = '\0';
	request.MessageType = type;
	CheckMediusRequestResult(MediusSendChatMessage(&request));
}

/* s2_proto 0x443e30: new; was in line in three functions; a "\n" between the lines now, none after the last */
void UpdateRoomChatDisplay()
{
	if (theLobby.m_uiv_MediusChatRecvVar == NULL)
		return;

	CRdrEditor rdr;
	rdr.push(NULL);
	BriefingRoom* room = BriefingRoomVec.FindRoom(LobbyVarString(theLobby.m_uiv_LobbyWorldNameVar));

	if (room != NULL)
	{
		u32 number = 1;

		for (std::vector<MediusChatFwdMessage>::iterator it = room->m_chat.begin(); it != room->m_chat.end(); ++it)
		{
			char line[256];
			sprintf(line, "%s: %s", it->OriginatorName, it->Message);
			rdr.addstringnode(line);

			if (number < room->m_chat.size())
				rdr.addstringnode("\n");

			number++;
		}
	}

	rdr.pop();
	theLobby.m_uiv_MediusChatRecvVar->Set(&rdr);
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x443f70: new; library instance; std::deque<ChatEntry,std::allocator<ChatEntry>>::pop_front */
/* s2_proto 0x444020: new; library instance; std::deque<ChatEntry,std::allocator<ChatEntry>>::push_back */
/* s2_proto 0x444a80: new; library instance; Metrowerks::cdeque<void_const*,std::allocator<void_const*>>::do_assign */
/* s2_proto 0x444cc0: new; library instance; Metrowerks::cdeque<void_const*,std::allocator<void_const*>>::init */
/* s2_proto 0x444db0: new; library instance; std::deque<ChatEntry,std::allocator<ChatEntry>>::clear */
/* s2_proto 0x444e90: new; library instance; std::deque<ChatEntry,std::allocator<ChatEntry>>::destroy */
/* s2_proto 0x445090: new; library instance; std::deque<ChatEntry,std::allocator<ChatEntry>>::make_iterator */
/* s2_proto 0x4451d0: new; library instance; std::queue<ChatEntry,std::deque<ChatEntry,std::allocator<ChatEntry>>>::~queue */
/* s2_proto 0x445240: new; library instance; std::queue<ChatEntry,std::deque<ChatEntry,std::allocator<ChatEntry>>>::empty */
/* s2_proto 0x445250: new; library instance; std::queue<ChatEntry,std::deque<ChatEntry,std::allocator<ChatEntry>>>::pop */
/* s2_proto 0x445260: new; library instance; std::queue<ChatEntry,std::deque<ChatEntry,std::allocator<ChatEntry>>>::push */
/* s2_proto 0x445270: new; library instance; std::deque<ChatEntry,std::allocator<ChatEntry>>::~deque */
/* s2_proto 0x4452d0: new; library instance; std::queue<ChatEntry,std::deque<ChatEntry,std::allocator<ChatEntry>>>::queue */
/* s2_proto 0x445300: new; library instance; std::deque<ChatEntry,std::allocator<ChatEntry>>::deque */
/* s2_proto 0x445370: new; library instance; std::__deque_base<ChatEntry,std::allocator<ChatEntry>>::__deque_base */
/* s2_proto 0x4453e0: new; library instance; Metrowerks::cdeque<ChatEntry*,std::allocator<ChatEntry*>>::init */
/* s2_proto 0x445410: new; library instance; Metrowerks::cdeque<ChatEntry*,std::allocator<ChatEntry*>>::cdeque */
/* s2_proto 0x4455b0: new; library instance; std::deque<ChatEntry,std::allocator<ChatEntry>>::deque */
/* s2_proto 0x4455e0: new; library instance; std::__deque_base<ChatEntry,std::allocator<ChatEntry>>::__deque_base */
/* s2_proto 0x445610: new; library instance; Metrowerks::cdeque<ChatEntry*,std::allocator<ChatEntry*>>::cdeque */
/* s2_proto 0x445630: new; library instance; std::__deque_imp<ChatEntry,std::allocator<ChatEntry>>::~__deque_imp */
/* s2_proto 0x4456c0: new; library instance; Metrowerks::cdeque<ChatEntry*,std::allocator<ChatEntry*>>::init */
/* s2_proto 0x445980: new; library instance; std::deque<ChatEntry,std::allocator<ChatEntry>>::init */
/* s2_proto 0x445dd0: new; library instance; the deque's block table resized (tail call) */
/* s2_proto 0x445de0: new; library instance; Metrowerks::compressed_pair<ChatEntry**,std::allocator<ChatEntry*>>::first */
/* s2_proto 0x445df0: new; library instance; std::deque<ChatEntry,std::allocator<ChatEntry>>::get_iterator */
/* s2_proto 0x445f40: new; library instance; std::__deque_base<ChatEntry,std::allocator<ChatEntry>>::~__deque_base */
/* s2_proto 0x5501e0: new; the unit's static initialiser: the two queues, four entries put in and taken out (LobbyChatQueue's constructor) */
/* s2_proto 0x534d50: new; the string "FindChatPlayerID" */
/* s2_proto 0x534d70: new; the string "MP_PLAYER_NOT_FOUND" */
/* s2_proto 0x534d88: new; the string "%s : %s" */
/* s2_proto 0x534d98: new; the string "\\n" */
/* s2_proto 0x534da0: new; the string "" */
/* s2_proto 0x534db0: new; the string "deque::push_back length error" */
/* s2_proto 0x534dd0: new; the string "vector::insert length error\n" */
/* s2_proto 0x534df0: new; the string "cdeque::construction length error" */
/* s2_proto 0x534e18: new; the constant 8 of the deque: the entries of a block */
/* s2_proto 0x534e20: new; the string "deque::construction length error" */
/* s2_proto 0x534e50: new; the string "Memory allocation failure" */
/* s2_proto 0x534e70: new; the string "Memory allocation failure" */
/* s2_proto 0x5e8cfc: new; theLobby.m_uiv_MediusChatRecvVar */
/* s2_proto 0x5e90f0: new; the register record of the destructor of ChatCensorQueue */
/* s2_proto 0x5e9108: new; ChatCensorQueue's block table */
/* s2_proto 0x5e910c: new; ChatCensorQueue: a word of its block table */
/* s2_proto 0x5e9110: new; ChatCensorQueue: its first entry */
/* s2_proto 0x5e9118: new; the register record of the destructor of ChatPlayerQueue */
/* s2_proto 0x5e9138: new; ChatPlayerQueue's block table */
/* s2_proto 0x5e913c: new; ChatPlayerQueue: a word of its block table */
/* s2_proto 0x5e9140: new; ChatPlayerQueue: its first entry */
