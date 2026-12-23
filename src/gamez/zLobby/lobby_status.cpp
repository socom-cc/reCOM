/* SOCOM 2's lobby_status.cpp (the file's name: the user's decision): what the Medius library answers. Only the small
 * functions that the other units call are here yet */
#include <stdio.h>
#include <string.h>

#include "lobby_local.h"

/* s2_proto 0x442890: new; a game's statistics as a line of 32 numbers, which goes nowhere (the log is compiled out) */
void LogGameStats(const char* stats)
{
	char line[176];
	char number[16];

	switch (*stats)
	{
	case 'A':
		sprintf(line, "[");
		for (int i = 0; i < 32; i++)
		{
			sprintf(number, "%d, ", (unsigned char)stats[i + 5]);
			strcat(line, number);
		}
		strcat(line, "]");
		break;
	case 'B':
		sprintf(line, "[");
		for (int i = 0; i < 32; i++)
		{
			sprintf(number, "%d, ", (unsigned char)stats[i + 6]);
			strcat(line, number);
		}
		strcat(line, "]");
		break;
	}
}

/* s2_proto 0x442880: new; empty, as a log that is compiled out. guess: the name */
void LogPlayerStats(const PlayerStats*)
{
}

/* s2_proto 0x4429d0: new; only a list entry of games (type 0x81) has something to log. guess: the type's meaning */
void LogMediusResponse(const void* response, int type)
{
	if (type == 0x81)
		LogGameStats((const char*)response + 0x8c);
}

/* s2_proto 0x442d20: new; whether a callback brings a success; the name is for a log that is compiled out */
bool CheckMediusCallbackStatus(const char*, int status)
{
	return status == 0;
}

/* s2_proto 0x442d30: new; whether the library took a request */
bool CheckMediusRequestResult(int result)
{
	return result == 0;
}
