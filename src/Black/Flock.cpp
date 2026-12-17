#include "GameTimeConstants.h"
#include "Flock.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "Animal.h"
#include "AnimalInfo.h"
#include "CitadelHeart.h"
#include "ContainerInfo.h"
#include "Game.h"
#include "GameOSFile.h"
#include "Rand.h"
#include "Script.h"
#include "Setup.h"
#include "Town.h"
#include "Utils.h"

Flock::Flock(const MapCoords& coords, const GFlockInfo* info, GPlayer* player, uint32_t magic)
	: Container(coords, (const GContainerInfo*)info, player), Shepherd(NULL), SavedThing(NULL)
{
	GGame::g_game->GameLists.flocks.Add(this);
	ID = magic;
	SetToZero();
	SetDomainCentrePos(coords);
	SavedDomainCentre = coords;
	DomainRadius = FLOCK_DEFAULT_DOMAIN_RADIUS;
	FlockDistance = FLOCK_DEFAULT_DISTANCE;
	citadel_heart = NULL;
	LandingPos = coords;
}

Flock::Flock(Living* living)
	: Container(living->Pos, &GContainerInfo::Definitions[CONTAINER_INFO_FLOCK], GGame::g_game->GetNeutralPlayer()),
	  Shepherd(NULL), SavedThing(NULL)
{
	GGame::g_game->GameLists.flocks.Add(this);
	SetToZero();
	SetDomainCentrePos(living->Pos);
	SavedDomainCentre = living->Pos;
	DomainRadius = FLOCK_DEFAULT_DOMAIN_RADIUS;
	FlockDistance = FLOCK_DEFAULT_DISTANCE;
	AddLivingToFlock(living);
	citadel_heart = NULL;
	LandingPos = living->Pos;
}

bool32_t Flock::AddLivingToFlock(Living* living)
{
	if (living->flock.Get() != NULL && living->flock.Get() != this && living->flock->Shepherd == living)
	{
		living->flock->Shepherd = NULL;
	}
	living->RemoveFromFlock();
	if (!Members.IsThisInList(living))
	{
		Members.Add(living);
		living->SetFlock(this);
		return true;
	}
	return false;
}

bool32_t Flock::RemoveLivingFromFlock(Living* living, bool32_t delete_if_empty)
{
	if (Members.IsThisInList(living))
	{
		Members.Remove(living);
		living->flock = NULL;
		if (Members.GetSize() == 0 && delete_if_empty)
		{
			ToBeDeleted(false);
		}
		return true;
	}
	living->flock = NULL;
	return false;
}

void Flock::SetDomainCentrePos(const MapCoords& pos)
{
	if (GetLeader() != NULL)
	{
		GetLeader()->goal = pos;
	}
	Pos = pos;
}

bool32_t Flock::ForceLeaderInFlock(Living* living)
{
	int     rank = 5;
	Living* leader = GetLeader();
	if (leader != NULL)
	{
		rank = leader->FlockRank + 1;
	}
	if (leader != living)
	{
		living->FlockRank = rank;
		if (Members.IsThisInList(living))
		{
			Members.Remove(living);
			Members.Add(living);
		}
		else
		{
			AddLivingToFlock(living);
		}
	}
	return true;
}

Flock* Flock::SeperateLivingIntoNewFlock(Living* living, bool32_t delete_if_empty)
{
	RemoveLivingFromFlock(living, delete_if_empty);
	Flock* flock = NEW(201) Flock(living);
	flock->DomainRadius = DomainRadius;
	flock->FlockDistance = FlockDistance;
	return flock;
}

void Flock::DeleteDependancys()
{
	if (GetTown() != NULL)
	{
		GetTown()->RemoveFlock(this);
	}
	if (Shepherd != NULL)
	{
		Shepherd->SetFlock(NULL);
	}
	if (GGame::g_game->GameLists.flocks.IsThisInList(this))
	{
		GGame::g_game->GameLists.flocks.Remove(this);
	}
	while (Members.First != NULL)
	{
		Living* living = Members.First->Data;
		if (living != NULL)
		{
			if (living->flock.Get() == this)
			{
				living->SetFlock(NULL);
			}
			else
			{
				GetFlockMembers()->Remove(living);
			}
		}
	}
	Shepherd = NULL;
	town = NULL;
	if (citadel_heart.Get() != NULL)
	{
		citadel_heart->AlignmentFlock = NULL;
		citadel_heart = NULL;
	}
}

