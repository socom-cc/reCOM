/* SOCOM 2's lobby_medius.cpp (the file's name: the user's decision): the connection to the server. cbErrorMessage and
 * cbBuddyGetPermission stand in gamez/zNetwork/zNetMedius.cpp */
#include "lobby_local.h"

void cbChatMessage(int, int, int, MediusChatFwdMessage* message); /* zNetMedius.cpp, as the next two */
void cbBuddyGetPermission(int, int, int, MediusAddToBuddyListFwdConfirmationRequest* request);
void cbErrorMessage(int, int, int, MediusErrorMessage* message);

/* s2_proto 0x559d8c: new; whom the lobby is connected to: 1 a Medius server; else only the library is ticked. guess: the name */
static unsigned char LobbyConnectionType;

/* s2_proto 0x559d90: new; the callback of the connection being made (cbLobbyConnect calls it). guess: the name */
static void (*LobbyConnectCallback)(int);

/* s2_proto 0x44fcf0: new; the library closed; its answer. guess: the name, after LobbyInitialize */
int LobbyClose()
{
	return MediusCloseBare();
}

/* s2_proto 0x44fd00: new; the server is left and its index forgotten */
void LobbyDisconnect()
{
	if (LobbyConnectionType == 1)
		CheckMediusRequestResult(MediusDisconnect());
	LobbyConnectionType = 0;
	myConnectionIndex = -1;
}

/* s2_proto 0x44fd40: new; the library of the connection ticked: DME without one, all of Medius with a server's, else only its part without one; its answer */
int LobbyUpdate()
{
	if (myConnectionIndex == -1)
		return NetUpdate();
	if (LobbyConnectionType == 1)
		return MediusUpdate();
	return MediusUpdateBare();
}

/* s2_proto 0x44fe40: new; the connection's answer: the index kept (-1: failed), then the callback given with the request, once */
static void cbLobbyConnect(int connection)
{
	myConnectionIndex = connection;
	if (LobbyConnectCallback != NULL)
	{
		LobbyConnectCallback(connection);
		LobbyConnectCallback = NULL;
	}
}

/* s2_proto 0x44fda0: new; a connection asked for, the old one left first; whether it could be asked for */
bool LobbyConnect(int type, MediusConnectRequest* request)
{
	if (myConnectionIndex != -1)
	{
		if (LobbyConnectionType == 1)
			CheckMediusRequestResult(MediusDisconnect());
		myConnectionIndex = -1;
	}
	LobbyConnectionType = (unsigned char)type;
	LogNetAddressList(&request->ConnectInfo);
	LobbyConnectCallback = request->Callback;
	request->Callback = cbLobbyConnect;
	myConnectionIndex = -1;

	int result;
	return CheckMediusRequestResult(MediusConnect(request, &result));
}

/* s2_proto 0x44fe70: new; the Medius library with the lobby's callbacks and 30 s of patience; whether it started */
unsigned char LobbyInitialize()
{
	MediusInitializeBareParams init;
	int result;

	init.ChatCallback = cbChatMessage;
	init.BuddyPermissionCallback = cbBuddyGetPermission;
	init.ErrorCallback = cbErrorMessage;
	init.Unused = 0; /* port: unset in the ELF */
	init.TimeoutMs = 30000;
	return CheckMediusRequestResult(MediusInitializeBare(&init, &result));
}
