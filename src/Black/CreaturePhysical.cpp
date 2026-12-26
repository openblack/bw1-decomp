#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "CreaturePhysical.h"

#include "ColourConstants.h" /* For White */

#include <math.h>    /* For fabsf, sqrt, sin, cos */
#include <stdio.h>   /* For FILE, fopen, fprintf, fclose, sprintf */
#include <windows.h> /* For max, min */

#include <Lionhead/LH3DLib/development/LH3DComplexObject.h> /* For LH3DComplexObject */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>     /* For LH3DPrimitive */
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>       /* For LH3DSubMesh */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For NEW */

#include "Citadel.h"            /* For Citadel */
#include "CitadelHeart.h"       /* For CitadelHeart */
#include "Climate.h"            /* For GClimate::GetTemp */
#include "Creature.h"           /* For Creature */
#include "Creature3D.h"         /* For LH3DCreature */
#include "CreatureActionInfo.h" /* For CreatureActionInfo */
#include "CreatureFileName.h"   /* For CreatureFileName */
#include "CreatureInfo.h"       /* For CreatureInfo */
#include "CreatureMental.h"     /* For CreatureMental */
#include "GameInfo.h"           /* For GGameInfo */
#include "InterfaceStatus.h"    /* For GInterfaceStatus */
#include "Landscape.h"          /* For GLandscape */
#include "Player.h"             /* For GPlayer */
#include "Rand.h"               /* For GAME_FLOAT_RAND */
#include "Utils.h"              /* For GUtils */

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 2)
#endif

// BW1W120 008d14c4 BW1M119 0161c3cc
const float MinShrinkDistance = 14.0f;
// BW1W120 008d14c8 BW1M119 0161c3bc
const float MaxShrinkDistance = 16.0f;

#ifdef VERSION_BW1WCI
bool32_t CreaturePhysical::CreatingFemale = false;
#endif

// BW1W120 004ef940 BW1M119 null
void TestCreatureGrowth();

CreaturePhysical::CreaturePhysical(const MapCoords& coords, uint16_t angle, const CreatureInfo* info,
                                   Creature* creature)
	: creature(NULL), Creature3d(NULL)
{
	EnvMapped = false;

	LHPoint pos;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, pos);

	this->creature = creature;
	Creature3d = NEW(26) LH3DCreature(creature, pos, creature);

	char name[256];
	sprintf(name, "%s", Creature::FileName[info->CreatureType].BinaryName);
	Creature3d->LoadBinary(name, false);
	float lookTurnRate = info->LookTurnRate;
	Creature3d->BaseLookTurnRate = lookTurnRate;
	Creature3d->SetSize(info->StartSize);
	Size = info->StartSize;
	Creature3d->UpdateTime(GGameInfo::Info.MillisecondsPerGameTurn);
	Creature3d->PrepareForDrawing();
	Creature3d->MorphTexture();
	Creature3d->SetRequiredSpeed(info->WalkSpeed);

	NumGameTicksAlive = 0;
	Age = 0;
	strength = info->Strength + GAME_FLOAT_RAND(47, CREATURE_START_VARIATION) - CREATURE_START_VARIATION_OFFSET;
	Warmth = info->Warmth;
	Itchiness = 0.0f;
	Fatness = PreviousFatness =
		info->StartFatness + GAME_FLOAT_RAND(51, CREATURE_START_VARIATION) - CREATURE_START_VARIATION_OFFSET;
	Energy = info->StartEnergy;
	Angle = angle;
	ObjectCarried = NULL;
	Exhaustion = 0.0f;
	AmountOfPoo = 0.0f;
	IsAvoidingObject = false;
	TimeScale = 1.0f;
	KnackeredSpeedInMetres = info->KnackeredSpeed;
	DefaultSpeedInMetres = info->WalkSpeed;
	RunningSpeedInMetres = info->RunSpeed;
	Illness = 0.0f;
	Dehydration = 0.0f;
}

float CreaturePhysical::GetUserSize()
{
	return Creature3d->GetSize();
}

void CreaturePhysical::SetUserSize(float size)
{
	Creature3d->SetSize(size);
}

