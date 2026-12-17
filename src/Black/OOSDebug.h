#ifndef BW1_DECOMP_OOS_DEBUG_INCLUDED_H
#define BW1_DECOMP_OOS_DEBUG_INCLUDED_H

#include <stdint.h> /* For uint16_t, uint32_t */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For class LHLinkedList */
#include <re_common.h>                          /* For bool32_t */

#define OOS_DEBUG_ENTRY_NAME_LENGTH 29

enum OOS_DEBUG_ENTRY_MODE
{
	OOS_DEBUG_ENTRY_MODE_RAW = 0,
	OOS_DEBUG_ENTRY_MODE_FIELD = 1,
};

enum OOS_DEBUG_FIELD_KIND
{
	OOS_DEBUG_FIELD_KIND_NONE = -1,
	OOS_DEBUG_FIELD_KIND_OBJECT_INDEX = 0,
	OOS_DEBUG_FIELD_KIND_ADDRESS_CHANGED = 1,
	OOS_DEBUG_FIELD_KIND_SIZE_ONLY = 2,
};

struct OOSDebugEntry
{
	uint16_t             Offset;
	uint16_t             Size;
	char                 Name[OOS_DEBUG_ENTRY_NAME_LENGTH + 1];
	uint32_t             BufferOffset;
	bool                 Mode;
	char*                LastAddress;
	OOS_DEBUG_FIELD_KIND Kind;
};

struct OOSDebugBuffer
{
	char*         Data;
	unsigned long Size;

	// BW1W120 0063c320 BW1M119 null
	void Release();
	// BW1W120 0063c330 BW1M119 null
	void Allocate(const unsigned long& size, int reserved);
};

class OOSDebug
{
public:
	LHLinkedList<OOSDebugEntry*> PendingEntries;
	char*                        Base;
	int                          field_0xc;
	OOSDebugEntry*               Entries;
	int                          EntryCount;
	int                          Size;
	char*                        BufferPosition;

	// BW1W120 00d443c4 BW1M119 01a1ea7c
	static char* Buffer;
	// BW1W120 00d443c8 BW1M119 01a1ea78
	static unsigned long BufferSize;
	// BW1W120 00d443a8 BW1M119 01a1ea94
	static LHLinkedList<OOSDebug*> SkipList;
	// BW1W120 00d443b8 BW1M119 01a1ea80
	static LHLinkedList<OOSDebug*> Registered;
	// BW1W120 00d443cc BW1M119 null
	static unsigned long BufferAllocation;

	// BW1W120 0063bcc0 BW1M119 null
	OOSDebug(char* base);
	// BW1W120 0063bd20 BW1M119 null
	~OOSDebug();
	// BW1W120 0063bdb0 BW1M119 null
	__int64 GetChecksum();
	// BW1W120 0063be20 BW1M119 null
	bool IsSkipped();
	// BW1W120 0063be50 BW1M119 null
	void AddEntry(uint16_t offset, uint16_t size, const char* name);
	// BW1W120 0063bed0 BW1M119 null
	void AddFieldEntry(uint16_t offset, const char* name, char* address, int kind);
	// BW1W120 0063bf80 BW1M119 null
	void Reserved(int, int, int, int);
	// BW1W120 0063bf90 BW1M119 null
	void Finalise();
	// BW1W120 0063c1c0 BW1M119 null
	void CopyToBuffer();
	// BW1W120 0063c050 BW1M119 null
	static void LayoutBuffer();
	// BW1W120 0063c130 BW1M119 null
	static void CopyAllToBuffer();
	// BW1W120 0063c160 BW1M119 null
	static OOSDebug* FindByBufferOffset(uint32_t offset);

	// BW1W120 0063c2e0 BW1M119 01117050
	static unsigned long GetOverallChecksum();
};

#endif /* BW1_DECOMP_OOS_DEBUG_INCLUDED_H */
