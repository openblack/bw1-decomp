#include "GameTimeConstants.h"
#include "Scaffold.h"
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */
#include "PhysicsConstantsType.h" /* For enum PHYSICS_CONSTANTS_TYPE */
#include "PlannedAbode.h"         /* For PlannedAbode */
#include "ScaffoldInfo.h"         /* For GScaffoldInfo */
#include "AbodeInfo.h"            /* For GAbodeInfo */
#include "BuildingSite.h"         /* For BuildingSite */
#include "Game.h"                 /* For GGame */
#include "Game3DObject.h"         /* For Game3DObject */
#include "PhysicsObject.h"        /* For PhysicsObject */

#define SCAFFOLD_MIN_SCALE       0.5f
#define SCAFFOLD_SCALE_PER_VALUE 0.2f

void Scaffold::SetToZero()
{
	building_site = NULL;
	Planned = NULL;
	SecondPlanned = NULL;
	HandObject = NULL;
	FadeTime = 0;
	field_0x7c = 0;
	HandAngle = 0.0f;
	HandScale = 0.0f;
	Appearing = 0;
	field_0x88_1 = 0;
	WorkshopPosition = 0;
	field_0x88_8 = 0;
	HandAngleSet = 0;
	BuildOnLanding = 0;
	DestroyWhenFinished = 0;
	field_0x88_c = 0;
	town = NULL;
	BuildingType = ABODE_NUMBER_INVALID;
	PlacedGameTurn = 0;
}

void Scaffold::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MobileObject::CallVirtualFunctionsForCreation(coords);
	if (!(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
		HandObject = Game3DObject::Create(LH3DObject::MORPHABLE);
}

void Scaffold::ForceBuildBuilding(GPlayer* player)
{
	if (BuildBuilding(player, true))
	{
		SetPhantomMeshAndPosition();
		PlacedGameTurn = GGame::g_game->GetGameTurn();
	}
}

void Scaffold::SwapPlannedAbodes()
{
	PlannedAbode* first = Planned;
	SetPlannedAbode(SecondPlanned);
	SecondPlanned = first;
}

uint32_t Scaffold::GetOverwriteDropToolTip()
{
	if (IsPlannedValid(PLANNED_TYPE_0) == true)
		return Planned->GetInfo()->ToolTipsForBuild;
	return HELP_TEXT_TOOLTIP_126;
}

int Scaffold::GetScaffoldValue()
{
	return (int)((GetScale() - SCAFFOLD_MIN_SCALE) / SCAFFOLD_SCALE_PER_VALUE + 0.5f);
}

void Scaffold::SetScaffoldValue(uint32_t value)
{
	SetScale((float)value * SCAFFOLD_SCALE_PER_VALUE + SCAFFOLD_MIN_SCALE);
}

uint32_t Scaffold::InterfaceValidToTap(GInterfaceStatus* status)
{
	if ((uint32_t)GetScaffoldValue() > 1 && !(GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) &&
	    (IsAvailableToBeBuiltWith() || OnlyRecentlyPlaced()) && BuildingType == ABODE_NUMBER_INVALID)
		return true;
	return false;
}

PhysicsInitialisation Scaffold::InitialisePhysics(const LHPoint& velocity, const LHPoint& angular_velocity,
                                                  Object* thrower, bool create_physics, GInterfaceStatus* status)
{
	PhysicsInitialisation result =
		Object::InitialisePhysics(velocity, angular_velocity, thrower, create_physics, status);
	if (result.Physics != NULL && object.Get() != NULL)
		object->ScaffoldMoved(this);
	return result;
}

PhysicsObject* Scaffold::InitialisePhysicsFromHand(LHPoint& velocity, LHPoint& angular_velocity,
                                                   GInterfaceStatus* status, Object* thrower, bool32_t dont_replant)
{
	if (DestroyWhenFinished)
		DestroyThingsInWay();
	PhysicsObject* physics =
		Object::InitialisePhysicsFromHand(velocity, angular_velocity, status, thrower, dont_replant);
	if (physics != NULL)
		BuildOnLanding = (physics->Flags & PHYSICS_OBJECT_FLAG_LANDED) && !dont_replant;
	return physics;
}

SCRIPT_OBJECT_TYPE Scaffold::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_SCAFFOLD;
}

PHYSICS_CONSTANTS_TYPE Scaffold::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_MOVABLE_SCAFFOLD;
}

bool32_t Scaffold::IsAvailableToBeBuiltWith()
{
	return building_site == NULL;
}

void Scaffold::ReactToPhysicsImpact(PhysicsObject* param_1, bool param_2) {}

uint32_t Scaffold::GetOverwritePickUpToolTip()
{
	return HELP_TEXT_TOOLTIP_SCAFFOLD_VALUE;
}

float Scaffold::GetUpdateOfBoredomValue(Reaction* param_1, GameThingWithPos* param_2)
{
	return -1.0f;
}

void Scaffold::SetCombinedTown(Scaffold* other)
{
	Town* combined = GetCombinedTown(other);
	town = combined;
	other->town = combined;
}

PlannedAbode* Scaffold::GetPlannedAbodeForBuilding(Town* town)
{
	if (IsPlannedValid(PLANNED_TYPE_1))
	{
		SwapPlannedAbodes();
	}
	return Planned;
}

Scaffold::Scaffold(const MapCoords& coords, const GScaffoldInfo* info, Object* parent, float y_angle, float scale)
	: MobileObject(coords, info, parent, y_angle, scale)
{
	SetToZero();
}

Scaffold::~Scaffold() {}

Scaffold* Scaffold::Create(const MapCoords& coords, const GScaffoldInfo* info, Town* town, Object* parent,
                           float y_angle, float scale)
{
	Scaffold* scaffold = NEW(66) Scaffold(coords, info, parent, y_angle, scale);
	if (scaffold != NULL)
	{
		scaffold->town = town;
		scaffold->CallVirtualFunctionsForCreation(coords);
		scaffold->SetPlannedAbode(PlannedAbode::CreateNoInit(coords, NULL, NULL, 0.0f, 1.0f));
		scaffold->SecondPlanned = PlannedAbode::CreateNoInit(coords, NULL, NULL, 0.0f, 1.0f);
	}
	return scaffold;
}

uint32_t Scaffold::ThrowObjectFromHand(GInterfaceStatus* status, bool32_t dont_replant)
{
	return Object::ThrowObjectFromHand(status, dont_replant);
}

bool32_t Scaffold::IsResourceStore(RESOURCE_TYPE type)
{
	return type == RESOURCE_TYPE_WOOD && !IsAvailableToBeBuiltWith();
}