void CreaturePhysical::UpdateAttributesAsTimePasses(const CreatureInfo* info)
{
	if (NumGameTicksAlive % (info->SecondsPerAgeIncrease * GGameInfo::Info.NumGameTicksPerSecond()) == 0)
	{
		Age++;
	}

	if (ObjectCarried != NULL && ObjectCarried->IsAvailable() && Creature3d->IsMoving())
	{
		float carriedWeight = ObjectCarried->GetWeight();
		float weight = creature->GetWeight();
		float ratio = weight != 0.0f ? carriedWeight / weight : 0.0f;
		CLAMP(ratio, 0.0f, 1.0f);
		ModifyStrength(ratio * (CREATURE_CARRYING_STRENGTH_GAIN /
		                        (info->CarryingStrengthGainTime * CREATURE_GAME_TICKS_PER_MINUTE)));
	}

	if (!Creature3d->IsMoving() && creature->DevelopmentPhase >= DEVELOPMENT_PHASE_LEASH_PULL_AND_PICKUP)
	{
		float increase = CalculateHeightIncrease(info);
		ModifyHeight(increase);
	}

	strength *= info->StrengthDecay;
	CLAMP(strength, 0.0f, 1.0f);

	if (creature->DevelopmentPhase >= DEVELOPMENT_PHASE_LEARN_TO_TAKE_FROM_PLAYER_AND_EAT)
	{
		float size = creature->GetCreature3D()->Size1;
		CLAMP(size, 0.0f, CREATURE_ENERGY_LOSS_MAX_SIZE);
		float scale = size * 0.5f + 1.0f;
		CLAMP(scale, 1.0f, CREATURE_ENERGY_LOSS_MAX_SCALE);
#ifdef VERSION_BW1WCI
		if (creature->mind->agenda.CurrentPlan.creature_action != CREATURE_SLEEP &&
		    creature->mind->agenda.CurrentPlan.creature_action != CREATURE_REST_TO_GET_BETTER)
		{
			Energy -= info->EnergyLoss / scale;
		}
#else
		if (creature->mind->agenda.CurrentPlan.creature_action == CREATURE_SLEEP ||
		    creature->mind->agenda.CurrentPlan.creature_action == CREATURE_REST_TO_GET_BETTER)
		{
			scale += CREATURE_SLEEP_ENERGY_LOSS_DIVISOR;
		}
		Energy -= info->EnergyLoss / scale;
#endif
		CLAMP(Energy, 0.0f, 1.0f);
	}

	if (Energy < CREATURE_FAT_LOSS_ENERGY)
	{
		Fatness -= info->FatnessLoss;
		CLAMP(Fatness, 0.0f, 1.0f);
	}

	float exhaustion = info->ExhaustionIncrease;
	exhaustion *= max(CREATURE_YOUNG_EXHAUSTION_SCALE - Age * CREATURE_EXHAUSTION_SCALE_LOSS_PER_AGE, 1.0f);
	if (Creature3d->IsMoving())
	{
		Exhaustion += exhaustion;
		if (Energy < info->StarvingEnergy)
		{
			Exhaustion += exhaustion * CREATURE_STARVING_EXHAUSTION_SCALE;
		}
		CLAMP(Exhaustion, 0.0f, 1.0f);
	}

	if (creature->DevelopmentPhase >= DEVELOPMENT_PHASE_LEASH_PULL_AND_PICKUP)
	{
		Dehydration += 1.0f / GGameInfo::Info.ConvertRealWorldSecondsToGameTicks(info->DehydrationTime);
		CLAMP(Dehydration, 0.0f, 1.0f);
	}

	float temperatureDifference = GClimate::GetTemp(&creature->Pos.GetLHPoint()) - info->PreferredTemperature;
	float warmthChange = GUtils::SigmoidThreshold(CREATURE_WARMTH_SIGMOID_THRESHOLD,
	                                              fabsf(temperatureDifference) / CREATURE_WARMTH_TEMPERATURE_RANGE);
	if (temperatureDifference > 0.0f)
	{
		Warmth += warmthChange;
		CLAMP(Warmth, -1.0f, 1.0f);
	}
	else
	{
		Warmth -= warmthChange;
		CLAMP(Warmth, -1.0f, 1.0f);
	}
}

void TestCreatureGrowth()
{
	FILE*    file = fopen("growth.txt", "w");
	uint32_t tick = 0;
	float    height = TEST_GROWTH_START_HEIGHT;
	float    age = 0.0f;
	for (; height < TEST_GROWTH_END_HEIGHT && tick < TEST_GROWTH_MAX_HOURS * CREATURE_GAME_TICKS_PER_HOUR; tick++)
	{
		if (tick % CREATURE_GAME_TICKS_PER_HOUR == 0)
		{
			fprintf(file, "At age %.0f, height is %.2f\n", age, height);
			age += 1.0f;
		}
		float growth = (1.0f - min(age, (TEST_GROWTH_TIME / CREATURE_MINUTES_PER_HOUR)) /
		                           (TEST_GROWTH_TIME / CREATURE_MINUTES_PER_HOUR)) *
		               CREATURE_GROWTH_SCALE;
		CLAMP(growth, 0.0f, CREATURE_MAX_GROWTH_RATE);
		float increase = growth * (1.0f / (TEST_GROWTH_TIME * CREATURE_GAME_TICKS_PER_MINUTE));
		height += max(increase, CREATURE_MIN_HEIGHT_INCREASE);
	}
	fclose(file);
}

