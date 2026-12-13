#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "MagicResourceInfo.h"
#include "MagicWaterInfo.h"
#include "Object.h"
#include "SpellResource.h"
#include "SpellWater.h"

bool32_t GMagicResourceInfo::CanCast(Object* object, GameThing* caster) const
{
	return GMagicObjectInfo::CanCast(object->Pos, caster);
}

Spell* GMagicResourceInfo::AllocSpell(GameThing* caster) const
{
	return NEW(21) SpellResource(MagicType, caster);
}

Spell* GMagicWaterInfo::AllocSpell(GameThing* caster) const
{
	return NEW(29) SpellWater(MagicType, caster);
}
