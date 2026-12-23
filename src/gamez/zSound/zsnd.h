#ifndef ZSOUND_H
#define ZSOUND_H

#include <list>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "gamez/zArchive/zar.h"
#include "gamez/zMath/zmath.h"
#include "gamez/zReader/zrdr.h"
#include "gamez/zSystem/zsys.h"
#include "gamez/zValve/zvalve.h"
#include "gamez/zUtil/util_language.h"
#include "gamez/zUtil/util_statemachine.h" /* CSMHash */

class CSnd;
class CSndInstance;
class CSndSequence;

namespace zdb
{
	class CNode;
}

/* DWARF: 1-byte enumerations (CSnd +0x1f, +0x20; +0x28, +0x29 (s2)) */
enum SOUND_TYPE
{
	SND_NONE,
	SND_CONVERSATIONAL,
	SND_SITREP,
	SND_DEATH_DAMAGE,
	SND_NUM_TYPES
};

enum SOUND_MODE
{
	SND_MODE_UNKNOWN,
	SND_MODE_EFX,
	SND_MODE_MUSIC,
	SND_MODE_DIALOG,
	SND_MODE_BANK_DEFINED
};

/* port: enumerator names unproven; the jukebox uses 0 = stealth music, 1 = fight music,
 * 2 and 3 = a given sound (CSndJukebox::Play 0x2f1380). The release (Play 0x308370 (release))
 * uses 0 = stealth music, 1 = a given sound below the fight music, 2 = fight music, 3 = a given
 * sound; m_currentmode 2 is the fight music (PlayRandom 0x3082e8 (release)). SOCOM 2 numbers them
 * the same way; its playlists are the fight's levels 0..3 (CSndJukebox::m_isinfight) */
enum MUSIC_MODE
{
	MODE_0,
	MODE_1,
	MODE_2,
	MODE_3,
	MODE_4,
	MODE_5,
	MODE_6,
	MODE_7,
	MODE_8,
	MODE_9
};

/* vagArchiveIsOpen, bnkArchiveIsOpen and snd_system_initialized are file-local in
   zsnd_csnd.cpp (LOCAL symbols) */
/* port: sound_rdr removed - the binary's object is the LOCAL _sound_rdr in zsnd_csnd.cpp */

/* DWARF CSnd, 68 bytes (vptr +0x0). One entry of sounds.rdr: a bank sound (m_bank,
 * m_ID) or a streamed VAG (ST: N1/N2 names in VAGSTORE.ZAR). The release's is 72 bytes
 * (operator new(72) in LoadSounds 0x304dc4 (release)): four new flags of the ST block
 * (LOOP, HQ, PD, PRIORITY) at +0x1c and +0x20..+0x22, every member from m_isStreamed on
 * moved (the constructor 0x305500 and LoadCSnd 0x304260 (release)). SOCOM 2's is 72 bytes
 * too: the flags are bits of one word at +0x24 (its first nine; the constructor 0x346b40 and
 * LoadCSnd 0x344fd0 (s2)), the headset's stream name is gone, m_linked and m_hash are new. The
 * names point into sounds.rdr, which stays loaded; nothing is copied. */

/* SOCOM 2: one loaded bank, 24 bytes (LoadBank 0x3456f8 (s2)); was the vectors m_soundbank and
 * m_bankloaded. guess: the members' names */
struct CSndBankRec
{
	char m_name[16]; /* the first 15 characters of the bank's name; the last byte is never set */
	s32 m_handle;    /* +0x10: 989snd's handle, 0 = failed */
	s32 m_loaded;    /* +0x14: 1, or -1 when the bank did not load */
};

class CSnd
{
public:
	CSnd();

