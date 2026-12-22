#ifndef BW1_DECOMP_P_SYS_RULES_INCLUDED_H
#define BW1_DECOMP_P_SYS_RULES_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */
#include <string>   /* For std::string */

#include <chlasm/AllMeshes.h> /* For enum MESH_LIST, enum ANIM_LIST */

#include <Lionhead/LH3DLib/development/LH3DColor.h>  /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LHPoint.h>    /* For LHPoint */
#include <Lionhead/LH3DLib/development/LHRegionF.h>  /* For LHRegionF */
#include <Lionhead/LH3DLib/development/LightSheet.h> /* For struct LightSheet */

#include "GTPointer.h"            /* For GTPointer */
#include "KPSplineInterpolator.h" /* For KPSplineInterpolator */
#include "PSysBaseModifiers.h"    /* For the rule base classes */
#include "PSysSoundAction.h"      /* For class PSysSoundAction */
#include "PosScaleRotation.h"     /* For class PosScaleRotation */

#include "SimpleSpline.h"

// Forward Declares

class TownCentre;
class AtomCollection;
class AtomCore;
class CollectionAndOwnership;
class Creature;
class DefensiveSphere;
class FloatProvider;
class GameThingWithPos;
class GInterfaceStatus;
class GLightSheet;
class GMagicStormAndTornadoInfo;
class LH3DGJAnimVolFX;
class LH3DObject;
struct LH3DStorm;
struct StormInfo;
class LandscapeVortex;
class MagicFireBall;
class Object;
class ParticleCreator;
class PropertyList;
class RenderParticleGJMeshRotatingUV;
class TEventCondition;
class LightningObjectInfo;
class UR_Lightning_CollectionData;
struct LH3DMaterial;
struct LH3DMesh;
struct LHMatrix;
struct StormInfo;
struct UVCoord;

class RemoveSoundFromAtom : public AppearanceUpdateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		// BW1W120 inlined BW1M119 0142ab00
		virtual ~AtomData() {}

		bool SoundRemoved;

		// BW1W120 0055f6f0 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) { SoundRemoved = false; }

		// BW1W120 0055f720 BW1M119 0142abb0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_REMOVE_SOUND_FROM_ATOM_ATOM_DATA; }
		// BW1W120 0055f730 BW1M119 0142ac00
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00696c70 BW1M119 01424180
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cd7d0 BW1M119 0148b010
		virtual bool32_t Save(GameOSFile& file);
	};

	RemoveSoundFromAtom(PersistentOwner* owner) : AppearanceUpdateRule(owner)
	{
		SoundCondition = NULL;
		FadeStep = 0;
	}

	// BW1W120 006ab4b0 BW1M119 01473ad0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069ddd0 BW1M119 0143edf0
	virtual void ModifyAtomCore(AtomCore* core) const;

	PSysSoundAction  Sound;
	TEventCondition* SoundCondition;
	long             FadeStep;
};
static_assert(sizeof(RemoveSoundFromAtom::AtomData) == 0x24, "Data type is of wrong size");
static_assert(sizeof(RemoveSoundFromAtom) == 0x40, "Data type is of wrong size");

class AddSoundToAtom : public AppearanceUpdateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		bool SoundAdded;

		// BW1W120 0055f670 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) { SoundAdded = false; }

		// BW1W120 0055f6a0 BW1M119 0142ad00
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_ADD_SOUND_TO_ATOM_ATOM_DATA; }
		// BW1W120 0055f6b0 BW1M119 0142ad50
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00696c10 BW1M119 01424220
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cd770 BW1M119 0148b0b0
		virtual bool32_t Save(GameOSFile& file);
	};

	AddSoundToAtom(PersistentOwner* owner) : AppearanceUpdateRule(owner)
	{
		SoundCondition = NULL;
		StopOtherSoundsFirst = false;
		Delay = 0.0f;
		DoCameraShake = false;
		CameraShakeRadius = 100.0f;
		CameraShakeDuration = 2.0f;
	}

	// BW1W120 006ab600 BW1M119 014738e0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069dca0 BW1M119 0143ef80
	virtual void ModifyAtomCore(AtomCore* core) const;

	PSysSoundAction  Sound;
	TEventCondition* SoundCondition;
	bool             StopOtherSoundsFirst;
	uint8_t          field_0x3d;
	uint8_t          field_0x3e;
	uint8_t          field_0x3f;
	float            Delay;
	bool             DoCameraShake;
	uint8_t          field_0x45;
	uint8_t          field_0x46;
	uint8_t          field_0x47;
	float            CameraShakeRadius;
	float            CameraShakeDuration;
};
static_assert(sizeof(AddSoundToAtom::AtomData) == 0x24, "Data type is of wrong size");
static_assert(sizeof(AddSoundToAtom) == 0x50, "Data type is of wrong size");

class StartStopSoundOnCondition : public AppearanceUpdateRule
{
public:
	StartStopSoundOnCondition(PersistentOwner* owner) : AppearanceUpdateRule(owner)
	{
		SoundCondition = NULL;
		FadeStep = 0;
	}

	// BW1W120 006ab7b0 BW1M119 01473730
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069dc40 BW1M119 0143f170
	virtual void ModifyAtomCore(AtomCore* core) const;

	PSysSoundAction  Sound;
	TEventCondition* SoundCondition;
	long             FadeStep;
};
static_assert(sizeof(StartStopSoundOnCondition) == 0x40, "Data type is of wrong size");

class AppearanceRuleFadeOut : public AppearanceUpdateRule
{
public:
	AppearanceRuleFadeOut(PersistentOwner* owner) : AppearanceUpdateRule(owner) { VanishAge = 10.0f; }

	// BW1W120 006ab900 BW1M119 01473600
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a4b80 BW1M119 01435420
	virtual void ModifyAtomCore(AtomCore* core) const;

	float VanishAge;
};
static_assert(sizeof(AppearanceRuleFadeOut) == 0x24, "Data type is of wrong size");

class AR_SetAnimPlay : public AppearanceUpdateRule
{
public:
	AR_SetAnimPlay(PersistentOwner* owner) : AppearanceUpdateRule(owner) {}

	// BW1W120 006ab930 BW1M119 014734d0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069de90 BW1M119 0143eda0
	virtual void ModifyAtomCore(AtomCore* core) const;
};
static_assert(sizeof(AR_SetAnimPlay) == 0x20, "Data type is of wrong size");

class AR_FadeAlpha : public AppearanceUpdateRule
{
public:
	AR_FadeAlpha(PersistentOwner* owner) : AppearanceUpdateRule(owner)
	{
		StartTime = 0.0f;
		StopTime = 5.0f;
		StartAlpha = 0;
		StopAlpha = 255;
	}

	// BW1W120 006ab940 BW1M119 01473360
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a4c40 BW1M119 0103a490
	virtual void ModifyAtomCore(AtomCore* core) const;

	float StartTime;
	float StopTime;
	long  StartAlpha;
	long  StopAlpha;
};
static_assert(sizeof(AR_FadeAlpha) == 0x30, "Data type is of wrong size");

class AR_FadeCollectionAlpha : public AppearanceUpdateRule
{
public:
	AR_FadeCollectionAlpha(PersistentOwner* owner) : AppearanceUpdateRule(owner)
	{
		StartTime = 0.0f;
		StopTime = 5.0f;
		StartAlpha = 0;
		StopAlpha = 255;
		TimesAreAfterCloseDown = false;
		SetAlphaAfterStopTime = false;
	}

	// BW1W120 006ab9b0 BW1M119 014731c0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a4d00 BW1M119 0107c8c0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float   StartTime;
	float   StopTime;
	long    StartAlpha;
	long    StopAlpha;
	bool    TimesAreAfterCloseDown;
	bool    SetAlphaAfterStopTime;
	uint8_t field_0x32;
	uint8_t field_0x33;
};
static_assert(sizeof(AR_FadeCollectionAlpha) == 0x34, "Data type is of wrong size");

class AR_FadeOutOnceConditionTrue : public AppearanceUpdateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		bool  ConditionMet;
		float StartTime;
		float StartAlpha;
		float StartScale;

		// BW1W120 0055f5f0 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier), ConditionMet(false) {}

		// BW1W120 0055f620 BW1M119 0142ae50
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_AR_FADE_OUT_ONCE_CONDITION_TRUE_ATOM_DATA; }
		// BW1W120 0055f630 BW1M119 0142aeb0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00696b00 BW1M119 014242c0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cd660 BW1M119 0148b150
		virtual bool32_t Save(GameOSFile& file);
	};

	AR_FadeOutOnceConditionTrue(PersistentOwner* owner) : AppearanceUpdateRule(owner)
	{
		TimeToFadeOut = 2.0f;
		ConditionStartFadeOut = NULL;
		FadeAlpha = true;
		ShrinkScale = false;
	}

	// BW1W120 006aba40 BW1M119 01473000
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a7cf0 BW1M119 01022300
	virtual void ModifyAtomCore(AtomCore* core) const;

	float            TimeToFadeOut;
	TEventCondition* ConditionStartFadeOut;
	bool             FadeAlpha;
	bool             ShrinkScale;
	uint8_t          field_0x2a;
	uint8_t          field_0x2b;
};
static_assert(sizeof(AR_FadeOutOnceConditionTrue::AtomData) == 0x30, "Data type is of wrong size");
static_assert(sizeof(AR_FadeOutOnceConditionTrue) == 0x2c, "Data type is of wrong size");

class AR_FadeAlphaWithHeightAboveLandscape : public AppearanceUpdateRule
{
public:
	AR_FadeAlphaWithHeightAboveLandscape(PersistentOwner* owner) : AppearanceUpdateRule(owner)
	{
		AlphaAtZero = 255;
		AlphaAtRefHeight = 255;
		RefHeight = 100.0f;
	}

	// BW1W120 006abba0 BW1M119 01472e90
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a4de0 BW1M119 01435160
	virtual void ModifyAtomCore(AtomCore* core) const;

	long  AlphaAtZero;
	long  AlphaAtRefHeight;
	float RefHeight;
};
static_assert(sizeof(AR_FadeAlphaWithHeightAboveLandscape) == 0x2c, "Data type is of wrong size");

class AR_GetColorFromParent : public AppearanceUpdateRule
{
public:
	AR_GetColorFromParent(PersistentOwner* owner) : AppearanceUpdateRule(owner) {}

	// BW1W120 006abc00 BW1M119 01472d60
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069dea0 BW1M119 0143ed20
	virtual void ModifyAtomCore(AtomCore* core) const;
};
static_assert(sizeof(AR_GetColorFromParent) == 0x20, "Data type is of wrong size");

class AppearanceRuleTumble : public AppearanceUpdateRule
{
public:
	AppearanceRuleTumble(PersistentOwner* owner) : AppearanceUpdateRule(owner)
	{
		RestrictMaxRotation = false;
		TumbleSpeed = 0.0f;
		MaxTumbleSpeed = 0.0f;
	}

	// BW1W120 006abc10 BW1M119 01472c00
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a6200 BW1M119 014332b0
	virtual void ModifyAtomCore(AtomCore* core) const;

	bool    RestrictMaxRotation;
	uint8_t field_0x21;
	uint8_t field_0x22;
	uint8_t field_0x23;
	float   TumbleSpeed;
	float   MaxTumbleSpeed;
};
static_assert(sizeof(AppearanceRuleTumble) == 0x2c, "Data type is of wrong size");

class EventAlways : public AtomCollectionModifier
{
public:
	EventAlways(PersistentOwner* owner) : AtomCollectionModifier(owner) {}

	// BW1W120 006abc80 BW1M119 014729a0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069dbb0 BW1M119 0143f260
	virtual void ModifyAtomCore(AtomCore* core) const;
};
static_assert(sizeof(EventAlways) == 0x20, "Data type is of wrong size");

class UR_UpdatePosnFromVelocity : public UpdateRule
{
public:
	UR_UpdatePosnFromVelocity(PersistentOwner* owner) : UpdateRule(owner) {}

	// BW1W120 006abc90 BW1M119 01472870
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a10f0 BW1M119 0143a290
	virtual void ModifyAtomCore(AtomCore* core) const;
};
static_assert(sizeof(UR_UpdatePosnFromVelocity) == 0x20, "Data type is of wrong size");

class UR_Articulate : public UpdateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool FirstUpdate;

		// BW1W120 006855f0 BW1M119 0140a650
		virtual ~CollectionData() {}

		// BW1W120 00685590 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier);
	};

	class AtomData : public BaseAtomModifierData
	{
	public:
		LHPoint Gradient;
		float   AngularSpeed;

		// BW1W120 00685620 BW1M119 0140a510
		virtual ~AtomData() {}

		// BW1W120 006855c0 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier);
	};

	UR_Articulate(PersistentOwner* owner) : UpdateRule(owner)
	{
		K_Spring = 1.0f;
		VelocityDamping = 1.0f;
	}

	// BW1W120 006abca0 BW1M119 01472740
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 00684e60 BW1M119 01407e10
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float K_Spring;
	float VelocityDamping;
};
static_assert(sizeof(UR_Articulate) == 0x28, "Data type is of wrong size");

class UR_Flocking : public UpdateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool    FirstUpdate;
		LHPoint Centre;

		// BW1W120 00560ec0 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier)
			: BaseCollectionModifierData(modifier), FirstUpdate(true), Centre(LHPoint(0.0f, 0.0f, 0.0f))
		{
		}

		// BW1W120 00560ef0 BW1M119 014283e0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_FLOCKING_COLLECTION_DATA; }
		// BW1W120 00560f00 BW1M119 01428430
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 006987d0 BW1M119 01421df0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cf2b0 BW1M119 01488ee0
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 00683470 BW1M119 0140a370
	UR_Flocking(PersistentOwner* owner);

	// BW1W120 006abcd0 BW1M119 01471ff0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 00683580 BW1M119 01409720
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;
	// BW1W120 00684160 BW1M119 014091b0
	void UpdateBanking(AtomCore* atom, const LHPoint& velocity, const LHPoint& acceleration) const;
	// BW1W120 00683520 BW1M119 inlined
	float GetAccnScale(float distance, long accn_type, bool invert) const;
	// BW1W120 006840e0 BW1M119 inlined
	void FaceCamera(AtomCore* atom, const LHPoint& velocity) const;

	// BW1W120 006ac0c0 BW1M119 01472700
	long GetAccnType() { return AccnType; }
	// BW1W120 006ac0d0 BW1M119 014726b0
	void SetAccnType(long type)
	{
		if (type >= 0 && type <= 2)
		{
			AccnType = type;
		}
	}
	// BW1W120 006ac0f0 BW1M119 01472670
	long GetNeighbourAccnType() { return NeighbourAccnType; }
	// BW1W120 006ac100 BW1M119 01472610
	void SetNeighbourAccnType(long type)
	{
		if (type >= 0 && type <= 2)
		{
			NeighbourAccnType = type;
		}
	}
	// BW1W120 006ac120 BW1M119 014725d0
	long GetIdealVelAccnType() { return IdealVelAccnType; }
	// BW1W120 006ac130 BW1M119 01472570
	void SetIdealVelAccnType(long type)
	{
		if (type >= 0 && type <= 2)
		{
			IdealVelAccnType = type;
		}
	}

	float          K_VelocityMatching;
	float          K_CentralAttraction;
	float          K_NeighbourAccn;
	float          K_NeighbourAvoidance;
	float          K_Damping;
	float          K_FlockDamping;
	float          K_IdealVel;
	float          F_MaxAccn;
	float          F_MaxVel;
	float          GravityForBanking;
	float          ReducePitchBy;
	float          ScaleModifier;
	long           AccnType;
	long           NeighbourAccnType;
	long           IdealVelAccnType;
	bool           F_InvertAccnIdealVel;
	bool           F_InvertAccn;
	bool           SpriteRotation;
	bool           NeighbourAccnInvert;
	FloatProvider* LocalScaleFP;
};
static_assert(sizeof(UR_Flocking::CollectionData) == 0x30, "Data type is of wrong size");
static_assert(sizeof(UR_Flocking) == 0x64, "Data type is of wrong size");

class UR_RingSpin : public UpdateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool FirstUpdate;

		// BW1W120 006879d0 BW1M119 0140d270
		virtual ~CollectionData() {}

		// BW1W120 006879a0 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier);
	};

	UR_RingSpin(PersistentOwner* owner) : UpdateRule(owner)
	{
		AngularVelocity = 0.1f;
		PercentToUse = 100.0f;
		NRevols = 1;
	}

	// BW1W120 006ac150 BW1M119 01471e90
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 00687660 BW1M119 0140aa10
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float AngularVelocity;
	float PercentToUse;
	long  NRevols;
};
static_assert(sizeof(UR_RingSpin) == 0x2c, "Data type is of wrong size");

class UpdateRuleGravity : public UpdateRule
{
public:
	UpdateRuleGravity(PersistentOwner* owner) : UpdateRule(owner)
	{
		Gravity = 10.0f;
		MaxSpeed = 100.0f;
		UseDamping = false;
		Damping = 0.0f;
		UseWind = false;
		DisableDampingForNonHuman = false;
		DisableWindForNonHuman = false;
		WindMagnification = 100.0f;
	}

	// BW1W120 006ac1b0 BW1M119 01471b90
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a1410 BW1M119 010520c0
	virtual void ModifyAtomCore(AtomCore* core) const;

	// BW1W120 006ac380 BW1M119 01471e50
	float GetGravity() const { return Gravity; }
	// BW1W120 006ac390 BW1M119 01471e10
	void SetGravity(float gravity) { Gravity = gravity; }

	float MaxSpeed;
	float Gravity;
	float Damping;
	float WindMagnification;
	bool  UseDamping;
	bool  UseWind;
	bool  DisableWindForNonHuman;
	bool  DisableDampingForNonHuman;
};
static_assert(sizeof(UpdateRuleGravity) == 0x34, "Data type is of wrong size");

#define UPDATE_RULE_GRAVITY_WIND_SCALE 0.1f
#define UPDATE_RULE_GRAVITY_MIN_SLIDE  0.0001f

class UpdateRuleGravityWithFloor : public UpdateRuleGravity
{
public:
	class AtomDataRipple : public BaseAtomModifierData
	{
	public:
		LHPoint RippleCentre;

		// BW1W120 0055f7e0 BW1M119 inlined
		AtomDataRipple(const AtomCollectionModifier* modifier)
			: BaseAtomModifierData(modifier), RippleCentre(LHPoint(0.0f, 0.0f, 0.0f))
		{
		}

		// BW1W120 0055f810 BW1M119 0142aa40
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UPDATE_RULE_GRAVITY_WITH_FLOOR_ATOM_DATA_RIPPLE; }
		// BW1W120 0055f820 BW1M119 0142aaa0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00696cd0 BW1M119 014240d0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cd830 BW1M119 0148af60
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 006a1510 BW1M119 01439ea0
	UpdateRuleGravityWithFloor(PersistentOwner* owner);

