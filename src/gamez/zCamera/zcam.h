#ifndef ZCAMERA_H
#define ZCAMERA_H
#include "gamez/zAnim/zanim.h"
#include "gamez/zMath/zmath.h"
#include "gamez/zNode/znode.h"
#include "gamez/zSystem/zsys.h"

enum class SEAL_PEEK;

class CHUD;

class CEntity;
class CAppCamera;
class CZSealBody;
class CZBodyPart;
class CSealCtrl;
class CPad;

extern CAppCamera* appCamera;

/* fogCheck (zcam_main.cpp) and camera_tether_intersects_something, save_short_tether_length,
   DeltaRot, DeltaAim (camera.cpp) are file-local (LOCAL symbols; DWARF local_variable) */

/* new in the release (camera.cpp, no fence): the death camera's heartbeat loop. The first
   stops the playing loop (CMission::ReOpen_Unload1), the second looks the three loops up
   (CMission::Open, CMission::ReOpen_Load). Both names: the user's decision (name sheet 2 rows 287, 288) */
void StopHeartbeat();
void LoadHeartbeatSounds();

void GetFirstPersonCameraPos(CAppCamera* appCamera);
void FirstToThirdPersonTransition(CAppCamera* appCamera);
void ThirdToFirstPersonTransition(CAppCamera* appCamera);

enum class CAMVIEW
{
	cam_view_third,
	cam_view_side,
	cam_view_first,
	cam_view_peek_left,
	cam_view_peek_right,
	cam_view_last
};

/* SOCOM 2: two new modes, so the values of all but the first move (Tick's jump table 0x519cc0 (s2));
   guess: both names, after their functions APTeatherAimCam and APSpectatorCam */
enum class PLAYER_CAM_STATE
{
	cam_mode_unk,
	cam_mode_aimTether, /* SOCOM 2: new, 1: the far tether */
	cam_mode_tether,    /* 2, was 1 */
	cam_mode_FP,        /* 3, was 2 */
	cam_mode_apLook,    /* 4, was 3 */
	cam_mode_net,       /* 5, was 4 */
	cam_mode_spectator  /* SOCOM 2: new, 6: the free camera of a spectator */
};

enum class CAM_DEATH_STATE
{
	none,
	init_dying,
	tether_initial_dying,
	view_killer,
	tether_killer,
	tether_body,
	auto_rotate_body,
	user_rotate_body
};

class CCameraParams
{
public:
	CPnt3D m_cam_offset;
	CPnt3D m_cam_aimpoint;
};

/* SOCOM 2: new; CAppCamera's record at +0x94, 40 bytes: the orbit of the right stick round the seal
   a spectator follows (Update, 0x211390 (s2), reads and writes the first 24 bytes) and what the
   spectator follows. guess: that all of it is one class; the member names */
class CTetherOrbit
{
public:
	CTetherOrbit() : m_angles(0.0f, 0.0f, 0.0f) { Reset(); } /* inline in CAppCamera's */
	void Update(f32 dT, const CMatrix* base, CMatrix* out);

	void Reset() /* inline in the constructor and CAppCamera::ResetDeathCam; guess: the name */
	{
		m_state = 0;
		m_last_state = m_state;
		m_cam_index = -1;
		m_cam_name = NULL;
		m_yaw = 0.0f;
		m_pitch = 0.0f;
		m_followed = NULL;
		m_zoom = 1.0f;
	}

	u8 m_state;            /* +0x0: 0 the free camera, 1 follows a seal, 2 the mission's fixed cameras */
	s8 m_last_state;       /* +0x1: the state CROSS goes back to from the free camera */
	CPnt3D m_angles;       /* +0x4: pitch, yaw, 0 */
	f32 m_yaw;             /* +0x10: the stick's yaw so far */
	f32 m_pitch;           /* +0x14 */
	CZSealBody* m_followed; /* +0x18: state 1 */
	s32 m_cam_index;       /* +0x1c: state 2, -1 none (CSpectatorCamList::GetCam) */
	const char* m_cam_name; /* +0x20: state 2, the fixed camera's name for the HUD */
	f32 m_zoom;            /* +0x24: state 2 */
};

namespace zdb
{
	struct tag_CAMERA_PARAMS
	{
		CQuat m_quat;

		CPnt4D m_fog_color;

		f32 m_hfov;
		f32 m_vfov;

		f32 m_near_plane;
		f32 m_mid_plane;
		f32 m_far_plane;