	static void Init();
	static void Open();
	static void Close();
	static void UIOpen();
	static void NetOpen();
	static bool OpenVoiceArchives(LOCALE_LANGUAGE language); /* SOCOM 2; Init calls it with 0 there (zSound's part) */
	static void AddNewCSnd(CSnd* sound);
	static CSnd* GetSoundByName(const char* name);
	static bool GetSubtitles();
	static unsigned char vagReadOffset(const char* name, u32& offset, u32& size); /* SOCOM 2: 1 = in VAGSTORE.ZAR (m_vagoffset), 2 = in the language's archive (m_voiceoffset), 0 = in neither (was a bool) */

	static bool PostTick(f32 dT, void* buf);

	void LoadCSnd(_zrdr* reader);
	int CalcVol(f32 dist, f32 volume); /* 0x2ec780: f12 = distance, f13 = volume; fptosi result; in SOCOM 2 inlined in PlaySound3D (below) */

	static zdb::CNode* m_listener; /* type: skeleton definition m_listener__4CSnd */

	static f32 m_fadetime; /* in the release a fade time of 1e9 means "until released" (StreamSoundVolPan's ducking) */

	static s32 m_max_num_vags;

	static bool m_isDisabled;
	static bool m_bShowSubtitles;
	static bool m_hasreverb;
	static bool m_vagEnabled;
	static bool m_listenerIsValid;
	static zar::CZAR m_vagArchive;
	static zar::CZAR m_voiceArchive; /* SOCOM 2: VAGS_<language>.ZAR; guess: the name */
	static zar::CZAR m_bnkArchive;
	static s32 m_bnkoffset;
	static s32 m_vagoffset;
	static s32 m_voiceoffset; /* SOCOM 2: its first sector; guess: the name */

	static std::vector<CSndBankRec> m_soundbank; /* by bank index; SOCOM 2: records (was the handles, with m_bankloaded beside them) */
	static std::vector<CSnd*> m_soundlist; /* SOCOM 2: in the order of the name hashes, which FindSoundByHash searches */
	/* DWARF members */
	f32 m_vol;

	char* m_name;

	PNT2D m_range; /* full volume up to x, silent from y (CalcVol) */

	s32 m_bank;
	s32 m_ID;

	CSnd* m_linked; /* +0x1c (s2), new: the LINK tag's sound, played before this one with the same volume (PlaySound3D 0x344668, PlaySoundVolPanPitch 0x344ba8 (s2)). Not set by the constructor. guess: the name */
	CSMHash m_hash; /* +0x20 (s2), new: the name's CRC32, or the number a set's entry starts with (LoadCSnd 0x345050 (s2)). guess: the name */

	/* +0x24 (s2): the flags are bits now (were bytes) */
	u32 m_isStreamed : 1;
	u32 m_isAmbient : 1; /* new: the AMBIENT tag (0x3451d0 (s2)): PlaySound3D gives its instance to CSndAmbient. guess: the name */
	u32 m_isOneShot : 1;
	u32 m_isHeadsetStream : 1; /* SOCOM 2: the ST block's HS tag (was HN with a stream name of its own) */
	u32 m_isHQ : 1; /* the ST block's HQ tag: the stream plays in volume group 6 and ducks groups 0-5 to 0.6 until it is released (StreamSoundVolPan, ReleaseSoundInstance); name: the user's decision, row M208 */
	u32 m_playAfterDeath : 1; /* the ST block's PD tag: a headset line that still plays after Headset::StopCurrent (the player's death, 0x309c50 (release)); SOCOM 2: also a dialog stream after OnListenerDeath (0x343f20 (s2)); name: the user's decision, row M209 */
	u32 m_isPriority : 1; /* the ST block's PRIORITY tag: a stream that finds every stream busy waits for the next PostTick; name: the user's decision, row M210 */
	u32 m_played : 1; /* new: set by every play (0x344688, 0x344bc8 (s2)); no reader found in zSound. guess: the name */
	u32 m_isLooping : 1; /* +0x25 bit 0: the ST block's LOOP tag; StreamSoundVolPan passes stream flag 4 for it; name: the user's decision, row M207 */
	u32 : 23;

	u8 m_soundmode; /* SOUND_MODE; +0x28 (s2) */
	u8 m_type; /* SOUND_TYPE; +0x29 (s2) */

