#include "ColourConstants.h" /* For White */
#include "MPFEMessageObject.h"

#include <stdio.h>  /* For swprintf, swscanf */
#include <string.h> /* For wcscat */

#include <Lionhead/LH3DLib/development/LH3DText.h>      /* For CHAR2WCHAR */
#include <Lionhead/LHLib/ver5.0/LHLinkedListIterator.h> /* For class LHLinkedListIterator */
#include <Lionhead/LHLib/ver5.0/LHOrderedLinkedList.h>  /* For LHOrderedLinkedListIterator */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>            /* For LHSPrintfW */

#include "FrontEnd.h"                      /* For WCHAR2CHAR */
#include "MPFEAskForTeamDetailsMessage.h"  /* For MPFEAskForTeamDetailsMessage */
#include "MPFEChangedTeamRequestMessage.h" /* For MPFEChangedTeamRequestMessage */
#include "MPFEChannelDetails.h"            /* For struct MPFEChannelDetails */
#include "MPFEData.h"                      /* For MPFEData::Data */
#include "MPFENumberCodec.h"               /* For MPFENumberCodec */
#include "MPFEPlayerDetails.h"             /* For struct MPFEPlayerDetails */
#include "MPFEResetClan.h"                 /* For MPFEResetClan */
#include "MPFEUserTeamList.h"              /* For MPFEUserTeamList */

// BW1W120 00d410a8 BW1M119 null
static uint32_t UnusedStatic = 0;
// BW1W120 00d410ac BW1M119 null
static uint32_t UnusedStatic2 = 0;

MPFEChangedTeamRequestMessage::MPFEChangedTeamRequestMessage(TeamEnums team)
{
	Message = new wchar_t[10];
	swprintf(Message, L"%c%u", GetMessageCode(SPECIAL_MESSAGE_TYPE_CHANGED_TEAM_REQUEST), team);
}

void MPFEChangedTeamRequestMessage::ProcessIncoming(wchar_t* message, MPFEPlayerDetails* from)
{
	TeamEnums team;
	if (MPFEData::Data.GetLocalPlayer()->IsHost && !MPFEData::Data.StartGameRequested)
	{
		swscanf(message, L"%u", &team);
		if (MPFEData::Data.Teams[team].GetSize() <= MPFE_MAX_PLAYERS_PER_TEAM)
		{
			if (from->IsTeamLeader && from->Team != TEAM_UNASSIGNED)
			{
				MPFEResetClan resetClan(from->Team);
				resetClan.Send(NULL);
			}
			from->AssignToTeam(team);
			MPFEData::Data.TeamsChanged = true;
			MPFEData::Data.D2A_RefreshTeams();
		}
	}
}

MPFEUserTeamList::MPFEUserTeamList()
{
	MPFEData::Data.TeamListSequence++;
	Message = new wchar_t[MPFEData::Data.CurrentChannel->NumPlayers * MPFE_USER_TEAM_LIST_PLAYER_LENGTH + 10];
	LHLinkedList<MPFEPlayerDetails*> players;
	for (int team = 0; team < MPFEData::MAX_TEAMS; team++)
	{
		for (LHOrderedLinkedListIterator<MPFEPlayerDetails> it(MPFEData::Data.Teams[team]); it.MoreToDo(); it++)
		{
			MPFEPlayerDetails* player = it.Get();
			players.AddToLast(player);
		}
	}
	swprintf(Message, L"%c%u:%s:", GetMessageCode(SPECIAL_MESSAGE_TYPE_USER_TEAM_LIST), MPFEData::Data.TeamListSequence,
	         CHAR2WCHAR(MPFENumberCodec(players.count).GetString()));
	for (LHLinkedListIterator<MPFEPlayerDetails*> it = players.GetStart(); it; it++)
	{
		MPFENumberCodec idCodec(it.Get()->DatabaseID);
		char*           idText = idCodec.GetString();
		unsigned long   team = it.Get()->Team & MPFE_USER_TEAM_LIST_FIELD_MASK;
		unsigned long   teamNumber = it.Get()->TeamNumber & MPFE_USER_TEAM_LIST_FIELD_MASK;
		unsigned long   playerNumber = it.Get()->PlayerNumber & MPFE_USER_TEAM_LIST_FIELD_MASK;
		unsigned long   details = (((playerNumber << 5) | teamNumber) << 5) | team;
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
		details |= it.Get()->HasCreature << 15;
#endif
		MPFENumberCodec detailsCodec(details);
		char*           detailsText = detailsCodec.GetString();
		wcscat(Message, LHSPrintfW(L"%s:%s:", (wchar_t*)LHSPrintfW(L"%s", CHAR2WCHAR(idText)),
		                           (wchar_t*)LHSPrintfW(L"%s", CHAR2WCHAR(detailsText))));
	}
	players.RemoveAll();
}