	// BW1W120 006ac3a0 BW1M119 014717c0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a1880 BW1M119 010799c0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	// BW1W120 006a1630 BW1M119 01439b60
	void CreateImpactSound(AtomCore* core, const LHPoint& pos, float speed) const;
	// BW1W120 006a1fa0 BW1M119 014398b0
	static void DoAnyShieldDeflections(AtomCore* core, const LHPoint& previous_pos);

	float            DampingHorozontalBounce;
	float            DampingVerticalBounce;
	float            GroundDrag;
	float            RippleSpacing;
	PSysSoundAction  ImpactSound;
	TEventCondition* ImpactSoundCondition;
	float            ImpactSpeedSmall;
	float            ImpactSpeedMedium;
	float            ImpactSpeedLarge;
	long             MinAlphaForImpactSoundOrRipple;
	bool             UseSurfaceForBounce;
	bool             MakeRipples;
	bool             CheckShieldDeflections;
	uint8_t          field_0x73;
};
static_assert(sizeof(UpdateRuleGravityWithFloor::AtomDataRipple) == 0x2c, "Data type is of wrong size");
static_assert(sizeof(UpdateRuleGravityWithFloor) == 0x74, "Data type is of wrong size");

class UR_OrientWithVelocity : public UpdateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		LHPoint SmoothedVelocity;
		float   SpinAngle;
		bool    FirstUpdate;

		// BW1W120 005604e0 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) { FirstUpdate = true; }

		// BW1W120 00560510 BW1M119 01429990
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_ORIENT_WITH_VELOCITY_ATOM_DATA; }
		// BW1W120 00560520 BW1M119 014299e0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00697520 BW1M119 014235d0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006ce090 BW1M119 0148a480
		virtual bool32_t Save(GameOSFile& file);
	};

	UR_OrientWithVelocity(PersistentOwner* owner) : UpdateRule(owner)
	{
		SmoothFactor = 0.8f;
		AlignAxis = 0;
		SpinSpeed = 0.5f;
		ProportionDefault = 0.0f;
	}

	// BW1W120 006ac5a0 BW1M119 01471640
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a21d0 BW1M119 014390c0
	virtual void ModifyAtomCore(AtomCore* core) const;

	float SmoothFactor;
	long  AlignAxis;
	float SpinSpeed;
	float ProportionDefault;
};
static_assert(sizeof(UR_OrientWithVelocity::AtomData) == 0x34, "Data type is of wrong size");
static_assert(sizeof(UR_OrientWithVelocity) == 0x30, "Data type is of wrong size");

class UR_OrientSpriteWithVelocity : public UpdateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		bool                                 FirstUpdate;
		GJLowPassFilterVariableStep<LHPoint> Velocity;

		// BW1W120 00560dc0 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) { FirstUpdate = true; }

		// BW1W120 00560df0 BW1M119 0142b060
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_ORIENT_SPRITE_WITH_VELOCITY_ATOM_DATA; }
		// BW1W120 00560e00 BW1M119 0142b0c0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00696940 BW1M119 014244c0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cd4a0 BW1M119 0148b340
		virtual bool32_t Save(GameOSFile& file);
	};

	UR_OrientSpriteWithVelocity(PersistentOwner* owner) : UpdateRule(owner)
	{
		SmoothFactor = 0.8f;
		ProportionDefault = 0.0f;
	}

	// BW1W120 006ac610 BW1M119 014714f0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069a790 BW1M119 0142dcc0
	virtual void ModifyAtomCore(AtomCore* core) const;

	float SmoothFactor;
	float ProportionDefault;
};
static_assert(sizeof(UR_OrientSpriteWithVelocity::AtomData) == 0x38, "Data type is of wrong size");
static_assert(sizeof(UR_OrientSpriteWithVelocity) == 0x28, "Data type is of wrong size");

class UR_OrientSpriteWithRandomAngle : public UpdateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		bool  FirstUpdate;
		float Angle;

		// BW1W120 00560460 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier)
		{
			FirstUpdate = true;
			Angle = 0.0f;
		}

		// BW1W120 00560490 BW1M119 01429ef0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_ORIENT_SPRITE_WITH_RANDOM_ANGLE_ATOM_DATA; }
		// BW1W120 005604a0 BW1M119 01429f50
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 006972a0 BW1M119 014238b0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cde10 BW1M119 0148a760
		virtual bool32_t Save(GameOSFile& file);
	};

	UR_OrientSpriteWithRandomAngle(PersistentOwner* owner) : UpdateRule(owner)
	{
		RandomAngle = 1.5707964f;
		DefaultAngle = -1.5707964f;
	}

	// BW1W120 006ac660 BW1M119 01471390
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a2100 BW1M119 01439720
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float RandomAngle;
	float DefaultAngle;
};
static_assert(sizeof(UR_OrientSpriteWithRandomAngle::AtomData) == 0x28, "Data type is of wrong size");
static_assert(sizeof(UR_OrientSpriteWithRandomAngle) == 0x28, "Data type is of wrong size");

class UR_GustyWind : public UpdateRule
{
public:
	UR_GustyWind(PersistentOwner* owner) : UpdateRule(owner)
	{
		NoiseFreq = 1.0f;
		WindSpeed = 1.0f;
		Damping = 0.1f;
		SimWind = false;
	}

	// BW1W120 006ac6b0 BW1M119 01471220
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a7500 BW1M119 01051e80
	virtual void ModifyAtomCore(AtomCore* core) const;

	float   NoiseFreq;
	float   WindSpeed;
	float   Damping;
	bool    SimWind;
	uint8_t field_0x2d;
	uint8_t field_0x2e;
	uint8_t field_0x2f;
};
static_assert(sizeof(UR_GustyWind) == 0x30, "Data type is of wrong size");

class SetInitialRandomOrientations : public UpdateRule
{
public:
	SetInitialRandomOrientations(PersistentOwner* owner) : UpdateRule(owner) {}

	// BW1W120 006ac720 BW1M119 014710e0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006c0e70 BW1M119 014752c0
	virtual void DeleteReference(AtomCollection* collection) const { ReferenceCount--; }
	// BW1W120 0069f540 BW1M119 0143ce30
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;
};
static_assert(sizeof(SetInitialRandomOrientations) == 0x20, "Data type is of wrong size");

class ForceLandscapeHeight : public UpdateRule
{
public:
	ForceLandscapeHeight(PersistentOwner* owner) : UpdateRule(owner) {}

	// BW1W120 006ac730 BW1M119 01470fb0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a2810 BW1M119 01438a70
	virtual void ModifyAtomCore(AtomCore* core) const;
};
static_assert(sizeof(ForceLandscapeHeight) == 0x20, "Data type is of wrong size");

class UpdateRuleRotatePrincipalAxis : public UpdateRule
{
public:
	UpdateRuleRotatePrincipalAxis(PersistentOwner* owner) : UpdateRule(owner)
	{
		AngularVel = 0.0f;
		Axis = 1;
	}

	// BW1W120 006ac740 BW1M119 01470ce0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a1150 BW1M119 01035100
	virtual void ModifyAtomCore(AtomCore* core) const;

	// BW1W120 006ac890 BW1M119 01470f60
	long GetAxis() { return Axis; }
	// BW1W120 006ac8a0 BW1M119 01470f00
	void SetAxis(long axis)
	{
		if (axis >= 0 && axis <= 2)
		{
			Axis = axis;
		}
	}

	long  Axis;
	float AngularVel;
};
static_assert(sizeof(UpdateRuleRotatePrincipalAxis) == 0x28, "Data type is of wrong size");

class FollowOrigin : public UpdateRule
{
public:
	FollowOrigin(PersistentOwner* owner) : UpdateRule(owner) {}

	// BW1W120 006ac8c0 BW1M119 01470bb0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a27e0 BW1M119 01438b60
	virtual void ModifyAtomCore(AtomCore* core) const;
};
static_assert(sizeof(FollowOrigin) == 0x20, "Data type is of wrong size");

class SetScale : public UpdateRule
{
public:
	SetScale(PersistentOwner* owner) : UpdateRule(owner) { Scale = NULL; }

	// BW1W120 006ac8d0 BW1M119 01470a40
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a2700 BW1M119 0101ba90
	virtual void ModifyAtomCore(AtomCore* core) const;

	FloatProvider* Scale;
};
static_assert(sizeof(SetScale) == 0x24, "Data type is of wrong size");

class SetCollectionAlpha : public AppearanceUpdateRule
{
public:
	SetCollectionAlpha(PersistentOwner* owner) : AppearanceUpdateRule(owner) { Alpha = NULL; }

	// BW1W120 006aca00 BW1M119 014708c0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a2720 BW1M119 01438ca0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	FloatProvider* Alpha;
};
static_assert(sizeof(SetCollectionAlpha) == 0x24, "Data type is of wrong size");

class SetAtomAlpha : public AppearanceUpdateRule
{
public:
	SetAtomAlpha(PersistentOwner* owner) : AppearanceUpdateRule(owner) { Alpha = NULL; }

	// BW1W120 006acb30 BW1M119 01470740
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a2780 BW1M119 01438bf0
	virtual void ModifyAtomCore(AtomCore* core) const;

	FloatProvider* Alpha;
};
static_assert(sizeof(SetAtomAlpha) == 0x24, "Data type is of wrong size");

class SetPSysCloseDown : public AtomCollectionModifier
{
public:
	SetPSysCloseDown(PersistentOwner* owner) : AtomCollectionModifier(owner) {}

	// BW1W120 006acc60 BW1M119 01470610
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a26d0 BW1M119 01438e20
	virtual void ModifyAtomCore(AtomCore* core) const;
};
static_assert(sizeof(SetPSysCloseDown) == 0x20, "Data type is of wrong size");

class SetAtomHasBeenDeflected : public AtomCollectionModifier
{
public:
	SetAtomHasBeenDeflected(PersistentOwner* owner) : AtomCollectionModifier(owner) {}

	// BW1W120 006acc70 BW1M119 014704e0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a26c0 BW1M119 01438e90
	virtual void ModifyAtomCore(AtomCore* core) const;
};
static_assert(sizeof(SetAtomHasBeenDeflected) == 0x20, "Data type is of wrong size");

class ForceConstantAltitude : public UpdateRule
{
public:
	ForceConstantAltitude(PersistentOwner* owner) : UpdateRule(owner) { Altitude = 0.0f; }

	// BW1W120 006acc80 BW1M119 014703b0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a28a0 BW1M119 014389c0
	virtual void ModifyAtomCore(AtomCore* core) const;

	float Altitude;
};
static_assert(sizeof(ForceConstantAltitude) == 0x24, "Data type is of wrong size");

class ForceConstantHeight : public UpdateRule
{
public:
	ForceConstantHeight(PersistentOwner* owner) : UpdateRule(owner) { Height = 10.0f; }

	// BW1W120 006accb0 BW1M119 01470280
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a28f0 BW1M119 014388c0
	virtual void ModifyAtomCore(AtomCore* core) const;

	float Height;
};
static_assert(sizeof(ForceConstantHeight) == 0x24, "Data type is of wrong size");

class ForceMinimumHeight : public UpdateRule
{
public:
	ForceMinimumHeight(PersistentOwner* owner) : UpdateRule(owner) { MinHeight = 10.0f; }

	// BW1W120 006acce0 BW1M119 01470150
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a2980 BW1M119 014387b0
	virtual void ModifyAtomCore(AtomCore* core) const;

	float MinHeight;
};
static_assert(sizeof(ForceMinimumHeight) == 0x24, "Data type is of wrong size");

class UR_CloudMoverNew : public UpdateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool FirstUpdate;

		// BW1W120 00560c10 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier)
		{
			FirstUpdate = true;
		}

		// BW1W120 00560c40 BW1M119 014292c0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_CLOUD_MOVER_NEW_COLLECTION_DATA; }
		// BW1W120 00560c50 BW1M119 01429310
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00697c20 BW1M119 01422900
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006ce710 BW1M119 014899f0
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 006d4150 BW1M119 01491ef0
	UR_CloudMoverNew(PersistentOwner* owner);

	// BW1W120 006acd10 BW1M119 0146fff0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006d41c0 BW1M119 014919a0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float DelayBeforeMove;
	float WindDamping;
	float WindMagnification;
};
static_assert(sizeof(UR_CloudMoverNew::CollectionData) == 0x24, "Data type is of wrong size");
static_assert(sizeof(UR_CloudMoverNew) == 0x2c, "Data type is of wrong size");

#define CLOUD_MOVER_MIN_CLIMB         0.0001f
#define CLOUD_GATHER_FORM_TIME        10.0f
#define CLOUD_GATHER_NUM_LAND_SAMPLES 9.0f
#define CLOUD_GATHER_STORM_TIME       1.0e9f
#define CLOUD_GATHER_MIN_RAIN         100

class UR_CloudGather : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		float           NumToEmit;
		long            NumEmitted;
		bool            FirstUpdate;
		float           EmitRate;
		float           NextLightningTime;
		float           LightningEndTime;
		float           SpinDirection;
		AtomCollection* LightningCollection;
		AtomCore*       LightningAtom;
		bool            LightningDetached;
		bool            LightningEnabled;
		bool            RainEnabled;
		bool            StormEnabled;
		LHPoint         Heading;
		LH3DStorm*      Storm;

		// BW1W120 00560af0 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier)
			: BaseCollectionModifierData(modifier), NumToEmit(0), NumEmitted(0), EmitRate(0), NextLightningTime(0),
			  LightningEndTime(0), LightningCollection(NULL), LightningAtom(NULL), LightningDetached(false),
			  LightningEnabled(false), RainEnabled(false), Storm(NULL)
		{
			SpinDirection = 1.0f;
			FirstUpdate = true;
		}

		// BW1W120 00560b40 BW1M119 01427ea0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_CLOUD_GATHER_COLLECTION_DATA; }
		// BW1W120 00560b50 BW1M119 01427ef0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 006d4900 BW1M119 014916e0
		virtual ~CollectionData();
		// BW1W120 006d4950 BW1M119 inlined
		void KillStorm();
		// BW1W120 00698b30 BW1M119 01421a70
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cf610 BW1M119 01488b60
		virtual bool32_t Save(GameOSFile& file);
	};

	class AtomData : public BaseAtomModifierData
	{
	public:
		float Radius;
		float Theta;
		float UnusedSavedValue;
		bool  SpecActive;
		float SpecStartAge;
		float HeightOffset;

		// BW1W120 00560b60 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier)
			: BaseAtomModifierData(modifier), Radius(0), Theta(0), UnusedSavedValue(0), SpecActive(false),
			  HeightOffset(0)
		{
		}

		// BW1W120 00560ba0 BW1M119 01427e00
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_CLOUD_GATHER_ATOM_DATA; }
		// BW1W120 00560bb0 BW1M119 01427e50
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00698da0 BW1M119 01421990
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cf870 BW1M119 01488a80
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 006d4700 BW1M119 014917f0
	UR_CloudGather(PersistentOwner* owner);

	// BW1W120 006acd70 BW1M119 0146f940
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006d4880 BW1M119 inlined
	void InitAtom(AtomCore* core, AtomData* data, const LHPoint& centre) const;
	// BW1W120 006d4970 BW1M119 inlined
	void CreateAllAtoms(AtomCollection* collection, CollectionData* data, const LHPoint& centre) const;
	// BW1W120 006d56f0 BW1M119 inlined
	GMagicStormAndTornadoInfo* GetMagicInfo(AtomCollection* collection) const;
	// BW1W120 006d5730 BW1M119 01490170
	void FillStormInfo(StormInfo* info, AtomCollection* collection, CollectionData* data, const LHPoint& centre) const;
	// BW1W120 006d5950 BW1M119 inlined
	void UpdateStormInfo(StormInfo* info, AtomCollection* collection, CollectionData* data,
	                     const LHPoint& centre) const;
	// BW1W120 006d4a70 BW1M119 01490460
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float           MaxRadius;
	long            NumAtoms;
	float           MaxAngularSpeed;
	float           TimeToForm;
	float           FracToMaxSize;
	long            MaxColor;
	long            MinColor;
	float           MinScaleFactor;
	float           MaxScaleFactor;
	long            MinAlpha;
	long            MaxAlpha;
	long            LightningGroup;
	float           SpecLife;
	float           LightningLife;
	float           LightningDelay;
	float           SwitchLife;
	float           HeightVaryAmount;
	float           CloudRatioMaxCollection;
	float           CollectionRadiusInitialScale;
	float           MaxCloudRatio;
	float           MinCloudRatio;
	bool            CreateAllAtOnce;
	uint8_t         field_0x81;
	uint8_t         field_0x82;
	uint8_t         field_0x83;
	long            TornadoGroup;
	float           WindMaxSpeed;
	float           WindMinSpeed;
	float           MagnitudeForWindMaxSpeed;
	float           MagnitudeForWindMinSpeed;
	FloatProvider*  RadiusFloatProvider;
	FloatProvider*  ScaleFloatProvider;
	FloatProvider*  CloudHeight;
	PSysSoundAction SoundLightning;
	float           MaxRadiusSmallSound;
	float           MaxRadiusMediumSound;
};
static_assert(sizeof(UR_CloudGather::CollectionData) == 0x58, "Data type is of wrong size");
static_assert(sizeof(UR_CloudGather::AtomData) == 0x38, "Data type is of wrong size");
static_assert(sizeof(UR_CloudGather) == 0xc4, "Data type is of wrong size");

#define VORTEX_ATTRACT_THETA_SPEED_SCALE 30.0f
#define VORTEX_ATTRACT_OBJECT_IMPORTANCE 10.0f

class UR_VortexAttract : public AtomCreateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		float            StartHeight;
		LHPoint          Centre;
		bool             Indestructible;
		bool             WasPaper;
		bool             WasDisappearing;
		float            Importance;
		LandscapeVortex* OutVortex;

		// BW1W120 00560c90 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier)
			: BaseAtomModifierData(modifier), StartHeight(0), Indestructible(false), WasPaper(false), OutVortex(NULL)
		{
			Centre = LHPoint(0.0f, 0.0f, 0.0f);
			WasDisappearing = true;
			Importance = 1.0f;
		}

		// BW1W120 00560cf0 BW1M119 01428720
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_VORTEX_ATTRACT_ATOM_DATA; }
		// BW1W120 00560d00 BW1M119 01428770
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00698350 BW1M119 01422200
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cee70 BW1M119 01489300
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 006d3910 BW1M119 014929d0
	UR_VortexAttract(PersistentOwner* owner);

	// BW1W120 006ad310 BW1M119 0146f5c0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006d39c0 BW1M119 01491fa0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float RadialSpeed;
	float ThetaSpeed;
	float DeletionRadius;
	float MinRadius;
	float BlendTime;
	float BlendTimeVel;
	float YParam_YOffset;
	float YParam_RZeroHeight;
	float EjectionStrength;
};
static_assert(sizeof(UR_VortexAttract::AtomData) == 0x3c, "Data type is of wrong size");
static_assert(sizeof(UR_VortexAttract) == 0x50, "Data type is of wrong size");