		CPnt3D m_px_fog_color;
		CPnt3D m_nx_fog_color;
		CPnt3D m_pz_fog_color;
		CPnt3D m_nz_fog_color;
		f32 m_fog_near;
		f32 m_fog_far;
		f32 m_fog_mid;
		f32 m_fogA;
		f32 m_fogB;
		f32 m_fog_density;
		f32 m_fog_top;
		f32 m_fog_bottom;
		f32 m_landmark_fog_top;
		f32 m_landmark_fog_bottom;

		u32 m_flags_unused : 29;
		u32 m_fog_enabled : 1;
		u32 m_directional_fog_enabled : 1;
		u32 m_fog_alt_enabled : 1;
	};

	struct tag_RECT
	{
		s32 left;
		s32 top;
		s32 right;
		s32 bottom;
	};

	struct tag_FrameSetup;

	struct tag_ZCAM_MTX_SET
	{
		f32 mtxWorldToView[4][4];
		f32 mtxWorldToClip[4][4];
		f32 mtxViewToClip[4][4];
		f32 mtxViewToScreen[4][4];
		tag_FrameSetup* m_vu; /* DWARF member at +0x100: the VU1 frame-setup packet (scratchpad 0x70003e60) */
	};

	struct tag_FrameSetup
	{
		_word128 dmaTag;
		_word128 vifTag;
		f32 mtxWorldToScreen[4][4];
		f32 mtxWorldToClip[4][4];
		f32 mtxClipToScreen[4][4];
		f32 mtxLightNormal[4][4];
		f32 mtxLightColor[4][4];
		f32 fogA[4];
		f32 fogB[4];
		_word128 shadowGifTag;
	};

	enum tag_ZCAM_TYPE
	{
		ZCAM_NORMAL,
		ZCAM_LANDMARK,
		ZCAM_NUM_TYPES
	};

	struct _tag_SAVE_CAMERA_PARAMS
	{
		tag_CAMERA_PARAMS m_CameraParams;
		float m_RangeScale;
	};

	struct ZCAM_CLIP_DATA
	{
		CPnt4D ViewPlanePoint;
		CPnt4D NearPlanePoint;
		CPnt4D NearPlaneNormal;
		CPnt4D LeftPlaneNormal;
		CPnt4D RightPlaneNormal;
		CPnt4D TopPlaneNormal;
		CPnt4D BottomPlaneNormal;
	};

	class CCamera : public CNode, public tag_CAMERA_PARAMS
	{
	public:
		CCamera();
		
		static void RegisterAnimCommands();

		static _zanim_cmd_hdr* CmdParseRelease(_zrdr* reader);
		static _zanim_cmd_hdr* CmdParseAcquire(_zrdr* reader);
		static _zanim_cmd_hdr* CmdParseIndoorsTest(_zrdr* reader);
		static _zanim_cmd_hdr* CmdParseSetRegions(_zrdr* reader);
		static _zanim_cmd_hdr* CmdParseGetRegions(_zrdr* reader);
		static _zanim_cmd_hdr* CmdParseParams(_zrdr* reader);

		static void CmdBeginParams(_zanim_cmd_hdr* header);

		static bool CmdTickControlSwitch(_zanim_cmd_hdr* header, f32* delta);
		static bool CmdTickIndoorsTest(_zanim_cmd_hdr* header, f32* delta);
		static bool CmdTickSetRegions(_zanim_cmd_hdr* header, f32* delta);
		static bool CmdTickGetRegions(_zanim_cmd_hdr* header, f32* delta);
		static bool CmdTickParams(_zanim_cmd_hdr* header, f32* delta);
		
		void Update(tag_ZCAM_TYPE type);

		f32 GetScaledRangeSquared(const CPnt3D& point) { return 0.0f; }

		bool CanSeeRegion(u32 mask);

		/* SOCOM 2: false keeps m_tan (the plane tests), only m_cot (the projection) follows the angle; guess: the name */
		void SetHalfHorizontalFOVRadians(f32 radians, bool setTan = true);
		void SetFarClip(f32 farclip)
		{
			/* 0x1e5450: the far plane and the guard band's far limit (+0x49c; was m_farCorner[0][1]);
			   SOCOM 2: inline only */
			m_far_plane = farclip;
			m_guardBand_max[3] = farclip;
		}
		
		static bool m_dynamics_controlled;
		static bool GetDynamicsControl() { return m_dynamics_controlled; } /* inline 0x1ea700 (emitted from zcamera.h) */
		static bool m_do_region_test;

		/* members in DWARF order (m_Zmin / m_Zmax / m_RangeScale moved there: corrected on the
		   way, the same in both executables); release offsets where they differ */
		CPnt3D m_frustum[3];
		CPnt3D m_fullfrustum[6];
		s32 m_fullfrustum_points; /* DWARF spelling */

