/* SOCOM 2's lobby_status.cpp (the file's name: the user's decision): what the Medius library answers, and a log that is
 * compiled out. The functions that SOCOM 1 had stand in gamez/zNetwork/zNetMedius.cpp */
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

/* s2_proto 0x442990: new; a server's two addresses walked through, to no effect (the log is compiled out) */
void LogNetAddressList(const NetConnectionInfo* info)
{
	for (int i = 0; i < 2; i++)
	{
		if (info->AddressList.AddressList[i].AddressType == 0)
			break;
	}
}

/* s2_proto 0x442a20: new; empty, as LogPlayerStats */
void LogMediusRequest(const void*, int)
{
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

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x5346e0: new; the string "[" */
/* s2_proto 0x5346e8: new; the string "%d, " */
/* s2_proto 0x5346f0: new; the string "]" */
/* s2_proto 0x534710: new; the string "MP_MEDIUS_ERROR" */
/* s2_proto 0x534720: new; the string "MediusBeginSessionFailed" */
/* s2_proto 0x534740: new; the string "MediusAccountAlreadyExists" */
/* s2_proto 0x534760: new; the string "MediusAccountNotFound" */
/* s2_proto 0x534780: new; the string "MediusAccountLoggedIn" */
/* s2_proto 0x5347a0: new; the string "MediusEndSessionFailed" */
/* s2_proto 0x5347c0: new; the string "MediusLoginFailed" */
/* s2_proto 0x5347e0: new; the string "MediusRegistrationFailed" */
/* s2_proto 0x534800: new; the string "MediusIncorrectLoginStep" */
/* s2_proto 0x534820: new; the string "MediusAlreadyLeaderOfClan" */
/* s2_proto 0x534840: new; the string "MediusWMError" */
/* s2_proto 0x534850: new; the string "MediusNotClanLeader" */
/* s2_proto 0x534870: new; the string "MediusPlayerNotPrivileged" */
/* s2_proto 0x534890: new; the string "MediusDBError" */
/* s2_proto 0x5348a0: new; the string "MediusDMEError" */
/* s2_proto 0x5348b0: new; the string "MediusExceedsMaxWorlds" */
/* s2_proto 0x5348d0: new; the string "MediusRequestDenied" */
/* s2_proto 0x5348f0: new; the string "MediusSetGameListFilterFailed" */
/* s2_proto 0x534910: new; the string "MediusClearGameListFilterFailed" */
/* s2_proto 0x534930: new; the string "MediusGetGameListFilterFailed" */
/* s2_proto 0x534950: new; the string "MediusNumFiltersAtMax" */
/* s2_proto 0x534970: new; the string "MediusFilterNotFound" */
/* s2_proto 0x534990: new; the string "MediusInvalidRequestMsg" */
/* s2_proto 0x5349b0: new; the string "MediusInvalidPassword" */
/* s2_proto 0x5349d0: new; the string "MediusGameNotFound" */
/* s2_proto 0x5349f0: new; the string "MediusChannelNotFound" */
/* s2_proto 0x534a10: new; the string "MediusGameNameExists" */
/* s2_proto 0x534a30: new; the string "MediusChannelNameExists" */
/* s2_proto 0x534a50: new; the string "MediusGameNameNotFound" */
/* s2_proto 0x534a70: new; the string "MediusPlayerBanned" */
/* s2_proto 0x534a90: new; the string "MediusClanNotFound" */
/* s2_proto 0x534ab0: new; the string "MediusClanNameInUse" */
/* s2_proto 0x534ad0: new; the string "MediusSessionKeyInvalid" */
/* s2_proto 0x534af0: new; the string "MediusTextStringInvalid" */
/* s2_proto 0x534b10: new; the string "MediusFilterFailed" */
/* s2_proto 0x534b28: new; the string "MediusFail" */
/* s2_proto 0x534b40: new; the string "MediusFileInternalAccessError" */
/* s2_proto 0x534b60: new; the string "MediusFileNoPermissions" */
/* s2_proto 0x534b80: new; the string "MediusFileDoesNotExist" */
/* s2_proto 0x534ba0: new; the string "MediusFileAlreadyExists" */
/* s2_proto 0x534bc0: new; the string "MediusFileInvalidFilename" */
/* s2_proto 0x534be0: new; the string "MediusFileQuotaExceeded" */
/* s2_proto 0x534c00: new; the string "MediusCacheFailure" */
/* s2_proto 0x534c20: new; the string "MediusDataAlreadyExists" */
/* s2_proto 0x534c40: new; the string "MediusDataDoesNotExist" */
/* s2_proto 0x534c60: new; the string "MediusMaxExceeded" */
/* s2_proto 0x534c78: new; the string "MediusKeyError" */
/* s2_proto 0x534c90: new; the string "MediusIncompatibleAppID" */
/* s2_proto 0x534ca8: new; the string "MediusSuccess" */
/* s2_proto 0x534cb8: new; the string "MediusNoResult" */
/* s2_proto 0x534cd0: new; the string "MediusRequestAccepted" */
/* s2_proto 0x534cf0: new; the string "MediusWorldCreatedSizeReduced" */
/* s2_proto 0x534d10: new; the string "MediusPass" */
/* s2_proto 0x559d58: new; CZOnlineLobby::RecoverFromNetError's rebooting (gamez/zNetwork/zNetMedius.cpp); its guard, 0x48e6ac (release), is gone */
