#include "MobileStatic.h"
#include "MobileStaticInfo.h"
#include "AnimatedStatic.h"
#include "AnimatedStaticInfo.h"
#include "Artifact.h"
#include "Bonfire.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Landscape.h"  /* For GLandscape */
#include "PhysicsObject.h"
#include "Player.h"
#include "Rock.h"
#include "Script.h" /* For SCRIPT_FEATURE_COMMANDS_CREATE_MOBILE_STATIC */
#include "Setup.h"  /* For class GSetup */
#include <Lionhead/LH3DLib/development/LH3DJustFootPrint.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObjectInline.h>
#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

GMobileStaticInfo GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_LAST];

GBaseOnly*    GBaseOnly::AllBases = NULL;
Game3DObject* GBaseOnly::BaseObject = NULL;

bool32_t MobileStatic::Load(GameOSFile& file)
{
	if (MultiMapFixed::Load(file))
	{
		file.ReadPtr((GameThing**)&Parent);
		file.ReadIt(XAngle);
		file.ReadIt(ZAngle);
		return true;
	}
	return false;
}

bool32_t MobileStatic::Save(GameOSFile& file)
{
	if (MultiMapFixed::Save(file))
	{
		file.WritePtr(Parent);
		file.WriteIt(XAngle);
		file.WriteIt(ZAngle);
		return true;
	}
	return false;
}

MobileStatic::MobileStatic(const MapCoords& coords, const GMobileStaticInfo* info, Object* parent, float y_angle,
                           float scale)
	: MultiMapFixed(coords, info, y_angle, scale, 0.0f, 0)
{
	Parent = parent;
}

MobileStatic::~MobileStatic() {}

void MobileStatic::ToBeDeleted(bool32_t delete_now)
{
	MultiMapFixed::ToBeDeleted(delete_now);
}

MobileStatic* MobileStatic::Create(const MapCoords& coords, const GMobileStaticInfo* info, Object* parent,
                                   GPlayer* player, float y_angle, float scale)
{
	MobileStatic* object;
	if (info == &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_BONFIRE])
	{
		object = Bonfire::Create(coords, 100.0f, y_angle, scale);
	}
	else
	{
		if (info->BaseOnlyType == MOBILE_STATIC_INFO_ROCK)
		{
			object = NEW(88) Rock(coords, info, parent, player, y_angle, scale);
		}
		else if (info == &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_SINGING_STONE_BASE])
		{
			object = NULL;
		}
		else
		{
			object = NEW(97) MobileStatic(coords, info, parent, y_angle, scale);
		}
		if (object != NULL)
		{
			object->CallVirtualFunctionsForCreation(coords);
		}
	}
	return object;
}

MobileStatic* MobileStatic::Create(const MapCoords& coords, const GMobileStaticInfo* info, Object* parent,
                                   GPlayer* player, float x_angle, float y_angle, float z_angle, float scale)
{
	Object* object = NULL;
#ifdef VERSION_BW1WCI
	if (info->BaseOnlyType == MOBILE_STATIC_INFO_SINGING_STONE_BASE)
	{
		object = GBaseOnly::Create(coords, info, y_angle, 1.0f);
	}
#else
	if (info == &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_SINGING_STONE_BASE])
	{
		object = GBaseOnly::Create(coords, info);
	}
#endif
	else if (info != &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_STREET_LANTERN])
	{
		object = Create(coords, info, parent, player, y_angle, scale);
	}
	if (object)
	{
		object->SetXYZAnglesAndScale(x_angle, y_angle, z_angle, scale);
	}
	return (MobileStatic*)object;
}

GPlayer* MobileStatic::GetPlayer()
{
	if (Parent != NULL)
	{
		return Parent->GetPlayer();
	}
	return GGame::g_game->GetNeutralPlayer();
}

