#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "GameTimeConstants.h"
#include "Scaffold.h"
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */
#include "PhysicsConstantsType.h" /* For enum PHYSICS_CONSTANTS_TYPE */
#include "PlannedAbode.h"         /* For PlannedAbode */
#include "ScaffoldInfo.h"         /* For GScaffoldInfo */
#include "Audio.h"
#include "BuildingSite.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "Global.h"
#include "AbodeInfo.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "MapCoords.h"
#include "ParticleContainer.h"
#include "PhysicsObject.h"
#include "Player.h"
#include "Town.h"
#include "Workshop.h"
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <chlasm/LHSample.h>
#include "Reaction.h"
#include "Utils.h"

#define SCAFFOLD_MIN_SCALE               0.5f
#define SCAFFOLD_SCALE_PER_VALUE         0.2f
#define SCAFFOLD_MAX_FADE_STEP           100
#define SCAFFOLD_APPEAR_FADE_TIME        400
#define SCAFFOLD_NEAR_ABODE_RADIUS       50.0f
#define SCAFFOLD_SOUND_VARIATIONS        4
#define SCAFFOLD_SPOT_VISUAL_TIMER_START 1
#define SCAFFOLD_TOUCHING_RADIUS         15.0f
#define SCAFFOLD_TOUCHING_EPSILON        0.001f
#define SCAFFOLD_PLANNED_DELETE_RANGE    100.0f

GScaffoldInfo::~GScaffoldInfo() {}

GScaffoldInfo GScaffoldInfo::Infos[SCAFFOLD_INFO_LAST];

void Scaffold::ToBeDeleted(bool32_t delete_now)
{
	if (building_site != NULL)
	{
		building_site->RemoveScaffold(this);
		building_site = NULL;
	}
	RemoveFromWorkshop();
	HandObject->Release();
	HandObject = NULL;
	if (Planned != NULL)
		Planned->ToBeDeleted(delete_now);
	if (SecondPlanned != NULL)
		SecondPlanned->ToBeDeleted(delete_now);
	if (building_site != NULL && building_site->GetPercentBuilt() == 0.0f)
		building_site->ToBeDeleted(false);
	MobileObject::ToBeDeleted(delete_now);
}

