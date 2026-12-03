#ifndef BW1_DECOMP_LOADER_ANON_INCLUDED_H
#define BW1_DECOMP_LOADER_ANON_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <re_common.h> /* For bool32_t */

// Forward Declares

class LHFile;

#define LOADER_ANON_LOAD_ID_SIZE 12

#ifdef VERSION_BW1WCI
struct AnonField;

struct AnonInstance
{
	uint8_t       field_0x0[0x2e0];
	AnonField*    Field;
	AnonInstance* Next;
};

struct AnonField
{
	uint8_t        field_0x0[0x11c];
	AnonInstance** Instances;
	AnonField*     Next;
	long           NumVersions;

	// BW1WCI 0060afd0 BW1MCI119 0111bf60
	~AnonField();
};

struct AnonGroup
{
	uint8_t    field_0x0[0x88];
	AnonField* Fields;
	AnonGroup* Next;
	uint32_t   field_0x90;

	// BW1WCI inlined BW1MCI119 011a5850
	~AnonGroup()
	{
		delete Fields;
		delete Next;
	}
};
#else
struct AnonInstance
{
	uint8_t       field_0x0[0x2e4];
	AnonInstance* Next;

	// BW1W120 0042fc40 BW1M119 0118c4d0
	~AnonInstance() { delete Next; }
};

struct AnonField
{
	uint8_t       field_0x0[0x11c];
	AnonInstance* Instances;
	AnonField*    Next;

	// BW1W120 0042fc70 BW1M119 inlined
	~AnonField()
	{
		delete Instances;
		delete Next;
	}
};

struct AnonGroup
{
	uint8_t    field_0x0[0x88];
	AnonField* Fields;
	AnonGroup* Next;

	// BW1W120 0042fcc0 BW1M119 0118c400
	~AnonGroup()
	{
		delete Fields;
		delete Next;
	}
};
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

	// BW1W120 005f32f0 BW1M119 011090c0
	void ReadVariableFile(char* file_name);
#ifdef VERSION_BW1WCI
	// BW1WCI 0060b200 BW1MCI119 0111bb70
	unsigned long LoadData(char* info_str, unsigned long index, unsigned long* buffer, long& version);
	// BW1WCI inlined BW1MCI119 011b3bc0
	uint32_t Error() { return ++ErrorCount; }
#else
	// BW1W120 005f3120 BW1M119 01109630
	unsigned long LoadData(char* info_str, unsigned long index, unsigned long* buffer);
#endif
};
#ifdef VERSION_BW1WCI
static_assert(sizeof(LoaderAnon) == 0x21ac, "Data type is of wrong size");
#else
static_assert(sizeof(LoaderAnon) == 0x2124, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_LOADER_ANON_INCLUDED_H */
