#include "MPFEStartGameData.h"

#include <stdio.h>
#include <string.h>
#include <io.h>

#include <Lionhead/LHMultiplayer/ver4.0/LHNetUtils.h>
#include <wchar.h>

#include "MPFEAskForTeamDetailsMessage.h"
#include "MPFEChangedTeamRequestMessage.h"
#include "MPFEData.h"
#include "MPFEMessageObject.h"
#include "MPFEPlayerDetails.h"
#include "MPFEResetClan.h"
#include "MPFEUserTeamList.h"

// BW1W120 00632b40 BW1M119 inlined
static float GetProfileAlignment();

MPFEStartGameData::MPFEStartGameData()
{
	MemoryData = NULL;
	CreatureData = NULL;
	ClanBitmapData = NULL;
	MemoryLength = 0;
	CreatureLength = 0;
	ClanBitmapLength = 0;
	Alignment = 0;
	LocalCreature = false;
}

void MPFEStartGameData::DecodeData(char* data)
{
#if defined(VERSION_BW1WCI)
	Alignment = *(float*)data;
	data += sizeof(float);
	CreatureLength = *(unsigned long*)data;
	data += sizeof(unsigned long);
	MemoryLength = *(unsigned long*)data;
	data += sizeof(unsigned long);
	ClanBitmapLength = *(unsigned long*)data;
	data += sizeof(unsigned long);
	ClanBitmapData = new char[ClanBitmapLength];
	MemoryData = new char[MemoryLength];
	if (CreatureLength != 0)
	{
		CreatureData = new char[CreatureLength];
	}
	else
	{
		CreatureData = NULL;
	}
	if (CreatureData != NULL)
	{
		memcpy(CreatureData, data, CreatureLength);
	}
	data += CreatureLength;
	memcpy(MemoryData, data, MemoryLength);
	data += MemoryLength;
	memcpy(ClanBitmapData, data, ClanBitmapLength);
	data += ClanBitmapLength;
	TykeLength = *(unsigned long*)data;
	data += sizeof(unsigned long);
	if (TykeLength != 0)
	{
		TykeData = new char[TykeLength];
	}
	else
	{
		TykeData = NULL;
	}
	if (TykeData != NULL)
	{
		memcpy(TykeData, data, TykeLength);
	}
#else
	Alignment = *(float*)data;
	data += sizeof(float);
	CreatureLength = *(unsigned long*)data;
	data += sizeof(unsigned long);
	MemoryLength = *(unsigned long*)data;
	data += sizeof(unsigned long);
	ClanBitmapLength = *(unsigned long*)data;
	data += sizeof(unsigned long);
	ClanBitmapData = new char[ClanBitmapLength];
	if (CreatureLength != 0)
	{
		CreatureData = new char[CreatureLength];
	}
	else
	{
		CreatureData = NULL;
	}
	MemoryData = new char[MemoryLength];
	memcpy(CreatureData, data, CreatureLength);
	data += CreatureLength;
	memcpy(MemoryData, data, MemoryLength);
	memcpy(ClanBitmapData, data + MemoryLength, ClanBitmapLength);
#endif
}

void MPFEStartGameData::DecodeDataWithoutCreature(char* data)
{
#if defined(VERSION_BW1WCI)
	Alignment = *(float*)data;
	data += sizeof(float);
	CreatureLength = *(unsigned long*)data;
	data += sizeof(unsigned long);
	MemoryLength = *(unsigned long*)data;
	data += sizeof(unsigned long);
	if (CreatureLength != 0)
	{
		CreatureData = new char[CreatureLength];
	}
	else
	{
		CreatureData = NULL;
	}
	if (CreatureData != NULL)
	{
		memcpy(CreatureData, data, CreatureLength);
	}
	data += CreatureLength;
	MemoryData = new char[MemoryLength];
	memcpy(MemoryData, data, MemoryLength);
	TykeLength = *(unsigned long*)data;
	data += sizeof(unsigned long);
	if (TykeLength != 0)
	{
		TykeData = new char[TykeLength];
	}
	else
	{
		TykeData = NULL;
	}
	if (TykeData != NULL)
	{
		memcpy(TykeData, data, TykeLength);
	}
#else
	Alignment = *(float*)data;
	data += sizeof(float);
	CreatureLength = *(unsigned long*)data;
	data += sizeof(unsigned long);
	MemoryLength = *(unsigned long*)data;
	data += sizeof(unsigned long);
	if (CreatureLength != 0)
	{
		CreatureData = new char[CreatureLength];
	}
	else
	{
		CreatureData = NULL;
	}
	MemoryData = new char[MemoryLength];
	memcpy(CreatureData, data, CreatureLength);
	memcpy(MemoryData, data + CreatureLength, MemoryLength);
#endif
}

