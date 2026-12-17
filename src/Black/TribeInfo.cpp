#include <string.h>
#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
// Needed for matching .bss: Game.h moves the $S counter so that Infos' initializer
// guard lands on a number whose name hashes ahead of Infos in every Windows build.
#include "Game.h"
#include "TribeInfo.h"

char* GTribeInfo::TribeTextArray[TRIBE_TYPE_LAST + 1] = {
	"CELTIC", "AFRICAN", "AZTEC", "JAPANESE", "INDIAN", "EGYPTIAN", "GREEK", "NORSE", "TIBETAN", "LAST_ERROR",
};

inline GBaseInfo* GTribeInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = TRIBE_TYPE_LAST;
	return Infos;
}

// Fabricated: an unreferenced 4-byte static at the start of .bss in every Windows
// build, just ahead of Infos' initializer guard. Nothing names it; this name
// hashes ahead of the guard.
static float spare;

GTribeInfo GTribeInfo::Infos[TRIBE_TYPE_LAST];

GTribeInfo* GTribeInfo::GetTribeFromText(const char* str)
{
	for (int i = 0; GetTribeTextArray()[i][0] != '\0'; ++i)
	{
		if (_stricmp(str, GetTribeTextArray()[i]) == 0)
			return &GetInfo()[i];
	}
	return NULL;
}