float CreaturePhysical::CalculateHeightIncrease(const CreatureInfo* info)
{
	float rate = 1.0f / (info->GrowthTime * CREATURE_GAME_TICKS_PER_MINUTE);
	float maxAge = info->GrowthTime / CREATURE_MINUTES_PER_HOUR;
	float growth = (1.0f - min((float)Age, maxAge) / maxAge) * CREATURE_GROWTH_SCALE;
	CLAMP(growth, 0.0f, CREATURE_MAX_GROWTH_RATE);
	float energy = Energy - Exhaustion;
	CLAMP(energy, 0.0f, 1.0f);
	float increase = max(rate * energy * growth, CREATURE_MIN_HEIGHT_INCREASE);
	if (creature->mind->agenda.CurrentPlan.creature_action == CREATURE_SLEEP ||
	    creature->mind->agenda.CurrentPlan.creature_action == CREATURE_SLEEP_BY_OBJECT)
	{
		increase *= CREATURE_SLEEP_GROWTH_SCALE;
	}
	return increase;
}

void CreaturePhysical::UpdateAttributesAfterPerformingAction(unsigned long action)
{
	ModifyStrength(CreatureActionInfo::GetInfo()[action].StrengthGain);
	if (creature->DevelopmentPhase >= DEVELOPMENT_PHASE_LEARN_TO_TAKE_FROM_PLAYER_AND_EAT)
	{
		float scale = Size + 1.0f;
		CLAMP(scale, 1.0f, CREATURE_ACTION_COST_MAX_SCALE);
		Energy -= CreatureActionInfo::GetInfo()[action].EnergyCost / scale;
		CLAMP(Energy, 0.0f, 1.0f);
		Exhaustion += CreatureActionInfo::GetInfo()[action].ExhaustionCost / scale;
		if (Exhaustion > 1.0f)
		{
			Exhaustion = 1.0f;
		}
	}
}

bool32_t CreaturePhysical::IsKnackered(const CreatureInfo* info)
{
	return Exhaustion >= CREATURE_KNACKERED_EXHAUSTION;
}

void CreaturePhysical::UpdateAttributesBeforeProcessingCreature3D(const CreatureInfo* info)
{
	if (IsKnackered(info))
	{
		Creature3d->SetRequiredSpeed(info->KnackeredSpeed);
	}
}

uint32_t CreaturePhysical::GetVisionRange()
{
	uint32_t range = (uint32_t)sqrt(GetUserSize() * CREATURE_VISION_SIZE_SCALE + CREATURE_VISION_BASE);
	range = (range / 2) * 2 + 1;
	return range * range;
}

void CreaturePhysical::ModifyHeight(float amount)
{
#ifdef VERSION_BW1WCI
	if (creature != NULL && creature->ScriptScale > 0.0f)
	{
		return;
	}
#endif
	Size += amount;
	CLAMP(Size, 0.0f, CREATURE_MAX_HEIGHT);
}

void Creature::ShrinkDownIfNearCitadel()
{
#ifdef VERSION_BW1WCI
	if (ScriptScale > 0.0f)
	{
		return;
	}
#endif
	float size = physical->Size;
	if (GetPlayer() != NULL && GetPlayer()->GetCitadel() != NULL)
	{
		Citadel* citadel = GetPlayer()->GetCitadel();
		if (citadel->GetCitadelHeart() != NULL && citadel->GetCitadelHeart()->IsBuilt())
		{
			float distance = GUtils::GetDistanceInMetres(Pos, HomePos);
			if (distance <= MaxShrinkDistance)
			{
				bool    inFront = true;
				float   angle = citadel->GetCitadelHeart()->GetYAngle() + CITADEL_SECTOR_ANGLE_OFFSET;
				LHPoint heartPos = citadel->GetCitadelHeart()->Pos.GetLHPoint();
				LHPoint offset = GetCreature3D()->position - heartPos;
				offset.y = 0.0f;
				for (int i = 0; i < 2; i++)
				{
					float   s = sin(angle);
					float   c = cos(angle);
					LHPoint normal;
					if (i == 0)
					{
						normal.Set(-s, 0.0f, c);
					}
					else
					{
						normal.Set(s, 0.0f, -c);
					}
					if (normal * offset < 0.0f)
					{
						inFront = false;
					}
					angle += TWO_PI / CITADEL_COLLIDE_SECTORS;
				}
				if (inFront)
				{
					distance = min(distance, MaxShrinkDistance);
					distance = max(distance, MinShrinkDistance);
					size = physical->Size - CREATURE_CITADEL_SHRUNK_SIZE;
					size *= distance - MinShrinkDistance;
					size /= MaxShrinkDistance - MinShrinkDistance;
					size += CREATURE_CITADEL_SHRUNK_SIZE;
				}
			}
		}
	}
	GetCreature3D()->SetSize(size);
}

