#ifndef ZSOUND_H
#define ZSOUND_H

#include <list>
#include <map>
#include <string>
#include <vector>
#include <unordered_map>

#include "gamez/zArchive/zar.h"
#include "gamez/zMath/zmath.h"
#include "gamez/zReader/zrdr.h"
#include "gamez/zSystem/zsys.h"
#include "gamez/zValve/zvalve.h"
#include "gamez/zUtil/util_language.h"

class CSnd;
class CSndInstance;
class CSndSequence;

namespace zdb
{
	class CNode;
}

/* DWARF: 1-byte enumerations (CSnd +0x1f, +0x20) */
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
 * sound; m_currentmode 2 is the fight music (PlayRandom 0x3082e8 (release)) */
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

/* vagArchiveIsOpen, bnkArchiveIsOpen, snd_system_initialized and sound_map are
   file-local in zsnd_csnd.cpp (LOCAL symbols) */
/* port: sound_rdr removed - the binary's object is the LOCAL _sound_rdr in zsnd_csnd.cpp */

/* DWARF CSnd, 68 bytes (vptr +0x0). One entry of sounds.rdr: a bank sound (m_bank,
 * m_ID) or a streamed VAG (ST: N1/N2 names in VAGSTORE.ZAR). The release's is 72 bytes
 * (operator new(72) in LoadSounds 0x304dc4 (release)): four new flags of the ST block
 * (LOOP, HQ, PD, PRIORITY) at +0x1c and +0x20..+0x22, every member from m_isStreamed on
 * moved (the constructor 0x305500 and LoadCSnd 0x304260 (release)). */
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
	static bool vagReadOffset(const char* name, u32& offset, u32& size);

	static bool PostTick(f32 dT, void* buf);

	void LoadCSnd(_zrdr* reader);
	int CalcVol(f32 dist, f32 volume); /* 0x2ec780: f12 = distance, f13 = volume; fptosi result */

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

	static std::vector<u32> m_bankloaded; /* vector_pod<Ui>: 1 = the bank at that index loaded */
	static std::vector<u32> m_soundbank; /* vector_pod<Ui>: 989snd bank handles, by bank index */
	static std::vector<CSnd*> m_soundlist;
	/* DWARF members */
	f32 m_vol;

	char* m_name;

	PNT2D m_range; /* full volume up to x, silent from y (CalcVol) */

	s32 m_bank;
	s32 m_ID;

	bool m_isLooping; /* release: new member +0x1c; the ST block's LOOP tag (LoadCSnd 0x30479c (release), cleared at 0x304320 (release)); StreamSoundVolPan passes stream flag 4 for it (0x3035bc (release)); name: the user's decision, row M207 */
	bool m_isStreamed; /* release: moved from +0x1c to +0x1d */
	bool m_isOneShot; /* release: moved from +0x1d to +0x1e (PlaySound(bool, ...) 0x3039d4 (release)) */
	bool m_isHeadsetStream; /* release: moved from +0x1e to +0x1f */
	bool m_isHQ; /* release: new member +0x20; the ST block's HQ tag (LoadCSnd 0x3047b8 (release)), cleared by the constructor (0x305598 (release)): the stream plays in volume group 6 and ducks groups 0-5 to 0.6 until it is released (StreamSoundVolPan 0x303590 / 0x3035d0, ReleaseSoundInstance 0x306ed8 (release)); name: the user's decision, row M208 */
	bool m_playAfterDeath; /* release: new member +0x21; the ST block's PD tag (LoadCSnd 0x3047d4 (release)), cleared by the constructor (0x30559c (release)): a headset line that still plays after Headset::StopCurrent (the player's death, 0x309c50 (release)); name: the user's decision, row M209 */
	bool m_isPriority; /* release: new member +0x22; the ST block's PRIORITY tag (LoadCSnd 0x30464c (release), cleared at 0x3042a0 (release)): a stream that finds every stream busy waits for the next PostTick (0x303d34 / 0x30407c (release)); name: the user's decision, row M210 */

	u8 m_soundmode; /* SOUND_MODE; release: moved from +0x1f to +0x23 */
	u8 m_type; /* SOUND_TYPE; release: moved from +0x20 to +0x24 */

	char* m_stream1name; /* release: moved from +0x24 to +0x28 */
	char* m_stream2name; /* release: moved from +0x28 to +0x2c */
	char* m_headsetstreamname; /* release: moved from +0x2c to +0x30 */

	char* m_subtitle; /* release: moved from +0x30 to +0x34 */
	CValve* m_subtitle_translator; /* release: moved from +0x34 to +0x38 */
	f32 m_subtitle_time; /* release: moved from +0x38 to +0x3c */

	s32 m_offset1; /* release: moved from +0x3c to +0x40 */
	s32 m_offset2; /* release: moved from +0x40 to +0x44 */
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
	static void CleanupLoading();
	static void SetupSoundGroups();
	static void SetupJukebox(const char *);
	static int LoadSounds(const char *); /* returns the bank index (0x2edf50) */
	static int LoadSounds(const char *, const char *); /* returns the bank index (0x2edba0) */
	static bool LoadBank(const char *); /* 0x2ed910 returns true when the bank loaded */
	static void SetSubtitles(bool);
	void CalcVolPan(const CPnt3D *, float, int *, int *);
	int StreamSoundVolPan(int, int, CSndInstance *, bool); /* 0x2ec4f0: -1 started, 0 not. release 0x303340: a fourth argument ($t0) that sets stream flag 2 (PlaySound3D passes true, PlaySoundVolPanPitch and the headset false; guess: "3D") */
	static void UnloadAllSounds();
	static void OnListenerDeath();
	static void PlayErrorSound();
	static void WaitForCDRead(); /* static: 0x2ebf90 uses no this */
	static void SetReverbDepth(const float *); /* static: CMission::PreOpen 0x1f8d84 passes the float pointer in a0 */
	static void SetReverbSeconds(const float *); /* static: as SetReverbDepth (0x1f8dc0) */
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

