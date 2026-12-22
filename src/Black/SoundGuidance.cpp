#include "HelpSpritesGuidance.h"
#include "GameTimeConstants.h"
#include "SoundGuidance.h"

#include "ColourConstants.h" /* For White */

#include <math.h>

#include <Lionhead/LH3DLib/development/LH3DMath.h>  /* For PI_F, TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DSky.h>   /* For LH3DSky::CalcMoonRot */
#include <Lionhead/LH3DLib/development/LH3DTech.h>  /* For IsObjectOnScreen, IsPointOnScreen */
#include <Lionhead/LHAudio/ver7.0/LH_AudioSystem.h> /* For LH_SAMPLE_VOLUME_MAX */
#include <Lionhead/LHAudio/ver7.0/LH_BankSample.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h> /* For LH_SamplePlayOptions */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>               /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                  /* For NEW */
#include <chlasm/HelpTextEnums.h>

#include "Abode.h"
#include "Animal.h"
#include "Audio.h"
#include "Citadel.h"
#include "CitadelHeart.h"
#include "Creature.h"
#include "DeadTree.h"
#include "EffectValues.h"
#include "Game.h"
#include "GameInfo.h"
#include "GameLandConstants.h"
#include "Game3DObject.h"
#include "GameThing.h"
#include "GJUtils.h"
#include "Global.h"
#include "HelpSystem.h"
#include "HelpTextSamples.h"
#include "GloveHelpTextSamples.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "Player.h"
#include "PlayerInfo.h"
#include "Pot.h"
#include "Rand.h"
#include "Rock.h"
#include "Spell.h"
#include "SpellSeed.h"
#include "SpellSeedInfo.h"
#include "SpookyVoices.h"
#include "StoragePit.h"
#include "Town.h"
#include "Tree.h"
#include "Utils.h"
#include "Villager.h"
#include "WorshipSite.h"

#define GUIDANCE_DEBUG_CATEGORY 4

// BW1W120 00980124
extern const int TownDesireFrequency;
// BW1W120 00980138
extern const uint32_t DesireThingResetTime;
// BW1W120 00980154
extern const uint32_t MakeDiscipleVolume;
// BW1W120 00980160
extern const uint32_t TownAttackVolume;
// BW1W120 0098018c
extern const int PlayerWatchingDistance;

const int      TownDesireFrequency = 10;
const float    DesireSampleRepeatTime = 50.0f;
const float    DesireSampleMinDesire = 0.3f;
const float    DesireSampleMaxDistance = 200.0f;
const float    DesireThingRepeatTime = 300.0f;
const uint32_t DesireThingResetTime = 600;
const float    ResourceDropTownDistance = 100.0f;
const float    ResourceDropPleasedDesire = 0.5f;
const float    ResourceDropDispleasedDesire = 0.25f;
const float    ResourceDropMaxDistance = 200.0f;
const float    GoodAlignmentThreshold = 0.55f;
const float    EvilAlignmentThreshold = -0.55f;
const uint32_t MakeDiscipleVolume = 85;
const float    TownAttackMaxDistance = 200.0f;
const float    TownAttackAggressionThreshold = 1.0f;
const uint32_t TownAttackVolume = 85;
const float    BeliefSampleMaxDistance = 200.0f;
const float    BeliefSampleMinDesire = 0.3f;
const float    HeartBeatCreatureMinDistance = 100.0f;
const float    HeartBeatCreatureMaxDistance = 400.0f;
const float    HelpSpritesTownDistance = 300.0f;
const float    AlignmentChangeDecay = 0.95f;
const float    AlignmentChangeScale = 2.0f;
const float    SameAlignmentThreshold = 0.75f;
const float    OppositeAlignmentThreshold = 0.4f;
const float    DestroyBuildingGuidanceFraction = 0.4f;
const int      PlayerWatchingDistance = 100;

const GGuidance::SFXInfo GGuidance::Info[GUIDANCE_SFX_TYPE_LAST] = {
	{50, 1, false},    //
	{25, 1, false},    //
	{40, 1, true},     //
	{50, 1, false},    //
	{0, 0, true},      //
	{30, 1, true},     //
	{0, 1, true},      //
	{0, 1, true},      //
	{100, 1, true},    //
	{1000, 2, false},  //
	{1500, 2, false},  //
	{2000, 3, false},  //
	{1000, 2, false},  //
	{1000, 3, true},   //
	{2500, 3, false},  //
	{2500, 3, false},  //
	{1000, 4, false},  //
	{2500, 2, false},  //
	{3000, 3, false},  //
	{1000, 2, false},  //
	{1000, 2, false},  //
	{200, 1, true},    //
	{1000, 2, false},  //
	{1000, 2, false},  //
	{500, 2, false},   //
	{5000, 2, true},   //
	{5000, 2, true},   //
	{600, 1, false},   //
	{10000, 2, false}, //
	{10000, 2, false}, //
	{1000, 3, true},   //
	{0, 0, true},      //
	{0, 0, true},      //
};

const float GGuidance::DesireThresholds[GUIDANCE_DESIRE_STRENGTH_LAST] = {0.45f, 0.65f, 0.85f};

const unsigned long GGuidance::DesireSamples[GUIDANCE_DESIRE_SAMPLE_LAST][GUIDANCE_DESIRE_STRENGTH_LAST] = {
	{HELP_TEXT_VILLAGER_VOICE_DESIRE_FOOD_01, HELP_TEXT_VILLAGER_VOICE_DESIRE_FOOD_02,
     HELP_TEXT_VILLAGER_VOICE_DESIRE_FOOD_03}, //
	{HELP_TEXT_VILLAGER_VOICE_DESIRE_WOOD_01, HELP_TEXT_VILLAGER_VOICE_DESIRE_WOOD_02,
     HELP_TEXT_VILLAGER_VOICE_DESIRE_WOOD_03}, //
	{0, 0, 0},                                 //
	{HELP_TEXT_VILLAGER_VOICE_DESIRE_PROTECTION_01, HELP_TEXT_VILLAGER_VOICE_DESIRE_PROTECTION_02,
     HELP_TEXT_VILLAGER_VOICE_DESIRE_PROTECTION_03}, //
	{HELP_TEXT_VILLAGER_VOICE_DESIRE_MERCY_01, HELP_TEXT_VILLAGER_VOICE_DESIRE_MERCY_02,
     HELP_TEXT_VILLAGER_VOICE_DESIRE_MERCY_03}, //
	{HELP_TEXT_VILLAGER_VOICE_DESIRE_BUILD_03, HELP_TEXT_VILLAGER_VOICE_DESIRE_BUILD_03,
     HELP_TEXT_VILLAGER_VOICE_DESIRE_BUILD_03}, //
	{HELP_TEXT_VILLAGER_VOICE_DESIRE_EXPAND_01, HELP_TEXT_VILLAGER_VOICE_DESIRE_EXPAND_02,
     HELP_TEXT_VILLAGER_VOICE_DESIRE_EXPAND_03}, //
	{0, 0, 0},                                   //
	{HELP_TEXT_VILLAGER_VOICE_DESIRE_OFFSPRING_01, HELP_TEXT_VILLAGER_VOICE_DESIRE_OFFSPRING_02,
     HELP_TEXT_VILLAGER_VOICE_DESIRE_OFFSPRING_03}, //
	{0, 0, 0},                                      //
	{0, 0, 0},                                      //
	{0, 0, 0},                                      //
	{0, 0, 0},                                      //
	{0, 0, 0},                                      //
	{0, 0, 0},                                      //
	{0, 0, 0},                                      //
	{0, 0, 0},                                      //
	{HELP_TEXT_GUIDANCE_SAMPLE_NEEDWORSHIPPERS_FOOD_01, HELP_TEXT_GUIDANCE_SAMPLE_NEEDWORSHIPPERS_FOOD_02,
     HELP_TEXT_GUIDANCE_SAMPLE_NEEDWORSHIPPERS_FOOD_03}, //
	{HELP_TEXT_GUIDANCE_SAMPLE_NEEDWORSHIPPERS_01, HELP_TEXT_GUIDANCE_SAMPLE_NEEDWORSHIPPERS_02,
     HELP_TEXT_GUIDANCE_SAMPLE_NEEDWORSHIPPERS_03}, //
};

