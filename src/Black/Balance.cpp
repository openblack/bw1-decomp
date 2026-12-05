#if defined(VERSION_BW1W100)
class GMagicStormAndTornadoInfo;
class GMagicHealInfo;
class GMagicResourceInfo;
class LHReleasedOSFile;
class GMagicTeleportInfo;
class GMagicForestInfo;
class GMagicInfo;
class LHReleasedFile;
#elif defined(VERSION_BW1W110)
class GMagicInfo;
class GMagicStormAndTornadoInfo;
class GMagicHealInfo;
class LHReleasedOSFile;
class LHReleasedFile;
class GMagicResourceInfo;
class GMagicTeleportInfo;
class GMagicForestInfo;
#elif defined(VERSION_BW1W130)
class GMagicForestInfo;
class LHReleasedFile;
class GMagicStormAndTornadoInfo;
class GMagicInfo;
class GMagicHealInfo;
class LHReleasedOSFile;
class GMagicResourceInfo;
class GMagicTeleportInfo;
#elif defined(VERSION_BW1WCI)
class GMagicStormAndTornadoInfo;
class GMagicResourceInfo;
class GMagicHealInfo;
class LHReleasedFile;
class GMagicInfo;
class LHReleasedOSFile;
class GMagicForestInfo;
class GMagicTeleportInfo;
#else
class GMagicStormAndTornadoInfo;
class LHReleasedOSFile;
class GMagicHealInfo;
class GMagicResourceInfo;
class GMagicForestInfo;
class GMagicTeleportInfo;
class LHReleasedFile;
class GMagicInfo;
#endif

#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"

#include <io.h>     /* For _unlink */
#include <stdio.h>  /* For rename */
#include <stdlib.h> /* For getenv */

#include <re_common.h> /* For ARRAY_SIZE */

#include <Lionhead/LHFile/ver3.0/LHDir.h>            /* For struct LHDir */
#include <Lionhead/LHFile/ver3.0/LHFile.h>           /* For struct LHFile */
#include <Lionhead/LHFile/ver3.0/LHReleasedFile.h>   /* For struct LHReleasedFile */
#include <LHALL/Released/Headers/LHReleasedOSFile.h> /* For struct LHReleasedOSFile */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For operator new(size_t, const char*, uint32_t) */

#include "GameTimeConstants.h"
#include "ColourConstants.h" /* For White */

#include "MagicEffectInfo.h"
#include "MagicInfo.h"
#include "MagicResourceInfo.h"
#include "MagicForestInfo.h"
#include "MagicShieldInfo.h"
#include "MagicStormAndTornadoInfo.h"
#include "MagicHealInfo.h"
#include "MagicCreatureSpellInfo.h"
#include "SingleMapFixedInfo.h"
#include "MagicTeleportInfo.h"
#include "CreatureMentalDesire.h"
#include "CreatureDevelopment.h"
#include "VillagerInfo.h"
#include "BeliefInfo.h"
#include "Belief.h"
#include "AbodeInfo.h"
#include "Abode.h"
#include "Creature.h"
#include "CreatureInfo.h"
#include "DifferentCreatureInfo.h"
#ifdef VERSION_BW1WCI
#include "LoaderAnon.h"
#endif
#include "BallInfo.h"
#include "Ball.h"

inline void BalanceCodeBeforeTreeInfo(float* values)
{
	BLACK_PCH_REPEAT_64(values[0] += values[1];)
	BLACK_PCH_REPEAT_8(values[0] += values[1];)
	BLACK_PCH_REPEAT_8(values[0] += values[1];)
	values[0] += values[1];
	values[0] += values[1];
	values[0] += values[1];
	values[0] += values[1];
	values[0] += values[1];
}

