#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "SpellResource.h"
#include "SpellWater.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Landscape.h"
#include "MagicResourceInfo.h"
#include "MagicWaterInfo.h"
#include "Map.h"
#include "MapCoords.h"
#include "Object.h"
#include "Player.h"
#include "Pot.h"
#include "Rand.h"
#include "Reaction.h"
#include "SpellEventInfo.h"
#include "Utils.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/Water.h>

// BW1W120 00724ce0 BW1M119 inlined
static uint32_t AddFoodToPos(const MapCoords& pos, GameThing* thing, uint32_t amount, bool poisoned, bool speed_up);
// BW1W120 00724d30 BW1M119 inlined
static uint32_t AddWoodToPos(const MapCoords& pos, GameThing* thing, uint32_t amount);

GMagicResourceInfo* SpellResource::GetMagicInfo() const
{
	return (GMagicResourceInfo*)GMagicInfo::Infos[magic_type];
}

void SpellResource::SetToZero()
{
	Recast = false;
}

bool SpellResource::HasEnoughChantsAndLifeForRecast()
{
	float life = Life;
	if (life < GetMagicInfo()->Amount * GetMagicInfo()->CostPerUnit)
	{
		return false;
	}
	return true;
}

static uint32_t AddFoodToPos(const MapCoords& pos, GameThing* thing, uint32_t amount, bool poisoned, bool speed_up)
{
	if (thing == NULL)
	{
		return 0;
	}
	GInterfaceStatus* status = NULL;
	if (thing->GetPlayer() != NULL)
	{
		status = thing->GetPlayer()->GetLeaderInterfaceStatus();
	}
	return Pot::AddResourceToPos(pos, status, RESOURCE_TYPE_FOOD, amount, poisoned, speed_up);
}

static uint32_t AddWoodToPos(const MapCoords& pos, GameThing* thing, uint32_t amount)
{
	if (thing == NULL)
	{
		return 0;
	}
	GInterfaceStatus* status = NULL;
	if (thing->GetPlayer() != NULL)
	{
		status = thing->GetPlayer()->GetLeaderInterfaceStatus();
	}
	return Pot::AddResourceToPos(pos, status, RESOURCE_TYPE_WOOD, amount, false, false);
}

bool32_t SpellResource::SpellEvent(const SpellEventInfo& info)
{
	bool32_t result = Spell::SpellEvent(info);
	if (info.Type != SPELL_EVENT_TYPE_START && !ClosedDown)
	{
		GMagicResourceInfo* magicInfo = GetMagicInfo();
		MapCoords           pos(info.Pos.x, info.Pos.z);
		uint32_t            amount = !Recast ? magicInfo->Amount : magicInfo->RecastAmount;
		PayFor(magicInfo->CostPerUnit * amount, false);
		Recast = true;
		if (pos.InBounds() && pos.IsDryLand() && GetSpellStrength() > 0.0f)
		{
			uint32_t total = GetTribalPower() * amount;
			if (magicInfo->ResourceType == RESOURCE_TYPE_FOOD)
			{
				AddFoodToPos(pos, this, total, false, magicInfo->SpeedUp == true);
			}
			else
			{
				AddWoodToPos(pos, this, total);
			}
		}
	}
	return result;
}

GMagicWaterInfo* SpellWater::GetMagicInfo()
{
	return (GMagicWaterInfo*)Spell::GetMagicInfo();
}

void SpellWater::SetToZero()
{
	LastRippleTime = 0.0f;
	PuttingOutFireReaction = NULL;
}

