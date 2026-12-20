#ifndef BW1_DECOMP_P_SYS_HAND_FX_INCLUDED_H
#define BW1_DECOMP_P_SYS_HAND_FX_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/Enum.h> /* For enum TRIBE_TYPE */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For operator new(size_t, const char*, uint32_t) */

#include "GJBaseUtils.h"  /* For GJDoubleLinkList */
#include "HandGlowType.h" /* For enum HAND_GLOW_TYPE */
#include "PSysBase.h"     /* For struct PSysBase */

class Base;
struct HandFX;
class LH3DCreature;
class LH3DGJAnimVolFX;
struct LH3DMesh;
class LH3DObject;
struct LH3DMaterial;
struct LH3DTexture;
class PowerSpinRunner;
struct LHMatrix;
struct LHPoint;

#define HAND_FX_HELD_OBJECT_GLOW 0.8f
#define HAND_FX_GLOW_VISIBLE     0.01f

#define HAND_FX_BAND_SCALE              10.0f
#define HAND_FX_BAND_FIELD_0X10         100.0f
#define HAND_FX_BAND_SPIN_SPEED         12.0f
#define HAND_FX_BAND_HEIGHT             10.0f
#define HAND_FX_BAND_SPACING            40.0f
#define HAND_FX_CHARGE_END_ALPHA_WEAK   15
#define HAND_FX_CHARGE_START_ALPHA_WEAK 3
#define HAND_FX_CHARGE_END_ALPHA_FULL   50
#define HAND_FX_CHARGE_START_ALPHA_FULL 5
#define HAND_FX_CHARGE_DURATION_WEAK    3.5f
#define HAND_FX_CHARGE_DURATION_FULL    1.0f
#define HAND_FX_CHARGE_INTERVAL_WEAK    6.0f
#define HAND_FX_CHARGE_INTERVAL_FULL    0.3f
#define HAND_FX_TEMP_BAND_END_ALPHA     120
#define HAND_FX_TEMP_BAND_START_ALPHA   20
#define HAND_FX_PERM_BAND_END_ALPHA     130
#define HAND_FX_PERM_BAND_START_ALPHA   20
#define HAND_FX_BAND_DURATION           0.85f
#define HAND_FX_BAND_START_DISTANCE     4.0f
#define HAND_FX_BAND_START_SCALE        0.5f
#define HAND_FX_GLOW_SCROLL_SPEED       -20.0f
#define HAND_FX_GLOW_FRAME_COUNT        32

#define HAND_FX_BAND_SPIN_STAGGER     0.2f
#define HAND_FX_BAND_PULSE_SPACING    0.1f
#define HAND_FX_PU_PULSE_DURATION     2.4f
#define HAND_FX_PU_PULSE_DELAY        2.1f
#define HAND_FX_OPAQUE                0xff000000
#define HAND_FX_BAND_COLOUR_SCALE     255.0f
#define HAND_FX_BAND_ROTATED_ROWS     3
#define HAND_FX_BAND_NEAR_CLIP_MARGIN 0.1f
#define HAND_FX_MATRIX_ENTRIES        12
#define HAND_FX_HEART_THRESHOLD       0.1f
#define HAND_FX_GLOW_TEXTURE_PATH     ".\\data\\textures\\S_Hand_Flow.raw"
#define HAND_FX_GLOW_FRAMES_PER_ROW   8
#define HAND_FX_GLOW_FRAME_SIZE       0.125f
#define HAND_FX_COLOUR_MAX            255.0f
#define HAND_FX_MAX_PU_LEVEL          5
#define HAND_FX_SHAKE_SAMPLE          LH_SAMPLE_G_SHAKEHAND_01

#define HAND_GLOW_MESH                 525
#define HAND_GLOW_MATERIAL_TYPE        3
#define HAND_GLOW_INTENSITY            2.0f
#define HAND_GLOW_U_SPEED              2.0f
#define HAND_GLOW_V_SPEED              0.2f
#define HAND_GLOW_HEAD_SPIN_SPEED      1.0f
#define HAND_GLOW_HEAD_HEIGHT          1.3f
#define HAND_GLOW_HEAD_HEIGHT_PER_SIZE 15.0f
#define HAND_GLOW_SHADOW_SCALE         1.0f
#define HAND_GLOW_MIRROR               -1.0f
#define HAND_GLOW_FULL_SCALE           1.0f
#define HAND_GLOW_FULL_TIME            1.0f

