#ifndef BW1_DECOMP_SPELL_SEED_INFO_INCLUDED_H
#define BW1_DECOMP_SPELL_SEED_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For enum MAGIC_TYPE, enum PARTICLE_TYPE, enum POWER_UP_TYPE, enum SPELL_SEED_TYPE */

#include "ObjectInfo.h"  /* For struct GObjectInfo */
#include "InfoLoaders.h" /* For INFO_DATA_BLOCK */

// Forward Declares

class Base;
class GBaseInfo;
class GMagicInfo;

class GSpellSeedInfo : public GObjectInfo
{
public:
	GESTURE_TYPE  Gesture;
	GESTURE_TYPE  SecondGesture;   /* 0x104 */
	GESTURE_TYPE  ThirdGesture;    /* 0x108 */
	GESTURE_TYPE  CastGesture;     /* 0x10c */
	bool32_t      ThrownSpell;     /* 0x110 */
	bool32_t      SpellKeptInHand; /* 0x114 */
	bool32_t      CastOnObject;    /* 0x118 */
	bool32_t      CastOverObjects;
	bool32_t      DrawFromSpell; /* 0x120 */
	MAGIC_TYPE    MagicTypes[POWER_UP_TYPE_LAST + 1];
	GESTURE_TYPE  PowerUpGestures[POWER_UP_TYPE_LAST]; /* 0x134 */
	MESH_LIST     Mesh;                                /* 0x140 */
	float         DrawScale;
	float         HoldScale;
	float         HoldLoweringMultiplier; /* 0x14c */
	float         HoldRadius;             /* 0x150 */
	float         HoldYRotate;            /* 0x154 */
	HOLD_TYPE     HoldType;               /* 0x158 */
	bool32_t      DrawAtGraspPos;         /* 0x15c */
	float         MapHeightOffset;        /* 0x160 */
	float         LandscapeHeightOffset;  /* 0x164 */
	bool32_t      DeletedOnceCast;        /* 0x168 */
	float         field_0x16c;
	uint32_t      field_0x170;
	PARTICLE_TYPE ParticleType; /* 0x174 */
	bool32_t      DrawsMesh;    /* 0x178 */
	bool32_t      Enabled;      /* 0x17c */
	uint32_t      SeedId;
	HELP_TEXT     PickUpToolTip; /* 0x184 */
	uint32_t      field_0x188;
	bool32_t      CastableInCreatureFight;

	// Static data

	// BW1W120 00d9d678 BW1M119 01b50750
	static GSpellSeedInfo Info[SPELL_SEED_TYPE_LAST];

	// Override methods

	// BW1W120 0072ae60 BW1M119 015367a0
	virtual MESH_LIST GetMesh() const { return Mesh; }
	// BW1W120 0072ae70 BW1M119 015367e0
	virtual GBaseInfo* GetBaseInfo(uint32_t& info_count)
	{
		info_count = SPELL_SEED_TYPE_LAST;
		return GetInfo();
	}

	// Static methods

	// BW1W120 inlined BW1M119 01536400
	static GSpellSeedInfo* GetInfo() { return Info; }
	// BW1W120 0072b090 BW1M119 01535e30
	static SPELL_SEED_TYPE GetFirstSpellSeedForMagicType(MAGIC_TYPE magic_type);
	// BW1W120 0072b1c0 BW1M119 01535980
	static SPELL_SEED_TYPE GetInfoFromMagicType(MAGIC_TYPE magic_type);
	// BW1W120 0072b0d0 BW1M119 null
	static SPELL_SEED_TYPE GetEnabledInfoFromSeedId(uint32_t seed_id);
	// BW1W120 0072b100 BW1M119 01535bf0
	static GESTURE_TYPE GetFirstGestureForMagicType(MAGIC_TYPE magic_type, POWER_UP_TYPE* power_up);
	// BW1W120 0072b200 BW1M119 01535660
	static SPELL_SEED_TYPE GetTypeFromInfo(const GSpellSeedInfo* info);

	// Non-virtual methods

	// BW1W120 0072af70 BW1M119 01536200
	POWER_UP_TYPE GetPowerUpFromMagicType(MAGIC_TYPE magic_type) const;
	// BW1W120 0072afc0 BW1M119 01536110
	MAGIC_TYPE GetMagicTypeFromPULevel(POWER_UP_TYPE power_type) const;
	// BW1W120 0072afa0 BW1M119 01536180
	int GetNumMagicTypes() const;
	// BW1W120 0072afe0 BW1M119 01536070
	GMagicInfo* GetMagicInfoFromPULevel(POWER_UP_TYPE power_up) const;
	// BW1W120 0072b010 BW1M119 01535fa0
	GESTURE_TYPE GetGestureForMagic(MAGIC_TYPE magic_type, POWER_UP_TYPE* power_up) const;
	// BW1W120 0072b060 BW1M119 inlined
	bool32_t SpellSeedIsOfMagicType(MAGIC_TYPE magic_type) const;
	// BW1W120 0072b160 BW1M119 inlined
	const char* GetText() const;
	// BW1W120 0072b230 BW1M119 01535610
	MAGIC_TYPE GetFirstMagicType() const;
	// BW1W120 0072af10 BW1M119 01536360
	MAGIC_TYPE GetMagicType(GESTURE_TYPE gesture) const;
	// BW1W120 0072af50 BW1M119 015362b0
	GMagicInfo* GetMagicInfo(GESTURE_TYPE gesture) const;

	// Out of line: LoadBinary at 0042f620, Load at 0042f5b0.
	INFO_DATA_BLOCK(Gesture, CastableInCreatureFight)
	INFO_DERIVED_LOADERS(43, "SpellSeedInfo.h", GObjectInfo)

	// BW1W120 0072b170 BW1M119 01535af0
	static SPELL_SEED_TYPE GetInfoFromText(char* text);
};

#endif /* BW1_DECOMP_SPELL_SEED_INFO_INCLUDED_H */
