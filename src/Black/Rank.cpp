#include "Rank.h"
#include "RankInfo.h"
#include "SquadInfo.h"

GSquadInfo GSquadInfo::Infos[GSQUAD_INFO_COUNT];

GBaseInfo* GSquadInfo::GetBaseInfo(uint32_t& num_infos)
{
	num_infos = GSQUAD_INFO_COUNT;
	return Infos;
}

GRankInfo GRankInfo::Infos[GRANK_INFO_COUNT];

GBaseInfo* GRankInfo::GetBaseInfo(uint32_t& num_infos)
{
	num_infos = GRANK_INFO_COUNT;
	return Infos;
}
