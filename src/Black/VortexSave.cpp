#include "VortexSave.h"

#include <stdio.h>   /* For sprintf */
#include <string.h>  /* For strcpy, strlen */
#include <windows.h> /* For CopyFileA */

#include <LHALL/Released/Headers/LHReleasedOSFile.h> /* For class LHReleasedOSFile */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>          /* For LHSys::TheSystem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */

#include "Game.h"
#include "GameOSFile.h"
#include "Object.h"
#include "Player.h"
#include "Setup.h"

VortexSave::VortexSave()
{
	GlobalSaveCount++;
}

VortexSave::VortexSave(char* file_name, bool read)
{
	Read = read;
	char path[256];
	char savePath[256];
	GGame::g_game->path_creator.GetSaveGamePath(savePath);
	sprintf(path, "%s\\%s", savePath, file_name);
	FileName = NEW(23) char[strlen(path) + 1];
	strcpy(FileName, path);
	NumLinesRead = 0;
	File = NEW(26) LHReleasedOSFile;
	LH_FILE_MODE   mode = read ? LH_FILE_READ_ONLY : LH_FILE_NEW;
	LH_FILE_RESULT result = File->Open(path, mode);
	if (result != LH_FILE_RESULT_OK)
	{
		if (mode == LH_FILE_READ_ONLY)
		{
			result = File->Open(path, LH_FILE_NEW);
		}
		if (result != LH_FILE_RESULT_OK)
		{
			delete File;
			File = NULL;
		}
	}
	GlobalSaveCount++;
}

VortexSave::~VortexSave()
{
	if (File != NULL)
	{
		File->Close();
		delete File;
	}
	delete[] FileName;
}

bool VortexSave::Push(Object* object, const MapCoords& coords)
{
	MapCoords pos = coords;
	if (object->SaveObject(*File, &pos) == true)
	{
		return true;
	}
	return false;
}

bool VortexSave::Pop(const MapCoords& coords, GameThing** thing)
{
	char line[1000];
	NumLinesRead++;
	GSetup::ScriptPosOffset = &coords;
	GSetup::ScriptPlayerOverride = GGame::g_game->players[GGame::g_game->PlayerIndex].player_number;
	GSetup::ScriptTribeOverride = SCRIPT_OVERRIDE_NONE;
	LHSys::TheSystem.script.InitIfLevel();
	LHSys::TheSystem.script.SetVariables(GSetup::FeatureMapCommands, GSetup::FeatureMapCommandProcess, NULL);
	if (LHSys::TheSystem.script.LoadOneLine(*File, line))
	{
		*thing = GSetup::LastObject;
		return true;
	}
	*thing = NULL;
	return false;
}

bool VortexSave::OpenFile()
{
	LH_FILE_MODE mode = Read ? LH_FILE_READ_ONLY : LH_FILE_READ_WRITE;
	if (File->Open(FileName, mode) == LH_FILE_RESULT_OK)
	{
		return true;
	}
	return false;
}

bool32_t VortexSave::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		char copyPath[MAX_PATH];
		sprintf(copyPath, VORTEX_SAVE_COPY_PATH, file.Filename);
		file.WriteIt(Read);
		file.WriteIt(NumLinesRead);
		file.WriteArray(FileName, strlen(FileName) + 1);
		file.WriteArray(copyPath, strlen(copyPath) + 1);
		uint32_t position = 0;
		File->Seek(0, LH_SEEK_CURRENT, &position);
		File->Close();
		CopyFileA(FileName, copyPath, false);
		if (OpenFile())
		{
			File->Seek(position, LH_SEEK_BEGIN, NULL);
		}
		return true;
	}
	return false;
}

bool32_t VortexSave::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		char path[MAX_PATH];
		file.ReadIt(Read);
		file.ReadIt(NumLinesRead);
		file.ReadArray(path);
		FileName = NEW(157) char[strlen(path) + 1];
		strcpy(FileName, path);
		file.ReadArray(path);
		CopyFileA(path, FileName, false);
		return true;
	}
	return false;
}

void VortexSave::ResolveLoad()
{
	if (File == NULL)
	{
		File = NEW(174) LHReleasedOSFile;
	}
	if (OpenFile())
	{
		char line[1000];
		if (Read)
		{
			LHSys::TheSystem.script.DontProcessNumLines(*File, line, NumLinesRead);
		}
		else
		{
			uint32_t position = 0;
			File->Seek(0, LH_SEEK_END, &position);
		}
	}
}
