/* SOCOM 2: the ambient sounds of the world. A sound of sounds.rdr with the AMBIENT tag is remembered
 * with its place when it is first played in 3D (CSnd::PlaySound3D); from then on it plays only while
 * the listener is near. The file's name is the user's (docs/apache-proto/approved-names.tsv). */

#include "zsnd.h"

/* guess: the names of the four */
/* s2_proto 0x5c7020: new; the ones that play */
static std::vector<CSndAmbient*> g_AmbientPlayingVec;
/* s2_proto 0x5c7040: new; the ones this Tick has stopped */
static std::vector<CSndAmbient*> g_AmbientStoppedVec;
/* s2_proto 0x5c7060: new; all of them */
static std::vector<CSndAmbient*> g_AmbientVec;
/* SOCOM 2's word at 0x5598f4 (s2) (no row of the data map): the time to the next check */
static float g_fAmbientTimer;

/* s2_proto 0x34c900: new */
void CSndAmbient::DebugList()
{
	/* ELF: walks the playing ones, then all, without a body (guess: a listing that is compiled out) */
}

/* s2_proto 0x34c9d0: new */
void CSndAmbient::Clear()
{
	for (std::vector<CSndAmbient*>::iterator it = g_AmbientVec.begin(); it != g_AmbientVec.end(); ++it)
		delete *it;

	g_AmbientPlayingVec.clear();
	g_AmbientStoppedVec.clear();
	g_AmbientVec.clear();
}

/* the squared distance of a place from the listener */
static float snd_listener_distance_squared(const CPnt3D* pos)
{
	CPnt3D local;
	CSnd::m_listenermatrix.Transform(pos, &local, 1);
	return local.x * local.x + local.y * local.y + local.z * local.z;
}

/* a sound is started and stopped at 1.15 times the distance where it falls silent */
static bool snd_in_hearing(float distance_squared, const CSnd* sound)
{
	PNT2D range = sound->m_range;
	float limit = 1.15f /* 0x3f933333 */ * range.y;
	return distance_squared < limit * limit;
}

/* s2_proto 0x34ca80: new */
void CSndAmbient::Tick(float dT)
{
	/* every two seconds. ELF quirks, all kept:
	 *  - a stopped instance is let go, not released: it stays on the instance list and is counted in
	 *    CSnd::m_num_sounds_playing (at most 30) until every sound is stopped;
	 *  - a sound that could not be started (PlaySound3D returned NULL) is taken for a playing one and is
	 *    not tried again;
	 *  - m_pos is the place of the first instance, which may be another sound's by then */
	g_fAmbientTimer -= dT;

	if (!(g_fAmbientTimer <= 0.0f))
		return;

	g_fAmbientTimer = 2.0f;
	DebugList();
	g_AmbientStoppedVec.clear();

	for (std::vector<CSndAmbient*>::iterator it = g_AmbientPlayingVec.begin(); it != g_AmbientPlayingVec.end(); ++it)
	{
		CSndAmbient* ambient = *it;
		CSndInstance* instance = ambient->m_instance;
		float distance = snd_listener_distance_squared(ambient->m_pos);

		if (instance != NULL && !snd_in_hearing(distance, ambient->m_sound))
		{
			instance->Stop();
			ambient->m_instance = NULL;
			g_AmbientStoppedVec.insert(g_AmbientStoppedVec.end(), ambient);
		}
	}

	for (std::vector<CSndAmbient*>::iterator it = g_AmbientStoppedVec.begin(); it != g_AmbientStoppedVec.end(); ++it)
	{
		for (std::vector<CSndAmbient*>::iterator p = g_AmbientPlayingVec.begin(); p != g_AmbientPlayingVec.end(); ++p)
		{
			if (*p == *it)
			{
				g_AmbientPlayingVec.erase(p);
				break;
			}
		}
	}

	for (std::vector<CSndAmbient*>::iterator it = g_AmbientVec.begin(); it != g_AmbientVec.end(); ++it)
	{
		CSndAmbient* ambient = *it;
		float distance = snd_listener_distance_squared(ambient->m_pos);
		bool playing = false;

		for (std::vector<CSndAmbient*>::iterator p = g_AmbientPlayingVec.begin(); p != g_AmbientPlayingVec.end(); ++p)
		{
			if (*p == ambient)
			{
				playing = true;
				break;
			}
		}

		if (!playing && snd_in_hearing(distance, ambient->m_sound) && ambient->m_sound != NULL)
		{
			/* PlaySound3D calls Add, which knows the sound at this place already */
			ambient->m_instance = ambient->m_sound->PlaySound3D(ambient->m_pos, 1.0f, 0, NULL, 255);
			g_AmbientPlayingVec.insert(g_AmbientPlayingVec.end(), ambient);
		}
	}
}

/* s2_proto 0x34ced0: new */
void CSndAmbient::Add(CSndInstance* instance)
{
	/* once for a sound at a place */
	CSnd* sound = instance->m_parent;

	for (std::vector<CSndAmbient*>::iterator it = g_AmbientVec.begin(); it != g_AmbientVec.end(); ++it)
	{
		const CPnt3D* pos = (*it)->m_pos;

		if ((*it)->m_sound == sound && instance->m_pos.x == pos->x && instance->m_pos.y == pos->y
			&& instance->m_pos.z == pos->z)
			return;
	}

	CSndAmbient* ambient = new CSndAmbient;
	ambient->m_instance = instance;
	ambient->m_pos = &instance->m_pos;
	ambient->m_sound = sound;
	g_AmbientVec.insert(g_AmbientVec.end(), ambient);
	g_AmbientPlayingVec.insert(g_AmbientPlayingVec.end(), ambient);
}

/* s2_proto 0x34d060: new */
void CSndAmbient::Init()
{
	g_AmbientPlayingVec.reserve(15);
	g_AmbientStoppedVec.reserve(15);
	g_AmbientVec.reserve(50);
	g_fAmbientTimer = 0.0f;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x54e600: new; the static initialiser: the three lists */
/* s2_proto 0x5c7010: new; the destructor-chain record of g_AmbientPlayingVec */
/* s2_proto 0x5c7024: new; part of g_AmbientPlayingVec: the size */
/* s2_proto 0x5c7028: new; part of g_AmbientPlayingVec: the elements */
/* s2_proto 0x5c7030: new; the destructor-chain record of g_AmbientStoppedVec */
/* s2_proto 0x5c7044: new; part of g_AmbientStoppedVec: the size */
/* s2_proto 0x5c7048: new; part of g_AmbientStoppedVec: the elements */
/* s2_proto 0x5c7050: new; the destructor-chain record of g_AmbientVec */
/* s2_proto 0x5c7064: new; part of g_AmbientVec: the size */
/* s2_proto 0x5c7068: new; part of g_AmbientVec: the elements */
/* s2_proto 0x34d0b0: new; library instance; std::vector<CSndAmbient*,std::allocator<CSndAmbient*>>::~vector */