const unsigned long GGuidance::DiscipleSamples[VILLAGER_DISCIPLE_LAST] = {
	0,                          //
	HELP_TEXT_DISCIPLE_GOOD_01, //
	HELP_TEXT_DISCIPLE_GOOD_03, //
	HELP_TEXT_DISCIPLE_GOOD_06, //
	HELP_TEXT_DISCIPLE_GOOD_05, //
	HELP_TEXT_DISCIPLE_GOOD_07, //
	0,                          //
	HELP_TEXT_DISCIPLE_GOOD_08, //
	HELP_TEXT_DISCIPLE_GOOD_02, //
	HELP_TEXT_DISCIPLE_GOOD_04, //
	0,                          //
	0,                          //
	0,                          //
};

const GGuidance::OneOffGuidance GGuidance::OneOffs[ONE_OFF_GUIDANCE_TYPE_LAST] = {
	{HELP_TEXT_MULTIPLAYER_BANTER_SET_01_TEXT_05, 0.02f},   //
	{HELP_TEXT_MULTIPLAYER_BANTER_SET_01_TEXT_14, 0.0002f}, //
	{HELP_TEXT_MULTIPLAYER_BANTER_SET_01_TEXT_15, 0.01f},   //
	{HELP_TEXT_MULTIPLAYER_BANTER_SET_01_TEXT_18, 0.01f},   //
	{HELP_TEXT_MULTIPLAYER_BANTER_SET_01_TEXT_22, 0.05f},   //
	{HELP_TEXT_MULTIPLAYER_BANTER_SET_01_TEXT_23, 0.1f},    //
	{HELP_TEXT_MULTIPLAYER_BANTER_SET_01_TEXT_25, 0.025f},  //
};

bool32_t   CreatureInTemple = true;
static int MoonPhaseCountdown = 1;
// BW1W120 00d9a8e8 BW1M119 null
static uint32_t UnusedStatic = 0;

GHelpSpritesGuidance GHelpSpritesGuidance::Infos[HELP_SPRITES_GUIDANCE_LAST];

unsigned long GGuidance::GetDesireSample(unsigned long type, float desire)
{
	float value = desire - GRand::LocalFloatRand(desire * (1.0f / 3.0f));
	if (value >= DesireThresholds[GUIDANCE_DESIRE_STRENGTH_HIGH])
	{
		return DesireSamples[type][GUIDANCE_DESIRE_STRENGTH_LOW];
	}
	if (value >= DesireThresholds[GUIDANCE_DESIRE_STRENGTH_MEDIUM])
	{
		return DesireSamples[type][GUIDANCE_DESIRE_STRENGTH_MEDIUM];
	}
	if (value >= DesireThresholds[GUIDANCE_DESIRE_STRENGTH_LOW])
	{
		return DesireSamples[type][GUIDANCE_DESIRE_STRENGTH_HIGH];
	}
	return 0;
}

GGuidance::GGuidance() {}

GGuidance::~GGuidance() {}

unsigned long GGuidance::GetDiscipleSample(VILLAGER_DISCIPLE disciple, GUIDANCE_ALIGNMENT alignment)
{
	if (disciple == VILLAGER_DISCIPLE_CHANGE_HOUSE)
	{
		switch (alignment)
		{
		case GUIDANCE_ALIGNMENT_NONE:
		case GUIDANCE_ALIGNMENT_GOOD:
			return GRand::LocalFloatRand(1.0f) > 0.5f ? HELP_TEXT_GOOD_LIVE_HERE_01 : HELP_TEXT_GOOD_LIVE_HERE_02;
		case GUIDANCE_ALIGNMENT_EVIL:
			return GRand::LocalFloatRand(1.0f) > 0.5f ? HELP_TEXT_EVIL_LIVE_HERE_01 : HELP_TEXT_EVIL_LIVE_HERE_02;
		}
		return 0;
	}
	return DiscipleSamples[disciple];
}

void GGuidance::Close()
{
	delete PlayOptions;
	LastThingsList.DeleteAll();
}

void GGuidance::Init(GInterfaceStatus& status)
{
	PlayOptions = NEW(252) LH_SamplePlayOptions;
	PlayOptions->Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_GUIDANCE);
	PlayOptions->Positional = false;
	PlayOptions->Follow = false;
	PlayOptions->PlayType = LH_SAMPLE_PLAY_TYPE_ONCE;
	for (uint32_t i = 0; i < GUIDANCE_SFX_TYPE_LAST; i++)
	{
		LastPlayed[i] = max((int)(GGame::g_game->data.GetGameTurn() - GRand::LocalRand(Info[i].MinTime)), 0);
	}
	LastThingsList.RemoveAll();
	HeartBeatBeatsPerMinute = GUIDANCE_HEART_BEAT_MIN_BEATS_PER_MINUTE;
	InterfaceStatus = &status;
	LastDesireSample = 0;
	LastBeliefSample = 0;
	HeartBeatSFXPlaying = false;
	HeartBeatSFXFrequencyPerSecond = 0.0f;
	HeartBeatPhase = 0.0f;
	NonInterpedHeartBeatPulseValue = 0.0f;
	PreviousHeartBeatPulseValue = 0.0f;
	SmoothedBelief = 0.0f;
	SmoothedInfluence = 0.0f;
	RaiseTotemStrength = 0.0f;
	AlignmentChange = 0.0f;
	for (int j = 0; j < ONE_OFF_GUIDANCE_TYPE_LAST; j++)
	{
		OneOffSaid[j] = false;
	}
	CreatureInTemple = true;
}

uint32_t GGuidance::GetTimeSinceLastPlayed(GUIDANCE_SFX_TYPE type)
{
	return GGame::g_game->data.GetGameTurn() - LastPlayed[type];
}

uint32_t GGuidance::GetTimeSinceDesiresFirstPlayedForThisThing(GameThingWithPos* thing)
{
	for (LHLinkedNode<LastThings*>* node = LastThingsList.GetStart(); node != NULL; node = node->next.Get())
	{
		LastThings* last = node->payload;
		if (last->Thing == thing)
		{
			if (GGame::g_game->data.GetGameTurn() - last->Turn > DesireThingResetTime)
			{
				last->Turn = GGame::g_game->data.GetGameTurn();
			}
			return GGame::g_game->data.GetGameTurn() - last->Turn;
		}
	}

	LastThingsList.Add(NEW(303) LastThings(thing));
	return 0;
}

GGuidance::LastThings::LastThings(GameThingWithPos* thing) : Thing(thing), Turn(GGame::g_game->data.GetGameTurn()) {}

uint32_t GGuidance::GetRandomPlayTime(GUIDANCE_SFX_TYPE type)
{
	float randomTime =
		(Info[type].MinTime * GUIDANCE_RANDOM_PLAY_TIME_SCALE) * (1.0f - POWER(GRand::LocalFloatRand(1.0f), 3));
	return Info[type].MinTime + GRand::LocalRand((long)randomTime);
}

bool32_t GGuidance::PlayNow(GUIDANCE_SFX_TYPE type)
{
	if (Info[type].AlwaysPlay || GGame::g_game->LandNumber != GAME_LAND_NUMBER_FIRST ||
	    GGame::g_game->IsMultiplayerGame() || GGame::g_game->SkirmishGame)
	{
		if (GGame::g_game->help_system->GetHelpLevel() >= Info[type].HelpLevel)
		{
			uint32_t time = GetRandomPlayTime(type);
			if (GetTimeSinceLastPlayed(type) > time)
			{
				return true;
			}
		}
	}
	return false;
}

