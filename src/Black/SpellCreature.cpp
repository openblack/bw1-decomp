#include "GameTimeConstants.h"
#include "SpellCreature.h"

#include "ColourConstants.h" /* For White */
#include "ControlHand.h"     /* For class CHand */
#include "Creature.h"        /* For class Creature */
#include "Game.h"            /* For class GGame */
#include "GameOSFile.h"      /* For class GameOSFile */
#include "HandStateGrain.h"  /* For class HandStateGrain */
#include "Interface.h"       /* For class GInterface */
#include "InterfaceStatus.h" /* For class GInterfaceStatus */
#include "MagicCreatureSpellInfo.h"
#include "SpellSeed.h" /* For class SpellSeed */

static int Unused = 0;

const float HandPourTime = 4.0f;

SpellCreature::SpellCreature()
{
	SetToZero();
}

SpellCreature::SpellCreature(MAGIC_TYPE type, GameThing* caster) : Spell(type, caster)
{
	SetToZero();
}

void SpellCreature::SetToZero()
{
	HandPourStarted = false;
}

Creature* SpellCreature::GetCreatureCastOn()
{
	return CreatureCastOn.Get();
}

bool32_t SpellCreature::InitWithObject(GameThing* caster, Object* object, SpellCastData* cast_data,
                                       const PSysProcessInfo& process_info)
{
	CreatureCastOn = dynamic_cast<Creature*>(object);
	if (Spell::InitWithObject(caster, object, cast_data, process_info) == true && CreatureCastOn.Get() != NULL)
	{
		const GMagicCreatureSpellInfo* info = GetMagicInfo();
		if (TimeRemaining > 0.0f)
		{
			TimeRemaining = GetTribalPower() * GetMaxDuration();
		}
		CreatureCastOn->TryReceiveSpell(info->SpellType, this, GetMaxDuration());
		TimeRemaining = -1.0f;
		return true;
	}
	return false;
}

uint32_t SpellCreature::Process()
{
	uint32_t result = Spell::Process();
	if (CreatureCastOn.Get() != NULL)
	{
		if (CreatureCastOn->IsAvailable() != true)
		{
			CreatureCastOn = NULL;
			CloseDown();
		}
		if (CreatureCastOn.Get() != NULL && !ClosedDown)
		{
			MiniMapActivitySet(CreatureCastOn->Pos, SPELL_MINI_MAP_ACTIVITY_MAX);
		}
	}
	PossiblyStartHandPour();
	return result;
}

void SpellCreature::PossiblyStartHandPour()
{
	if (!HandPourStarted && CreatureCastOn.Get() != NULL && SpellSeedLink.Get() != NULL &&
	    NetUnsafeIsMyInterfaceCasting() == true &&
	    GGame::g_game->MyInterface()->GetRenderHand()->HeldObject == SpellSeedLink.Get())
	{
		HandPourStarted = true;
		float height = CreatureCastOn->GetHeight() * 0.4f;
		HandStateGrain::StartTimedPour(CreatureCastOn.Get(), HandPourTime, height, 1.0f, POUR_TYPE_ONCE);
	}
}

uint32_t SpellCreature::ProcessSpellSeed()
{
	if (SpellSeedLink.Get() != NULL && Age > HandPourTime)
	{
		GInterfaceStatus* status = GetInterfaceStatus();
		GInterface*       gameInterface = status->GetInterface();
		SpellSeed*        seed = status->GetSpellSeedInMagicHand();
		if (seed == SpellSeedLink.Get())
		{
			gameInterface->ApplyChangesToHand(GAME_RETURNS_REMOVE_FROM_HAND, seed, NULL);
		}
	}
	return Spell::ProcessSpellSeed();
}

void SpellCreature::CloseDown()
{
	Spell::CoreCloseDown();
}

const GMagicCreatureSpellInfo* SpellCreature::GetMagicInfo() const
{
	return static_cast<const GMagicCreatureSpellInfo*>(GMagicInfo::Infos[magic_type]);
}

float SpellCreature::GetMaxDirnChangeWhenCtrCasting()
{
	return GetMagicInfo()->MaxDirnChangeWhenCtrCasting;
}

bool32_t SpellCreature::Load(GameOSFile& file)
{
	if (Spell::Load(file))
	{
		file.ReadPtr((GameThing**)&CreatureCastOn);
		file.ReadIt(HandPourStarted);
		return true;
	}
	return false;
}

bool32_t SpellCreature::Save(GameOSFile& file)
{
	if (Spell::Save(file))
	{
		file.WritePtr((GameThing*)CreatureCastOn.Get());
		file.WriteIt(HandPourStarted);
		return true;
	}
	return false;
}