enum HAND_GLOW_BODY_PART
{
	HAND_GLOW_BODY_PART_LEFT_HAND = HAND_GLOW_TYPE_0,
	HAND_GLOW_BODY_PART_BELLY = HAND_GLOW_TYPE_1,
	HAND_GLOW_BODY_PART_RIGHT_HAND = HAND_GLOW_TYPE_2,
	HAND_GLOW_BODY_PART_HEAD = HAND_GLOW_TYPE_3,
};

class HandGlow
{
public:
	float            Power; /* 0x0 */
	float            Scale;
	float            Time;
	LH3DObject*      Object; /* 0xc */
	LH3DGJAnimVolFX* VolFX;

	static HandGlow* Create() { return NEW(62) HandGlow(); }

	// BW1W120 0068e070 BW1M119 01416210
	HandGlow();

	// BW1W120 0068e0f0 BW1M119 01416150
	~HandGlow();

	// BW1W120 0068e120 BW1M119 01415fa0
	void DrawAt(const LHMatrix& matrix, float scale);
	// BW1W120 0068e200 BW1M119 01415f70
	void SetScale(float scale);
	// BW1W120 0068e1f0 BW1M119 inlined
	void SetPower(float power);
	// BW1W120 0068e210 BW1M119 inlined
	float GetPower();
	// BW1W120 0068e220 BW1M119 inlined
	float GetScale();
};
static_assert(sizeof(HandGlow) == 0x14, "Data type is of wrong size");

struct HandGlows
{
	HandGlow* Glows[HAND_GLOW_TYPE_LAST];

	// BW1W120 0068e280 BW1M119 inlined
	HandGlows();

	// BW1W120 0068e230 BW1M119 01415f00
	static HandGlows* Create();
	// BW1W120 0068e260 BW1M119 01415e00
	void Release();
	// BW1W120 0068e2a0 BW1M119 inlined
	void DeleteAll();
	// BW1W120 0068e2d0 BW1M119 inlined
	void Stop(HAND_GLOW_TYPE type);
	// BW1W120 0068e300 BW1M119 01415cd0
	void Start(HAND_GLOW_TYPE type);
	// BW1W120 0068e340 BW1M119 01415af0
	void SetScalePowerTime(HAND_GLOW_TYPE type, float scale, float power, float time);
	// BW1W120 0068e3a0 BW1M119 01415a60
	void GetScalePower(HAND_GLOW_TYPE type, float* scale, float* power);
	// BW1W120 0068e3f0 BW1M119 01415990
	bool IsAnyActive();
	// BW1W120 0068e430 BW1M119 01415510
	void Draw(LH3DCreature* creature);
};

class PHandFX;

class PSysHandFX
{
public:
	// BW1W120 0068c9d0 BW1M119 01417a90
	static HandFX* CreateHandFX();
	// BW1W120 0068def0 BW1M119 014166a0
	static void CreateTribalPowerColumn(TRIBE_TYPE type, const LHPoint& pos, unsigned long colour);
	// BW1W120 0068de90 BW1M119 01416770
	static float GetPUPulseDuration();
	// BW1W120 0068dea0 BW1M119 014167c0
	static float GetPUPulseDelay();
};

class PHandFX : public PSysHandFX
{
public:
	class Band : public PSysBase
	{
	public:
		Band*         Previous; /* 0x14 */
		Band*         Next;
		LH3DObject*   Object; /* 0x1c */
		float         Angle;  /* 0x20 */
		float         Age;
		float         Delay;
		float         Duration;
		uint8_t       StartAlpha; /* 0x30 */
		uint8_t       EndAlpha;
		unsigned long StartColour; /* 0x34 */
		unsigned long EndColour;
		bool          Attached; /* 0x3c */
		long          Index;    /* 0x40 */
		bool          Finished; /* 0x44 */
		uint8_t       field_0x45;
		bool          Reversed; /* 0x46 */

