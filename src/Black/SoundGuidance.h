#ifndef BW1_DECOMP_SOUND_GUIDANCE_INCLUDED_H
#define BW1_DECOMP_SOUND_GUIDANCE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For struct LHLinkedList */
#include <chlasm/Enum.h>                        /* For enum VILLAGER_DISCIPLE, enum TOWN_DESIRE_INFO */

#include "Base.h" /* For struct Base */

#define GUIDANCE_SAMPLE_VOLUME                     127
#define GUIDANCE_SAMPLE_PITCH_NORMAL               100
#define GUIDANCE_SAMPLE_PAN_CENTRE                 90
#define GUIDANCE_HEART_BEAT_MIN_BEATS_PER_MINUTE   30.0f
#define GUIDANCE_HEART_BEAT_BEATS_PER_MINUTE_RANGE 70.0f
#define GUIDANCE_HEART_BEAT_MAX_DISTANCE           500.0f
#define GUIDANCE_HEART_BEAT_SILENT_LAND_NUMBER     10
#define GUIDANCE_RANDOM_PLAY_TIME_SCALE            5
#define GUIDANCE_BURN_EFFECT_SCALE                 1000.0f
#define GUIDANCE_MOON_PHASE_REPEAT_TIME            600000
#define GUIDANCE_MOON_PHASE_COUNTDOWN_SCALE        12000.0f
#define GUIDANCE_FULL_MOON_ROTATION_TOLERANCE      0.15f

// Forward Declares

class Abode;
class Creature;
class EffectValues;
class GInterfaceStatus;
class GPlayer;
class GameThingWithPos;
class LH_SamplePlayOptions;
struct MapCoords;
class Town;
class Villager;

enum RESOURCE_RAIN_TYPE
{
	RESOURCE_RAIN_TYPE_NONE = 0,
	RESOURCE_RAIN_TYPE_FOOD,
	RESOURCE_RAIN_TYPE_WOOD,
	RESOURCE_RAIN_TYPE_WATER,
};

// BW1W120 00c221cc
extern bool32_t CreatureInTemple;
// BW1W120 00980188 BW1M119 01699580
extern const float DestroyBuildingGuidanceFraction;

class GGuidance : public Base
{
public:
	enum GUIDANCE_SFX_TYPE
	{
		GUIDANCE_SFX_TYPE_TOWN_DESIRE = 0,
		GUIDANCE_SFX_TYPE_RESOURCE_DROP,
		GUIDANCE_SFX_TYPE_TOWN_ATTACK,
		GUIDANCE_SFX_TYPE_RAISE_TOTEM,
		GUIDANCE_SFX_TYPE_MAKE_DISCIPLE,
		GUIDANCE_SFX_TYPE_BELIEF,
		GUIDANCE_SFX_TYPE_HEART_BEAT,
		GUIDANCE_SFX_TYPE_VILLAGER_DEATH,
		GUIDANCE_SFX_TYPE_HELP_SPRITES,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_TOWN_BEING_ATTACKED,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_CREATURE_BEING_ATTACKED,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_CREATURE_ATTACKING_THEM,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_LOSING_VILLAGERS,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_ATTACKING_TOWN,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_LOW_ON_FOOD,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_LOW_ON_WOOD,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_INJURED_PEOPLE,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_LOW_ON_PEOPLE,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_VILLAGERS_UNHAPPY,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_LOSING_BELIEF,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_OTHER_VILLAGES,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_CREATURE_FIGHT,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_GENERAL_BAD,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_GENERAL_GOOD,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_KILLING_PEOPLE,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_GOOD_BEING_EVIL,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_EVIL_BEING_GOOD,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_WORSHIPPERS_DYING,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_VERY_GOOD,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_VERY_EVIL,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_DESTROY_BUILDING,
		GUIDANCE_SFX_TYPE_HELP_SPRITES_NO_TEXT,
		GUIDANCE_SFX_TYPE_ONE_OFF,
		GUIDANCE_SFX_TYPE_LAST
	};