void MPFEUserTeamList::ProcessIncoming(wchar_t* message, MPFEPlayerDetails* from)
{
	wchar_t       countText[9] = {0};
	unsigned long length = 0;
	unsigned long position = 0;
	unsigned long sequence;
	while (message[position] != L':')
	{
		countText[position] = message[position];
		position++;
	}
	swscanf(message, L"%u:", &sequence);
	if (sequence > MPFEData::Data.TeamListSequence)
	{
		MPFEData::Data.TeamListSequence = sequence;
		position++;
		while (message[position] != L':')
		{
			countText[length] = message[position];
			position++;
			length++;
		}
		countText[length] = L'\0';
		MPFENumberCodec countCodec(WCHAR2CHAR(countText));
		unsigned long   numPlayers = countCodec.GetNumber();
		MPFEData::Data.HaveTeamList = true;
		if (!from->IsHost)
		{
			return;
		}
		if (numPlayers != 0)
		{
			position++;
			for (unsigned long i = 0; i < numPlayers; i++)
			{
				unsigned long idEnd = position;
				while (message[idEnd] != L':')
				{
					idEnd++;
				}
				message[idEnd] = L'\0';
				idEnd++;
				unsigned long detailsEnd = idEnd;
				while (message[detailsEnd] != L':')
				{
					detailsEnd++;
				}
				message[detailsEnd] = L'\0';
				MPFENumberCodec    idCodec(WCHAR2CHAR(&message[position]));
				MPFENumberCodec    detailsCodec(WCHAR2CHAR(&message[idEnd]));
				unsigned long      details = detailsCodec.GetNumber();
				TeamEnums          team = (TeamEnums)(details & MPFE_USER_TEAM_LIST_FIELD_MASK);
				unsigned long      teamNumber = (details >> 5) & MPFE_USER_TEAM_LIST_FIELD_MASK;
				unsigned long      playerNumber = (details >> 10) & MPFE_USER_TEAM_LIST_FIELD_MASK;
				MPFEPlayerDetails* player =
					MPFEData::Data.GetPlayerDetailsFromDatabaseID(LH_USER_ID(idCodec.GetNumber()));
				if (player != NULL)
				{
					player->FillDetails(team, teamNumber, playerNumber);
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
					player->HasCreature = (details >> 15) != 0;
#endif
				}
				position = detailsEnd + 1;
			}
		}
		MPFEData::Data.D2A_RefreshTeams();
	}
}

MPFEAskForTeamDetailsMessage::MPFEAskForTeamDetailsMessage()
{
	Message = new wchar_t[10];
	swprintf(Message, L"%c", GetMessageCode(SPECIAL_MESSAGE_TYPE_ASK_FOR_TEAM_DETAILS));
}

void MPFEAskForTeamDetailsMessage::ProcessIncoming(wchar_t* message, MPFEPlayerDetails* from)
{
	if (MPFEData::Data.IsHost)
	{
		MPFEUserTeamList teamList;
		teamList.Send(from);
	}
}
