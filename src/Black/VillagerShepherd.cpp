#include "GameTimeConstants.h"
#include "Villager.h"

#include "Abode.h"
#include "Flock.h"
#include "JobInfo.h"
#include "StoragePit.h"
#include "Town.h"
#include "TownDesireInfo.h"
#include "Utils.h"
#include "chlasm/GStates.h"

// BW1W120 00db9e50 BW1M119 null
static uint32_t UnusedStatic;

bool32_t Villager::VillagerBecomesShepherd(Flock* new_flock)
{
	if (new_flock == NULL)
	{
		Town* town = GetTown();
		if (town != NULL)
			new_flock = town->GetFlock(LIVING_TYPE_ANY, 0);
	}
	if (new_flock != NULL && (new_flock->Shepherd.Get() == NULL || new_flock->Shepherd.Get() == this))
	{
		SetFlock(new_flock);
		flock->Shepherd = this;
		return ShepherdGotoFlock();
	}
	return false;
}

bool32_t Villager::ShepherdLookForFlock()
{
	if (GetTown() != NULL)
	{
		Flock* new_flock = GetTown()->GetFlock(LIVING_TYPE_ANY, 0);
		if (new_flock != NULL)
		{
			if (flock.Get() != NULL)
				flock->RemoveLivingFromFlock(this, 1);
			SetFlock(new_flock);
			flock->Shepherd = this;
			return true;
		}
	}
	return false;
}

Living* Villager::FindClosestFlockAnimal()
{
	Flock* closestFlock = Flock::FindClosestFlock(Pos, VILLAGER_FLOCK_ANIMAL_SEARCH_DISTANCE);
	if (closestFlock != NULL)
	{
		Living* animal = closestFlock->FindClosestFlockMember(Pos, VILLAGER_FLOCK_MEMBER_SEARCH_DISTANCE, this);
		if (animal != NULL)
		{
			return animal;
		}
	}
	return NULL;
}

bool32_t Villager::ShepherdMoveFlockToWater()
{
	GetJobInfo(10);
	Flock*    my_flock = flock.Get();
	Abode*    abode = GetAbode();
	MapCoords waterPos;
	if (abode != NULL && my_flock != NULL)
	{
		if (abode->GetNearestWaterPos(waterPos) ||
		    (abode->SetNearestWaterPos(400.0f) && abode->GetNearestWaterPos(waterPos)))
		{
			my_flock->SavedDomainCentre = my_flock->Pos;
			my_flock->SetDomainCentrePos(waterPos);
			ShepherdWaitTurns = 900;
			ShepherdNextState = VILLAGER_STATE_SHEPHERD_MOVE_FLOCK_BACK;
			SetupMoveToWithHug(waterPos, VILLAGER_STATE_SHEPHERD_WAIT_FOR_FLOCK);
			Living* animal = my_flock->Members.GetFirst();
#ifdef VERSION_BW1WCI
			SetSpeed(animal->GetSpeed(), false);
#else
			SetSpeed(animal->speed, false);
#endif
			SetStateAnim();
			return true;
		}
	}
	SetTopState(VILLAGER_STATE_SHEPHERD_RELEASES_CONTROL_OF_FLOCK);
	return false;
}

bool32_t Villager::ShepherdWaitForFlock()
{
	ShepherdWaitTurns--;
	if (ShepherdWaitTurns == 0)
	{
		unsigned int nextState = ShepherdNextState;
		if ((uint16_t)nextState != 0)
		{
			SetTopState((VILLAGER_STATES)nextState);
			ShepherdNextState = 0;
			return true;
		}
		ShepherdWaitTurns = 20;
		SetTopState(VILLAGER_STATE_SHEPHERD_DECIDE_WHAT_TO_DO_WITH_FLOCK);
	}
	return true;
}

bool32_t Villager::ShepherdGotoFlock()
{
	MapCoords flockPos;
	Flock*    my_flock = flock.Get();
	if (my_flock == NULL || my_flock->Members.GetLast() == NULL)
	{
		ShepherdLookForFlock();
		return false;
	}
	if (GetJobInfo(10)->GetJobActivity() != 0)
	{
		flockPos = *my_flock->GetFlockPos();
		SetupMoveToWithHug(flockPos, VILLAGER_STATE_SHEPHERD_TAKES_CONTROL_OF_FLOCK);
		return true;
	}
	return false;
}