	char* m_stream1name; /* +0x2c (s2) */
	char* m_stream2name; /* +0x30 (s2) */

	char* m_subtitle; /* +0x34 (s2): SOCOM 2: a key of the string table (C2DString::Localize), was the text */
	CValve* m_subtitle_translator; /* +0x38 (s2) */
	f32 m_subtitle_time; /* +0x3c (s2) */

	s32 m_offset1; /* +0x40 (s2) */
	s32 m_offset2; /* +0x44 (s2) */
	/* @socom-skeleton decl 4CSnd */
public:
	virtual ~CSnd();
	virtual CSndInstance * PlaySound(CSndInstance *, unsigned int);
	virtual CSndInstance * PlaySoundVol(float, CSndInstance *, unsigned int);
	virtual CSndInstance * PlaySound3D(const CPnt3D *, float, int, CSndInstance *, unsigned int);
	virtual CSndInstance * PlaySoundVolPanPitch(float, int, int, CSndInstance *, unsigned int);
	virtual CSndInstance * PlaySound(bool, CSndInstance *, unsigned int);
	virtual CSndInstance * PlaySoundVol(float, bool, CSndInstance *, unsigned int);
	virtual CSndInstance * PlaySound3D(const CPnt3D *, bool, float, int, CSndInstance *, unsigned int);
	virtual CSndInstance * PlaySoundVolPanPitch(float, int, int, bool, CSndInstance *, unsigned int);
	static void Uninit();
	static void SetupSoundGroups(const char *); /* SOCOM 2: the name of a list under GROUPS */
	static void SetupJukebox(const char *);
	static int LoadSounds(const char *name) { return m_isDisabled ? 0 : LoadSounds(name, name); } /* returns the bank index (0x2edf50); in SOCOM 2 only in line in its callers */
	static int LoadSounds(const char *, const char *); /* returns the bank index (0x2edba0) */
	static bool LoadBank(const char *); /* 0x2ed910 returns true when the bank loaded */
	static void SetSubtitles(bool);
	void CalcVolPan(const CPnt3D *, float, int *, int *);
	int StreamSoundVolPan(int, int, CSndInstance *, bool); /* 0x2ec4f0: -1 started, 0 not. release 0x303340: a fourth argument ($t0) that sets stream flag 2 (PlaySound3D passes true, PlaySoundVolPanPitch and the headset false; guess: "3D") */
	static void UnloadAllSounds();
	static void OnListenerDeath();
	static void PlayErrorSound();
	static void WaitForCDRead(); /* static: 0x2ebf90 uses no this */
	static void SetGroupVol(int, float);
	static void SetGroupVolTemp(float, float, int, int, int, int, int, int, int);
	static void ResetGroupVolTemp(float); /* static: PostTick 0x2ec178 passes no object. release 0x3028d0: takes the time step ($f12) and brings the volumes back over 5 s */
	static int m_curID;
	static int m_curbank;
	static CSnd* m_errorsound; /* 4 bytes: LoadSounds stores sound_map["SND_NEG"], PlayErrorSound calls it */
	static int m_fade_oldvol[7]; /* 28 bytes: group volumes saved by SetGroupVolTemp (0x526f60 (release)) */
	static int m_fadegroup[7];
	static float m_fadepct;
	static CMatrix m_listenermatrix; /* 0x50e860, 64 B (was uchar[64]): the inverse listener matrix (PostTick) */
	static int m_num_sounds_playing;
	static int m_num_streams_used;
	/* @socom-skeleton end 4CSnd */
	static void SetAutoReverb(int depth); /* SOCOM 2 (0x3432e0 (s2)) */
	static int GetReverbDepth(); /* SOCOM 2 (0x343300 (s2)) */

	/* SOCOM 2: the mission's reverbs, by the index of the ground under the camera (CCamera::m_reverb_index) */
	static void LoadReverbLists(_zrdr* reader); /* 0x3431c0 (s2) */
	static void LoadIndoorReverb(_zrdr* reader); /* 0x343020 (s2) */
	static void LoadOutdoorReverb(_zrdr* reader); /* 0x342e80 (s2) */
	static void UpdateWorldBBox(); /* 0x343340 (s2) */

