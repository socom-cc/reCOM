/* SOCOM 2: sounds that wait for each other. CSnd has one queue of this kind, the characters' spoken
 * lines (CSnd::QueueVocal, CSnd::RemoveVocal, ticked by CSnd::PostTick). The file's name is the user's
 * (docs/apache-proto/approved-names.tsv). */

#include "zsnd.h"

/* s2_proto 0x34d120: new */
void CSndQueue::DumpPool()
{
	/* ELF: walks m_pool without a body (guess: a listing that is compiled out) */
}

/* s2_proto 0x34d180: new */
void CSndQueue::DumpQueue()
{
	/* ELF: walks m_queue without a body */
}

/* s2_proto 0x34d1e0: new */
void CSndQueue::OnPlay(CSndQueueEntry*)
{
	DumpQueue();
	DumpPool();
}

/* s2_proto 0x34d210: new */
void CSndQueue::PlayNext()
{
	/* the entries at the front that have waited too long are dropped; the first other one plays */
	bool found = false;
	std::vector<CSndQueueEntry*>::iterator it = m_queue.begin();

	while (it != m_queue.end() && !found)
	{
		if ((*it)->m_time <= 0.0f)
		{
			(*it)->m_used = false;
			m_queue.erase(it);
		}
		else
		{
			found = true;
		}

		it = m_queue.begin();
	}

	if (m_queue.size() == 0)
		return;

	it = m_queue.begin();
	m_instance = (*it)->Play();

	if (m_instance == NULL)
	{
		/* no instance (too many sounds, a one-shot, or a line of the headset's queue): the next */
		(*it)->m_used = false;
		m_queue.erase(it);
		PlayNext();
		return;
	}

	OnPlay(*it);
	(*it)->m_used = false;
	m_queue.erase(it);
}

/* s2_proto 0x34d390: new */
void CSndQueue::Stop()
{
	/* ELF quirk: the instance is stopped and let go, not released (as in CSndAmbient::Tick) */
	if (m_instance != NULL)
		m_instance->Stop();

	m_instance = NULL;
}

/* s2_proto 0x34d3d0: new */
CSndQueueEntry* CSndQueue::AllocEntry()
{
	for (std::vector<CSndQueueEntry*>::iterator it = m_pool.begin(); it != m_pool.end(); ++it)
	{
		if (!(*it)->m_used)
		{
			(*it)->m_used = true;
			return *it;
		}
	}

	DumpQueue();
	return NULL;
}

/* s2_proto 0x34d460: new */
void CSndQueue::Tick(float dT)
{
	if (m_instance != NULL)
	{
		if (!m_instance->IsPlaying())
		{
			CSndInstance::ReleaseSoundInstance(m_instance);
			m_instance = NULL;
		}
	}
	else
	{
		PlayNext();
	}

	for (std::vector<CSndQueueEntry*>::iterator it = m_queue.begin(); it != m_queue.end(); ++it)
	{
		CSndQueueEntry* entry = *it;
		entry->m_time -= dT;

		if (entry->m_time < 0.0f)
			entry->m_time = 0.0f;
	}
}

/* s2_proto 0x34d530: new */
void CSndQueue::FreeEntries()
{
	/* ELF quirk: m_instance stays (CSnd::Close stops every stream after this) */
	std::vector<CSndQueueEntry*>::iterator it = m_pool.begin();

	while (it != m_pool.end())
	{
		delete *it; /* the entries have no destructor */
		m_pool.erase(it);
		it = m_pool.begin();
	}

	std::vector<CSndQueueEntry*>().swap(m_pool);
	std::vector<CSndQueueEntry*>().swap(m_queue);
}

/* s2_proto 0x34d700: new */
void CSndQueue::CreateEntries()
{
	if (m_pool.size() != 0)
		return;

	for (int i = 0; i < 30; i++)
		m_pool.insert(m_pool.end(), new CSndQueueEntry());
}