class UR_StormCast : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		// BW1W120 006d5fa0 BW1M119 01495710
		virtual ~CollectionData() {}

		// BW1W120 006d5f40 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier)
		{
			FirstUpdate = true;
		}

		bool    FirstUpdate;
		LHPoint Origin;
		LHPoint Velocity;
		float   Radius;
	};

	class AtomData : public BaseAtomModifierData
	{
	public:
		// BW1W120 006d5fd0 BW1M119 01495670
		virtual ~AtomData() {}

		// BW1W120 006d5f70 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier)
			: BaseAtomModifierData(modifier), Theta(0), ThetaDotScale(0), RadiusScale(0)
		{
		}

		float Theta;
		float ThetaDotScale;
		float RadiusScale;
	};

	UR_StormCast(PersistentOwner* owner) : AtomCreateRule(owner)
	{
		Flags ^= 4;
		NumAtoms = 30;
		MaxRadius = 1.0f;
		RadiusDot = 2.0f;
		MinRadius = 0.2f;
		ThetaDotMinRadius = 1.0f;
		ThetaDotMaxRadius = 1.0f;
		InitHeight = 5.0f;
		ThetaDotSpread = 0.5f;
		InitScaleSpread = 0.5f;
		InitRadiusSpread = 0.7f;
		DispersalAge = 6.0f;
		AccnStartTime = 1.0f;
		AccnEndTime = 4.0f;
		FadeOutTime = 2.0f;
		MaxSpeed = 20.0f;
	}

	// BW1W120 006ad3e0 BW1M119 0146f190
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006d59b0 BW1M119 0148fa30
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	long  NumAtoms;
	float MaxRadius;
	float MinRadius;
	float ThetaDotMinRadius;
	float ThetaDotMaxRadius;
	float RadiusDot;
	float InitHeight;
	float ThetaDotSpread;
	float InitScaleSpread;
	float InitRadiusSpread;
	float DispersalAge;
	float AccnStartTime;
	float AccnEndTime;
	float FadeOutTime;
	float MaxSpeed;
};
static_assert(sizeof(UR_StormCast) == 0x68, "Data type is of wrong size");

class UR_Tornado : public AtomCreateRule
{
public:
	class FlyingCollectionData : public BaseCollectionModifierData
	{
	public:
		float NumEmitted;
		float EmitTime;

		// BW1W120 005609a0 BW1M119 inlined
		FlyingCollectionData(const AtomCollectionModifier* modifier)
			: BaseCollectionModifierData(modifier), NumEmitted(0), EmitTime(0)
		{
		}

		// BW1W120 005609d0 BW1M119 01427b60
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_TORNADO_DEBRIS_COLLECTION_DATA; }
		// BW1W120 005609e0 BW1M119 01427bb0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00698fc0 BW1M119 01421830
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cfaa0 BW1M119 01488920
		virtual bool32_t Save(GameOSFile& file);
	};

	class FlyingAtomData : public BaseAtomModifierData
	{
	public:
		long  State;
		float TargetHeight;
		float ThetaDotScale;

		// BW1W120 005609f0 BW1M119 inlined
		FlyingAtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier)
		{
			State = 2;
			TargetHeight = 0.0f;
			ThetaDotScale = 0.0f;
		}

		// BW1W120 00560a20 BW1M119 01427960
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_TORNADO_FLYING_ATOM_DATA; }
		// BW1W120 00560a30 BW1M119 014279b0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00699070 BW1M119 01421770
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cfb50 BW1M119 01488860
		virtual bool32_t Save(GameOSFile& file);
	};

	class DebrisCollectionData : public BaseCollectionModifierData
	{
	public:
		float NumEmitted;
		float EmitTime;

		// BW1W120 00560950 BW1M119 inlined
		DebrisCollectionData(const AtomCollectionModifier* modifier)
			: BaseCollectionModifierData(modifier), NumEmitted(0), EmitTime(0)
		{
		}

		// BW1W120 00560980 BW1M119 01427cb0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_TORNADO_DEBRIS_COLLECTION_DATA; }
		// BW1W120 00560990 BW1M119 01427d00
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00698f10 BW1M119 014218e0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cf9f0 BW1M119 014889d0
		virtual bool32_t Save(GameOSFile& file);
	};

	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool    FirstUpdate;
		LHPoint Point0;
		LHPoint Point1;
		LHPoint Point2;
		LHPoint Point3;
		LHPoint Point4;
		float   Scale0;
		float   Scale1;
		uint8_t Flag0;
		float   Scale2;
		bool    Flag1;

		// BW1W120 005608a0 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier)
		{
			Point0 = Point1 = Point2 = Point3 = Point4 = LHPoint(0.0f, 0.0f, 0.0f);
			Scale0 = 1.0f;
			Scale1 = 1.0f;
			Flag0 = 0;
			Scale2 = 1.0f;
			Flag1 = false;
			FirstUpdate = true;
		}

		// BW1W120 00560930 BW1M119 014278c0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_TORNADO_COLLECTION_DATA; }
		// BW1W120 00560940 BW1M119 01427910
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 006d18a0 BW1M119 014953b0
		virtual ~CollectionData();
		// BW1W120 00699150 BW1M119 014215a0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cfc40 BW1M119 01488690
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 006d1680 BW1M119 01495460
	UR_Tornado(PersistentOwner* owner);

	// BW1W120 006ad550 BW1M119 0146e820
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006d18b0 BW1M119 01494eb0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	// BW1W120 006d1ad0 BW1M119 01494a70
	void InitFlyingAtoms(AtomCollection* collection) const;
	// BW1W120 006d1c40 BW1M119 inlined
	void InitFlyingAtomData(AtomCore* core, FlyingAtomData* data) const;
	// BW1W120 006d1c60 BW1M119 01494540
	// BW1WCI 006e68f0 BW1MCI119 014c11a0
	void UpdateBaseAndTopPoints() const;
	// BW1W120 006d2140 BW1M119 inlined
	bool CanPickUpObject(Object* object) const;
	// BW1W120 006d21b0 BW1M119 01493d70
	// BW1WCI 006e6e40 BW1MCI119 014c09d0
	void UpdateGameObjectSearch(AtomCollection* collection) const;
	// BW1W120 006d2700 BW1M119 inlined
	float GetMeshThetaDot() const;
	// BW1W120 006d2710 BW1M119 inlined
	float GetThetaDotAtHeight(FlyingAtomData* data, float height, float distance_outside_funnel) const;
	// BW1W120 006d2790 BW1M119 inlined
	float GetRadiusAtHeight(float height) const;
	// BW1W120 006d2910 BW1M119 inlined
	void GetCentrePointAtHeight(float height, LHPoint* point) const;
	// BW1W120 006d27e0 BW1M119 inlined
	void GetVelocityAtHeight(float height, LHPoint* velocity) const;
	// BW1W120 006d2860 BW1M119 inlined
	float GetScaleAtHeight(float height) const;
	// BW1W120 006d28b0 BW1M119 inlined
	float GetRadialSpeed(float radius, float distance, float time_step) const;
	// BW1W120 006d28e0 BW1M119 inlined
	float GetHeightAcceleration(FlyingAtomData* data, float y, float stiffness) const;
	// BW1W120 006d2a30 BW1M119 inlined
	void fn_006D2A30(AtomCollection* collection) const;
	// BW1W120 006d2a40 BW1M119 inlined
	void UpdateMeshAtoms(AtomCollection* collection) const;
	// BW1W120 006d2af0 BW1M119 01493930
	// BW1WCI 006e7780 BW1MCI119 014c0590
	void UpdateDebrisAtoms(AtomCollection* collection) const;
	// BW1W120 006d31f0 BW1M119 01492ad0
	// BW1WCI 006e7e80 BW1MCI119 014bf730
	void UpdateFlyingAtoms(AtomCollection* collection) const;
	// BW1W120 006d2e70 BW1M119 01493440
	// BW1WCI 006e7b00 BW1MCI119 014c00a0
	void CreatePretendObjects(AtomCollection* collection) const;

	float            TopHeight;
	long             WiggleCount;
	float            WiggleAmplitude;
	float            FadeOutTime;
	float            FadeInTime;
	float            BaseRadius;
	float            TopRadius;
	float            BaseScale;
	float            TopScale;
	float            BaseThetaDot;
	float            TopThetaDot;
	float            MeshThetaDot;
	float            HeightStiffnessState1;
	float            HeightStiffnessState0;
	mutable float    ThetaBias;
	float            FunnelBendParameter;
	float            PauseBeforeAffectsGameObjects;
	float            MaxSearchDistance;
	float            MaxSearchDistanceWhenNoTargets;
	float            LocalSearchDistance;
	float            TopMoveFreq;
	float            TopMoveAmp;
	bool             UseTornadoStrength;
	uint8_t          field_0x85;
	uint8_t          field_0x86;
	uint8_t          field_0x87;
	long             NumAtomsToCreate;
	long             GroupFlying;
	long             GroupDebris;
	long             GroupMesh;
	long             GroupToMoveToOnceDone;
	long             GroupToMoveToOnCloseDown;
	bool             ShowVelocityField;
	uint8_t          field_0xa1;
	uint8_t          field_0xa2;
	uint8_t          field_0xa3;
	float            K1_Accn;
	float            ScaleWhipUp;
	FloatProvider*   TornadoScaleFloatProvider;
	float            DelayBeforeMove;
	float            Damping;
	float            DebrisRadius;
	float            DebrisHeight;
	float            DebrisSpeed;
	float            DebrisEmitRate;
	float            DebrisSpreadAngle;
	float            PretendRadius;
	float            PretendHeight;
	float            PretendSpeed;
	float            PretendEmitRate;
	float            PretendSpreadAngle;
	float            PretendGravity;
	float            PretendBlendTime;
	float            ResourceAmountRemoveMin;
	float            ResourceAmountRemoveMax;
	ParticleCreator* SpriteCreator;
	ParticleCreator* DebrisSpriteCreator;
	ParticleCreator* PretendObjectCreatorSmall;
	ParticleCreator* PretendObjectCreatorMedium;
	ParticleCreator* PretendObjectCreatorLarge;
	PSysSoundAction  SoundTornado;
};
static_assert(sizeof(UR_Tornado::CollectionData) == 0x74, "Data type is of wrong size");
static_assert(sizeof(UR_Tornado::DebrisCollectionData) == 0x28, "Data type is of wrong size");
static_assert(sizeof(UR_Tornado::FlyingCollectionData) == 0x28, "Data type is of wrong size");
static_assert(sizeof(UR_Tornado::FlyingAtomData) == 0x2c, "Data type is of wrong size");
static_assert(sizeof(UR_Tornado) == 0x11c, "Data type is of wrong size");

#define TORNADO_GAME_OBJECT_SEARCH_TURNS 3
#define TORNADO_MAX_DEBRIS_ATOMS         50
#define TORNADO_PRETEND_MIN_ALPHA        250
#define TORNADO_MIN_ATOM_SCALE           0.0001f
#define TORNADO_MIN_TRIBAL_POWER_SCALE   1.0f
#define TORNADO_MAX_TRIBAL_POWER_SCALE   5.0f

class UR_ChangeScale : public UpdateRule
{
public:
	UR_ChangeScale(PersistentOwner* owner) : UpdateRule(owner)
	{
		StartTime = 0.0f;
		StopTime = 5.0f;
		StartScale = 1.0f;
		StopScale = 1.0f;
	}

	// BW1W120 006addf0 BW1M119 0146e6a0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a4ee0 BW1M119 0103a1c0
	virtual void ModifyAtomCore(AtomCore* core) const;

	float StartTime;
	float StopTime;
	float StartScale;
	float StopScale;
};
static_assert(sizeof(UR_ChangeScale) == 0x30, "Data type is of wrong size");

class UR_ChangeScaleXYZ : public UpdateRule
{
public:
	UR_ChangeScaleXYZ(PersistentOwner* owner) : UpdateRule(owner)
	{
		StartTime = 0.0f;
		StopTime = 5.0f;
		StartScaleXZ = 1.0f;
		StopScaleXZ = 1.0f;
		StartScaleY = 1.0f;
		StopScaleY = 1.0f;
	}

	// BW1W120 006ade60 BW1M119 0146e4f0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a5240 BW1M119 01434c60
	virtual void ModifyAtomCore(AtomCore* core) const;

	float StartTime;
	float StopTime;
	float StartScaleXZ;
	float StopScaleXZ;
	float StartScaleY;
	float StopScaleY;
};
static_assert(sizeof(UR_ChangeScaleXYZ) == 0x38, "Data type is of wrong size");

class UR_ChangeStretchHeight : public UpdateRule
{
public:
	UR_ChangeStretchHeight(PersistentOwner* owner) : UpdateRule(owner)
	{
		StartTime = 0.0f;
		StopTime = 5.0f;
		StartStretch = 1.0f;
		StopStretch = 1.0f;
	}

	// BW1W120 006adf00 BW1M119 0146e370
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a51d0 BW1M119 01434dc0
	virtual void ModifyAtomCore(AtomCore* core) const;

	float StartTime;
	float StopTime;
	float StartStretch;
	float StopStretch;
};
static_assert(sizeof(UR_ChangeStretchHeight) == 0x30, "Data type is of wrong size");

class UR_KPStretchHeight : public UpdateRule
{
public:
	// BW1W120 006a4f50 BW1M119 01434f80
	UR_KPStretchHeight(PersistentOwner* owner);

	// BW1W120 006adf70 BW1M119 0146e070
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a50c0 BW1M119 01434eb0
	virtual void ModifyAtomCore(AtomCore* core) const;

	// BW1W120 006ae0d0 BW1M119 0146e300
	void KeyPointsGetArray(GJArray<float>* array);
	// BW1W120 006ae170 BW1M119 0146e290
	void KeyPointsSetArray(const GJArray<float>& array);

	KPSplineInterpolator<float> KeyPoints;
	float                       StartTime;
	float                       StopTime;
};
static_assert(sizeof(UR_KPStretchHeight) == 0x34, "Data type is of wrong size");

class UR_MoveAtom : public UpdateRule
{
public:
	UR_MoveAtom(PersistentOwner* owner) : UpdateRule(owner)
	{
		Start = LHPoint(0.0f, 0.0f, 0.0f);
		Stop = LHPoint(0.0f, 0.0f, 0.0f);
		StartTime = 0.0f;
		StopTime = 5.0f;
		MoveSmoothly = false;
	}

	// BW1W120 006ae240 BW1M119 0146d700
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a5e50 BW1M119 01433910
	virtual void ModifyAtomCore(AtomCore* core) const;

	// BW1W120 006ae520 BW1M119 0146e030
	float GetStartX() const { return Start.x; }
	// BW1W120 006ae530 BW1M119 0146dff0
	void SetStartX(float value) { Start.x = value; }
	// BW1W120 006ae540 BW1M119 0146dfb0
	float GetStartY() const { return Start.y; }
	// BW1W120 006ae550 BW1M119 0146df70
	void SetStartY(float value) { Start.y = value; }
	// BW1W120 006ae560 BW1M119 0146df30
	float GetStartZ() const { return Start.z; }
	// BW1W120 006ae570 BW1M119 0146def0
	void SetStartZ(float value) { Start.z = value; }
	// BW1W120 006ae580 BW1M119 0146deb0
	float GetStopX() const { return Stop.x; }
	// BW1W120 006ae590 BW1M119 0146de70
	void SetStopX(float value) { Stop.x = value; }
	// BW1W120 006ae5a0 BW1M119 0146de30
	float GetStopY() const { return Stop.y; }
	// BW1W120 006ae5b0 BW1M119 0146ddf0
	void SetStopY(float value) { Stop.y = value; }
	// BW1W120 006ae5c0 BW1M119 0146ddb0
	float GetStopZ() const { return Stop.z; }
	// BW1W120 006ae5d0 BW1M119 0146dd70
	void SetStopZ(float value) { Stop.z = value; }

	float   StartTime;
	float   StopTime;
	bool    MoveSmoothly;
	LHPoint Start;
	LHPoint Stop;
};
static_assert(sizeof(UR_MoveAtom) == 0x44, "Data type is of wrong size");

class UR_KPMoveAtoms : public UpdateRule
{
public:
	// BW1W120 006a5f40 BW1M119 014337f0
	UR_KPMoveAtoms(PersistentOwner* owner);

	// BW1W120 006ae5e0 BW1M119 0146d400
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a60b0 BW1M119 01433610
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	// BW1W120 006ae750 BW1M119 0146d690
	void KeyPointsYGetArray(GJArray<float>* array);
	// BW1W120 006ae7f0 BW1M119 0146d620
	void KeyPointsYSetArray(const GJArray<float>& array);

	float                       StartTime;
	float                       StopTime;
	KPSplineInterpolator<float> KeyPointsY;
	bool                        MovePropAtomIndex;
};
static_assert(sizeof(UR_KPMoveAtoms) == 0x38, "Data type is of wrong size");

class UR_AddDefensiveSphere : public UpdateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool             FirstUpdate;
		DefensiveSphere* Shield;

		// BW1W120 0055f950 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier)
		{
			FirstUpdate = true;
			Shield = NULL;
		}

		// BW1W120 0055f980 BW1M119 01429360
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_ADD_DEFENSIVE_SPHERE_COLLECTION_DATA; }
		// BW1W120 0055f990 BW1M119 014293c0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 006a2a30 BW1M119 014386e0
		virtual ~CollectionData();
		// BW1W120 00697bb0 BW1M119 014229b0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006ce6a0 BW1M119 01489aa0
		virtual bool32_t Save(GameOSFile& file);
	};

	UR_AddDefensiveSphere(PersistentOwner* owner) : UpdateRule(owner)
	{
		SphereRadius = NULL;
		IsMagical = true;
	}

	// BW1W120 006ae8c0 BW1M119 0146d270
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a2a60 BW1M119 01438530
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	FloatProvider* SphereRadius;
	bool           IsMagical;
	uint8_t        field_0x25;
	uint8_t        field_0x26;
	uint8_t        field_0x27;
};
static_assert(sizeof(UR_AddDefensiveSphere::CollectionData) == 0x28, "Data type is of wrong size");
static_assert(sizeof(UR_AddDefensiveSphere) == 0x28, "Data type is of wrong size");