bool32_t GGuidance::HelpSpritesPlayNow(GUIDANCE_SFX_TYPE type)
{
	return PlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES) && PlayNow(type);
}

void GGuidance::ProcessTownDesireSFX(GInterfaceStatus& status)
{
	if (GGame::g_game->data.GetGameTurn() % TownDesireFrequency == 0 &&
	    status.guidance->PlayNow(GUIDANCE_SFX_TYPE_TOWN_DESIRE))
	{
		unsigned long     sample = 0;
		float             desire = 0.0f;
		GameThingWithPos* thing = NULL;
		status.guidance->CheckTownDesiresSFX(&sample, &desire, &thing);
		status.guidance->CheckWorshipSiteDesiresSFX(&sample, &desire, &thing);
		if (desire > DesireSampleMinDesire)
		{
			float strength = desire - (GRand::LocalFloatRand(desire * 0.5f));
			if (thing != NULL)
			{
				GGuidance* guidance = status.guidance;
				guidance->PlaySample(true, sample, status.GetPlayer()->player_number, GUIDANCE_SFX_TYPE_TOWN_DESIRE,
				                     GUIDANCE_SAMPLE_VOLUME, GUIDANCE_SAMPLE_PITCH_NORMAL, GUIDANCE_SAMPLE_PAN_CENTRE,
				                     thing->Pos, DesireSampleMaxDistance * strength, true);
				status.guidance->LastDesireSample = sample;
			}
		}
	}
}

void GGuidance::CheckTownDesiresSFX(unsigned long* sample, float* desire, GameThingWithPos** thing)
{
	MapCoords pos(InterfaceStatus->CameraPos);
	Town*     best = NULL;
	float     bestDistance = DesireSampleMaxDistance;
	for (GPlayer* player = GGame::g_game->GetNextPlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayer(player))
	{
		for (Town* town = player->towns.Get(); town != NULL; town = town->next)
		{
			StoragePit* pit = town->GetStoragePit();
			if (pit != NULL && town->GetPopulation() != 0)
			{
				float distance = GUtils::GetDistanceInMetres(&pos, &pit->Pos);
				if (distance < bestDistance)
				{
					bestDistance = distance;
					best = town;
				}
			}
		}
	}
	if (best != NULL)
	{
		*thing = best;
		best->GetStoragePit();
		for (int i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
		{
			DesireSort&   sort = best->desire.sorts2[i];
			float         raw = best->GetRawDesire(sort.Type);
			unsigned long desireSample = GetDesireSample(sort.Type, sort.Desire);
			if (desireSample != 0)
			{
				float value = CalculateDesireSampleDesire(best, bestDistance, raw, desireSample);
				if (value > *desire)
				{
					*desire = value;
					*sample = desireSample;
				}
			}
		}
	}
}

void GGuidance::CheckWorshipSiteDesiresSFX(unsigned long* sample, float* desire, GameThingWithPos** thing)
{
	MapCoords    pos(InterfaceStatus->CameraPos);
	float        bestDistance = DesireSampleMaxDistance;
	WorshipSite* best = NULL;
	Citadel*     citadel = InterfaceStatus->GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		for (int i = 0; i < MAX_WORSHIP_SITES; i++)
		{
			if (citadel->WorshipSites[i] != NULL && citadel->WorshipSites[i]->GetNumberVillagersWorshipping() > 0)
			{
				float distance = GUtils::GetDistanceInMetres(&citadel->WorshipSites[i]->Pos, &pos);
				if (distance < bestDistance)
				{
					best = citadel->WorshipSites[i];
					bestDistance = distance;
				}
			}
		}
		if (best != NULL)
		{
			float         food = best->CalculateDesireForFood();
			float         strain = min(citadel->WorshipStrainSoundFrac, 1.0f);
			unsigned long foodSample = GetDesireSample(GUIDANCE_DESIRE_SAMPLE_WORSHIP_FOOD, food);
			unsigned long strainSample = GetDesireSample(GUIDANCE_DESIRE_SAMPLE_WORSHIP_STRAIN, food);
			float         foodDesire =
				foodSample != 0 ? CalculateDesireSampleDesire(best, bestDistance, food, foodSample) : 0.0f;
			float strainDesire =
				strainSample != 0 ? CalculateDesireSampleDesire(best, bestDistance, strain, strainSample) : 0.0f;
			if (foodDesire > strainDesire)
			{
				*sample = foodSample;
				*desire = foodDesire;
				*thing = best->GetCitadel();
			}
			if (strainDesire != 0.0f)
			{
				*sample = strainSample;
				*desire = strainDesire;
				*thing = best->GetCitadel();
			}
		}
	}
}

float GGuidance::CalculateDesireSampleDesire(GameThingWithPos* thing, float distance, float desire,
                                             unsigned long sample)
{
	float timeFraction =
		min((float)GetTimeSinceLastPlayed(GUIDANCE_SFX_TYPE_TOWN_DESIRE) / DesireSampleRepeatTime, 1.0f);
	float thingFraction = min((float)GetTimeSinceDesiresFirstPlayedForThisThing(thing) / DesireThingRepeatTime, 1.0f);
	float thingFactor = 1.0f - POWER(thingFraction, 3);
	float distanceFraction = min(distance / DesireSampleMaxDistance, 1.0f);
	float distanceFactor = 1.0f - POWER(distanceFraction, 2);
	float desireFactor = POWER(min(desire, 1.0f), 3);
	float repeatFactor = sample == LastDesireSample ? POWER(timeFraction, 3) : 1.0f;
	return desireFactor * distanceFactor * thingFactor * repeatFactor * timeFraction * 2.0f;
}

void GGuidance::ResourceDropSFX(GInterfaceStatus& status, const MapCoords& pos, RESOURCE_RAIN_TYPE type)
{
	if (status.guidance->PlayNow(GUIDANCE_SFX_TYPE_RESOURCE_DROP))
	{
		Town* town = pos.GetNearestTown(ResourceDropTownDistance);
		if (town != NULL)
		{
			GGuidance*    guidance = status.guidance;
			unsigned long sample = guidance->GetResourceDropSample(*town, type);
			if (sample != 0)
			{
				guidance = status.guidance;
				guidance->PlaySample(true, sample, status.GetPlayer()->player_number, GUIDANCE_SFX_TYPE_RESOURCE_DROP,
				                     GUIDANCE_SAMPLE_VOLUME, GUIDANCE_SAMPLE_PITCH_NORMAL, GUIDANCE_SAMPLE_PAN_CENTRE,
				                     pos, ResourceDropMaxDistance, true);
			}
		}
	}
}

static inline float GetTotalRawDesire(TownDesire& desire, TOWN_DESIRE_INFO type)
{
	return desire.RawDesire[type] + desire.DesireBoost[type] + desire.DesireCheat[type];
}

