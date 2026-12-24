#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "ColourConstants.h" /* For White */

#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h> /* For LH_SAMPLE_PLAY_TYPE_ONCE */

#include "Creature.h"
#include "Creature3D.h"
#include "CreatureActionInfo.h"
#include "CreatureAgenda.h"
#include "CreatureInfo.h"
#include "CreatureMental.h"
#include "CreatureMentalLearnAction.h"
#include "CreaturePhysical.h"
#include "Landscape.h"
#include "MagicEffectInfo.h"
#include "MagicInfo.h"
#include "ParticleContainer.h"
#include "Player.h"
#include "PSysHandFX.h"
#include "PSysProcessInfo.h"
#include "SoundTag.h"
#include "Spell.h"
#include "Town.h"
#include "Utils.h"

#include <windows.h> /* For max */

// BW1W120 00cadafc BW1M119 null
static int Unused = 0;

const float SpellCostToFightStaminaScale = 10000.0f;
const float CreatureSpellDefaultRadius = 10.0f;
const float CreatureSpellHeightScale = 10.0f;
const float CreatureSpellObjectRadiusScale = 1.1f;
const float MagicBeamMinScale = 0.4f;
const float MagicBeamMaxScale = 1.0f;

static inline float GetNumTimesMagicActionSeen(const CreatureLearning& learning, MAGIC_TYPE type)
{
	float timesSeen = learning.NumTimesMagicActionSeen[type];
	return timesSeen;
}

static inline float GetCastRadius(Object* object)
{
	float     castRadius = object->Get2DRadius() * CreatureSpellObjectRadiusScale;
	Creature* creature = object->CastCreature();
	if (creature != NULL)
	{
		castRadius = creature->GetCreature3D()->GetStandingHeight() * CreatureSpellObjectRadiusScale;
	}
	return castRadius;
}

bool32_t Creature::CastSpellOnObject(MAGIC_TYPE type, Object* object, float radius, bool32_t free_cast)
{
	MapCoords target;
	DestroySpell();
	LHPoint creaturePoint;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, creaturePoint);
#ifdef VERSION_BW1WCI
	float knowledge = min(1.0f, GetNumTimesMagicActionSeen(mind->learning, type) /
	                                max(1.0f, NumTimesMagicActionMustBeSeenBeforeItIsLearnt(type) - 1.0f));
	if (knowledge < CREATURE_MAGIC_ACTION_LEARNT_KNOWLEDGE)
	{
		mind->agenda.ForcedActionFunction = &Creature::MessUpCastSpellOnObject;
		mind->agenda.ForcedActionBelief = mind->AddBeliefAboutObject(this, object);
		mind->agenda.ForcedActionArgument = type;
		SendCandidateHelpScript(CREATURE_HELP_TYPE_ACTION_MESSED_UP, 1, NULL, NULL, 0);
		mind->learning.NumTimesMagicActionSeen[type]++;
		return false;
	}
#endif
	if (IsFighting())
	{
		float cost = GMagicEffectInfo::GetInfo()[type].CostToCreate / SpellCostToFightStaminaScale;
		CLAMP(cost, 0.0f, 1.0f);
		if (GetCreature3D()->FightStamina < cost)
		{
			return false;
		}
		GetCreature3D()->FightStamina -= cost;
		CLAMP(GetCreature3D()->FightStamina, 0.0f, 1.0f);
	}
#ifndef VERSION_BW1WCI
	float knowledge = min(1.0f, GetNumTimesMagicActionSeen(mind->learning, type) /
	                                max(1.0f, NumTimesMagicActionMustBeSeenBeforeItIsLearnt(type) - 1.0f));
	if (knowledge < CREATURE_MAGIC_ACTION_LEARNT_KNOWLEDGE)
	{
		mind->agenda.ForcedActionFunction = &Creature::MessUpCastSpellOnObject;
		mind->agenda.ForcedActionBelief = mind->AddBeliefAboutObject(this, object);
		mind->agenda.ForcedActionArgument = type;
		SendCandidateHelpScript(CREATURE_HELP_TYPE_ACTION_MESSED_UP, 1, NULL, NULL, 0);
		mind->learning.NumTimesMagicActionSeen[type]++;
		return false;
	}