		PNT2D m_sin;
		PNT2D m_cos;
		PNT2D m_tan;
		PNT2D m_cot;

		std::vector<void*> m_LensFlareList;

		_tag_SAVE_CAMERA_PARAMS m_saveParams;

		f32 m_scrZ;

		std::vector<void*> m_lensflare_vec;

		u32 m_PlayerCanSeeRegions; /* DWARF uint */
		u32 m_CameraCanSeeRegions;
		u32 m_SeeRegions;
		CPnt3D m_world_pos; /* SOCOM 2: new member; +0x2ac (s2): the camera's place in the world, from
		   every Update (0x210a70 (s2)); CClutterList::Render reads it. guess: the name */
		bool m_IsInside; /* +0x2b8 (s2) */
		s32 m_reverb_index; /* SOCOM 2: new member; +0x2bc (s2): the reverb of the ground under the camera
		   (IntersectStruct::GetReverbIndex, CAppCamera::UpdateRegions). guess: the name */
		s32 m_AboveMaterial;

		f32 m_landmark_far_plane;
		f32 m_RangeScale; /* +0x2b8: the range scale GetScaledRangeSquared applies (SetZoom) */
		f32 m_lod_multiplier; /* release: new member; +0x2bc (release), the prototype's padding
		   before m_mtxSet: the LOD multiplier. CAMERA_PARAMS' LOD_MULTIPLIER sets it and
		   SAVE_PARAMS / RESTORE_PARAMS keep it (0x1e7374, 0x1e758c, 0x1e76a0 (release)), SetZoom
		   divides it by the zoom into m_RangeScale (0x1ecca0 (release)), 1 from the constructor
		   (0x1e8fb0 (release)). name: the user's decision, row M88 */

		f32 m_guardBand_min[4]; /* SOCOM 2: both moved before m_mtxSet, +0x2d0 and +0x2e0 (s2); they
		   followed m_Zmax */
		f32 m_guardBand_max[4];

		tag_ZCAM_MTX_SET m_mtxSet;
		ZCAM_CLIP_DATA m_ClipSet;
		
		PNT2D m_screenAspect;
		PNT2D m_screenCenter;
		PNT2D m_screenOffset;
		tag_RECT m_screen;
		PNT2D m_screenConstant;

		f32 m_Zmin;
		f32 m_Zmax;

		f32 m_vecClipVolume[4];
		f32 m_farCorner[2][4];
		CPnt4D m_fog_alt[2];
		CPnt4D m_landmark_fog_alt[2];

		CPnt4D m_vu_fog[2]; /* release: new member; +0x510 / +0x520 (release): the particle
		   fog's two qwords, copies of m_fog_alt with m_fogA / m_fogB in w and, with the altitude
		   fog off, a bottom of -10000 and an inverse range of 0.001 (InitAltFog, set at 0x1e9370
		   (release) and inline in Update, 0x1e9acc (release)); vu0ParticleFog reads them as
		   vf17 / vf18 (zParticle, 0x2384d0 (release)). name: the user's decision, row M89 */
		CPnt4D m_vu_fog_b[2]; /* release: new member; +0x530 / +0x540 (release): a second copy
		   of the same, written with the first; no reader found. name: the user's decision, row M90 */

		tag_ZCAM_TYPE m_type; /* release: moved member; +0x550 (release), was +0x510 */

