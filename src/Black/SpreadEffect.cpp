#include "GameTimeConstants.h"
#include "FireEffect.h"

#include <chlasm/LHSample.h>                       /* For LH_SAMPLE_G_FIRE_01 */
#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech::GetGameTimeInc */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */

#include "Audio.h"
#include "Camera.h"               /* For class GCamera */
#include "Climate.h"              /* For GClimate::GetMaxRainingOrSnowing */
#include "ColourConstants.h"      /* For White */
#include "Creature.h"             /* For CREATURE_CUT_AREA_SCALE */
#include "Creature3D.h"           /* For class LH3DCreature */
#include "EffectValues.h"         /* For class EffectValues */
#include "FireGraphic.h"          /* For class FireGraphic */
#include "GJBaseUtils.h"          /* For class GJArray */
#include "GJUtils.h"              /* For boundf */
#include "Game.h"                 /* For GGame */
#include "Game3DObject.h"         /* For class Game3DObject */
#include "Global.h"               /* For GGlobal */
#include "HalfLifeConstants.h"    /* For OneOverLogHalf */
#include "Influence.h"            /* For Influence::CalculatePlayerInfluence */
#include "MapCoords.h"            /* For MapCoords::GetLHPoint */
#include "Object.h"               /* For class Object */
#include "Rand.h"                 /* For GAME_RAND */
#include "Reaction.h"             /* For Reaction::RemoveAllReactionsOfTypeInitiatedByObject */
#include "SpellStormAndTornado.h" /* For SpellStormAndTornado::CreatePuttingOutFireReactionAtPosIfNecessary */
#include "Utils.h"                /* For GUtils::GetDistanceInMetres */

#define BURN_SOUND_COUNT         2
#define FIRE_SPREAD_SPIRAL_STEPS 99999
#define SECONDS_PER_MILLISECOND  0.001f

const float HeatValueScale = 100.0f;
const float TemperatureScale = 1.0f;
const float TemperatureChangeRate = 0.1f;
const float FireSizeScale = 1.25f;
const float FireDamageScale = 0.1f;
const float MinCombustionTemperature = 40.0f;
const float MaxReactionTemperature = 100.0f;
const float CharingDecrease = 0.02f;
const float CharingIncrease = 0.04f;
const float CharingLifeThreshold = 0.6f;

class BurnSFX
{
public:
	FireEffect* Owner;
	float       MaxDist;

	BurnSFX() : Owner(NULL), MaxDist(0.0f) {}
};

class TBurnSounds
{
public:
	float            MaxDist;
	GJArray<BurnSFX> Sounds;

	TBurnSounds()
	{
		Sounds.SetSize(BURN_SOUND_COUNT);
		FindMaxDist();
	}

	void FindMaxDist()
	{
		MaxDist = 0.0f;
		for (int i = 0; i < Sounds.GetSize(); i++)
		{
			MaxDist = max(MaxDist, Sounds.Entry(i).MaxDist);
		}
	}
};

static TBurnSounds BurnSounds;

static float OneOverCharingLifeThreshold = 1.0f / CharingLifeThreshold;

static EffectValues BurnValues(EFFECT_TYPE_BURN, 100.0f, NULL, 1.0f, NULL);

static uint8_t CurrentProcessSlot;
static uint8_t NextProcessSlot;

FireEffect::FireEffect()
{
	Init();
}

GPlayer* FireEffect::GetPlayer()
{
	return Player;
}

uint32_t FireEffect::GetSaveType()
{
	return GAME_THING_TYPE_FIRE_EFFECT;
}

char* FireEffect::GetDebugText()
{
	return "SpreadEffect:";
}

FireEffect::FireEffect(Object* object, GPlayer* player, GameThing* source)
{
	Init();
	ProcessSlot = NextProcessSlot;
	NextProcessSlot = 0;
	BurningObject = object;
	Source = source;
	Player = player;
	PreviousTemperature = Temperature = BurningObject->GetTemperature();
	BurningObject->fire_effect = this;
	GGame::g_game->GameLists.FireEffects.AddToFirst(this);
	CreateSprites();
	SetFirstCaused(this);
	SetNextCaused(NULL);
}