bool32_t CreaturePhysical::IsEnergyBelow(float value)
{
	return Energy < value;
}

bool32_t CreaturePhysical::IsAmountOfPooAbove(float value)
{
	return AmountOfPoo > value;
}

bool32_t CreaturePhysical::IsExhaustionAbove(float value)
{
	return Exhaustion > value;
}

bool32_t CreaturePhysical::IsFurtherFromExplorationPosThan(float distance)
{
	return GUtils::ConvertWholeDistanceToMeters(
			   GUtils::GetDistance(creature->Pos, creature->mind->ExplorationMap.Pos)) > distance;
}

bool32_t CreaturePhysical::IsNearerToHandThan(float distance)
{
	if (creature->GetPlayer() != NULL)
	{
		LHPoint pos;
		GLandscape::ConvertMapCoordToLandscapePoint(creature->Pos, pos);
		if (GUtils::GetDistance(pos, creature->GetNearestHandInterfaceStatus()->ReportedHandPos) < distance)
		{
			return true;
		}
	}
	return false;
}

bool32_t CreaturePhysical::IsDehydrationAbove(float value)
{
	return Dehydration > value;
}

bool32_t CreaturePhysical::IsLifeBelow(float value)
{
	return creature->GetLife() < value;
}

bool32_t CreaturePhysical::IsTotalDesireLevelAbove(float value)
{
	return creature->mind->desires.TotalLevel > value;
}

bool32_t CreaturePhysical::IsIgnoredByPlayerForLongerThan(float seconds)
{
	return creature->mind->AttitudeToPlayer.TicksSinceAttention > seconds * GGameInfo::Info.NumGameTicksPerSecond();
}

bool32_t CreaturePhysical::AlwaysFalse(float value)
{
	return false;
}

bool32_t CreaturePhysical::IsWarmthAbove(float value)
{
	return Warmth > value;
}

bool32_t CreaturePhysical::IsWarmthBelow(float value)
{
	return Warmth < value;
}

bool32_t CreaturePhysical::StartTurning(float heading)
{
	Creature3d->StopMoving();
	return Creature3d->StartTurningAction(heading);
}

void CreaturePhysical::SetStrength(float strength)
{
	this->strength = strength;
	unsigned long creatureType = creature->GetInfo()->CreatureType;
	LH3DCreature* creature3d = Creature3d;
	creature3d->SetWeakStrong(ConvertStrengthTo3D(this->strength, creatureType));
}

void CreaturePhysical::ModifyStrength(float amount)
{
	strength += amount;
	CLAMP(strength, 0.0f, 1.0f);
	LH3DCreature* creature3d = Creature3d;
	creature3d->SetWeakStrong(ConvertStrengthTo3D(strength, creature->GetInfo()->CreatureType));
}

void CreaturePhysical::SetEnvMapped(int env_mapped)
{
	EnvMapped = env_mapped;
	LH3DComplexObject* object = Creature3d->Get3DObject();
	LH3DMesh*          mesh = object->GetMesh();
	for (int i = 0; i < mesh->SubmeshCount; i++)
	{
		LH3DSubMesh* subMesh = mesh->submeshes[i];
		for (int j = 0; j < subMesh->NumPrimitives; j++)
		{
			// BW1W120 00be01d0 BW1M119 016d4804
			static int    envMap = LH3D_MATERIAL_ENV_MAP_ADDITIVE;
			LH3DMaterial* material = subMesh->primitives_[j]->GetMaterial();
			material->SetEnvMap(env_mapped ? envMap : LH3D_MATERIAL_ENV_MAP_NONE);
		}
	}
	object->SetEnvMap(env_mapped ? LH3DObject::ENV_MAP_TYPE_DEFAULT : LH3DObject::ENV_MAP_TYPE_NONE);
}

float CreaturePhysical::ConvertStrengthTo3D(float strength, unsigned long creature_type)
{
	return (strength * CREATURE_STRENGTH_3D_OWN_WEIGHT +
	        CreatureInfo::GetInfo()[creature_type].Strength * CREATURE_STRENGTH_3D_TYPE_WEIGHT) *
	           2.0f -
	       1.0f;
}
