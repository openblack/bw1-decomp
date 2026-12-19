#include "CellSize.h" /* For CellSize, ahead of PI in .rdata */
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "TimerConstants.h"
#include "ColourConstants.h"   /* For White */
#include "GameTimeConstants.h" /* For SecondsPerYear */

#include "MultiplayerDatabase.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For memcpy, memset, strlen */
#include <uchar.h>  /* For char16_t, used by LHNetBase.h */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For operator new(size_t, const char*, uint32_t) */
#include <Lionhead/LHMultiplayer/ver4.0/LHDatabase.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHPlayer.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHSession.h>

#include "Alignment.h"         /* For GAlignment */
#include "Creature.h"          /* For Creature::SaveMindToMemory */
#include "CreatureDatabase.h"  /* For class CreatureDatabase */
#include "Game.h"              /* For GGame::g_game */
#include "GameStats.h"         /* For GameStats::GetDatabaseStatsString */
#include "Interface.h"         /* For GInterface */
#include "InterfaceStatus.h"   /* For GInterfaceStatus::GetInterface */
#include "LHNetBase.h"         /* For LHNetBase::Instance */
#include "MPFEStartGameData.h" /* For MPFEStartGameData::EncodeDataCreatureMemoryForUploading */
#include "StatsDatabase.h"     /* For class StatsDatabase */
#include "ZipData.h"           /* For class ZipData */

#include "CreatureAttitudeConstants.h"

#if defined(VERSION_BW1W100) || defined(VERSION_BW1W110)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - ((line) < 184 ? 0 : 2))
#endif

MultiplayerDatabase::MultiplayerDatabase()
{
	Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
	Transaction = NULL;
	Info = NEW(22) DBInfo;
}

MultiplayerDatabase::~MultiplayerDatabase()
{
	DeleteTransaction();
	delete Info;
}

void MultiplayerDatabase::Stop()
{
	if (Status == MULTIPLAYER_DATABASE_RESULT_PENDING)
	{
		Info->Reset();
		Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
		DeleteTransaction();
	}
}

void MultiplayerDatabase::DeleteTransaction()
{
	if (Transaction != NULL)
	{
		delete[] Transaction;
		Transaction = NULL;
	}
}

void MultiplayerDatabase::FreeResult(int status)
{
	if (status != DBSTATUS_ERROR)
	{
		unsigned long numRows = 0;
		unsigned long numColumns = 0;
		char**        data;
		if (db_get_result(Info, &numColumns, &numRows, &data) == LH_OK && numColumns != 0)
		{
			db_free_data(data);
		}
	}
}

uint32_t MultiplayerDatabase::ReceiveReturnData()
{
	return 0;
}

uint32_t MultiplayerDatabase::Refresh()
{
	uint32_t result;
	if (Status == MULTIPLAYER_DATABASE_RESULT_IDLE)
	{
		return MULTIPLAYER_DATABASE_RESULT_IDLE;
	}
	DBSTATUS status = db_get_status_async(Info);
	switch (status)
	{
	case DBSTATUS_COMPLETE:
		result = MULTIPLAYER_DATABASE_RESULT_COMPLETE;
		Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
		ReceiveReturnData();
		FreeResult(status);
		DeleteTransaction();
		break;
	case DBSTATUS_ERROR:
		Info->Reset();
		result = MULTIPLAYER_DATABASE_RESULT_ERROR;
		Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
		DeleteTransaction();
		break;
	case DBSTATUS_PENDING:
		return Status = MULTIPLAYER_DATABASE_RESULT_PENDING;
	}
	return result;
}

CreatureDatabase::CreatureDatabase() {}

uint32_t CreatureDatabase::Send()
{
	unsigned long clanId = GGame::g_game->MyInterface()->player->ClanID;
	bool          isLeader = GGame::g_game->GetMyLHPlayer() == GGame::g_game->GetTeamLeaderLHPlayer();
	Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
	if (clanId == 0 || !isLeader)
	{
		return MULTIPLAYER_DATABASE_RESULT_IDLE;
	}

	Stop();
	DeleteTransaction();
#if defined(VERSION_BW1W100) || defined(VERSION_BW1W110)
	Creature*     creature = GGame::g_game->players[GGame::g_game->PlayerIndex].GetCreature();
	char*         mindData = NULL;
	unsigned long mindDataLength = creature->SaveMindToMemory(&mindData);
#endif
	float         alignment = GGame::g_game->players[GGame::g_game->PlayerIndex].alignment->Value;
	unsigned long userDataLength = GGame::g_game->players[GGame::g_game->PlayerIndex]
	                                   .GetLeaderInterfaceStatus()
	                                   ->GetInterface()
	                                   ->player->UserDataLen;
	char*         userData = (char*)GGame::g_game->players[GGame::g_game->PlayerIndex]
	                             .GetLeaderInterfaceStatus()
	                             ->GetInterface()
	                             ->player->UserData;
	unsigned long memoryLength;
#if defined(VERSION_BW1W100) || defined(VERSION_BW1W110)
	char* memory = MPFEStartGameData::EncodeDataCreatureMemoryForUploading(mindData, mindDataLength, userData,
	                                                                       userDataLength, alignment, &memoryLength);
#else
	char* memory = MPFEStartGameData::EncodeDataCreatureMemoryForUploading(
		GPlayer::CreatureMindData, GPlayer::CreatureMindDataLength, userData, userDataLength, alignment, &memoryLength);
#endif

	ZipData zip;
	zip.SetUncompressedData(memory, memoryLength);
	char*         encoded;
	unsigned long encodedLength;
	LHWebEncode(zip.CompressedData, zip.CompressedSize, &encoded, &encodedLength);
	Transaction = NEW(184) char[encodedLength + 50];
	memset(Transaction, 0, encodedLength + 50);
	sprintf(Transaction, "!!CFILE:ENC_NO:CLAN_%d:DATA:", clanId);
	memcpy(Transaction + strlen(Transaction), encoded, encodedLength);
	LHWebEncodingFreePtr(encoded);
	delete[] memory;

	if (db_execute_transaction_async(Info, Transaction, LHNetBase::Instance.User, NULL) != DBSTATUS_ERROR)
	{
		Status = MULTIPLAYER_DATABASE_RESULT_PENDING;
		return MULTIPLAYER_DATABASE_RESULT_PENDING;
	}
	return MULTIPLAYER_DATABASE_RESULT_IDLE;
}

StatsDatabase::StatsDatabase() {}

uint32_t StatsDatabase::Send()
{
	Stop();
	if ((LHNetBase::Instance.Session != NULL && !LHNetBase::Instance.Session->MessageServerRunningHere()) ||
	    !GGame::g_game->GameOver)
	{
		Status = MULTIPLAYER_DATABASE_RESULT_IDLE;
		return MULTIPLAYER_DATABASE_RESULT_IDLE;
	}
	Transaction = GGame::g_game->players[GGame::g_game->PlayerIndex].game_stats->GetDatabaseStatsString();
	if (db_execute_transaction_async(Info, Transaction, LHNetBase::Instance.User, NULL) != DBSTATUS_ERROR)
	{
		return Status = MULTIPLAYER_DATABASE_RESULT_PENDING;
	}
	Info->Reset();
	return MULTIPLAYER_DATABASE_RESULT_ERROR;
}