uint32_t MobileStatic::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	char text[200];
	char coordText[100];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords relative = (coords != NULL) ? (Pos - *coords) : Pos;
		if (Parent == NULL)
		{
			const GMobileStaticInfo* staticInfo = (const GMobileStaticInfo*)info;
			sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_MOBILE_STATIC),
			        relative.ConvertToText(coordText), staticInfo - GMobileStaticInfo::Infos, relative.Altitude(),
			        GetXAngle(), GetYAngle(), GetZAngle(), GetScale());
			GSetup::WriteToFile(this, file, text, strlen(text));
			if (IsTownArtifact() && GetTownArtifact() != NULL)
			{
				static_cast<TownArtifact*>(GetTownArtifact())->SaveObject(file, *coords);
			}
			const MapCoords& pos = Pos;
			for (MobileStatic* other = dynamic_cast<MobileStatic*>(pos.FindType(OBJECT_TYPE_MOBILE_STATIC, NULL));
			     other != NULL; other = dynamic_cast<MobileStatic*>(pos.FindType(OBJECT_TYPE_MOBILE_STATIC, other)))
			{
				if (pos.WholeX() == other->Pos.WholeX() && pos.WholeZ() == other->Pos.WholeZ() &&
				    pos.Altitude() == other->Pos.Altitude() && other != this && info == other->info)
				{
					other->CheckAndSetSaved();
				}
			}
			saved = CheckAndSetSaved();
		}
		else
		{
			saved = false;
		}
	}
	return saved;
}

void MobileStatic::AddToRoutePlan(RPHolder* holder, Creature* creature, bool32_t update,
                                  void(__cdecl* add_function)(int, Point2D, float, int))
{
	if (IsFence())
	{
		Object::AddToRoutePlan(holder, creature, update, add_function);
		return;
	}
	SimpleAddToRoutePlan(holder, creature, update, add_function);
}

uint32_t MobileStatic::GetCreatureBeliefType()
{
	return IsRock() ? CREATURE_BELIEF_TYPE_ROCK : CREATURE_BELIEF_TYPE_MOBILE_OBJECT;
}

uint32_t MobileStatic::ApplyThisToMapCoord(GInterfaceStatus* status, const MapCoords& coords,
                                           GestureSystemPacketData* data)
{
	if (IsFence())
	{
		Object* site = Pos.IsWithinBuilingSite();
		if (site != NULL && site->IsResourceStore(GetResourceType()) && site->DeleteObjectAndTakeResource(this, status))
		{
			return GAME_RETURNS_RESOURCE_TAKEN;
		}
	}
	ThrowObjectFromHand(status, false);
	return GAME_RETURNS_REMOVE_FROM_HAND;
}

uint32_t MobileStatic::ValidToApplyThisToObject(GInterfaceStatus* status, Object* object)
{
	if (((const GMobileStaticInfo*)info)->BaseOnlyType == MOBILE_STATIC_INFO_GATE_TOTEM_APE)
	{
		AnimatedStatic* animatedStatic = dynamic_cast<AnimatedStatic*>(object);
		if (animatedStatic != NULL && (const GAnimatedStaticInfo*)animatedStatic->info - GAnimatedStaticInfo::Infos ==
		                                  ANIMATED_STATIC_INFO_GATE_STONE_PLINTH)
		{
			return true;
		}
		return false;
	}
	if (IsFence() && object != NULL && object->IsResourceStore(RESOURCE_TYPE_WOOD))
	{
		return true;
	}
	return false;
}

uint32_t MobileStatic::ApplyThisToObject(GInterfaceStatus* status, Object* object, GestureSystemPacketData* data)
{
	if (((const GMobileStaticInfo*)info)->BaseOnlyType == MOBILE_STATIC_INFO_GATE_TOTEM_APE)
	{
		AnimatedStatic* animatedStatic = dynamic_cast<AnimatedStatic*>(object);
		if (animatedStatic != NULL)
		{
			animatedStatic->AddGateStone(info->GetMesh());
			GoolooGooloo(this);
			ToBeDeleted(false);
			return GAME_RETURNS_RESOURCE_TAKEN;
		}
		return GAME_RETURNS_NONE;
	}
	if (IsFence() && object != NULL && object->IsResourceStore(RESOURCE_TYPE_WOOD) &&
	    (Flags & GAME_THING_WITH_POS_FLAG_INDESTRUCTIBLE) == 0 && object->DeleteObjectAndTakeResource(this, status))
	{
		return GAME_RETURNS_RESOURCE_TAKEN;
	}
	return GAME_RETURNS_NONE;
}