	/* SOCOM 2: the spoken lines that wait for each other (CSndVocalQueue) */
	static void QueueVocal(float time, CSnd* sound, u32 entity, const CPnt3D* pos, int volume); /* 0x3443d0 (s2) */
	static void RemoveVocal(u32 entity); /* 0x3443c0 (s2) */

	/* SOCOM 2: a mission's sounds and groups by its number (CMission::Open) */
	static bool LoadMissionSounds(const char* db); /* 0x345b70 (s2) */
	static void LoadMissionSoundGroups(const char* db); /* 0x345f70 (s2) */

	/* SOCOM 2: the search GetSoundByName does in m_soundlist */
	const CSMHash* GetHash() const { return &m_hash; } /* 0x346500 (s2) */
	static CSnd* FindSound(const CSMHash* hash); /* 0x346560 (s2) */
	static CSnd* FindSoundByHash(const CSMHash* hash); /* 0x346520 (s2) */
	static CSnd* FindSoundByHash(const CSMHash* hash, int first, int last); /* 0x346230 (s2) */
	virtual void EnableDialog(); /* release: new virtual, slot +0x2c of the CSnd table 0x48a4a0 (release) (9 slots -> 10, the last: no other slot moves); defined in gamez/zCharacter/char_type.cpp (0x24bcf0 (release)), where the release has it; name: the user's decision, row 41 (the body sets m_type = SND_DEATH_DAMAGE). CSndGroup overrides it (0x307350 (release)) */
	static void TickGroupVolTemp(float); /* release 0x302a20, new: the group-volume fade's tick (CMenuState::Tick; PostTick has it inline) */
	static void ReleaseStreamGroupVolTemp(); /* release 0x302820, new: ends the "until released" ducking of an HQ stream (ReleaseSoundInstance); name: the user's decision, row 464 */
	static void StopGroupVolTemp(); /* release 0x302870, new: the volumes back at once (CSndInstance::StopAllSounds) */
	static float m_fadeRestore; /* release 0x48cf28, new: how far the faded groups are back, 0..1 (ResetGroupVolTemp adds dT / 5); 100 at start; name: the user's decision, row M211 */
	static int m_fade_newvol[7]; /* release 0x526f80, new: the faded group volumes (SetGroupVolTemp stores them, ResetGroupVolTemp blends back from them); name: the user's decision, row M212 */
	static bool m_streamDucked; /* release 0x48e37c, new: an HQ stream has ducked groups 0-5 (StreamSoundVolPan sets it, ReleaseStreamGroupVolTemp clears it); name: the user's decision, row M213 */
	static CSnd* m_pendingSound; /* release 0x48e380, new: a PRIORITY stream that found every stream busy, played again by PostTick; name: the user's decision, row M214 */
	static CSndInstance* m_pendingInstance; /* release 0x48e384, new: its instance; name: the user's decision, row M215 */
	static const CPnt3D* m_pendingPos; /* release 0x48e388, new: its position (NULL: not 3D); name: the user's decision, row M216 */
};

/* DWARF CSndInstance, 40 bytes (36 in SOCOM 2: the flags are bits), no base class: one playing (or pending) sound. m_handle
 * is the 989snd handle, -1 while a command waits for its answer, 0 once finished. */
class CSndInstance
{
public:
	static void InitInstancePool(s32 count);
	static void ReleaseSoundInstance(CSndInstance* instance);
	static void PauseAllSounds();

	void Stop();

	static bool m_allpaused;
	static f32 m_mastervol;
	static std::list<CSndInstance*> m_instancelist;
	static std::vector<CSndInstance*> m_sound_instance_pool;

	u32 m_handle;
	CSnd* m_parent;

	f32 m_vol;

	CPnt3D m_pos;

