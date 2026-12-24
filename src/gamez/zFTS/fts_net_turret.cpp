/* SOCOM 2's new file: the turrets of a network game (CZTurretState, zfts.h) */
#include "zfts.h"

#include "gamez/zNetwork/znet.h"
#include "gamez/zNode/node_universe.h"
#include "gamez/zNode/znode.h"
#include "gamez/zSeal/zseal.h"
#include "gamez/zVehicle/zvehicle.h"
#include <string.h>

/* s2_proto 0x559408: new; m_TurretYawFieldID, and in the next five words the other fields' */
int CZTurretState::m_TurretYawFieldID;

/* s2_proto 0x55940c: new; m_TurretPitchFieldID */
int CZTurretState::m_TurretPitchFieldID;

/* s2_proto 0x559410: new; m_NodeIndexFieldID */
int CZTurretState::m_NodeIndexFieldID;

/* s2_proto 0x559414: new; m_Unused1FieldID */
int CZTurretState::m_Unused1FieldID;

/* s2_proto 0x559418: new; m_Unused2FieldID */
int CZTurretState::m_Unused2FieldID;

/* s2_proto 0x55941c: new; m_AmmoFieldID */
int CZTurretState::m_AmmoFieldID;

/* s2_proto 0x559420: new; m_NetStructIndexTurretObject */
int CZTurretState::m_NetStructIndexTurretObject;

/* s2_proto 0x58da50: new; m_PendingTurretList: the turrets' objects that came before the characters were loaded */
CZTurretState::CPendingTurretList CZTurretState::m_PendingTurretList;

/* s2_proto 0x23ea10: new; the 28-byte "PlatformState" structure: yaw and pitch (the rotation schedule), the node, two unused half words, the rounds (flash); then the remote callbacks (type 6: a float, 4: a signed word, 3: a half word) */
void CZTurretState::zNetRegisterTurret()
{
	typedef TypeTurretState S;
	NetRegisterObjectStart();
	NetObjectField(&m_TurretYawFieldID, offsetof(S, TurretYaw), 4, 6, 1, CZNetObject::m_RotationBroadcastSchedule);
	NetObjectField(&m_TurretPitchFieldID, offsetof(S, TurretPitch), 4, 6, 1, CZNetObject::m_RotationBroadcastSchedule);
	NetObjectField(&m_NodeIndexFieldID, offsetof(S, NodeIndex), 4, 4, 1, CZNetObject::m_FlashBroadcastSchedule);
	NetObjectField(&m_Unused1FieldID, offsetof(S, Unused1), 2, 3, 1, CZNetObject::m_FlashBroadcastSchedule);
	NetObjectField(&m_Unused2FieldID, offsetof(S, Unused2), 2, 3, 1, CZNetObject::m_FlashBroadcastSchedule);
	NetObjectField(&m_AmmoFieldID, offsetof(S, Ammo), 2, 3, 1, CZNetObject::m_FlashBroadcastSchedule);
	NetRegisterStructure(&m_NetStructIndexTurretObject, "PlatformState", 28);
	theNetwork.zNetRegisterRemoteObjectCallback(m_NetStructIndexTurretObject, RemoteTurretCreationCallback,
		RemoteTurretUpdateCallback, RemoteTurretPostUpdateCallback, RemoteTurretDeletionCallback);
}

/* s2_proto 0x23e940: new; a turret's object arrives: before the characters are loaded it waits in m_PendingTurretList; else the turret of its node is made, or found, and gets the object's index */
void CZTurretState::RemoteTurretCreationCallback(int client, int index)
{
	NetObjectRec* object = theNetwork.zNetGetObject(index);

	if (object == NULL)
		return;

	TypeTurretState* state = (TypeTurretState*)object->m_data;

	if (state == NULL)
		return;

	if (!theMission.m_chars_loaded)
	{
		TypePendingTurret turret;
		turret.ClientIndex = client;
		turret.ObjectIndex = index;
		m_PendingTurretList.insert(m_PendingTurretList.end(), 1, turret);
		state->pTurret = NULL;
		return;
	}

	state->pGunner = CZSealState::FindSealObject(object->m_owner);
	state->pTurret = CTurret::CreateFromNodeIndex(state->NodeIndex);

	if (state->pTurret != NULL)
		state->pTurret->m_id = index;
}

