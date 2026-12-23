#ifndef BW1_DECOMP_CREATURE_RECEIVE_SPELL_INCLUDED_H
#define BW1_DECOMP_CREATURE_RECEIVE_SPELL_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For offsetof */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/Enum.h> /* For enum CREATURE_RECEIVE_SPELL_TYPE */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "GJBaseUtils.h"     /* For GJVector */
#include "PSysProcessInfo.h" /* For struct PSysProcessInfo */

// Forward Declares

class Creature;
class GMagicCreatureSpellInfo;
class PSysInterface;
class SpellCreature;

#ifdef VERSION_BW1WCI
#define CREATURE_RECEIVE_SPELL_SLOTS 18
#else
#define CREATURE_RECEIVE_SPELL_SLOTS 16
#endif

#define CREATURE_RECEIVE_SPELL_MAX_QUEUED      5
#define CREATURE_RECEIVE_SPELL_PENDING_SECONDS 2.0f

#define CREATURE_SPELL_WEAK_STRENGTH           0.1f
#define CREATURE_SPELL_STRONG_STRENGTH         1.0f
#define CREATURE_SPELL_FAT_FATNESS             0.95f
#define CREATURE_SPELL_THIN_FATNESS            0.1f
#define CREATURE_SPELL_COMPASSIONATE_ALIGNMENT 1.0f
#define CREATURE_SPELL_ANGRY_ALIGNMENT         -1.0f
#define CREATURE_SPELL_DESIRE_FINISH_DIVISOR   1.3f

enum CREATURE_SPELL_SUBTYPE
{
	CREATURE_SPELL_SUBTYPE_SIZE = 0,
	CREATURE_SPELL_SUBTYPE_STRENGTH = 1,
	CREATURE_SPELL_SUBTYPE_MOOD = 2,
	CREATURE_SPELL_SUBTYPE_STATE = 3,
	CREATURE_SPELL_SUBTYPE_CONDITION = 4,
};

enum CREATURE_RECEIVE_SPELL_STATE
{
	CREATURE_RECEIVE_SPELL_STATE_INACTIVE = 0,
	CREATURE_RECEIVE_SPELL_STATE_PENDING = 1,
	CREATURE_RECEIVE_SPELL_STATE_STARTING = 2,
	CREATURE_RECEIVE_SPELL_STATE_ACTIVE = 3,
	CREATURE_RECEIVE_SPELL_STATE_FINISHING = 4,
};

class CreatureReceiveSpell_TPerSpellData
{
public:
	uint32_t       SpellType;
	uint32_t       State;
	int            StartTime;
	float          Intensity;
	int            Duration;
	SpellCreature* Caster;

	// BW1W120 inlined BW1M119 012841b0
	CreatureReceiveSpell_TPerSpellData()
		: SpellType(CREATURE_RECEIVE_SPELL_SLOTS), State(CREATURE_RECEIVE_SPELL_STATE_INACTIVE), StartTime(0),
		  Intensity(0.0f), Duration(0), Caster(NULL)
	{
	}

	// BW1W120 004f5360 BW1M119 01283d30
	float GetTimeRatio();
	// BW1W120 004f5420 BW1M119 inlined
	const GMagicCreatureSpellInfo* GetInfo();
};

class CreatureReceiveSpell_QueueData
{
public:
	CREATURE_RECEIVE_SPELL_TYPE SpellType;
	float                       Intensity;
	SpellCreature*              Caster;

	// BW1W120 004f46c0 BW1M119 01285910
	CreatureReceiveSpell_QueueData();
	// BW1W120 inlined BW1M119 inlined
	CreatureReceiveSpell_QueueData(CREATURE_RECEIVE_SPELL_TYPE type, float intensity, SpellCreature* caster)
		: SpellType(type), Intensity(intensity), Caster(caster)
	{
	}
};

struct CreatureReceiveSpell
{
#ifdef VERSION_BW1WCI
	// BW1WCI 005065f0 BW1MCI119 012a3d50
	bool32_t TryFinishAllSpells();
#else
	// BW1W120 004f4b60 BW1M119 01284fe0
	bool32_t TryFinishAllSpells();
#endif

	Creature*                                creature;
	CreatureReceiveSpell_TPerSpellData       data[CREATURE_RECEIVE_SPELL_SLOTS];
	GJVector<CreatureReceiveSpell_QueueData> queueData;
	PSysInterface*                           GestureEffect;
	PSysProcessInfo                          GestureInfo;