void MobileStatic::SetXYZAngles(float x_angle, float y_angle, float z_angle)
{
	bool32_t inMap = IsObjectInMap();
	if (inMap)
	{
		RemoveMapObject();
	}
	XAngle = x_angle;
	SetYJustAngle(y_angle);
	ZAngle = z_angle;
	if (Game3dObject != NULL)
	{
		Game3dObject->SetPosition(Pos, x_angle, y_angle, z_angle, GetScale());
	}
	if (inMap)
	{
		InsertMapObject();
	}
}

void MobileStatic::SetXYZAnglesAndScale(float x_angle, float y_angle, float z_angle, float scale)
{
	bool32_t inMap = IsObjectInMap();
	if (inMap)
	{
		RemoveMapObject();
	}
	XAngle = x_angle;
	SetYJustAngle(y_angle);
	ZAngle = z_angle;
	SetJustScale(scale);
	if (Game3dObject != NULL)
	{
		Game3dObject->SetPosition(Pos, x_angle, y_angle, z_angle, scale);
	}
	if (inMap)
	{
		InsertMapObject();
	}
}

void MobileStatic::GetWorldMatrix(LHMatrix* matrix)
{
	LHPoint pos;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, pos);
	float scale = GetScale();
	if (scale != 1.0f)
	{
		matrix->SetYXZMatrixOnly(GetYAngle(), GetXAngle(), GetZAngle());
		matrix->PreScale(scale, scale, scale);
		matrix->SetTranslateOnly(pos);
		return;
	}
	matrix->SetYXZMatrixOnly(GetYAngle(), GetXAngle(), GetZAngle());
	matrix->SetTranslateOnly(pos);
}

void MobileStatic::GetBoundingSphere(LHPoint& center, float& radius)
{
	float halfHeight = GetHeight() * 0.5f;
	float halfRadius = Get2DRadius() * 0.5f;
	radius = (float)sqrt(halfRadius * halfRadius + halfHeight * halfHeight);
	const MapCoords& pos = Pos;
	GLandscape::ConvertMapCoordToLandscapePoint(pos, center);
	center.y = center.y + halfHeight;
}

void MobileStatic::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage)
{
	if (IsFence() && (Flags & GAME_THING_WITH_POS_FLAG_INDESTRUCTIBLE) == 0)
	{
		Object* hitter = physics_object->GetGameObjectWhoHitMe();
		if (hitter != NULL && hitter->IsResourceStore(RESOURCE_TYPE_WOOD))
		{
			hitter->DeleteObjectAndTakeResource(this, physics_object->status);
		}
	}
}

bool32_t MobileStatic::CreatureMustAvoid(Creature* creature)
{
	return Object::CreatureMustAvoid(creature);
}

#ifdef VERSION_BW1WCI
bool32_t MobileStatic::IsToy(Creature* creature)
{
	switch (((const GMobileStaticInfo*)info)->BaseOnlyType)
	{
	case MOBILE_STATIC_INFO_TOY_BALL:
	case MOBILE_STATIC_INFO_TOY_CUDDLY:
	case MOBILE_STATIC_INFO_TOY_DIE:
	case MOBILE_STATIC_INFO_TOY_SKITTLE:
	case MOBILE_STATIC_INFO_TOY_BOWLING_BALL:
	case MOBILE_STATIC_INFO_SOFT_BALL:
		return true;
	}
	return false;
}

bool32_t MobileStatic::IsToyBall(Creature* creature)
{
	switch (((const GMobileStaticInfo*)info)->BaseOnlyType)
	{
	case MOBILE_STATIC_INFO_TOY_BALL:
	case MOBILE_STATIC_INFO_TOY_BOWLING_BALL:
	case MOBILE_STATIC_INFO_SOFT_BALL:
		return true;
	}
	return false;
}
#else
bool32_t MobileStatic::IsToy(Creature* creature)
{
	MESH_LIST mesh = info->GetMesh();
	return mesh >= MSH_O_TOY_BALL && mesh <= MSH_O_TOY_SKITTLE;
}