unsigned long GGuidance::GetResourceDropSample(Town& town, RESOURCE_RAIN_TYPE type)
{
	switch (type)
	{
	case RESOURCE_RAIN_TYPE_FOOD:
		if (GetTotalRawDesire(town.desire, TOWN_DESIRE_INFO_FOR_FOOD) >= ResourceDropPleasedDesire)
		{
			switch (GRand::LocalRand(3))
			{
			case 0:
				return HELP_TEXT_VILLAGER_VOICE_PLEASED_FOOD_01;
			case 1:
				return HELP_TEXT_VILLAGER_VOICE_PLEASED_FOOD_02;
			case 2:
				return HELP_TEXT_VILLAGER_VOICE_PLEASED_FOOD_03;
			}
		}
		else if (GetTotalRawDesire(town.desire, TOWN_DESIRE_INFO_FOR_FOOD) < ResourceDropDispleasedDesire)
		{
			switch (GRand::LocalRand(3))
			{
			case 0:
				return HELP_TEXT_VILLAGER_VOICE_DISPLEASED_FOOD_01;
			case 1:
				return HELP_TEXT_VILLAGER_VOICE_DISPLEASED_FOOD_02;
			case 2:
				return HELP_TEXT_VILLAGER_VOICE_DISPLEASED_FOOD_03;
			}
		}
		break;
	case RESOURCE_RAIN_TYPE_WOOD:
		if (GetTotalRawDesire(town.desire, TOWN_DESIRE_INFO_FOR_WOOD) >= ResourceDropPleasedDesire)
		{
			switch (GRand::LocalRand(3))
			{
			case 0:
				return HELP_TEXT_VILLAGER_VOICE_PLEASED_WOOD_01;
			case 1:
				return HELP_TEXT_VILLAGER_VOICE_PLEASED_WOOD_02;
			case 2:
				return HELP_TEXT_VILLAGER_VOICE_PLEASED_WOOD_03;
			}
		}
		else if (GetTotalRawDesire(town.desire, TOWN_DESIRE_INFO_FOR_WOOD) < ResourceDropDispleasedDesire)
		{
			switch (GRand::LocalRand(3))
			{
			case 0:
				return HELP_TEXT_VILLAGER_VOICE_PLEASED_WOOD_01;
			case 1:
				return HELP_TEXT_VILLAGER_VOICE_PLEASED_WOOD_02;
			case 2:
				return HELP_TEXT_VILLAGER_VOICE_PLEASED_WOOD_03;
			}
		}
		break;
	case RESOURCE_RAIN_TYPE_WATER:
		if (GetTotalRawDesire(town.desire, TOWN_DESIRE_INFO_FOR_RAIN) >= ResourceDropPleasedDesire)
		{
			switch (GRand::LocalRand(3))
			{
			case 0:
				return HELP_TEXT_VILLAGER_VOICE_PLEASED_RAIN_01;
			case 1:
				return HELP_TEXT_VILLAGER_VOICE_PLEASED_RAIN_02;
			case 2:
				return HELP_TEXT_VILLAGER_VOICE_PLEASED_RAIN_03;
			}
		}
		else if (GetTotalRawDesire(town.desire, TOWN_DESIRE_INFO_FOR_RAIN) < ResourceDropDispleasedDesire)
		{
			switch (GRand::LocalRand(3))
			{
			case 0:
				return HELP_TEXT_VILLAGER_VOICE_PLEASED_RAIN_01;
			case 1:
				return HELP_TEXT_VILLAGER_VOICE_PLEASED_RAIN_02;
			case 2:
				return HELP_TEXT_VILLAGER_VOICE_PLEASED_RAIN_03;
			}
		}
		break;
	}
	return 0;
}

void GGuidance::TownAttackSFX(GInterfaceStatus& status, Town& town, EffectValues& values)
{
	if (status.guidance->PlayNow(GUIDANCE_SFX_TYPE_TOWN_ATTACK) && town.GetPopulation() != 0)
	{
		GGuidance* guidance = status.guidance;
		uint32_t   effect = guidance->GetStrongestEffect(values);
		if (effect != EFFECT_TYPE_LAST)
		{
			LHLinkedList<uint32_t> samples;
			samples.Add(HELP_TEXT_VILLAGER_VOICE_ATTACK_01);
			samples.Add(HELP_TEXT_VILLAGER_VOICE_ATTACK_02);
			samples.Add(HELP_TEXT_VILLAGER_VOICE_ATTACK_03);
			samples.Add(HELP_TEXT_VILLAGER_VOICE_ATTACK_04);
			samples.Add(HELP_TEXT_VILLAGER_VOICE_ATTACK_05);
			samples.Add(HELP_TEXT_VILLAGER_VOICE_ATTACK_06);
			samples.Add(HELP_TEXT_VILLAGER_VOICE_ATTACK_07);
			samples.Add(HELP_TEXT_VILLAGER_VOICE_ATTACK_08);
			samples.Add(HELP_TEXT_VILLAGER_VOICE_ATTACK_09);
			samples.Add(HELP_TEXT_VILLAGER_VOICE_ATTACK_10);
			if (effect == EFFECT_TYPE_BURN)
			{
				samples.Add(HELP_TEXT_VILLAGER_VOICE_FIRE_01);
				samples.Add(HELP_TEXT_VILLAGER_VOICE_FIRE_02);
				samples.Add(HELP_TEXT_VILLAGER_VOICE_FIRE_03);
				samples.Add(HELP_TEXT_VILLAGER_VOICE_FIRE_04);
				samples.Add(HELP_TEXT_VILLAGER_VOICE_FIRE_05);
				samples.Add(HELP_TEXT_VILLAGER_VOICE_FIRE_06);
				samples.Add(HELP_TEXT_VILLAGER_VOICE_FIRE_07);
				samples.Add(HELP_TEXT_VILLAGER_VOICE_FIRE_08);
				samples.Add(HELP_TEXT_VILLAGER_VOICE_FIRE_09);
				samples.Add(HELP_TEXT_VILLAGER_VOICE_FIRE_10);
			}
			if (values.AppliedBy != NULL)
			{
				uint32_t attackSample = values.AppliedBy->GetSampleForAttack();
				if (attackSample != 0)
				{
					samples.Add(attackSample);
					samples.Add(attackSample);
					samples.Add(attackSample);
					samples.Add(attackSample);
					samples.Add(attackSample);
					samples.Add(attackSample);
					samples.Add(attackSample);
					samples.Add(attackSample);
					samples.Add(attackSample);
					samples.Add(attackSample);
				}
			}
			float                   multiplier = min(town.OtherInteractionTotal / 5.0f, 1.0f) + 1.0f;
			LHLinkedNode<uint32_t>* node = samples.GetNodeAtPosition(GRand::LocalRand(samples.count));
			uint32_t                sample = node != NULL ? node->payload : 0;
			guidance = status.guidance;
			guidance->PlaySample(true, sample, status.GetPlayer()->player_number, GUIDANCE_SFX_TYPE_TOWN_ATTACK,
			                     GUIDANCE_SAMPLE_VOLUME, GUIDANCE_SAMPLE_PITCH_NORMAL, GUIDANCE_SAMPLE_PAN_CENTRE,
			                     town.Pos, TownAttackMaxDistance * multiplier, true);
			samples.RemoveAll();
		}
	}
	GInterfaceStatus* myStatus = GGame::g_game->MyInterfaceStatus();
	if (town.GetPlayer() != NULL && town.GetPlayer()->IsMemberOfThisPlayer(myStatus))
	{
		myStatus->guidance->HelpSpritesTownBeingAttacked(town, values);
	}
}

uint32_t GameThing::GetSampleForAttack()
{
	return 0;
}

uint32_t Spell::GetSampleForAttack()
{
	const GObjectInfo* info = SpellSeedLink->info;
	if (GSpellSeedInfo::GetTypeFromInfo((const GSpellSeedInfo*)info) == SPELL_SEED_TYPE_LIGHTNING_BOLT)
	{
		switch (GRand::LocalRand(10))
		{
		case 0:
			return HELP_TEXT_VILLAGER_VOICE_LIGHTNING_01;
		case 1:
			return HELP_TEXT_VILLAGER_VOICE_LIGHTNING_02;
		case 2:
			return HELP_TEXT_VILLAGER_VOICE_LIGHTNING_03;
		case 3:
			return HELP_TEXT_VILLAGER_VOICE_LIGHTNING_04;
		case 4:
			return HELP_TEXT_VILLAGER_VOICE_LIGHTNING_05;
		case 5:
			return HELP_TEXT_VILLAGER_VOICE_LIGHTNING_06;
		case 6:
			return HELP_TEXT_VILLAGER_VOICE_LIGHTNING_07;
		case 7:
			return HELP_TEXT_VILLAGER_VOICE_LIGHTNING_08;
		case 8:
			return HELP_TEXT_VILLAGER_VOICE_LIGHTNING_09;
		case 9:
			return HELP_TEXT_VILLAGER_VOICE_LIGHTNING_10;
		}
	}
	return 0;
}

