#include "MagicFireBall.h"
#include "MagicFireBallInfo.h"
#include "ParticleConstants.h"
#include "HalfLifeConstants.h"

#include <windows.h> /* For GetTickCount */

#include <chlasm/AudioSFX.h>
#include <chlasm/LHSample.h>

#include <Lionhead/LH3DLib/development/LH3DIsland.h>

#include "Audio.h"
#include "Camera.h"
#include "Game.h"
#include "GameOSFile.h"
#include "Global.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "PSysAtomCore.h"
#include "PSysManager.h"
#include "PSysRules.h"
#include "Player.h"
#include "Rand.h"
#include "Spell.h"
#include "SpellSeed.h"
#include "SpellSeedInfo.h"

#define FIREBALL_COLLISION_MIN_ALPHA 30
#define FIREBALL_PAST_SAMPLES        (LH_SAMPLE_G_FIREBALLPAST_05 - LH_SAMPLE_G_FIREBALLPAST_01 + 1)
#define FIREBALL_PAST_DISTANCE       40.0f
#define FIREBALL_PAST_MIN_SPEED      20.0f

// BW1W120 00935910 BW1M119 inlined
static const float RadiusScale = 1.0f;
// BW1W120 00935914 BW1M119 0164e9dc
static const float HeatCapacityScale = 0.0625f;

GMagicFireBallInfo GMagicFireBallInfo::Infos[MAGIC_FIREBALL_TYPE_LAST];
// BW1W120 00d4e6d4 BW1M119 null
static uint32_t UnusedStatic = 0;

void MagicFireBall::DrawAllCollisions()
{
	DrawCollisions();
}

void MagicFireBall::DrawCollisions()
{
	for (MagicFireBall* fireBall = GGame::g_game->GameLists.MagicFireBalls.Get(); fireBall != NULL;
	     fireBall = fireBall->next.Get())
	{
		fireBall->DrawCollision();
	}
}

MagicFireBall* MagicFireBall::Create(const MapCoords& coords, const GMagicFireBallInfo* info, AtomCore* atom)
{
	MagicFireBall* fireBall = NEW(46) MagicFireBall(coords, info, atom);
	if (fireBall != NULL)
	{
		fireBall->CallVirtualFunctionsForCreation(coords);
		Spell* spell = (Spell*)atom->Collection->Manager->OwnerSpell;
		fireBall->SetTemperature(info->InitialTemperature * atom->Collection->Manager->ProcessInfo.Strength,
		                         spell != NULL ? spell->creator.Get() : NULL);
		fireBall->CooledByRain = spell != NULL ? !spell->IsScriptCasting() : true;
	}
	return fireBall;
}

MagicFireBall::MagicFireBall()
{
	Init();
}

MagicFireBall::MagicFireBall(const MapCoords& coords, const GMagicFireBallInfo* info, AtomCore* atom)
	: Object(coords, info)
{
	Init();
	GGame::g_game->GameLists.MagicFireBalls.AddToFirst(this);
	Atom = atom;
}

void MagicFireBall::Init()
{
	Atom = NULL;
	CooledByRain = true;
}

MagicFireBall::~MagicFireBall() {}

GPlayer* MagicFireBall::GetPlayer()
{
	return Atom != NULL ? Atom->Collection->Manager->GetPlayer() : GGame::g_game->GetNeutralPlayer();
}

void MagicFireBall::ToBeDeleted(bool32_t delete_now)
{
	if (GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE)
	{
		return;
	}
	if (Atom != NULL)
	{
		const AttatchFireBallToAtom* attach;
		Atom->Collection->FindModifier(attach);
		if (attach != NULL)
		{
			AttatchFireBallToAtom::AtomData* data;
			Atom->FindModifierData(attach, data);
			if (data != NULL)
			{
				data->FireBall = NULL;
			}
		}
		Atom->Collection->DeleteFromAtomList(Atom);
	}
	GGame::g_game->GameLists.MagicFireBalls.Remove(this);
	Object::ToBeDeleted(delete_now);
}

void MagicFireBall::InsertMapObject() {}

float MagicFireBall::Get2DRadius()
{
	return GetScale() * RadiusScale;
}

float MagicFireBall::GetHeight()
{
	return Get2DRadius();
}

float MagicFireBall::GetHeatCapacity()
{
	float radius = Get2DRadius();
	float capacity = radius * radius;
	capacity *= HeatCapacityScale;
	capacity *= Object::GetHeatCapacity();
	capacity *= Atom != NULL ? Atom->Collection->Manager->ProcessInfo.Strength : 1.0f;
	return capacity;
}

void MagicFireBall::GetFireGPHXDrawn(bool* draw_flames, bool* draw_smoke, bool* draw_steam, bool* draw_light)
{
	*draw_flames = false;
	*draw_steam = true;
	*draw_smoke = false;
	*draw_light = false;
}

float MagicFireBall::GetRainCoolingMultiplier()
{
	return CooledByRain ? Object::GetRainCoolingMultiplier() : 0.0f;
}

bool32_t MagicFireBall::ValidForPlaceInHand(GInterfaceStatus* status)
{
	bool32_t valid = true;
	if (status != NULL && status->GetPlayer() == GetPlayer())
	{
		valid = false;
	}
	return valid;
}

