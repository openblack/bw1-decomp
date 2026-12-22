#include "MapCellConstants.h"
#include "GameTimeConstants.h"
#include "Villager.h"

#include "chlasm/GStates.h"

#include <math.h> /* For sqrt */

#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>

#include "Audio.h"
#include "Camera.h"
#include "Creche.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameInfo.h"
#include "Global.h"
#include "Rand.h"
#include "Town.h"
#include "Utils.h"
#include "VillagerInfo.h"

bool32_t Villager::ChildFollowsMother()
{
	MapCoords pos;
	if (CheckChild())
	{
		return true;
	}
	if (CheckChildTownDesires() == true)
	{
		return true;
	}
	if (ChildGotoCreche())
	{
		return true;
	}
	if (mother != NULL && mother->IsAvailable())
	{
		pos = mother->Pos;
	}
	else if (GetAbode() != NULL)
	{
		pos = GetAbode()->Pos;
	}
	else
	{
		CheckNeedNewAbode();
		return true;
	}
	float angle = GAME_FLOAT_RAND(57, TWO_PI);
	float distance = MetresPerMapCell * 0.5f;
	pos += GUtils::GetPosFromAngle(angle, distance);
	if (pos.IsNavigable())
	{
		SetupMoveToWithHug(pos, VILLAGER_STATE_CHILD_FOLLOWS_MOTHER);
	}
	return true;
}

uint32_t Villager::ChildGotoCreche()
{
	if (GetTown() != NULL)
	{
		Creche* creche = GetTown()->creche;
		if (creche != NULL && creche->IsFunctional())
		{
			SetupMoveToOnFootpath(*creche, creche->GetDoorPos(), VILLAGER_STATE_CHILD_AT_CRECHE);
			return true;
		}
	}
	return false;
}

// BW1W120 inlined BW1M119 inlined
static inline void OffsetPoint(LHPoint& point, float x, float y, float z)
{
	point.x += x;
	point.y += y;
	point.z += z;
}

// BW1W120 00757a50 BW1M119 0102d690
void GetNextDstPromemade(Creche* creche, long& state, MapCoords* dst, const MapCoords& pos)
{
	int line = state & 0xffff;
	int step = state >> 16;
	int lineCount = 0;

	LH3DMeshExtraMetrics* metrics = (LH3DMeshExtraMetrics*)creche->Game3dObject->GetMesh()->GetEMetricsData();
	if (metrics != NULL)
	{
		lineCount = metrics->Count / PROMENADE_POINTS_PER_LINE;
	}
	if (pos == creche->GetDoorPos())
	{
		line = GAME_RAND(107, lineCount);
		if (line < 0)
		{
			line = 0;
		}
		else if (line >= lineCount)
		{
			line = 0;
		}
		step = 0;
	}
	else
	{
		if (line < 0)
		{
			line = 0;
		}
		else if (line >= lineCount)
		{
			line = lineCount - 1;
		}
		step++;
		if (step < 0)
		{
			step = 0;
		}
		else if (step > PROMENADE_LAST_STEP)
		{
			step = 0;
			line = GAME_RAND(129, lineCount);
			if (line < 0)
			{
				line = 0;
			}
			else if (line >= lineCount)
			{
				line = 0;
			}
		}
	}

	int index =
		line * PROMENADE_POINTS_PER_LINE + (step > PROMENADE_POINTS_PER_LINE - 1 ? PROMENADE_LAST_STEP - step : step);
	if (lineCount != 0)
	{
		LHPoint point;
		creche->Game3dObject->GetExtraPos(index, &point);
		OffsetPoint(point, GAME_FLOAT_RAND(144, 1.0f) - 0.5f, 0.0f, GAME_FLOAT_RAND(144, 1.0f) - 0.5f);
		*dst = MapCoords(point);
	}
	else
	{
		*dst = creche->GetDoorPos();
	}
	state = step << 16 | line;
}

uint32_t Villager::CheckChildTownDesires()
{
	return CheckNeededForTownDesire();
}

