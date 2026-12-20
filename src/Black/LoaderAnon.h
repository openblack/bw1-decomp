#ifndef BW1_DECOMP_LOADER_ANON_INCLUDED_H
#define BW1_DECOMP_LOADER_ANON_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <re_common.h> /* For bool32_t */

#ifdef VERSION_BW1WCI
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For operator new(size_t, const char *, uint32_t) */
#endif

// Forward Declares

class LHFile;

#define LOADER_ANON_LOAD_ID_SIZE 12

#define ANON_INSTANCE_STRING_SIZE 0x200

#ifdef VERSION_BW1WCI
struct AnonField;

struct AnonInstance
{
	char Name[0x60];
	union {
		unsigned long ULong;
		float         Float;
		char          String[ANON_INSTANCE_STRING_SIZE];
	} Value;
	char          TypeInstance[0x80];
	AnonField*    Field;
	AnonInstance* Next;
};
static_assert(sizeof(AnonInstance) == 0x2e8, "Data type is of wrong size");

struct AnonField
{
	char           Name[0x80];
	char           TypeName[0x80];
	char           Detail[12];
	unsigned long  NumInstances;
	uint16_t       field_0x110;
	uint16_t       Size;
	uint8_t        Index;
	bool32_t       HasDetail;
	AnonInstance** Instances;
	AnonField*     Next;
	long           NumVersions;

	// BW1WCI inlined BW1MCI119 inlined
	AnonField(long num_versions)
	{
		NumVersions = num_versions;
		Instances = (AnonInstance**)NEW(72) AnonInstance* [num_versions];
	}

	// BW1WCI 0060afd0 BW1MCI119 0111bf60
	~AnonField();

	// BW1WCI 0060afa0 BW1MCI119 inlined
	void InitInstances();

	// BW1WCI 0060ad70 BW1MCI119 0111c250
	AnonInstance* AddInstance(char* name, unsigned long value, long version);
	// BW1WCI 0060ae20 BW1MCI119 0111c130
	AnonInstance* AddInstance(char* name, float value, long version);
	// BW1WCI 0060aed0 BW1MCI119 0111bff0
	AnonInstance* AddInstance(char* name, char* value, long version);
};
static_assert(sizeof(AnonField) == 0x128, "Data type is of wrong size");

struct AnonGroup
{
	char       Name[0x88];
	AnonField* Fields;
	AnonGroup* Next;
	uint32_t   field_0x90;

	// BW1WCI inlined BW1MCI119 011a5850
	~AnonGroup()
	{
		delete Fields;
		delete Next;
	}

	// BW1WCI 0060ad30 BW1MCI119 inlined
	void AddField(AnonField* field);
};
static_assert(sizeof(AnonGroup) == 0x94, "Data type is of wrong size");
#else
struct AnonField;

struct AnonInstance
{
	char Name[0x60];
	union {
		unsigned long ULong;
		float         Float;
		char          String[ANON_INSTANCE_STRING_SIZE];
	} Value;
	char          TypeInstance[0x80];
	AnonField*    Field;
	AnonInstance* Next;

	// BW1W120 0042fc40 BW1M119 0118c4d0
	~AnonInstance() { delete Next; }
};
static_assert(sizeof(AnonInstance) == 0x2e8, "Data type is of wrong size");

struct AnonField
{
	char          Name[0x80];
	char          TypeName[0x80];
	char          Detail[12];
	unsigned long NumInstances;
	uint16_t      field_0x110;
	uint16_t      Size;
	uint8_t       Index;
	bool32_t      HasDetail;
	AnonInstance* Instances;
	AnonField*    Next;

	// BW1W120 0042fc70 BW1M119 inlined
	~AnonField()
	{
		delete Instances;
		delete Next;
	}

	// BW1W120 005f2d80 BW1M119 01109c30
	AnonInstance* AddInstance(char* name, unsigned long value);
	// BW1W120 005f2e20 BW1M119 01109b20
	AnonInstance* AddInstance(char* name, float value);
	// BW1W120 005f2ec0 BW1M119 011099e0
	AnonInstance* AddInstance(char* name, char* value);
};
static_assert(sizeof(AnonField) == 0x124, "Data type is of wrong size");

struct AnonGroup
{
	char       Name[0x88];
	AnonField* Fields;
	AnonGroup* Next;
	uint32_t   field_0x90;

	// BW1W120 0042fcc0 BW1M119 0118c400
	~AnonGroup()
	{
		delete Fields;
		delete Next;
	}

	// BW1W120 005f2d40 BW1M119 inlined
	void AddField(AnonField* field);
};
static_assert(sizeof(AnonGroup) == 0x94, "Data type is of wrong size");
#endif