		// BW1W120 0068cac0 BW1M119 014177e0
		virtual ~Band();

		// BW1W120 0068ca30 BW1M119 014178a0
		Band(LH3DMesh* mesh, long index, float delay, bool attached, float duration, uint8_t start_alpha,
		     uint8_t end_alpha, bool reversed, unsigned long start_colour, unsigned long end_colour);

		// BW1W120 0068d6d0 BW1M119 01416b50
		void Draw(PHandFX* fx, float time, const LHMatrix& hand);
	};

	LH3DMesh*              BandMesh; /* 0x4 */
	PowerSpinRunner*       TribalPowerRing;
	float                  BandScale; /* 0xc */
	float                  field_0x10;
	float                  BandSpinSpeed; /* 0x14 */
	float                  BandHeight;
	float                  BandSpacing;        /* 0x1c */
	uint8_t                ChargeEndAlphaWeak; /* 0x20 */
	uint8_t                ChargeStartAlphaWeak;
	uint8_t                ChargeEndAlphaFull;
	uint8_t                ChargeStartAlphaFull;
	float                  ChargeDurationWeak; /* 0x24 */
	float                  ChargeDurationFull;
	float                  ChargeIntervalWeak; /* 0x2c */
	float                  ChargeIntervalFull;
	uint8_t                TempBandEndAlpha; /* 0x34 */
	uint8_t                TempBandStartAlpha;
	uint8_t                PermBandEndAlpha;
	uint8_t                PermBandStartAlpha;
	float                  BandDuration; /* 0x38 */
	float                  BandStartDistance;
	float                  BandStartScale; /* 0x40 */
	GJDoubleLinkList<Band> PermBands;      /* 0x44 */
	GJDoubleLinkList<Band> Bands;          /* 0x4c */
	float                  HandGlowAmount; /* 0x54 */
	float                  GlowScroll;
	float                  GlowScrollSpeed; /* 0x5c */
	uint8_t                GlowFrameCount;
	LH3DTexture*           GlowTexture; /* 0x64 */
	LH3DMaterial*          GlowMaterial;
	float                  ChargeTimer; /* 0x6c */
	bool                   WasCharging; /* 0x70 */
	bool                   IsCharging;

	// BW1W120 0068d060 BW1M119 014174a0
	virtual void RemoveAllPermBands();
	// BW1W120 0068ce90 BW1M119 01417500
	virtual void DoRemoveFromHandVisual();
	// BW1W120 0068de20 BW1M119 01416800
	virtual void AddSpellToHandVisuals(bool charging);
	// BW1W120 0068dda0 BW1M119 01416960
	virtual void SetPULevel(long level, bool charging);
	// BW1W120 0068dd60 BW1M119 0101e350
	virtual void DrawHandFX();
	// BW1W120 0068ccb0 BW1M119 01417640
	virtual uint32_t GetPULevel();
	// BW1W120 0068df20 BW1M119 01416510
	virtual void StartTribalPowerRing(TRIBE_TYPE tribe);
	// BW1W120 0068dfa0 BW1M119 01416480
	virtual void StopTribalPowerRing();
	// BW1W120 0068dfc0 BW1M119 01416310
	virtual void ReleaseOrCreateTribalPowerRing(TRIBE_TYPE tribe);
	// BW1W120 0068ca10 BW1M119 014179e0
	virtual void Release();

	// BW1W120 0068cb10 BW1M119 01417680
	PHandFX();

	// BW1W120 0068cbc0 BW1M119 inlined
	~PHandFX();

	// BW1W120 0068d0c0 BW1M119 0107cc90
	void Draw(float time);
	// BW1W120 0068cc70 BW1M119 inlined
	void LoadBandMesh();
	// BW1W120 0068ccc0 BW1M119 inlined
	void AddPermBand(float delay);
	// BW1W120 0068cd30 BW1M119 inlined
	void AddTempBand(float delay);
	// BW1W120 0068cda0 BW1M119 inlined
	void AddChargeBand(float fraction);
	// BW1W120 0068d000 BW1M119 inlined
	void RemovePermBand();
};

#endif /* BW1_DECOMP_P_SYS_HAND_FX_INCLUDED_H */
