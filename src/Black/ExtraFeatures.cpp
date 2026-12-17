#include "ExtraFeatures.h"

#include <string.h>  /* For strcmp, strcpy, strlen */
#include <windows.h> /* For REG_BINARY */

#include <Lionhead/LHLib/ver5.0/LHWin.h>      /* For NEW */
#include <Lionhead/LHLog/ver4.0/LHRegistry.h> /* For RegistryRetrieveString, RegistryRetrieveVal */
#include <Lionhead/LHLog/ver4.0/LHVersion.h>  /* For LHVersion */

#include "Game.h" /* For GGame */

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 4)
#endif

#define BWSETUP_REGISTRY_KEY         "Software\\Lionhead Studios Ltd\\Black & White\\BWSetup"
#define CURRENT_VERSION_REGISTRY_KEY "Software\\Microsoft\\Windows\\CurrentVersion"
#define FEATURE_NAME_LENGTH          0x100
#define FEATURE_KEY_BUFFER_SIZE      0x4b0

struct FeatureTableEntry
{
	char Name[FEATURE_NAME_LENGTH];
	bool AllowedInMultiplayer;
#ifdef VERSION_BW1WCI
	bool Enabled;
#endif
};

static char* BWSetupRegistryKey = BWSETUP_REGISTRY_KEY;
static char* CurrentVersionRegistryKey = CURRENT_VERSION_REGISTRY_KEY;

static FeatureTableEntry FeatureTable[] = {
#ifdef VERSION_BW1WCI
	{"BWMP3Player", true, true},          //
	{"CreatureMusicMood", false, true},   //
	{"CreatureDanceLineIn", false, true}, //
	{"football", true, true},             //
	{"IntelP4", true, true},              //
#else
	{"BWMP3Player", true},          //
	{"CreatureMusicMood", false},   //
	{"CreatureDanceLineIn", false}, //
	{"football", false},            //
	{"IntelP4", true},              //
#endif
};

// BW1W120 00525a40 BW1M119 015f0560
static bool BWCheckFeatureIsEnabled(FeatureTableEntry* entry);
// BW1W120 00525b80 BW1M119 inlined
static uint32_t HashString(char* string);

bool BWCheckFeatureIsEnabled(char* feature)
{
	for (int i = 0; i < ARRAY_SIZE(FeatureTable); i++)
	{
		if (strcmp(feature, FeatureTable[i].Name) == 0)
		{
			return BWCheckFeatureIsEnabled(&FeatureTable[i]);
		}
	}
	return false;
}

static bool BWCheckFeatureIsEnabled(FeatureTableEntry* entry)
{
	char          productID[255] = {0};
	unsigned long size = sizeof(productID);
	uint32_t      featureHash = HashString(entry->Name);
	if (!entry->AllowedInMultiplayer && (GGame::g_game == NULL || GGame::g_game->IsMultiplayerGame()))
	{
		return false;
	}
	LH_REG_KEY_TYPE previousKey = LHRegistryGetCurrentKey();
	LHRegistrySetCurrentKey(LH_REG_KEY_TYPE_LOCAL_MACHINE);
	if (RegistryRetrieveString(CurrentVersionRegistryKey, "ProductId", productID, &size) == LH_FAIL)
	{
		LHRegistrySetCurrentKey(previousKey);
		return false;
	}
	LHRegistrySetCurrentKey(previousKey);
	uint32_t productHash = HashString(productID);
#ifdef VERSION_BW1WCI
	if (entry->Enabled)
	{
		return true;
	}
#endif
	uint32_t*     keys = (uint32_t*)NEW(84) uint8_t[FEATURE_KEY_BUFFER_SIZE];
	unsigned long keysSize = FEATURE_KEY_BUFFER_SIZE;
	if (keysSize == 0)
	{
		return false;
	}
	if (RegistryRetrieveVal(BWSetupRegistryKey, "BWFeatureKey", (uint8_t*)keys, &keysSize, REG_BINARY) == LH_OK)
	{
		uint32_t numKeys = keysSize / sizeof(uint32_t);
		if (numKeys != 0)
		{
			for (uint32_t i = 0; i < numKeys; i++)
			{
				if (keys[i] + productHash == featureHash)
				{
					delete keys;
					return true;
				}
			}
		}
	}
	delete keys;
	return false;
}

static uint32_t HashString(char* string)
{
	uint32_t hash = 0;
	char     buffer[FEATURE_NAME_LENGTH] = {0};
	uint32_t length = strlen(string);
	strcpy(buffer, string);
	LHVersion::EncryptBlock((uint8_t*)buffer, length);
	for (uint32_t i = 0; i < length; i++)
	{
		hash += (buffer[i] & 0xff) << (i * 8 % 32);
	}
	return hash + length;
}
