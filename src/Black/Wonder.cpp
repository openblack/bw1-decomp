#include "GameTimeConstants.h"
#include "Wonder.h"
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */
#include "AbodeInfo.h"
#include "Game3DObject.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Player.h"
#include "TribeInfo.h"
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 7)
#endif

Wonder::Wonder(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale, float food,
               int wood)
	: Abode(coords, info, town, y_angle, scale, food, wood)
{
	SetToZero();
}

void Wonder::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	Abode::ToBeDeleted(delete_now);
}

void Wonder::DeleteDependancys()
{
	RemoveFromPlayer();
	Abode::DeleteDependancys();
}

#ifdef VERSION_BW1WCI
uint32_t Wonder::GetOverwriteTapToolTip()
{
	return HELP_TEXT_TOOLTIP_147;
}
#endif

Wonder* Wonder::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                       float food, int wood)
{
	Wonder* wonder = NEW(37) Wonder(coords, info, town, y_angle, scale, food, wood);
	if (wonder != NULL)
	{
		wonder->SetPower(scale);
		wonder->CallVirtualFunctionsForCreation(coords);
		if (wonder->IsBuilt())
		{
			wonder->AddToPlayer();
		}
	}
	return wonder;
}

void Wonder::fn_00778F10(int param_1) {}

void Wonder::MakeFunctional()
{
	Abode::MakeFunctional();
}

bool32_t Wonder::Built()
{
	bool32_t built = Abode::Built();
	AddToPlayer();
	return built;
}

void Wonder::RemoveFromPlayer()
{
	if (GetPlayer() != NULL)
	{
		GTribeInfo* tribe = GetTribe();
		if (tribe != NULL && IsBuilt())
		{
			GetPlayer()->MaxTribalPower[tribe->GetTribeType()] -= GetPower();
		}
	}
}

void Wonder::AddToPlayer()
{
	if (GetPlayer() != NULL)
	{
		GTribeInfo* tribe = GetTribe();
		if (tribe != NULL && IsBuilt())
		{
			GetPlayer()->MaxTribalPower[tribe->GetTribeType()] += GetPower();
		}
	}
}

float Wonder::GetPower()
{
	return Power;
}

GTribeInfo* Wonder::GetTribe()
{
	return &GTribeInfo::GetInfo()[GetInfo()->tribe_type];
}

void Wonder::SetToZero()
{
	Power = 0.0f;
}

void Wonder::SetPower(float power)
{
	Power = power;
}

bool32_t Wonder::Save(GameOSFile& file)
{
	if (Abode::Save(file))
	{
		file.WriteIt(Power);
		return true;
	}
	return false;
}

bool32_t Wonder::Load(GameOSFile& file)
{
	if (Abode::Load(file))
	{
		file.ReadIt(Power);
		return true;
	}
	return false;
}

void Wonder::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Abode::CallVirtualFunctionsForCreation(Pos);
	if (Game3dObject->IsStaticMorphable())
	{
		Game3dObject->UpdateMelting();
	}
}

LH3DObject::ObjectType Wonder::Get3DType()
{
	switch (GetInfo()->tribe_type)
	{
	case TRIBE_TYPE_AFRICAN:
	case TRIBE_TYPE_AZTEC:
	case TRIBE_TYPE_EGYPTIAN:
	case TRIBE_TYPE_GREEK:
		return LH3DObject::STATIC;
	case TRIBE_TYPE_CELTIC:
	case TRIBE_TYPE_JAPANESE:
	case TRIBE_TYPE_INDIAN:
	case TRIBE_TYPE_NORSE:
		return LH3DObject::MORPHABLE;
	}
	return LH3DObject::MORPHABLE;
}

void Wonder::fn_007791D0(PhysicsObject* physics_object)
{
	Abode::ReactToPhysicsImpact(physics_object, false);
}