class UpdateRuleShieldSpark : public AtomCreateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		float    RandomAngleX;
		float    RandomAngleY;
		float    RandomAngleZ;
		long     NumWiggles;
		LHMatrix Orientation;

		// BW1W120 0055f9c0 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) {}

		// BW1W120 0055f9f0 BW1M119 0142a790
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UPDATE_RULE_SHIELD_SPARK_ATOM_DATA; }
		// BW1W120 0055fa00 BW1M119 0142a7e0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00696d90 BW1M119 01423e90
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cd8f0 BW1M119 0148ad20
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 006a2b40 BW1M119 01438440
	UpdateRuleShieldSpark(PersistentOwner* owner);

	// BW1W120 006aea00 BW1M119 0146cee0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a2bf0 BW1M119 01437e40
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	// BW1W120 006a2f90 BW1M119 014379b0
	bool ModifySubCollection(AtomCore* core, AtomCollection* collection, AtomData* data) const;

	FloatProvider*  SphereRadius;
	long            MaxNumAtomsForCollection;
	float           SparkLife;
	float           WiggleAmpl;
	PSysSoundAction SoundSpark;
};
static_assert(sizeof(UpdateRuleShieldSpark::AtomData) == 0x60, "Data type is of wrong size");
static_assert(sizeof(UpdateRuleShieldSpark) == 0x54, "Data type is of wrong size");

class UR_HealInHand : public UpdateRule
{
public:
	UR_HealInHand(PersistentOwner* owner) : UpdateRule(owner) { WiggleFreq = 1.0f; }

	// BW1W120 006aeb80 BW1M119 0146cdb0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a0f40 BW1M119 0143a520
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float WiggleFreq;
};
static_assert(sizeof(UR_HealInHand) == 0x24, "Data type is of wrong size");

class UR_SphereSurfaceTracer : public UpdateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		bool  FirstUpdate;
		float Theta;
		float Phi;
		float Psi;

		// BW1W120 0055fa40 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) { FirstUpdate = true; }

		// BW1W120 0055fa70 BW1M119 01428290
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_SPHERE_SURFACE_TRACER_ATOM_DATA; }
		// BW1W120 0055fa80 BW1M119 014282e0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00698870 BW1M119 01421d20
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cf350 BW1M119 01488e10
		virtual bool32_t Save(GameOSFile& file);
	};

	UR_SphereSurfaceTracer(PersistentOwner* owner) : UpdateRule(owner)
	{
		ThetaSpeed = 1.0f;
		PhiSpeed = 1.0f;
		SphereRadius = 1.0f;
		ScaleX = 1.0f;
		ScaleY = 1.0f;
		ScaleZ = 1.0f;
		Alpha = 255;
		ScaleAlpha = NULL;
		ScaleSphereRadius = NULL;
		OrientToSurface = false;
	}

	// BW1W120 006aebb0 BW1M119 0146cb10
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a32b0 BW1M119 014374d0
	virtual void ModifyAtomCore(AtomCore* core) const;

	float          ThetaSpeed;
	float          PhiSpeed;
	float          SphereRadius;
	FloatProvider* ScaleSphereRadius;
	FloatProvider* ScaleAlpha;
	float          ScaleX;
	float          ScaleY;
	float          ScaleZ;
	long           Alpha;
	bool           OrientToSurface;
	uint8_t        field_0x45;
	uint8_t        field_0x46;
	uint8_t        field_0x47;
};
static_assert(sizeof(UR_SphereSurfaceTracer::AtomData) == 0x30, "Data type is of wrong size");
static_assert(sizeof(UR_SphereSurfaceTracer) == 0x48, "Data type is of wrong size");

class UR_ForestPath : public UpdateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		bool  FirstUpdate;
		float InitialTheta;
		float InitialPhi;
		float InitialPsi;

		// BW1W120 0055fac0 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) { FirstUpdate = true; }

		// BW1W120 0055faf0 BW1M119 01427ff0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_FOREST_PATH_ATOM_DATA; }
		// BW1W120 0055fb00 BW1M119 01428040
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00698a20 BW1M119 01421bb0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cf500 BW1M119 01488ca0
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 006a35e0 BW1M119 01437320
	UR_ForestPath(PersistentOwner* owner);

	// BW1W120 006aee60 BW1M119 0146c5b0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a3770 BW1M119 01436f80
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float          ThetaSpeed;
	float          PhiSpeed;
	float          SphereRadius;
	FloatProvider* ScaleSphereRadius;
	float          ScaleX;
	float          ScaleY;
	float          ScaleZ;

	// BW1W120 006af130 BW1M119 0146caa0
	void RadiusSplineGetArray(GJArray<float>* array);
	// BW1W120 006af1d0 BW1M119 0146ca30
	void RadiusSplineSetArray(const GJArray<float>& array);
	// BW1W120 006af2a0 BW1M119 0146c9c0
	void HeightSplineGetArray(GJArray<float>* array);
	// BW1W120 006af340 BW1M119 0146c950
	void HeightSplineSetArray(const GJArray<float>& array);

	KPSplineInterpolator<float> RadiusSpline;
	KPSplineInterpolator<float> HeightSpline;
};
static_assert(sizeof(UR_ForestPath::AtomData) == 0x30, "Data type is of wrong size");
static_assert(sizeof(UR_ForestPath) == 0x54, "Data type is of wrong size");

#define VAPOUR_END_EFFECT_FADE_IN_ALPHA_PER_SECOND 30.0f
#define VAPOUR_END_EFFECT_MIN_MOVEMENT             0.0001f

class UR_VapourEndEffect : public UpdateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		bool FirstUpdate;

		// BW1W120 0055fb40 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) { FirstUpdate = true; }

		// BW1W120 0055fb70 BW1M119 0142a640
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_VAPOUR_END_EFFECT_ATOM_DATA; }
		// BW1W120 0055fb80 BW1M119 0142a690
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00696ed0 BW1M119 01423df0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cda40 BW1M119 0148ac80
		virtual bool32_t Save(GameOSFile& file);
	};

	UR_VapourEndEffect(PersistentOwner* owner) : UpdateRule(owner) { ScaleFactor = NULL; }

	// BW1W120 006af410 BW1M119 0146c430
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a39e0 BW1M119 01436930
	virtual void ModifyAtomCore(AtomCore* core) const;

	FloatProvider* ScaleFactor;
};
static_assert(sizeof(UR_VapourEndEffect::AtomData) == 0x24, "Data type is of wrong size");
static_assert(sizeof(UR_VapourEndEffect) == 0x24, "Data type is of wrong size");

class CheckShieldDeflections : public UpdateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		bool    FirstUpdate;
		LHPoint field_0x24;

		// BW1W120 0055fcc0 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) { FirstUpdate = true; }

		// BW1W120 0055fcf0 BW1M119 01428140
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_CHECK_SHIELD_DEFLECTIONS_ATOM_DATA; }
		// BW1W120 0055fd00 BW1M119 01428190
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00698980 BW1M119 01421c70
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cf460 BW1M119 01488d60
		virtual bool32_t Save(GameOSFile& file);
	};

	CheckShieldDeflections(PersistentOwner* owner) : UpdateRule(owner)
	{
		GroupToMoveToIfDeflected = -1;
		CloseDownSpellIfDeflected = false;
		SetDeflectedWhenDeflected = false;
		CheckMovementOnly = true;
	}

	// BW1W120 006af540 BW1M119 0146c2b0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a2570 BW1M119 01438ef0
	virtual void ModifyAtomCore(AtomCore* core) const;

	long    GroupToMoveToIfDeflected;
	bool    CloseDownSpellIfDeflected;
	bool    SetDeflectedWhenDeflected;
	bool    CheckMovementOnly;
	uint8_t field_0x27;
};
static_assert(sizeof(CheckShieldDeflections::AtomData) == 0x30, "Data type is of wrong size");
static_assert(sizeof(CheckShieldDeflections) == 0x28, "Data type is of wrong size");

class AddSubCollectionsToAtom : public AtomCollectionModifier
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		bool Added;

		// BW1W120 0055fbc0 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) { Added = false; }

		// BW1W120 0055fbf0 BW1M119 0142a4f0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_ADD_SUB_COLLECTIONS_TO_ATOM_ATOM_DATA; }
		// BW1W120 0055fc00 BW1M119 0142a540
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00696f30 BW1M119 01423d40
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cdaa0 BW1M119 0148abd0
		virtual bool32_t Save(GameOSFile& file);
	};

	AddSubCollectionsToAtom(PersistentOwner* owner) : AtomCollectionModifier(owner) {}

	// BW1W120 006af5a0 BW1M119 0146c050
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069f220 BW1M119 0143d480
	virtual void ModifyAtomCore(AtomCore* core) const;

	// BW1W120 0069f2b0 BW1M119 0143d430
	unsigned long NextGroupsGetSize();
	// BW1W120 0069f2c0 BW1M119 0143d3c0
	void NextGroupsSetSize(unsigned long size);
	// BW1W120 0069f320 BW1M119 0143d370
	long NextGroupsGet(unsigned long index);
	// BW1W120 0069f330 BW1M119 0143d320
	void NextGroupsSet(unsigned long index, long group);

	GJArray<long> NextGroups;
};
static_assert(sizeof(AddSubCollectionsToAtom::AtomData) == 0x24, "Data type is of wrong size");
static_assert(sizeof(AddSubCollectionsToAtom) == 0x28, "Data type is of wrong size");

class EmitterRuleSimple : public EmitterRule
{
public:
	EmitterRuleSimple(PersistentOwner* owner) : EmitterRule(owner)
	{
		Speed = 1.0f;
		OrientWithParent = false;
	}

	// BW1W120 006af980 BW1M119 0146b980
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a6700 BW1M119 01432e40
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float   Speed;
	bool    OrientWithParent;
	uint8_t field_0x59;
	uint8_t field_0x5a;
	uint8_t field_0x5b;
};
static_assert(sizeof(EmitterRuleSimple) == 0x5c, "Data type is of wrong size");

class EmitterRuleLightningSprite : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		float StrikeTime;
		bool  Striking;
		float NextEmitTime;
		long  NumEmitted;
		bool  FirstUpdate;

		// BW1W120 0055fdc0 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier)
		{
			Striking = false;
			NextEmitTime = 0.0f;
			NumEmitted = 0;
			FirstUpdate = true;
		}

		// BW1W120 0055fdf0 BW1M119 01426e50
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_EMITTER_RULE_LIGHTNING_SPRITE_COLLECTION_DATA; }
		// BW1W120 0055fe00 BW1M119 01426eb0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00699ac0 BW1M119 01420d40
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006d0490 BW1M119 01487d90
		virtual bool32_t Save(GameOSFile& file);
	};

	EmitterRuleLightningSprite(PersistentOwner* owner) : AtomCreateRule(owner)
	{
		SpecLife = 0.5f;
		EmissionFreq = 0.001f;
		MaxAtoms = -1;
		MaxTotalAtomsToEmit = -1;
		Randomise = true;
	}

	// BW1W120 006af9c0 BW1M119 0146b640
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a6910 BW1M119 014329f0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	// BW1W120 006a6860 BW1M119 01432c90
	bool ShouldEmit(AtomCollection* collection, CollectionData* data) const;

	float   SpecLife;
	float   EmissionFreq;
	long    MaxAtoms;
	long    MaxTotalAtomsToEmit;
	bool    Randomise;
	uint8_t field_0x3d;
	uint8_t field_0x3e;
	uint8_t field_0x3f;
};
static_assert(sizeof(EmitterRuleLightningSprite::CollectionData) == 0x34, "Data type is of wrong size");
static_assert(sizeof(EmitterRuleLightningSprite) == 0x40, "Data type is of wrong size");

class DiskEmitter : public EmitterRule
{
public:
	DiskEmitter(PersistentOwner* owner) : EmitterRule(owner)
	{
		Radius = 1.0f;
		Height = 0.0f;
	}

	// BW1W120 006afa40 BW1M119 0146b570
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a64d0 BW1M119 0106f890
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float Radius;
	float Height;
};
static_assert(sizeof(DiskEmitter) == 0x5c, "Data type is of wrong size");

class SpreadingDiskEmitter : public EmitterRule
{
public:
	SpreadingDiskEmitter(PersistentOwner* owner) : EmitterRule(owner)
	{
		StartRadius = 1.0f;
		StopRadius = 1.0f;
		StartTime = 0.0f;
		StopTime = 5.0f;
		Height = 0.0f;
	}

	// BW1W120 006afa90 BW1M119 0146b450
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a6610 BW1M119 01433060
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float StartRadius;
	float StopRadius;
	float StartTime;
	float StopTime;
	float Height;
};
static_assert(sizeof(SpreadingDiskEmitter) == 0x68, "Data type is of wrong size");

class EmitterRuleConical : public EmitterRule
{
public:
	EmitterRuleConical(PersistentOwner* owner) : EmitterRule(owner)
	{
		Speed = 1.0f;
		Spread = 0.5235988f;
		Radius = 0.0f;
	}

	// BW1W120 006afb20 BW1M119 0146b360
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a6a60 BW1M119 01432770
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float Speed;
	float Spread;
	float Radius;
};
static_assert(sizeof(EmitterRuleConical) == 0x60, "Data type is of wrong size");

class ER_EmitFromParentAtom : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool  FirstUpdate;
		float NumToEmit;
		long  NumEmitted;

		// BW1W120 00560040 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier)
			: BaseCollectionModifierData(modifier), NumToEmit(0.0f), NumEmitted(0)
		{
			FirstUpdate = true;
		}

		// BW1W120 00560070 BW1M119 014273e0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_ER_EMIT_FROM_PARENT_ATOM_COLLECTION_DATA; }
		// BW1W120 00560080 BW1M119 01427440
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 006996a0 BW1M119 014211c0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006d01b0 BW1M119 014882b0
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 006a5b00 BW1M119 01433e20
	ER_EmitFromParentAtom(PersistentOwner* owner);

	// BW1W120 006afb80 BW1M119 0146af70
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a5ba0 BW1M119 01433a20
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	long             MaxAtoms;
	long             MaxAlpha;
	float            PulseMagnitude;
	float            PulseSpeed;
	float            AtomAgeMaxSize;
	float            AtomAgeZeroSize;
	TEventCondition* EmitConditionOfParent;
	bool             DoScaling;
	bool             DeleteAtoms;
	bool             EmitOnlyAboveLandscape;
	uint8_t          field_0x4b;
};
static_assert(sizeof(ER_EmitFromParentAtom::CollectionData) == 0x2c, "Data type is of wrong size");
static_assert(sizeof(ER_EmitFromParentAtom) == 0x4c, "Data type is of wrong size");

#define ATOMS_AT_EP_TARGET_DEFAULT_ATOM_COUNT 5

class UR_AtomsAtEPTarget : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		GTPointer<Object> Target;

		// BW1W120 00560e40 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier) { Target = NULL; }

		// BW1W120 00560e70 BW1M119 01429570
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_ATOMS_AT_EP_TARGET_COLLECTION_DATA; }
		// BW1W120 00560e80 BW1M119 014295c0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00697800 BW1M119 01423040
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006ce340 BW1M119 01489f90
		virtual bool32_t Save(GameOSFile& file);
	};

	UR_AtomsAtEPTarget(PersistentOwner* owner) : AtomCreateRule(owner) { NumExtraPoints = 0; }

	// BW1W120 006afd70 BW1M119 0146ac90
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069a960 BW1M119 0142d920
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	long NumExtraPoints;
};
static_assert(sizeof(UR_AtomsAtEPTarget::CollectionData) == 0x28, "Data type is of wrong size");
static_assert(sizeof(UR_AtomsAtEPTarget) == 0x30, "Data type is of wrong size");

class UR_WillowWisp : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		LHPoint LastParentPos;
		float   NumToEmit;
		float   NumEmitted;
		bool    FirstUpdate;

		// BW1W120 0055fe40 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier)
		{
			NumEmitted = 0.0f;
			NumToEmit = 0.0f;
			FirstUpdate = true;
		}

		// BW1W120 0055fe70 BW1M119 014276d0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_WILLOW_WISP_COLLECTION_DATA; }
		// BW1W120 0055fe80 BW1M119 01427720
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 006994b0 BW1M119 01421350
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cffc0 BW1M119 01488440
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 006a6c20 BW1M119 01432630
	UR_WillowWisp(PersistentOwner* owner);

	// BW1W120 006afda0 BW1M119 0146a700
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a6d20 BW1M119 01075690
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float            Speed;
	float            MaxSpeed;
	float            RandomSpeed;
	float            SmoothingValue;
	float            AccelerationForCast;
	float            DieAge;
	float            RandomRadiusMin;
	float            RandomRadiusMax;
	long             MaxAtoms;
	PSysSoundAction  SoundEmission;
	TEventCondition* EmitConditionOfParent;
	FloatProvider*   AdjustInitialScale;
	FloatProvider*   AdjustInitialRandomVel;
	float            EmitDueToMovingDist;
	float            EmitDueToMovingMaxRate;
	bool             EmitDueToMoving;
	bool             RandomiseInitOrientation;
	bool             InitiallyVisible;
	bool             DrawOnFirstUpdate;
	bool             DoDrawOffsets;
	bool             UseParentScale;
	bool             AddCastVelToInitPos;
	bool             DeleteAtomsAtDieAge;
};
static_assert(sizeof(UR_WillowWisp::CollectionData) == 0x38, "Data type is of wrong size");
static_assert(sizeof(UR_WillowWisp) == 0x84, "Data type is of wrong size");

class ZR_ChainGesture : public AtomCreateRule
{
public:
	class ParentCollectionData : public BaseCollectionModifierData
	{
	public:
		bool Active;

		// BW1W120 0068a260 BW1M119 inlined
		ParentCollectionData(const AtomCollectionModifier* modifier);

		// BW1W120 0068a2d0 BW1M119 014130d0
		virtual ~ParentCollectionData() {}
	};

	class AtomData : public BaseAtomModifierData
	{
	public:
		LHPoint LinkPosition;
		LHPoint LastPosition;
		float   Progress;
		float   LinksEmitted;
		float   InactiveSince;
		bool    Emitting;
		bool    FirstUpdate;

		// BW1W120 0068a300 BW1M119 01413020
		virtual ~AtomData() {}

		// BW1W120 0068a290 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier);
	};

	// BW1W120 00689ff0 BW1M119 014109f0
	ZR_ChainGesture(PersistentOwner* owner);

	// BW1W120 006b0170 BW1M119 0146a370
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0068a080 BW1M119 01075350
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;
	// BW1W120 0068a330 BW1M119 01410570
	void ModifySubCollection(AtomData* data, AtomCollection* collection, const LHPoint& position) const;

	// BW1W120 0068a330 BW1M119 01410570
	void ModifySubCollection(AtomData* data, AtomCollection* collection, const LHPoint& pos) const;