#endif
	LHPoint centre;
	float   sphereRadius;
	object->GetBoundingSphere(centre, sphereRadius);
	centre += CalculateErrorDisplacement(Pos, object->Pos);
	GLandscape::ConvertLandscapePointToMapCoord(centre, target);
	GUtils::Get3DAngleFromXZ(Pos, target);
	GMagicInfo* magicInfo = GMagicInfo::GetInfo()[type];
	float       castRadius = GetCastRadius(object);
	if (magicInfo->SpellSeedType == SPELL_SEED_TYPE_FIRE)
	{
		castRadius = GetHeight() / CreatureSpellHeightScale;
		castRadius = min(1.0f, castRadius);
	}
	float         duration = magicInfo->GetTimerWhenCreatureCasting();
	float         life = magicInfo->GetMagicEffectInfo()->Life;
	SpellCastData data;
	data.Radius = castRadius;
	data.Life = life;
	data.Duration = duration;
	data.Target = SPELL_CAST_NO_TARGET;
#ifdef VERSION_BW1WCI
	data.CreatesReaction = true;
#endif
	if (HasEnoughEnergyToCastSpell(type) && magicInfo->CanCast(object, this))
	{
		PSysProcessInfo info;
		UpdateSpellInfo(NULL, &info);
		InitialUpdateSpellInfo(object, object->Pos, type, &info);
		magicInfo->Cast(object, this, &data, &ActiveSpell, info);
		DoPostSpellCastThings(ActiveSpell, free_cast);
		return true;
	}
	mind->desires.UnsuppressDesire(CREATURE_DESIRE_HUNGER);
	mind->desires.MakeDesireFullyDominant(CREATURE_DESIRE_HUNGER, GetInfo());
	return false;
}

bool32_t Creature::CastSpellAtPos(MAGIC_TYPE type, const MapCoords& coords, float radius, bool32_t free_cast)
{
	MapCoords target;
	LHPoint   creaturePoint;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, creaturePoint);
	LHPoint targetPoint;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, targetPoint);
	GLandscape::ConvertLandscapePointToMapCoord(targetPoint, target);
	float knowledge = min(1.0f, GetNumTimesMagicActionSeen(mind->learning, type) /
	                                max(1.0f, NumTimesMagicActionMustBeSeenBeforeItIsLearnt(type) - 1.0f));
	if (knowledge < CREATURE_MAGIC_ACTION_LEARNT_KNOWLEDGE)
	{
		mind->agenda.ForcedActionFunction = &Creature::MessUpCastSpellAtPoint;
		mind->agenda.ForcedActionPos = targetPoint;
		mind->agenda.ForcedActionArgument = type;
		SendCandidateHelpScript(CREATURE_HELP_TYPE_ACTION_MESSED_UP, 1, NULL, NULL, 0);
		mind->learning.NumTimesMagicActionSeen[type]++;
		return false;
	}
	DestroySpell();
	GUtils::Get3DAngleFromXZ(Pos, target);
	float       castRadius = CreatureSpellDefaultRadius;
	GMagicInfo* magicInfo = GMagicInfo::GetInfo()[type];
	if (magicInfo->SpellSeedType == SPELL_SEED_TYPE_FIRE)
	{
		castRadius = GetHeight() / CreatureSpellHeightScale;
		castRadius = min(1.0f, castRadius);
	}
	float         duration = magicInfo->GetTimerWhenCreatureCasting();
	float         life = magicInfo->GetMagicEffectInfo()->Life;
	SpellCastData data;
	data.Radius = castRadius;
	data.Life = life;
	data.Duration = duration;
	data.Target = SPELL_CAST_NO_TARGET;
#ifdef VERSION_BW1WCI
	data.CreatesReaction = true;