uint32_t SpellWater::Process()
{
	uint32_t result = Spell::Process();
	if (PuttingOutFireReaction != NULL && PuttingOutFireReaction->IsAvailable() != true)
	{
		PuttingOutFireReaction = NULL;
	}
	if (!ClosedDown)
	{
		LHPoint pos;
		GLandscape::ConvertMapCoordToLandscapePoint(SpellCastPos, pos);
		float radius = GAME_FLOAT_RAND(172, GetMagicInfo()->GetConeRadius()) * SPELL_WATER_DROP_RADIUS_SCALE +
		               SPELL_WATER_DROP_MIN_RADIUS;
		float angle = GAME_FLOAT_RAND(173, TWO_PI);
		pos += LHPoint(cosf(angle), 0.0f, sinf(angle)) * radius;
		pos.y = LH3DIsland::GetAltitude(LH3DMapCoords(pos.x, pos.z)) + SPELL_WATER_DROP_HEIGHT;
		SpellEvent(SpellEventInfo(SPELL_EVENT_TYPE_ATOM, pos));
		MapCoords centre(pos.x, pos.z);
		MapCoords cellPos = centre;
		long      spiralX = 1;
		long      spiralZ = 1;
		for (int count = SPELL_WATER_EFFECT_CELLS; count != 0; count--)
		{
			for (SafeMapCellIterator it = cellPos.GetFirstSafeIterator(); it.object != NULL;)
			{
				float distance = it->Pos.GetDistance(centre) - it->GetRadius();
				if (GetPower() * SPELL_WATER_EFFECT_RADIUS_SCALE > distance)
				{
					it->ApplyWaterSpell(this);
				}
				it.object = it.next;
				if (it.object != NULL)
				{
					it.next = it.object->GetMapChild(*it.cell);
				}
				it.SafeMoveToMobileObsIfNeededAndPoss();
			}
			cellPos += *GUtils::Spiral(spiralX, spiralZ);
		}
		if (Age - LastRippleTime > GetMagicInfo()->GetRippleEvery())
		{
			LastRippleTime = Age;
			unsigned long colours[SPELL_WATER_RIPPLE_COLOUR_COUNT] = {
				0xff80cbc5, //
				0xff8599c5, //
				0xffba97b2, //
				0xffb9ca86, //
				0xffbd9c8a, //
			};
			unsigned long colour = colours[GAME_RAND(209, SPELL_WATER_RIPPLE_COLOUR_COUNT)];
			float         rippleAngle = GAME_FLOAT_RAND(209, TWO_PI);
			float         growth = GetMagicInfo()->GetSplashScale();
			for (unsigned long i = 0; i < GWATER_MAX_CIRCLES; i++)
			{
				if (!GWater::g_circle[i].IsValid())
				{
					GWater::g_circle[i].SetValid(true);
					GWater::g_circle[i].Pos.Set(pos);
					GWater::g_circle[i].Growth = growth;
					GWater::g_circle[i].Age = 0;
					GWater::g_circle[i].Size = 1.0f;
					GWater::g_circle[i].Aspect = 1.0f;
					GWater::g_circle[i].Frame = GWATER_PLOUF_FRAME;
					GWater::g_circle[i].Angle = rippleAngle;
					GWater::g_circle[i].Colour = colour;
					GWater::g_circle[i].AgeSpeed = 1.0f;
					GWater::g_count_activated_circle++;
					break;
				}
			}
		}
	}
	return result;
}

void SafeMapCellIterator::SafeMoveToMobileObsIfNeededAndPoss()
{
	if (next == NULL && IsFixed)
	{
		next = cell->FirstObjectMobile;
		IsFixed = false;
	}
}

bool32_t SpellResource::Load(GameOSFile& file)
{
	if (Spell::Load(file))
	{
		file.ReadIt(Recast);
		return true;
	}
	return false;
}

bool32_t SpellResource::Save(GameOSFile& file)
{
	if (Spell::Save(file))
	{
		file.WriteIt(Recast);
		return true;
	}
	return false;
}

bool32_t SpellWater::Load(GameOSFile& file)
{
	if (Spell::Load(file))
	{
		file.ReadIt(LastRippleTime);
		return true;
	}
	return false;
}

bool32_t SpellWater::Save(GameOSFile& file)
{
	if (Spell::Save(file))
	{
		file.WriteIt(LastRippleTime);
		return true;
	}
	return false;
}