bool32_t MobileStatic::IsToyBall(Creature* creature)
{
	return info->GetMesh() == MSH_O_TOY_BALL;
}
#endif

bool32_t MobileStatic::IsToyDie(Creature* creature)
{
	return info->GetMesh() == MSH_O_TOY_DIE;
}

bool32_t MobileStatic::IsToyCuddly(Creature* creature)
{
	return info->GetMesh() == MSH_O_TOY_CUDDLY;
}

#ifdef VERSION_BW1WCI
bool MobileStatic::InteractsWithPhysicsObjects()
{
	switch ((const GMobileStaticInfo*)info - GMobileStaticInfo::Infos)
	{
	case MOBILE_STATIC_INFO_ROCK:
	case MOBILE_STATIC_INFO_SINGING_STONE_1:
	case MOBILE_STATIC_INFO_IDOL:
	case MOBILE_STATIC_INFO_WEEPING_STONE:
	case MOBILE_STATIC_INFO_WEEPING_STONE_REWARD:
	case MOBILE_STATIC_INFO_GATE_TOTEM_APE:
	case MOBILE_STATIC_INFO_GATE_TOTEM_BLANK:
	case MOBILE_STATIC_INFO_GATE_TOTEM_COW:
	case MOBILE_STATIC_INFO_GATE_TOTEM_TIGER:
	case MOBILE_STATIC_INFO_TOY_BALL:
	case MOBILE_STATIC_INFO_TOY_CUDDLY:
	case MOBILE_STATIC_INFO_TOY_DIE:
	case MOBILE_STATIC_INFO_TOY_SKITTLE:
	case MOBILE_STATIC_INFO_TOY_BOWLING_BALL:
	case MOBILE_STATIC_INFO_MARBLE1:
	case MOBILE_STATIC_INFO_MARBLE2:
	case MOBILE_STATIC_INFO_MARBLE3:
	case MOBILE_STATIC_INFO_MARBLE4:
	case MOBILE_STATIC_INFO_MARBLE5:
	case MOBILE_STATIC_INFO_MARBLE6:
	case MOBILE_STATIC_INFO_MARBLE7:
	case MOBILE_STATIC_INFO_MARBLE8:
	case MOBILE_STATIC_INFO_MARBLE9:
	case MOBILE_STATIC_INFO_MARBLE10:
	case MOBILE_STATIC_INFO_MARBLE11:
	case MOBILE_STATIC_INFO_MARBLE12:
	case MOBILE_STATIC_INFO_EGG:
	case MOBILE_STATIC_INFO_SOFT_BALL:
		return true;
	default:
		if (IsFence())
		{
			return true;
		}
		return MultiMapFixed::InteractsWithPhysicsObjects();
	}
}
#else
bool MobileStatic::InteractsWithPhysicsObjects()
{
	if (IsToy(NULL) || IsOlmechead() || IsFence() || IsSingingStone() ||
	    ((const GMobileStaticInfo*)info)->BaseOnlyType == MOBILE_STATIC_INFO_ROCK ||
	    ((const GMobileStaticInfo*)info)->BaseOnlyType == MOBILE_STATIC_INFO_IDOL)
	{
		return true;
	}
	return MultiMapFixed::InteractsWithPhysicsObjects();
}
#endif

bool32_t MobileStatic::IsFence()
{
	MESH_LIST mesh = info->GetMesh();
	return mesh == MSH_B_AMCN_FENCE || (mesh > MSH_B_CELT_CRECHE && mesh <= MSH_B_CELT_FENCE_TALL);
}

bool32_t MobileStatic::IsOlmechead()
{
	int type = (const GMobileStaticInfo*)info - GMobileStaticInfo::Infos;
	return type == MOBILE_STATIC_INFO_GATE_TOTEM_APE || type == MOBILE_STATIC_INFO_GATE_TOTEM_BLANK ||
	       type == MOBILE_STATIC_INFO_GATE_TOTEM_COW || type == MOBILE_STATIC_INFO_GATE_TOTEM_TIGER ||
	       type == MOBILE_STATIC_INFO_WEEPING_STONE || type == MOBILE_STATIC_INFO_WEEPING_STONE_REWARD;
}

