#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "GameTimeConstants.h"
#include "Scaffold.h"
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */
#include "PhysicsConstantsType.h" /* For enum PHYSICS_CONSTANTS_TYPE */
#include "PlannedAbode.h"         /* For PlannedAbode */
#include "ScaffoldInfo.h"         /* For GScaffoldInfo */
#include "Audio.h"
#include "FireEffect.h"
#include "Flock.h"
#include "Interface.h"
#include "Map.h"
#include "Rand.h"
#include "Script.h"
#include "Setup.h"
#include "TownInfo.h"
#include "Villager.h"
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <stdio.h>
#include <string.h>
#include "BuildingSite.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "GameReturns.h"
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

#ifdef VERSION_BW1W100
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - ((line) < 908 ? 0 : 2))
#endif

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
#define SCAFFOLD_TOWN_CENTRE_ANGLES      8
#define SCAFFOLD_DESTROY_SEARCH_CELLS    36
#define SCAFFOLD_PHANTOM_SHRINK_RATE     1.5f
#define SCAFFOLD_PHANTOM_MIN_SCALE       0.01f
#define SCAFFOLD_PHANTOM_FADE_RATE       15.0f
#define SCAFFOLD_PHANTOM_ALPHA_DIVISOR   3.0f
#define SCAFFOLD_PHANTOM_ALPHA_REF       10

GScaffoldInfo GScaffoldInfo::Infos[SCAFFOLD_INFO_LAST];

GScaffoldInfo::~GScaffoldInfo() {}

Scaffold::Scaffold(const MapCoords& coords, const GScaffoldInfo* info, Object* parent, float y_angle, float scale)
	: MobileObject(coords, info, parent, y_angle, scale)
{
	SetToZero();
}

Scaffold::~Scaffold() {}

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
	ScaffoldFlags = 0;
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
	WRAP_ABOVE(HandAngle, TWO_PI, TWO_PI);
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

PHYSICS_CONSTANTS_TYPE Scaffold::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_MOVABLE_SCAFFOLD;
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

void Scaffold::SetPhantomMeshAndPosition()
{
	if (building_site == NULL || building_site->GetBuilding() == NULL)
		return;
	MultiMapFixed* building = building_site->GetBuilding();
	HandObject->SetMesh(LH3DMesh::GetPackedMesh(building->info->GetMesh()), NULL, NULL);
	MapCoords pos = building->Pos;
	float     scale = building->GetScale();
	float     yAngle = building->GetYAngle();
	SetPositionOnMap(HandObject, pos, yAngle, scale);
	HandObject->UpdateMelting();
}

