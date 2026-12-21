#ifndef BW1_DECOMP_PATH_CREATOR_INCLUDED_H
#define BW1_DECOMP_PATH_CREATOR_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint8_t */
#include <stdlib.h> /* For _MAX_PATH */
#include <uchar.h>  /* For char16_t */

struct PathCreator
{
	char*   DevBlack; /* 0x0 */
	char*   profiles;
	char*   SavedGames;
	char*   pictures;
	char*   current; /* 0x10 */
	char*   AutoSaveSubdirectory;
	char    GameDir[_MAX_PATH];
	char    ProfileDirectoryName[0x44];
	uint8_t field_0x160[0xbc];
	char*   CurrentProfileKey;

	// Constructors

	// BW1W120 0078e8c0 BW1M119 0153ec70
	PathCreator();
	// BW1W120 0078e9a0 BW1M119 010b4590
	~PathCreator();

	// Non-virtual methods
	// BW1W120 0078e9b0 BW1M119 01173b00
	void UpdateCurrentProfile();
	// BW1W120 0078ea00 BW1M119 0116e5d0
	void GetProfilePath(char* path);
	// BW1W120 0078ea20 BW1M119 010e0520
	void GetCurrentUserPath(char* path);

	// BW1W120 0078ea60 BW1M119 013ea490
	void GetSaveGamePath(char* path);
	// BW1W120 0078eaa0 BW1M119 014de1d0
	void GetSaveGamePicturesPath(char* path);
	// BW1W120 0078eae0 BW1M119 011d06f0
	void GetCurrentGamePath(char* path);
	// BW1W120 0078eb20 BW1M119 012a8040
	void GetAutoSavePath(char* path);
	// BW1W120 0078efc0 BW1M119 011a2b10
	bool32_t CheckAndRecreateSaveGamePaths();
	// BW1W120 0078ef60 BW1M119 01183640
	bool32_t CheckSaveGamePaths();
	// BW1W120 0078eb60 BW1M119 013dd1d0
	static bool32_t CheckPathExists(char* path);
	// BW1W120 0078ebd0 BW1M119 null
	static bool32_t FileExists(char* path);
	// BW1W120 0078ebf0 BW1M119 011ace60
	static bool32_t CreateDir(char* path);
	// BW1W120 0078ec00 BW1M119 01138020
	static bool32_t DeleteDir(char* path);
	// BW1W120 0078ed30 BW1M119 null
	static bool32_t CreateBlankFile(char* path, uint32_t size);
	// BW1W120 0078ee00 BW1M119 null
	bool32_t IsGameDirectoryCurrent();
	// BW1W120 inlined BW1M119 01179dc0
	static char* GetFileInDataFolder(const char* file) { return (char*)file; }
	// BW1W120 0078ee40 BW1M119 011381c0
	bool32_t CheckProfilePath();
	// BW1W120 0078ee70 BW1M119 013ed450
	bool32_t CheckCurrentUserPath();
	// BW1W120 0078eea0 BW1M119 011737e0
	bool32_t CheckSaveGameDirectory();
	// BW1W120 0078eed0 BW1M119 013ed3e0
	bool32_t CheckSaveGamePicturesPath();
	// BW1W120 0078ef00 BW1M119 01566db0
	bool32_t CheckCurrentGameDirectory();
	// BW1W120 0078ef30 BW1M119 013022d0
	bool32_t CheckCurrentAutoSavePath();
};

#endif /* BW1_DECOMP_PATH_CREATOR_INCLUDED_H */
