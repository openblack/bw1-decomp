#include "Rank.h"
#include "MobileWallHug.h"
#include "SquadInfo.h"
#include "RankInfo.h"
#include "Utils.h"

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

GSquadInfo GSquadInfo::Infos[GSQUAD_INFO_COUNT];
GRankInfo  GRankInfo::Infos[GRANK_INFO_COUNT];

GSquadInfo* Rank::SquadInfo;
Rank*       Rank::SquadLeader;
uint32_t    Rank::SquadSize;
bool32_t    Rank::CreateRanks;

#ifndef VERSION_BW1W100
GRankInfo* Rank::GetInfo()
{
	return &GRankInfo::GetInfo()[InfoIndex];
}

bool32_t Rank::StartSquad(uint32_t squad_index, bool32_t create_ranks)
{
	SquadSize = 0;
	SquadLeader = NULL;
	SquadInfo = &GSquadInfo::GetInfo()[squad_index];
	CreateRanks = create_ranks;
	return true;
}

Rank* Rank::AddToSquad(MobileWallHug* mobile, Rank* rank)
{
	uint32_t   infoIndex = SquadInfo->Ranks[SquadSize % SquadInfo->NumRanks];
	GRankInfo* info = &GRankInfo::GetInfo()[infoIndex];
	uint16_t   angle = 0;
	long       distance = 0;
	MapCoords  pos;
	if (SquadLeader != NULL)
	{
		pos = SquadLeader->Mobile->Pos;
		if (info->Angle != 0)
		{
			pos.AddToWholeX(GUtils::GetXByAngleHugeDistance(info->Angle, info->Distance));
			pos.AddToWholeZ(GUtils::GetZByAngleHugeDistance(info->Angle, info->Distance));
		}
		pos.AddToWholeX(
			GUtils::GetXByAngleHugeDistance(GAME_ANGLE_HALF_TURN, SquadSize / SquadInfo->NumRanks * info->RowSpacing));
		pos.AddToWholeZ(
			GUtils::GetZByAngleHugeDistance(GAME_ANGLE_HALF_TURN, SquadSize / SquadInfo->NumRanks * info->RowSpacing));
		angle = GUtils::GetAngleFromXZ(SquadLeader->Mobile->Pos, pos);
		distance = SquadLeader->Mobile->Pos.GetWholeDistance(pos);
	}
	if (CreateRanks)
	{
		rank = NEW(54) Rank(infoIndex, mobile, angle, distance, SquadLeader, true);
		if (rank != NULL)
		{
			rank->SquadIndex = SquadSize;
			if (SquadSize++ == 0)
				SquadLeader = rank;
		}
		return rank;
	}
	rank->Init(angle, distance, SquadLeader);
	if (SquadSize++ == 0)
		SquadLeader = rank;
	return rank;
}

bool32_t Rank::EndSquad()
{
	return true;
}

Rank::Rank(uint32_t info_index, MobileWallHug* mobile, uint32_t angle, uint32_t distance, Rank* leader,
           bool32_t move_to_pos)
{
	MapCoords pos;
	Mobile.Set(mobile);
	InfoIndex = info_index;
	Init(angle, distance, leader);
	if (move_to_pos)
	{
		pos = GetPos();
		if (Mobile->IsObjectInMap())
			Mobile->ActualMoveMapObject(pos);
		else
			Mobile->Pos = pos;
	}
}

void Rank::Init(uint32_t angle, uint32_t distance, Rank* leader)
{
	Angle = angle;
	Distance = distance;
	if (leader != NULL)
	{
		Leader.Set(leader);
	}
	else
	{
		Distance = 0;
		Angle = 0;
		Leader.Set(this);
	}
}

LIVING_STATES Rank::Process()
{
	if (this != Leader.Get())
	{
		if (Leader->Mobile->IsAvailable() != true)
			return LIVING_MOVE_ON_PATH;
		switch (IsInPos())
		{
		case false:
			MoveToPos();
			break;
		case true:
			FaceLeaderDirection();
			break;
		}
	}
	return LIVING_MOVE_TO_POS;
}

int Rank::MoveToPos()
{
	MapCoords  pos = GetPos();
	MapCoords* destination = Mobile->GetDestPos();
	if (pos.WholeX() != destination->WholeX() || pos.WholeZ() != destination->WholeZ() ||
	    pos.Altitude() != destination->Altitude())
		Mobile->SetupMobileMoveToPos(pos);
	return Mobile->MoveTo();
}

bool32_t Rank::FaceLeaderDirection()
{
	Mobile->SetGameAngle(Leader->Mobile->GetGameAngle());
	return true;
}

MapCoords Rank::GetPos()
{
	uint16_t  angle = Leader->Mobile->GetGameAngle() + Angle;
	MapCoords pos = Leader->Mobile->Pos;
	angle &= GAME_ANGLE_MASK;
	pos.AddToWholeX(GUtils::GetXByAngleHugeDistance(angle, Distance));
	pos.AddToWholeZ(GUtils::GetZByAngleHugeDistance(angle, Distance));
	return pos;
}

bool32_t Rank::IsInPos()
{
	uint32_t distance = GetPos().GetWholeDistance(Mobile->Pos);
#ifdef VERSION_BW1WCI
	return Mobile->GetSpeed() >= distance;
#else
	return Mobile->speed >= distance;
#endif
}
#endif
