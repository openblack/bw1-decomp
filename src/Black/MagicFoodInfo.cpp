#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string> /* For the std::ctype<unsigned short>::id guard */
#endif
#include "MagicResourceInfo.h"
#include "MagicWaterInfo.h"
#include "Object.h"
#include "SpellResource.h"
#include "SpellWater.h"

static const float WaterSplashScale = 2.0f;
static const float PoweredWaterSplashScale = 4.0f;
static const float WaterConeRadius = 6.0f;
static const float PoweredWaterConeRadius = 12.0f;
static const float WaterRippleInterval = 0.1f;

#ifndef VERSION_BW1W120
static float unused[3];
#endif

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

float GMagicWaterInfo::GetSplashScale() const
{
	switch (MagicType)
	{
	case MAGIC_TYPE_WATER:
		return WaterSplashScale;
	case MAGIC_TYPE_WATER_PU_ONE:
		return PoweredWaterSplashScale;
	default:
		return 1.0f;
	}
}

float GMagicWaterInfo::GetConeRadius() const
{
	switch (MagicType)
	{
	case MAGIC_TYPE_WATER:
		return WaterConeRadius;
	case MAGIC_TYPE_WATER_PU_ONE:
		return PoweredWaterConeRadius;
	default:
		return 1.0f;
	}
}

float GMagicWaterInfo::GetRippleEvery() const
{
	return WaterRippleInterval;
}