#if defined(VERSION_BW1WCI)
char* MPFEStartGameData::EncodeDataCreatureFile(char* path, char* tyke_path, char* user_data,
                                                unsigned long user_data_size, char* bitmap, unsigned long bitmap_size,
                                                unsigned long* size)
{
	float         alignment;
	char*         creature = NULL;
	unsigned long creature_size = 0;
	char*         tyke = NULL;
	unsigned long tyke_size = 0;
	FILE*         file = fopen(path, "rb");
	if (file != NULL)
	{
		creature_size = filelength(fileno(file));
		creature = new char[creature_size];
		fread(creature, creature_size, 1, file);
		fclose(file);
	}
	if (tyke_path != NULL)
	{
		FILE* tyke_file = fopen(tyke_path, "rb");
		if (tyke_file != NULL)
		{
			tyke_size = filelength(fileno(tyke_file));
			tyke = new char[tyke_size];
			fread(tyke, tyke_size, 1, tyke_file);
			fclose(tyke_file);
		}
	}
	unsigned long total_size = creature_size + tyke_size + user_data_size + bitmap_size + sizeof(float) +
	                           3 * sizeof(unsigned long) + sizeof(unsigned long);
	char*         result = new char[total_size];
	char*         dest = result;
	alignment = GetProfileAlignment();
	memcpy(dest, &alignment, sizeof(float));
	dest += sizeof(float);
	*(unsigned long*)dest = creature_size;
	dest += sizeof(unsigned long);
	*(unsigned long*)dest = user_data_size;
	dest += sizeof(unsigned long);
	*(unsigned long*)dest = bitmap_size;
	dest += sizeof(unsigned long);
	if (creature != NULL)
	{
		memcpy(dest, creature, creature_size);
		dest += creature_size;
	}
	memcpy(dest, user_data, user_data_size);
	dest += user_data_size;
	if (bitmap != NULL)
	{
		memcpy(dest, bitmap, bitmap_size);
		dest += bitmap_size;
	}
	*(unsigned long*)dest = tyke_size;
	dest += sizeof(unsigned long);
	if (tyke != NULL && tyke_size != 0)
	{
		memcpy(dest, tyke, tyke_size);
	}
	delete creature;
	delete tyke;
	*size = total_size;
	return result;
}
#else
char* MPFEStartGameData::EncodeDataCreatureFile(char* path, char* user_data, unsigned long user_data_size, char* bitmap,
                                                unsigned long bitmap_size, unsigned long* size)
{
	float         alignment;
	char*         creature = NULL;
	unsigned long creature_size = 0;
	FILE*         file = fopen(path, "rb");
	if (file != NULL)
	{
		creature_size = filelength(fileno(file));
		creature = new char[creature_size];
		fread(creature, creature_size, 1, file);
		fclose(file);
	}
	unsigned long total_size = creature_size + user_data_size + bitmap_size + sizeof(float) + 3 * sizeof(unsigned long);
	char*         result = new char[total_size];
	char*         dest = result;
	alignment = GetProfileAlignment();
	memcpy(dest, &alignment, sizeof(float));
	dest += sizeof(float);
	*(unsigned long*)dest = creature_size;
	dest += sizeof(unsigned long);
	*(unsigned long*)dest = user_data_size;
	dest += sizeof(unsigned long);
	*(unsigned long*)dest = bitmap_size;
	dest += sizeof(unsigned long);
	if (creature != NULL)
	{
		memcpy(dest, creature, creature_size);
		dest += creature_size;
	}
	memcpy(dest, user_data, user_data_size);
	dest += user_data_size;
	if (bitmap != NULL)
	{
		memcpy(dest, bitmap, bitmap_size);
	}
	*size = total_size;
	return result;
}
#endif

