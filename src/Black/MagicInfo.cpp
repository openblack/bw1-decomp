#include "MagicInfo.h"

#include <stdint.h>
#include <string.h>
#include <windows.h>

#include <re_common.h>

#include "Game.h"
#include "Influence.h"
#include "MagicEffectInfo.h"
#include "Object.h"
#include "Player.h"
#include "Spell.h"
#include "SpellSeedInfo.h"

GMagicInfo* GMagicInfo::Infos[MAGIC_TYPE_LAST];

// BW1W120 00d37db8
static uint32_t UnusedStatic[2] = {0};

MAGIC_TYPE GMagicInfo::GetInfoFromText(const char* text)
{
	for (int i = 0; i < MAGIC_TYPE_LAST; ++i)
	{
		if (_stricmp(text, Infos[i]->GetMagicInfoText()) == 0)
		{
			return static_cast<MAGIC_TYPE>(i);
		}
	}
	return MAGIC_TYPE_LAST;
}

const char* GMagicInfo::GetMagicInfoText() const
{
	return GetMagicEffectInfo()->name;
}

GSpellSeedInfo* GMagicInfo::GetSpellSeedInfo() const
{
	return &GSpellSeedInfo::GetInfo()[SpellSeedType];
}

bool32_t GMagicInfo::CanCast(const MapCoords& coords, GameThing* caster) const
{
	return true;
}

bool32_t GMagicInfo::CanCast(Object* object, GameThing* caster) const
{
	return CanCast(object->Pos, caster);
}

Spell* GMagicInfo::AllocSpell(GameThing* caster) const
{
	return NEW(59) Spell(GetMagicType(), caster);
}

bool32_t GMagicInfo::Cast(const MapCoords& coords, GameThing* creator, SpellCastData* data, Spell** spell,
                          const PSysProcessInfo& info) const
{
	if (creator == NULL)
	{
		creator = GGame::g_game->GetNeutralPlayer();
	}

	bool32_t success = false;
	Spell*   created = AllocSpell(creator);
	if (created != NULL)
	{
		success = created->InitWithPos(creator, coords, data, info);
		if (success != true)
		{
			created->ToBeDeleted(false);
			created = NULL;
		}
	}
	*spell = created;
	return success;
}

bool32_t GMagicInfo::Cast(Object* object, GameThing* creator, SpellCastData* data, Spell** spell,
                          const PSysProcessInfo& info) const
{
	if (!GetSpellSeedInfo()->CastOnObject)
	{
		return Cast(object->Pos, creator, data, spell, info);
	}
	if (creator == NULL)
	{
		creator = GGame::g_game->GetNeutralPlayer();
	}

	bool32_t success = false;
	Spell*   created = AllocSpell(creator);
	if (created != NULL)
	{
		success = created->InitWithObject(creator, object, data, info);
		if (success != true)
		{
			created->ToBeDeleted(false);
			created = NULL;
		}
	}
	*spell = created;
	return success;
}

bool32_t GMagicInfo::IsCastRuleOKAtPos(const MapCoords& coords, GPlayer* player) const
{
	if (!coords.InBounds())
	{
		return false;
	}

	bool32_t result = true;
	switch (CastRule)
	{
	case CAST_RULE_ANYWHERE:
		result = true;
		break;
	case CAST_RULE_ON_LAND:
		result = coords.IsLand();
		break;
	case CAST_RULE_ON_LAND_IN_INFLUENCE:
		result = coords.IsLand() &&
		         Influence::CalculatePlayerInfluence(coords, player, 0, INFL_CALC_TYPE_DEFAULT, true) > 0.0f;
		break;
	case CAST_RULE_IN_INFLUENCE:
		result = Influence::CalculatePlayerInfluence(coords, player, 0, INFL_CALC_TYPE_DEFAULT, true) > 0.0f;
		break;
	}
	return result;
}

GMagicEffectInfo* GMagicInfo::GetMagicEffectInfo() const
{
	return &GMagicEffectInfo::GetInfo()[MagicType];
}

float GMagicEffectInfo::GetTribalPower(GPlayer* player) const
{
	float power = 1.0f;
	if (player != NULL)
	{
		for (uint32_t tribe = 0; tribe < TRIBE_TYPE_LAST; ++tribe)
		{
			if (UsesTribalPower[tribe])
			{
				power *= player->TribalPower[tribe];
			}
		}
		CLAMP(power, 0.0f, 100.0f);
		power = max(power, 0.5f);
	}
	return power;
}

TRIBE_TYPE GMagicEffectInfo::GetTribalPowerTribe(GPlayer* player) const
{
	if (player != NULL)
	{
		for (uint32_t tribe = 0; tribe < TRIBE_TYPE_LAST; ++tribe)
		{
			if (UsesTribalPower[tribe] && player->TribalPower[tribe] > 1.0f)
			{
				return static_cast<TRIBE_TYPE>(tribe);
			}
		}
	}
	return TRIBE_TYPE_NONE;
}

GMagicEffectInfo* GMagicInfo::GetEffectInfo() const
{
	return &GMagicEffectInfo::GetInfo()[GetMagicType()];
}

const GMagicCreatureSpellInfo* GMagicInfo::AsMagicCreatureSpellInfo() const
{
	return NULL;
}

GMagicCreatureSpellInfo* GMagicInfo::AsMagicCreatureSpellInfo()
{
	return NULL;
}

float GMagicInfo::GetTimerWhenPlayerCasting() const
{
	return GetMagicEffectInfo()->TimerWhenPlayerCasting;
}

float GMagicInfo::GetTimerWhenCreatureCasting() const
{
	return GetMagicEffectInfo()->TimerWhenCreatureCasting;
}

float GMagicInfo::GetTimerWhenOneShot() const
{
	return GetMagicEffectInfo()->TimerWhenOneShot;
}

float GMagicInfo::GetTimerWhenComputerPlayerCasting() const
{
	return GetMagicEffectInfo()->TimerWhenComputerPlayerCasting;
}

bool GMagicInfo::IsCreatureCastsFromAbove() const
{
	return CreatureCastsFromAbove == true;
}

MESH_LIST GMagicInfo::GetSpellSeedMesh() const
{
	return GetSpellSeedInfo()->Mesh;
}

float GMagicInfo::GetCreateCost() const
{
	return GetMagicEffectInfo()->CostToCreate;
}

bool GMagicInfo::IsMaintainedSpell() const
{
	switch (MagicType)
	{
	case MAGIC_TYPE_FOREST:
	case MAGIC_TYPE_SHIELD:
	case MAGIC_TYPE_PHYSICAL_SHIELD:
		return true;
	}
	return false;
}

float GMagicInfo::GetChantsRequiredToCreate() const
{
	return GetMagicEffectInfo()->CostToCreate;
}

float GMagicInfo::GetAggressiveRangeFactor(float distance) const
{
	const GMagicEffectInfo* effect = GetMagicEffectInfo();
	return distance >= effect->AggressiveRangeMin && distance <= effect->AggressiveRangeMax ? 1.0f : 0.0f;
}