bool32_t MobileStatic::IsSingingStone()
{
	return (const GMobileStaticInfo*)info - GMobileStaticInfo::Infos == MOBILE_STATIC_INFO_SINGING_STONE_1;
}

#ifdef VERSION_BW1WCI
bool32_t MobileStatic::IsEgg()
{
	return (const GMobileStaticInfo*)info - GMobileStaticInfo::Infos == MOBILE_STATIC_INFO_EGG;
}
#endif

HOLD_TYPE MobileStatic::GetHoldType()
{
#ifdef VERSION_BW1WCI
	if (IsOlmechead() || IsSingingStone() || IsEgg())
#else
	if (IsOlmechead() || IsSingingStone())
#endif
	{
		return HOLD_TYPE_SIDE;
	}
	if (IsToy(NULL) && (info->GetMesh() == MSH_O_TOY_CUDDLY || info->GetMesh() == MSH_O_TOY_SKITTLE))
	{
		return HOLD_TYPE_SIDE;
	}
	return HOLD_TYPE_ABOVE;
}

bool MobileStatic::PhysicallyDestroysAbodes()
{
	PHYSICS_CONSTANTS_TYPE type = GetPhysicsConstantsType();
	return type == PHYSICS_CONSTANTS_TYPE_ROCK || type == PHYSICS_CONSTANTS_TYPE_BOWLING_BALL;
}

#ifdef VERSION_BW1WCI
float MobileStatic::GetHoldRadius()
{
	if (IsEgg())
	{
		return Get2DRadius() * 1.5;
	}
	return Object::GetHoldRadius();
}
#endif

float MobileStatic::GetHoldLoweringMultiplier()
{
	if (IsOlmechead())
	{
		return 0.7f;
	}
#ifdef VERSION_BW1WCI
	if (IsEgg())
	{
		return 0.5f;
	}
#endif
	if (IsSingingStone())
	{
		return 0.4f;
	}
	return Object::GetHoldLoweringMultiplier();
}

bool MobileStatic::ChecksVerticesVObjects()
{
	return true;
}

