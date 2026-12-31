#ifndef BW1_DECOMP_CREATURE_PHYSICAL_INCLUDED_H
#define BW1_DECOMP_CREATURE_PHYSICAL_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint16_t, uint32_t, uint8_t */

#include <re_common.h> /* For ARRAY_SIZE, CLAMP */

#include "Base.h" /* For struct Base */

#define CREATURE_HEIGHT_TO_SIZE (1.0f / 15.0f)

#define CREATURE_MAX_FATNESS_CHANGE_PER_TURN 0.01f

#define CREATURE_MIN_MAX_ENERGY 1.0f

#define CREATURE_KNACKERED_EXHAUSTION 0.8f

#define CREATURE_MAX_HEIGHT 2.0f

#define CREATURE_GAME_TICKS_PER_MINUTE 600.0f
#define CREATURE_GAME_TICKS_PER_HOUR   36000
#define CREATURE_MINUTES_PER_HOUR      60.0f

#define CREATURE_MIN_HEIGHT_INCREASE 2.7e-7f
#define CREATURE_GROWTH_SCALE        8.0f
#define CREATURE_MAX_GROWTH_RATE     2.0f
#define CREATURE_SLEEP_GROWTH_SCALE  3.0f

#define TEST_GROWTH_TIME         1440.0f
#define TEST_GROWTH_MAX_HOURS    100
#define TEST_GROWTH_START_HEIGHT 0.2f
#define TEST_GROWTH_END_HEIGHT   4.0f

#define CREATURE_START_VARIATION        0.2f
#define CREATURE_START_VARIATION_OFFSET 0.1f

#define CREATURE_CARRYING_STRENGTH_GAIN 0.5f

#define CREATURE_ENERGY_LOSS_MAX_SIZE      2.0f
#define CREATURE_ENERGY_LOSS_MAX_SCALE     2.0f
#define CREATURE_SLEEP_ENERGY_LOSS_DIVISOR 3.0f
#define CREATURE_ACTION_COST_MAX_SCALE     3.0f

#define CREATURE_FAT_LOSS_ENERGY 0.5f

#define CREATURE_YOUNG_EXHAUSTION_SCALE        4.0f
#define CREATURE_EXHAUSTION_SCALE_LOSS_PER_AGE 0.15f
#define CREATURE_STARVING_EXHAUSTION_SCALE     0.3f

#define CREATURE_WARMTH_SIGMOID_THRESHOLD 0.6f
#define CREATURE_WARMTH_TEMPERATURE_RANGE 40.0f

#define CREATURE_VISION_SIZE_SCALE 60.0f
#define CREATURE_VISION_BASE       160.0f

#define CREATURE_CITADEL_SHRUNK_SIZE 0.22f

#define CREATURE_STRENGTH_3D_OWN_WEIGHT  0.8f
#define CREATURE_STRENGTH_3D_TYPE_WEIGHT 0.2f

// Forward Declares

class Archive;
class Creature;
class CreatureInfo;
class LH3DCreature;
struct MapCoords;
class Object;

class CreatureDamageMap : public Base
{
public:
	uint8_t Damage[6];

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	CreatureDamageMap()
	{
		for (int i = 0; i < ARRAY_SIZE(Damage); i++)
		{
			Damage[i] = 0;
		}
	}
};

class CreaturePhysical : public Base
{
public:
#ifdef VERSION_BW1WCI
	// BW1WCI 00d25b60 BW1MCI119 01b5f3a8
	static bool32_t CreatingFemale;

#endif
	uint32_t          Age;
	float             strength;
	float             Warmth;
	float             Fatness;
	float             PreviousFatness;
	float             Energy;
	float             Itchiness;
	uint16_t          Angle;
	Object*           ObjectCarried;
	float             AmountOfPoo;
	float             Exhaustion;
	float             Dehydration;
	float             KnackeredSpeedInMetres;
	float             DefaultSpeedInMetres;
	float             RunningSpeedInMetres;
	bool32_t          IsAvoidingObject;
	float             TimeScale;
	float             Illness;
	int               EnvMapped;
	Creature*         creature;
	LH3DCreature*     Creature3d;
	CreatureDamageMap DamageMap;
	float             Size;
	uint32_t          NumGameTicksAlive;

	// Override methods