Flock* Flock::FindClosestFlock(const MapCoords& coords, float max_distance)
{
	Flock* closest = NULL;
	if (GGame::g_game->GameLists.flocks.GetStart() != NULL)
	{
		for (Flock* flock = GGame::g_game->GameLists.flocks.FindNext(NULL); flock != NULL;
		     flock = GGame::g_game->GameLists.flocks.FindNext(flock))
		{
			float distance = GUtils::GetDistanceInMetres(coords, flock->Pos);
			if (distance < max_distance)
			{
				max_distance = distance;
				closest = flock;
			}
		}
	}
	return closest;
}

Living* Flock::FindClosestFlockMember(const MapCoords& coords, float max_distance, Living* exclude)
{
	Living* closest = NULL;
	for (Members.Current = Members.First; Members.GetCurrent() != NULL; Members.MoveForward())
	{
		Living* living = Members.GetCurrent();
		if (exclude != living && !living->IsVillager(NULL))
		{
			float distance = GUtils::GetDistanceInMetres(coords, living->Pos);
			if (distance < max_distance)
			{
				max_distance = distance;
				closest = living;
			}
		}
	}
	return closest;
}

bool32_t Flock::AllMembersWithinFlockDistance()
{
	for (GetFlockMembers()->Current = GetFlockMembers()->First; GetFlockMembers()->GetCurrent() != NULL;
	     GetFlockMembers()->MoveForward())
	{
		if (GUtils::GetDistanceInMetres(GetFlockPos(), &GetFlockMembers()->GetCurrent()->Pos) > GetFlockDistance())
		{
			return false;
		}
	}
	return true;
}

void Flock::DeleteAllLivingInFlock()
{
	for (Members.Current = Members.First; Members.GetCurrent() != NULL;)
	{
		Members.GetCurrent()->ToBeDeleted(false);
	}
}

Living* Flock::FindRandomFlockMember(Living* exclude)
{
	if (GetFlockMembers()->GetSize() != 0)
	{
		uint32_t index;
		if (exclude != NULL && GetFlockMembers()->GetSize() > 1)
		{
			index = GAME_RAND(386, GetFlockMembers()->GetSize() - 1);
		}
		else
		{
			index = GAME_RAND(390, GetFlockMembers()->GetSize());
		}
		uint32_t count = 0;
		for (Members.Current = Members.First; Members.GetCurrent() != NULL; Members.MoveForward(), count++)
		{
			if (count >= index)
			{
				Living* living = Members.GetCurrent();
				if (exclude != living)
				{
					return living;
				}
			}
		}
	}
	return NULL;
}

void Flock::MergeWithOtherFlock(Flock* flock)
{
	for (flock->Members.Current = flock->Members.First; flock->Members.GetCurrent() != NULL;)
	{
		MaxMembers += flock->MaxMembers;
		Animal* animal = dynamic_cast<Animal*>(Members.GetCurrent());
		if (animal != NULL && MaxMembers > animal->GetInfo()->MaxFlockSize)
		{
			MaxMembers = animal->GetInfo()->MaxFlockSize;
		}
		AddLivingToFlock(flock->Members.GetCurrent());
	}
}

Flock* Flock::MergeSmallerFlockIntoLarger(Flock* first, Flock* second)
{
	if (first->Members.GetSize() < second->Members.GetSize() ||
	    (second->Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT))
	{
		second->MergeWithOtherFlock(first);
		return second;
	}
	first->MergeWithOtherFlock(second);
	return first;
}

void Flock::SetToZero()
{
	TurnsSinceLeaderReturned = 0;
	FlyingHeight = 0.0f;
	FormationState = ANIMAL_STATE_DECIDE_WHAT_TO_DO;
	Formation = (FLOCK_FORMATION)0;
	FollowShepherd = false;
	FeedingDisabled = false;
}

uint32_t Flock::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	char text[200];
	char coordText[100];

	if (citadel_heart.Get() != NULL)
	{
		return false;
	}
	if (Members.GetSize() == 0)
	{
		return false;
	}
	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords flockPos = (&coords != NULL) ? (*GetFlockPos() - coords) : *GetFlockPos();
		MapCoords pos = (&coords != NULL) ? (Pos - coords) : Pos;
		int       townId = GetTown() != NULL ? GetTown()->ID : -1;
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_FLOCK), ID,
		        flockPos.ConvertToText(coordText), pos.ConvertToText(coordText), GetDomainRadius(), GetFlockDistance(),
		        townId);
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
	return saved;
}

uint32_t Flock::GetSaveType()
{
	return GAME_THING_TYPE_FLOCK;
}

char* Flock::GetDebugText()
{
	return "Flock:";
}

Town* Flock::GetTown()
{
	return town.Get();
}

void Flock::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	GameThingWithPos::ToBeDeleted(delete_now);
}

SCRIPT_OBJECT_TYPE Flock::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_FLOCK;
}

uint32_t Flock::GetCreatureBeliefType()
{
	return CREATURE_BELIEF_TYPE_FLOCK;
}