void FireEffect::Init()
{
	BurnSoundPlaying = false;
	Charing = 0.0f;
	FireReaction = NULL;
	BurningObject = NULL;
	Source = NULL;
	Player = NULL;
	Graphic = NULL;
	Ignited = false;
	Exploding = false;
	Steaming = false;
	Smoking = false;
	ProcessSlot = 0;
}

FireEffect::~FireEffect() {}

void FireEffect::ToBeDeleted(bool32_t delete_now)
{
	GameThing::ToBeDeleted(false);
	GGame::g_game->GameLists.FireEffects.Remove(this);
	RemoveFromFireGroup();
	Deleted = true;
	if (BurningObject != NULL)
	{
		BurningObject->EndOnFire();
		if (FireReaction != NULL)
		{
			FireReaction = NULL;
			Reaction::RemoveAllReactionsOfTypeInitiatedByObject(BurningObject, REACTION_REACT_TO_FIRE);
			Reaction::RemoveAllReactionsOfTypeInitiatedByObject(BurningObject,
			                                                    REACTION_REACT_TO_BURNING_OBJECT_IN_HAND);
		}
		BurningObject->fire_effect = NULL;
		BurningObject = NULL;
	}
	if (Graphic != NULL)
	{
		delete Graphic;
		Graphic = NULL;
	}
	bool32_t found = false;
	for (int i = 0; i < BurnSounds.Sounds.GetSize(); i++)
	{
		BurnSFX& sound = BurnSounds.Sounds[i];
		if (sound.Owner == this)
		{
			StopBurnSound();
			sound.Owner = NULL;
			sound.MaxDist = 0.0f;
			found = true;
			break;
		}
	}
	if (found)
	{
		BurnSounds.FindMaxDist();
	}
}