uint32_t Rock::GetSampleForAttack()
{
	switch (GRand::LocalRand(10))
	{
	case 0:
		return HELP_TEXT_VILLAGER_VOICE_ROCKS_01;
	case 1:
		return HELP_TEXT_VILLAGER_VOICE_ROCKS_02;
	case 2:
		return HELP_TEXT_VILLAGER_VOICE_ROCKS_03;
	case 3:
		return HELP_TEXT_VILLAGER_VOICE_ROCKS_04;
	case 4:
		return HELP_TEXT_VILLAGER_VOICE_ROCKS_05;
	case 5:
		return HELP_TEXT_VILLAGER_VOICE_ROCKS_06;
	case 6:
		return HELP_TEXT_VILLAGER_VOICE_ROCKS_07;
	case 7:
		return HELP_TEXT_VILLAGER_VOICE_ROCKS_08;
	case 8:
		return HELP_TEXT_VILLAGER_VOICE_ROCKS_09;
	case 9:
		return HELP_TEXT_VILLAGER_VOICE_ROCKS_10;
	}
	return 0;
}

uint32_t Creature::GetSampleForAttack()
{
	switch (GRand::LocalRand(10))
	{
	case 0:
		return HELP_TEXT_VILLAGER_VOICE_MONSTER_01;
	case 1:
		return HELP_TEXT_VILLAGER_VOICE_MONSTER_02;
	case 2:
		return HELP_TEXT_VILLAGER_VOICE_MONSTER_03;
	case 3:
		return HELP_TEXT_VILLAGER_VOICE_MONSTER_04;
	case 4:
		return HELP_TEXT_VILLAGER_VOICE_MONSTER_05;
	case 5:
		return HELP_TEXT_VILLAGER_VOICE_MONSTER_06;
	case 6:
		return HELP_TEXT_VILLAGER_VOICE_MONSTER_07;
	case 7:
		return HELP_TEXT_VILLAGER_VOICE_MONSTER_08;
	case 8:
		return HELP_TEXT_VILLAGER_VOICE_MONSTER_09;
	case 9:
		return HELP_TEXT_VILLAGER_VOICE_MONSTER_10;
	}
	return 0;
}

uint32_t GameThing::GetGuidanceResourceType()
{
	return RESOURCE_RAIN_TYPE_NONE;
}

uint32_t Pot::GetGuidanceResourceType()
{
	if (GetResourceType() == RESOURCE_TYPE_FOOD)
	{
		return RESOURCE_RAIN_TYPE_FOOD;
	}
	if (GetResourceType() == RESOURCE_TYPE_WOOD)
	{
		return RESOURCE_RAIN_TYPE_WOOD;
	}
	return RESOURCE_RAIN_TYPE_NONE;
}

uint32_t Animal::GetGuidanceResourceType()
{
	return RESOURCE_RAIN_TYPE_FOOD;
}

uint32_t Tree::GetGuidanceResourceType()
{
	return RESOURCE_RAIN_TYPE_WOOD;
}

uint32_t DeadTree::GetGuidanceResourceType()
{
	return RESOURCE_RAIN_TYPE_WOOD;
}

uint32_t GGuidance::GetStrongestEffect(EffectValues& values)
{
	uint32_t best = EFFECT_TYPE_LAST;
	float    bestValue = 0.0f;
	for (uint32_t i = 0; i < EFFECT_TYPE_LAST; i++)
	{
		if (i == EFFECT_TYPE_HEAL || i == EFFECT_TYPE_ALIGNMENT_MODIFICATION || i == EFFECT_TYPE_BELIEF_MODIFICATION)
		{
			continue;
		}
		float value = i == EFFECT_TYPE_BURN
		                  ? min(values.numbers.values[EFFECT_TYPE_BURN] / GUIDANCE_BURN_EFFECT_SCALE, 1.0f)
		                  : values.numbers.values[i];
		if (value > bestValue)
		{
			bestValue = value;
			best = i;
		}
	}
	return best;
}

void GGuidance::StartRaiseTotemSFX(GInterfaceStatus& status, float strength)
{
	status.guidance->RaiseTotemStrength = strength;
}

void GGuidance::EndRaiseTotemSFX(GInterfaceStatus& status, float strength)
{
	if (strength > status.guidance->RaiseTotemStrength && status.guidance->PlayNow(GUIDANCE_SFX_TYPE_RAISE_TOTEM))
	{
		unsigned long sample = 0;
		switch (status.guidance->GetAlignment())
		{
		case GUIDANCE_ALIGNMENT_GOOD:
			sample = 0;
			break;
		case GUIDANCE_ALIGNMENT_EVIL:
			sample = 0;
			break;
		}
		if (sample != 0)
		{
			status.guidance->PlaySample(false, sample, status.GetPlayer()->GetPlayerNumber(),
			                            GUIDANCE_SFX_TYPE_RAISE_TOTEM, MakeDiscipleVolume, GUIDANCE_SAMPLE_PITCH_NORMAL,
			                            GUIDANCE_SAMPLE_PAN_CENTRE, *(MapCoords*)NULL, 0.0f, true);
		}
	}
}

void GGuidance::MakeDiscipleSFX(GInterfaceStatus& status, VILLAGER_DISCIPLE disciple)
{
	if (status.guidance->PlayNow(GUIDANCE_SFX_TYPE_MAKE_DISCIPLE))
	{
		GGuidance*    guidance = status.guidance;
		unsigned long sample = guidance->GetDiscipleSample(disciple, guidance->GetAlignment());
		guidance = status.guidance;
		guidance->PlaySample(false, sample, status.GetPlayer()->GetPlayerNumber(), GUIDANCE_SFX_TYPE_MAKE_DISCIPLE,
		                     MakeDiscipleVolume, GUIDANCE_SAMPLE_PITCH_NORMAL, GUIDANCE_SAMPLE_PAN_CENTRE,
		                     *(MapCoords*)NULL, 0.0f, true);
	}
}

void GGuidance::BeliefSFX(GInterfaceStatus& status, MapCoords& pos, float strength, GUIDANCE_ALIGNMENT alignment)
{
	if (status.guidance->PlayNow(GUIDANCE_SFX_TYPE_BELIEF))
	{
		strength -= (GRand::LocalFloatRand(strength * (1.0f / 3.0f)));
		if (alignment != GUIDANCE_ALIGNMENT_EVIL && alignment != GUIDANCE_ALIGNMENT_GOOD)
		{
			alignment = GRand::LocalRand(2) != 0 ? GUIDANCE_ALIGNMENT_EVIL : GUIDANCE_ALIGNMENT_GOOD;
		}
		unsigned long sample;
		switch (alignment)
		{
		case GUIDANCE_ALIGNMENT_GOOD:
			if (strength >= 0.7f)
			{
				sample = HELP_TEXT_VILLAGER_VOICE_GOOD_AWE_01;
			}
			else if (strength >= 0.4f)
			{
				sample = HELP_TEXT_VILLAGER_VOICE_GOOD_AWE_02;
			}
			else if (strength > 0.05f)
			{
				sample = HELP_TEXT_VILLAGER_VOICE_GOOD_AWE_03;
			}
			else
			{
				return;
			}
			break;
		case GUIDANCE_ALIGNMENT_EVIL:
			if (strength >= 0.7f)
			{
				sample = HELP_TEXT_VILLAGER_VOICE_EVIL_AWE_01;
			}
			else if (strength >= 0.4f)
			{
				sample = HELP_TEXT_VILLAGER_VOICE_EVIL_AWE_02;
			}
			else if (strength > 0.05f)
			{
				sample = HELP_TEXT_VILLAGER_VOICE_EVIL_AWE_03;
			}
			else
			{
				return;
			}
			break;
		default:
			return;
		}
		float      distance = GUtils::GetDistanceInMetres(&status.Pos, &pos);
		GGuidance* guidance = status.guidance;
		if (guidance->CalculateBeliefSampleDesire(distance, strength, sample) > BeliefSampleMinDesire)
		{
			guidance = status.guidance;
			guidance->PlaySample(true, sample, status.GetPlayer()->GetPlayerNumber(), GUIDANCE_SFX_TYPE_BELIEF,
			                     GUIDANCE_SAMPLE_VOLUME, GUIDANCE_SAMPLE_PITCH_NORMAL, GUIDANCE_SAMPLE_PAN_CENTRE, pos,
			                     BeliefSampleMaxDistance, true);
		}
	}
}