#include "TreeInfo.h"
#include "AnimalInfo.h"
#include "CitadelInfo.h"
#include "CitadelHeartInfo.h"
#include "CreaturePenInfo.h"
#include "WorshipSiteInfo.h"
#include "MagicFlockFlyingInfo.h"
#include "MagicFlockGroundInfo.h"
#include "SpellIconInfo.h"
#include "SpellSeedInfo.h"
#include "InfluenceInfo.h"
#include "SoundInfo.h"
#include "HelpSystemInfo.h"
#include "ScriptHighlightInfo.h"
#include "SpecialVillagerInfo.h"
#include "MapShieldInfo.h"
#include "Balance.h"
#include "AlignmentInfo.h"
#include "AnimalStateTableInfo.h"
#include "AnimatedStaticInfo.h"
#include "ArrowInfo.h"
#include "BigForestInfo.h"
#include "ClimateInfo.h"
#include "CreatureAction.h"
#include "CreatureActionInfo.h"
#include "CreatureInitialDesireInfo.h"
#include "CreatureInitialSourceInfo.h"
#ifdef VERSION_BW1WCI
#include "CreatureIslesBuildingInfo.h"
#endif
#include "CreatureMentalLearnAction.h"
#include "CreatureMimicInfo.h"
#include "CreatureSourceBoundsInfo.h"
#include "DanceInfo.h"
#include "EffectInfo.h"
#include "FeatureInfo.h"
#include "FieldInfo.h"
#include "FieldTypeInfo.h"
#include "FishFarmInfo.h"
#include "FlowersInfo.h"
#include "FootballInfo.h"
#include "FootballPositionInfo.h"
#include "FurnitureInfo.h"
#include "HelpSpiritInfo.h"
#include "HelpSpritesGuidance.h"
#include "JobInfo.h"
#include "LeashSelectorInfo.h"
#include "LoaderAnon.h"
#include "MagicFireBallInfo.h"
#include "MagicWaterInfo.h"
#include "MobileObjectInfo.h"
#include "MobileStaticInfo.h"
#include "ObjectInfo.h"
#include "PlayerInfo.h"
#include "PlaytimeInfo.h"
#include "PotInfo.h"
#include "PrayerIconInfo.h"
#include "PrayerSiteInfo.h"
#include "ReactionInfo.h"
#include "Reward.h"
#include "RewardInfo.h"
#include "ScaffoldInfo.h"
#include "Script.h"
#include "ShowNeedsInfo.h"
#include "SpeedThreshold.h"
#include "SpellSystemInfo.h"
#include "SpookyVoiceInfo.h"
#include "SpotVisualInfo.h"
#include "TerrainMaterialInfo.h"
#include "ToolTipsInfo.h"
#include "TotemStatueInfo.h"
#include "TownDesireInfo.h"
#include "TownInfo.h"
#include "TribeInfo.h"
#include "VillagerStateTableInfo.h"
#include "VortexInfo.h"
#include "WeatherInfo.h"
#include "WorshipSiteUpgradeInfo.h"

#if defined(VERSION_BW1W100)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) < 200 ? (line) : (line) - 2)
#elif defined(VERSION_BW1W110)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) < 200 ? (line) : (line) - 1)
#elif defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 5)
#endif

GLeashSelectorInfo GLeashSelectorInfo::Instance;

#ifdef VERSION_BW1WCI
char* GBalance::VersionNames[LOADER_VERSIONS_LAST] = {
	"MAIN",
	"PATCH1",
	"ADDON1",
};