/* s2_proto 0x23e7e0: new; the waiting turrets first (nothing while the characters are not loaded); then the changed field (-1: all, -2: only the owner): the yaw and pitch to turn to, the rounds, and with the owner who mans it: his seal mounts it; without one the last gunner gets off. ELF quirk: the turret is not tested for NULL */
void CZTurretState::RemoteTurretUpdateCallback(int, int index, int field)
{
	if (!m_PendingTurretList.empty() && !ProcessPendingTurrets())
		return;

	NetObjectRec* object = theNetwork.zNetGetObject(index);

	if (object == NULL)
		return;

	TypeTurretState* state = (TypeTurretState*)object->m_data;

	if (state == NULL)
		return;

#ifdef SOCOM_PORT
	if (state->pTurret == NULL) /* port: the ELF writes through it */
		return;
#endif

	if (field == m_TurretYawFieldID || field == -1)
		state->pTurret->m_yaw_target = state->TurretYaw;

	if (field == m_TurretPitchFieldID || field == -1)
		state->pTurret->m_pitch_target = state->TurretPitch;

	if (field == m_AmmoFieldID || field == -1)
		state->pTurret->m_rounds = state->Ammo;

	if (field != -2 && field != -1)
		return;

	if (object->m_owner >= 0)
	{
		CZSealBody* gunner = CZSealState::FindSealObject(object->m_owner);

		if (gunner != NULL)
		{
			gunner->MountTurret(state->pTurret);
			state->pGunner = gunner;
		}
	}
	else if (state->pGunner != NULL)
	{
		CZSealBody* gunner = state->pGunner;
		state->pGunner = NULL;
		gunner->DismountTurret(false);
	}
}

/* s2_proto 0x23e7d0: new; nothing */
void CZTurretState::RemoteTurretPostUpdateCallback(int, int, int)
{
}

/* s2_proto 0x23e7c0: new; nothing */
void CZTurretState::RemoteTurretDeletionCallback(int, int)
{
}

/* s2_proto 0x23e6e0: new; a turret of this machine's mission becomes a "TurretObject" (ownership 2: nobody's, lifespan 3): its node, its rounds. Its index, -1 when it could not be made */
int CZTurretState::CreateLocalTurret(CTurret *turret)
{
	int index;

	if (theNetwork.zNetCreateObject(&index, (NetOwnershipStatus)2, (NetObjectLifespan)3, 0, 0, 0, 0, NULL,
			(char*)"TurretObject", m_NetStructIndexTurretObject) != 0)
		return -1;

	NetObjectRec* object = theNetwork.zNetGetObject(index);

	if (object == NULL)
		return -1;

	TypeTurretState* state = (TypeTurretState*)object->m_data;
	state->NodeIndex = zdb::NodeUniverse->GetIndex(turret->GetNode());
	state->TurretYaw = 0.0f;
	state->TurretPitch = 0.0f;
	state->Unused1 = 0;
	state->Unused2 = 0;
	state->Ammo = (u16)turret->m_rounds;
	state->pGunner = NULL;
	state->pTurret = turret;
	return index;
}