FireEffect* FireEffect::Create(Object* object, GPlayer* player, GameThing* source)
{
	if (object->IsEffectReceiver(&BurnValues) && !(object->GameThing::Flags & GAME_THING_FLAG_FIREPROOF) &&
	    object->GetCombustionTemperature() != 0.0f)
	{
		FireEffect* fire = NULL;
		if (!(object->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
		{
			fire = NEW(440) FireEffect(object, player, source);
		}
		if (fire != NULL)
		{
			object->StartOnFire();
		}
		return fire;
	}
	return NULL;
}

void FireEffect::StopBurnSound()
{
	if (BurnSoundPlaying)
	{
		GGlobal::Global.audio->StopPlayingSoundEffect(this, LH_SAMPLE_G_FIRE_01, AUDIO_SFX_BANK_TYPE_IN_GAME);
	}
	BurnSoundPlaying = false;
}

void FireEffect::PlayBurnSound()
{
	LHPoint pos;
	if (Get3DSoundPos(&pos) == true)
	{
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
		options.SampleNumber = LH_SAMPLE_G_FIRE_01;
		options.AttachedObject = this;
		options.Positional = true;
		options.XPos = pos.x;
		options.YPos = pos.y;
		options.ZPos = pos.z;
		options.Follow = true;
		BurnSoundPlaying = true;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
}

bool32_t FireEffect::Get3DSoundPos(LHPoint* pos)
{
	if (BurningObject != NULL)
	{
		pos->Set(BurningObject->Pos.GetLHPoint());
		return true;
	}
	return false;
}

float FireEffect::GetObjectTemperature()
{
	return Temperature;
}

float FireEffect::ConvertTemperatureToDamage(Object* object, float temperature)
{
	if (object == NULL)
	{
		return 0.0f;
	}
	float combustionTemperature = object->GetCombustionTemperature();
	if (temperature < combustionTemperature)
	{
		return 0.0f;
	}
	return (temperature - combustionTemperature) / combustionTemperature *
	       object->info->DefenceMultiplier[EFFECT_TYPE_BURN] * FireDamageScale;
}

void FireEffect::SetTemperature(Object* object, float temperature, GameThing* source)
{
	FireEffect* fire = object->GetFireEffect();
	if (fire != NULL)
	{
		fire->Temperature = temperature;
	}
	else if (temperature > object->GetTemperature())
	{
		fire = Create(object, object->GetPlayer(), source);
		if (fire != NULL)
		{
			fire->Temperature = temperature;
		}
	}
}

void FireEffect::Process()
{
	if (Temperature - GetObjectMapTemperature() < 0.1f && Charing == 0.0f)
	{
		ToBeDeleted(false);
		return;
	}
	if (Source != NULL && Source->IsAvailable() != true)
	{
		Source = NULL;
	}
	Ignited = false;
	Exploding = false;
	Steaming = false;
	Smoking = false;
	float combustionTemperature = GetObjectCombustionTemperature();
	if (GetObjectExplosiveTemperature() < Temperature)
	{
		Exploding = true;
	}
	if (PreviousTemperature < combustionTemperature && Temperature >= combustionTemperature)
	{
		Ignited = true;
		if (BurningObject != NULL && BurningObject->IsCreature())
		{
			LH3DCreature* creature3d = BurningObject->CastCreature()->GetCreature3D();
			LHPoint       anus = *creature3d->GetAnusPos();
			float         size = creature3d->Size1 * CREATURE_CUT_AREA_SCALE;
			float         halfSize = size * 0.5f;
			float         eighthSize = size * 0.125f;
			float         quarterSize = eighthSize * 2.0f;
			for (int i = 0; i < 3; i++)
			{
				LHPoint pos;
				pos.x = (GAME_FLOAT_RAND(626, quarterSize)) + anus.x - eighthSize;
				pos.y = (GAME_FLOAT_RAND(627, size)) + anus.y - halfSize;
				pos.z = (GAME_FLOAT_RAND(628, quarterSize)) + anus.z - eighthSize;
				LHPoint direction = anus - pos;
				if (direction.GetNorm() > CREATURE_CUT_MIN_DISTANCE_SQUARED)
				{
					long type = GAME_RAND(632, 3) != 0 ? 0 : 6;
					long cuts = GAME_RAND(633, 8);
					cuts = CLAMPED(cuts, 0, CREATURE_MAX_CUTS);
					creature3d->BeCut(pos, direction, type, cuts);
				}
			}
		}
	}
	float     fireDefence = GetObjectFireDefence();
	bool      cooling = Temperature < combustionTemperature || fireDefence == 0.0f;
	MapCoords pos;
	float     scale = 1.0f;
	BurningObject->GetDefaultFireCentrePos(&pos);
	if ((pos.IsCoastal() || pos.IsWater()) && pos.Altitude() < 2.0f)
	{
		scale = 50.0f;
		Steaming = true;
		cooling = true;
	}
	else
	{
		float rain = GClimate::GetMaxRainingOrSnowing(pos.GetLHPoint());
		float rainCoolingMultiplier;
		if (rain > 0.0f && (rainCoolingMultiplier = BurningObject->GetRainCoolingMultiplier()) > 0.0f)
		{
			scale = rainCoolingMultiplier * rain + 1.0f;
			Steaming = true;
			cooling = true;
			SpellStormAndTornado::CreatePuttingOutFireReactionAtPosIfNecessary(BurningObject->Pos);
		}
		else if (PreviousTemperature > Temperature)
		{
			Steaming = true;
		}
	}
	if (cooling)
	{
		Temperature = max(Temperature, GetObjectMapTemperature());
		if (Temperature <= PreviousTemperature)
		{
			Temperature -= GetTemperatureChangeRate() *
			               (GetObjectSurfaceArea() * (Temperature + 10.0f - GetObjectMapTemperature())) * scale /
			               GetObjectHeatCapacity();
			if (PreviousTemperature >= combustionTemperature && Temperature < combustionTemperature)
			{
				Smoking = true;
			}
		}
	}
	else
	{
		Temperature += GetTemperatureChangeRate() * Temperature / GetObjectCombustionCeiling();
		Temperature = min(GetObjectCombustionCeiling(), Temperature);
	}
	if (Temperature >= combustionTemperature)
	{
		float damage = (Temperature - combustionTemperature) / (GetObjectCombustionCeiling() - combustionTemperature) *
		               fireDefence;
		damage *= FireDamageScale;
		float life = BurningObject->GetLife();
		if (life < CharingLifeThreshold)
		{
			Charing += CharingIncrease;
			Charing = min(1.0f, Charing);
			float maxCharing = max(0.0f, (CharingLifeThreshold - life) * OneOverCharingLifeThreshold);
			Charing = min(maxCharing, Charing);
		}
		if (life > 0.0f)
		{
			BurningObject->ReduceLifeDueToBurning(damage, Player);
			if (BurningObject == NULL)
			{
				return;
			}
			if (!BurningObject->IsAvailable() || BurningObject->GetLife() <= 0.0f)
			{
				if (!BurningObject->IsCreature())
				{
					BurningObject->DestroyedByEffect(GetPlayer(), 0.0f);
				}
				if (GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE)
				{
					return;
				}
			}
		}
	}
	else
	{
		float life = BurningObject->GetLife();
		if (Charing != 0.0f && life != 0.0f)
		{
			Charing -= CharingDecrease;
			Charing = max(0.0f, Charing);
			float maxCharing = max(0.0f, (CharingLifeThreshold - life) * OneOverCharingLifeThreshold);
			Charing = min(Charing, maxCharing);
		}
	}
	float     radius = GetFireRadius();
	LHPoint   wind = GClimate::GetWindAtPoint(&pos.GetLHPoint(), false);
	MapCoords centre = pos;
	MapCoords cursor = centre;
	bool32_t  spread = false;
	if (cursor.InBounds())
	{
		spread = true;
		if (BurningObject->GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE)
		{
			GPlayer* player = BurningObject->GetPlayerHoldingThis();
			spread = Influence::CalculatePlayerInfluence(pos, player, 0, INFL_CALC_TYPE_DEFAULT, 1) > 0.0f;
		}
	}
	if (spread)
	{
		float heatRadius = radius + 10.0f;
		int   count = FIRE_SPREAD_SPIRAL_STEPS;
		long  spiralX = 1;
		long  spiralZ = 1;
		while (count != 0)
		{
			if (GUtils::GetDistanceInMetres(centre, cursor) > heatRadius)
			{
				break;
			}
			for (Object* object = cursor.FindType(OBJECT_TYPE_ANY, NULL); object != NULL;
			     object = cursor.FindType(OBJECT_TYPE_ANY, object))
			{
				if (object != BurningObject)
				{
					ApplyHeatToCloseObject(object);
				}
			}
			count--;
			cursor += *GUtils::Spiral(spiralX, spiralZ);
		}
	}
	if (IsHeadOfGroup() && IsLessThanReactionTemperature() && GetNextCaused() != NULL)
	{
		FireEffect* fire;
		for (fire = this; fire != NULL; fire = fire->GetNextCaused())
		{
			if (fire->IsAboveReactionTemperature())
			{
				break;
			}
		}
		if (fire != NULL)
		{
			ChangeHeadTo(fire);
		}
	}
	if (!(BurningObject->GameThingWithPos::Flags &
	      (GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE | GAME_THING_WITH_POS_FLAG_IN_PHYSICS)))
	{
		if (FireReaction == NULL && IsAboveReactionTemperature() && !BurningObject->IsVillager(NULL))
		{
			FireReaction = Reaction::CreateReaction(BurningObject, REACTION_REACT_TO_FIRE, Player, 1);
		}
		else if (FireReaction != NULL && IsLessThanReactionTemperature())
		{
			FireReaction = NULL;
			Reaction::RemoveAllReactionsOfTypeInitiatedByObject(BurningObject, REACTION_REACT_TO_FIRE);
			Reaction::RemoveAllReactionsOfTypeInitiatedByObject(BurningObject,
			                                                    REACTION_REACT_TO_BURNING_OBJECT_IN_HAND);
		}
	}
	if (GetFireFraction() > 0.1f)
	{
		float distance = GUtils::GetDistanceInMetres(GetObjectA()->Pos, GGame::g_game->GetCamera()->Pos);
		if (distance < BurnSounds.MaxDist || BurnSounds.MaxDist == 0.0f)
		{
			for (int i = 0; i < BurnSounds.Sounds.GetSize(); i++)
			{
				BurnSFX& sound = BurnSounds.Sounds[i];
				if (sound.Owner == NULL || sound.MaxDist >= BurnSounds.MaxDist)
				{
					if (sound.Owner != NULL)
					{
						sound.Owner->StopBurnSound();
					}
					sound.Owner = this;
					sound.MaxDist = distance;
					break;
				}
			}
			BurnSounds.FindMaxDist();
		}
	}
	else if (BurnSoundPlaying)
	{
		for (int i = 0; i < BurnSounds.Sounds.GetSize(); i++)
		{
			BurnSFX& sound = BurnSounds.Sounds[i];
			if (sound.Owner == this)
			{
				StopBurnSound();
				sound.Owner = NULL;
				sound.MaxDist = 0.0f;
				BurnSounds.FindMaxDist();
				break;
			}
		}
	}
	PreviousTemperature = Temperature;
}

void FireEffect::RemoveAllFiremen()
{
	LHLinkedNode<Villager*>* node = GetFirstCaused()->Firemen.GetStart();
	while (node != NULL)
	{
		LHLinkedNode<Villager*>* next = node->next.Get();
		node->payload->StopFireFighting();
		node = next;
	}
}

void FireEffect::CleanUpPointersToMe()
{
	LHLinkedNode<Villager*>* node = GetFirstCaused()->Firemen.GetStart();
	while (node != NULL)
	{
		LHLinkedNode<Villager*>* next = node->next.Get();
		Villager*                villager = node->payload;
		if (villager->fire_effect == this)
		{
			villager->StopFireFighting();
		}
		node = next;
	}
}

float FireEffect::ConvertTempDiffToHeatValue(float difference)
{
	return difference * GetTemperatureChangeRate() * GetHeatValueScale();
}

void FireEffect::ApplyHeatToCloseObject(Object* object)
{
	if (BurningObject->IsObjectInMap() && object->IsFireMan())
	{
		return;
	}
	if (Source != NULL && Source == object)
	{
		return;
	}
	float radius = GetFireRadius();
	if (radius == 0.0f)
	{
		return;
	}
	if (!IsOnFire() && Temperature < object->GetCombustionTemperature())
	{
		return;
	}
	MapCoords objectPos;
	MapCoords firePos;
	object->GetDefaultFireCentrePos(&objectPos);
	BurningObject->GetDefaultFireCentrePos(&firePos);
	if (GUtils::GetDistanceInMetres(firePos, objectPos) >= radius + object->GetDefaultFireRadius())
	{
		return;
	}
	if (firePos.Altitude() >= 3.0f || objectPos.Altitude() >= 3.0f)
	{
		if (firePos.Altitude() - objectPos.Altitude() >= object->GetHeight() + GetFireHeight())
		{
			return;
		}
	}
	Object* target = (Object*)object->GetActualObjectToEffect(GetPlayer(), true);
	if (target == NULL)
	{
		return;
	}
	float difference = Temperature - target->GetTemperature();
	if (difference <= 0.0f)
	{
		return;
	}
	FireEffect* fire = target->GetFireEffect();
	if (fire == NULL)
	{
		fire = Create(target, GetPlayer(), NULL);
		if (fire == NULL)
		{
			return;
		}
	}
	float heat = ConvertTempDiffToHeatValue(difference);
	float maxHeat = GetObjectsTotalHeat() * 0.5f;
	heat = min(heat, maxHeat);
	fire->AddHeat(heat, difference);
	if (!IsOnFire())
	{
		AddHeat(-heat, -difference);
	}
	if (!target->IsInMagicHand() && fire->GetFirstCaused() != GetFirstCaused())
	{
		AddToMyFireGroup(fire);
	}
	if (target->IsVillager(NULL) && ((Villager*)target)->GetFinalState() != VILLAGER_STATE_ON_FIRE)
	{
		((Villager*)target)->SetupOnFire(this);
	}
}

void FireEffect::AddToMyFireGroup(FireEffect* fire)
{
	if (IsInSameFireGroupAs(fire))
	{
		return;
	}
	FireEffect* fireFirst = fire->GetFirstCaused();
	FireEffect* myFirst = GetFirstCaused();
	if (fireFirst != NULL && (fireFirst != fire || fire->GetNextCaused() != NULL))
	{
		LHLinkedList<Villager*>& firemen = GetFirstCaused()->Firemen;
		LHLinkedNode<Villager*>* lastNode = firemen.GetLastNode();
		if (lastNode != NULL)
		{
			lastNode->next.Set(fireFirst->Firemen.GetStart());
		}
		else
		{
			firemen.head.Set(fireFirst->Firemen.GetStart());
		}
		firemen.count += fireFirst->Firemen.count;
		fireFirst->Firemen.head.Set(NULL);
		fireFirst->Firemen.count = 0;
		FireEffect* last = fireFirst;
		while (last->GetNextCaused() != NULL)
		{
			last->SetFirstCaused(myFirst);
			last = last->GetNextCaused();
		}
		last->SetFirstCaused(myFirst);
		last->SetNextCaused(GetNextCaused());
		SetNextCaused(fireFirst);
	}
	else
	{
		LHLinkedList<Villager*>& firemen = GetFirstCaused()->Firemen;
		LHLinkedNode<Villager*>* lastNode = firemen.GetLastNode();
		if (lastNode != NULL)
		{
			lastNode->next.Set(fire->Firemen.GetStart());
		}
		else
		{
			firemen.head.Set(fire->Firemen.GetStart());
		}
		firemen.count += fire->Firemen.count;
		fire->Firemen.head.Set(NULL);
		fire->Firemen.count = 0;
		fire->SetNextCaused(GetNextCaused());
		SetNextCaused(fire);
		fire->SetFirstCaused(myFirst);
	}
}

void FireEffect::ChangeHeadTo(FireEffect* head)
{
	if (GetFirstCaused() != this)
	{
		return;
	}
	LHLinkedNode<Villager*>* lastNode = head->Firemen.GetLastNode();
	if (lastNode != NULL)
	{
		lastNode->next.Set(Firemen.GetStart());
	}
	else
	{
		head->Firemen.head.Set(Firemen.GetStart());
	}
	head->Firemen.count += Firemen.count;
	Firemen.head.Set(NULL);
	Firemen.count = 0;
	FireEffect* first = GetFirstCaused();
	for (FireEffect* fire = first; fire != NULL; fire = fire->GetNextCaused())
	{
		if (fire->GetNextCaused() == head)
		{
			fire->SetNextCaused(head->GetNextCaused());
			head->SetFirstCaused(head);
			head->SetNextCaused(first);
		}
		fire->SetFirstCaused(head);
	}
}

bool32_t FireEffect::RemoveFromFireGroup()
{
	FireEffect* first = GetFirstCaused();
	if (first == this)
	{
		if (GetNextCaused() == NULL)
		{
			RemoveAllFiremen();
			return true;
		}
		CleanUpPointersToMe();
		ChangeHeadTo(GetNextCaused());
		GetFirstCaused()->SetNextCaused(GetNextCaused());
		SetFirstCaused(this);
		SetNextCaused(NULL);
		return false;
	}
	if (first == NULL)
	{
		return false;
	}
	CleanUpPointersToMe();
	for (FireEffect* fire = first; fire->GetNextCaused() != NULL; fire = fire->GetNextCaused())
	{
		if (fire->GetNextCaused() == this)
		{
			fire->SetNextCaused(GetNextCaused());
			SetFirstCaused(this);
			SetNextCaused(NULL);
			if (fire->GetNextCaused() == NULL)
			{
				return false;
			}
		}
	}
	return false;
}

bool32_t FireEffect::IsInSameFireGroupAs(FireEffect* fire)
{
	if (fire != NULL)
	{
		if (GetFirstCaused() == fire->GetFirstCaused())
		{
			return true;
		}
		for (FireEffect* member = GetFirstCaused(); member != NULL; member = member->GetNextCaused())
		{
			if (member == fire)
			{
				return true;
			}
		}
	}
	return false;
}

void FireEffect::GetFireCentre(MapCoords* centre)
{
	BurningObject->GetDefaultFireCentrePos(centre);
}

float FireEffect::GetFireRadius()
{
	float fraction = GetFireFraction();
	fraction = boundf(0.0f, fraction, 1.0f);
	return BurningObject->GetDefaultFireRadius() * FireSizeScale * fraction;
}

float FireEffect::GetFireHeight()
{
	float range = GetObjectCombustionCeiling() - GetObjectMapTemperature();
	if (range < 0.0001f)
	{
		range = 0.0001f;
	}
	float fraction = (Temperature - GetObjectMapTemperature()) / range;
	fraction = boundf(0.0f, fraction, 1.0f);
	return BurningObject->GetHeight() * FireSizeScale * fraction;
}

float FireEffect::GetMaxFireRadius()
{
	if (BurningObject != NULL)
	{
		return BurningObject->GetDefaultFireRadius() * FireSizeScale;
	}
	return 0.0f;
}

float FireEffect::GetSafeFireRadius()
{
	float radius = 0.0f;
	if (BurningObject != NULL)
	{
		radius = min(GetMaxFireRadius(), GetFireRadius()) + 1.0f;
	}
	return radius;
}

FireEffect* FireEffect::GetNearestFireTo(const MapCoords& pos)
{
	FireEffect* fire = GetFirstCaused();
	FireEffect* nearest = NULL;
	if (fire == NULL)
	{
		return NULL;
	}
	float nearestDistance = 10000000.0f;
	for (; fire != NULL; fire = fire->GetNextCaused())
	{
		Object* object = fire->GetObjectA();
		if (object == NULL)
		{
			continue;
		}
		MapCoords centre;
		object->GetDefaultFireCentrePos(&centre);
		float radius = max(object->GetDefaultFireRadius(), fire->GetSafeFireRadius());
		float distance = GUtils::GetDistanceInMetres(&pos, &centre) - radius;
		if (distance < nearestDistance && fire->IsAboveReactionTemperature())
		{
			nearestDistance = distance;
			nearest = fire;
		}
	}
	return nearest;
}

float FireEffect::ConvertToTemperature(EffectValues& values)
{
	float temperature = values.numbers.values[EFFECT_TYPE_BURN];
	return temperature * TemperatureScale;
}

float FireEffect::GetObjectExplosiveTemperature()
{
	return GetObjectCombustionTemperature() * 3.0f;
}

float FireEffect::GetObjectCombustionTemperature()
{
	if (BurningObject == NULL)
	{
		return 0.0f;
	}
	float temperature = BurningObject->GetCombustionTemperature();
	if (temperature < MinCombustionTemperature)
	{
		temperature = MinCombustionTemperature;
	}
	return temperature;
}

float FireEffect::GetObjectCombustionCeiling()
{
	return GetObjectCombustionTemperature() * 2.0f;
}

float FireEffect::GetObjectMapTemperature()
{
	return BurningObject->Pos.GetTemperature();
}

float FireEffect::GetObjectHeatCapacity()
{
	return max(1.0f, BurningObject->GetHeatCapacity());
}

float FireEffect::GetObjectSurfaceArea()
{
	return BurningObject->GetRadius() * BurningObject->GetHeight() * 4.0f;
}

float FireEffect::GetObjectFireDefence()
{
	return BurningObject->info->DefenceMultiplier[EFFECT_TYPE_BURN];
}

float FireEffect::GetTemperatureChangeRate()
{
	return TemperatureChangeRate;
}

float FireEffect::GetHeatValueScale()
{
	return HeatValueScale;
}

float FireEffect::GetObjectRadius()
{
	if (BurningObject == NULL)
	{
		return 0.0f;
	}
	return BurningObject->GetRadius();
}

float FireEffect::GetTotalGroupRadius()
{
	float total = 0.0f;
	for (FireEffect* fire = GetFirstCaused(); fire != NULL; fire = fire->GetNextCaused())
	{
		if (fire->IsOnFire())
		{
			total += fire->GetObjectRadius();
		}
	}
	return total;
}

float FireEffect::GetHighestPriorityValueOfBurningObjects()
{
	float highest = 0.0f;
	for (FireEffect* fire = GetFirstCaused(); fire != NULL; fire = fire->GetNextCaused())
	{
		if (fire->BurningObject != NULL)
		{
			float priority = fire->BurningObject->info->BurningPriority;
			if (priority > highest)
			{
				highest = priority;
			}
		}
	}
	return highest;
}

void FireEffect::Draw()
{
	if (Graphic != NULL)
	{
		Graphic->Update(this, LH3DTech::GetGameTimeInc() * SECONDS_PER_MILLISECOND);
		Graphic->AddDrawing();
	}
}

bool32_t FireEffect::IsOnFire()
{
	return Temperature >= GetObjectCombustionTemperature();
}

bool32_t FireEffect::IsAboveReactionTemperature()
{
	return Temperature >= MaxReactionTemperature || GetObjectCombustionTemperature() <= Temperature;
}

bool32_t FireEffect::IsLessThanReactionTemperature()
{
	return Temperature < MaxReactionTemperature && GetObjectCombustionTemperature() > Temperature;
}

void FireEffect::SetOnFire(Object* object, float temperature)
{
	FireEffect* fire = object->GetFireEffect();
	if (fire == NULL)
	{
		fire = Create(object, object->GetPlayer(), NULL);
		if (fire == NULL)
		{
			return;
		}
	}
	fire->Temperature = fire->GetObjectCombustionTemperature() + fire->GetObjectCombustionCeiling() * temperature;
}

Object* FireEffect::GetObjectA()
{
	return BurningObject;
}

float FireEffect::GetObjectsTotalHeat()
{
	return (GetObjectTemperature() - GetObjectMapTemperature()) * GetObjectHeatCapacity();
}

void FireEffect::ProcessList()
{
	CurrentProcessSlot = 0;
	for (int i = 0; i < BurnSounds.Sounds.GetSize(); i++)
	{
		BurnSFX& sound = BurnSounds.Sounds[i];
		if (sound.Owner != NULL)
		{
			sound.MaxDist =
				GUtils::GetDistanceInMetres(sound.Owner->GetObjectA()->Pos, GGame::g_game->GetCamera()->Pos);
		}
	}
	BurnSounds.FindMaxDist();
	FOREACH_LH_LIST_HEAD_SAFE(FireEffect, fire, GGame::g_game->GameLists.FireEffects)
	{
		if (!(fire->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) && fire->ProcessSlot == CurrentProcessSlot)
		{
			fire->Process();
		}
	}
	for (int j = 0; j < BurnSounds.Sounds.GetSize(); j++)
	{
		if (BurnSounds.Sounds[j].Owner != NULL)
		{
			BurnSounds.Sounds[j].Owner->PlayBurnSound();
		}
	}
}

void FireEffect::DebugDraw() {}

void FireEffect::CheckToSeeIfObjectIsNearOnFireObject(Object* object)
{
	if (!object->IsEffectReceiver(&BurnValues))
	{
		return;
	}
	MapCoords pos;
	object->GetDefaultFireCentrePos(&pos);
	if (!pos.InBounds())
	{
		return;
	}
	for (Object* other = pos.FindType(OBJECT_TYPE_ANY, NULL); other != NULL;
	     other = pos.FindType(OBJECT_TYPE_ANY, other))
	{
		if (other != object && other->GetFireEffect() != NULL)
		{
			other->GetFireEffect()->ApplyHeatToCloseObject(object);
		}
	}
}

void FireEffect::MoveFromObjectToObject(Object* from, Object* to)
{
	if (from == NULL || to == NULL)
	{
		return;
	}
	FireEffect* fire = from->GetFireEffect();
	if (fire == NULL)
	{
		return;
	}
	to->fire_effect = fire;
	from->fire_effect = NULL;
	if (fire->FireReaction != NULL)
	{
		fire->FireReaction->SetInitiatingObject(to);
	}
	fire->BurningObject = to;
}

bool32_t FireEffect::IsHeadOfGroup()
{
	return GetFirstCaused() == this;
}

void FireEffect::ResolveLoad()
{
	CreateSprites();
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
}

bool Object::GetPSysFireFlameMatrix(LHMatrix* matrix)
{
	if (!Game3dObject)
	{
		return false;
	}
	*matrix = Game3dObject->matrix;
	return true;
}

void FireEffect::SetNextCaused(FireEffect* fire)
{
	NextCaused = fire;
}

void FireEffect::SetFirstCaused(FireEffect* fire)
{
	FirstCaused = fire;
}

FireEffect* FireEffect::GetNextCaused()
{
	return NextCaused;
}

FireEffect* FireEffect::GetFirstCaused()
{
	return FirstCaused;
}
