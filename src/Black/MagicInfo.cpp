#include "MagicInfo.h"

#include "Game.h" /* For GGame::g_game */
#include "MagicEffectInfo.h"
#include "Object.h"
#include "Spell.h"
#include "SpellSeedInfo.h"

GMagicInfo* GMagicInfo::Infos[MAGIC_TYPE_LAST];

const char* GMagicInfo::GetMagicInfoText() const
{
	return GetMagicEffectInfo()->name;
}

GSpellSeedInfo* GMagicInfo::GetSpellSeedInfo() const
{
	return &GSpellSeedInfo::Infos[SpellSeedType];
}

bool32_t GMagicInfo::CanCast(const MapCoords& coords, GameThing* caster) const
{
	return true;
}

bool32_t GMagicInfo::CanCast(Object* object, GameThing* caster) const
{
	return CanCast(object->Pos, caster);
}

bool32_t GMagicInfo::Cast(const MapCoords& coords, GameThing* creator, SpellCastData* data, Spell** spell,
                          const PSysProcessInfo& info) const
{
	if (creator == NULL)
	{
		creator = GGame::g_game->GetNeutralPlayer();
	}
	bool32_t result = false;
	Spell*   newSpell = AllocSpell(creator);
	if (newSpell != NULL)
	{
		result = newSpell->InitWithPos(creator, coords, data, info);
		if (result != true)
		{
			newSpell->ToBeDeleted(false);
			newSpell = NULL;
		}
	}
	*spell = newSpell;
	return result;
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
	bool32_t result = false;
	Spell*   newSpell = AllocSpell(creator);
	if (newSpell != NULL)
	{
		result = newSpell->InitWithObject(creator, object, data, info);
		if (result != true)
		{
			newSpell->ToBeDeleted(false);
			newSpell = NULL;
		}
	}
	*spell = newSpell;
	return result;
}

GMagicEffectInfo* GMagicInfo::GetMagicEffectInfo() const
{
	return &GMagicEffectInfo::Infos[MagicType];
}

const GMagicCreatureSpellInfo* GMagicInfo::AsMagicCreatureSpellInfo() const
{
	return NULL;
}

GMagicCreatureSpellInfo* GMagicInfo::AsMagicCreatureSpellInfo()
{
	return NULL;
}

float GMagicInfo::GetTimerWhenCreatureCasting() const
{
	return GetMagicEffectInfo()->TimerWhenCreatureCasting;
}

bool GMagicInfo::IsCreatureCastsFromAbove() const
{
	return CreatureCastsFromAbove == true;
}

float GMagicInfo::GetCreateCost() const
{
	return GetMagicEffectInfo()->CostToCreate;
}

float GMagicInfo::GetChantsRequiredToCreate() const
{
	return GetMagicEffectInfo()->CostToCreate;
}
