#include "PathCreator.h"

#include <stdio.h>
#include <string.h>
#include <windows.h>

#include <LHALL/Released/Headers/LHReleasedOSFile.h>
#include <Lionhead/LHFile/ver3.0/LHDir.h>
#include <Lionhead/LHLog/ver4.0/LHRegistry.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHNetUtils.h>

#include "ColourConstants.h" /* For White */

PathCreator::PathCreator()
{
	DevBlack = "\\dev\\black";
	profiles = "Profiles";
	SavedGames = "Saved Games";
	pictures = "Pictures";
	current = "Current";
	AutoSaveSubdirectory = "20";

	CurrentProfileKey = ProfileNameToKey(LHNetGetCurrentUsedProfile());
	char          gameDirectory[256];
	unsigned long size = sizeof(gameDirectory);
	strcpy(ProfileDirectoryName, CurrentProfileKey);

	LHRegistrySetCurrentKey(LH_REG_KEY_TYPE_USER);
	if (RegistryRetrieveString("Software\\Lionhead Studios Ltd\\Black & White", "GameDir", gameDirectory, &size) ==
	    LH_OK)
	{
#ifdef VERSION_BW1WCI
		sprintf(GameDir, "%s\\CreatureIsle", gameDirectory);
#else
		sprintf(GameDir, "%s", gameDirectory);
#endif
	}
	else
	{
		sprintf(GameDir, "%s", DevBlack);
	}
}

PathCreator::~PathCreator() {}

void PathCreator::UpdateCurrentProfile()
{
	CurrentProfileKey = ProfileNameToKey(LHNetGetCurrentUsedProfile());
	strcpy(ProfileDirectoryName, CurrentProfileKey);
}

void PathCreator::GetProfilePath(char* path)
{
	sprintf(path, ".\\%s", profiles);
}

void PathCreator::GetCurrentUserPath(char* path)
{
	char profilePath[256];
	GetProfilePath(profilePath);
	sprintf(path, "%s\\%s", profilePath, ProfileDirectoryName);
}

void PathCreator::GetSaveGamePath(char* path)
{
	char userPath[256];
	GetCurrentUserPath(userPath);
	sprintf(path, "%s\\%s", userPath, SavedGames);
}

void PathCreator::GetSaveGamePicturesPath(char* path)
{
	char savePath[256];
	GetSaveGamePath(savePath);
	sprintf(path, "%s\\%s", savePath, pictures);
}

void PathCreator::GetCurrentGamePath(char* path)
{
	char userPath[256];
	GetCurrentUserPath(userPath);
	sprintf(path, "%s\\%s", userPath, current);
}

void PathCreator::GetAutoSavePath(char* path)
{
	char savePath[256];
	GetSaveGamePath(savePath);
	sprintf(path, "%s\\%s", savePath, AutoSaveSubdirectory);
}

bool32_t PathCreator::CheckPathExists(char* path)
{
	LHReleasedOSFile file;
	LHDir            dir;
	if (file.DirFindFirst(path, &dir, FILE_ATTRIBUTE_DIRECTORY) != LH_FILE_RESULT_OK)
	{
		return false;
	}
	file.DirFindEnd(&dir);
	return true;
}

bool32_t PathCreator::CheckProfilePath()
{
	char path[256];
	GetProfilePath(path);
	return CheckPathExists(path);
}

bool32_t PathCreator::CheckCurrentUserPath()
{
	char path[256];
	GetCurrentUserPath(path);
	return CheckPathExists(path);
}

bool32_t PathCreator::CheckSaveGameDirectory()
{
	char path[256];
	GetSaveGamePath(path);
	return CheckPathExists(path);
}

bool32_t PathCreator::CheckSaveGamePicturesPath()
{
	char path[256];
	GetSaveGamePicturesPath(path);
	return CheckPathExists(path);
}

bool32_t PathCreator::CheckCurrentGameDirectory()
{
	char path[256];
	GetCurrentGamePath(path);
	return CheckPathExists(path);
}

bool32_t PathCreator::CheckCurrentAutoSavePath()
{
	char path[256];
	GetAutoSavePath(path);
	return CheckPathExists(path);
}

bool32_t PathCreator::CheckSaveGamePaths()
{
	char  directory[MAX_PATH];
	DWORD length = GetCurrentDirectoryA(sizeof(directory), directory);
	if (length == 0 || length >= sizeof(directory) || _stricmp(directory, GameDir) != 0)
	{
		return false;
	}
	if (!CheckProfilePath())
	{
		return false;
	}
	if (!CheckCurrentUserPath())
	{
		return false;
	}
	if (!CheckSaveGameDirectory())
	{
		return false;
	}
	if (!CheckSaveGamePicturesPath())
	{
		return false;
	}
	if (!CheckCurrentGameDirectory())
	{
		return false;
	}
	return CheckCurrentAutoSavePath() != false;
}

bool PathCreator::CheckAndRecreateSaveGamePaths()
{
	char  path[MAX_PATH];
	DWORD length = GetCurrentDirectoryA(sizeof(path), path);
	if (length == 0 || length >= sizeof(path) || _stricmp(path, GameDir) != 0)
	{
		SetCurrentDirectoryA(GameDir);
	}
	if (!CheckProfilePath())
	{
		GetProfilePath(path);
		CreateDirectoryA(path, NULL);
	}
	if (!CheckCurrentUserPath())
	{
		GetCurrentUserPath(path);
		CreateDirectoryA(path, NULL);
	}
	if (!CheckSaveGameDirectory())
	{
		GetSaveGamePath(path);
		CreateDirectoryA(path, NULL);
	}
	if (!CheckSaveGamePicturesPath())
	{
		GetSaveGamePicturesPath(path);
		CreateDirectoryA(path, NULL);
	}
	if (!CheckCurrentGameDirectory())
	{
		GetCurrentGamePath(path);
		CreateDirectoryA(path, NULL);
	}
	if (!CheckCurrentAutoSavePath())
	{
		GetAutoSavePath(path);
		CreateDirectoryA(path, NULL);
	}
	return true;
}
