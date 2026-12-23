#ifndef BW1_DECOMP_BALANCE_INCLUDED_H
#define BW1_DECOMP_BALANCE_INCLUDED_H

#include <string.h> /* For _stricmp */

#include <chlasm/CreatureEnum.h> /* For CREATURE_TYPE_LAST */
#include <chlasm/Enum.h>         /* For NUM_REACTION_FUNCTIONS */

#include "MapCellConstants.h" /* For MetresPerMapCell */

class GScriptOpposingCreature;
class ReactionInfo;

#ifdef VERSION_BW1WCI
#include <assert.h> /* For static_assert */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For LHLinkedList */
#include <Lionhead/LHLib/ver5.0/LHListHead.h>   /* For LHListHeadTail */
#include <Lionhead/LHLib/ver5.0/LHWin.h>        /* For NEW */

class GBaseInfo;
class GMagicInfo;
class LHFile;
class LHReleasedFile;
struct LHDir;
struct LoaderAnon;

class GBalance
{
public:
	class GInfoFileTable
	{
	public:
		char FileName[50];

		// BW1WCI inlined BW1MCI119 inlined
		static GInfoFileTable* GetInfoFile() { return InfoFiles; }
		// BW1WCI 0042c830 BW1MCI119 011b4140
		static int GetNoOfElementsInInfoFileTable();
		// BW1WCI 0042c860 BW1MCI119 inlined
		static char* JustFileName(char* path, unsigned long length);
		// BW1WCI 0042c7d0 BW1MCI119 011b4200
		static int InInfoFileTable(char* name);

		// BW1WCI 00a3b0e0 BW1MCI119 017d4418
		static GInfoFileTable InfoFiles[];
	};

	LHListHeadTail<GBaseInfo> Lists[LOADER_VERSIONS_LAST];
	LHLinkedList<GBaseInfo*>  AllInfos;

	// BW1WCI 00a3b0d0 BW1MCI119 017d440c
	static char* VersionNames[LOADER_VERSIONS_LAST];

	// BW1WCI 0042c6f0 BW1MCI119 011b46d0
	GBalance();
	// BW1WCI 0042c720 BW1MCI119 011b4520
	~GBalance();

	// BW1WCI 0042c770 BW1MCI119 011b4440
	void GenerateVariableAmmendments();
	// BW1WCI 0042c880 BW1MCI119 011b4050
	bool FileModifiedBefore(LHDir& newer, LHDir& older);
	// BW1WCI 0042c930 BW1MCI119 0119fed0
	void LoadVariables(LHListHeadTail<GBaseInfo>& list);
	// BW1WCI 00430460 BW1MCI119 0119fda0
	void CollateLists(LHListHeadTail<GBaseInfo>& list);
	// BW1WCI 004304c0 BW1MCI119 0119fba0
	void AddToLists(GBaseInfo* info, unsigned long version);
	// BW1WCI 00430510 BW1MCI119 0119fa70
	void WriteInfoIDs(LHReleasedFile& file);
	// BW1WCI 00430570 BW1MCI119 0119f970
	void ReadInfoIDs(LHReleasedFile& file, LHListHeadTail<GBaseInfo>& list);

	// BW1WCI inlined BW1MCI119 inlined
	template <class T>
	void LoadMagic(T* dummy, LoaderAnon* loader, char* info_str, unsigned long count, unsigned long start,
	               bool use_binary, LHFile* file)
	{
		GMagicInfo** infos = GMagicInfo::GetInfo();
		if (use_binary)
		{
			for (unsigned long i = 0; i < count; i++)
			{
				T* info = NEW(81) T;
				info->LoadBinary(file);
				infos[start++] = info;
			}
		}
		else
		{
			for (unsigned long i = 0; i < count; i++)
			{
				T* info = NEW(93) T;
				loader->Cursor = loader->TextBuffer;
				long          version = LOADER_VERSIONS_MAIN;
				unsigned long size = loader->LoadData(info_str, i, (unsigned long*)loader->Cursor, version);
				if (size == 0)
					return;
				if (info->Load(&loader->Cursor, file) != size)
					loader->Error();
				infos[start++] = info;
				AddToLists(info, version);
			}
		}
	}

	// BW1WCI 004305d0 BW1MCI119 inlined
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
				long          version = LOADER_VERSIONS_MAIN;
				unsigned long size = loader->LoadData(info_str, i, (unsigned long*)loader->Cursor, version);
				if (size)
				{
					if (info_array[i].Load(&loader->Cursor, file) != size)
					{
						loader->Error();
					}
					else
					{
						AddToLists(&info_array[i], version);
					}
				}
				else
				{
					loader->Error();
					return;
				}
			}
		}
	}
};
static_assert(sizeof(GBalance) == 0x2c, "Data type is of wrong size");
#else
class GInfoFileTable
{
public:
	char FileName[50];

	// BW1W120 inlined BW1M119 0118cda0
	static GInfoFileTable* GetInfoFile() { return InfoFiles; }
	// BW1W120 inlined BW1M119 0118cad0
	static int GetNoOfElementsInInfoFileTable()
	{
		int count = 0;
		while (true)
		{
			if (_stricmp(GetInfoFile()[count].FileName, "") == 0)
				return count;
			count++;
		}
	}
	// BW1W120 0042fb90 BW1M119 0118ca60
	static char* JustFileName(char* path, unsigned long length)
	{
		for (unsigned long i = length; i > 0; i--)
		{
			if (path[i] == '\\')
				return path + i + 1;
		}
		return path;
	}
	// BW1W120 inlined BW1M119 inlined
	static int InInfoFileTable(char* name)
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

	// BW1W120 009cb628
	static GInfoFileTable InfoFiles[];
};
#endif

#include "InfoArrays.h" /* For class GInfoArrays */

inline float GetBalanceMetresPerMapCell()
{
	return MetresPerMapCell;
}

#ifndef VERSION_BW1WCI
// BW1W120 0042b400 BW1M119 0118cde0
void generate_variable_ammendments(void);
// BW1W120 0042b460 BW1M119 0118ad30
void load_variables(void);
#endif

#endif /* BW1_DECOMP_BALANCE_INCLUDED_H */