	/* +0x18 (s2): the flags are bits now (were bytes) */
	u32 m_is3D : 1;
	u32 m_paused : 1;
	u32 m_terminateOnFinish : 1;
	u32 m_terminateASAP : 1;
	u32 m_pauseASAP : 1;
	u32 m_continueASAP : 1;
	u32 m_forcedLoop : 1; /* cleared with the others, IsPlaying counts it as playing; nothing sets it (neither did the release). guess: the same member (only its place and the two uses are known) */
	u32 : 25;

	f32 m_fadeTime; /* +0x1c (s2) */
	u32 m_entityID; /* +0x20 (s2) */
	/* @socom-skeleton decl 12CSndInstance */
public:
	static void Cleanup();
	static CSndInstance * AcquireSoundInstance(unsigned int, CSnd *);
	void SetVol(float);
	void SetPan(int);
	void SetPitch(int);
	void SetPos(const CPnt3D *);
	static void Remove(unsigned int, bool, bool, bool); /* release 0x3068e0: a fourth argument ($a3): every sound of the entity (CSealCtrlAi::OnDeath 0x27397c (release) passes true) */
	static void AwarenessUpgrade(unsigned int);
	static bool PostTick(float, void *); /* returns false (0x2efa5c) */
	bool Tick(float); /* true once the sound has ended */
	void FadeOut(float);
	bool IsFading();
	bool IsPlaying();
	void Set3D(float);
	void TerminateOnFinish();
	static void UIStopAllSounds(); /* static: 0x2ef540 uses no this (UIStopAllSounds__FP13C2DAnimCmdHdrPf passes none) */
	static void StopAllSounds();
	static void StopAllSounds(SOUND_MODE);
	static void ResumeAllSounds();
	static void Init();
	static void DebugSoundList();
	static void RemoveFromList(); /* static: 0x2ef010 uses no this */
	static void PlaySoundCallback(unsigned int, unsigned long);
	static std::vector<CSndInstance*> m_removallist; /* vector_pod<Ui> (12 bytes) */
	/* @socom-skeleton end 12CSndInstance */
	static void FadeSounds(); /* release 0x306430, new: every instance to silence over 1.5 s; name: the user's decision, row 175 */
	void FadeTo(float, float); /* release 0x306bf0, new: (volume, time); name: the user's decision, row 176; in SOCOM 2 only in line in FadeSounds */
	static void CleanupInstances(); /* release 0x307140, new: a walk over the instance list with an empty body; name: the user's decision, row 177 */
	static bool IsOtherPlaying(CSndInstance* instance); /* 0x347550 (s2), new: another instance of an HQ sound is on the list */
	static void EraseFromInstanceList(CSndInstance* instance); /* 0x347920 (s2), new */
};

/* port: no DWARF type; statics only. Mission music: weighted random sequences of streamed
 * music for stealth and fight, plus single sounds played on request (0x2f0fc0-0x2f1c90). */
class CSndJukebox
{
public:
	// Disallow construction of a static class
	CSndJukebox() = delete;
public:
	static void Start();
	static void Tick(f32 delta);
	static void Stop();

	static void Play(MUSIC_MODE mode, CSnd* sound);
	static void PlayRandom(MUSIC_MODE mode);

	static void IsInFight(int aware); /* SOCOM 2: how many enemies are aware of the player (was a bool); the callers' true and false still mean level 1 and 0 */