uint32_t Flock::GetCreatureBeliefListType()
{
	return 0;
}

Animal* Flock::FindAnimal(int(__cdecl* callback)(GameThingWithPos*, SCRIPT_OBJECT_TYPE, uint32_t),
                          SCRIPT_OBJECT_TYPE type, uint32_t subtype)
{
	for (Members.Current = Members.First; Members.GetCurrent() != NULL; Members.MoveForward())
	{
		Living* living = Members.GetCurrent();
		if (living->IsAnimal() && callback(living, type, subtype))
		{
			return (Animal*)living;
		}
	}
	return NULL;
}

Living* Flock::FindLiving(int(__cdecl* callback)(GameThingWithPos*, SCRIPT_OBJECT_TYPE, uint32_t),
                          SCRIPT_OBJECT_TYPE type, uint32_t subtype)
{
	for (Members.Current = Members.First; Members.GetCurrent() != NULL; Members.MoveForward())
	{
		Living* living = Members.GetCurrent();
		if (callback(living, type, subtype))
		{
			return living;
		}
	}
	return NULL;
}

MapCoords* Flock::GetFlockPos()
{
	return GetLeader() != NULL ? &GetLeader()->Pos : &Pos;
}

bool32_t Flock::Save(GameOSFile& file)
{
	if (Container::Save(file))
	{
		uint32_t zero = 0;
		uint32_t none = -1;
		file.WriteIt(zero);
		file.WriteIt(none);
		file.WriteIt(none);
		file.WritePtr(Shepherd);
		file.WritePtr(town.Get());
		file.WritePtr(citadel_heart.Get());
		uint32_t count = Members.GetSize();
		file.WriteIt(count);
		for (Members.Current = Members.First; Members.GetCurrent() != NULL; Members.MoveForward())
		{
			file.WritePtr(Members.GetCurrent());
		}
		file.WriteIt(MaxMembers);
		file.WriteIt(TurnsSinceLeaderReturned);
		file.WriteIt(DomainRadius);
		file.WriteIt(FlockDistance);
		file.WriteIt(FlyingHeight);
		file.WriteIt(FollowShepherd);
		file.WriteIt(FeedingDisabled);
		file.WriteIt(SavedDomainCentre);
		file.WriteIt(LandingPos);
		file.WriteIt(FormationState);
		file.WriteIt(DestinationState);
		file.WriteIt(Formation);
		file.WritePtr(SavedThing);
		file.WriteIt(ID);
		return true;
	}
	return false;
}

bool32_t Flock::Load(GameOSFile& file)
{
	if (Container::Load(file))
	{
		uint32_t zero = 0;
		uint32_t none = -1;
		file.ReadIt(zero);
		file.ReadIt(none);
		file.ReadIt(none);
		file.ReadPtr((GameThing**)&Shepherd);
		file.ReadPtr((GameThing**)&town);
		file.ReadPtr((GameThing**)&citadel_heart);
		uint32_t count;
		file.ReadIt(count);
		for (; count > 0; count--)
		{
			Living* living;
			file.ReadPtr((GameThing**)&living);
			if (living != NULL)
			{
				Members.Add(living);
			}
		}
		file.ReadIt(MaxMembers);
		file.ReadIt(TurnsSinceLeaderReturned);
		file.ReadIt(DomainRadius);
		file.ReadIt(FlockDistance);
		file.ReadIt(FlyingHeight);
		file.ReadIt(FollowShepherd);
		file.ReadIt(FeedingDisabled);
		file.ReadIt(SavedDomainCentre);
		file.ReadIt(LandingPos);
		file.ReadIt(FormationState);
		file.ReadIt(DestinationState);
		file.ReadIt(Formation);
		file.ReadPtr(&SavedThing);
		file.ReadIt(ID);
		return true;
	}
	return false;
}

bool32_t Flock::IsSuitableForCreatureActivity()
{
	return true;
}

bool32_t Flock::IsActivityObjectWhichAngerAppliesTo(Creature* creature)
{
	return true;
}

bool32_t Flock::IsActivityObjectWhichCompassionAppliesTo(Creature* creature)
{
	return false;
}

bool32_t Flock::IsActivityObjectWhichPlayfulnessAppliesTo(Creature* creature)
{
	return true;
}

bool32_t Flock::IsFlock() const
{
	return true;
}

bool32_t Flock::IsScriptContainer() const
{
	return true;
}

const char* Flock::GetText()
{
	return "Flock";
}

void Flock::ResetForIteration()
{
	Members.Current = Members.First;
}

Living* Flock::IterateToNext()
{
	Living* living = Members.Current != NULL ? Members.Current->Data : NULL;
	Members.MoveForward();
	return living;
}
