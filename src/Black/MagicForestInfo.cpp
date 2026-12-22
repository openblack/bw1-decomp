#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string> /* For the std::ctype<unsigned short>::id guard */
#endif
#include "MagicForestInfo.h"

#include "Object.h"
#include "SpellForest.h"
#include "Utils.h"

// BW1W120 00d37d08
static float unused[2] = {0};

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
