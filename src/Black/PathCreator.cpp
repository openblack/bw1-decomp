#include "PathCreator.h"

#include <stdio.h>
#include <string.h>
#include <windows.h>

#include <LHALL/Released/Headers/LHReleasedOSFile.h>
#include <Lionhead/LHFile/ver3.0/LHDir.h>
#include <Lionhead/LHLog/ver4.0/LHRegistry.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHNetUtils.h>

#include "ColourConstants.h" /* For White */

#define PATH_CREATOR_DEV_DIRECTORY                  "\\dev\\black"
#define PATH_CREATOR_PROFILES_DIRECTORY             "Profiles"
#define PATH_CREATOR_SAVED_GAMES_DIRECTORY          "Saved Games"
#define PATH_CREATOR_PICTURES_DIRECTORY             "Pictures"
#define PATH_CREATOR_CURRENT_DIRECTORY              "Current"
#define PATH_CREATOR_AUTOSAVE_DIRECTORY             "20"
#define PATH_CREATOR_CREATURE_ISLE_DIRECTORY_FORMAT "%s\\CreatureIsle"
#define PATH_CREATOR_REGISTRY_SUBKEY                "Software\\Lionhead Studios Ltd\\Black & White"
#define PATH_CREATOR_REGISTRY_GAME_DIR_VALUE        "GameDir"
#define PATH_CREATOR_FILE_PATTERN_FORMAT            "%s\\*.*"
#define PATH_CREATOR_FILE_PATH_FORMAT               "%s\\%s"

PathCreator::PathCreator()
{
	DevBlack = PATH_CREATOR_DEV_DIRECTORY;
	profiles = PATH_CREATOR_PROFILES_DIRECTORY;
	SavedGames = PATH_CREATOR_SAVED_GAMES_DIRECTORY;
	pictures = PATH_CREATOR_PICTURES_DIRECTORY;
	current = PATH_CREATOR_CURRENT_DIRECTORY;
	AutoSaveSubdirectory = PATH_CREATOR_AUTOSAVE_DIRECTORY;

	CurrentProfileKey = ProfileNameToKey(LHNetGetCurrentUsedProfile());
	char          gameDirectory[256];
	unsigned long size = sizeof(gameDirectory);
	strcpy(ProfileDirectoryName, CurrentProfileKey);

	LHRegistrySetCurrentKey(LH_REG_KEY_TYPE_USER);
	if (RegistryRetrieveString(PATH_CREATOR_REGISTRY_SUBKEY, PATH_CREATOR_REGISTRY_GAME_DIR_VALUE, gameDirectory,
	                           &size) == LH_OK)
	{
#ifdef VERSION_BW1WCI
		sprintf(GameDir, PATH_CREATOR_CREATURE_ISLE_DIRECTORY_FORMAT, gameDirectory);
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

#ifndef VERSION_BW1W100
bool32_t PathCreator::FileExists(char* path)
{
	return LHOSFile::Exists(path) == LH_FILE_RESULT_OK;
}
#endif

bool32_t PathCreator::CreateDir(char* path)
{
	return CreateDirectoryA(path, NULL);
}

bool32_t PathCreator::DeleteDir(char* path)
{
	char pattern[MAX_PATH];
	sprintf(pattern, PATH_CREATOR_FILE_PATTERN_FORMAT, path);
	WIN32_FIND_DATAA findData;
	HANDLE           find = FindFirstFileA(pattern, &findData);
	do
	{
		if (strcmp(findData.cFileName, ".") != 0 && strcmp(findData.cFileName, "..") != 0)
		{
			if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			{
				DeleteDir(findData.cFileName);
			}
			else
			{
				char file[MAX_PATH];
				sprintf(file, PATH_CREATOR_FILE_PATH_FORMAT, path, findData.cFileName);
				DeleteFileA(file);
			}
		}
	} while (FindNextFileA(find, &findData));
	FindClose(find);
	RemoveDirectoryA(path);
	return true;
}

#ifndef VERSION_BW1W100
bool32_t PathCreator::CreateBlankFile(char* path, uint32_t size)
{
	LHReleasedOSFile file;
	char*            buffer = NEW(189) char[size];
	memset(buffer, 0xFF, size);
	if (file.Open(path, LH_FILE_NEW) != LH_FILE_RESULT_OK)
	{
		return false;
	}
	uint32_t written;
	file.Write(buffer, size, &written);
	if (written != size)
	{
		return false;
	}
	file.Close();
	delete[] buffer;
	return true;
}
#endif

bool32_t PathCreator::IsGameDirectoryCurrent()
{
	char directory[MAX_PATH];
	GetCurrentDirectoryA(sizeof(directory), directory);
	return _stricmp(directory, GameDir) == 0;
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
	if (!IsGameDirectoryCurrent())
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

bool32_t PathCreator::CheckAndRecreateSaveGamePaths()
{
	char path[MAX_PATH];
	if (!IsGameDirectoryCurrent())
	{
		SetCurrentDirectoryA(GameDir);
	}
	if (!CheckProfilePath())
	{
		GetProfilePath(path);
		CreateDir(path);
	}
	if (!CheckCurrentUserPath())
	{
		GetCurrentUserPath(path);
		CreateDir(path);
	}
	if (!CheckSaveGameDirectory())
	{
		GetSaveGamePath(path);
		CreateDir(path);
	}
	if (!CheckSaveGamePicturesPath())
	{
		GetSaveGamePicturesPath(path);
		CreateDir(path);
	}
	if (!CheckCurrentGameDirectory())
	{
		GetCurrentGamePath(path);
		CreateDir(path);
	}
	if (!CheckCurrentAutoSavePath())
	{
		GetAutoSavePath(path);
		CreateDir(path);
	}
	return true;
}
