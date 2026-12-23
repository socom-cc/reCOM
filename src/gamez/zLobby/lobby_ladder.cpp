/* SOCOM 2's lobby_ladder.cpp (the file's name: the user's decision): the ladder. Written so far: a player's rank, for
 * the clan's roster */
#include "lobby_local.h"

/* 0x559d24 (s2): the ladder's answers set it (cbGetLadderPosition 0x43b040 (s2)), not written yet: 0 until then */
int Ladder_Rank;

/* s2_proto 0x559d28: new; so far only the clan's roster sets it */
int Ladder_Total;

/* s2_proto 0x43ac80: new; the rank for a place in the ladder (-1: this player's): 4 for the best twentieth, 3 for the best
 * three tenths, 2 for the best 85 in a hundred, 1 for the others; 0 while no total is known */
int CZOnlineLobby::GetLadderRank(int position)
{
	if (position == -1)
		position = Ladder_Rank;

	if (Ladder_Total <= 0)
		return 0;

	int thousandth = position * 1000 / Ladder_Total;

	if (thousandth < 51)
		return 4;
	if (thousandth < 301)
		return 3;
	if (thousandth < 851)
		return 2;
	return 1;
}