	static signed char m_isinfight; /* SOCOM 2: the fight's level, 0..3 (was a bool): 0 none, 1 for one or two, 2 for three or four, 3 for more; also the playlist's index */
	static bool m_fightChanged; /* SOCOM 2, new (0x5598dc (s2)): the last IsInFight changed the level. guess: the name */
	/* port: m_weights/m_currentmode are the statics below (symbols m_weights__11CSndJukebox, m_currentmode__11CSndJukebox) */
	/* @socom-skeleton decl 11CSndJukebox */
public:
	static void Cleanup();
	static void LoadPlaylists(const char *);
	static void LoadMusicLists(_zrdr *, int);
	static void FadeOut();
	static void ClearQueue();
	static void NormalizeWeights(MUSIC_MODE); /* static: 0x2f1040 takes the mode in a0 */
	static signed char m_currentmode; /* MUSIC_MODE playing, -1 none */
	static CSndSequence* m_cursequence;
	static CSndInstance* m_cursound;
	static unsigned char m_jukebox_stopped;
	static std::vector<CSndSequence*> m_playlist[4]; /* stealth (0) and fight (1) sequences; SOCOM 2: also medium (2) and heavy (3) fight */
	static unsigned char m_playlists_loaded;
	static struct Queued { CSnd* sound; signed char mode; } m_queue; /* 8 bytes: the request waiting for a fade */
	static std::vector<float> m_weights[4]; /* the playlists' weights */
	/* @socom-skeleton end 11CSndJukebox */
	static void ProcessQueue(); /* release 0x308640, new: the queued request or the music the fight state wants (Tick's step); name: the user's decision, row 178 */
};

/* @socom-skeleton decl 17CSndSequenceEntry */
/* port: no DWARF type; 16 bytes from the asm (0x2f1ea0, 0x2f1ef0) */
class CSndSequenceEntry
{
public:
	CSndSequenceEntry(CSnd *, float);
	bool Tick(float); /* true when the entry is over */
	void Play();
	void Stop();
	void FadeOut();
	bool IsFading();

	CSnd* m_sound;
	CSndInstance* m_instance; /* never set by the constructor (0x2f1fa0); see the .cpp */
	f32 m_pausetime; /* for an entry without a sound: the pause */
	f32 m_timer;
};
/* @socom-skeleton end 17CSndSequenceEntry */

/* port: no DWARF type; 24 bytes from the asm (0x2f2410, 0x2f2100): a list of sounds and
 * pauses the jukebox plays in order */
class CSndSequence
{
public:
	/* @socom-skeleton decl 12CSndSequence */
public:
	CSndSequence();
	~CSndSequence();
	void CreateSequence(_zrdr *);
	bool Tick(float); /* true once the sequence is over */
	bool IsFading();
	void FadeOut();
	void Play();
	void Stop();
	/* @socom-skeleton end 12CSndSequence */

	std::vector<CSndSequenceEntry> m_entries;
	s32 m_current; /* playing entry, -1 before the first */
	char* m_name;
	bool m_done;
	bool m_fading;
};

/* @socom-skeleton decl 9CSndGroup */
/* port: no DWARF type; members from the asm (0x2f05a0, 0x2f0a10): a CSnd that plays one
 * of its entries, picked by weight (96 bytes; 100 in the release, operator new(100) in
 * LoadSoundGroups 0x307854 (release): CSnd's four more bytes). */
class CSndGroup : public CSnd
{
public:
	CSndGroup() : m_dynamic_weights(0.0f) {} /* inline in LoadSoundGroups (0x2f0890) */
	virtual ~CSndGroup();
	virtual CSndInstance* PlaySound(CSndInstance *, unsigned int);
	virtual CSndInstance* PlaySoundVol(float, CSndInstance *, unsigned int);
	virtual CSndInstance* PlaySound3D(const CPnt3D *, float, int, CSndInstance *, unsigned int);
	virtual CSndInstance* PlaySoundVolPanPitch(float, int, int, CSndInstance *, unsigned int);
	virtual void EnableDialog(); /* release 0x307350, new: slot +0x2c of the CSndGroup table 0x48a4d0 (release); name: the user's decision, row 174 */
	static void LoadSoundGroups(const char *); /* SOCOM 2: the name of a list under GROUPS (was the whole of GROUPS) */
	void LoadCSndGroup(_zrdr *);
	void NormalizeWeights();