float GGuidance::CalculateBeliefSampleDesire(float distance, float desire, unsigned long sample)
{
	float timeFraction =
		min((float)GetTimeSinceLastPlayed(GUIDANCE_SFX_TYPE_TOWN_DESIRE) / DesireSampleRepeatTime, 1.0f);
	float distanceFraction = min(distance / BeliefSampleMaxDistance, 1.0f);
	float distanceFactor = 1.0f - POWER(distanceFraction, 2);
	float repeatFactor = sample == LastBeliefSample ? POWER(timeFraction, 3) : 1.0f;
	return repeatFactor * distanceFactor * timeFraction;
}

void GGuidance::ProcessHeartBeatSFX()
{
	if (GGame::g_game->data.GetGameTurn() % TownDesireFrequency == 0)
	{
		HeartBeatValue = 0.0f;
		Town* town = NULL;
		while ((town = InterfaceStatus->GetPlayer()->towns.GetNext(town)) != NULL)
		{
			HeartBeatValue += town->GetRawDesire(TOWN_DESIRE_INFO_FOR_PROTECTION);
		}
		float belief = InterfaceStatus->GetPlayer()->GetProportionOfWorldPopulationWhoBelieveInMe();
		float influence = InterfaceStatus->GetPlayer()->GetProportionOfAllPlayersInfluence();
		float influenceRatio = (SmoothedInfluence + 0.001f) / (influence + 0.001f);
		float beliefRatio = (SmoothedBelief + 0.001f) / (belief + 0.001f);
		HeartBeatValue += (influenceRatio - 1.0f) + (beliefRatio - 1.0f);
		SmoothedBelief += (belief - SmoothedBelief) * 0.1f;
		SmoothedInfluence += (influence - SmoothedInfluence) * 0.1f;
		for (GPlayer* player = GGame::g_game->GetNextPlayerAndNeutral(NULL); player != NULL;
		     player = GGame::g_game->GetNextPlayerAndNeutral(player))
		{
			if (player->creature.Get() != NULL && player->GetTempFirstInterfaceStatus() != InterfaceStatus)
			{
				unsigned long distance = 0;
				if (player->creature->Pos.GetNearestTown(&town, &distance, NULL, TRIBE_TYPE_NONE) &&
				    town->GetPlayer()->GetTempFirstInterfaceStatus() == InterfaceStatus)
				{
					if ((float)distance < HeartBeatCreatureMaxDistance)
					{
						HeartBeatValue +=
							1.0f - max(distance - HeartBeatCreatureMinDistance, 0.0f) / HeartBeatCreatureMaxDistance;
					}
				}
			}
		}
		if (HeartBeatValue < 0.0f)
		{
			HeartBeatValue = 0.0f;
		}
		else if (HeartBeatValue > 1.0f)
		{
			HeartBeatValue = 1.0f;
		}
	}
	HeartBeatSFX(HeartBeatValue);
	GGlobal::Global.debug.SetMessage(GUIDANCE_DEBUG_CATEGORY, "HeartBeatvalue: %.2f", HeartBeatValue);
}

void GGuidance::SetHeartBeatSFXFrequencyPerSecond(float frequency)
{
	HeartBeatSFXFrequencyPerSecond = frequency;
}

float GGuidance::GetHeartBeatBeatsPerMinute(float frequency)
{
	return frequency * 100.0f * 0.4;
}

float GGuidance::GetHeartBeatFrequency(float beats_per_minute)
{
	return beats_per_minute / 40.0f;
}

float GGuidance::GetInterpedHeartBeatPulseValue()
{
	return GJUtils::LinterpNoBoundsCheck(PreviousHeartBeatPulseValue, NonInterpedHeartBeatPulseValue,
	                                     GGame::g_game->TurnFraction);
}

float GGuidance::GetNonInterpedHeartBeatPulseValue()
{
	return NonInterpedHeartBeatPulseValue;
}

void GGuidance::HeartBeatSFX(float value)
{
	float frequency = HeartBeatSFXFrequencyPerSecond;
	if (frequency != 0.0f)
	{
		HeartBeatBeatsPerMinute = GetHeartBeatBeatsPerMinute(frequency);
	}
	else
	{
		HeartBeatBeatsPerMinute +=
			((value * GUIDANCE_HEART_BEAT_BEATS_PER_MINUTE_RANGE + GUIDANCE_HEART_BEAT_MIN_BEATS_PER_MINUTE) -
		     HeartBeatBeatsPerMinute) *
			0.1f;
	}
	HeartBeatPhase += GetHeartBeatFrequency(HeartBeatBeatsPerMinute) * GGameInfo::Info.MillisecondsPerGameTurn * 0.001f;
	while (HeartBeatPhase > 1.0f)
	{
		HeartBeatPhase -= 1.0f;
	}
	PreviousHeartBeatPulseValue = NonInterpedHeartBeatPulseValue;
	NonInterpedHeartBeatPulseValue = (1.0f - (float)cos(HeartBeatPhase * TWO_PI)) * 0.5f;
	GInterfaceStatus* status = InterfaceStatus;
	if (status == GGame::g_game->MyInterfaceStatus())
	{
		Citadel* citadel = status->GetPlayer()->GetCitadel();
		if (citadel != NULL)
		{
			CitadelHeart* heart = citadel->GetCitadelHeart();
#ifdef VERSION_BW1WCI
			if (heart != NULL && heart->IsBuilt() && heart->GetLife() > 0.0f &&
			    GGame::g_game->LandNumber != GUIDANCE_HEART_BEAT_SILENT_LAND_NUMBER)
#else
			if (heart != NULL && heart->IsBuilt() && heart->GetLife() > 0.0f)
#endif
			{
				uint32_t player = InterfaceStatus->GetPlayer()->GetPlayerNumber();
				uint32_t pitch = (uint32_t)HeartBeatBeatsPerMinute;
				PlayOptions->Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
				PlayOptions->LoopCount = LH_SAMPLE_LOOP_FOREVER;
				PlayOptions->PlayType = LH_SAMPLE_PLAY_TYPE_ONCE;
				PlaySample(true, LH_SAMPLE_G_HEARTBEAT_01, player, GUIDANCE_SFX_TYPE_HEART_BEAT, GUIDANCE_SAMPLE_VOLUME,
				           pitch, GUIDANCE_SAMPLE_PAN_CENTRE, citadel->Pos, GUIDANCE_HEART_BEAT_MAX_DISTANCE, false);
				PlayOptions->Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_GUIDANCE);
				PlayOptions->LoopCount = 0;
				GGlobal::Global.audio->SampleSetPitch(GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME),
				                                      player, LH_SAMPLE_G_HEARTBEAT_01, pitch);
			}
		}
	}
}

void GGuidance::StopHeartBeatSFX()
{
	GGlobal::Global.audio->StopPlayingSoundEffect(
		LH_SAMPLE_G_HEARTBEAT_01, InterfaceStatus->GetPlayer()->GetPlayerNumber(), AUDIO_SFX_BANK_TYPE_IN_GAME);
	HeartBeatSFXPlaying = false;
}

GUIDANCE_ALIGNMENT GGuidance::GetAlignment()
{
	if (InterfaceStatus->GetPlayer()->GetAlignmentValue() > GoodAlignmentThreshold)
	{
		return GUIDANCE_ALIGNMENT_GOOD;
	}
	if (InterfaceStatus->GetPlayer()->GetAlignmentValue() < EvilAlignmentThreshold)
	{
		return GUIDANCE_ALIGNMENT_EVIL;
	}
	return GUIDANCE_ALIGNMENT_NONE;
}