#endif
	if (HasEnoughEnergyToCastSpell(type) && magicInfo->CanCast(coords, this))
	{
		PSysProcessInfo info;
		UpdateSpellInfo(NULL, &info);
		InitialUpdateSpellInfo(NULL, coords, type, &info);
		magicInfo->Cast(coords, this, &data, &ActiveSpell, info);
		DoPostSpellCastThings(ActiveSpell, free_cast);
		return true;
	}
	mind->desires.UnsuppressDesire(CREATURE_DESIRE_HUNGER);
	mind->desires.MakeDesireFullyDominant(CREATURE_DESIRE_HUNGER, GetInfo());
	return false;
}

void Creature::DoPostSpellCastThings(Spell* spell, bool32_t free_cast)
{
	if (!free_cast && ActiveSpell != NULL)
	{
		MaintainSpell(spell, GMagicEffectInfo::GetInfo()[spell->magic_type].CostToCreate);
	}
}

void Creature::DestroySpell()
{
	if (ActiveSpell != NULL)
	{
		if (ActiveSpell->TimeRemaining < 0.0f)
		{
			ActiveSpell->CloseDown();
		}
		ActiveSpell = NULL;
	}
	if (LeftHandMagicBeam != NULL)
	{
		LeftHandMagicBeam->CloseDown();
	}
	if (RightHandMagicBeam != NULL)
	{
		RightHandMagicBeam->CloseDown();
	}
	if (SpotVisual != NULL)
	{
		SpotVisual->ToBeDeleted(false);
		SpotVisual = NULL;
	}
}

float Creature::ConvertSpellChantsToEnergyDiff(float chants)
{
	const CreatureInfo* creatureInfo = GetInfo();
	CreaturePhysical*   creaturePhysical = physical;
	float               strength = creaturePhysical->strength;
	return chants / ((creaturePhysical->GetUserSize() * creatureInfo->SpellChantSizeScale + strength + 1.0f) *
	                 creatureInfo->SpellChantsPerEnergy);
}

float Creature::GetMaxSpellChantsAvailable()
{
	const CreatureInfo* creatureInfo = GetInfo();
	CreaturePhysical*   creaturePhysical = physical;
	float               strength = creaturePhysical->strength;
	float               energy = creaturePhysical->Energy;
	return (creaturePhysical->GetUserSize() + strength + 1.0f) * (energy - creatureInfo->MinSpellCastingEnergy) *
	       creatureInfo->SpellChantsPerEnergy;
}

bool32_t Creature::HasEnoughEnergyToCastSpell(MAGIC_TYPE magic_type)
{
	float energyDiff = ConvertSpellChantsToEnergyDiff(GMagicEffectInfo::Infos[magic_type].CostToCreate);
	GetCreature3D();
	float exhaustion = physical->Exhaustion;
	return exhaustion < CREATURE_MAX_SPELL_EXHAUSTION - energyDiff;
}

float Creature::MaintainSpell(Spell* spell, float amount)
{
	if (amount <= 0.0f)
	{
		return amount;
	}
	float available = GetMaxSpellChantsAvailable();
	if (available <= 0.0f)
	{
		return 0.0f;
	}
	if (available > amount)
	{
		float diff = ConvertSpellChantsToEnergyDiff(amount);
		CLAMP(diff, 0.0f, CREATURE_MAX_SPELL_ENERGY_DIFF);
		physical->AddEnergy(
			-diff * CreatureMagicActionKnownAboutEntry::MagicActionKnownAboutInfo[spell->magic_type].EnergyCostScale);
		physical->Exhaustion = physical->GetExhaustion() + diff;
		return amount;
	}
	else
	{
		float diff = ConvertSpellChantsToEnergyDiff(available);
		CLAMP(diff, 0.0f, CREATURE_MAX_SPELL_ENERGY_DIFF);
		physical->AddEnergy(
			-diff * CreatureMagicActionKnownAboutEntry::MagicActionKnownAboutInfo[spell->magic_type].EnergyCostScale);
		physical->Exhaustion = physical->GetExhaustion() + diff;
		return available;
	}
}