	float          DieAge;
	float          MinEmitDist;
	FloatProvider* AdjustInitialScale;
	bool           PredictNextPosition;
	bool           DrawOnFirstUpdate;
	bool           InTestMode;
	uint8_t        field_0x3b;
};
static_assert(sizeof(ZR_ChainGesture::ParentCollectionData) == 0x24, "Data type is of wrong size");
static_assert(sizeof(ZR_ChainGesture) == 0x3c, "Data type is of wrong size");

class UR_LightSheetOnObject : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool FirstUpdate;

		// BW1W120 0055f570 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier)
		{
			FirstUpdate = true;
		}

		// BW1W120 0055f5a0 BW1M119 0142b320
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_FOLLOW_TARGETS_COLLECTION_DATA; }
		// BW1W120 0055f5b0 BW1M119 0142b380
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 006967f0 BW1M119 01424660
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cd350 BW1M119 0148b4d0
		virtual bool32_t Save(GameOSFile& file);
	};

	class AtomData : public BaseAtomModifierData
	{
	public:
		AtomData*    Previous;
		AtomData*    Next;
		GLightSheet* Sheet;
		uint32_t     Colour;

		// BW1W120 0069c840 BW1M119 0142f9b0
		virtual ~AtomData();
		// BW1W120 0069c810 BW1M119 0142b430
		virtual char* GetDebugText();
		// BW1W120 00696790 BW1M119 01424710
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cd2f0 BW1M119 0148b580
		virtual bool32_t Save(GameOSFile& file);
		// BW1W120 0069c800 BW1M119 0142b3e0
		virtual uint32_t GetSaveType();

		// BW1W120 0069c7a0 BW1M119 0142fa70
		AtomData(const AtomCollectionModifier* modifier);
	};

	// BW1W120 0069c8b0 BW1M119 0142f8a0
	UR_LightSheetOnObject(PersistentOwner* owner);

	// BW1W120 0069c890 BW1M119 010175b0
	static void DrawLightSheets();

	// BW1W120 006b0300 BW1M119 0146a010
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069c940 BW1M119 0142f430
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	FloatProvider* RadiusFP;
	float          DefaultRadius;
	long           NumAtoms;
};
static_assert(sizeof(UR_LightSheetOnObject::CollectionData) == 0x24, "Data type is of wrong size");
static_assert(sizeof(UR_LightSheetOnObject) == 0x38, "Data type is of wrong size");

class UR_VolFXOnObject : public AtomCreateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		AtomData*         Previous;
		AtomData*         Next;
		LH3DGJAnimVolFX*  VolFX;
		GTPointer<Object> Target;

		// BW1W120 0069cd40 BW1M119 0142f270
		virtual ~AtomData();
		// BW1W120 0069cce0 BW1M119 0142b4d0
		virtual char* GetDebugText();
		// BW1W120 00696720 BW1M119 01424880
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cd280 BW1M119 0148b6f0
		virtual bool32_t Save(GameOSFile& file);
		// BW1W120 0069ccd0 BW1M119 0142b480
		virtual uint32_t GetSaveType();

		// BW1W120 0069cc90 BW1M119 0142f340
		AtomData(const AtomCollectionModifier* modifier);
		// BW1W120 0069cd10 BW1M119 inlined
		void Init();
	};

	// BW1W120 0069cda0 BW1M119 0142f170
	UR_VolFXOnObject(PersistentOwner* owner);

	// BW1W120 0069ce50 BW1M119 01018b70
	static void DrawVolFXs();

	// BW1W120 006b0460 BW1M119 01469c70
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069cee0 BW1M119 0142ebb0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	// BW1W120 0069ce90 BW1M119 inlined
	LH3DGJAnimVolFX* CreateVolFX(LH3DObject* object) const;

	long    MatInd;
	float   AnimSpeedU;
	float   AnimSpeedV;
	float   ZoomProportionMin;
	float   ZoomProportionMax;
	float   TextFracU;
	float   TextFracV;
	long    Alpha;
	bool    UsePlayerColor;
	bool    SetAlphaFromStrength;
	uint8_t field_0x4e;
	uint8_t field_0x4f;
};
static_assert(sizeof(UR_VolFXOnObject) == 0x50, "Data type is of wrong size");

class UR_GesturingRecognised : public AtomCreateRule
{
public:
	struct GRQueueInf;

	class AtomData : public BaseAtomModifierData
	{
	public:
		AtomData*     Previous;
		AtomData*     Next;
		bool          SheetInitialised;
		LightSheet    Sheet;
		GRQueueInf*   Gesture;
		GJArray<long> Order;
		float         StartAge;
		float         Scale;
		LHPoint       Min;
		LHPoint       Max;
		LH3DColor     Colour;
		bool          Initialised;

		// BW1W120 00688140 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier);

		// BW1W120 006883c0 BW1M119 01017730
		static void DrawLightSheets();
		// BW1W120 00688320 BW1M119 inlined
		void Draw();
		// BW1W120 006882f0 BW1M119 inlined
		GInterfaceStatus* GetLocalStatus() const;

		// BW1W120 00688200 BW1M119 014129f0
		virtual ~AtomData();
	};

	// BW1W120 006883e0 BW1M119 014127e0
	UR_GesturingRecognised(PersistentOwner* owner);

	// BW1W120 006880b0 BW1M119 01412bb0
	static void OnClearMap();

	// BW1W120 006884b0 BW1M119 01413180
	~UR_GesturingRecognised() {}
	// BW1W120 006b0560 BW1M119 01469720
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006884f0 BW1M119 0107ef00
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	// BW1W120 00688910 BW1M119 014116b0
	void ModifySubCollection(AtomCollection* collection, AtomData* data) const;
	// BW1W120 00689440 BW1M119 014112f0
	void FakeGestureOnLandscape(GESTURE_TYPE gesture, const LHPoint& pos, float scale, GInterfaceStatus* status);
	// BW1W120 00689790 BW1M119 01410ad0
	static void CopyRecSystemDataToPSys();
	// BW1W120 00689440 BW1M119 014112f0
	static void FakeGestureOnLandscape(GESTURE_TYPE gesture, const LHPoint& pos, float scale, GInterfaceStatus* status);

	float            LightSheetHeightScale;
	float            TimeToIdeal;
	float            HeightOffset;
	float            InterpGain;
	float            DieAge;
	float            LightSheetDieAge;
	float            MaxAlpha;
	long             NumAtoms;
	ParticleCreator* SpriteCreator;
	float            WiggleFreq;
	float            WiggleMag;
	float            WiggleMagY;
	float            WiggleSpeed;
	float            WigglePhaseSpeed;
	float            DispersalTime;
	float            ExplodeFactor;
	float            ExplodePause;
	long             CollectionAlphaPulse;
	long             CollectionAlphaInit;
	float            ShrinkTimeAfterDispersal;
	float            HandPulseDuration;
	uint32_t         field_0x80;
	uint32_t         field_0x84;
	uint32_t         field_0x88;
	long             SparkleGroup;
	bool             GoToIdeal;
	bool             DoTransition;
	uint8_t          field_0x92;
	uint8_t          field_0x93;

	// Static data

	// BW1W120 00d4eb00
	static LHRegionF TransformedRegion;
};
static_assert(sizeof(UR_GesturingRecognised) == 0x94, "Data type is of wrong size");

class ER_BurstFromParentAtom : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool  FirstUpdate;
		float NumToEmit;
		long  NumEmitted;

		// BW1W120 0055fec0 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier)
			: BaseCollectionModifierData(modifier), NumToEmit(0.0f), NumEmitted(0)
		{
			FirstUpdate = true;
		}

		// BW1W120 0055fef0 BW1M119 01427560
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_BURST_FROM_PARENT_ATOM_COLLECTION_DATA; }
		// BW1W120 0055ff00 BW1M119 014275c0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 006995c0 BW1M119 01421280
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006d00d0 BW1M119 01488370
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 006a5810 BW1M119 014342a0
	ER_BurstFromParentAtom(PersistentOwner* owner);

	// BW1W120 006b0880 BW1M119 014693c0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a58b0 BW1M119 01433f10
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	long  MaxAtoms;
	long  MaxAlpha;
	float PulseMagnitude;
	float PulseSpeed;
	float AtomAgeMaxSize;
	float AtomAgeZeroSize;
};
static_assert(sizeof(ER_BurstFromParentAtom::CollectionData) == 0x2c, "Data type is of wrong size");
static_assert(sizeof(ER_BurstFromParentAtom) == 0x44, "Data type is of wrong size");

class ER_GlintsOnTarget : public AtomCreateRule
{
public:
	class ParentAtomData : public BaseAtomModifierData
	{
	public:
		bool                        FirstUpdate;
		float                       NumToEmit;
		long                        NumEmitted;
		GTPointer<GameThingWithPos> Target;

		// BW1W120 0055ff40 BW1M119 inlined
		ParentAtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier)
		{
			NumToEmit = 0.0f;
			NumEmitted = 0;
			FirstUpdate = true;
		}

		// BW1W120 0055ff70 BW1M119 0142a250
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_ER_GLINTS_ON_TARGET_PARENT_ATOM_DATA; }
		// BW1W120 0055ff80 BW1M119 0142a2a0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00696ff0 BW1M119 01423b10
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cdb60 BW1M119 0148a9b0
		virtual bool32_t Save(GameOSFile& file);
	};

	class AtomData : public BaseAtomModifierData
	{
	public:
		long VertexIndex;

		// BW1W120 0055ff90 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier), VertexIndex(0) {}

		// BW1W120 0055ffc0 BW1M119 0142a100
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_ER_GLINTS_ON_TARGET_ATOM_DATA; }
		// BW1W120 0055ffd0 BW1M119 0142a150
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 006970e0 BW1M119 01423a70
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cdc50 BW1M119 0148a910
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 006a5300 BW1M119 01434b80
	ER_GlintsOnTarget(PersistentOwner* owner);

	// BW1W120 006b0920 BW1M119 01468ff0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a53a0 BW1M119 01434860
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	// BW1W120 006a5520 BW1M119 01434380
	bool ModifySubCollection(ParentAtomData* data, AtomCollection* collection) const;

	long             MaxAtoms;
	long             MaxAlpha;
	long             GlintGroup;
	ParticleCreator* GlintCreator;
	float            PulseMagnitude;
	float            PulseSpeed;
	float            AtomAgeMaxSize;
	float            AtomAgeZeroSize;
};
static_assert(sizeof(ER_GlintsOnTarget::ParentAtomData) == 0x34, "Data type is of wrong size");
static_assert(sizeof(ER_GlintsOnTarget::AtomData) == 0x24, "Data type is of wrong size");
static_assert(sizeof(ER_GlintsOnTarget) == 0x4c, "Data type is of wrong size");

class ER_MultiPickup : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		float NumToEmit;
		long  NumEmitted;
		bool  FirstUpdate;

		// BW1W120 006a7af0 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier)
			: BaseCollectionModifierData(modifier), NumToEmit(0.0f), NumEmitted(0)
		{
			FirstUpdate = true;
		}
	};

	class AtomData : public BaseAtomModifierData
	{
	public:
		LHPoint StartPos;

		// BW1W120 006a7b20 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier)
		{
			StartPos = LHPoint(0.0f, 0.0f, 0.0f);
		}
	};

	// BW1W120 006a7730 BW1M119 014320f0
	ER_MultiPickup(PersistentOwner* owner);

	// BW1W120 006b0ae0 BW1M119 01468cd0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a77c0 BW1M119 01431c00
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float   RaiseTime;
	float   EmitRate;
	float   DefaultOrientation;
	bool    RandomiseOrientations;
	uint8_t field_0x39;
	uint8_t field_0x3a;
	uint8_t field_0x3b;
};
static_assert(sizeof(ER_MultiPickup::CollectionData) == 0x2c, "Data type is of wrong size");
static_assert(sizeof(ER_MultiPickup::AtomData) == 0x2c, "Data type is of wrong size");
static_assert(sizeof(ER_MultiPickup) == 0x3c, "Data type is of wrong size");

class CreateRuleMakeChain : public OnceOnlyCreateRule
{
public:
	CreateRuleMakeChain(PersistentOwner* owner) : OnceOnlyCreateRule(owner) { NumAtoms = 1; }

	// BW1W120 006b0b60 BW1M119 01468730
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069fd10 BW1M119 0143c210
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	long NumAtoms;
};
static_assert(sizeof(CreateRuleMakeChain) == 0x30, "Data type is of wrong size");

class UR_Explosion : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool                         FirstUpdate;
		bool                         ObjectsRemain;
		LHPoint                      Origin;
		float                        Radius;
		GJVector<GTPointer<Object> > Objects;
		long                         NumObjectsExploded;
		long                         NumObjectsDeleted;
		bool                         SmokeStarted;
		bool                         BeamStarted;
		bool                         Blocked;
		GameThing*                   Beam;

		// BW1W120 0067e1a0 BW1M119 014286d0
		virtual char* GetDebugText();
		// BW1W120 006984d0 BW1M119 01421f40
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cf000 BW1M119 01489030
		virtual bool32_t Save(GameOSFile& file);
		// BW1W120 0067e190 BW1M119 01428680
		virtual uint32_t GetSaveType();

		// BW1W120 0067e140 BW1M119 01401c10
		CollectionData(const AtomCollectionModifier* modifier);

		// BW1W120 0067e8c0 BW1M119 inlined
		LHPoint GetBlastCentre() const;
	};

	class AtomData : public BaseAtomModifierData
	{
	public:
		bool FirstUpdate;

		// BW1W120 00560d40 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) { FirstUpdate = true; }

		// BW1W120 00560d70 BW1M119 01428520
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_EXPLOSION_ATOM_DATA; }
		// BW1W120 00560d80 BW1M119 01428570
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00698770 BW1M119 01421ea0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cf250 BW1M119 01488f90
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 0067e090 BW1M119 01401d20
	UR_Explosion(PersistentOwner* owner);

	// BW1W120 006b0b90 BW1M119 01468390
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0067ece0 BW1M119 014007f0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	long  MaxObjectsToDelete;
	long  MaxObjectsToExplode;
	float MaxDistance;
	float BlastSpeed;
	float SpreadSpeed;
	float TimeToDoEventsFor;
	float InitialDelay;
	float SmokeDelay;
	float BeamDelay;
	// BW1W120 0067e200 BW1M119 01401410
	void InitCollection(AtomCollection* collection, CollectionData* data) const;
	// BW1W120 0067e900 BW1M119 01400bd0
	void UpdateCollection(AtomCollection* collection, CollectionData* data) const;
};
static_assert(sizeof(UR_Explosion::AtomData) == 0x24, "Data type is of wrong size");
static_assert(sizeof(UR_Explosion) == 0x50, "Data type is of wrong size");

class UR_ExplodeObject : public AtomCreateRule
{
public:
	UR_ExplodeObject(PersistentOwner* owner) : AtomCreateRule(owner)
	{
		MaxTrigsPerFrag = 15;
		RandomFactor = 0.3f;
	}

	// BW1W120 00681200 BW1M119 013feb00
	static void OnClearMap();

	// BW1W120 006b0c70 BW1M119 014680a0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006814e0 BW1M119 0108c3b0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	// BW1W120 006807b0 BW1M119 013febc0
	void ExplodeMesh(AtomCollection* collection, const GJArray<long>& next_groups, LH3DMesh* mesh,
	                 const LHMatrix& matrix, long max_trigs_per_frag, const LHPoint& centre, float force) const;

	long  MaxTrigsPerFrag;
	float RandomFactor;
};
static_assert(sizeof(UR_ExplodeObject) == 0x34, "Data type is of wrong size");

class UR_ExplodeObject2 : public AtomCreateRule
{
public:
	UR_ExplodeObject2(PersistentOwner* owner) : AtomCreateRule(owner)
	{
		RandomFactor = 0.3f;
		MaxDepth = 4;
	}

	// BW1W120 006811d0 BW1M119 013feb60
	static void OnClearMap();

	// BW1W120 006b0cb0 BW1M119 01467db0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 00681560 BW1M119 0108c530
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	// BW1W120 0067ffb0 BW1M119 013ff5b0
	void ExplodeMesh2(AtomCollection* collection, const GJArray<long>& next_groups, LH3DMesh* mesh,
	                  const LHMatrix& matrix, long max_depth, const LHPoint& centre, float force) const;

	float RandomFactor;
	long  MaxDepth;
};
static_assert(sizeof(UR_ExplodeObject2) == 0x34, "Data type is of wrong size");

class CreateRuleSphere : public OnceOnlyCreateRule
{
public:
	CreateRuleSphere(PersistentOwner* owner) : OnceOnlyCreateRule(owner)
	{
		NumAtoms = 1;
		Centre = LHPoint(0.0f, 0.0f, 0.0f);
		Radius = 0.0f;
		SetInitFrameFromIndex = false;
		RadiusScaleFP = NULL;
		InitScaleFP = NULL;
	}

	// BW1W120 006b0cf0 BW1M119 014679d0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069e160 BW1M119 0108a150
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;
	// BW1W120 0069e2f0 BW1M119 0109a6c0
	virtual void SetInitialVelocity(AtomCore* core, long index, long count) const;

	// Not exposed as a property; name and meaning unconfirmed.
	LHPoint         Centre;
	long            NumAtoms;
	float           Radius;
	PSysSoundAction SoundOfCreate;
	bool            SetInitFrameFromIndex;
	uint8_t         field_0x59;
	uint8_t         field_0x5a;
	uint8_t         field_0x5b;
	FloatProvider*  InitScaleFP;
	FloatProvider*  RadiusScaleFP;
};
static_assert(sizeof(CreateRuleSphere) == 0x64, "Data type is of wrong size");

class CreateRuleAnAtom : public OnceOnlyCreateRule
{
public:
	// BW1W120 0069f350 BW1M119 0143d210
	CreateRuleAnAtom(PersistentOwner* owner);

	// BW1W120 006b0f20 BW1M119 014675a0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069f410 BW1M119 0109ad30
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float           OffsetX;
	float           OffsetY;
	float           OffsetZ;
	PSysSoundAction SoundOfCreate;
	FloatProvider*  SoundRadiusFP;
	float           SoundRadiusSmall;
	float           SoundRadiusMedium;
	float           SoundRadiusLarge;
	FloatProvider*  InitScaleFP;
};
static_assert(sizeof(CreateRuleAnAtom) == 0x64, "Data type is of wrong size");