/* s2_proto 0x23e550: new; the turret this player mans: its yaw and pitch into its object, the rounds only when he leaves it, with a last full update; then the object is free for others. Nothing while another one is entered as its gunner */
void CZTurretState::UpdateLocalTurret(CTurret *turret, bool release)
{
	int index = turret->m_id;
	NetObjectRec* object = theNetwork.zNetGetObject(index);

	if (object == NULL || object->m_name[0] != 'T')
		return;

	TypeTurretState* current = (TypeTurretState*)object->m_data;

	if (current == NULL || current->pGunner != ftsGetPlayer())
		return;

	/* ELF quirk: the barrel's angles worked out from its matrix (0x23e5f8 (s2)), and not used */
	TypeTurretState state;
	memset(&state, 0, sizeof(state));
	state.NodeIndex = current->NodeIndex;
	state.TurretYaw = turret->m_yaw;
	state.TurretPitch = turret->m_pitch;
	state.Unused1 = current->Unused1;
	state.Unused2 = current->Unused2;
	state.Ammo = release ? (u16)turret->m_rounds : current->Ammo;
	state.pGunner = current->pGunner;
	state.pTurret = current->pTurret;
	memcpy(current, &state, sizeof(state));

	if (release)
	{
		theNetwork.zNetSendObjectFullUpdate(index);
		theNetwork.zNetReleaseObjectPrivateOwnership(index);
	}
}

/* s2_proto 0x23e540: new; this player wants to man the turret: its object is asked for; the answer is an update with the new owner */
void CZTurretState::RequestTurret(CTurret *turret)
{
	theNetwork.zNetRequestObjectPrivateOwnership(turret->m_id);
}

/* s2_proto 0x23e530: new; the waiting turrets dropped */
void CZTurretState::ClearPendingTurrets()
{
	m_PendingTurretList.clear();
}

/* s2_proto 0x23e460: new; the waiting turrets are made; false while the characters are not loaded */
bool CZTurretState::ProcessPendingTurrets()
{
	if (!theMission.m_chars_loaded)
		return false;

	if (m_PendingTurretList.empty())
		return true;

	for (u32 i = 0; i < m_PendingTurretList.size(); i++)
	{
		TypePendingTurret& turret = m_PendingTurretList[i];
		RemoteTurretCreationCallback(turret.ClientIndex, turret.ObjectIndex);
	}

	m_PendingTurretList.clear();
	return true;
}

/* s2_proto 0x23e6d0: new; CTurret::GetMatrix, in line in zvehicle.h: the barrel's matrix; the compiler put it here */

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x23eb50: new; library instance; std::__vector_imp<TypePendingTurret,std::allocator<TypePendingTurret>,0>::insert */
/* s2_proto 0x23ef90: new; library instance; std::__vector_deleter<TypePendingTurret,std::allocator<TypePendingTurret>>::clear */
/* s2_proto 0x23efa0: new; library instance; std::__vector_deleter<TypePendingTurret,std::allocator<TypePendingTurret>>::~__vector_deleter */
/* s2_proto 0x23f010: new; library instance; std::__vector_imp<TypePendingTurret,std::allocator<TypePendingTurret>,0>::reserve */
/* s2_proto 0x23f190: new; library instance; std::__vector_deleter<TypePendingTurret,std::allocator<TypePendingTurret>>::~__vector_deleter */
/* s2_proto 0x54b0f0: new; the unit's static initialiser: the string table and m_PendingTurretList, room for 20 */
/* s2_proto 0x51c9f0: new; the string "TurretObject" */
/* s2_proto 0x51ca00: new; the string "PlatformState" */
/* s2_proto 0x51ca10: new; the string "vector::insert length error\n" */
/* s2_proto 0x51ca30: new; the string "vector::reserve length error\n" */
/* s2_proto 0x51ca50: new; the string "Memory allocation failure" */
/* s2_proto 0x58da10: new; the record that ends the unit's string table at the program's end (__register_global_object) */
/* s2_proto 0x58da20: new; the header's string table, a CSTable for 1024 bytes */
/* s2_proto 0x58da40: new; the record that ends m_PendingTurretList at the program's end */
/* s2_proto 0x58da54: new; m_PendingTurretList, its number */
/* s2_proto 0x58da58: new; m_PendingTurretList, its elements */