	// BW1W120 004f46d0 BW1M119 null
	static CreatureReceiveSpell* Create(Creature* creature);

	// BW1W120 004f5240 BW1M119 01284020
	CreatureReceiveSpell(Creature* creature);
	// BW1W120 004f5310 BW1M119 01283f60
	~CreatureReceiveSpell();

	// BW1W120 004f5230 BW1M119 01284220
	bool IsQueueFull();
	// BW1W120 004f51e0 BW1M119 01284390
	bool32_t IsCreatureSpellActive(CREATURE_RECEIVE_SPELL_TYPE type);
	// BW1W120 004f4c50 BW1M119 01284d30
	void Draw();
	// BW1W120 004f4b90 BW1M119 01284eb0
	void CtrGestureStart(const LHPoint& pos, float height);
	// BW1W120 004f4c30 BW1M119 01284e30
	void CtrGestureCloseDown();
	// BW1W120 004f5340 BW1M119 01283ec0
	void CtrGestureDelete();
	// BW1W120 004f5e60 BW1M119 01282160
	float GetPhysicalHeightToMentalSave();
	// BW1W120 004f5ea0 BW1M119 01282090
	void SetPhysicalHeightMentalLoaded(float height);
	// BW1W120 004f5f00 BW1M119 01281fd0
	float GetPhysicalStrengthToMentalSave();
	// BW1W120 004f5f40 BW1M119 01281f00
	void SetPhysicalStrengthMentalLoaded(float strength);
	// BW1W120 004f5fa0 BW1M119 01281e20
	float GetAlignmentToMentalSave();
	// BW1W120 004f5fe0 BW1M119 01281d80
	void SetAlignmentMentalLoaded(float alignment_value);
	// BW1W120 004f4da0 BW1M119 01284a10
	bool IsAnySpellActive();
	// BW1W120 004f5200 BW1M119 012842a0
	bool32_t IsCreatureSubTypeSpellActive(CREATURE_SPELL_SUBTYPE subtype);
	// BW1W120 004f4b10 BW1M119 012851a0
	void FinishSubTypeEarly(CREATURE_SPELL_SUBTYPE subtype);
	// BW1W120 004f4b40 BW1M119 inlined
	void FinishSpellEarly(int index);
	// BW1W120 004f4cc0 BW1M119 01284c70
	void DrawTargetGraphic();
	// BW1W120 004f4d20 BW1M119 01284b40
	void Process();
	// BW1W120 004f4e60 BW1M119 012847e0
	void TryQueuedSpells();
	// BW1W120 004f4f30 BW1M119 012845b0
	void AddDurationToSpell(CREATURE_RECEIVE_SPELL_TYPE type, SpellCreature* caster, float intensity);
	// BW1W120 004f5060 BW1M119 012844b0
	void ActualReceiveSpell(CREATURE_RECEIVE_SPELL_TYPE type, SpellCreature* caster, float intensity);
	// BW1W120 004f50e0 BW1M119 01284410
	void QueueReceiveSpell(CREATURE_RECEIVE_SPELL_TYPE type, SpellCreature* caster, float intensity);
};

#ifdef VERSION_BW1WCI
static_assert(offsetof(CreatureReceiveSpell, queueData) == 0x1b4, "CreatureReceiveSpell queue offset is incorrect");
static_assert(offsetof(CreatureReceiveSpell, GestureEffect) == 0x1c8,
              "CreatureReceiveSpell effect offset is incorrect");
static_assert(offsetof(CreatureReceiveSpell, GestureInfo) == 0x1cc, "CreatureReceiveSpell info offset is incorrect");
static_assert(sizeof(CreatureReceiveSpell) == 0x208, "CreatureReceiveSpell size is incorrect");
#else
static_assert(offsetof(CreatureReceiveSpell, queueData) == 0x184, "CreatureReceiveSpell queue offset is incorrect");
static_assert(offsetof(CreatureReceiveSpell, GestureEffect) == 0x198,
              "CreatureReceiveSpell effect offset is incorrect");
static_assert(offsetof(CreatureReceiveSpell, GestureInfo) == 0x19c, "CreatureReceiveSpell info offset is incorrect");
static_assert(sizeof(CreatureReceiveSpell) == 0x1d8, "CreatureReceiveSpell size is incorrect");
#endif

#endif /* BW1_DECOMP_CREATURE_RECEIVE_SPELL_INCLUDED_H */