	std::vector<CSnd*> m_sounds; /* +0x44; release: moved to +0x48 (the destructor 0x3072f0 (release)) */
	std::vector<f32> m_weights; /* +0x50; release: moved to +0x54 (0x3072d0 (release)) */
	f32 m_dynamic_weights; /* +0x5c: a played entry's weight is scaled by this; release: moved to +0x60 (LoadSoundGroups 0x307898 (release)) */
};
/* @socom-skeleton end 9CSndGroup */

/* SOCOM 2: the ambient sounds of the world (AMBIENT in sounds.rdr) that were started at a place:
 * one entry each, 12 bytes. Every two seconds the ones out of hearing are stopped and the ones
 * in hearing started again (zsnd_ambient.cpp). guess: the members' names */
class CSndAmbient
{
public:
	static void Init();
	static void Clear();
	static void Add(CSndInstance* instance);
	static void Tick(float dT);
	static void DebugList();
	static void Unload1();
	static void Unload2();

	const CPnt3D* m_pos; /* the first instance's m_pos */
	CSnd* m_sound;
	CSndInstance* m_instance; /* NULL while it is out of hearing */
};

/* SOCOM 2: one waiting sound, 20 bytes (zsnd_queue.cpp). guess: the members' names */
class CSndQueueEntry
{
public:
	CSndQueueEntry() : m_time(0.0f), m_sound(NULL), m_volume(1), m_used(false) { } /* 0x34d820 (s2) */

	virtual CSndInstance* Play();
	void Set(float time, CSnd* sound, int volume);
	void SetUsed(bool used);

	float m_time; /* how long it may still wait */
	CSnd* m_sound;
	int m_volume; /* a whole factor: 1 = the sound's own volume */
	bool m_used;
};

/* SOCOM 2: a queued line of a character, 40 bytes. guess: the members' names */
class CSndVocalQueueEntry : public CSndQueueEntry
{
public:
	CSndVocalQueueEntry() : m_entity(0xffffffff), m_hasPos(false) { } /* in line in CreateEntries (0x34db0c (s2)) */

	virtual CSndInstance* Play();

	u32 m_entity;
	CPnt3D m_pos;
	bool m_hasPos; /* false: not 3D */
};

/* SOCOM 2: sounds that play one after the other, 32 bytes (zsnd_queue.cpp). guess: the members' names */
class CSndQueue
{
public:
	CSndQueue() : m_instance(NULL) { } /* 0x34d7a0 (s2) */

	virtual void Stop();
	virtual void OnPlay(CSndQueueEntry* entry);
	virtual void CreateEntries();
	virtual void FreeEntries();

	void Tick(float dT);
	void PlayNext();
	CSndQueueEntry* AllocEntry();
	void DumpPool();
	void DumpQueue();

	std::vector<CSndQueueEntry*> m_queue;
	std::vector<CSndQueueEntry*> m_pool;
	CSndInstance* m_instance; /* the playing one */
};

/* SOCOM 2: the characters' spoken lines, 36 bytes; CSnd has the only one. guess: the member's name */
class CSndVocalQueue : public CSndQueue
{
public:
	CSndVocalQueue() : m_entity(0xffffffff) { } /* 0x34db40 (s2) */
	~CSndVocalQueue() { } /* 0x347480 (s2): the two vectors */

	virtual void Stop();
	virtual void OnPlay(CSndQueueEntry* entry);
	virtual void CreateEntries();

	void Add(float time, CSnd* sound, u32 entity, const CPnt3D* pos, int volume);
	void Remove(u32 entity);

	u32 m_entity; /* whose line plays */
};

/* inlined in SOCOM 2; its fence is in zsnd_csnd.cpp */
inline int CSnd::CalcVol(f32 dist, f32 volume)
{
	/* 0x2ec780: 1024 inside m_range.x, falling linearly to 0 at m_range.y */
	f32 att;

	if (dist <= m_range.x)
		att = 1.0f;
	else if (dist <= m_range.y)
		att = 1.0f - (dist - m_range.x) / (m_range.y - m_range.x);
	else
		att = 0.0f;

	return (int)(volume * (1024.0f * att * CSndInstance::m_mastervol));
}

#endif