	enum ONE_OFF_GUIDANCE_TYPE
	{
		ONE_OFF_GUIDANCE_TYPE_ELIMINATED = 0,
		ONE_OFF_GUIDANCE_TYPE_SPOOKY_VOICE = 1,
		ONE_OFF_GUIDANCE_TYPE_CHAT = 3,
		ONE_OFF_GUIDANCE_TYPE_BEING_WATCHED = 4,
		ONE_OFF_GUIDANCE_TYPE_FULL_MOON = 5,
		ONE_OFF_GUIDANCE_TYPE_PLAYER_LEFT = 6,
		ONE_OFF_GUIDANCE_TYPE_LAST
	};

	enum GUIDANCE_DESIRE_SAMPLE
	{
		GUIDANCE_DESIRE_SAMPLE_WORSHIP_FOOD = TOWN_DESIRE_INFO_LAST,
		GUIDANCE_DESIRE_SAMPLE_WORSHIP_STRAIN,
		GUIDANCE_DESIRE_SAMPLE_LAST
	};

	enum GUIDANCE_DESIRE_STRENGTH
	{
		GUIDANCE_DESIRE_STRENGTH_LOW = 0,
		GUIDANCE_DESIRE_STRENGTH_MEDIUM,
		GUIDANCE_DESIRE_STRENGTH_HIGH,
		GUIDANCE_DESIRE_STRENGTH_LAST
	};

	struct SFXInfo
	{
		uint32_t MinTime;
		int      HelpLevel;
		bool32_t AlwaysPlay;
	};

	struct OneOffGuidance
	{
		unsigned long Text;
		float         Probability;
	};

	struct LastThings
	{
		GameThingWithPos* Thing;
		uint32_t          Turn;

		// Constructors

		// BW1W120 0071aec0 BW1M119 01519920
		LastThings(GameThingWithPos* thing);
	};

	LH_SamplePlayOptions*     PlayOptions; /* 0x8 */
	uint32_t                  LastPlayed[GUIDANCE_SFX_TYPE_LAST];
	LHLinkedList<LastThings*> LastThingsList; /* 0x90 */
	uint32_t                  LastDesireSample;
	uint32_t                  LastBeliefSample;
	bool32_t                  HeartBeatSFXPlaying;
	float                     HeartBeatValue;
	float                     HeartBeatBeatsPerMinute; /* 0xa8 */
	float                     NonInterpedHeartBeatPulseValue;
	float                     PreviousHeartBeatPulseValue;
	float                     HeartBeatPhase;
	float                     HeartBeatSFXFrequencyPerSecond;
	float                     RaiseTotemStrength; /* 0xbc */
	float                     AlignmentChange;
	float                     SmoothedBelief;
	float                     SmoothedInfluence;
	GInterfaceStatus*         InterfaceStatus; /* 0xcc */
	bool32_t                  OneOffSaid[ONE_OFF_GUIDANCE_TYPE_LAST];

	// Static data

	// BW1W120 00980190
	static const SFXInfo Info[GUIDANCE_SFX_TYPE_LAST];
	// BW1W120 0098031c
	static const float DesireThresholds[GUIDANCE_DESIRE_STRENGTH_LAST];
	// BW1W120 00980328
	static const unsigned long DesireSamples[GUIDANCE_DESIRE_SAMPLE_LAST][GUIDANCE_DESIRE_STRENGTH_LAST];
	// BW1W120 0098040c
	static const unsigned long DiscipleSamples[VILLAGER_DISCIPLE_LAST];
	// BW1W120 00980440
	static const OneOffGuidance OneOffs[ONE_OFF_GUIDANCE_TYPE_LAST];

	// Override methods

	// BW1W120 0071ab60 BW1M119 0151a100
	virtual ~GGuidance();

	// Static methods