/* s2_proto 0x34d7d0: new */
CSndInstance* CSndQueueEntry::Play()
{
	return m_sound->PlaySoundVol((float)m_volume, NULL, 255);
}

/* s2_proto 0x34d800: new */
void CSndQueueEntry::SetUsed(bool used)
{
	m_used = used;
}

/* s2_proto 0x34d810: new */
void CSndQueueEntry::Set(float time, CSnd* sound, int volume)
{
	m_sound = sound;
	m_volume = volume;
	m_time = time;
}

/* s2_proto 0x34d850: new */
void CSndVocalQueue::OnPlay(CSndQueueEntry* entry)
{
	m_entity = static_cast<CSndVocalQueueEntry*>(entry)->m_entity;
	DumpQueue();
	DumpPool();
}

/* s2_proto 0x34d890: new */
void CSndVocalQueue::Remove(u32 entity)
{
	/* the entity's playing line is stopped and its waiting ones dropped */
	if (m_entity == entity)
		Stop();

	std::vector<CSndQueueEntry*>::iterator it = m_queue.begin();

	while (it != m_queue.end())
	{
		if (static_cast<CSndVocalQueueEntry*>(*it)->m_entity == entity)
		{
			(*it)->SetUsed(false);
			it = m_queue.erase(it);
		}
		else
		{
			++it;
		}
	}
}

/* s2_proto 0x34d980: new */
void CSndVocalQueue::Stop()
{
	CSndQueue::Stop();
	m_entity = 0xffffffff;
}

/* s2_proto 0x34d9b0: new */
void CSndVocalQueue::Add(float time, CSnd* sound, u32 entity, const CPnt3D* pos, int volume)
{
	/* time: how long the line may wait; pos: NULL for one that is not 3D. Lost when all 30 entries wait */
	CSndVocalQueueEntry* entry = static_cast<CSndVocalQueueEntry*>(AllocEntry());

	if (entry == NULL)
		return;

	if (pos != NULL)
	{
		entry->m_pos.x = pos->x;
		entry->m_pos.y = pos->y;
		entry->m_pos.z = pos->z;
		entry->m_hasPos = true;
	}
	else
	{
		entry->m_hasPos = false;
	}

	entry->Set(time, sound, volume);
	entry->m_entity = entity;
	m_queue.insert(m_queue.end(), entry);
}

/* s2_proto 0x34da90: new */
void CSndVocalQueue::CreateEntries()
{
	if (m_pool.size() != 0)
		return;

	for (int i = 0; i < 30; i++)
		m_pool.insert(m_pool.end(), new CSndVocalQueueEntry());
}

/* s2_proto 0x34db80: new */
CSndInstance* CSndVocalQueueEntry::Play()
{
	if (m_hasPos)
		return m_sound->PlaySound3D(&m_pos, (float)m_volume, 0, NULL, 255);

	return m_sound->PlaySoundVol((float)m_volume, NULL, 255);
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x34d7a0: new; the constructor of CSndQueue (zsnd.h) */
/* s2_proto 0x34d820: new; the constructor of CSndQueueEntry (zsnd.h) */
/* s2_proto 0x34db40: new; the constructor of CSndVocalQueue (zsnd.h) */
/* s2_proto 0x555018: new; the virtual functions of CSndQueueEntry */
/* s2_proto 0x555048: new; the virtual functions of CSndVocalQueueEntry */
/* s2_proto 0x34d620: new; library instance; std::vector<CSndQueueEntry*,std::allocator<CSndQueueEntry*>>::~vector */
/* s2_proto 0x34d690: new; library instance; std::vector<CSndQueueEntry*,std::allocator<CSndQueueEntry*>>::swap */
/* s2_proto 0x34d6d0: new; library instance; std::vector<CSndQueueEntry*,std::allocator<CSndQueueEntry*>>::clear */
/* s2_proto 0x34d6e0: new; library instance; std::vector<CSndQueueEntry*,std::allocator<CSndQueueEntry*>>::vector */
