#ifndef BW1_DECOMP_ONE_OFF_SPELL_SEED_INCLUDED_H
#define BW1_DECOMP_ONE_OFF_SPELL_SEED_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/Enum.h>          /* For enum SPELL_SEED_TYPE */
#include <chlasm/HelpTextEnums.h> /* For enum HELP_TEXT */

#include "MobileObject.h" /* For struct MobileObject */
#include "LHPTR.h"        /* For LHPTR */

// Forward Declares

class Base;
class Creature;
class EffectValues;
class GInterfaceStatus;
class GMagicInfo;
class GSpellSeedInfo;
class GameOSFile;
class GameThing;
class GameThingWithPos;
class LHOSFile;
struct LHMatrix;
struct MapCoords;
class Object;
class SpellSeedGraphic;

#define ONE_OFF_SPELL_SEED_MESH_PATH      ".\\data\\spells\\meshes\\O_Bibble_up.l3d"
#define ONE_OFF_SPELL_SEED_FRAMES_PER_ROW 4
#define ONE_OFF_SPELL_SEED_NUM_FRAMES     16.0

class OneOffSpellSeed : public MobileObject
{
public:
	SPELL_SEED_TYPE         SeedType;
	float                   DurationMultiplier;
	LHPTR<SpellSeedGraphic> Graphic;
	float                   FramePhase;
	POWER_UP_TYPE           PowerUp;

	// Override methods

	// BW1W120 0072a420 BW1M119 015300e0
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0055d130 BW1M119 0152eaf0
	virtual OneOffSpellSeed* CastOneOffSpellSeed() { return this; }
	// BW1W120 0055d140 BW1M119 0152eb30
	virtual GComputerSeen* GetComputerSeen() { return (GComputerSeen*)this; }
	// BW1W120 0055d150 BW1M119 0152eb70
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_ONE_OFF_SPELL_SEED; }
	// BW1W120 0055d160 BW1M119 0152ebb0
	virtual char* GetDebugText() { return "OneOffSpellSeed:"; }
	// BW1W120 0072aa20 BW1M119 0152f250
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 0072a930 BW1M119 0152f3c0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0072ac50 BW1M119 0152ee20
	virtual uint32_t GetOverwritePickUpToolTip();
	// BW1W120 0072ac80 BW1M119 0152edd0
	virtual uint32_t GetOverwriteTapToolTip();
	// BW1W120 004e48f0 BW1M119 015ec590
	virtual bool32_t CanBeEatenByCreature(Creature* creature);
	// BW1W120 004e4ab0 BW1M119 015ebf60
	virtual bool32_t IsOneOffSpellBelongingToOtherPlayer(Creature* creature);
	// BW1W120 0072ab00 BW1M119 0152f1c0
	virtual bool32_t IsOneOffSpellAggressive(Creature* creature);
	// BW1W120 0072ab20 BW1M119 0152f130
	virtual bool32_t IsOneOffSpellCompassionate(Creature* creature);
	// BW1W120 0072ab40 BW1M119 0152f0a0
	virtual bool32_t IsOneOffSpellPlayful(Creature* creature);
	// BW1W120 0072ab60 BW1M119 0152f000
	virtual bool32_t IsOneOffSpellToRestoreHealth(Creature* creature);
	// BW1W120 004e4040 BW1M119 015ede70
	virtual bool32_t IsStealableSpell(Creature* creature);
	// BW1W120 0072ac90 BW1M119 0152ed30
	virtual HELP_TEXT GetQueryFirstEnumText();
	// BW1W120 0072acb0 BW1M119 0152eca0
	virtual HELP_TEXT GetQueryLastEnumText();
#ifdef VERSION_BW1WCI
	// BW1WCI 00746680 BW1MCI119 01561a40
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
#endif
	// BW1W120 0072a910 BW1M119 0152f590
	virtual MESH_LIST GetMesh() const;
	// BW1W120 00518e90 BW1M119 010cb6f0
	virtual void Draw();
	// BW1W120 00518c50 BW1M119 010cba80
	virtual void DrawOutOfMap(bool selectable);
	// BW1W120 0072a450 BW1M119 0152fee0
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 0072a530 BW1M119 0152fdc0
	virtual bool32_t InterfaceSetInMagicHand(GInterfaceStatus* status);
	// BW1W120 0072a630 BW1M119 0152fb20
	virtual uint32_t InterfaceValidToTap(GInterfaceStatus* status);
	// BW1W120 0072a640 BW1M119 0152f9c0
	virtual uint32_t InterfaceTap(GInterfaceStatus* status);
	// BW1W120 0072a520 BW1M119 0152fe90
	virtual bool32_t IsEffectReceiver(EffectValues* values);
	// BW1W120 0072a920 BW1M119 0152f540
	virtual PHYSICS_CONSTANTS_TYPE GetPhysicsConstantsType();
	// BW1W120 0072ab80 BW1M119 0152eec0
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* origin);

	// BW1W120 inlined BW1M119 inlined
	OneOffSpellSeed() { SetToZero(); }
	// BW1W120 0072a3a0 BW1M119 015301d0
	OneOffSpellSeed(const MapCoords& coords, SPELL_SEED_TYPE type, POWER_UP_TYPE power_up, float duration_multiplier,
	                Object* parent, float y_angle, float scale);

	// Non-virtual methods

	// BW1W120 0072a400 BW1M119 01530170
	void SetToZero();
	// BW1W120 0072a5f0 BW1M119 0152fc00
	const GSpellSeedInfo* GetSeedInfo() const;
	// BW1W120 0072a610 BW1M119 0152fb80
	GMagicInfo* GetMagicInfo() const;
	// BW1W120 00518720 BW1M119 010cbdc0
	void FaceCamera();
	// BW1W120 0072a570 BW1M119 0152fc70
	void UpdateFrame();
	// BW1W120 0072a840 BW1M119 0152f5d0
	void GetSpellGraphicPos(LHMatrix* matrix, float* scale);
	// BW1W120 inlined BW1M119 015093d0
	float GetDurationMultiplier() { return DurationMultiplier; }

	// BW1W120 0072a2f0 BW1M119 01530300
	static OneOffSpellSeed* Create(const MapCoords& coords, SPELL_SEED_TYPE type, POWER_UP_TYPE power_up, float scale);
	// BW1W120 0072a730 BW1M119 0152f740
	static OneOffSpellSeed* CreateSpellIntoHand(GInterfaceStatus* status, SPELL_SEED_TYPE type, POWER_UP_TYPE power_up,
	                                            float scale);
};

#endif /* BW1_DECOMP_ONE_OFF_SPELL_SEED_INCLUDED_H */