bool32_t MagicFireBall::DeleteAndPutIntoSpellSeed(SpellSeed* seed)
{
	seed->PSysPower *= ((const GMagicFireBallInfo*)info)->SpellSeedPowerIncrease + 1.0f;
	ToBeDeleted(false);
	return true;
}

uint32_t MagicFireBall::InterfaceValidToTap(GInterfaceStatus* status)
{
	return true;
}

uint32_t MagicFireBall::InterfaceTap(GInterfaceStatus* status)
{
	if (PutSpellSeedInHand(status) == true)
	{
		ToBeDeleted(false);
		return true;
	}
	return false;
}

bool32_t MagicFireBall::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	if (PutSpellSeedInHand(status))
	{
		ToBeDeleted(false);
	}
	return false;
}

bool32_t MagicFireBall::PutSpellSeedInHand(GInterfaceStatus* status)
{
#ifdef VERSION_BW1W100
	if (status->IsHandReadyForObject())
#else
	if (status->IsHandReadyForObject() && ValidForPlaceInHand(status))
#endif
	{
		SpellSeed* seed =
			SpellSeed::Create(Pos, &GSpellSeedInfo::GetInfo()[SPELL_SEED_TYPE_FIRE], status, POWER_UP_TYPE_NONE, 1.0f);
		if (seed != NULL)
		{
			status->PlaceObjectInMagicHand(seed);
			seed->SetWaitBeforeActive(false);
			POWER_UP_TYPE powerUp = seed->PowerUp;
			seed->AddToChantStore(seed->GetChantNeededForSpellSeed(powerUp));
			return true;
		}
	}
	return false;
}

void MagicFireBall::Draw() {}

void MagicFireBall::DrawCollision()
{
	if (Atom != NULL && Atom->GetAlpha() > FIREBALL_COLLISION_MIN_ALPHA)
	{
		LHPoint position = Atom->LastDrawPosInfo.Transform.GetPos();
		float   radius = Atom->GetCombinedScale();
		GGame::g_game->MyInterface()->SendInvisibleDrawCollision(this, &position, radius);
	}
	if (GetFireEffect() != NULL)
	{
		DrawFireEffect();
	}
}

AttatchFireBallToAtom::AtomData::~AtomData()
{
	MagicFireBall* fireBall = FireBall.Get();
	if (fireBall != NULL)
	{
		fireBall->Atom = NULL;
		fireBall->ToBeDeleted(false);
	}
}

bool AttatchFireBallToAtom::ModifyAtomCollection(AtomCollection* collection) const
{
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
	{
		AtomData* data;
		atom->GetModifierData(this, data);
		if (data->FirstUpdate)
		{
			data->FirstUpdate = false;
			MapCoords coords;
			GLandscape::ConvertLandscapePointToMapCoord(atom->GetLocalPos(), coords);
			long                level = collection->Manager->GetPowerUpLevel();
			MAGIC_FIREBALL_TYPE type = MAGIC_FIREBALL_TYPE_NORMAL;
			if (level == POWER_UP_TYPE_ONE)
				type = MAGIC_FIREBALL_TYPE_PU1;
			if (level == POWER_UP_TYPE_ONE)
				type = MAGIC_FIREBALL_TYPE_PU1;
			data->FireBall = MagicFireBall::Create(coords, &GMagicFireBallInfo::GetInfo()[type], atom);
		}
		if (data->FireBall.Pointer != NULL)
		{
			data->FireBall.IsValid();
		}
		MagicFireBall* fireBall = data->FireBall.Get();
		if (fireBall != NULL)
		{
			LHPoint position = atom->GetLocalPos();
			GLandscape::ConvertLandscapePointToMapCoord(position, fireBall->Pos);
			fireBall->Pos.SetAltitude(position.y - LH3DIsland::GetAltitude(fireBall->Pos));
			fireBall->SetScale(atom->GetCombinedScale());
			const GMagicFireBallInfo* info = (const GMagicFireBallInfo*)fireBall->info;
			if (fireBall->GetTemperature() < info->MinTemperature)
			{
				atom->HasBeenDeflected = true;
			}
			LHPoint camera;
			GGame::g_game->GetCamera()->GetPosition(camera);
			LHPoint last = atom->LastDrawPosInfo.Transform.GetPos() - camera;
			if (last.GetNormeSq() < FIREBALL_PAST_DISTANCE * FIREBALL_PAST_DISTANCE)
			{
				LHPoint current = atom->DrawPosInfo.Transform.GetPos() - camera;
				if (current.GetNormeSq() > FIREBALL_PAST_DISTANCE * FIREBALL_PAST_DISTANCE &&
				    atom->Velocity.GetNormeSq() > FIREBALL_PAST_MIN_SPEED * FIREBALL_PAST_MIN_SPEED)
				{
					GGlobal::Global.audio->PlaySoundEffect(
						NULL, LH_SAMPLE_G_FIREBALLPAST_01 + GetTickCount() % FIREBALL_PAST_SAMPLES,
						LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
				}
			}
		}
	}
	return true;
}

bool32_t MagicFireBall::Save(GameOSFile& file)
{
	if (Object::Save(file))
	{
		file.WriteSafe(Atom);
		file.WriteSafe((uint8_t&)CooledByRain);
		return true;
	}
	return false;
}

bool32_t MagicFireBall::Load(GameOSFile& file)
{
	if (Object::Load(file))
	{
		file.ReadSafe(Atom);
		file.ReadSafe((uint8_t&)CooledByRain);
		return true;
	}
	return false;
}
