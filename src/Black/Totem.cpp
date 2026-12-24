#include "GameTimeConstants.h"
#include "Totem.h"

#include <math.h> /* For fabs */

#include <Lionhead/LH3DLib/development/LH3DMesh.h> /* For struct LH3DMesh */

#include "ColourConstants.h" /* For White */
#include "ControlHand.h"     /* For struct ControlHandUpdateInfo */
#include "Creature.h"        /* For class Creature */
#include "Game.h"            /* For class GGame */
#include "Game3DObject.h"    /* For class Game3DObject */
#include "GameOSFile.h"      /* For class GameOSFile */
#include "InterfaceStatus.h" /* For class GInterfaceStatus */
#include "Player.h"          /* For class GPlayer */
#include "Reaction.h"        /* For class Reaction */

const float TotemMinHeightFraction = 0.35f;

Totem::Totem(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale, float food,
             int wood)
	: Abode(coords, info, town, y_angle, scale, food, wood)
{
	InteractBasePos = Pos;
}

void Totem::Delete()
{
	DeleteDependancys();
	Abode::Delete();
}

void Totem::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	Abode::ToBeDeleted(delete_now);
}

void Totem::DeleteDependancys()
{
	if (GetTown() != NULL && GetTown()->GetTotem() == this)
	{
		GetTown()->SetTotem(NULL);
	}
	Abode::DeleteDependancys();
}

void Totem::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Abode::CallVirtualFunctionsForCreation(coords);
	LH3DMesh* mesh = Game3dObject->GetMesh();
	mesh->flags |= LH3D_MESH_FLAGS_UNKNOWN_15;
}

Totem* Totem::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                     float food, int wood)
{
	Totem* totem = NEW(60) Totem(coords, info, town, y_angle, scale, food, wood);
	if (totem != NULL)
	{
		totem->CallVirtualFunctionsForCreation(coords);
	}
	return totem;
}

bool32_t Totem::ValidForLockedSelectProcess(GInterfaceStatus* status)
{
	if (GetPlayer() == status->GetPlayer() && IsFunctional() && IsBuilt())
	{
		return true;
	}
	return false;
}

bool32_t Totem::NetworkFriendlyStartLockedSelect(GInterfaceStatus* status)
{
	Creature* creature = status->GetPlayer()->creature.Get();
	if (creature != NULL)
	{
		creature->UpdateDesiresAfterObservingPlayerAction(CREATURE_DESIRE_TO_IMPRESS);
	}
	Reaction::CreateReaction(this, REACTION_REACT_TO_HAND_USING_TOTEM, status->GetPlayer(), true);
	return true;
}

bool32_t Totem::NetworkUnfriendlyStartLockedSelect()
{
	InteractPos = Pos;
	return true;
}

bool32_t Totem::NetworkUnfriendlyEndLockedSelect()
{
	GGame::g_game->SetPacket(PACKET_TYPE_MOVE_TOTEM, GetIndexOffset(), InteractPos);
	return true;
}

bool32_t Totem::NetworkFriendlyEndLockedSelect(GInterfaceStatus* status)
{
	return true;
}

bool32_t Totem::NetworkUnfriendlyLockedSelect(ControlHandUpdateInfo* info)
{
	if (Flags & GAME_THING_WITH_POS_FLAG_INTERACTING)
	{
		float height = InteractPos.Altitude() - InteractBasePos.Altitude();
		float range = GetTotemRange();
		height += info->HeightChange;
		CLAMP(height, -range, 0.0f);
		InteractPos.SetAltitude(InteractBasePos.GetAltitude() + height);
	}
	return true;
}

void Totem::InitWorshipPercentageOnTotemHeight()
{
	float altitude = Pos.Altitude();
	float baseAltitude = InteractBasePos.Altitude();
	float range = GetTotemRange();
	float percentage = (range - (float)fabs(altitude - baseAltitude)) / range;
	CLAMP(percentage, 0.0f, 1.0f);
	SetWorshipPercentage(percentage);
}

float Totem::GetTotemHeightOnWorshipPercentage()
{
	float range = GetTotemRange();
	return range * GetWorshipPercentage() - range;
}

void Totem::InitTotemPosFromWorshipPercentage()
{
	float height = GetTotemHeightOnWorshipPercentage();
	Pos.SetAltitude(InteractBasePos.GetAltitude() + height);
}

void Totem::DebugText(int unused) {}

float Totem::GetTotemRange()
{
	float scale = GetScale();
	return scale * Game3dObject->GetMesh()->GetBoundingBox().size.y * (1.0f - TotemMinHeightFraction) * 2.0f;
}

void Totem::MakeFunctional()
{
	Abode::MakeFunctional();
	if (GetTown() != NULL)
	{
		GetTown()->SetTotem(this);
	}
}

bool32_t Totem::Load(GameOSFile& file)
{
	if (Abode::Load(file))
	{
		file.ReadIt(InteractPos);
		file.ReadIt(InteractBasePos);
		return true;
	}
	return false;
}

bool32_t Totem::Save(GameOSFile& file)
{
	if (Abode::Save(file))
	{
		file.WriteIt(InteractPos);
		file.WriteIt(InteractBasePos);
		return true;
	}
	return false;
}