void GGuidance::PlaySample(bool32_t positional, unsigned long sample, unsigned long object, GUIDANCE_SFX_TYPE type,
                           unsigned long volume, unsigned long pitch, unsigned long pan, const MapCoords& pos,
                           float max_distance, bool32_t help_text)
{
	PlayOptions->Volume = volume;
	PlayOptions->Pitch = pitch;
	PlayOptions->Pan = pan;
#ifdef VERSION_BW1W130
	if (LHSys::TheSystem.GloveActive)
	{
		PlayOptions->SampleNumber = help_text ? GloveHelpTextSamples[sample].Sample : sample;
	}
	else
	{
		PlayOptions->SampleNumber = help_text ? HelpTextSamples[sample].Sample : sample;
	}
#else
	PlayOptions->SampleNumber = help_text ? HelpTextSamples[sample].Sample : sample;
#endif
	PlayOptions->AttachedObject = (Base*)object;
	if (positional)
	{
		PlayOptions->Positional = true;
		if (&pos == NULL)
		{
			return;
		}
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(pos, point);
		PlayOptions->XPos = point.x;
		PlayOptions->YPos = point.y;
		PlayOptions->ZPos = point.z;
		PlayOptions->OverrideFlags = LH_SAMPLE_OVERRIDE_MIN_DISTANCE | LH_SAMPLE_OVERRIDE_MAX_DISTANCE;
		PlayOptions->MaxDistance = max_distance;
		PlayOptions->MinDistance = max_distance * 0.333f;
		PlayOptions->Follow = false;
	}
	else
	{
		PlayOptions->Positional = false;
	}
	GGlobal::Global.audio->PlaySoundEffect(PlayOptions);
	if (type < GUIDANCE_SFX_TYPE_LAST)
	{
		LastPlayed[type] = GGame::g_game->data.GetGameTurn();
	}
}

void GGuidance::VillagerDeathSFX(GInterfaceStatus& status)
{
	if (status.guidance->PlayNow(GUIDANCE_SFX_TYPE_VILLAGER_DEATH))
	{
		unsigned long sample = GRand::LocalRand(5) + HELP_TEXT_DEATH_IN_VILLAGE_06;
		GGuidance*    guidance = status.guidance;
		guidance->PlaySample(false, sample, status.GetPlayer()->GetPlayerNumber(), GUIDANCE_SFX_TYPE_VILLAGER_DEATH,
		                     GUIDANCE_SAMPLE_VOLUME, GUIDANCE_SAMPLE_PITCH_NORMAL, GUIDANCE_SAMPLE_PAN_CENTRE,
		                     *(MapCoords*)NULL, 0.0f, true);
	}
}

void GGuidance::HelpSpritesTownBeingAttacked(Town& town, EffectValues& values)
{
	GPlayer* attacker = values.GetCausedPlayer();
	if (town.GetPlayer() == GGame::g_game->MyPlayer() && attacker != NULL && attacker != GGame::g_game->MyPlayer() &&
	    town.GetPopulation() != 0 && PlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_TOWN_BEING_ATTACKED) &&
	    town.PlayerInteract[attacker->GetPlayerNumber()].Aggression > TownAttackAggressionThreshold)
	{
		uint32_t sample = GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_TOWN_BEING_ATTACKED].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_TOWN_BEING_ATTACKED);
	}
}

void GGuidance::HelpSpritesCreatureBeingAttacked(Creature* creature, EffectValues& values)
{
	if (CreatureInTemple && HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_CREATURE_BEING_ATTACKED))
	{
		uint32_t sample =
			GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_CREATURE_BEING_ATTACKED].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_CREATURE_BEING_ATTACKED);
	}
}

void GGuidance::HelpSpritesCreatureAttackingThem(Creature* creature, EffectValues& values)
{
	if (CreatureInTemple && HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_CREATURE_ATTACKING_THEM))
	{
		uint32_t sample =
			GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_CREATURE_ATTACKING_THEM].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_CREATURE_ATTACKING_THEM);
	}
}

void GGuidance::HelpSpritesLosingVillagers(Villager* villager)
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_LOSING_VILLAGERS) && villager != NULL &&
	    villager->Pos.GetDistance(GGame::g_game->MyInterface()->GetHandRenderCollidePos()) < HelpSpritesTownDistance)
	{
		uint32_t sample = GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_LOSING_VILLAGERS].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_LOSING_VILLAGERS);
	}
}

void GGuidance::HelpSpritesAttackingTown(Town& town, EffectValues& values)
{
	if (town.GetPlayer() != GGame::g_game->MyPlayer() &&
	    HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_ATTACKING_TOWN) && town.GetPopulation() != 0)
	{
		uint32_t sample = GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_ATTACKING_TOWN].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_ATTACKING_TOWN);
	}
}

void GGuidance::HelpSpritesLowOnFood(Town& town, float value)
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_LOW_ON_FOOD) && town.GetPopulation() != 0 &&
	    town.GetStoragePit() != NULL && town.GetStoragePit()->IsFunctional() &&
	    town.Pos.GetDistance(GGame::g_game->MyInterface()->GetHandRenderCollidePos()) < HelpSpritesTownDistance)
	{
		uint32_t sample =
			GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_LOW_ON_FOOD].GetRandomSampleBasedOnValue(value);
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_LOW_ON_FOOD);
	}
}

void GGuidance::HelpSpritesLowOnWood(Town& town, float value)
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_LOW_ON_WOOD) && town.GetPopulation() != 0 &&
	    town.GetStoragePit() != NULL && town.GetStoragePit()->IsFunctional() &&
	    town.Pos.GetDistance(GGame::g_game->MyInterface()->GetHandRenderCollidePos()) < HelpSpritesTownDistance)
	{
		uint32_t sample =
			GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_LOW_ON_WOOD].GetRandomSampleBasedOnValue(value);
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_LOW_ON_WOOD);
	}
}

void GGuidance::HelpSpritesInjuredPeople(Town& town, float value)
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_INJURED_PEOPLE) && town.GetPopulation() != 0 &&
	    town.Pos.GetDistance(GGame::g_game->MyInterface()->GetHandRenderCollidePos()) < HelpSpritesTownDistance)
	{
		uint32_t sample = GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_INJURED_PEOPLE].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_INJURED_PEOPLE);
	}
}

void GGuidance::HelpSpritesLowOnPeople(Town& town)
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_LOW_ON_PEOPLE) && town.GetPopulation() != 0 &&
	    town.Pos.GetDistance(GGame::g_game->MyInterface()->GetHandRenderCollidePos()) < HelpSpritesTownDistance)
	{
		uint32_t sample = GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_LOW_ON_PEOPLE].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_LOW_ON_PEOPLE);
	}
}

void GGuidance::HelpSpritesVillagerUnhappy(Town& town, float strength)
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_VILLAGERS_UNHAPPY) && town.GetPopulation() != 0 &&
	    town.GetStoragePit() != NULL && town.GetStoragePit()->IsFunctional() &&
	    town.Pos.GetDistance(GGame::g_game->MyInterface()->GetHandRenderCollidePos()) < HelpSpritesTownDistance)
	{
		uint32_t sample = GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_VILLAGERS_UNHAPPY].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_VILLAGERS_UNHAPPY);
	}
}

void GGuidance::HelpSpritesLosingBelief(Town& town)
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_LOSING_BELIEF) && town.GetPopulation() != 0)
	{
		uint32_t sample = GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_LOSING_BELIEF].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_LOSING_BELIEF);
	}
}

void GGuidance::HelpSpritesOtherVillages(Town& town)
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_OTHER_VILLAGES) && town.GetPopulation() != 0)
	{
		uint32_t sample = GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_OTHER_VILLAGES].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_OTHER_VILLAGES);
	}
}

