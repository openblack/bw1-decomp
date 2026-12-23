#include "ColourConstants.h" /* For White */
#include "MPFEChangedTykeStatus.h"

#ifdef VERSION_BW1WCI
#include <stdio.h> /* For swprintf, swscanf */

#include "MPFEChannelDetails.h" /* For struct MPFEChannelDetails */
#include "MPFEData.h"           /* For MPFEData::Data */
#include "MPFEPlayerDetails.h"  /* For struct MPFEPlayerDetails */
#include "MPFEUserTeamList.h"   /* For MPFE_USER_TEAM_LIST_PLAYER_LENGTH */

// BW1WCI 00dc2270 BW1MCI119 null
static uint32_t UnusedStatic = 0;
// BW1WCI 00dc2274 BW1MCI119 null
static uint32_t UnusedStatic2 = 0;

MPFEChangedTykeStatus::MPFEChangedTykeStatus()
{
	Message = new wchar_t[MPFEData::Data.CurrentChannel->NumPlayers * MPFE_USER_TEAM_LIST_PLAYER_LENGTH + 10];
	bool32_t enabled = MPFEData::Data.TykeEnabled == true;
	swprintf(Message, L"%c%u", GetMessageCode(SPECIAL_MESSAGE_TYPE_CHANGED_TYKE_STATUS), enabled);
}

void MPFEChangedTykeStatus::ProcessIncoming(wchar_t* message, MPFEPlayerDetails* from)
{
	unsigned long enabled;
	swscanf(message, L"%u:", &enabled);
	from->TykeEnabled = enabled == true;
	MPFEData::Data.D2A_RefreshTeams();
}
#endif