bool32_t Villager::ShepherdTakesControlOfFlock()
{
	Flock* my_flock = flock.Get();
	if (GetJobInfo(10)->GetJobActivity() != 0 && my_flock != NULL)
	{
		my_flock->GetFlockPos();
		Living* leader = my_flock->Members.GetLast();
		my_flock->AddLivingToFlock(this);
		ShepherdWaitTurns = 50;
		SetupMoveToObject(leader, VILLAGER_STATE_SHEPHERD_DECIDE_WHAT_TO_DO_WITH_FLOCK);
		return true;
	}
	return false;
}

bool32_t Villager::ShepherdReleasesControlOfFlock()
{
	if (flock.Get() != NULL)
	{
		ShepherdWaitTurns = 20;
		ShepherdNextState = VILLAGER_STATE_GO_HOME;
		SetTopState(VILLAGER_STATE_SHEPHERD_WAIT_FOR_FLOCK);
		return true;
	}
	return false;
}

bool32_t Villager::ExitShepherding(unsigned char state)
{
	if (!IsStateExitFunctionSameAs((VILLAGER_STATES)state))
	{
		Flock* my_flock = flock.Get();
		if (my_flock != NULL)
		{
			my_flock->SetDomainCentrePos(my_flock->SavedDomainCentre);
			my_flock->RemoveLivingFromFlock(this, 1);
			my_flock->Shepherd = NULL;
		}
		flock = NULL;
	}
	return true;
}

bool32_t Villager::ShepherdDecideWhatToDoWithFlock()
{
	ShepherdWaitTurns--;
	if (ShepherdWaitTurns == 0)
	{
		if (flock->Members.GetSize() < 2)
		{
			SetTopState(VILLAGER_STATE_SHEPHERD_RELEASES_CONTROL_OF_FLOCK);
			return false;
		}
		GTownDesireInfo* info = GetTown()->desire.GetInfo(TOWN_DESIRE_INFO_FOR_FOOD);
		float            desire = GetTown()->GetDesire(TOWN_DESIRE_INFO_FOR_FOOD);
		if (desire >= info->DesireTriggersVillagerAction && flock.Get() != NULL &&
		    (flock->Members.GetSize() > 2 || desire > 0.5f))
		{
			SetTopState(VILLAGER_STATE_SHEPHERD_TAKE_ANIMAL_FOR_SLAUGHTER);
			return true;
		}
		SetTopState(VILLAGER_STATE_SHEPHERD_MOVE_FLOCK_TO_WATER);
	}
	return true;
}

bool32_t Villager::ShepherdMoveFlockBack()
{
	Flock* my_flock = flock.Get();
	if (my_flock != NULL)
	{
		my_flock->SetDomainCentrePos(my_flock->SavedDomainCentre);
		SetupMoveToWithHug(my_flock->SavedDomainCentre, VILLAGER_STATE_SHEPHERD_RELEASES_CONTROL_OF_FLOCK);
		Living* animal = my_flock->Members.GetFirst();
#ifdef VERSION_BW1WCI
		SetSpeed(animal->GetSpeed(), false);
#else
		SetSpeed(animal->speed, false);
#endif
		SetStateAnim();
		return true;
	}
	return false;
}

bool32_t Villager::ShepherdMoveFlockToFood()
{
	return true;
}

bool32_t Villager::ShepherdTakeAnimalForSlaughter()
{
	Flock* my_flock = flock.Get();
	if (my_flock != NULL)
	{
		Living* animal = my_flock->FindClosestFlockMember(Pos, VILLAGER_FLOCK_MEMBER_SEARCH_DISTANCE, this);
		if (animal != NULL && GetStoragePit() != NULL && GetStoragePit()->IsFunctional())
		{
			my_flock->RemoveLivingFromFlock(this, 1);
			my_flock->Shepherd = NULL;
			Flock* slaughterFlock = my_flock->SeperateLivingIntoNewFlock(animal, 1);
			slaughterFlock->AddLivingToFlock(this);
			slaughterFlock->Shepherd = this;
			slaughterFlock->FlockDistance = VILLAGER_SLAUGHTER_FLOCK_DISTANCE;
			slaughterFlock->FollowShepherd = true;
			ShepherdWaitTurns = 20;
			SetTopState(VILLAGER_STATE_SHEPHERD_CHECK_ANIMAL_FOR_SLAUGHTER);
			return true;
		}
	}
	ShepherdWaitTurns = 20;
	SetTopState(VILLAGER_STATE_SHEPHERD_DECIDE_WHAT_TO_DO_WITH_FLOCK);
	return false;
}