void Scaffold::SetToZero()
{
	building_site = NULL;
	Planned = NULL;
	SecondPlanned = NULL;
	HandObject = NULL;
	FadeTime = 0;
	HoldingPlayer = NULL;
	HandAngle = 0.0f;
	HandScale = 0.0f;
	Appearing = 0;
	HeldAndChecked = 0;
	SpotVisualTimer = 0;
	WorkshopPosition = 0;
	TownCentrePlanned = 0;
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

uint32_t Scaffold::ProcessInHand()
{
	if (SpotVisualTimer != 0)
		SpotVisualTimer++;
	float spin = HandAngleSet ? 0.0f : ((const GScaffoldInfo*)info)->HandSpinSpeed;
	HandAngle += spin;
	if (HandAngle > TWO_PI)
		HandAngle -= TWO_PI;
	int fadeStep = min(SCAFFOLD_MAX_FADE_STEP, (int)FadeTime);
	FadeTime -= fadeStep;
	if ((int)FadeTime <= 0 && !Appearing)
	{
		SwapPlannedAbodes();
		SetPlannedInvalid(PLANNED_TYPE_NEXT);
		if (IsPlannedValid(PLANNED_TYPE_CURRENT))
		{
			HandScale = Planned->GetScale();
			if (!HandAngleSet)
				HandAngle = Planned->GetAngle();
			Appearing = true;
			FadeTime = SCAFFOLD_APPEAR_FADE_TIME;
		}
	}
	GInterfaceStatus* status = GetInterfaceStatusHoldingThis();
	if (status->CameraTurns > 0)
	{
		if (!IsPlannedValid(PLANNED_TYPE_CURRENT) || !HeldAndChecked)
		{
			bool32_t fits = CheckPosAndUpdatePhantomBuilding(GetTownForBuilding());
			if (!fits && !HeldAndChecked && SpotVisualTimer == 0)
			{
				GParticleContainer::CreateSpotVisual(Pos, SPOT_VISUAL_SPELL_FAIL_CAST, 1.0f, NULL);
				SpotVisualTimer = SCAFFOLD_SPOT_VISUAL_TIMER_START;
			}
			HeldAndChecked = true;
		}
		return true;
	}
	HeldAndChecked = false;
	Town* town = GetTownForBuilding();
	if (town == NULL && IsPlannedValid(PLANNED_TYPE_CURRENT) && TownCentrePlanned)
		return true;
	if (IsPlannedValid(PLANNED_TYPE_CURRENT) && HandObject->GetMesh() != NULL &&
	    Pos.IsSuitableForAbodeBuildFixed(HandObject, HandAngle, HandScale, NULL) && town != NULL &&
	    town->IsScaffoldAwayFromWorkshops(this))
		return true;
	if ((int)FadeTime <= 0)
		UpdatePhantomBuildingPointers();
	return true;
}

Object* Scaffold::EndPhysics(PhysicsObject* physics_object, bool insert_back_into_map)
{
	if (GetPlayer() != NULL && physics_object != NULL)
	{
		GInterfaceStatus* status = physics_object->status;
		GetPlayer()->ConsiderMakingCreatureMimicPlayer(status, DETECTED_PLAYER_ACTION_BUILD_HOUSE, this,
		                                               MAGIC_TYPE_NONE);
	}
	Object* result = Object::EndPhysics(physics_object, insert_back_into_map);
	if (insert_back_into_map)
	{
		bool32_t snapped = false;
		Town*    townForBuilding = GetTownForBuilding();
		if (townForBuilding != NULL)
			snapped = townForBuilding->CheckScaffoldSnapToPoint(this);
		if ((physics_object->Flags & PHYSICS_OBJECT_FLAG_FROM_HAND) && !snapped)
		{
			bool32_t built = false;
			if (BuildOnLanding)
			{
				GPlayer* holdingPlayer = HoldingPlayer;
				built = BuildBuilding(holdingPlayer, DestroyWhenFinished);
			}
			if (built)
				SetPhantomMeshAndPosition();
			else
				GParticleContainer::CreateSpotVisual(Pos, SPOT_VISUAL_SPELL_FAIL_CAST, 1.0f, NULL);
		}
		HoldingPlayer = NULL;
		PlacedGameTurn = GGame::g_game->GetGameTurn();
	}
	BuildOnLanding = false;
	return result;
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

void Scaffold::UpdatePhantomBuildingPointers()
{
	bool32_t firstValid = IsPlannedValid(PLANNED_TYPE_CURRENT);
	bool32_t secondValid = IsPlannedValid(PLANNED_TYPE_NEXT);
	if (firstValid)
	{
		if (secondValid)
		{
			GAbodeInfo* firstInfo = Planned->GetInfo();
			GAbodeInfo* secondInfo = SecondPlanned->GetInfo();
			MESH_LIST   firstMesh = firstInfo->GetMesh();
			MESH_LIST   secondMesh = secondInfo->GetMesh();
			if (firstMesh == secondMesh)
			{
				SwapPlannedAbodes();
				if (Planned->GetInfo()->GetAbodeNumber() == ABODE_NUMBER_WONDER)
					HandScale = Planned->GetScale();
				SetPlannedInvalid(PLANNED_TYPE_NEXT);
				return;
			}
			if (SecondPlanned->GetInfo()->GetAbodeNumber() != ABODE_NUMBER_TOWN_CENTRE)
				TownCentrePlanned = 0;
		}
		else
		{
			TownCentrePlanned = 0;
		}
		if (Appearing)
		{
			Appearing = 0;
			FadeTime = SCAFFOLD_APPEAR_FADE_TIME - FadeTime;
		}
		else if ((int)FadeTime < 1)
		{
			Appearing = 1;
			FadeTime = SCAFFOLD_APPEAR_FADE_TIME;
		}
	}
	else if (secondValid)
	{
		FadeTime = SCAFFOLD_APPEAR_FADE_TIME;
		SwapPlannedAbodes();
		HandScale = Planned->GetScale();
		SetPlannedInvalid(PLANNED_TYPE_NEXT);
		Appearing = 1;
	}
	else
	{
		SwapPlannedAbodes();
		SetPlannedInvalid(PLANNED_TYPE_NEXT);
	}
}

Scaffold* Scaffold::GetTouchingScaffold()
{
	if (HoldingPlayer == NULL)
		return NULL;
	Object* touching = Pos.FindObject(&Object::IsScaffold, SCAFFOLD_TOUCHING_RADIUS, this);
	if (touching != NULL && IsTouching(touching, SCAFFOLD_TOUCHING_EPSILON) && BuildingType == ABODE_NUMBER_INVALID &&
	    ((Scaffold*)touching)->BuildingType == ABODE_NUMBER_INVALID)
	{
		if (IsAvailableToBeBuiltWith() || (OnlyRecentlyPlaced() && building_site->GetPercentBuilt() == 0.0f))
			return (Scaffold*)touching;
	}
	return NULL;
}

bool32_t Scaffold::CheckPosAndUpdatePhantomBuilding(Town* town)
{
	bool32_t result = CheckPosForTownBuild(town);
	UpdatePhantomBuildingPointers();
	return result;
}

bool32_t Scaffold::TryToBuildPlannedBuilding(Town* town, bool32_t destroy_things_in_way)
{
	if (GetPlannedAbodeForBuilding(town) == NULL || !town->IsScaffoldAwayFromWorkshops(this))
		return false;
	float         yAngle = Planned->YAngle;
	GAbodeInfo*   plannedInfo = Planned->GetInfo();
	Game3DObject* preview =
		Game3DObject::Create(Planned->Pos, LH3DObject::STATIC, plannedInfo->GetMesh(), yAngle, Planned->GetScale());
	bool32_t suitable;
	if (destroy_things_in_way)
		suitable = true;
	else
	{
		float plannedYAngle = Planned->YAngle;
		suitable = Pos.IsSuitableForAbodeBuildFixed(preview, plannedYAngle, Planned->GetScale(), NULL);
	}
	preview->Release();
	if (!suitable)
		return false;
	Planned->SetPos(Pos);
	Planned->Init(town);
	BuildingSite* site = town->AddBuildingSiteNoFixedCheck(Planned);
	if (site == NULL)
		return false;
	if (BuildingType == ABODE_NUMBER_INVALID)
		site->GetRootBuilding()->SetShouldNotBeAddedToPlanned(true);
	site->AddScaffold(this);
	HandScale = GetScale();
	if (Planned->GetInfo()->GetAbodeNumber() == ABODE_NUMBER_WONDER)
	{
		MultiMapFixed* root = site->GetRootBuilding();
		root->SetPower(town->GetWonderPower(Pos));
	}
	SetPlannedAbode(NULL);
	SecondPlanned->ToBeDeleted(false);
	SecondPlanned = NULL;
	return true;
}

void Scaffold::DeletePlannedBuildingsUnderMe()
{
	for (GPlayer* player = GGame::g_game->GetNextPlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayer(player))
	{
		for (Town* town = player->towns.head; town != NULL; town = town->next)
		{
			Game3DObject* preview = Game3DObject::Create(LH3DObject::STATIC);
			for (PlannedMultiMapFixed* planned = town->PlannedList.head; planned != NULL;)
			{
				PlannedMultiMapFixed* next = planned->next;
				float                 distance = Pos.GetDistance(planned->Pos);
				distance -= building_site->GetRootBuilding()->Get2DRadius();
				if (distance < SCAFFOLD_PLANNED_DELETE_RANGE)
				{
					MESH_LIST     mesh = planned->info->GetMesh();
					LH3DMeshPack& meshPack = *LH3DMesh::g_pack;
					if (mesh < MSH_DUMMY || mesh >= meshPack.MeshCount)
						mesh = MSH_DUMMY;
					preview->SetMesh(meshPack.Meshes[mesh], NULL, NULL);
					float scale = planned->scale;
					float size =
						max(preview->GetMesh()->GetBoundingBox().size.x, preview->GetMesh()->GetBoundingBox().size.z);
					if (distance - size * scale <= 0.0f)
						planned->ToBeDeleted(false);
				}
				planned = next;
			}
		}
	}
}

Town* Scaffold::GetCombinedTown(Scaffold* other)
{
	Town* mine = GetTown();
	Town* theirs = other->GetTown();
	if (mine != NULL)
	{
		if (theirs == NULL)
			return mine;
		if (GetScaffoldValue() == other->GetScaffoldValue())
		{
			GPlayer* holdingPlayer = HoldingPlayer;
			if (holdingPlayer == mine->GetPlayer())
				return mine;
		}
		else if ((uint32_t)GetScaffoldValue() > (uint32_t)other->GetScaffoldValue())
		{
			return mine;
		}
	}
	return theirs;
}

Town* Scaffold::GetTownForBuilding()
{
	Object* nearAbode = Pos.FindNearType(OBJECT_TYPE_ABODE, SCAFFOLD_NEAR_ABODE_RADIUS);
	if (nearAbode != NULL)
	{
		Abode* abode = nearAbode->CastAbode();
		if (abode != NULL)
			return abode->GetTown();
	}
	Town*    nearest = NULL;
	float    nearestDistance = SCAFFOLD_NEAR_ABODE_RADIUS;
	GPlayer* player = GGame::g_game->GetNextPlayer(NULL);
	while (player != NULL)
	{
		for (Town* candidate = player->towns.head; candidate != NULL; candidate = candidate->next)
		{
			float distance = Pos.GetDistance(candidate->Pos);
			if (distance < nearestDistance)
			{
				nearestDistance = distance;
				nearest = candidate;
			}
			for (PlannedMultiMapFixed* planned = candidate->PlannedList.head; planned != NULL; planned = planned->next)
			{
				distance = Pos.GetDistance(planned->Pos);
				if (distance < nearestDistance)
				{
					nearestDistance = distance;
					nearest = candidate;
				}
			}
		}
		player = GGame::g_game->GetNextPlayer(player);
	}
	return nearest;
}

void Scaffold::RemoveFromWorkshop()
{
	Workshop* workshop = dynamic_cast<Workshop*>(object.Get());
	if (workshop != NULL)
	{
		if (workshop->Scaffolds.IsThisInList(this))
			workshop->RemoveScaffold(this);
		object = NULL;
	}
}

void Scaffold::RemoveOldBuildingSite()
{
	if (building_site == NULL)
		return;
	building_site->RemoveScaffold(this);
	building_site->GetBuilding()->ToBeDeleted(false);
	building_site = NULL;
	if (Planned == NULL || Planned->IsAvailable() != true)
		SetPlannedAbode(PlannedAbode::CreateNoInit(Pos, NULL, NULL, 0.0f, 1.0f));
	if (SecondPlanned == NULL || SecondPlanned->IsAvailable() != true)
		SecondPlanned = PlannedAbode::CreateNoInit(Pos, NULL, NULL, 0.0f, 1.0f);
}

bool32_t Scaffold::ValidForPlaceInHand(GInterfaceStatus* status)
{
	return IsAvailableToBeBuiltWith() || (OnlyRecentlyPlaced() && building_site->GetPercentBuilt() == 0.0f);
}

bool32_t Scaffold::InterfaceSetOutMagicHand(GInterfaceStatus* status)
{
	if (status != NULL && status->GetPlayer() != NULL && status->GetPlayer()->type != PLAYER_TYPE_COMPUTER &&
	    IsPlannedValid(PLANNED_TYPE_CURRENT) && BuildOnLanding &&
	    GetScaffoldValue() - (int)Planned->GetInfo()->ScaffoldsRequired > 0)
	{
		int surplus = GetScaffoldValue() - (int)Planned->GetInfo()->ScaffoldsRequired;
		if (surplus > 0)
		{
			const GScaffoldInfo* scaffoldInfo = (const GScaffoldInfo*)info;
			Scaffold*            surplusScaffold = Create(Pos, scaffoldInfo, GetTown(), NULL, 0.0f, 1.0f);
			if (surplusScaffold != NULL)
			{
				surplusScaffold->SetScaffoldValue(surplus);
				SetScaffoldValue(GetScaffoldValue() - surplus);
				status->PlaceObjectInMagicHand(surplusScaffold);
			}
		}
	}
	return true;
}

uint32_t Scaffold::GetOverwriteDropToolTip()
{
	if (IsPlannedValid(PLANNED_TYPE_CURRENT) == true)
		return Planned->GetInfo()->ToolTipsForBuild;
	return HELP_TEXT_TOOLTIP_126;
}

int Scaffold::GetScaffoldValue()
{
	return (int)((GetScale() - SCAFFOLD_MIN_SCALE) / SCAFFOLD_SCALE_PER_VALUE + 0.5f);
}

int Scaffold::GetDefaultResource()
{
	const GObjectInfo* objectInfo = (const GObjectInfo*)info;
	return GetScaffoldValue() * objectInfo->WoodValue;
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

uint32_t Scaffold::InterfaceTap(GInterfaceStatus* status)
{
	static int tapSoundVariation;
	if (!IsAvailableToBeBuiltWith())
		RemoveOldBuildingSite();
	ChipOneOff();
	LHPoint              handPos = status->ReportedHandPos;
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	options.SampleNumber = LH_SAMPLE_G_SCAFFOLDTAP_01 + tapSoundVariation;
	if (++tapSoundVariation == SCAFFOLD_SOUND_VARIATIONS)
		tapSoundVariation = 0;
	options.AttachedObject = this;
	options.Positional = true;
	options.XPos = handPos.x;
	options.YPos = handPos.y;
	options.ZPos = handPos.z;
	options.Follow = false;
	GGlobal::Global.audio->PlaySoundEffect(&options);
	return true;
}

bool32_t Scaffold::Save(GameOSFile& file)
{
	if (MobileObject::Save(file))
	{
		file.WritePtr(building_site);
		file.WritePtr(Planned);
		file.WritePtr(SecondPlanned);
		file.WriteIt(FadeTime);
		file.WritePtr(HoldingPlayer);
		file.WriteIt(HandAngle);
		file.WriteIt(HandScale);
		file.WriteIt(ScaffoldFlags);
		file.WritePtr(town);
		file.WriteIt(BuildingType);
		return true;
	}
	return false;
}

bool32_t Scaffold::Load(GameOSFile& file)
{
	if (MobileObject::Load(file))
	{
		file.ReadPtr((GameThing**)&building_site);
		file.ReadPtr((GameThing**)&Planned);
		file.ReadPtr((GameThing**)&SecondPlanned);
		file.ReadIt(FadeTime);
		file.ReadPtr((GameThing**)&HoldingPlayer);
		file.ReadIt(HandAngle);
		file.ReadIt(HandScale);
		file.ReadIt(ScaffoldFlags);
		file.ReadPtr((GameThing**)&town);
		file.ReadIt(BuildingType);
#ifndef VERSION_BW1W100
		PlacedGameTurn = 1;
#endif
		return true;
	}
	return false;
}

void Scaffold::ResolveLoad()
{
	Object::ResolveLoad();
	if (!(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		if (building_site != NULL)
		{
			SetPhantomMeshAndPosition();
#ifdef VERSION_BW1WCI
			SetDiseapearFlag();
#endif
			return;
		}
		if (IsPlannedValid(PLANNED_TYPE_CURRENT))
		{
			MESH_LIST     mesh = Planned->GetInfo()->GetMesh();
			LH3DMeshPack& meshPack = *LH3DMesh::g_pack;
			if (mesh < MSH_DUMMY || mesh >= meshPack.MeshCount)
				mesh = MSH_DUMMY;
			HandObject->SetMesh(meshPack.Meshes[mesh], NULL, NULL);
		}
	}
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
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

bool32_t Scaffold::CanBecomeAPhysicsObject()
{
	if ((object.Get() == NULL ||
	     ((Workshop*)object.Get())->ScaffoldSlots[GetWorkshopPosition()] != WORKSHOP_SCAFFOLD_SLOT_OCCUPIED) &&
	    building_site == NULL)
		return MobileObject::CanBecomeAPhysicsObject();
	return false;
}

void Scaffold::SetPlannedInvalid(PLANNED_TYPE type)
{
	if (type == PLANNED_TYPE_CURRENT)
		Planned->info = NULL;
	if (SecondPlanned != NULL)
		SecondPlanned->info = NULL;
}

void Scaffold::SetPlannedAbode(PlannedAbode* planned)
{
	Planned = planned;
	if (IsPlannedValid(PLANNED_TYPE_CURRENT))
	{
		MESH_LIST     mesh = Planned->GetInfo()->GetMesh();
		LH3DMeshPack& meshPack = *LH3DMesh::g_pack;
		if (mesh < MSH_DUMMY || mesh >= meshPack.MeshCount)
			mesh = MSH_DUMMY;
		HandObject->SetMesh(meshPack.Meshes[mesh], NULL, NULL);
	}
}

bool32_t Scaffold::OnlyRecentlyPlaced()
{
	uint32_t elapsedTurns;
	if (PlacedGameTurn > 0)
		elapsedTurns = GGame::g_game->GetGameTurn() - PlacedGameTurn;
	else
		elapsedTurns = 0;
	if (elapsedTurns >= ((const GScaffoldInfo*)info)->RecentlyPlacedTurns && BuildingType == ABODE_NUMBER_INVALID)
		return false;
	return true;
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

void Scaffold::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage) {}

uint32_t Scaffold::GetOverwritePickUpToolTip()
{
	return HELP_TEXT_TOOLTIP_SCAFFOLD_VALUE;
}

float Scaffold::GetUpdateOfBoredomValue(Reaction* reaction, GameThingWithPos* reactor)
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
	if (IsPlannedValid(PLANNED_TYPE_NEXT))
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

bool32_t Scaffold::DeleteObjectAndTakeResource(Object* object, GInterfaceStatus* status)
{
	if (building_site != NULL)
	{
		DoDeleteObjectAndTakeResource(object, status);
		return true;
	}
	return false;
}

uint32_t Scaffold::AddResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool poisoned,
                               const MapCoords* coords, int from_other_player)
{
	if (building_site != NULL)
		return building_site->AddResource(type, amount, status, poisoned, coords, from_other_player);
	return 0;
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