void Creature::InitialUpdateSpellInfo(GameThingWithPos* target, const MapCoords& pos, MAGIC_TYPE type,
                                      PSysProcessInfo* info)
{
	GMagicInfo* magicInfo = GMagicInfo::GetInfo()[type];
	GLandscape::ConvertMapCoordToLandscapePoint(pos, info->InterfacePosition);
	if (magicInfo->IsCreatureCastsFromAbove())
	{
		info->GesturePosition = info->InterfacePosition;
		float height = CREATURE_CAST_FROM_ABOVE_MIN_HEIGHT;
		if (target != NULL)
		{
			height = max(height, target->GetHeight() * CREATURE_CAST_FROM_ABOVE_TARGET_HEIGHT_SCALE);
		}
		info->GesturePosition.y += height;
		if (LeftHandMagicBeam != NULL)
		{
			LeftHandMagicBeam->CloseDown();
		}
		if (RightHandMagicBeam != NULL)
		{
			RightHandMagicBeam->CloseDown();
		}
		LH3DCreature* creature3D = GetCreature3D();
		LHPoint       rightHandPos = *creature3D->GetBonePos(creature3D->GetRightHand());
		LHPoint       leftHandPos = *creature3D->GetBonePos(creature3D->GetLeftHand());
		float         beamScale = MagicBeamMinScale + (MagicBeamMaxScale - MagicBeamMinScale) * GetScale() *
		                                                  CREATURE_MAGIC_BEAM_CREATURE_SCALE_FACTOR;
		LeftHandMagicBeam =
			GParticleContainer::CreateSpotVisual(MapCoords(leftHandPos), SPOT_VISUAL_MAGIC_BEAM, beamScale, this);
		if (LeftHandMagicBeam != NULL)
		{
			LeftHandMagicBeam->AddTarget(info->GesturePosition);
		}
		RightHandMagicBeam =
			GParticleContainer::CreateSpotVisual(MapCoords(rightHandPos), SPOT_VISUAL_MAGIC_BEAM, beamScale, this);
		if (RightHandMagicBeam != NULL)
		{
			RightHandMagicBeam->AddTarget(info->GesturePosition);
		}
	}
}

void Creature::UpdateSpellInfo(Spell* spell, PSysProcessInfo* info)
{
	GMagicInfo* magicInfo = spell != NULL ? spell->GetMagicInfo() : NULL;
	if (magicInfo == NULL || !magicInfo->IsCreatureCastsFromAbove())
	{
		LHPoint handPos;
		physical->Creature3d->FillAverageHandPos(handPos);
		info->GesturePosition = handPos;
	}
	info->CameraForwardUnitVector = info->InterfacePosition - info->GesturePosition;
	info->CameraForwardUnitVector.Normalize();
}

void Creature::ForceActionCastSpellOnObject(MAGIC_TYPE magic_type, Object* object)
{
	mind->agenda.ForcedActionFunction = &Creature::CopyPlayerSpell;
	mind->agenda.ForcedActionBelief = mind->AddBeliefAboutObject(this, object);
	mind->agenda.ForcedActionArgument = magic_type;
}

void Creature::CopyPlayerSpell(CreatureBelief* belief, long magic_type)
{
	CREATURE_ACTION  action = GetCreatureActionFromMagicType((MAGIC_TYPE)magic_type);
	CREATURE_DESIRES desire = CreatureActionInfo::GetInfo()[action].PlanIndex;
	CreatureBelief*  activityObject = AddBeliefAboutAssociatedObject(belief);
	if (activityObject == NULL)
	{
		activityObject = mind->GetBeliefAboutObject(this);
	}
	LH3DCreature* creature3D = GetCreature3D();
	creature3D->EndAnyAnimsRapidly();
	creature3D->StopMoving();
	FinishActionUnsuccessfully("Copying player spell", true, true);
	ForceActivityAndForceAction(desire, activityObject, action, belief, NULL, false, true);
}

SPELL_SEED_TYPE Creature::ChooseSpellSeedTypeToSteal(GameThingWithPos* object)
{
	Town* town = object->GetTown();
	if (town != NULL && GetPlayer() != NULL)
	{
		for (uint32_t type = 0; type < SPELL_SEED_TYPE_LAST; type++)
		{
			if (town->GetSpellIcon((SPELL_SEED_TYPE)type) != NULL)
			{
				bool32_t found = false;
				for (Town* myTown = GetPlayer()->towns.Get(); myTown != NULL; myTown = myTown->next)
				{
					if (myTown->GetSpellIcon((SPELL_SEED_TYPE)type) != NULL)
					{
						found = true;
					}
				}
				if (!found)
				{
					return (SPELL_SEED_TYPE)type;
				}
			}
		}
	}
	return SPELL_SEED_TYPE_NONE;
}

