#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "MagicForestInfo.h"

#include "Object.h"
#include "SpellForest.h"
#include "Utils.h"

#ifndef VERSION_BW1W120
// fabricated: an unreferenced 8-byte .bss slot after PI_OVER_2. Nothing names it; this name
// hashes after "_PI_OVER_2".
static float unused[2];
#endif

Spell* GMagicForestInfo::AllocSpell(GameThing* caster) const
{
	return NEW(14) SpellForest(MagicType, caster);
}

bool32_t GMagicForestInfo::IsClearForForestSpell(const MapCoords& coords)
{
	for (Object* abode = coords.FindType(OBJECT_TYPE_ABODE, NULL); abode != NULL;
	     abode = coords.FindType(OBJECT_TYPE_ABODE, abode))
	{
		MapCoords centre;
		centre.Clear();
		abode->GetDefaultFireCentrePos(&centre);
		float distance = GUtils::GetDistanceInMetres(coords, centre);
		if (abode->Get2DRadius() > distance)
			return false;
	}
	return true;
}

bool32_t GMagicForestInfo::CanCast(const MapCoords& coords, GameThing* caster) const
{
	return coords.InBounds() && coords.IsLand() && IsClearForForestSpell(coords) &&
	       SpellForest::ValidPlaceForTree(coords);
}