PHYSICS_CONSTANTS_TYPE MobileStatic::GetPhysicsConstantsType()
{
#ifdef VERSION_BW1WCI
	if (IsOlmechead() || IsSingingStone())
	{
		return PHYSICS_CONSTANTS_TYPE_ROCK;
	}
	if (((const GMobileStaticInfo*)info)->BaseOnlyType == MOBILE_STATIC_INFO_ROCK ||
	    ((const GMobileStaticInfo*)info)->BaseOnlyType == MOBILE_STATIC_INFO_WATER_CANNON_AMMO)
	{
		return PHYSICS_CONSTANTS_TYPE_ROCK;
	}
#else
	if (IsOlmechead() || IsSingingStone() || ((const GMobileStaticInfo*)info)->BaseOnlyType == MOBILE_STATIC_INFO_ROCK)
	{
		return PHYSICS_CONSTANTS_TYPE_ROCK;
	}
#endif
	if (IsFence())
	{
		return PHYSICS_CONSTANTS_TYPE_FENCE;
	}
	if (IsToy(NULL))
	{
		switch (info->GetMesh())
		{
		case MSH_O_TOY_BALL:
			return PHYSICS_CONSTANTS_TYPE_TOY_BALL;
		case MSH_O_TOY_DIE:
			return PHYSICS_CONSTANTS_TYPE_TOY_DIE;
		case MSH_O_TOY_CUDDLY:
			return PHYSICS_CONSTANTS_TYPE_TOY_CUDDLY;
		case MSH_O_TOY_BOWLING_BALL:
			return PHYSICS_CONSTANTS_TYPE_BOWLING_BALL;
		case MSH_O_TOY_SKITTLE:
			return PHYSICS_CONSTANTS_TYPE_SKITTLE;
		}
		return PHYSICS_CONSTANTS_TYPE_ROCK;
	}
#ifdef VERSION_BW1WCI
	switch ((const GMobileStaticInfo*)info - GMobileStaticInfo::Infos)
	{
	case MOBILE_STATIC_INFO_TOY_BALL:
		return PHYSICS_CONSTANTS_TYPE_TOY_BALL;
	case MOBILE_STATIC_INFO_TOY_CUDDLY:
		return (PHYSICS_CONSTANTS_TYPE)MSH_O_TOY_CUDDLY;
	case MOBILE_STATIC_INFO_TOY_DIE:
		return PHYSICS_CONSTANTS_TYPE_TOY_DIE;
	case MOBILE_STATIC_INFO_TOY_SKITTLE:
		return PHYSICS_CONSTANTS_TYPE_SKITTLE;
	case MOBILE_STATIC_INFO_TOY_BOWLING_BALL:
		return PHYSICS_CONSTANTS_TYPE_BOWLING_BALL;
	case MOBILE_STATIC_INFO_SOFT_BALL:
		return PHYSICS_CONSTANTS_TYPE_SOCCER_BALL;
	case MOBILE_STATIC_INFO_MARBLE1:
	case MOBILE_STATIC_INFO_MARBLE2:
	case MOBILE_STATIC_INFO_MARBLE3:
	case MOBILE_STATIC_INFO_MARBLE4:
	case MOBILE_STATIC_INFO_MARBLE5:
	case MOBILE_STATIC_INFO_MARBLE6:
	case MOBILE_STATIC_INFO_MARBLE7:
	case MOBILE_STATIC_INFO_MARBLE8:
	case MOBILE_STATIC_INFO_MARBLE9:
	case MOBILE_STATIC_INFO_MARBLE10:
	case MOBILE_STATIC_INFO_MARBLE11:
	case MOBILE_STATIC_INFO_MARBLE12:
		return PHYSICS_CONSTANTS_TYPE_MARBLE;
	}
#endif
	return Object::GetPhysicsConstantsType();
}

bool32_t MobileStatic::CanBecomeAPhysicsObject()
{
	return true;
}

SCRIPT_OBJECT_TYPE MobileStatic::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_MOBILE_STATIC;
}

#ifdef VERSION_BW1WCI
GBaseOnly::GBaseOnly() {}

GBaseOnly::GBaseOnly(const MapCoords& coords, const GObjectInfo* info, float y_angle, float scale)
	: Object(coords, info)
{
	SetYAngle(y_angle);
	SetScale(scale);
	GGame::g_game->GameLists.BaseOnlys.Add(this);
}

GBaseOnly::~GBaseOnly()
{
	GGame::g_game->GameLists.BaseOnlys.Remove(this);
}

GBaseOnly* GBaseOnly::Create(const MapCoords& coords, const GObjectInfo* info, float y_angle, float scale)
{
	GBaseOnly* base = NEW(700) GBaseOnly(coords, info, y_angle, scale);
	base->CallVirtualFunctionsForCreation(coords);
	return base;
}
#else
GBaseOnly* GBaseOnly::Create(const MapCoords& coords, const GObjectInfo* info)
{
	GBaseOnly* base = NEW(583) GBaseOnly(coords, info);
	base->CallVirtualFunctionsForCreation(coords);
	return base;
}
#endif

void GBaseOnly::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	InitialiseIsFixedForMapList();
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		if (BaseObject == NULL)
		{
			BaseObject = Game3DObject::Create(LH3DObject::STATIC);
		}
#ifdef VERSION_BW1WCI
		BaseObject->SetMesh(LH3DMesh::GetPackedMesh(GetInfo()->GetMesh()), NULL, NULL);
		SetPositionOnMap(BaseObject, coords, GetYAngle(), GetScale());
#else
		BaseObject->SetMesh(LH3DMesh::GetPackedMesh(info->GetMesh()), NULL, NULL);
		SetPositionOnMap(BaseObject, coords, 0.0f, 1.0f);