class CreateNewBaseAtom : public AtomCreateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		bool32_t Created;

		// BW1W120 0055fc40 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) { Created = false; }

		// BW1W120 0055fc70 BW1M119 0142a3a0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_CREATE_NEW_BASE_ATOM_ATOM_DATA; }
		// BW1W120 0055fc80 BW1M119 0142a3f0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00696f90 BW1M119 01423bf0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cdb00 BW1M119 0148aa80
		virtual bool32_t Save(GameOSFile& file);
	};

	CreateNewBaseAtom(PersistentOwner* owner) : AtomCreateRule(owner)
	{
		Flags ^= 4;
		BaseGroup = -1;
	}

	// BW1W120 006b11b0 BW1M119 014672b0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a4a60 BW1M119 014355f0
	virtual void ModifyAtomCore(AtomCore* core) const;

	long            BaseGroup;
	PSysSoundAction SoundCreation;
};
static_assert(sizeof(CreateNewBaseAtom::AtomData) == 0x24, "Data type is of wrong size");
static_assert(sizeof(CreateNewBaseAtom) == 0x48, "Data type is of wrong size");

class UR_MoveAtomToBaseGroup : public UpdateRule
{
public:
	UR_MoveAtomToBaseGroup(PersistentOwner* owner) : UpdateRule(owner) { GroupToMoveTo = -1; }

	// BW1W120 006b11f0 BW1M119 01467160
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a4b60 BW1M119 01435570
	virtual void ModifyAtomCore(AtomCore* core) const;

	long GroupToMoveTo;
};
static_assert(sizeof(UR_MoveAtomToBaseGroup) == 0x24, "Data type is of wrong size");

class AttatchFireBallToAtom : public UpdateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		bool                     FirstUpdate;
		GTPointer<MagicFireBall> FireBall;

		// BW1W120 0055f770 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier)
		{
			FireBall = NULL;
			FirstUpdate = true;
		}

		// BW1W120 0055f7a0 BW1M119 0142af10
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_ATTATCH_FIREBALL_TO_ATOM_ATOM_DATA; }
		// BW1W120 0055f7b0 BW1M119 0142af60
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00682fa0 BW1M119 014067b0
		virtual ~AtomData();
		// BW1W120 00696a50 BW1M119 01424390
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cd5b0 BW1M119 0148b220
		virtual bool32_t Save(GameOSFile& file);
	};

	AttatchFireBallToAtom(PersistentOwner* owner) : UpdateRule(owner) {}

	// BW1W120 006b1220 BW1M119 01467030
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 00682fd0 BW1M119 014061a0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;
};
static_assert(sizeof(AttatchFireBallToAtom::AtomData) == 0x2c, "Data type is of wrong size");
static_assert(sizeof(AttatchFireBallToAtom) == 0x20, "Data type is of wrong size");

#define INITIAL_DIRECTION_DEFAULT_GRAVITY        30.0f
#define INITIAL_DIRECTION_MIN_TARGET_DISTANCE_SQ 0.1f
#define INITIAL_DIRECTION_TARGET_NUDGE           0.1f
#define INITIAL_DIRECTION_AIM_FRACTION           0.8f
#define INITIAL_DIRECTION_HORIZONTAL_SPEED       40.0f
#define INITIAL_DIRECTION_MIN_FLIGHT_TIME        0.5f
#define INITIAL_DIRECTION_MIN_SPEED_SQ           0.01
#define INITIAL_DIRECTION_MAX_ELEVATION          (PI_F * 0.1667f)
#define INITIAL_DIRECTION_MIN_FLIGHT_TIME_SQ     0.1f
#define INITIAL_DIRECTION_HEAVY_SPEED_FRACTION   0.6
#define INITIAL_DIRECTION_MEDIUM_SPEED_FRACTION  0.3

class CreateWithInitialDirection : public OnceOnlyCreateRule
{
public:
	// BW1W120 0069e820 BW1M119 0143e180
	CreateWithInitialDirection(PersistentOwner* owner);

	// BW1W120 006b1230 BW1M119 01466b70
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069e950 BW1M119 0143d5d0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	long            NumAtoms;
	PSysSoundAction SoundOfCreate;
	float           Elevation;
	float           V_In_0;
	float           V_In_1;
	float           V_In_2;
	float           V_Out_0;
	float           V_Out_1;
	float           V_Out_2;
	float           PredictFraction;
	float           VerticalScatterAtMinSpeed;
	float           VerticalScatterAtMaxSpeed;
	float           HorozScatterAtMinSpeed;
	float           HorozScatterAtMaxSpeed;
	float           SpeedRandomFrac;
	FloatProvider*  InitScaleFP;
	bool            Elevate;
	bool            PredictStartPos;
	uint8_t         field_0x82;
	uint8_t         field_0x83;
};
static_assert(sizeof(CreateWithInitialDirection) == 0x84, "Data type is of wrong size");

class UR_SideSpin : public UpdateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		float Spin;
		bool  FirstUpdate;

		// BW1W120 005600c0 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) { FirstUpdate = true; }

		// BW1W120 005600f0 BW1M119 01429d90
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_SIDE_SPIN_ATOM_DATA; }
		// BW1W120 00560100 BW1M119 01429de0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00697340 BW1M119 01423800
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cdeb0 BW1M119 0148a6b0
		virtual bool32_t Save(GameOSFile& file);
	};

	UR_SideSpin(PersistentOwner* owner) : UpdateRule(owner)
	{
		ScaleAngularVelocity = 1.0f;
		MaxAngularVelocity = 1.0f;
		TimeToFade = 2.0f;
	}

	// BW1W120 006b14c0 BW1M119 01466a10
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069e300 BW1M119 0143e590
	virtual void ModifyAtomCore(AtomCore* core) const;

	float ScaleAngularVelocity;
	float MaxAngularVelocity;
	float TimeToFade;
};
static_assert(sizeof(UR_SideSpin::AtomData) == 0x28, "Data type is of wrong size");
static_assert(sizeof(UR_SideSpin) == 0x2c, "Data type is of wrong size");

class UR_InitialSpin : public UpdateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		float Spin;
		bool  FirstUpdate;

		// BW1W120 00560140 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) { FirstUpdate = true; }

		// BW1W120 00560170 BW1M119 01429c50
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_INITIAL_SPIN_ATOM_DATA; }
		// BW1W120 00560180 BW1M119 01429ca0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 006973e0 BW1M119 01423750
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cdf50 BW1M119 0148a600
		virtual bool32_t Save(GameOSFile& file);
	};

	UR_InitialSpin(PersistentOwner* owner) : UpdateRule(owner)
	{
		ScaleAngularVelocity = 1.0f;
		MaxAngularVelocity = 1.0f;
		TimeToFade = 2.0f;
	}

	// BW1W120 006b1520 BW1M119 014668b0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069e490 BW1M119 0143e2d0
	virtual void ModifyAtomCore(AtomCore* core) const;

	float ScaleAngularVelocity;
	float MaxAngularVelocity;
	float TimeToFade;
};
static_assert(sizeof(UR_InitialSpin::AtomData) == 0x28, "Data type is of wrong size");
static_assert(sizeof(UR_InitialSpin) == 0x2c, "Data type is of wrong size");

class CreateRuleFusedSphericalExplode : public OnceOnlyCreateRule
{
public:
	CreateRuleFusedSphericalExplode(PersistentOwner* owner) : OnceOnlyCreateRule(owner)
	{
		NumAtoms = 100;
		MinSpeed = NULL;
		MaxSpeed = NULL;
		FuseTime = 1.0f;
		ScaleYSpeed = 1.0f;
		OnlyHemisphere = false;
		DisableParent = true;
	}

	// BW1W120 006b1580 BW1M119 01466490
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069f610 BW1M119 0143cb60
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	uint32_t        field_0x2c;
	uint32_t        field_0x30;
	uint32_t        field_0x34;
	long            NumAtoms;
	FloatProvider*  MinSpeed;
	FloatProvider*  MaxSpeed;
	float           FuseTime;
	float           ScaleYSpeed;
	bool            OnlyHemisphere;
	bool            DisableParent;
	uint8_t         field_0x4e;
	uint8_t         field_0x4f;
	PSysSoundAction SoundExplode;
};
static_assert(sizeof(CreateRuleFusedSphericalExplode) == 0x68, "Data type is of wrong size");

class UR_FireWorkSimple : public OnceOnlyCreateRule
{
public:
	// BW1W120 0069f810 BW1M119 0143c970
	UR_FireWorkSimple(PersistentOwner* owner);

	// BW1W120 006b17e0 BW1M119 014660a0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069f900 BW1M119 0143c320
	virtual void ModifyAtomCore(AtomCore* core) const;

	PSysSoundAction SoundExplode;
	long            NumAtomsMin;
	long            NumAtomsMax;
	long            BangGroup;
	float           SpeedMin;
	float           SpeedMax;
	float           FuseTimeMin;
	float           FuseTimeMax;
	float           PhiMin;
	float           PhiMax;
	float           ThetaRandomness;
	float           FracParentsVelocity;
};
static_assert(sizeof(UR_FireWorkSimple) == 0x70, "Data type is of wrong size");

class CreateRule_GameObjectRef : public AtomCreateRule
{
public:
	CreateRule_GameObjectRef(PersistentOwner* owner) : AtomCreateRule(owner)
	{
		Flags ^= 4;
		DoShower = false;
		Alpha = 255;
		OffsetY = 0.0f;
	}

	// BW1W120 006b1930 BW1M119 01465d90
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069ded0 BW1M119 0143eaa0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	// Not exposed as a property; the constructor shows a PSysSoundAction.
	PSysSoundAction Sound;
	bool            DoShower;
	uint8_t         field_0x45;
	uint8_t         field_0x46;
	uint8_t         field_0x47;
	long            Alpha;
	float           OffsetY;
};
static_assert(sizeof(CreateRule_GameObjectRef) == 0x50, "Data type is of wrong size");

class UR_FollowParent : public UpdateRule
{
public:
	UR_FollowParent(PersistentOwner* owner) : UpdateRule(owner) { UseParentsDrawOffset = false; }

	// BW1W120 006b1990 BW1M119 01465c50
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069fd80 BW1M119 0143c0f0
	virtual void ModifyAtomCore(AtomCore* core) const;

	bool    UseParentsDrawOffset;
	uint8_t field_0x21;
	uint8_t field_0x22;
	uint8_t field_0x23;
};
static_assert(sizeof(UR_FollowParent) == 0x24, "Data type is of wrong size");

class UR_FollowCastPosn : public UpdateRule
{
public:
	UR_FollowCastPosn(PersistentOwner* owner) : UpdateRule(owner) {}

	// BW1W120 006b19c0 BW1M119 01465b20
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069fe30 BW1M119 01025910
	virtual void ModifyAtomCore(AtomCore* core) const;
};
static_assert(sizeof(UR_FollowCastPosn) == 0x20, "Data type is of wrong size");

class UR_HandSprinkle : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool  FirstUpdate;
		float Age;

		// BW1W120 0055f8e0 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier), Age(0.0f)
		{
			FirstUpdate = true;
		}

		// BW1W120 0055f910 BW1M119 01426cf0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_HAND_SPRINKLE_COLLECTION_DATA; }
		// BW1W120 0055f920 BW1M119 01426d40
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 0069fef0 BW1M119 0143c000
		virtual ~CollectionData();
		// BW1W120 00699c00 BW1M119 01420b30
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006d05e0 BW1M119 01487b80
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 0069ff00 BW1M119 0143be80
	UR_HandSprinkle(PersistentOwner* owner);

	// BW1W120 006b19d0 BW1M119 01465700
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a0220 BW1M119 0143b960
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float TotalTime;
	float HeightToRaise;
	float AngleToRaise;
	float FracToCloseDownOn;
	float InitSpeedYHumanPlayerCasting;
	bool  ClampHand;

	// BW1W120 006a0180 BW1M119 0143bda0
	void KeyPointsGetArray(GJArray<float>* array);
	// BW1W120 006a00b0 BW1M119 0143be10
	void KeyPointsSetArray(const GJArray<float>& array);

	KPSplineInterpolator<float> KeyPoints;
};
static_assert(sizeof(UR_HandSprinkle::CollectionData) == 0x28, "Data type is of wrong size");
static_assert(sizeof(UR_HandSprinkle) == 0x50, "Data type is of wrong size");

class UR_FollowLocalHand : public UpdateRule
{
public:
	UR_FollowLocalHand(PersistentOwner* owner) : UpdateRule(owner) { UseGraspPos = true; }

	// BW1W120 006b1b90 BW1M119 014655c0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069a6a0 BW1M119 0142e000
	virtual void ModifyAtomCore(AtomCore* core) const;

	bool    UseGraspPos;
	uint8_t field_0x21;
	uint8_t field_0x22;
	uint8_t field_0x23;
};
static_assert(sizeof(UR_FollowLocalHand) == 0x24, "Data type is of wrong size");

class UR_CreatureSpell : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool                FirstUpdate;
		GTPointer<Creature> Target;

		// BW1W120 00560560 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier)
		{
			FirstUpdate = true;
			Target = NULL;
		}

		// BW1W120 00560590 BW1M119 01428d20
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_CREATURE_SPELL_COLLECTION_DATA; }
		// BW1W120 005605a0 BW1M119 01428d70
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00698030 BW1M119 01422530
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006ceb40 BW1M119 01489630
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 00677e70 BW1M119 013f4d50
	UR_CreatureSpell(PersistentOwner* owner);

	// BW1W120 006b1bc0 BW1M119 014652e0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 00677f90 BW1M119 013f4980
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	PSysSoundAction SoundCreatureSpell;
	PSysSoundAction SoundCreatureSpellCast;
};
static_assert(sizeof(UR_CreatureSpell::CollectionData) == 0x2c, "Data type is of wrong size");
static_assert(sizeof(UR_CreatureSpell) == 0x5c, "Data type is of wrong size");

class UR_CreatureSpellItch : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool FirstUpdate;

		// BW1W120 005605e0 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier)
		{
			FirstUpdate = true;
		}

		// BW1W120 00560610 BW1M119 01428bb0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_CREATURE_SPELL_ITCH_COLLECTION_DATA; }
		// BW1W120 00560620 BW1M119 01428c10
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 006980e0 BW1M119 01422480
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cebf0 BW1M119 01489580
		virtual bool32_t Save(GameOSFile& file);
	};

	UR_CreatureSpellItch(PersistentOwner* owner) : AtomCreateRule(owner)
	{
		NumAtoms = 5;
		PauseBeforeGotoCreature = 5.0f;
		OrbitSpeed = 1.0f;
	}

	// BW1W120 006b1c00 BW1M119 01464fd0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006781a0 BW1M119 013f43b0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	long  NumAtoms;
	float PauseBeforeGotoCreature;
	float OrbitSpeed;
};
static_assert(sizeof(UR_CreatureSpellItch::CollectionData) == 0x24, "Data type is of wrong size");
static_assert(sizeof(UR_CreatureSpellItch) == 0x38, "Data type is of wrong size");

class UR_CreatureSpellFreeze : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool FirstUpdate;
		long NumEmitted;
		long EmitTime;

		// BW1W120 00560660 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier)
			: BaseCollectionModifierData(modifier), NumEmitted(0), EmitTime(0)
		{
			FirstUpdate = true;
		}

		// BW1W120 00560690 BW1M119 01428a40
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_CREATURE_SPELL_FREEZE_COLLECTION_DATA; }
		// BW1W120 005606a0 BW1M119 01428aa0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00698140 BW1M119 014223b0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cec50 BW1M119 014894b0
		virtual bool32_t Save(GameOSFile& file);
	};

	UR_CreatureSpellFreeze(PersistentOwner* owner) : AtomCreateRule(owner)
	{
		Flags ^= 4;
		MaxAtoms = 20;
		DieAge = 5.0f;
		InitSpeed = 10.0f;
		MinHeight = 5.0f;
	}

	// BW1W120 006b1c60 BW1M119 01464ca0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 00678610 BW1M119 013f3df0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	long  MaxAtoms;
	float DieAge;
	float InitSpeed;
	float MinHeight;
};
static_assert(sizeof(UR_CreatureSpellFreeze::CollectionData) == 0x2c, "Data type is of wrong size");
static_assert(sizeof(UR_CreatureSpellFreeze) == 0x3c, "Data type is of wrong size");

class UR_CreatureSpellGeneric : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		LHPoint Start;
		LHPoint End;
		bool    FirstUpdate;
		long    NumEmitted;
		long    EmitTime;

		// BW1W120 005606e0 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier)
			: BaseCollectionModifierData(modifier), NumEmitted(0), EmitTime(0)
		{
			Start = End = LHPoint(0.0f, 0.0f, 0.0f);
			FirstUpdate = true;
		}

		// BW1W120 00560740 BW1M119 01428e80
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_CREATURE_SPELL_GENERIC_COLLECTION_DATA; }
		// BW1W120 00560750 BW1M119 01428ee0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00697ea0 BW1M119 01422660
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006ce9a0 BW1M119 01489750
		virtual bool32_t Save(GameOSFile& file);
	};

	class AtomData : public BaseAtomModifierData
	{
	public:
		float Theta;
		float Phi;
		float ThetaSpeed;
		float PhiSpeed;
		float BaseScale;

		// BW1W120 00560760 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier)
			: BaseAtomModifierData(modifier), Theta(0), Phi(0), ThetaSpeed(0), PhiSpeed(1.0f), BaseScale(1.0f)
		{
		}

		// BW1W120 005607a0 BW1M119 01428f40
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_CREATURE_SPELL_GENERIC_ATOM_DATA; }
		// BW1W120 005607b0 BW1M119 01428f90
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00697d60 BW1M119 01422750
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006ce850 BW1M119 01489840
		virtual bool32_t Save(GameOSFile& file);
	};

	UR_CreatureSpellGeneric(PersistentOwner* owner) : AtomCreateRule(owner)
	{
		Flags ^= 4;
		NumAtoms = 10;
		ThetaSpeed = 2.0f;
		PhiSpeed = 1.0f;
		EmitDuration = 2.0f;
		PositionBlendDuration = 2.0f;
		DelayBeforeEmit = 1.0f;
		TaperFrac = 1.0f;
		OscillationAmplitude = 0.2f;
		OscillationAgeScale = 1.0f;
	}

	// BW1W120 006b1cd0 BW1M119 01464940
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 00678d50 BW1M119 013f2ba0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	long  NumAtoms;
	float EmitDuration;
	float PhiSpeed;
	float ThetaSpeed;
	float PositionBlendDuration;
	float DelayBeforeEmit;
	float TaperFrac;
	float OscillationAmplitude;
	float OscillationAgeScale;
};
static_assert(sizeof(UR_CreatureSpellGeneric::CollectionData) == 0x44, "Data type is of wrong size");
static_assert(sizeof(UR_CreatureSpellGeneric::AtomData) == 0x34, "Data type is of wrong size");
static_assert(sizeof(UR_CreatureSpellGeneric) == 0x50, "Data type is of wrong size");