Town* Creature::FindTownBelongingToMeWhichNeedsSpell(SPELL_SEED_TYPE type)
{
	GPlayer* player = GetPlayer();
	if (player != NULL)
	{
		for (Town* town = player->towns.head; town != NULL; town = town->next)
		{
			if (town->GetSpellIcon(type) == NULL)
			{
				return town;
			}
		}
	}
	return NULL;
}

bool32_t Creature::CanBeSuckedIntoVortex(LandscapeVortex* vortex)
{
	return (CanGoThroughVortex && GetInterfaceStatusLeashOn() != NULL) ||
	       (Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT);
}

void Creature::SetCreedPower(HAND_GLOW_TYPE type, float scale, float power, float time)
{
	LH3DCreature* creature3D = GetCreature3D();
	if (creature3D != NULL)
	{
		if (creature3D->Glows == NULL)
		{
			creature3D->Glows = HandGlows::Create();
		}
		bool wasActive = creature3D->Glows->IsAnyActive();
		creature3D->Glows->SetScalePowerTime(type, scale, power, time);
		bool isActive = creature3D->Glows->IsAnyActive();
		if (wasActive != isActive)
		{
			if (isActive)
			{
				SoundTag::Create(this, LH_SAMPLE_G_CREED_01, true, LH_SAMPLE_PLAY_TYPE_ONCE, -1, false, true,
				                 AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
			}
			else
			{
				SoundTag::Remove(this, LH_SAMPLE_G_CREED_01, AUDIO_SFX_BANK_TYPE_IN_GAME);
			}
		}
	}
}

void Creature::GetCreedPower(HAND_GLOW_TYPE type, float* scale, float* power)
{
	LH3DCreature* creature3D = GetCreature3D();
	if (creature3D != NULL && creature3D->Glows != NULL)
	{
		creature3D->Glows->GetScalePower(type, scale, power);
	}
	else
	{
		*power = 0.0f;
		*scale = 0.0f;
	}
}

void Creature::GetPSysBeamTargetPos(LHPoint* pos)
{
	LH3DCreature* creature3D = GetCreature3D();
	if (creature3D != NULL)
	{
		*pos = LHPoint(creature3D->GetHeadPos());
	}
}

void Creature::ProcessSpells()
{
	LH3DCreature* creature3D = GetCreature3D();
	if (ActiveSpell != NULL && !ActiveSpell->IsAvailable())
	{
		ActiveSpell = NULL;
	}
	if (LeftHandMagicBeam != NULL)
	{
		if (!LeftHandMagicBeam->IsAvailable())
		{
			LeftHandMagicBeam = NULL;
		}
		else
		{
			LHPoint handPos = *creature3D->GetBonePos(creature3D->GetLeftHand());
			LeftHandMagicBeam->SetPos(MapCoords(handPos));
		}
	}
	if (RightHandMagicBeam != NULL)
	{
		if (!RightHandMagicBeam->IsAvailable())
		{
			RightHandMagicBeam = NULL;
		}
		else
		{
			LHPoint handPos = *creature3D->GetBonePos(creature3D->GetRightHand());
			RightHandMagicBeam->SetPos(MapCoords(handPos));
		}
	}
	if (SwapMindEffect != NULL && !SwapMindEffect->IsAvailable())
	{
		SwapMindEffect = NULL;
	}
}

#ifndef VERSION_BW1WCI
float Creature::NumTimesMagicActionMustBeSeenBeforeItIsLearnt(unsigned long magic_type)
{
	if (magic_type < MAGIC_TYPE_LAST)
	{
		return CreatureMagicActionKnownAboutEntry::MagicActionKnownAboutInfo[magic_type].NumTimesToSeeBeforeLearnt *
		       GetInfo()->TimesToSeeBeforeLearntScale;
	}
	return 0.0f;
}
#endif