	// BW1W120 inlined BW1M119 011e3230
	float GetStrength() { return strength; }
	// BW1W120 inlined BW1M119 inlined
	float GetTimeScale() { return TimeScale; }
	// BW1W120 inlined BW1M119 inlined
	void SetTimeScale(float scale) { TimeScale = scale; }
	// BW1W120 inlined BW1M119 01509280
	float GetFatness() { return Fatness; }
	// BW1W120 004e8e70 BW1M119 0126bf30
	void SaveBody(Archive& archive);
	// BW1W120 004e8ff0 BW1M119 0126bd40
	void LoadBody(Archive& archive);
	// BW1W120 004efb60 BW1M119 01279d40
	void UpdateAttributesAfterPerformingAction(unsigned long action);
	// BW1W120 004ef510 BW1M119 0127a010
	void UpdateAttributesAsTimePasses(const CreatureInfo* info);
	// BW1W120 004efa60 BW1M119 01279eb0
	float CalculateHeightIncrease(const CreatureInfo* info);
	// BW1W120 004efc40 BW1M119 01279c20
	void UpdateAttributesBeforeProcessingCreature3D(const CreatureInfo* info);
	// BW1W120 004f0170 BW1M119 01279640
	void ModifyStrength(float amount);
	// BW1W120 004f0100 BW1M119 01279740
	void SetStrength(float strength);
	// BW1W120 004f0210 BW1M119 01279500
	void SetEnvMapped(int env_mapped);
	// BW1W120 004f02b0 BW1M119 01279450
	static float ConvertStrengthTo3D(float strength, unsigned long creature_type);

	// Constructors

	// BW1W120 004ef2c0 BW1M119 0127a5d0
	CreaturePhysical(const MapCoords& coords, uint16_t angle, const CreatureInfo* info, Creature* creature);

	// Non-virtual methods

	// BW1W120 004ef4f0 BW1M119 0127a570
	float GetUserSize();
	// BW1W120 004ef500 BW1M119 null
	void SetUserSize(float size);
	// BW1W120 inlined BW1M119 011db0c0
	uint32_t GetAge() { return Age; }
	// BW1W120 004efc20 BW1M119 01279cd0
	bool32_t IsKnackered(const CreatureInfo* info);
	// BW1W120 004efc70 BW1M119 01279b30
	uint32_t GetVisionRange();
	// BW1W120 004efca0 BW1M119 inlined
	void ModifyHeight(float amount);
	// BW1W120 004efe80 BW1M119 null
	bool32_t IsEnergyBelow(float value);
	// BW1W120 004efea0 BW1M119 null
	bool32_t IsAmountOfPooAbove(float value);
	// BW1W120 004efec0 BW1M119 null
	bool32_t IsExhaustionAbove(float value);
	// BW1W120 004efee0 BW1M119 null
	bool32_t IsFurtherFromExplorationPosThan(float distance);
	// BW1W120 004eff20 BW1M119 null
	bool32_t IsNearerToHandThan(float distance);
	// BW1W120 004effb0 BW1M119 null
	bool32_t IsDehydrationAbove(float value);
	// BW1W120 004effd0 BW1M119 null
	bool32_t IsLifeBelow(float value);
	// BW1W120 004f0000 BW1M119 null
	bool32_t IsTotalDesireLevelAbove(float value);
	// BW1W120 004f0030 BW1M119 null
	bool32_t IsIgnoredByPlayerForLongerThan(float seconds);
	// BW1W120 004f0090 BW1M119 null
	bool32_t AlwaysFalse(float value);
	// BW1W120 004f00a0 BW1M119 null
	bool32_t IsWarmthAbove(float value);
	// BW1W120 004f00c0 BW1M119 null
	bool32_t IsWarmthBelow(float value);
	// BW1W120 004f00e0 BW1M119 01279810
	bool32_t StartTurning(float heading);
	// BW1W120 inlined BW1M119 011e9d60
	Object* GetObjectCarried() { return ObjectCarried; }
	// BW1W120 inlined BW1M119 01509240
	float GetEnergy() { return Energy; }
	// BW1W120 inlined BW1M119 0128f490
	float GetMaxEnergy() { return CREATURE_MIN_MAX_ENERGY > GetUserSize() ? CREATURE_MIN_MAX_ENERGY : GetUserSize(); }
	// BW1W120 inlined BW1M119 inlined
	void SetEnergy(float energy)
	{
		Energy = energy;
		CLAMP(Energy, 0.0f, 1.0f);
	}
	// BW1W120 inlined BW1M119 inlined
	void AddEnergy(float amount)
	{
		Energy += amount;
		CLAMP(Energy, 0.0f, GetMaxEnergy());
	}
	// BW1W120 inlined BW1M119 0128f450
	float GetExhaustion() { return Exhaustion; }
	// BW1W120 inlined BW1M119 012a0300
	float GetAmountOfPoo() { return AmountOfPoo; }
	// BW1W120 inlined BW1M119 015091c0
	float GetDehydration() { return Dehydration; }
	// BW1W120 inlined BW1M119 01509200
	float GetItchiness() { return Itchiness; }
	// BW1W120 inlined BW1M119 015092c0
	float GetWarmth() { return Warmth; }
};

#endif /* BW1_DECOMP_CREATURE_PHYSICAL_INCLUDED_H */