bool32_t Villager::ShepherdCheckAnimalForSlaughter()
{
	ShepherdWaitTurns--;
	Flock* my_flock = flock.Get();
	if ((int16_t)ShepherdWaitTurns > 0)
		return false;
	if (my_flock != NULL)
	{
		if (my_flock->Members.GetSize() < 2)
		{
			ShepherdWaitTurns = 20;
			SetTopState(VILLAGER_STATE_SHEPHERD_DECIDE_WHAT_TO_DO_WITH_FLOCK);
			return false;
		}
		Living* animal = SlaughterAnimalIsClose(VILLAGER_SLAUGHTER_CHECK_DISTANCE, this);
		if (animal != NULL)
		{
			if (GetStoragePit() == NULL)
				return false;
			if (!GetStoragePit()->IsFunctional())
				return false;
			MapCoords doorPos = GetStoragePit()->GetDoorPos();
			MapCoords movePos;
			float     dist = GUtils::GetDistanceInMetres(Pos, doorPos);
			if (dist > VILLAGER_SLAUGHTER_FAR_DISTANCE)
			{
				movePos = GUtils::GetPosAlongLine(Pos, doorPos, 1, 4);
				SetupMoveToWithHug(movePos, VILLAGER_STATE_SHEPHERD_CHECK_ANIMAL_FOR_SLAUGHTER);
			}
			else if (dist > VILLAGER_SLAUGHTER_NEAR_DISTANCE)
			{
				movePos = GUtils::GetPosAlongLine(Pos, doorPos, VILLAGER_SLAUGHTER_APPROACH_STEP);
				SetupMoveToWithHug(movePos, VILLAGER_STATE_SHEPHERD_CHECK_ANIMAL_FOR_SLAUGHTER);
			}
			else
			{
				ShepherdWaitTurns = 5;
				SetupMoveToWithHug(doorPos, VILLAGER_STATE_SHEPHERD_SLAUGHTER_ANIMAL);
			}
#ifdef VERSION_BW1WCI
			SetSpeed(animal->GetSpeed(), false);
#else
			SetSpeed(animal->speed, false);
#endif
			SetStateAnim();
			return true;
		}
		Living* member = my_flock->Members.GetFirst();
		SetGameAngle(GUtils::GetAngleFromXZ(Pos, member->Pos));
		ShepherdWaitTurns = 20;
	}
	else
	{
		ShepherdWaitTurns = 20;
		SetTopState(VILLAGER_STATE_SHEPHERD_DECIDE_WHAT_TO_DO_WITH_FLOCK);
	}
	return false;
}

bool32_t Villager::ShepherdSlaughterAnimal()
{
	ShepherdWaitTurns--;
	Flock* my_flock = flock.Get();
	if ((int16_t)ShepherdWaitTurns <= 0 && my_flock != NULL)
	{
		Living* animal = SlaughterAnimalIsClose(VILLAGER_SLAUGHTER_CLOSE_DISTANCE, this);
		if (animal != NULL)
		{
			my_flock->RemoveLivingFromFlock(animal, 1);
			PickupFood((short)animal->GetFoodValue(FOOD_TYPE_RESOURCE));
			animal->TurnsUntilNextStateChange = 0;
			animal->SetupMoveToPos(Pos, ANIMAL_STATE_DEAD);
			ShepherdNextState = VILLAGER_STATE_ARRIVES_AT_STORAGE_PIT_FOR_DROP_OFF;
			SetTopState(VILLAGER_STATE_SHEPHERD_WAIT_FOR_FLOCK);
		}
		ShepherdWaitTurns = 20;
	}
	return true;
}

Living* Villager::SlaughterAnimalIsClose(float max_dist, Living* exclude)
{
	if (flock.Get() != NULL)
		return flock->FindClosestFlockMember(Pos, max_dist, exclude);
	return NULL;
}

bool32_t Villager::ShepherdFetchStray()
{
	return true;
}