bool32_t Villager::ChildAtCreche()
{
	MapCoords pos;
	if (CheckChild() == true)
	{
		return true;
	}
	Town* town = GetTown();
	if (town != NULL)
	{
		if (CheckChildTownDesires() == true)
		{
			return true;
		}
		Creche* creche = town->creche;
		float   sky = LH3DSky::Time2SkyType(GGameInfo::Info.GetVisualTime());
		if (creche != NULL && (sky > 1.2 || !creche->IsFunctional()))
		{
			Abode* abode = GetAbode();
			if (abode != NULL)
			{
				Villager* head = abode->villagers.head;
				if (head != NULL && (head->Flags & VILLAGER_FLAG_AT_HOME))
				{
					GoHome();
				}
			}
			else if (creche->IsTouching(this, CRECHE_TOUCH_DISTANCE))
			{
				GetNextDstPromemade(creche, PromenadeState, &pos, Pos);
				SetupMoveToPos(pos, VILLAGER_STATE_CHILD_AT_CRECHE);
			}
		}
		else if (creche != NULL)
		{
			long    sound[SOUND_KEY_LENGTH] = {0, 0, IMPACT_SOUND_HITTER_ABODE, 0, CRECHE_SOUND_EVENT_PROMENADE};
			LHPoint soundPos;
			creche->Get3DSoundPos(&soundPos);
			LHPoint camera;
			GGame::g_game->GetCamera()->GetPosition(camera);
			LHPoint toCamera(soundPos.x - camera.x, soundPos.y - camera.y, soundPos.z - camera.z);
			GGlobal::Global.audio->SamplePlayAnimEffect(
				creche, SquareRoot((toCamera.x * toCamera.x) + (toCamera.y * toCamera.y) + (toCamera.z * toCamera.z)),
				sound, 0, GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_EDITOR), 0, 0.0f, 0.0f);
			GetNextDstPromemade(creche, PromenadeState, &pos, Pos);
			SetupMoveToPos(pos, VILLAGER_STATE_CHILD_AT_CRECHE);
			return true;
		}
	}
	return false;
}

uint32_t Villager::CheckChild()
{
#ifdef VERSION_BW1WCI
	if (IsMotherAlive() == false)
	{
		mother = NULL;
	}
#endif
	if (IsChild() == false)
	{
		return GoHome();
	}
#ifndef VERSION_BW1WCI
	if (IsMotherAlive() == false)
	{
		mother = NULL;
	}
#endif
	if (IsHungry())
	{
		return GoHome();
	}
	return false;
}

bool32_t Villager::ChildDecideWhatToDo()
{
	if (CheckChild() != true && CheckChildTownDesires() != true && ChildGotoCreche() == false)
	{
		SetTopState(VILLAGER_STATE_CHILD_FOLLOWS_MOTHER);
	}
	return true;
}

bool32_t Villager::CheckChildActivity()
{
	ChildDecideWhatToDo();
	return true;
}

bool32_t Villager::ChildBecomesAdult()
{
	mother = NULL;
	CheckNeedNewAbode();
	SetTopState(VILLAGER_STATE_GO_HOME_AND_CHANGE);
	return true;
}

bool32_t Villager::IsMotherAlive()
{
	Villager* m = mother;
	if (m != NULL && m->IsAvailable() == 1 &&
	    ((const GVillagerInfo*)m->info)->TribeType == ((const GVillagerInfo*)info)->TribeType && m->IsAMother() == 1 &&
	    (m->status & 1) != 1)
	{
		return true;
	}
	return false;
}

bool32_t Villager::CheckNeedNewAbode()
{
#if defined(VERSION_BW1W100)
	if (GetSpouse() != NULL)
	{
		return false;
	}
#endif
	if (!IsChild())
	{
		if (GetAbode() == NULL || GetAbode()->IsTooCrowded())
		{
			if (GetTown() != NULL)
			{
				float score = 0.0f;
				if (GetAbode() != NULL)
				{
					score = GetAbode()->CalculateScoreForAddingVillagerToAbode(this);
				}
				Abode* found = GetTown()->FindAbodeWithSpaceInTown(this, score);
				if (found != NULL && MoveVillagerToAbode(found) == true)
				{
					if (IsVillagerAvailable())
					{
						SetTopState(VILLAGER_STATE_GO_HOME);
					}
					return true;
				}
				if (!GetTown()->IsVillagerInHomelessList(this))
				{
					MakeHomeless();
				}
				return true;
			}
			VagrantStart();
			return true;
		}
	}
	return false;
}

bool32_t Villager::MoveVillagerToAbode(Abode* abode)
{
	if (IsChild())
	{
		if (abode->GetRoomLeftForChildren() <= 0)
		{
			return false;
		}
	}
	else
	{
		if (abode->GetRoomLeftForAdults() <= 0)
		{
			return false;
		}
	}
	ForceMoveVillagerToAbode(abode);
	return true;
}

uint32_t Villager::MakeChildOrphaned(Villager* dead_villager)
{
	if (mother == dead_villager)
	{
		if (IsVillagerAvailable())
		{
			SetTopState(VILLAGER_STATE_MORN_DEATH);
		}
		mother = NULL;
		return true;
	}
	return false;
}