#endif
		FootPrint = LH3DJustFootPrint::Create(BaseObject);
		BaseObject->SetMesh(LH3DMesh::GetPackedMesh(0), NULL, NULL);
		next = AllBases;
		AllBases = this;
	}
}

void GBaseOnly::Release()
{
	if (FootPrint != NULL)
	{
		FootPrint->Release();
		FootPrint = NULL;
	}
	GBaseOnly* previous = NULL;
	GBaseOnly* base = AllBases;
	while (base != this)
	{
		previous = base;
		base = base->next;
	}
	if (previous != NULL)
	{
		previous->next = next;
	}
	else
	{
		AllBases = next;
	}
}

void GBaseOnly::ReleaseAll()
{
	for (GBaseOnly* base = AllBases; base != NULL; base = base->next)
	{
		base->Release();
	}
}

#ifndef VERSION_BW1W100
void GBaseOnly::SetAllInMap(bool32_t in_map)
{
	for (GBaseOnly* base = AllBases; base != NULL; base = base->next)
	{
		if (in_map)
		{
			base->InsertMapObject();
		}
		else
		{
			base->RemoveMapObject();
		}
	}
}
#endif

void GBaseOnly::Draw()
{
	Game3dObject = BaseObject;
	Game3DObject* object = BaseObject;
	LHPoint       position;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, position);
	object->LH3DObject::SetPosition(position, 0.0f, 1.0f);
	BaseObject->AddForDrawing(this);
}

void GBaseOnly::ToBeDeleted(int delete_now)
{
	Release();
	Game3dObject = NULL;
	Object::ToBeDeleted(delete_now);
}

uint32_t GBaseOnly::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	char text[200];
	char coordText[100];

	if (CheckAndSetSaved())
	{
		MapCoords relative = (coords != NULL) ? (Pos - *coords) : Pos;
#ifdef VERSION_BW1WCI
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_BASE_WITH_ANGLE),
		        relative.ConvertToText(coordText), GetInfo() - GMobileStaticInfo::Infos, GetYAngle());
#else
		int infoIndex = info - (const GObjectInfo*)GMobileStaticInfo::Infos;
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_BASE), relative.ConvertToText(coordText),
		        infoIndex);
#endif
		GSetup::WriteToFile(this, file, text, strlen(text));
		return CheckAndSetSaved();
	}
	return false;
}

bool32_t MobileStatic::BlocksTownClearArea() const
{
	return false;
}

RESOURCE_TYPE MobileStatic::GetResourceType()
{
	return IsFence() ? RESOURCE_TYPE_WOOD : RESOURCE_TYPE_NONE;
}

int MobileStatic::GetDefaultResource()
{
	if (IsFence())
	{
		return (int)GetWoodValue();
	}
	return 0;
}

void MobileStatic::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MultiMapFixed::CallVirtualFunctionsForCreation(coords);
	if (Game3dObject != NULL)
	{
		Game3dObject->SetPosition(*(LHPoint*)&Game3dObject->matrix._41, GetXAngle(), GetYAngle(), GetZAngle(),
		                          GetScale());
	}
#ifdef VERSION_BW1WCI
	switch ((const GMobileStaticInfo*)info - GMobileStaticInfo::Infos)
	{
	case MOBILE_STATIC_INFO_MARBLE1:
	case MOBILE_STATIC_INFO_MARBLE2:
	case MOBILE_STATIC_INFO_MARBLE3:
	case MOBILE_STATIC_INFO_MARBLE4:
	case MOBILE_STATIC_INFO_MARBLE5:
	case MOBILE_STATIC_INFO_MARBLE6:
	case MOBILE_STATIC_INFO_MARBLE7:
	case MOBILE_STATIC_INFO_MARBLE8:
	case MOBILE_STATIC_INFO_MARBLE9:
	case MOBILE_STATIC_INFO_MARBLE10:
	case MOBILE_STATIC_INFO_MARBLE11:
	case MOBILE_STATIC_INFO_MARBLE12:
		Game3dObject->EnvMap = LH3DObject::ENV_MAP_TYPE_DEFAULT;
		break;
	}
#endif
}