GBalance::GInfoFileTable GBalance::GInfoFileTable::InfoFiles[] = {
#else
template <class T>
void LoadMagic(T* dummy, LoaderAnon* loader, char* info_str, unsigned long count, GMagicInfo** infos,
               unsigned long start, bool use_binary, LHFile* file)
{
	if (use_binary)
	{
		for (unsigned long i = 0; i < count; i++)
		{
			T* info = NEW(159) T;
			info->LoadBinary(file);
			infos[start++] = info;
		}
	}
	else
	{
		for (unsigned long i = 0; i < count; i++)
		{
			T* info = NEW(171) T;
			loader->Cursor = loader->TextBuffer;
			unsigned long size = loader->LoadData(info_str, i, (unsigned long*)loader->Cursor);
			if (size == 0)
				return;
			if (info->Load(&loader->Cursor, file) != size)
				loader->ErrorCount++;
			infos[start++] = info;
		}
	}
}

template <class T>
void LoadIt(LoaderAnon* loader, char* info_str, T* info_array, unsigned long count, bool use_binary, LHFile* file)
{
	if (use_binary)
	{
		for (unsigned long i = 0; i < count; i++)
		{
			info_array[i].LoadBinary(file);
		}
	}
	else
	{
		for (unsigned long i = 0; i < count; i++)
		{
			loader->Cursor = loader->TextBuffer;
			unsigned long size = loader->LoadData(info_str, i, (unsigned long*)loader->Cursor);
			if (size)
			{
				if (info_array[i].Load(&loader->Cursor, file) != size)
					loader->ErrorCount++;
			}
			else
			{
				loader->ErrorCount++;
				return;
			}
		}
	}
}

GInfoFileTable GInfoFileTable::InfoFiles[] = {
#endif
	"scripts\\InfoHelp1.txt",
	"scripts\\InfoScript1.txt",
	"scripts\\Info1.txt",
	"scripts\\Info2.txt",
	"scripts\\Info3.txt",
	"scripts\\Info4.txt",
	"scripts\\Info5.txt",
	"scripts\\Info6.txt",
	"scripts\\Info7.txt",
	"scripts\\Info8.txt",
	"scripts\\Info9.txt",
	"scripts\\InfoCreature1.txt",
	"scripts\\InfoCreature2.txt",
#ifndef VERSION_BW1W100
	"scripts\\InfoScriptPatch1.txt",
#endif
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
	"scripts\\InfoScriptMultiplayer1.txt",
#endif
	"",
};

#ifdef VERSION_BW1WCI
GBalance::GBalance() {}

GBalance::~GBalance()
{
	AllInfos.RemoveAll();
}

void GBalance::GenerateVariableAmmendments()
#else
void generate_variable_ammendments(void)
#endif
{
	for (int i = MAGIC_TYPE_FIREBALL; i < MAGIC_TYPE_LAST; i++)
	{
		SPELL_SEED_TYPE seed = GSpellSeedInfo::GetFirstSpellSeedForMagicType((MAGIC_TYPE)i);
		if (seed != SPELL_SEED_TYPE_NONE && GMagicInfo::Infos[i] != NULL)
			GMagicInfo::Infos[i]->SpellSeedType = seed;

		POWER_UP_TYPE power_up = POWER_UP_TYPE_NONE;
		GESTURE_TYPE  gesture = GSpellSeedInfo::GetFirstGestureForMagicType((MAGIC_TYPE)i, &power_up);
		if (gesture != GESTURE_TYPE_NONE && GMagicInfo::Infos[i] != NULL)
		{
			GMagicInfo::Infos[i]->GestureType = gesture;
			GMagicInfo::Infos[i]->PowerUpType = power_up;
		}
	}
}

#ifdef VERSION_BW1WCI
int GBalance::GInfoFileTable::InInfoFileTable(char* name)
{
	for (int index = GetNoOfElementsInInfoFileTable(); index >= 0; index--)
	{
		GInfoFileTable* file = &GetInfoFile()[index];
		if (_stricmp(name, file->FileName) == 0 ||
		    _stricmp(name, JustFileName(file->FileName, sizeof(file->FileName))) == 0)
			return index;
	}
	return -1;
}

int GBalance::GInfoFileTable::GetNoOfElementsInInfoFileTable()
{
	int count = 0;
	while (true)
	{
		if (_stricmp(GetInfoFile()[count].FileName, "") == 0)
			return count;
		count++;
	}
}

char* GBalance::GInfoFileTable::JustFileName(char* path, unsigned long length)
{
	for (unsigned long i = length; i > 0; i--)
	{
		if (path[i] == '\\')
			return path + i + 1;
	}
	return path;
}

bool GBalance::FileModifiedBefore(LHDir& newer, LHDir& older)
{
	bool result = false;
	if (newer.WriteTime.year != older.WriteTime.year)
	{
		if (newer.WriteTime.year > older.WriteTime.year)
			result = true;
	}
	else if (newer.WriteTime.month != older.WriteTime.month)
	{
		if (newer.WriteTime.month > older.WriteTime.month)
			result = true;
	}
	else if (newer.WriteTime.day != older.WriteTime.day)
	{
		if (newer.WriteTime.day > older.WriteTime.day)
			result = true;
	}
	else if (newer.WriteTime.hour != older.WriteTime.hour)
	{
		if (newer.WriteTime.hour > older.WriteTime.hour)
			result = true;
	}
	else if (newer.WriteTime.minute != older.WriteTime.minute)
	{
		if (newer.WriteTime.minute > older.WriteTime.minute)
			result = true;
	}
	else if (newer.WriteTime.second != older.WriteTime.second)
	{
		if (newer.WriteTime.second > older.WriteTime.second)
			result = true;
	}
	return result;
}

void GBalance::LoadVariables(LHListHeadTail<GBaseInfo>& list)
#else
void load_variables(void)
#endif
{
	char dat_name[] = "scripts\\info.dat";
	char tmp_name[] = "scripts\\info.tmp";

	LHReleasedFile file;
	file.SetName(dat_name);

	unsigned long num_files = GInfoFileTable::GetNoOfElementsInInfoFileTable();

	LHReleasedOSFile os_file;
	bool             use_binary = true;
	bool             had_errors = false;
	LHDir            dat_dir;
	if (os_file.DirFindFirst(dat_name, &dat_dir, LH_DIR_ATTRIBUTES_ALL) != LH_FILE_RESULT_OK)
	{
		num_files = 0;
		use_binary = false;
	}
	os_file.DirFindEnd(&dat_dir);

	LHDir dir;
	if (os_file.DirFindFirst("Balance.cpp", &dir, LH_DIR_ATTRIBUTES_ALL) == LH_FILE_RESULT_OK)
	{
#ifdef VERSION_BW1WCI
		if (FileModifiedBefore(dir, dat_dir))
			use_binary = false;
#else
		if (dir.WriteTime.year != dat_dir.WriteTime.year)
		{
			if (dir.WriteTime.year > dat_dir.WriteTime.year)
				use_binary = false;
		}
		else if (dir.WriteTime.month != dat_dir.WriteTime.month)
		{
			if (dir.WriteTime.month > dat_dir.WriteTime.month)
				use_binary = false;
		}
		else if (dir.WriteTime.day != dat_dir.WriteTime.day)
		{
			if (dir.WriteTime.day > dat_dir.WriteTime.day)
				use_binary = false;
		}
		else if (dir.WriteTime.hour != dat_dir.WriteTime.hour)
		{
			if (dir.WriteTime.hour > dat_dir.WriteTime.hour)
				use_binary = false;
		}
		else if (dir.WriteTime.minute != dat_dir.WriteTime.minute)
		{
			if (dir.WriteTime.minute > dat_dir.WriteTime.minute)
				use_binary = false;
		}
		else if (dir.WriteTime.second != dat_dir.WriteTime.second)
		{
			if (dir.WriteTime.second > dat_dir.WriteTime.second)
				use_binary = false;
		}
#endif
		os_file.DirFindEnd(&dir);
	}

	bool searched = false;
	if (os_file.DirFindFirst(".\\scripts\\info*.txt", &dir, LH_DIR_ATTRIBUTES_ALL) != LH_FILE_RESULT_OK)
		num_files = 0;
	while (num_files > 0)
	{
		searched = true;
		if (GInfoFileTable::InInfoFileTable(dir.name) != -1)
		{
#ifdef VERSION_BW1WCI
			if (FileModifiedBefore(dir, dat_dir))
			{
				use_binary = false;
				break;
			}
#else
			if (dir.WriteTime.year != dat_dir.WriteTime.year)
			{
				if (dir.WriteTime.year > dat_dir.WriteTime.year)
				{
					use_binary = false;
					break;
				}
			}
			else if (dir.WriteTime.month != dat_dir.WriteTime.month)
			{
				if (dir.WriteTime.month > dat_dir.WriteTime.month)
				{
					use_binary = false;
					break;
				}
			}
			else if (dir.WriteTime.day != dat_dir.WriteTime.day)
			{
				if (dir.WriteTime.day > dat_dir.WriteTime.day)
				{
					use_binary = false;
					break;
				}
			}
			else if (dir.WriteTime.hour != dat_dir.WriteTime.hour)
			{
				if (dir.WriteTime.hour > dat_dir.WriteTime.hour)
				{
					use_binary = false;
					break;
				}
			}
			else if (dir.WriteTime.minute != dat_dir.WriteTime.minute)
			{
				if (dir.WriteTime.minute > dat_dir.WriteTime.minute)
				{
					use_binary = false;
					break;
				}
			}
			else if (dir.WriteTime.second != dat_dir.WriteTime.second)
			{
				if (dir.WriteTime.second > dat_dir.WriteTime.second)
				{
					use_binary = false;
					break;
				}
			}
#endif
			num_files--;
		}
		if (os_file.DirFindNext(&dir) != LH_FILE_RESULT_OK && num_files != 0)
			break;
	}
	if (searched)
		os_file.DirFindEnd(&dir);

	char* load_id = getenv("LH_LOADID");
#ifdef VERSION_BW1WCI
	LoaderAnon* loader = NEW(531)
		LoaderAnon((char*)"DETAIL_", (char*)"ENUM_", load_id, (char*)"VERSION_", LOADER_VERSIONS_LAST, VersionNames);
#else
	LoaderAnon* loader = NEW(531) LoaderAnon((char*)"DETAIL_", (char*)"ENUM_", load_id);
#endif

	if (use_binary)
	{
		file.Open(LH_FILE_READ_ONLY);
	}
	else
	{
		for (unsigned long i = 0; i < GInfoFileTable::GetNoOfElementsInInfoFileTable(); i++)
			loader->ReadVariableFile(GInfoFileTable::GetInfoFile()[i].FileName);
		file.SetName(tmp_name);
		file.Open(LH_FILE_NEW);
	}
	file.OpenSegment((char*)"Info");

#ifdef VERSION_BW1WCI
#define LOAD_MAGIC(type, info_str, count, start)                                                                       \
	LoadMagic((type*)NULL, loader, (char*)info_str, count, start, use_binary, &file)
#else
#define LOAD_MAGIC(type, info_str, count, start)                                                                       \
	LoadMagic((type*)NULL, loader, (char*)info_str, count, GMagicInfo::Infos, start, use_binary, &file)
#endif
	LOAD_MAGIC(GMagicInfo, "DETAIL_MAGIC_GENERAL_INFO", MAGIC_TYPE_HEAL - MAGIC_TYPE_NONE, MAGIC_TYPE_NONE);
	LOAD_MAGIC(GMagicHealInfo, "DETAIL_MAGIC_HEAL_INFO", MAGIC_TYPE_TELEPORT - MAGIC_TYPE_HEAL, MAGIC_TYPE_HEAL);
	LOAD_MAGIC(GMagicTeleportInfo, "DETAIL_MAGIC_TELEPORT_INFO", MAGIC_TYPE_FOREST - MAGIC_TYPE_TELEPORT,
	           MAGIC_TYPE_TELEPORT);
	LOAD_MAGIC(GMagicForestInfo, "DETAIL_MAGIC_FOREST_INFO", MAGIC_TYPE_FOOD - MAGIC_TYPE_FOREST, MAGIC_TYPE_FOREST);
	LOAD_MAGIC(GMagicResourceInfo, "DETAIL_MAGIC_FOOD_INFO", MAGIC_TYPE_STORM_WIND_RAIN - MAGIC_TYPE_FOOD,
	           MAGIC_TYPE_FOOD);
	LOAD_MAGIC(GMagicStormAndTornadoInfo, "DETAIL_MAGIC_STORM_AND_TORNADO_INFO",
	           MAGIC_TYPE_SHIELD - MAGIC_TYPE_STORM_WIND_RAIN, MAGIC_TYPE_STORM_WIND_RAIN);
	LOAD_MAGIC(GMagicShieldInfo, "DETAIL_MAGIC_SHIELD_ONE_INFO", MAGIC_TYPE_WOOD - MAGIC_TYPE_SHIELD,
	           MAGIC_TYPE_SHIELD);
	LOAD_MAGIC(GMagicResourceInfo, "DETAIL_MAGIC_WOOD_INFO", MAGIC_TYPE_WATER - MAGIC_TYPE_WOOD, MAGIC_TYPE_WOOD);
	LOAD_MAGIC(GMagicWaterInfo, "DETAIL_MAGIC_WATER_INFO", MAGIC_TYPE_FLOCK_FLYING - MAGIC_TYPE_WATER,
	           MAGIC_TYPE_WATER);
	LOAD_MAGIC(GMagicFlockFlyingInfo, "DETAIL_MAGIC_FLOCK_FLYING_INFO",
	           MAGIC_TYPE_FLOCK_GROUND - MAGIC_TYPE_FLOCK_FLYING, MAGIC_TYPE_FLOCK_FLYING);
	LOAD_MAGIC(GMagicFlockGroundInfo, "DETAIL_MAGIC_FLOCK_GROUND_INFO",
	           MAGIC_TYPE_CREATURE_SPELL_FREEZE - MAGIC_TYPE_FLOCK_GROUND, MAGIC_TYPE_FLOCK_GROUND);
	LOAD_MAGIC(GMagicCreatureSpellInfo, "DETAIL_MAGIC_CREATURE_SPELL_INFO",
	           MAGIC_TYPE_LAST - MAGIC_TYPE_CREATURE_SPELL_FREEZE, MAGIC_TYPE_CREATURE_SPELL_FREEZE);
#undef LOAD_MAGIC
	if (loader->ErrorCount)
		had_errors = true;

#define LOAD_INFO_ARRAY(info_str, info_array)                                                                          \
	LoadIt(loader, (char*)info_str, info_array, ARRAY_SIZE(info_array), use_binary, &file)
	LOAD_INFO_ARRAY("DETAIL_MAGIC_EFFECT_INFO", GMagicEffectInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_SPELL_SEEDS", GSpellSeedInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_ANIMAL_INFO", GAnimalInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_CREATURE_INFO", CreatureInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_CREATURE_BALANCE", DifferentCreatureInfo::Infos);
	Creature::CopyDifferentCreatureInfoToCreatureInfo();
	LOAD_INFO_ARRAY("DETAIL_CREATURE_DESIRE_INITIAL_CYCLE_TIME", CreatureDesireForType::InitialIncreaseTime);
	LOAD_INFO_ARRAY("DETAIL_CREATURE_DEVELOPMENT", CreatureDevelopmentPhaseEntry::Infos);
	LOAD_INFO_ARRAY("DETAIL_CREATURE_DEVELOPS_TIME", CreatureDevelopmentDurationEntry::Infos);
	LOAD_INFO_ARRAY("DETAIL_CITADEL_INFO", GCitadelInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_CITADEL_HEART_INFO", GCitadelHeartInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_CREATURE_PEN_INFO", GCreaturePenInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_WORSHIP_SITE_INFO", GWorshipSiteInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_SPELL_ICON_INFO", GSpellIconInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_ABODE_INFO", GAbodeInfo::AbodeInfos);
	LOAD_INFO_ARRAY("DETAIL_VILLAGER_INFO", GVillagerInfo::InfoList);
	LOAD_INFO_ARRAY("DETAIL_SPECIAL_VILLAGER_INFO", GSpecialVillagerInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_TREE_INFO", GTreeInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_MISC_INFO", GSingleMapFixedInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_HIGHLIGHT_INFO", GScriptHighlightInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_MAP_SHIELD_INFO", GMapShieldInfo::Infos);
	LoadIt(loader, (char*)"DETAIL_BALL_INFO", GBallInfo::GetInfo(), 1, use_binary, &file);
	LOAD_INFO_ARRAY("DETAIL_TOWN_INFO", GTownInfo::Definitions);
	LOAD_INFO_ARRAY("DETAIL_JOB_INFO", GJobInfo::InfoList);
	LOAD_INFO_ARRAY("DETAIL_FEATURE_INFO", GFeatureInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_FLOWERS_INFO", GFlowersInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_ANIMATED_STATIC_INFO", GAnimatedStaticInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_MOBILE_OBJECT_INFO", GMobileObjectInfo::InfoList);
	LOAD_INFO_ARRAY("DETAIL_SCAFFOLD_INFO", GScaffoldInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_MOBILE_STATIC_INFO", GMobileStaticInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_POT_INFO", GPotInfo::InfoList);
	LOAD_INFO_ARRAY("DETAIL_PRAYER_ICON_INFO", GPrayerIconInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_PRAYER_SITE_INFO", GPrayerSiteInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_SHOW_NEEDS_INFO", GShowNeedsInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_TOWN_DESIRE_INFO", GTownDesireInfo::InfoList);
	LOAD_INFO_ARRAY("DETAIL_WORSHIP_SITE_UPGRADE_INFO", GWorshipSiteUpgradeInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_HELP_SPIRIT_INFO", HelpSpiritInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_SHOT_INFO", GArrowInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_SPOT_VISUAL", GSpotVisualInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_EFFECT_INFO", GEffectInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_FIELD_INFO", GFieldInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_FIELD_TYPE_INFO", GFieldTypeInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_FISH_FARM_INFO", GFishFarmInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_FOOTBALL_POSITION_INFO", GFootballPositionInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_PLAYTIME_INFO", GPlaytimeInfo::Infos);
	LoadIt(loader, (char*)"DETAIL_PLAYER_INFO", &GPlayerInfo::Info, 1, use_binary, &file);

#ifdef VERSION_BW1WCI
	LoadIt(loader, (char*)"DETAIL_SOUND_INFO", &GSoundInfo::Info, 1, use_binary, &file);
	LoadIt(loader, (char*)"DETAIL_BELIEF_INFO", &GBeliefInfo::Info, 1, use_binary, &file);
	LOAD_INFO_ARRAY("DETAIL_HELP_SPRITES_GUIDANCE", GHelpSpritesGuidance::Infos);
	LoadIt(loader, (char*)"DETAIL_INFLUENCE_INFO", &GInfluenceInfo::Info, 1, use_binary, &file);
	LoadIt(loader, (char*)"DETAIL_HELP_SYSTEM_INFO", &HelpSystemInfo::Info, 1, use_binary, &file);
#else
	if (use_binary)
	{
		GSoundInfo::Info.LoadBinary(&file);
	}
	else
	{
		loader->Cursor = loader->TextBuffer;
		unsigned long size = loader->LoadData((char*)"DETAIL_SOUND_INFO", 0, (unsigned long*)loader->Cursor);
		if (size == 0 || GSoundInfo::Info.Load(&loader->Cursor, &file) != size)
			loader->ErrorCount++;
	}
	if (use_binary)
	{
		GBeliefInfo::Info.LoadBinary(&file);
	}
	else
	{
		loader->Cursor = loader->TextBuffer;
		unsigned long size = loader->LoadData((char*)"DETAIL_BELIEF_INFO", 0, (unsigned long*)loader->Cursor);
		if (size == 0 || GBeliefInfo::Info.Load(&loader->Cursor, &file) != size)
			loader->ErrorCount++;
	}
	LOAD_INFO_ARRAY("DETAIL_HELP_SPRITES_GUIDANCE", GHelpSpritesGuidance::Infos);
	if (use_binary)
	{
		GInfluenceInfo::Info.LoadBinary(&file);
	}
	else
	{
		loader->Cursor = loader->TextBuffer;
		unsigned long size = loader->LoadData((char*)"DETAIL_INFLUENCE_INFO", 0, (unsigned long*)loader->Cursor);
		if (size == 0 || GInfluenceInfo::Info.Load(&loader->Cursor, &file) != size)
			loader->ErrorCount++;
	}
	if (use_binary)
	{
		HelpSystemInfo::Info.LoadBinary(&file);
	}
	else
	{
		loader->Cursor = loader->TextBuffer;
		unsigned long size = loader->LoadData((char*)"DETAIL_HELP_SYSTEM_INFO", 0, (unsigned long*)loader->Cursor);
		if (size == 0 || HelpSystemInfo::Info.Load(&loader->Cursor, &file) != size)
			loader->ErrorCount++;
	}
#endif

	LOAD_INFO_ARRAY("DETAIL_ALIGNMENT_INFO", GAlignmentInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_REACTION", GInfoArrays::ReactionInfos);
	LOAD_INFO_ARRAY("DETAIL_CREATURE_ACTION", CreatureActionInfo::g_CreatureActionInfos);
	LOAD_INFO_ARRAY("DETAIL_CREATURE_DESIRE_ACTION_TABLE", CreatureDesireActionEntry::g_CreatureDesireActionEntries);
	Creature::ComputeActionIndices();
	LOAD_INFO_ARRAY("DETAIL_CREATURE_COMPASSION_FOR_TOWN_ACTION_TABLE",
	                CreatureDesireActionEntry::g_CompassionForTownActionTable);
	LOAD_INFO_ARRAY("DETAIL_CREATURE_COMPASSION_FOR_CREATURE_ACTION_TABLE",
	                CreatureDesireActionEntry::g_CompassionForCreatureActionTable);
	LOAD_INFO_ARRAY("DETAIL_CREATURE_DESIRE_DEPENDENCIES", CreatureDesireDependency::g_CreatureDesireDependency);
	LOAD_INFO_ARRAY("DETAIL_CREATURE_DESIRE_TABLE", CreatureInitialDesireInfo::g_CreatureInitialDesireInfos);
	LOAD_INFO_ARRAY("DETAIL_CREATURE_DESIRE_SOURCE_TABLE", CreatureDesireSourceTable::Table);
	LOAD_INFO_ARRAY("DETAIL_CREATURE_INITIAL_DESIRE_SOURCE_VALUE", CreatureInitialSourceInfo::InitialValue);
	LOAD_INFO_ARRAY("DETAIL_CREATURE_INITIAL_DESIRE_SOURCE_THRESHOLD", CreatureInitialSourceInfo::InitialThreshold);
	LOAD_INFO_ARRAY("DETAIL_CREATURE_DESIRE_SOURCE_THRESHOLD_BOUNDS", CreatureSourceBoundsInfo::ThresholdBounds);
	LOAD_INFO_ARRAY("DETAIL_CREATURE_DESIRE_ATTRIBUTE_TABLE",
	                CreatureDesireAttributeEntry::g_CreatureDesireAttributeEntries);
	LOAD_INFO_ARRAY("DETAIL_CREATURE_NORMAL_ACTION_KNOWN_ABOUT_TABLE",
	                CreatureActionKnownAboutEntry::NormalActionKnownAboutInfo);
	LOAD_INFO_ARRAY("DETAIL_CREATURE_MAGIC_ACTION_KNOWN_ABOUT_TABLE",
	                CreatureMagicActionKnownAboutEntry::MagicActionKnownAboutInfo);
	LOAD_INFO_ARRAY("DETAIL_MIMIC_PLAYER_ACTION_TABLE", CreatureMimicInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_TERRAIN_MATERIAL_INFO", GTerrainMaterialInfo::Infos);
	GObjectInfo::DefaultAIPlayerObjectInfo.type = OBJECT_TYPE_COMPUTER_PLAYER;
	LOAD_INFO_ARRAY("DETAIL_TRIBE_INFO", GTribeInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_SPEED_THRESHOLD", GSpeedThreshold::InfoList);
	LOAD_INFO_ARRAY("DETAIL_PBALL_INFO", GPBallInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_PFOOTBALL_INFO", GPFootballInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_PFOOTBALL_POSITION_INFO", GPFootballPositionInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_DANCE_INFO", GDanceInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_VILLAGER_STATE_TABLE_INFO", GVillagerStateTableInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_ANIMAL_STATE_TABLE_INFO", GAnimalStateTableInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_TOTEM_STATUE_INFO", GTotemStatueInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_BIG_FOREST_INFO", GBigForestInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_FURNITURE_INFO", GFurnitureInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_WEATHER_INFO", GWeatherInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_CLIMATE_INFO", GClimateInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_SPELL_SYSTEM_INFO", GSpellSystemInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_VORTEX_TYPE", GVortexInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_MAGIC_FIREBALL_TYPE", GMagicFireBallInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_REWARD_INFO", GRewardInfo::Infos);
	LoadIt(loader, (char*)"DETAIL_LEASH_SELECTOR_INFO", &GLeashSelectorInfo::Instance, 1, use_binary, &file);
	LOAD_INFO_ARRAY("DETAIL_REWARD_PROGRESS_GOOD_TYPE", GRewardProgress::InfosGood);
	LOAD_INFO_ARRAY("DETAIL_REWARD_PROGRESS_EVIL_TYPE", GRewardProgress::InfosEvil);
	LOAD_INFO_ARRAY("DETAIL_SPOOKY_NAMES", GSpookyVoiceInfo::Infos);
	LOAD_INFO_ARRAY("DETAIL_OPPOSING_PLAYERS_CREATURE", GInfoArrays::ScriptOpposingCreatures);
	LOAD_INFO_ARRAY("DETAIL_HELP_SYSTEM_TOOLTIPS_INFO", GToolTipsInfo::Infos);
#ifdef VERSION_BW1WCI
	LOAD_INFO_ARRAY("DETAIL_CREATURE_ISLES_BUILDINGS_INFO", GCreatureIslesBuldingsInfo::Infos);
#endif
#undef LOAD_INFO_ARRAY

	if (loader->ErrorCount)
		had_errors = true;
	delete loader;

#ifdef VERSION_BW1WCI
	if (!use_binary)
	{
		CollateLists(list);
		WriteInfoIDs(file);
		file.Close();
		_unlink(dat_name);
		if (!had_errors)
			rename(tmp_name, dat_name);
	}
	else
	{
		ReadInfoIDs(file, list);
		file.Close();
	}

	GenerateVariableAmmendments();
#else
	file.Close();

	if (!use_binary)
	{
		_unlink(dat_name);
		if (!had_errors)
			rename(tmp_name, dat_name);
	}

	generate_variable_ammendments();
#endif
}

#ifdef VERSION_BW1WCI
void GBalance::CollateLists(LHListHeadTail<GBaseInfo>& list)
{
	for (int i = 0; i < LOADER_VERSIONS_LAST; i++)
	{
		if (list.tail != NULL)
			list.tail->next.Set(Lists[i].Get());
		list.tail = Lists[i].tail;
		list.count = list.count + Lists[i].count;
		if (list.Get() == NULL)
			list.Set(Lists[i].Get());
	}

	unsigned long id = 0;
	for (GBaseInfo* info = list.Get(); info != NULL; info = info->next.Get())
		info->SetInfoID(id++);
}

void GBalance::AddToLists(GBaseInfo* info, unsigned long version)
{
	Lists[version].AddToFirst(info);
	AllInfos.Add(info);
}

void GBalance::WriteInfoIDs(LHReleasedFile& file)
{
	unsigned long* ids = NEW(748) unsigned long[AllInfos.count];
	unsigned long  i = 0;
	for (LHLinkedNode<GBaseInfo*>* node = AllInfos.GetStart(); node != NULL; node = node->next.Get())
		ids[i++] = node->payload->GetInfoID();
	file.WriteSegmentData(ids, AllInfos.count * sizeof(unsigned long));
	delete ids;
}

void GBalance::ReadInfoIDs(LHReleasedFile& file, LHListHeadTail<GBaseInfo>& list)
{
	unsigned long* ids = NEW(762) unsigned long[list.count];
	file.GetSegmentData(ids, list.count * sizeof(unsigned long), -1);
	unsigned long i = 0;
	for (GBaseInfo* info = list.Get(); info != NULL; info = info->next.Get())
	{
		info->SetInfoID(ids[i]);
		i++;
	}
	delete ids;
}
#endif