class UR_CreatureSpellCompassion : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool FirstUpdate;
		long NumEmitted;
		long EmitTime;

		// BW1W120 00560820 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier)
			: BaseCollectionModifierData(modifier), NumEmitted(0), EmitTime(0)
		{
			FirstUpdate = true;
		}

		// BW1W120 00560850 BW1M119 01429150
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_CREATURE_SPELL_COMPASSION_COLLECTION_DATA; }
		// BW1W120 00560860 BW1M119 014291b0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00697c80 BW1M119 01422830
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006ce770 BW1M119 01489920
		virtual bool32_t Save(GameOSFile& file);
	};

	UR_CreatureSpellCompassion(PersistentOwner* owner) : AtomCreateRule(owner)
	{
		Flags ^= 4;
		MaxAtoms = 20;
		DieAge = 5.0f;
		InitSpeed = 10.0f;
	}

	// BW1W120 006b1d70 BW1M119 01464620
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 00678a50 BW1M119 013f3960
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	long  MaxAtoms;
	float DieAge;
	float InitSpeed;
};
static_assert(sizeof(UR_CreatureSpellCompassion::CollectionData) == 0x2c, "Data type is of wrong size");
static_assert(sizeof(UR_CreatureSpellCompassion) == 0x38, "Data type is of wrong size");

class UR_FollowTargets : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool FirstUpdate;

		// BW1W120 005601c0 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier)
		{
			FirstUpdate = true;
		}

		// BW1W120 005601f0 BW1M119 01427290
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_FOLLOW_TARGETS_COLLECTION_DATA; }
		// BW1W120 00560200 BW1M119 014272e0
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00699780 BW1M119 01421110
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006d0290 BW1M119 01488200
		virtual bool32_t Save(GameOSFile& file);
	};

	class AtomData : public BaseAtomModifierData
	{
	public:
		GTPointer<GameThingWithPos> Target;

		// BW1W120 00560210 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) { Target = NULL; }

		// BW1W120 00560240 BW1M119 01429840
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_FOLLOW_TARGETS_ATOM_DATA; }
		// BW1W120 00560250 BW1M119 01429890
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00697600 BW1M119 014234b0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006ce170 BW1M119 0148a370
		virtual bool32_t Save(GameOSFile& file);
	};

	UR_FollowTargets(PersistentOwner* owner) : AtomCreateRule(owner)
	{
		Flags ^= 4;
		RemoveTargetFromManager = true;
		RemoveAtomWhenTargetDies = false;
		UseLHPointTargets = false;
		SoundOneOnly = true;
	}

	// BW1W120 006b1dd0 BW1M119 01464310
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a04b0 BW1M119 0143b3a0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	bool            RemoveTargetFromManager;
	bool            RemoveAtomWhenTargetDies;
	bool            UseLHPointTargets;
	bool            SoundOneOnly;
	PSysSoundAction SoundCreate;
};
static_assert(sizeof(UR_FollowTargets::CollectionData) == 0x24, "Data type is of wrong size");
static_assert(sizeof(UR_FollowTargets::AtomData) == 0x28, "Data type is of wrong size");
static_assert(sizeof(UR_FollowTargets) == 0x48, "Data type is of wrong size");

class UR_HealSpellChakra : public AtomCreateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		Object*           ListedTarget;
		GTPointer<Object> Target;
		bool              Finished;
		bool              FirstUpdate;
		bool              SoundStarted;
		float             TargetRadius;
		float             TargetHeight;

		// BW1W120 006a0920 BW1M119 0143b170
		AtomData(const AtomCollectionModifier* modifier);

		// BW1W120 006a0960 BW1M119 01429fb0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_HEAL_SPELL_CHAKRA_ATOM_DATA; }
		// BW1W120 006a0970 BW1M119 0142a000
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 006a09a0 BW1M119 0143afc0
		virtual ~AtomData();
		// BW1W120 00697140 BW1M119 01423970
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cdcb0 BW1M119 0148a820
		virtual bool32_t Save(GameOSFile& file);

		// BW1W120 006a0a60 BW1M119 inlined
		void SetTarget(Object* target);
	};

	// BW1W120 006a0810 BW1M119 0143b280
	UR_HealSpellChakra(PersistentOwner* owner);

	// BW1W120 006b1e40 BW1M119 01463f40
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a0b20 BW1M119 0143a950
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	// BW1W120 006a0ab0 BW1M119 inlined
	void GetTargetPos(Object* target, LHPoint* pos) const;
	// BW1W120 006a0e30 BW1M119 0143a6d0
	void ModifySubCollection(AtomCollection* collection, AtomData* data) const;

	bool            ScalePropObjectSize;
	bool            TakeCentrePos;
	uint8_t         field_0x2e;
	uint8_t         field_0x2f;
	PSysSoundAction SoundHeal;
	float           SoundSpacing;
	float           ScaleRadius;
	float           ScaleHeight;
	float           MaxAlpha;
	float           AtomAgeMaxAlpha;
	float           AtomAgeZeroAlpha;
	long            SpecularColorR;
	long            SpecularColorG;
	long            SpecularColorB;
};
static_assert(sizeof(UR_HealSpellChakra) == 0x6c, "Data type is of wrong size");

class UR_Trail : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool                              FirstUpdate;
		GJCircularArray<PosScaleRotation> Trail;

		// BW1W120 005602c0 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier)
		{
			FirstUpdate = true;
		}

		// BW1W120 00560300 BW1M119 01427140
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_TRAIL_COLLECTION_DATA; }
		// BW1W120 00560310 BW1M119 01427190
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 006997e0 BW1M119 01420f80
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006d02f0 BW1M119 01487fd0
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 006a4030 BW1M119 01436350
	UR_Trail(PersistentOwner* owner);

	// BW1W120 006b1f60 BW1M119 01463b40
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a40f0 BW1M119 014361d0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	// BW1W120 006a41b0 BW1M119 01436040
	void MakeTrail(AtomCollection* collection, CollectionData* data) const;
	// BW1W120 006a4280 BW1M119 01435790
	void UpdateTrail(AtomCollection* collection, CollectionData* data) const;

	float   MaxTrailLength;
	long    NumAtoms;
	long    NumGameTurnsToSpreadOver;
	long    TrailGroup;
	long    HeadGroup;
	bool    UseNonLinearSpacing;
	bool    UseAlpha;
	bool    UseScaling;
	bool    UseCombinedParentScale;
	bool    UseParentAlpha;
	bool    ModifyAlpha;
	bool    ModifyScaling;
	bool    InitTrailUsingVelocity;
	bool    ScaleMaxTrailLengthWithParent;
	bool    UseParentsDrawOffset;
	uint8_t field_0x4a;
	uint8_t field_0x4b;
	float   FadeTailAlpha;
	float   FadeTailScale;
};
static_assert(sizeof(UR_Trail::CollectionData) == 0x34, "Data type is of wrong size");
static_assert(sizeof(UR_Trail) == 0x54, "Data type is of wrong size");

class UR_ManaPathNew : public AtomCreateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		LHPoint               End;
		LHPoint               Start;
		LHPoint               Side;
		SimpleSpline<LHPoint> Path;
		float                 Distance;
		float                 NoiseAmplitude;
		float                 NoiseFrequency;
		float                 NoiseOffset;
		float                 PathFraction;

		// BW1W120 0055f470 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) { PathFraction = 0.0f; }

		// BW1W120 0069ac70 BW1M119 inlined
		void InitNoise(const UR_ManaPathNew* rule);

		// BW1W120 0055f4a0 BW1M119 0142b8e0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_MANA_PATH_NEW_ATOM_DATA; }
		// BW1W120 0055f4b0 BW1M119 0142b930
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00695fc0 BW1M119 01424be0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006ccb10 BW1M119 0148ba40
		virtual bool32_t Save(GameOSFile& file);
	};

	UR_ManaPathNew(PersistentOwner* owner) : AtomCreateRule(owner)
	{
		NoiseFrequency = 1.0f;
		NoiseAmplitude = 1.0f;
		GlowPosSpeed = 0.2f;
		GlowLength = 10.0f;
		TimeToTravel = 2.0f;
		Gain = 0.5f;
		UseConstantSpeed = true;
		Height = 0.3f;
	}

	// BW1W120 006b20b0 BW1M119 014637c0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069acd0 BW1M119 01081bc0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;
	// BW1W120 0069b2a0 BW1M119 01430050
	void UpdatePos(AtomCore* core, AtomData* data) const;

	float   GlowPosSpeed;
	float   GlowLength;
	float   NoiseFrequency;
	float   NoiseAmplitude;
	float   Gain;
	float   Height;
	float   TimeToTravel;
	bool    UseConstantSpeed;
	uint8_t field_0x49;
	uint8_t field_0x4a;
	uint8_t field_0x4b;
};
static_assert(sizeof(UR_ManaPathNew::AtomData) == 0x88, "Data type is of wrong size");
static_assert(sizeof(UR_ManaPathNew) == 0x4c, "Data type is of wrong size");

class UR_BeliefSprite : public AtomCreateRule
{
public:
	struct BeliefSpriteInf
	{
		uint32_t      field_0x0;
		LHPoint       Position;
		long          Value; /* 0x10 */
		unsigned long Colour;
	};

	// BW1W120 00d4ed00 BW1M119 01b42a40
	static GJVector<BeliefSpriteInf> BeliefSprites;

	class AtomData : public BaseAtomModifierData
	{
	public:
		LHPoint Origin;
		uint8_t Alpha;

		// BW1W120 0055f4f0 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) {}

		// BW1W120 0055f520 BW1M119 0142ba30
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_BELIEF_SPRITE_ATOM_DATA; }
		// BW1W120 0055f530 BW1M119 0142ba80
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00695f20 BW1M119 01424d00
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cca70 BW1M119 0148bb60
		virtual bool32_t Save(GameOSFile& file);
	};

	UR_BeliefSprite(PersistentOwner* owner) : AtomCreateRule(owner)
	{
		RiseSpeed = 10.0f;
		MaxWiggleOffset = 10.0f;
		NoiseFreq = 1.0f;
		ScaleMax = 1.0f;
		ScaleFreq = 1.0f;
		AgeAtMaxOffset = 2.0f;
		UseLinearNoise = true;
		ScaleMin = 0.3f;
		AlphaMin = 20;
		AlphaMax = 150;
		ValueAlphaMin = 10;
		ValueAlphaMax = 100;
		FadeTimeStart = 1.5f;
		FadeTimeEnd = 2.5f;
	}

	// BW1W120 0069b720 BW1M119 0142ff30
	static void OnClearMap();

	// BW1W120 006b2180 BW1M119 01463390
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069b750 BW1M119 01082650
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float           RiseSpeed;
	float           DieAge;
	float           MaxWiggleOffset;
	float           AgeAtMaxOffset;
	float           NoiseFreq;
	float           ScaleMax;
	float           ScaleMin;
	float           ScaleFreq;
	float           FadeTimeStart;
	float           FadeTimeEnd;
	long            AlphaMin;
	long            AlphaMax;
	long            ValueAlphaMin;
	long            ValueAlphaMax;
	bool            UseLinearNoise;
	uint8_t         field_0x65;
	uint8_t         field_0x66;
	uint8_t         field_0x67;
	PSysSoundAction SoundOfBelief;
};
static_assert(sizeof(UR_BeliefSprite::AtomData) == 0x30, "Data type is of wrong size");
static_assert(sizeof(UR_BeliefSprite) == 0x80, "Data type is of wrong size");

class UR_TownCentreBelief : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		TownCentre* Centre;
		bool        FirstUpdate;

		// BW1W120 0069c6f0 BW1M119 01430650
		virtual ~CollectionData() {}

		// BW1W120 0069c680 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier), Centre(NULL)
		{
			FirstUpdate = true;
		}
	};

	class AtomData : public BaseAtomModifierData
	{
	public:
		unsigned long PlayerNumber;
		float         Angle;
		float         Tilt;
		float         SpeedPhase;
		float         TimeToNextFight;
		float         FightAge;
		float         FightDuration;

		// BW1W120 0069c720 BW1M119 014305a0
		virtual ~AtomData() {}

		// BW1W120 0069c6b0 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier), PlayerNumber(0)
		{
			Angle = Tilt = 0.0f;
			SpeedPhase = 0.0f;
			TimeToNextFight = 0.0f;
			FightAge = 0.0f;
			FightDuration = 0.0f;
		}
	};

	UR_TownCentreBelief(PersistentOwner* owner) : AtomCreateRule(owner)
	{
		// Assignment order from the BW1M119 constructor (inlined into 0144df00).
		Flags ^= 4;
		AngleSpeedPhaseSpeed = 0.2f;
		GroupFightSparkle = -1;
		GroupPlayerSymbol = -1;
		FixedScale = 1.0f;
		UseFixedScale = true;
		RadiusAt0 = 10.0f;
		RadiusAt1 = 2.0f;
		SpeedAt0 = 2.0f;
		SpeedAt1 = 10.0f;
		ScaleAt0 = 0.0f;
		ScaleAt1 = 1.0f;
		HeightAt0 = 20.0f;
		HeightAt1 = 0.0f;
		HeightPerLevel = 2.0f;
		TimeBetweenFightsAt0 = 10.0f;
		TimeBetweenFightsAt1 = 5.0f;
		FightDurationAt0 = 1.0f;
		FightDurationAt1 = 2.0f;
		SpeedUpDuringFight = 2.0f;
		FightFracWhenEmitting = 0.2f;
	}

	// BW1W120 006b22f0 BW1M119 01462ef0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 0069bf30 BW1M119 010592d0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float   RadiusAt0;
	float   RadiusAt1;
	float   SpeedAt0;
	float   SpeedAt1;
	float   ScaleAt0;
	float   ScaleAt1;
	float   HeightAt0;
	float   HeightAt1;
	float   HeightPerLevel;
	float   FixedScale;
	bool    UseFixedScale;
	uint8_t field_0x55;
	uint8_t field_0x56;
	uint8_t field_0x57;
	float   TimeBetweenFightsAt0;
	float   TimeBetweenFightsAt1;
	float   FightDurationAt0;
	float   FightDurationAt1;
	float   FightFracWhenEmitting;
	float   AngleSpeedPhaseSpeed;
	float   SpeedUpDuringFight;
	long    GroupFightSparkle;
	long    GroupPlayerSymbol;
};
static_assert(sizeof(UR_TownCentreBelief::CollectionData) == 0x28, "Data type is of wrong size");
static_assert(sizeof(UR_TownCentreBelief::AtomData) == 0x3c, "Data type is of wrong size");
static_assert(sizeof(UR_TownCentreBelief) == 0x7c, "Data type is of wrong size");

#define LIGHTNING_FORK_FLICKER_NUM_ALPHAS 6

class LightningForkFlicker : public AtomCollectionModifier
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		float NextFlickerTime;

		// BW1W120 00560360 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier)
			: BaseCollectionModifierData(modifier), NextFlickerTime(0.0f)
		{
		}

		// BW1W120 00560390 BW1M119 01426fc0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_LIGHTNING_FORK_FLICKER_COLLECTION_DATA; }
		// BW1W120 005603a0 BW1M119 01427020
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00699a60 BW1M119 01420ed0
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006d0430 BW1M119 01487f20
		virtual bool32_t Save(GameOSFile& file);
	};

	LightningForkFlicker(PersistentOwner* owner) : AtomCollectionModifier(owner) { FlickerFreq = 1.0f; }

	// BW1W120 006b24d0 BW1M119 01462dc0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a1000 BW1M119 0143a340
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float FlickerFreq;
};
static_assert(sizeof(LightningForkFlicker::CollectionData) == 0x24, "Data type is of wrong size");
static_assert(sizeof(LightningForkFlicker) == 0x24, "Data type is of wrong size");

#define LIGHTNING_MIN_SPLIT             0.2f
#define LIGHTNING_SPLIT_RANGE           0.4f
#define LIGHTNING_SHIELD_RADIUS         2.5f
#define LIGHTNING_COMBINED_STRENGTH     2.0f
#define LIGHTNING_MIN_ALPHA             128
#define LIGHTNING_ARC_DELAY             0.2f
#define LIGHTNING_RANDOM_RADIUS_SCALE   0.6f
#define LIGHTNING_TARGET_HEIGHT         2.0f
#define LIGHTNING_COMMON_FORK_FRACTION  0.7f
#define LIGHTNING_COMMON_ANGLE_FRACTION 0.33f
#define LIGHTNING_CREATURE_FIZZ_LIMIT   0.5f

class UR_Lightning : public AtomCreateRule
{
public:
	// BW1W120 006900b0 BW1M119 0141dd30
	UR_Lightning(PersistentOwner* owner);

	// BW1W120 006b2500 BW1M119 01462820
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006914b0 BW1M119 0141c4e0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	long             MaxLightningObjects;
	long             MinLightningObjects;
	long             MaxLightningObjectsAtOnce;
	long             LightMapGroup;
	long             MaxJointsPerFork;
	long             ForkGroup;
	long             CommonGlowGroup;
	long             NumTexturesToTile;
	float            AverageLightmapLife;
	float            SplitAngle;
	float            RandomFrac;
	float            ForkScale;
	float            field_0x5c;
	float            CommonForkScale;
	FloatProvider*   FP_ForkScale;
	FloatProvider*   SearchRadius;
	float            DefaultSearchRadius;
	ParticleCreator* PCreatorLightMapAtom;
	bool             TakeTargetsFromManager;
	bool             CastingFromHand;
	bool             RenewTargetsOnMove;
	uint8_t          field_0x77;
	float            RenewTargetsOnMoveFrac;
	float            RenewSearchEvery;
	PSysSoundAction  SoundLightning;
	// BW1W120 006914c0 BW1M119 0141c140
	bool ActualModify(AtomCollection* collection) const;
	// BW1W120 006901e0 BW1M119 0141d4a0
	void FindTargetsInTriangle(AtomCollection* collection, UR_Lightning_CollectionData* data) const;
	// BW1W120 00690880 BW1M119 0141cfa0
	void FindTargetsInCircle(AtomCollection* collection, UR_Lightning_CollectionData* data) const;
	// BW1W120 00690c70 BW1M119 0141cc80
	void FindTargetsFromManager(AtomCollection* collection, UR_Lightning_CollectionData* data) const;
	// BW1W120 00691e80 BW1M119 inlined
	void CreateLightMapAtom(PSysManager* manager, const LHPoint& pos) const;
	// BW1W120 00691ed0 BW1M119 inlined
	void CreateObjectArc(PSysManager* manager, UR_Lightning_CollectionData* data, LightningObjectInfo& info) const;
	// BW1W120 00691f30 BW1M119 0141a730
	void RecursiveUpdateForkStructure(long depth, UR_Lightning_CollectionData* data, CollectionAndOwnership& fork,
	                                  const LHPoint& start, const GJVector<long>& targets, float scale) const;
	// BW1W120 00690f50 BW1M119 0141c850
	void CreateTargets(AtomCollection* collection, UR_Lightning_CollectionData* data) const;
	// BW1W120 00691390 BW1M119 inlined
	void RenewTargets(AtomCollection* collection, UR_Lightning_CollectionData* data) const;
	// BW1W120 006916b0 BW1M119 0141bc50
	void CheckForCommonLightning(AtomCollection* collection, UR_Lightning_CollectionData* data) const;
	// BW1W120 00691b80 BW1M119 inlined
	bool IsCastingFromHand(PSysManager* manager) const;
	// BW1W120 00691190 BW1M119 0141c590
	void CreateForkStructure(AtomCollection* collection, UR_Lightning_CollectionData* data) const;
	// BW1W120 00691bb0 BW1M119 0141b700
	void UpdateForkStructure(AtomCollection* collection, UR_Lightning_CollectionData* data) const;
	// BW1W120 00690090 BW1M119 inlined
	bool IsValidTarget(GameThingWithPos* thing) const;
	// BW1W120 006901d0 BW1M119 inlined
	float GetSearchRadius() const;
};
static_assert(sizeof(UR_Lightning) == 0x98, "Data type is of wrong size");