/* DWARF CSndInstance, 40 bytes, no base class: one playing (or pending) sound. m_handle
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

	bool m_is3D;
	bool m_paused; /* release: moved from +0x1a to +0x19 (InitInstance 0x306d3c (release)) */
	bool m_terminateOnFinish; /* release: moved from +0x1b to +0x1a (TerminateOnFinish 0x3064c8 (release)) */
	bool m_terminateASAP; /* release: moved from +0x1c to +0x1b (Stop 0x306ce4 (release)) */
	bool m_pauseASAP; /* release: moved from +0x1d to +0x1c (Tick 0x306674 (release)) */
	bool m_continueASAP; /* release: moved from +0x1e to +0x1d (Tick 0x306694 (release)) */
	bool m_forcedLoop; /* release: moved from +0x19 to +0x1e; InitInstance clears it last (0x306dec (release)), IsPlaying counts it as playing (0x3064e0 (release)); nothing in the release sets it, and PostTick's replay of a forced loop is gone. guess: the same member (only its place and the two uses are known) */

	f32 m_fadeTime;
	u32 m_entityID;
	/* @socom-skeleton decl 12CSndInstance */
public:
	static void Cleanup();
	static CSndInstance * AcquireSoundInstance(unsigned int, CSnd *);
	void InitInstance(unsigned int, CSnd *);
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
	void FadeTo(float, float); /* release 0x306bf0, new: (volume, time); name: the user's decision, row 176 */
	static void CleanupInstances(); /* release 0x307140, new: a walk over the instance list with an empty body; name: the user's decision, row 177 */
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

	static void IsInFight(bool inFight);

	static bool m_isinfight;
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
	static std::vector<CSndSequence*> m_playlist[2]; /* 24 bytes: stealth (0) and fight (1) sequences */
	static unsigned char m_playlists_loaded;
	static struct Queued { CSnd* sound; signed char mode; } m_queue; /* 8 bytes: the request waiting for a fade */
	static std::vector<float> m_weights[2]; /* 24 bytes: the playlists' weights */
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
	static void LoadSoundGroups();
	void LoadCSndGroup(_zrdr *);
	void NormalizeWeights();

	std::vector<CSnd*> m_sounds; /* +0x44; release: moved to +0x48 (the destructor 0x3072f0 (release)) */
	std::vector<f32> m_weights; /* +0x50; release: moved to +0x54 (0x3072d0 (release)) */
	f32 m_dynamic_weights; /* +0x5c: a played entry's weight is scaled by this; release: moved to +0x60 (LoadSoundGroups 0x307898 (release)) */
};
/* @socom-skeleton end 9CSndGroup */
#endif
