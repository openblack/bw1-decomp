#include "CellSize.h"
#include "MapCellConstants.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string> /* For the std::ctype<unsigned short>::id guard */
#endif
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include "MagicShieldInfo.h"

#include <math.h>

#include "EffectValues.h"
#include "Living.h"
#include "MagicEffectInfo.h"
#include "MagicHealInfo.h"
#include "MagicStormAndTornadoInfo.h"
#include "Map.h"
#include "MapCoordsMeters.h"
#include "SpellHeal.h"
#include "SpellShield.h"
#include "SpellStormAndTornado.h"
#include "Utils.h"

// BW1W120 00d381f0
static float unused[2] = {0};

Spell* GMagicShieldInfo::AllocSpell(GameThing* caster) const
{
	return NEW(14) SpellShield(GetMagicType(), caster);
}

Spell* GMagicStormAndTornadoInfo::AllocSpell(GameThing* caster) const
{
	return NEW(23) SpellStormAndTornado(GetMagicType(), caster);
}

float GMagicHealInfo::GetRadius() const
{
	return Radius;
}

bool32_t GMagicHealInfo::FindTargets(const MapCoords& pos, Spell* spell) const
{
	float radius = GetRadius();
	int   maxTargets = MaxTargets;
	if (spell != NULL)
	{
		float power = spell->GetTribalPower();
		radius *= power;
		maxTargets = FloatToInt(maxTargets * power);
	}
	int          size = (int)ceil(radius * 2 / MetresPerMapCell);
	MapCoords    coords = pos;
	int          found = 0;
	EffectValues values(GetMagicEffectInfo(), NULL, NULL);
	int          count = size * size;
	long         spiralX = 1;
	long         spiralZ = 1;
	while (count != 0 && found < maxTargets)
	{
		if (coords.InBounds() == true)
		{
			MapCell* cell = coords.ToMap();
			for (Object* object = cell->FirstObjectMobile; object != NULL && found < maxTargets;
			     object = object->GetMapChild(*cell))
			{
				if (GUtils::GetDistanceInMetres(coords, object->Pos) < radius && object->IsAvailable() == true &&
				    object->IsEffectReceiver(&values))
				{
					Living* living = dynamic_cast<Living*>(object);
					if (living != NULL && living->CanBeHealedByHealSpell() == true)
					{
						float dx = coords.MetersX() - object->Pos.MetersX();
						float dz = coords.MetersZ() - object->Pos.MetersZ();
						if (dx * dx + dz * dz < radius * radius)
						{
							found++;
							if (spell != NULL)
							{
								spell->AddTarget(object);
							}
						}
					}
				}
			}
		}
		count--;
		coords += *GUtils::Spiral(spiralX, spiralZ);
	}
	return found != 0;
}

bool32_t GMagicHealInfo::CanCast(const MapCoords& coords, GameThing* caster) const
{
	bool32_t result = false;
	if (GetMagicType() >= MAGIC_TYPE_HEAL && GetMagicType() <= MAGIC_TYPE_HEAL_PU_ONE)
	{
		result = FindTargets(coords, NULL);
	}
	return result;
}

Spell* GMagicHealInfo::AllocSpell(GameThing* caster) const
{
	return NEW(121) SpellHeal(GetMagicType(), caster);
}