#define LIGHTNING_STRIKE_MAX_ATOMS     50
#define LIGHTNING_STRIKE_MIN_DURATION  0.4f
#define LIGHTNING_STRIKE_MAX_DURATION  0.8f
#define LIGHTNING_STRIKE_LOUD_CHANCE   0.3f
#define LIGHTNING_STRIKE_MEDIUM_CHANCE 0.75f
enum LIGHTNING_STRIKE_LEVEL
{
	LIGHTNING_STRIKE_LEVEL_QUIET = 1,
	LIGHTNING_STRIKE_LEVEL_MEDIUM,
	LIGHTNING_STRIKE_LEVEL_LOUD
};

class UR_LightningStrike : public AtomCreateRule
{
public:
	class LightningStrikeInf
	{
	public:
		LHPoint Position;
		float   Radius;
	};

	// BW1W120 00d4ec30 BW1M119 01b4295c
	static GJVector<LightningStrikeInf> LightningStrikes;
	// BW1W120 00693770 BW1M119 01419af0
	static void OnClearMap();

	class AtomData : public BaseAtomModifierData
	{
	public:
		// BW1W120 00d4ec88 BW1M119 01b4297c
		static long NumInstances;

		LHPoint Position;
		float   Duration;

		// BW1W120 00693a40 BW1M119 0141e2f0
		virtual ~AtomData() { NumInstances--; }

		// BW1W120 00693a00 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier), Position(0, 0, 0)
		{
			NumInstances++;
		}
	};

	// BW1W120 00693650 BW1M119 01419b50
	UR_LightningStrike(PersistentOwner* owner);

	// BW1W120 006b28b0 BW1M119 01462550
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006937a0 BW1M119 01082da0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	PSysSoundAction SoundLightning;
};
static_assert(sizeof(UR_LightningStrike) == 0x44, "Data type is of wrong size");

class UR_SimpleBeam : public AtomCreateRule
{
public:
	class SubCollectionData : public BaseCollectionModifierData
	{
	public:
		KPSplineInterpolator<LHPoint> Spline;
		long                          Index;
		bool32_t                      Active;

		// BW1W120 0055f160 BW1M119 inlined
		SubCollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier), Index(0)
		{
			Active = true;
		}

		// BW1W120 0055f1a0 BW1M119 01429620
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_SIMPLE_BEAM_SUB_COLLECTION_DATA; }
		// BW1W120 0055f1b0 BW1M119 01429670
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 0055f240 BW1M119 014296c0
		virtual ~SubCollectionData() {}
		// BW1W120 00697670 BW1M119 01423110
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006ce1e0 BW1M119 0148a050
		virtual bool32_t Save(GameOSFile& file);
	};

	class AtomData : public BaseAtomModifierData
	{
	public:
		GTPointer<GameThingWithPos> Target;
		LHPoint                     field_0x28;
		LHPoint                     field_0x34;

		// BW1W120 0055f110 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) {}

		// BW1W120 0055f140 BW1M119 0142b1d0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_SIMPLE_BEAM_ATOM_DATA; }
		// BW1W120 0055f150 BW1M119 0142b220
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00696850 BW1M119 01424590
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cd3b0 BW1M119 0148b410
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 00675c50 BW1M119 013f0e70
	UR_SimpleBeam(PersistentOwner* owner);

	// BW1W120 006b28e0 BW1M119 01462180
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006760e0 BW1M119 013f03a0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	// BW1W120 00675d00 BW1M119 013f08b0
	void ModifiySubCollection(AtomCollection* collection, AtomData* data) const;

	long     MaxJointsPerFork;
	uint32_t field_0x30;
	long     NumSplinePoints;
	long     NumBeams;
	long     BeamGroup;
	float    WiggleFreq;
	float    WiggleSpeed;
	float    SpeedV;
	float    MinHeight;
	float    RandomFrac;
	float    ForkScaleMin;
	float    ForkScaleMax;
};
static_assert(sizeof(UR_SimpleBeam::AtomData) == 0x40, "Data type is of wrong size");
static_assert(sizeof(UR_SimpleBeam::SubCollectionData) == 0x34, "Data type is of wrong size");
static_assert(sizeof(UR_SimpleBeam) == 0x5c, "Data type is of wrong size");

class UR_Rope : public UpdateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool    FirstUpdate;
		LHPoint WindDirection;

		// BW1W120 00684430 BW1M119 01409100
		virtual ~CollectionData();

		// BW1W120 006843e0 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier);
	};

	UR_Rope(PersistentOwner* owner) : UpdateRule(owner)
	{
		RopeLength = 50.0f;
		Stiffness = 0.1f;
		Damping = 0.1f;
		Gravity = 10.0f;
		AverageDirections = 0.2f;
		TimeSlowdown = 1.0f;
	}

	// BW1W120 00684440 BW1M119 01409080
	virtual void OnLoaded();
	// BW1W120 006b29f0 BW1M119 01461fe0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006844a0 BW1M119 01408710
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float RopeLength;
	float Stiffness;
	float Damping;
	float Gravity;
	float AverageDirections;
	float TimeSlowdown;
};
static_assert(sizeof(UR_Rope) == 0x38, "Data type is of wrong size");

#define OBJECT_ARCER_POINT_COUNT 5

#define OBJECT_ARCER_MAX_ATOMS 100

class UR_ObjectArcer : public AtomCreateRule
{
public:
	class ObjectArcerInf
	{
	public:
		GTPointer<Object> Target;
	};

	// BW1W120 00d4ec48 BW1M119 01b42980
	static GJVector<ObjectArcerInf> ObjectArcers;
	// BW1W120 00692f30 BW1M119 0141a230
	static void OnClearMap();

	class AtomData : public BaseAtomModifierData
	{
	public:
		// BW1W120 00d4ec84 BW1M119 01b429a0
		static long NumInstances;

		// BW1W120 006935e0 BW1M119 0141e210
		virtual ~AtomData() { NumInstances--; }

		// BW1W120 00693590 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier)
		{
			NumInstances++;
			TicksUntilUpdate = 0;
		}

		// BW1W120 00692f60 BW1M119 inlined
		void ValidateTarget();

		ObjectArcerInf    Arc;
		GJVector<LHPoint> Points;
		GJVector<LHPoint> Tangents;
		long              TicksUntilUpdate;
		LHPoint           Start;
		LHPoint           End;
		LHPoint           StartTangent;
		LHPoint           EndTangent;
	};

	UR_ObjectArcer(PersistentOwner* owner) : AtomCreateRule(owner)
	{
		AverageTicksPerUpdate = 10;
		RandomFrac = 0.1f;
		ScaleTangents = 1.0f;
		RandomTangents = 0.2f;
		JointsPerArc = 19;
		ChainCreator = NULL;
	}

	// BW1W120 006b2a90 BW1M119 01461c40
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006933e0 BW1M119 010821b0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	// BW1W120 00692ad0 BW1M119 inlined
	void ModifySubCollection(AtomCollection* collection, AtomData* data) const;
	// BW1W120 00692b00 BW1M119 0141a610
	void CreateArc(AtomCollection* collection) const;
	// BW1W120 00692b80 BW1M119 0141a290
	void UpdateArc(AtomCollection* collection, AtomData* data) const;
	// BW1W120 006930a0 BW1M119 01419df0
	void SetUpArcPoints(AtomData* data) const;
	// BW1W120 00693350 BW1M119 inlined
	void PickArcPoints(AtomData* data) const;

	long             AverageTicksPerUpdate;
	float            RandomFrac;
	float            ScaleTangents;
	float            RandomTangents;
	long             JointsPerArc;
	ParticleCreator* ChainCreator;
};
static_assert(sizeof(UR_ObjectArcer) == 0x44, "Data type is of wrong size");

class UR_BankedTurning : public UpdateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		bool FirstUpdate;

		// BW1W120 0055f860 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) { FirstUpdate = true; }

		// BW1W120 0055f890 BW1M119 0142a8e0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_BANKED_TURNING_ATOM_DATA; }
		// BW1W120 0055f8a0 BW1M119 0142a930
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00696d30 BW1M119 01424030
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cd890 BW1M119 0148aec0
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 006a1380 BW1M119 null
	virtual void ModifyAtomCore(AtomCore* core) const;
};
static_assert(sizeof(UR_BankedTurning::AtomData) == 0x24, "Data type is of wrong size");

class UR_Plasma : public AtomCreateRule
{
public:
	class SubCollectionData : public BaseCollectionModifierData
	{
	public:
		KPSplineInterpolator<LHPoint> Spline;
		long                          Index;
		bool32_t                      Active;

		// BW1W120 0055f2f0 BW1M119 inlined
		SubCollectionData(const AtomCollectionModifier* modifier) : BaseCollectionModifierData(modifier), Index(0)
		{
			Active = true;
		}

		// BW1W120 0055f330 BW1M119 0142b640
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_PLASMA_SUB_COLLECTION_DATA; }
		// BW1W120 0055f340 BW1M119 0142b690
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 0055f3a0 BW1M119 0142b6e0
		virtual ~SubCollectionData() {}
		// BW1W120 006963e0 BW1M119 01424a20
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006ccf60 BW1M119 0148b880
		virtual bool32_t Save(GameOSFile& file);
	};

	class AtomData : public BaseAtomModifierData
	{
	public:
		LHPoint  field_0x20;
		LHPoint  field_0x2c;
		LHPoint  field_0x38;
		LHPoint  field_0x44;
		uint32_t field_0x50;
		uint32_t field_0x54;
		uint8_t  field_0x58;

		// BW1W120 0055f350 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) {}

		// BW1W120 0055f380 BW1M119 0142b5c0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_PLASMA_ATOM_DATA; }
		// BW1W120 0055f390 BW1M119 0142b600
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00696570 BW1M119 01424940
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cd0c0 BW1M119 0148b7a0
		virtual bool32_t Save(GameOSFile& file);
	};

	// BW1W120 00676460 BW1M119 013f01d0
	UR_Plasma(PersistentOwner* owner);

	// BW1W120 006b2c30 BW1M119 014617e0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 00676530 BW1M119 013efd10
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float            ScaleTangents;
	float            RandomTangents;
	long             JointsPerArc;
	ParticleCreator* ChainCreator;
	uint32_t         field_0x3c;
	long             NumSplinePoints;
	long             NumBeams;
	long             BeamGroup;
	long             MaxAlpha;
	float            WiggleFreq;
	float            WiggleSpeed;
	float            SpeedV;
	float            RandomFrac;
	float            ForkScaleMin;
	float            ForkScaleMax;
	// BW1W120 006767f0 BW1M119 013efaa0
	void CreateArc(AtomCollection* collection, long index, AtomData* data) const;
	// BW1W120 00676980 BW1M119 013ef460
	void UpdateArc(AtomCollection* collection, AtomData* data) const;
};
static_assert(sizeof(UR_Plasma::SubCollectionData) == 0x34, "Data type is of wrong size");
static_assert(sizeof(UR_Plasma::AtomData) == 0x5c, "Data type is of wrong size");
static_assert(sizeof(UR_Plasma) == 0x68, "Data type is of wrong size");

class ZR_SurfRevol : public AtomCreateRule
{
public:
	class CollectionData : public BaseCollectionModifierData
	{
	public:
		bool                            FirstUpdate;
		RenderParticleGJMeshRotatingUV* Particle;
		LH3DMaterial*                   Material;
		GJVector<UVCoord>               BaseUVs;
		GJVector<LHPoint>               BasePositions;
		long                            NumU;
		long                            NumV;
		long                            field_0x5c;

		// BW1W120 006861a0 BW1M119 0140ba80
		virtual ~CollectionData();

		// BW1W120 00686120 BW1M119 inlined
		CollectionData(const AtomCollectionModifier* modifier);
	};

	// BW1W120 00686310 BW1M119 0140b820
	virtual ~ZR_SurfRevol();

	// BW1W120 00686200 BW1M119 0140b900
	ZR_SurfRevol(PersistentOwner* owner);

	// BW1W120 006b2e80 BW1M119 01461240
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 00686370 BW1M119 0140afd0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;
	// BW1W120 00685fc0 BW1M119 0140c7e0
	void OffsetVertices(const GJVector<LHPoint>& base_positions, long num_u, long num_v, GJVector<LHPoint>* positions,
	                    float phase) const;
	// BW1W120 00685f40 BW1M119 inlined
	void        OffsetUVs(const GJVector<UVCoord>& base_uvs, long num_u, long num_v, GJVector<UVCoord>* uvs,
	                      float phase) const;
	std::string TextureFileName;
	bool        UseAdditiveAlpha;
	bool        MaterialUpdateZBuffer;
	bool        MaterialSetDoubleSided;
	uint8_t     field_0x3f;
	bool        MaterialUseTextureAlpha;
	uint8_t     field_0x41;
	uint8_t     field_0x42;
	uint8_t     field_0x43;
	long        TextureHeight;
	long        TextureWidth;
	float       SpeedU;
	float       SpeedV;
	long        NumU;
	long        NumV;
	bool        UseSphere;
	bool        FadeAlphas;
	bool        ChangeSpecColor;
	uint8_t     field_0x5f;
	float       MaxUVChange;
	float       MaxVertexChange;
	uint32_t    field_0x68;
	bool        ClampToLandscape;
	bool        DoRaiseAboveLandscape;
	uint8_t     field_0x6e;
	uint8_t     field_0x6f;
	float       HeightAboveLandscape;
	float       RaiseAboveLandscapeRadius;
	float       AlphaFadeIn;
	float       AlphaFadeOut;
	uint32_t    field_0x80;
	float       Scale;
	bool        UseLighting;
	uint8_t     field_0x89;
	uint8_t     field_0x8a;
	uint8_t     field_0x8b;
	long        FunctionIndex;
	long        ColorA;
	long        ColorR;
	long        ColorG;
	long        ColorB;
	long        SpecColorR;
	long        SpecColorG;
	long        SpecColorB;
};
static_assert(sizeof(ZR_SurfRevol) == 0xac, "Data type is of wrong size");

class UR_ScaleByCameraDist : public UpdateRule
{
public:
	UR_ScaleByCameraDist(PersistentOwner* owner) : UpdateRule(owner)
	{
		CameraDistMin = 10.0f;
		CameraDistMax = 100.0f;
		ScaleAtCameraDistMin = 0.1f;
		ScaleAtCameraDistMax = 1.0f;
	}

	// BW1W120 006b3240 BW1M119 014610c0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a7be0 BW1M119 014319f0
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	float CameraDistMin;
	float CameraDistMax;
	float ScaleAtCameraDistMin;
	float ScaleAtCameraDistMax;
};
static_assert(sizeof(UR_ScaleByCameraDist) == 0x30, "Data type is of wrong size");

class RemoveRuleOldAgeOnly : public RemoveRule
{
public:
	RemoveRuleOldAgeOnly(PersistentOwner* owner) : RemoveRule(owner)
	{
		DieAge = 0.0f;
		MinAtoms = 0;
	}

	// BW1W120 006b32c0 BW1M119 01460e40
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a3e90 BW1M119 01039920
	virtual bool ShouldRemove(AtomCollection* collection, AtomCore* core) const;

	long  MinAtoms;
	float DieAge;
};
static_assert(sizeof(RemoveRuleOldAgeOnly) == 0x28, "Data type is of wrong size");

class RemoveRuleProb : public RemoveRule
{
public:
	RemoveRuleProb(PersistentOwner* owner) : RemoveRule(owner)
	{
		RemoveFreq = 0.0f;
		MinAtoms = 0;
	}

	// BW1W120 006b3310 BW1M119 01460cf0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a3fe0 BW1M119 01436450
	virtual bool ShouldRemove(AtomCollection* collection, AtomCore* core) const;

	long  MinAtoms;
	float RemoveFreq;
};
static_assert(sizeof(RemoveRuleProb) == 0x28, "Data type is of wrong size");

class RemoveRuleAfterCloseDown : public RemoveRule
{
public:
	RemoveRuleAfterCloseDown(PersistentOwner* owner) : RemoveRule(owner) { Delay = 0.0f; }

	// BW1W120 006b3350 BW1M119 01460bb0
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a3ec0 BW1M119 0102d5c0
	virtual bool ShouldRemove(AtomCollection* collection, AtomCore* core) const;

	float Delay;
};
static_assert(sizeof(RemoveRuleAfterCloseDown) == 0x24, "Data type is of wrong size");

class RemoveRuleAfterConditionTrue : public RemoveRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		bool  ConditionMet;
		float ConditionMetAge;

		// BW1W120 005603e0 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier) { ConditionMet = false; }

		// BW1W120 00560410 BW1M119 01429ae0
		virtual uint32_t GetSaveType() { return GAME_THING_TYPE_REMOVE_RULE_AFTER_CONDITION_TRUE_ATOM_DATA; }
		// BW1W120 00560420 BW1M119 01429b40
		virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
		// BW1W120 00697480 BW1M119 01423690
		virtual bool32_t Load(GameOSFile& file);
		// BW1W120 006cdff0 BW1M119 0148a540
		virtual bool32_t Save(GameOSFile& file);
	};

	RemoveRuleAfterConditionTrue(PersistentOwner* owner) : RemoveRule(owner)
	{
		Delay = 0.0f;
		ConditionForRemove = NULL;
	}

	// BW1W120 006b3380 BW1M119 01460a10
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006a3f10 BW1M119 01436510
	virtual bool ShouldRemove(AtomCollection* collection, AtomCore* core) const;

	float            Delay;
	TEventCondition* ConditionForRemove;
};
static_assert(sizeof(RemoveRuleAfterConditionTrue::AtomData) == 0x28, "Data type is of wrong size");
static_assert(sizeof(RemoveRuleAfterConditionTrue) == 0x28, "Data type is of wrong size");

#endif /* BW1_DECOMP_P_SYS_RULES_INCLUDED_H */