	// BW1W120 0071b020 BW1M119 01084710
	static void ProcessTownDesireSFX(GInterfaceStatus& status);
	// BW1W120 0071b570 BW1M119 01518d40
	static void ResourceDropSFX(GInterfaceStatus& status, const MapCoords& pos, RESOURCE_RAIN_TYPE type);
	// BW1W120 0071b7c0 BW1M119 01517b10
	static void TownAttackSFX(GInterfaceStatus& status, Town& town, EffectValues& values);
	// BW1W120 0071beb0 BW1M119 01517570
	static void StartRaiseTotemSFX(GInterfaceStatus& status, float strength);
	// BW1W120 0071bed0 BW1M119 015173f0
	static void EndRaiseTotemSFX(GInterfaceStatus& status, float strength);
	// BW1W120 0071bf10 BW1M119 01517210
	static void MakeDiscipleSFX(GInterfaceStatus& status, VILLAGER_DISCIPLE disciple);
	// BW1W120 0071bf70 BW1M119 01517000
	static void BeliefSFX(GInterfaceStatus& status, MapCoords& pos, float strength, GUIDANCE_ALIGNMENT alignment);
	// BW1W120 0071c810 BW1M119 01516aa0
	static void VillagerDeathSFX(GInterfaceStatus& status);
	// BW1W120 0071d1c0 BW1M119 010852f0
	static void HelpSpritesCheckMoonPhase();

	// Constructors

	// BW1W120 0071ab10 BW1M119 0151a190
	GGuidance();

	// Non-virtual methods