bool32_t Scaffold::IsAvailableToBeBuiltWith()
{
	return building_site == NULL;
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

void Scaffold::SwapPlannedAbodes()
{
	PlannedAbode* first = Planned;
	SetPlannedAbode(SecondPlanned);
	SecondPlanned = first;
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

bool32_t Scaffold::CheckPosForTownBuild(Town* town)
{
	if (town != NULL && !town->IsScaffoldAwayFromWorkshops(this))
		return false;
	Scaffold* touching = GetTouchingScaffold();
	uint32_t  value = GetScaffoldValue();
	Object*   ignoreObject = NULL;
	if (touching != NULL)
	{
		value += touching->GetScaffoldValue();
		if (!touching->IsAvailableToBeBuiltWith())
			ignoreObject = touching->building_site->GetBuilding();
	}
	if (town != NULL)
	{
		TRIBE_TYPE tribeType = GetTown() != NULL ? GetTown()->tribe_type : town->tribe_type;
		return town->TryToCreateNewBuildingAt(&SecondPlanned, Pos, value, tribeType, ignoreObject, BuildingType,
		                                      DestroyWhenFinished);
	}
	if (GetTown() != NULL)
	{
		TRIBE_TYPE  tribeType = GetTown()->tribe_type;
		GAbodeInfo* townCentreInfo = GAbodeInfo::Find(tribeType, ABODE_NUMBER_TOWN_CENTRE);
		if (townCentreInfo->ScaffoldsRequired > 0 && townCentreInfo->ScaffoldsRequired <= value)
		{
			Game3DObject* mesh = townCentreInfo->GetTemporaryMesh();
			float         angle = 0.0f;
			for (uint32_t i = 0; i < SCAFFOLD_TOWN_CENTRE_ANGLES; i++)
			{
				if (Pos.IsSuitableForAbodeBuildFixed(mesh, angle, 1.0f, ignoreObject))
				{
					SecondPlanned->info = townCentreInfo;
					SecondPlanned->Pos.Set(Pos);
					SecondPlanned->YAngle = angle;
					SecondPlanned->scale = 1.0f;
					TownCentrePlanned = true;
					return true;
				}
				angle += TWO_PI / SCAFFOLD_TOWN_CENTRE_ANGLES;
			}
		}
	}
	return false;
}

bool32_t Scaffold::CheckPosAndUpdatePhantomBuilding(Town* town)
{
	bool32_t result = CheckPosForTownBuild(town);
	UpdatePhantomBuildingPointers();
	return result;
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
		else if (GetScaffoldValue() > other->GetScaffoldValue())
		{
			return mine;
		}
	}
	return theirs;
}

void Scaffold::SetCombinedTown(Scaffold* other)
{
	Town* combined = GetCombinedTown(other);
	town = combined;
	other->town = combined;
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

PlannedAbode* Scaffold::GetPlannedAbodeForBuilding(Town* town)
{
	if (IsPlannedValid(PLANNED_TYPE_NEXT))
	{
		SwapPlannedAbodes();
	}
	return Planned;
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

bool32_t Scaffold::BuildBuilding(GPlayer* player, bool32_t destroy_things_in_way)
{
	Town* town = GetTownForBuilding();
	if (!IsPlannedValid(PLANNED_TYPE_CURRENT) || Planned->GetInfo()->ScaffoldsRequired > GetScaffoldValue())
		CheckPosAndUpdatePhantomBuilding(town);
	if (IsPlannedValid(PLANNED_TYPE_CURRENT))
	{
		if (TownCentrePlanned && Planned->GetInfo()->GetAbodeType() == ABODE_TYPE_TOWN_CENTRE)
		{
			if (GetTown() == NULL)
				return false;
#ifdef VERSION_BW1W100
			town = NEW(525) Town(Pos, GTownInfo::GetInfo(), player, GetTown()->tribe_type, NULL, FLOCK_MAGIC);
#else
			town = NEW(525) Town(Pos, GTownInfo::GetInfo(), player, GetTown()->tribe_type, NULL, FLOCK_MAGIC, true);
#endif
			town->AssignForestsToTown();
			town->GiveTownAllOtherTownsSpells(GetTown());
			if (player != NULL)
				town->belief.SetBelief(player->GetPlayerNumber(), town->GetInfo()->StartingBeliefForCreatedTown);
		}
		if (town != NULL)
		{
			float plannedYAngle = Planned->YAngle;
			Planned->YAngle = HandAngle;
			if (!TryToBuildPlannedBuilding(town, destroy_things_in_way))
			{
				Planned->YAngle = plannedYAngle;
				if (!TryToBuildPlannedBuilding(town, destroy_things_in_way))
					return false;
			}
			town->DesireDirty = true;
			town->DesireDirtyTimer = 0;
			if (player != NULL)
				GiveBeliefToNearbyTowns(Reaction::CreateReaction(this, REACTION_REACT_TO_SCAFFOLD, player, true));
			DeletePlannedBuildingsUnderMe();
			LH_SamplePlayOptions options;
			options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
			options.SampleNumber = LH_SAMPLE_G_PLANTSCAFFOLD_01;
			options.Follow = false;
			if (GetInterfaceStatusWhoLastDroppedMe() == GGame::g_game->MyInterfaceStatus())
			{
				options.AttachedObject = NULL;
				options.Positional = false;
			}
			else
			{
				LHPoint point = GetPos().GetLHPoint();
				options.XPos = point.x;
				options.YPos = point.y;
				options.ZPos = point.z;
				options.AttachedObject = this;
				options.Positional = true;
			}
			GGlobal::Global.audio->PlaySoundEffect(&options);
			return true;
		}
	}
	return false;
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
					preview->SetMesh(LH3DMesh::GetPackedMesh(planned->info->GetMesh()), NULL, NULL);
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

bool32_t Scaffold::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	bool32_t result = Object::InterfaceSetInMagicHand(status);
	if (result)
	{
		HoldingPlayer = status->GetPlayer();
		PlacedGameTurn = 0;
		MultiMapFixed* root = building_site != NULL ? building_site->GetRootBuilding() : NULL;
		bool32_t       changedPlanned = false;
		if (root != NULL)
		{
			changedPlanned = !root->GetShouldNotBeAddedToPlanned();
			root->SetShouldNotBeAddedToPlanned(true);
		}
		RemoveOldBuildingSite();
		if (changedPlanned)
			root->SetShouldNotBeAddedToPlanned(false);
		if (object.Get() != NULL)
			object->ScaffoldMoved(this);
	}
	return result;
}

bool32_t Scaffold::InterfaceSetOutMagicHand(GInterfaceStatus* status)
{
	if (status != NULL && status->GetPlayer() != NULL && status->GetPlayer()->type != PLAYER_TYPE_COMPUTER &&
	    IsPlannedValid(PLANNED_TYPE_CURRENT) && BuildOnLanding &&
	    (int)(GetScaffoldValue() - Planned->GetInfo()->ScaffoldsRequired) > 0)
	{
		int surplus = GetScaffoldValue() - Planned->GetInfo()->ScaffoldsRequired;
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

void Scaffold::ActualMoveMapObject(const MapCoords& coords)
{
	Object::ActualMoveMapObject(coords);
	if (Game3dObject != NULL)
		SetPositionOnMap(Game3dObject, Pos, 0.0f, 1.0f);
}

uint32_t Scaffold::ValidToApplyThisToObject(GInterfaceStatus* status, Object* target)
{
	if (target->IsScaffold() && !(target->GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS))
	{
		Scaffold* other = (Scaffold*)target;
#ifdef VERSION_BW1W100
		const GScaffoldInfo* scaffoldInfo = (const GScaffoldInfo*)info;
		if (GetScaffoldValue() + other->GetScaffoldValue() <= scaffoldInfo->MaxCombinedValue &&
		    BuildingType == ABODE_NUMBER_INVALID &&
#else
		uint32_t maxValue = GGame::FootballEnabled ? ((const GScaffoldInfo*)info)->MaxCombinedValue
		                                           : ((const GScaffoldInfo*)info)->MaxCombinedValue - 1;
		if (GetScaffoldValue() + other->GetScaffoldValue() <= maxValue && BuildingType == ABODE_NUMBER_INVALID &&
#endif
		    other->BuildingType == ABODE_NUMBER_INVALID &&
		    (other->IsAvailableToBeBuiltWith() || other->building_site->GetBuilding()->GetPercentBuilt() == 0.0f))
			return true;
	}
	else if (target->IsStoragePit(NULL) && target->IsResourceStore(RESOURCE_TYPE_WOOD))
	{
		return true;
	}
	return false;
}

uint32_t Scaffold::ApplyThisToObject(GInterfaceStatus* status, Object* target, GestureSystemPacketData* gesture)
{
	static int combineSoundVariation;
	if (target->IsScaffold() && !target->IsInMagicHand() &&
	    !(target->GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_IN_CREATURE_HAND))
	{
		Combine((Scaffold*)target);
		GameThing* spotVisual =
			GParticleContainer::CreateSpotVisual(target->Pos, SPOT_VISUAL_OBJECT_APPEAR, 1.0f, NULL);
		if (status != NULL)
		{
			LHPoint              handPos = status->GetHandPos();
			LH_SamplePlayOptions options;
			options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
			options.SampleNumber = LH_SAMPLE_G_SCAFFOLDCOMBINE_01 + combineSoundVariation;
			if (++combineSoundVariation == SCAFFOLD_SOUND_VARIATIONS)
				combineSoundVariation = 0;
			options.AttachedObject = this;
			options.Positional = true;
			options.XPos = handPos.x;
			options.YPos = handPos.y;
			options.ZPos = handPos.z;
			options.Follow = false;
			GGlobal::Global.audio->PlaySoundEffect(&options);
		}
		if (spotVisual != NULL)
			spotVisual->SetPlayer(status->GetPlayer());
		status->GetInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS, IMM_EFFECT_DONT_CHANGE);
		return GAME_RETURNS_KEEP_IN_HAND;
	}
	if (target->IsStoragePit(NULL) && target->DeleteObjectAndTakeResource(this, status))
		return GAME_RETURNS_RESOURCE_TAKEN;
	return GAME_RETURNS_NONE;
}

void Scaffold::Combine(Scaffold* other)
{
	SetCombinedTown(other);
	if (!other->IsAvailableToBeBuiltWith())
		other->RemoveOldBuildingSite();
	bool32_t inPhysics = other->IsFlying();
	LHPoint  velocity(0.0f, 0.0f, 0.0f);
	LHPoint  angularVelocity(0.0f, 0.0f, 0.0f);
	LHPoint  zero(0.0f, 0.0f, 0.0f);
	if (inPhysics)
	{
		PhysicsObject* physics = PhysicsObject::SearchForPhysicsObject(other);
		if (physics != NULL)
		{
			velocity = physics->Physics.Velocity;
			angularVelocity = physics->Physics.AngularVelocity;
			PhysicsObject::RemoveObject(other, false, false);
		}
	}
	other->SetScaffoldValue(GetScaffoldValue() + other->GetScaffoldValue());
	other->Planned->ToBeDeleted(false);
	Planned->YAngle = HandAngle;
	Planned->SetScale(HandScale);
	other->SetPlannedAbode(Planned);
	other->HandAngle = HandAngle;
	other->HandScale = HandScale;
	SetPlannedAbode(NULL);
	if (inPhysics)
	{
		PhysicsObject* physics = other->InitialisePhysics(velocity, zero, NULL, true, NULL).Physics;
		if (physics != NULL)
			physics->Physics.AngularVelocity = angularVelocity;
	}
	ToBeDeleted(false);
	GPlayer* holdingPlayer = HoldingPlayer;
	if (other->BuildBuilding(holdingPlayer, false))
		other->SetPhantomMeshAndPosition();
}

uint32_t Scaffold::GetScaffoldValue()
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
	if (GetScaffoldValue() > 1 && !(GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) &&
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

void Scaffold::ChipOneOff()
{
	const GScaffoldInfo* scaffoldInfo = (const GScaffoldInfo*)info;
	Scaffold*            chip = Create(Pos, scaffoldInfo, GetTown(), NULL, 0.0f, 1.0f);
	if (chip != NULL)
	{
		float angle = GAME_RAND(908, 4) * (TWO_PI / 4);
		angle += GetYAngle();
		MapCoords offset = GUtils::GetPosFromAngle(angle, Get2DRadius());
		LHPoint   velocity(0.0f, 0.0f, 0.0f);
		LHPoint   zero(0.0f, 0.0f, 0.0f);
		LHPoint   angularVelocity(0.0f, 0.0f, 0.0f);
		chip->RemoveMapObject();
		chip->Pos = Pos + offset;
		chip->SetXYZAngles(GetXAngle(), GetYAngle(), GetZAngle());
		chip->InsertMapObject();
		chip->SetScaffoldValue(1);
		Workshop* workshop = dynamic_cast<Workshop*>(object.Get());
		if (workshop != NULL && workshop->GetSpaceInStore())
		{
			unsigned long index = workshop->GetNextScaffoldIndex();
			workshop->AddScaffold(chip);
			workshop->ScaffoldSlots[(uint8_t)index] = WORKSHOP_SCAFFOLD_SLOT_MOVED;
			chip->WorkshopPosition = (uint8_t)index;
			chip->object = workshop;
		}
		if (GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS)
		{
			PhysicsObject* physics = PhysicsObject::SearchForPhysicsObject(this);
			angularVelocity = physics->Physics.AngularVelocity * 0.5f;
			if (physics != NULL)
				velocity = physics->Physics.Velocity;
			PhysicsObject::RemoveObject(this, false, false);
		}
		PhysicsObject* chipPhysics = chip->InitialisePhysics(velocity, zero, NULL, true, NULL).Physics;
		if (chipPhysics != NULL)
			chipPhysics->Physics.AngularVelocity = angularVelocity;
		FireEffect::CopyFromObjectToObject(this, chip);
		SetScaffoldValue(GetScaffoldValue() - 1);
		if (IsObjectInMap())
			RemoveMapObject();
		Pos = Pos - offset;
		InsertMapObject();
		if (Game3dObject != NULL)
			SetPositionOnMap(Game3dObject, Pos, 0.0f, 1.0f);
		if (CanBecomeAPhysicsObject())
		{
			PhysicsObject* physics = InitialisePhysics(velocity, zero, NULL, true, NULL).Physics;
			if (physics != NULL)
				physics->Physics.AngularVelocity = angularVelocity;
		}
	}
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
			HandObject->SetMesh(LH3DMesh::GetPackedMesh(Planned->GetInfo()->GetMesh()), NULL, NULL);
		}
	}
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
}

void Scaffold::Draw()
{
	MobileObject::Draw();
	if (building_site != NULL && HandObject != NULL && HandObject->GetMesh() != NULL)
	{
		HandObject->SetNeedSorting(true);
		float scale =
			max((1.0f - building_site->GetBuilding()->GetPercentBuilt() * SCAFFOLD_PHANTOM_SHRINK_RATE) * HandScale,
		        SCAFFOLD_PHANTOM_MIN_SCALE);
		Game3dObject->SetPosition(Pos, GetXAngle(), GetYAngle(), GetZAngle(), scale);
		HandObject->SetDrawWithGlobalAlpha(true);
		BuildingSite* site = building_site;
		unsigned long color = 0;
		unsigned long specular = 0;
		LH3DIsland::GetColorAndSpecular(site->GetBuilding()->Pos, &color, &specular);
		uint32_t alpha = color >> 24;
		alpha = alpha / (building_site->GetBuilding()->GetPercentBuilt() * SCAFFOLD_PHANTOM_FADE_RATE +
		                 SCAFFOLD_PHANTOM_ALPHA_DIVISOR);
		color = (color & LH3D_COLOR_RGB_MASK) | (alpha << 24);
		HandObject->SetColorSpecular(color, specular);
		LH3DRender::g_alpha_ref = SCAFFOLD_PHANTOM_ALPHA_REF;
		LH3DRender::g_b_active_g_alpha_ref = true;
		HandObject->Flags2 |= LH3D_OBJECT_FLAGS2_NOT_AFFECTED_BY_SNOW;
		HandObject->AddForDrawing(NULL);
		LH3DRender::g_b_active_g_alpha_ref = false;
	}
}

float Scaffold::GetImpressiveValue(Living* living, Reaction* reaction)
{
	float desire = 1.0f;
	if (building_site != NULL)
	{
		if (building_site->GetBuilding()->IsAbode())
		{
			TownDesire& townDesire = building_site->GetBuilding()->GetTown()->desire;
			desire = townDesire.RawDesire[TOWN_DESIRE_INFO_FOR_ABODES] +
			         townDesire.DesireBoost[TOWN_DESIRE_INFO_FOR_ABODES] +
			         townDesire.DesireCheat[TOWN_DESIRE_INFO_FOR_ABODES];
		}
		else
		{
			TownDesire& townDesire = building_site->GetBuilding()->GetTown()->desire;
			desire = townDesire.RawDesire[TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING] +
			         townDesire.DesireBoost[TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING] +
			         townDesire.DesireCheat[TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING];
		}
	}
	return Object::GetImpressiveValue(living, reaction) * GetScaffoldValue() * desire;
}

#ifndef VERSION_BW1W100
void Scaffold::FreeWorkshopSlot()
{
	if (object.Get() != NULL)
		((Workshop*)object.Get())->FreeScaffoldSlot(GetWorkshopPosition());
}
#endif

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

bool32_t Scaffold::CanBecomeAPhysicsObject()
{
	if ((object.Get() == NULL ||
	     ((Workshop*)object.Get())->ScaffoldSlots[GetWorkshopPosition()] != WORKSHOP_SCAFFOLD_SLOT_OCCUPIED) &&
	    building_site == NULL)
		return MobileObject::CanBecomeAPhysicsObject();
	return false;
}

void Scaffold::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage) {}

bool32_t Scaffold::IsPlannedValid(PLANNED_TYPE type)
{
	if (type == PLANNED_TYPE_CURRENT)
		return Planned != NULL && Planned->IsAvailable() && Planned->GetInfo() != NULL;
	return SecondPlanned != NULL && SecondPlanned->IsAvailable() && SecondPlanned->GetInfo() != NULL;
}

void Scaffold::SetPlannedInvalid(PLANNED_TYPE type)
{
	if (type == PLANNED_TYPE_CURRENT)
		Planned->info = NULL;
	if (SecondPlanned != NULL)
		SecondPlanned->info = NULL;
}

uint32_t Scaffold::GetOverwritePickUpToolTip()
{
	return HELP_TEXT_TOOLTIP_SCAFFOLD_VALUE;
}

float Scaffold::GetUpdateOfBoredomValue(Reaction* reaction, GameThingWithPos* reactor)
{
	return -1.0f;
}

void Scaffold::SetPlannedAbode(PlannedAbode* planned)
{
	Planned = planned;
	if (IsPlannedValid(PLANNED_TYPE_CURRENT))
	{
		HandObject->SetMesh(LH3DMesh::GetPackedMesh(Planned->GetInfo()->GetMesh()), NULL, NULL);
	}
}

bool32_t Scaffold::OnlyRecentlyPlaced()
{
	uint32_t elapsedTurns;
	if (PlacedGameTurn > 0)
		elapsedTurns = GGame::g_game->GetGameTurn() - PlacedGameTurn;
	else
		elapsedTurns = 0;
	return elapsedTurns < ((const GScaffoldInfo*)info)->RecentlyPlacedTurns || BuildingType != ABODE_NUMBER_INVALID;
}

void Scaffold::GiveBeliefToNearbyTowns(Reaction* reaction)
{
	for (Town* town = GGame::g_game->GameLists.TownList.GetHead(); town != NULL; town = town->next)
	{
		const GScaffoldInfo* scaffoldInfo = (const GScaffoldInfo*)info;
		if (Pos.GetDistance(town->Pos) < scaffoldInfo->BeliefRadius)
		{
			uint32_t impressed = town->GetPopulation() * ((const GScaffoldInfo*)info)->BeliefScale;
			uint32_t count = max(impressed, 1);
			for (Abode* abode = town->AbodeList.head; abode != NULL && count != 0; abode = abode->next.Get())
			{
				for (Villager* villager = abode->villagers.head; villager != NULL && count != 0;
				     villager = villager->next.Get())
				{
					villager->UpdateHowImpressed(reaction, 0);
					count--;
				}
			}
		}
	}
}

SCRIPT_OBJECT_TYPE Scaffold::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_SCAFFOLD;
}

uint32_t Scaffold::ThrowObjectFromHand(GInterfaceStatus* status, bool32_t dont_replant)
{
	return Object::ThrowObjectFromHand(status, dont_replant);
}

void Scaffold::DestroyThingsInWay()
{
	MapCoords     coords = Pos;
	float         radius = Get2DRadius();
	float         abodeRadius = radius;
	Game3DObject* preview = Game3DObject::Create(LH3DObject::STATIC);
	if (IsPlannedValid(PLANNED_TYPE_CURRENT))
	{
		preview->SetMesh(LH3DMesh::GetPackedMesh(Planned->GetInfo()->GetMesh()), NULL, NULL);
		float scale = Planned->GetScale();
		abodeRadius =
			max(preview->GetMesh()->GetBoundingBox().size.x, preview->GetMesh()->GetBoundingBox().size.z) * scale;
	}
	long spiralX = 1;
	long spiralZ = 1;
	for (int count = SCAFFOLD_DESTROY_SEARCH_CELLS; count != 0; count--)
	{
		for (MapCellIterator it = coords.GetFirstIterator(); it.object != NULL;
		     it.object = it.object->GetMapChild(*it.cell), it.MoveToMobileObsIfNeededAndPoss())
		{
			bool32_t isAbode = it.object->IsAbode();
			float    limit = isAbode ? abodeRadius : radius;
			Object*  thing = it.object;
			if (Pos.GetDistance(thing->Pos) - thing->Get2DRadius() <= limit)
			{
				if (!it->IsFixed() && it.object->CanBecomeAPhysicsObject() &&
				    !(it->GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_IMMOVABLE))
				{
					LHPoint edge = GetNearestEdgeOfObject(it);
					edge -= Pos.Get3DPoint();
					edge.y = 0.5f;
					edge.x *= 2.0f;
					edge.z *= 2.0f;
					LHPoint velocity;
					float   longest = max(edge.x, edge.z);
					velocity.x = edge.x / longest;
					velocity.y = 0.2f;
					velocity.z = edge.z / longest;
					velocity.x *= 2.0f;
					velocity.z *= 2.0f;
					edge += Pos.Get3DPoint();
					coords.Set(edge);
					it.object->ActualMoveMapObject(coords);
					it.object->InitialisePhysics(velocity, LHPoint(0.0f, 0.0f, 0.0f), NULL, true, NULL);
				}
				else
				{
					if (isAbode)
						((MultiMapFixed*)it.object)->SetShouldNotBeAddedToPlanned(true);
					it.object->ToBeDeleted(false);
				}
			}
		}
		coords += *GUtils::Spiral(spiralX, spiralZ);
	}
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

uint32_t Scaffold::SaveObject(LHOSFile& file, const MapCoords* origin)
{
	char text[200];
	char coordText[100];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords relative = (origin != NULL) ? (Pos - *origin) : Pos;
		if (object.Get() == NULL)
		{
			int                  townId = GetTown() != NULL ? GetTown()->ID : -1;
			float                scale = GetScale();
			float                yAngle = GetYAngle();
			const GScaffoldInfo* scaffoldInfo = (const GScaffoldInfo*)info;
			sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_SCAFFOLD), townId,
			        relative.ConvertToText(coordText), scaffoldInfo - GScaffoldInfo::GetInfo(),
			        (int)(yAngle * MOBILE_OBJECT_SCRIPT_SCALE), (int)(scale * MOBILE_OBJECT_SCRIPT_SCALE));
			GSetup::WriteToFile(this, file, text, strlen(text));
		}
		else
		{
			saved = 0;
		}
	}
	return saved;
}