struct LoaderAnon
{
	AnonGroup* Groups;
	AnonGroup* CurrentGroup;
	char       DetailPrefix[0x80];
	char       EnumPrefix[0x80];
#ifdef VERSION_BW1WCI
	char VersionPrefix[0x80];
#endif
	char           LoadId[LOADER_ANON_LOAD_ID_SIZE];
	bool32_t       UseLoadId;
	unsigned char  TextBuffer[0x2000];
	unsigned char* Cursor;
	uint32_t       ErrorCount;
	uint32_t       NumTruncatedStrings;
#ifdef VERSION_BW1WCI
	char** VersionNames;
	long   NumVersions;
#endif

#ifdef VERSION_BW1WCI
	// BW1WCI 0060aa80 BW1MCI119 0111c500
	LoaderAnon(char* detail_prefix, char* enum_prefix, char* load_id, char* version_prefix, long num_versions,
	           char** version_names);
#else
	// BW1W120 005f2af0 BW1M119 01109ea0
	LoaderAnon(char* detail_prefix, char* enum_prefix, char* load_id);
#endif
	// BW1W120 0042fbb0 BW1M119 inlined
	~LoaderAnon() { delete Groups; }

#ifndef VERSION_BW1WCI
	// BW1W120 005f2bb0 BW1M119 inlined
	AnonGroup* AddGroup(char* name);
	// BW1W120 005f2c10 BW1M119 01109d40
	AnonField* AddField(char* group_name, char* field_name, unsigned long index, unsigned long size, char* detail);
	// BW1W120 005f2d00 BW1M119 inlined
	AnonGroup* FindGroup(char* name);
	// BW1W120 005f2f90 BW1M119 011096d0
	unsigned long LoadData(char* info_str, char* id, unsigned long* buffer);
#endif
	// BW1W120 005f32f0 BW1M119 011090c0
	void ReadVariableFile(char* file_name);
#ifdef VERSION_BW1WCI
	// BW1WCI 0060ab70 BW1MCI119 inlined
	AnonGroup* AddGroup(char* name);
	// BW1WCI 0060abd0 BW1MCI119 0111c350
	AnonField* AddField(char* group_name, char* field_name, unsigned long index, unsigned long size, char* detail);
	// BW1WCI 0060acf0 BW1MCI119 inlined
	AnonGroup* FindGroup(char* name);
	// BW1WCI 0060b000 BW1MCI119 0111bc20
	unsigned long LoadData(char* info_str, char* id, unsigned long* buffer, long& version);
	// BW1WCI 0060b200 BW1MCI119 0111bb70
	unsigned long LoadData(char* info_str, unsigned long index, unsigned long* buffer, long& version);
	// BW1WCI 0060b240 BW1MCI119 inlined
	bool32_t IsDetailIncluded(AnonField* field);
	// BW1WCI 0060b2f0 BW1MCI119 0111ba60
	char* IdFromPos(char* info_str, unsigned long index);
	// BW1WCI 0060b350 BW1MCI119 inlined
	void SetValue(void* dest, unsigned long size, unsigned long value);
	// BW1WCI 0060b390 BW1MCI119 0111b900
	void SetValue(void* dest, unsigned long size, char* value);
	// BW1WCI 0060b770 BW1MCI119 inlined
	long VersionFromName(char* version_name);
	// BW1WCI 0060b7d0 BW1MCI119 0111b380
	char* ReadLineFromBuffer(char* line, long max_length, char* source);
	// BW1WCI 0060b8a0 BW1MCI119 0111afe0
	void StoreFieldNames(char* line);
	// BW1WCI 0060bbd0 BW1MCI119 0111ac50
	void StoreInstances(char* line, long version);
	// BW1WCI 0060be60 BW1MCI119 inlined
	AnonField* FindField(AnonGroup* group, uint8_t index);
	// BW1WCI 0060be90 BW1MCI119 inlined
	void RemoveChar(char* dest, char* src, char c);
	// BW1WCI inlined BW1MCI119 011b3bc0
	uint32_t Error() { return ++ErrorCount; }
#else
	// BW1W120 005f3120 BW1M119 01109630
	unsigned long LoadData(char* info_str, unsigned long index, unsigned long* buffer);
	// BW1W120 005f3160 BW1M119 inlined
	bool32_t IsDetailIncluded(AnonField* field);
	// BW1W120 005f3210 BW1M119 01109530
	char* IdFromPos(char* info_str, unsigned long index);
	// BW1W120 005f3250 BW1M119 inlined
	void SetValue(void* dest, unsigned long size, unsigned long value);
	// BW1W120 005f3290 BW1M119 011093d0
	void SetValue(void* dest, unsigned long size, char* value);
	// BW1W120 005f35b0 BW1M119 01108f30
	char* ReadLineFromBuffer(char* line, long max_length, char* source);
	// BW1W120 005f3680 BW1M119 01108b90
	void StoreFieldNames(char* line);
	// BW1W120 005f39b0 BW1M119 01108860
	void StoreInstances(char* line);
	// BW1W120 005f3bb0 BW1M119 inlined
	AnonField* FindField(AnonGroup* group, uint8_t index);
	// BW1W120 005f3be0 BW1M119 inlined
	void RemoveChar(char* dest, char* src, char c);
#endif
};
#ifdef VERSION_BW1WCI
static_assert(sizeof(LoaderAnon) == 0x21ac, "Data type is of wrong size");
#else
static_assert(sizeof(LoaderAnon) == 0x2124, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_LOADER_ANON_INCLUDED_H */