		u32 m_fovMask; /* release: moved member; +0x554 (release), was +0x514 (DWARF, the
		   record's last member: size 0x520 in the prototype, 0x560 in the release); the
		   port-only m_yaw / m_pitch that followed (never read) are removed (socom-port-audit-c2) */
		/* @socom-skeleton decl Q23zdb7CCamera */
public:
		virtual ~CCamera();
		void SetHalfVerticalFOVRadians(float, bool setTan = true); /* SOCOM 2: the bool, as above */
		void SetMidClip(float);
		void SetNearClip(float nearclip)
		{
			/* 0x1e5410; SOCOM 2: inline only */
			m_near_plane = nearclip;
			m_guardBand_min[3] = nearclip;
		}
		void UpdateFrustum();
		int find_convex_hull_xz(CPnt3D *, int);
		void theta_x_z(CPnt3D *, CPnt3D *, float *, float *);
		zdb::tag_ZVIS_FOV TestFOV(PNT4D *, unsigned int *, bool);
		void SetCameraCanSeeRegions(unsigned int);
		void SetPlayerCanSeeRegions(unsigned int);
		unsigned char PlayerCanSeeRegion(unsigned int);
		unsigned int GetPlayerCanSeeRegion();
		float GetScaledRangeSquared(CPnt3D *);
		unsigned char InsideMidPlane(zdb::CCell *);
		unsigned char InsideMidPlane(zdb::CNode *);
		float GetZ(CPnt3D *);
		void GetLandmarkFarPlane(zdb::CWorld *);
		unsigned char TestFOG(const CPnt3D *, float);
		unsigned char TestLandmarkFOG(const CPnt3D *, float);
		unsigned __int128 * GetVuMtxSet();
		/* GetFogVisibility is gone (its user was CSealCtrl::ComputeVisibility) */
		void UpdateDirectionalFog();
		/* new in the release (no fence): m_vu_fog / m_vu_fog_b from the fog (0x1e9370
		   (release), zcam_update.cpp; the constructor calls it, Update has it inline).
		   name: the user's decision, row 40 */
		void InitAltFog();
		bool Project(const CPnt3D* point, CPnt4D* screen); /* new in SOCOM 2 (0x20cee0 (s2)) */
		/* new in SOCOM 2: 0x20ce00, 0x20dc20, 0x20de60, 0x20dfc0 (s2) */
		bool WorldToScreenPoint(const CPnt3D* point, CPnt3D* screen);
		void SetVerticalFOVDegrees(f32 degrees);
		void SetHorizontalFOVDegrees(f32 degrees);
		void RestoreParams();
		/* @socom-skeleton end Q23zdb7CCamera */
	};
}

class CAppCamera
{
public:
	CAppCamera(zdb::CWorld* world, zdb::CCamera* camera);
	~CAppCamera();

	static void GetThirdPersonCameraPos(CPnt3D* out, f32* partPosition);
	static _zanim_cmd_hdr* CmdParse3rdPersonTest(_zrdr* reader);
	static bool CmdTick3rdPersonTest(_zanim_cmd_hdr* header, f32* delta);
	static void RegisterAnimCommands();
public:
	// bool AttachTo(CZSealBody* seal);

	void APLookAt(f32 dT, CEntity* entity, CMatrix& matrix);
	void APFirstPersonCam(CMatrix& matrix, f32 dT); /* SOCOM 2: dT */
	void APTeatherCam(CMatrix& transform, float offset);
	void APTeatherAimCam(CMatrix& matrix, f32 dT); /* new in SOCOM 2 (0x212540 (s2)) */
	void APSpectatorCam(CMatrix& matrix, f32 dT); /* new in SOCOM 2 (0x212ac0 (s2)) */

	void FTSTick(f32 delta);
	virtual void Tick(f32 dT); /* __vt__10CAppCamera +8: Tick, then AttachTo (both virtual, this order) */
	static bool Tick(f32 dT, void* registrar); /* new in SOCOM 2 (0x215480 (s2)): appCamera's tick as a scheduler task (CCoreState::Init adds it, 0x4b1d28 (s2)) */

	void ResetDeathCam();
	void TickCameraWiggle(f32 dT, zdb::CCamera* camera);

	void SetZoom(f32 zoom);

	void WiggleScalar(f32 wiggle);
	void WiggleEcho(bool echo);
	/* new in SOCOM 2 (0x211d40, 0x212150, 0x2155e0, 0x215d70, 0x2168d0, 0x216f50 (s2)) */
	void AttachToEntity(CEntity* entity, const char* part);
	void ReattachToEntity(CEntity* entity, const char* part);
	void FirstToThirdPersonTransition();
	CPnt3D GetFarThirdPersonCamPos(CPnt3D* aim, f32* dist);
	void SetViewMode(PLAYER_CAM_STATE mode);
	void UpdateLookAt();
	/* new in SOCOM 2 (0x2115d0, 0x2118f0 (s2)): both take the orbit record first */
	static void SpectateNearestInView(CTetherOrbit* orbit, CAppCamera* camera);
	static void SpectatorTick(CTetherOrbit* orbit, CAppCamera* camera, CPad* pad);
public:
	/* SOCOM 2: the order and offsets are its constructor's (0x216b70 (s2)); the two modes and what
	   the wiggle needs moved back, eleven new members */
	CPnt3D m_cameraAim;
	CPnt3D m_cameraTie;
	CPnt3D m_camGoalPos;

	f32 m_goal_t_len;

	CPnt3D m_last_eye;     /* SOCOM 2: new; +0x2c (s2): last frame's eye and the point looked at, which */
	CPnt3D m_last_aim;     /* SOCOM 2: new; +0x38 (s2): the next frame's are blended from. guess: the names, to m_blend_factor */
	bool m_attach_changed; /* SOCOM 2: new; +0x44 (s2): another entity since the last look (AttachToEntity) */
	bool m_blend_view;     /* SOCOM 2: new; +0x45 (s2): the blend is running */
	bool m_blend_slow;     /* SOCOM 2: new; +0x46 (s2): over one second, else by 6 dT a frame */
	f32 m_blend_factor;    /* SOCOM 2: new; +0x48 (s2) */