void GGuidance::HelpSpritesCreatureFight(Creature& creature)
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_CREATURE_FIGHT))
	{
		uint32_t sample = GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_CREATURE_FIGHT].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_CREATURE_FIGHT);
	}
}

void GGuidance::HelpSpritesGeneralBad(MapCoords& coords)
{
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_GENERAL_BAD) && IsPointOnScreen(&point))
	{
		uint32_t sample = GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_GENERAL_BAD].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_GENERAL_BAD);
	}
}

void GGuidance::HelpSpritesGeneralGood(MapCoords& coords)
{
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_GENERAL_GOOD) && IsPointOnScreen(&point))
	{
		uint32_t sample = GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_GENERAL_GOOD].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_GENERAL_GOOD);
	}
}

void GGuidance::HelpSpritesKillingPeople(Villager& villager)
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_KILLING_PEOPLE) && IsObjectOnScreen(villager.Game3dObject))
	{
		uint32_t sample = GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_KILLING_PEOPLE].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_KILLING_PEOPLE);
	}
}

void GGuidance::HelpSpritesAlignmentProcess(float change)
{
	AlignmentChange = AlignmentChangeDecay * AlignmentChange + change;
	GPlayer* player = InterfaceStatus->GetPlayer();
	if (fabs(AlignmentChange) > AlignmentChangeScale * player->info->MaxAlignmentChangePerGameTurn)
	{
		player = InterfaceStatus->GetPlayer();
		float    alignment = player->GetAlignmentValue();
		float    threshold;
		bool32_t same;
		if (alignment * AlignmentChange > 0.0f)
		{
			threshold = SameAlignmentThreshold;
			same = true;
		}
		else
		{
			threshold = OppositeAlignmentThreshold;
			same = false;
		}
		if (player != NULL && fabs(alignment) > threshold)
		{
			bool32_t good = alignment > 0.0f;
			if (same)
			{
				if (good)
				{
					HelpSpritesVeryEvil();
				}
				else
				{
					HelpSpritesVeryGood();
				}
			}
			else
			{
				HelpSpritesOppositeAlignment(good);
			}
		}
	}
}

void GGuidance::HelpSpritesOppositeAlignment(bool32_t good)
{
	GUIDANCE_SFX_TYPE type =
		good ? GUIDANCE_SFX_TYPE_HELP_SPRITES_GOOD_BEING_EVIL : GUIDANCE_SFX_TYPE_HELP_SPRITES_EVIL_BEING_GOOD;
	if (HelpSpritesPlayNow(type))
	{
		uint32_t sample = GHelpSpritesGuidance::GetInfo()[good ? HELP_SPRITES_GUIDANCE_GOOD_BEING_EVIL
		                                                       : HELP_SPRITES_GUIDANCE_EVIL_BEING_GOOD]
		                      .GetRandomSample();
		HelpSpiritSay(sample, type);
	}
}

void GGuidance::HelpSpritesWorshippersDying()
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_WORSHIPPERS_DYING))
	{
		uint32_t sample = GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_WORSHIPPERS_DYING].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_WORSHIPPERS_DYING);
	}
}

void GGuidance::HelpSpritesVeryGood()
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_VERY_GOOD))
	{
		uint32_t sample = GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_VERY_GOOD].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_VERY_GOOD);
	}
}

void GGuidance::HelpSpritesVeryEvil()
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_VERY_EVIL))
	{
		uint32_t sample = GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_VERY_EVIL].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_VERY_EVIL);
	}
}

void GGuidance::HelpSpritesDestroyBuilding(Abode& abode)
{
	if (HelpSpritesPlayNow(GUIDANCE_SFX_TYPE_HELP_SPRITES_DESTROY_BUILDING) && IsObjectOnScreen(abode.Game3dObject))
	{
		uint32_t sample = GHelpSpritesGuidance::GetInfo()[HELP_SPRITES_GUIDANCE_DESTROY_BUILDING].GetRandomSample();
		HelpSpiritSay(sample, GUIDANCE_SFX_TYPE_HELP_SPRITES_DESTROY_BUILDING);
	}
}

void GGuidance::HelpSpritesSayOneOffGuidanceIfNecessary(ONE_OFF_GUIDANCE_TYPE type)
{
	if (!OneOffSaid[type] && GRand::LocalFloatRand(1.0f) <= OneOffs[type].Probability)
	{
		HelpSpiritSay(OneOffs[type].Text, GUIDANCE_SFX_TYPE_ONE_OFF);
		OneOffSaid[type] = true;
	}
}

void GGuidance::HelpSpritesCheckPlayerWatching(GPlayer* player)
{
	if (player != NULL && player != GGame::g_game->MyPlayer())
	{
		MapCoords& handPos = GGame::g_game->MyInterface()->GetHandRenderCollidePos();
		MapCoords  hand;
		hand.SetWholeX(handPos.WholeX());
		hand.SetWholeZ(handPos.WholeZ());
		hand.SetAltitude(handPos.Altitude());
		for (GInterfaceStatus* status = player->GetNextInterfaceStatus(NULL); status != NULL;
		     status = player->GetNextInterfaceStatus(status))
		{
			if (hand.GetDistance(status->GetHandMapCoords()) < PlayerWatchingDistance)
			{
				HelpSpritesSayOneOffGuidanceIfNecessary(ONE_OFF_GUIDANCE_TYPE_BEING_WATCHED);
			}
		}
	}
}

void GGuidance::HelpSpritesCheckMoonPhase()
{
	if (--MoonPhaseCountdown < 1 && GGameInfo::Info.IsVisualNight())
	{
		bool32_t changed;
		float    rotation = LH3DSky::CalcMoonRot(changed) - PI_F;
		if (GSpookyVoices::Voices.RightTime() && fabs(rotation) < GUIDANCE_FULL_MOON_ROTATION_TOLERANCE)
		{
			GInterfaceStatus* status = GGame::g_game->MyInterfaceStatus();
			status->guidance->HelpSpritesSayOneOffGuidanceIfNecessary(ONE_OFF_GUIDANCE_TYPE_FULL_MOON);
			MoonPhaseCountdown = GUIDANCE_MOON_PHASE_REPEAT_TIME;
			return;
		}
		MoonPhaseCountdown = (int)(POWER(rotation, 3) * GUIDANCE_MOON_PHASE_COUNTDOWN_SCALE);
	}
}

void GGuidance::HelpSpiritSay(unsigned long text, GUIDANCE_SFX_TYPE sfx)
{
	if (sfx == GUIDANCE_SFX_TYPE_HELP_SPRITES_NO_TEXT)
	{
		GGame::g_game->help_system->RunMessage(text, text, "MultiHelpJustTalkWithNoText");
	}
	else
	{
		GGame::g_game->help_system->RunMessage(text, text, "MultiHelpJustTalkWithText");
	}
	GGame::g_game->help_system->TriggerCategory(HELP_SET_CATEGORY_8);
	if (sfx < GUIDANCE_SFX_TYPE_LAST)
	{
		LastPlayed[sfx] = GGame::g_game->data.GetGameTurn();
	}
	LastPlayed[GUIDANCE_SFX_TYPE_HELP_SPRITES] = GGame::g_game->data.GetGameTurn();
}

uint32_t GHelpSpritesGuidance::GetRandomSample() const
{
	return Samples[GRand::LocalRand(GetNumSamples())];
}

uint32_t GHelpSpritesGuidance::GetRandomSampleBasedOnValue(float value) const
{
	if (value < 0.0f)
	{
		value = 0.0f;
	}
	else if (value > 1.0f)
	{
		value = 1.0f;
	}
	return Samples[GRand::LocalRand((long)(GetNumSamples() * value))];
}

uint32_t GHelpSpritesGuidance::GetNumSamples() const
{
	uint32_t i;
	for (i = 0; i < HELP_SPRITES_GUIDANCE_MAX_SAMPLES; i++)
	{
		if (Samples[i] == 0)
		{
			return i;
		}
	}
	return i - 1;
}