static float GetProfileAlignment()
{
	double value = 0.0;
	LHNetGetCurrentProfileDouble("LoveBuckets", &value);
	float alignment = value;
	if (alignment > 1.0f)
	{
		alignment = 1.0f;
	}
	else if (alignment < -1.0f)
	{
		alignment = -1.0f;
	}
	return alignment;
}

#if defined(VERSION_BW1WCI)
char* MPFEStartGameData::EncodeDataCreatureMemory(float alignment, char* creature, unsigned long creature_size,
                                                  char* tyke, unsigned long tyke_size, char* user_data,
                                                  unsigned long user_data_size, char* bitmap, unsigned long bitmap_size,
                                                  unsigned long* size)
{
	unsigned long total_size = creature_size + tyke_size + user_data_size + bitmap_size + sizeof(float) +
	                           3 * sizeof(unsigned long) + sizeof(unsigned long);
	char*         result = new char[total_size];
	char*         dest = result;
	*(float*)dest = alignment;
	dest += sizeof(float);
	*(unsigned long*)dest = creature_size;
	dest += sizeof(unsigned long);
	*(unsigned long*)dest = user_data_size;
	dest += sizeof(unsigned long);
	*(unsigned long*)dest = bitmap_size;
	dest += sizeof(unsigned long);
	memcpy(dest, creature, creature_size);
	dest += creature_size;
	if (tyke != NULL)
	{
		memcpy(dest, tyke, tyke_size);
		dest += tyke_size;
	}
	memcpy(dest, user_data, user_data_size);
	dest += user_data_size;
	if (bitmap != NULL)
	{
		memcpy(dest, bitmap, bitmap_size);
		dest += bitmap_size;
	}
	*(unsigned long*)dest = tyke_size;
	dest += sizeof(unsigned long);
	if (tyke != NULL && tyke_size != 0)
	{
		memcpy(dest, &tyke, tyke_size);
	}
	*size = total_size;
	return result;
}
#else
char* MPFEStartGameData::EncodeDataCreatureMemory(float alignment, char* creature, unsigned long creature_size,
                                                  char* user_data, unsigned long user_data_size, char* bitmap,
                                                  unsigned long bitmap_size, unsigned long* size)
{
	unsigned long total_size = creature_size + user_data_size + bitmap_size + sizeof(float) + 3 * sizeof(unsigned long);
	char*         result = new char[total_size];
	char*         dest = result;
	*(float*)dest = alignment;
	dest += sizeof(float);
	*(unsigned long*)dest = creature_size;
	dest += sizeof(unsigned long);
	*(unsigned long*)dest = user_data_size;
	dest += sizeof(unsigned long);
	*(unsigned long*)dest = bitmap_size;
	dest += sizeof(unsigned long);
	memcpy(dest, creature, creature_size);
	dest += creature_size;
	memcpy(dest, user_data, user_data_size);
	dest += user_data_size;
	if (bitmap != NULL)
	{
		memcpy(dest, bitmap, bitmap_size);
	}
	*size = total_size;
	return result;
}
#endif

char* MPFEStartGameData::EncodeDataCreatureMemoryForUploading(char* creature, unsigned long creature_size,
                                                              char* user_data, unsigned long user_data_size,
                                                              float alignment, unsigned long* size)
{
#if defined(VERSION_BW1WCI)
	unsigned long total_size =
		creature_size + user_data_size + sizeof(float) + 2 * sizeof(unsigned long) + sizeof(unsigned long);
#else
	unsigned long total_size = creature_size + user_data_size + sizeof(float) + 2 * sizeof(unsigned long);
#endif
	char* result = new char[total_size];
	char* dest = result;
	*(float*)dest = alignment;
	dest += sizeof(float);
	*(unsigned long*)dest = creature_size;
	dest += sizeof(unsigned long);
	*(unsigned long*)dest = user_data_size;
	dest += sizeof(unsigned long);
	memcpy(dest, creature, creature_size);
	dest += creature_size;
	memcpy(dest, user_data, user_data_size);
#if defined(VERSION_BW1WCI)
	dest += user_data_size;
	*(unsigned long*)dest = 0;
#endif
	*size = total_size;
	return result;
}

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