	f32 m_short_tether_timer;
	u32 m_padid;

	zdb::CCamera* m_camera;
	zdb::CNode* m_camera_effects;

	CZSealBody* m_entity;
	CEntity* m_attached;   /* SOCOM 2: new; +0x60 (s2): the entity the camera hangs on (a turret too); m_entity
	                          is the seal, or the one who controls the entity. guess: the name */
	CSealCtrl* m_control;  /* SOCOM 2: new; +0x64 (s2): m_entity's control (AttachToEntity). guess: the name */
	CZBodyPart* m_skel_root;

	CPnt3D m_rPos;
	CPnt3D m_wPos;

	CAMVIEW m_ctrl_view;

	f32 m_view_delay;
	f32 m_z_nominal;

	f32 m_switch_time;
	CTetherOrbit m_orbit;  /* SOCOM 2: new; +0x94 (s2). guess: the name */
	f32 m_wiggle_amp;
	f32 m_wiggle_duration;
	f32 m_wiggle_inv_duration;
	f32 m_wiggle_rate;
	f32 m_wiggle_inv_rate;
	f32 m_wiggle_cur_time;
	f32 m_wiggle_scalar;
	bool m_wiggle_echo;

	PLAYER_CAM_STATE m_camera_mode;
	PLAYER_CAM_STATE m_camera_last_mode;

	CEntity* m_track;

	SEAL_PEEK m_save_peek;
	CAMVIEW m_save_view;

	bool m_auto_death_cam;
	bool m_allow_player_death_cam_control;
	CAM_DEATH_STATE m_cam_death_state;
	f32 m_death_time; /* SOCOM 2: new; +0xe8 (s2): how long the death camera has run. guess: the name */
	f32 m_death_state_timer;
	CZSealBody* m_killed;
	CZSealBody* m_killer;

	s32 m_flashcounter;

	f32 m_death_fade_out_time;
	f32 m_death_faded_time;
	f32 m_death_fade_in_time;

	f32 m_next_rumble_time;
	f32 m_next_rumble_time_scaler;
	s32 m_rumble_counter;
	f32 m_rumble_timer;
	f32 m_rumble_time;
	f32 m_rumble_time_scaler;
	f32 m_rumble_power;
	f32 m_rumble_power_scaler;
	/* @socom-skeleton decl 10CAppCamera */
public:
	virtual unsigned char AttachTo(CZSealBody *);
	void ClipCameraChord(float, CPnt3D *, CPnt3D *, CPnt3D *);
	void LookAt(const CPnt3D *, const CPnt3D *, CMatrix &);
	CPnt3D GetThirdPersonCamPos(CPnt3D *, float *); /* returns the eye by value (0x1ead60: MW hidden result pointer) */
	void UpdateDeathCamState(float);
	unsigned char GetDeadCamPoints(CPnt3D *, CPnt3D *, CMatrix *, float);
	unsigned char GetTetherCamPoints(CPnt3D *, CPnt3D *, CPnt3D *, float);
	/* new in the release (no fence): the camera's regions, material and indoor flag from the
	   ground under it (0x1ebc30 (release); APTeatherCam has it inline, CZHudMissionCams::HudTick
	   calls it). name: the user's decision, row 39 */
	void UpdateRegions();
	/* @socom-skeleton end 10CAppCamera */
};

class CameraZoom
{
public:
	static void AttachHud(CHUD* hud);
	static void AttachSeal(CZSealBody* seal);
public:
	static CHUD* m_hud;
	static CZSealBody* m_seal;
	/* @socom-skeleton decl 10CameraZoom */
public:
	static void SetGoal(float);
	static void HandleZoomIn(float, float);
	static void HandleNewZoom();
	static void OnGoal();
	static unsigned char Tick(float);
	static float m_current;
	static float m_goal;
	static float m_increment;
	static unsigned char m_isGoalHit;
	static unsigned char m_iszoom;
	static CAMVIEW m_oldview;
	/* @socom-skeleton end 10CameraZoom */
};
/* VU0 helpers of TestFOV (GLOBAL functions in fov.cpp) */
unsigned int sceVu0ClipBBox(float (*)[4], PNT4D *);
int _OutsideGuardBand(float *, float *, float (*)[4], float (*)[4], int);
#endif