	// BW1W120 0071aa90 BW1M119 inlined
	unsigned long GetDesireSample(unsigned long type, float desire);
	// BW1W120 0071ab70 BW1M119 inlined
	unsigned long GetDiscipleSample(VILLAGER_DISCIPLE disciple, GUIDANCE_ALIGNMENT alignment);
	// BW1W120 0071abf0 BW1M119 0151a060
	void Close();
	// BW1W120 0071ac70 BW1M119 01519d90
	void Init(GInterfaceStatus& status);
	// BW1W120 0071adf0 BW1M119 01519ce0
	uint32_t GetTimeSinceLastPlayed(GUIDANCE_SFX_TYPE type);
	// BW1W120 0071ae10 BW1M119 015199b0
	uint32_t GetTimeSinceDesiresFirstPlayedForThisThing(GameThingWithPos* thing);
	// BW1W120 0071aee0 BW1M119 inlined
	uint32_t GetRandomPlayTime(GUIDANCE_SFX_TYPE type);
	// BW1W120 0071af50 BW1M119 01099d00
	bool32_t PlayNow(GUIDANCE_SFX_TYPE type);
	// BW1W120 0071aff0 BW1M119 01519630
	bool32_t HelpSpritesPlayNow(GUIDANCE_SFX_TYPE type);
	// BW1W120 0071b130 BW1M119 01519370
	void CheckTownDesiresSFX(unsigned long* sample, float* desire, GameThingWithPos** thing);
	// BW1W120 0071b270 BW1M119 015190a0
	void CheckWorshipSiteDesiresSFX(unsigned long* sample, float* desire, GameThingWithPos** thing);
	// BW1W120 0071b410 BW1M119 01518e80
	float CalculateDesireSampleDesire(GameThingWithPos* thing, float distance, float desire, unsigned long sample);
	// BW1W120 0071b5f0 BW1M119 01518a80
	unsigned long GetResourceDropSample(Town& town, RESOURCE_RAIN_TYPE type);
	// BW1W120 0071be40 BW1M119 015175d0
	uint32_t GetStrongestEffect(EffectValues& values);
	// BW1W120 0071c0d0 BW1M119 01516ea0
	float CalculateBeliefSampleDesire(float distance, float desire, unsigned long sample);
	// BW1W120 0071c190 BW1M119 01072600
	void ProcessHeartBeatSFX();
	// BW1W120 0071c3f0 BW1M119 01516e00
	void SetHeartBeatSFXFrequencyPerSecond(float frequency);
	// BW1W120 0071c400 BW1M119 inlined
	float GetHeartBeatBeatsPerMinute(float frequency);
	// BW1W120 0071c420 BW1M119 inlined
	float GetHeartBeatFrequency(float beats_per_minute);
	// BW1W120 0071c430 BW1M119 0107f770
	float GetInterpedHeartBeatPulseValue();
	// BW1W120 0071c450 BW1M119 01516cf0
	float GetNonInterpedHeartBeatPulseValue();
	// BW1W120 0071c460 BW1M119 01072360
	void HeartBeatSFX(float value);
	// BW1W120 0071c650 BW1M119 inlined
	void StopHeartBeatSFX();
	// BW1W120 0071c690 BW1M119 inlined
	GUIDANCE_ALIGNMENT GetAlignment();
	// BW1W120 0071c6f0 BW1M119 01072920
	void PlaySample(bool32_t positional, unsigned long sample, unsigned long object, GUIDANCE_SFX_TYPE type,
	                unsigned long volume, unsigned long pitch, unsigned long pan, const MapCoords& pos,
	                float max_distance, bool32_t help_text);
	// BW1W120 0071c870 BW1M119 01516900
	void HelpSpritesTownBeingAttacked(Town& town, EffectValues& values);
	// BW1W120 0071c930 BW1M119 inlined
	void HelpSpritesCreatureBeingAttacked(Creature* creature, EffectValues& values);
	// BW1W120 0071c960 BW1M119 015167f0
	void HelpSpritesCreatureAttackingThem(Creature* creature, EffectValues& values);
	// BW1W120 0071c990 BW1M119 015166c0
	void HelpSpritesLosingVillagers(Villager* villager);
	// BW1W120 0071c9f0 BW1M119 01516560
	void HelpSpritesAttackingTown(Town& town, EffectValues& values);
	// BW1W120 0071ca60 BW1M119 015163f0
	void HelpSpritesLowOnFood(Town& town, float value);
	// BW1W120 0071caf0 BW1M119 01516280
	void HelpSpritesLowOnWood(Town& town, float value);
	// BW1W120 0071cb80 BW1M119 inlined
	void HelpSpritesInjuredPeople(Town& town, float value);
	// BW1W120 0071cbe0 BW1M119 01516150
	void HelpSpritesLowOnPeople(Town& town);
	// BW1W120 0071cc40 BW1M119 01515fe0
	void HelpSpritesVillagerUnhappy(Town& town, float strength);
	// BW1W120 0071ccc0 BW1M119 01515ee0
	void HelpSpritesLosingBelief(Town& town);
	// BW1W120 0071cd00 BW1M119 inlined
	void HelpSpritesOtherVillages(Town& town);
	// BW1W120 0071cd40 BW1M119 01515df0
	void HelpSpritesCreatureFight(Creature& creature);
	// BW1W120 0071cd70 BW1M119 01515c30
	void HelpSpritesGeneralBad(MapCoords& coords);
	// BW1W120 0071cdf0 BW1M119 01515a70
	void HelpSpritesGeneralGood(MapCoords& coords);
	// BW1W120 0071ce70 BW1M119 01515960
	void HelpSpritesKillingPeople(Villager& villager);
	// BW1W120 0071ceb0 BW1M119 010257a0
	void HelpSpritesAlignmentProcess(float change);
	// BW1W120 0071cf90 BW1M119 015156e0
	void HelpSpritesOppositeAlignment(bool32_t good);
	// BW1W120 0071cfe0 BW1M119 01515600
	void HelpSpritesWorshippersDying();
	// BW1W120 0071d010 BW1M119 01515520
	void HelpSpritesVeryGood();
	// BW1W120 0071d040 BW1M119 01515440
	void HelpSpritesVeryEvil();
	// BW1W120 0071d070 BW1M119 015151b0
	void HelpSpritesDestroyBuilding(Abode& abode);
	// BW1W120 0071d0b0 BW1M119 015150a0
	void HelpSpritesSayOneOffGuidanceIfNecessary(ONE_OFF_GUIDANCE_TYPE type);
	// BW1W120 0071d100 BW1M119 01514f40
	void HelpSpritesCheckPlayerWatching(GPlayer* player);
	// BW1W120 0071d270 BW1M119 01514d30
	void HelpSpiritSay(unsigned long text, GUIDANCE_SFX_TYPE sfx);
};
static_assert(sizeof(GGuidance) == 0xec, "Data type is of wrong size");

#endif /* BW1_DECOMP_SOUND_GUIDANCE_INCLUDED_H */
