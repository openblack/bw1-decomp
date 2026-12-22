#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string> /* For the std::ctype<unsigned short>::id guard */
#endif
#include "GameThingWithPos.h"
#include "VillagerNames.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#ifndef VERSION_BW1W130
#include "CellSize.h"
#include "CreatureAttitudeConstants.h"
#endif
#include "OOSDebug.h"

#include <stdlib.h> /* For malloc, realloc, free */
#include <string.h> /* For strncpy, memcpy, memset */

#include <Lionhead/LHLib/ver5.0/LHWin.h>     /* For NEW */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h> /* For LHSPrintf */

#include "Base.h"

static float spare;
static float UnusedValue;
static float Unused;

unsigned long OOSDebug::BufferAllocation;
unsigned long OOSDebug::BufferSize;
char*         OOSDebug::Buffer;

LHLinkedList<OOSDebug*> OOSDebug::Registered;
LHLinkedList<OOSDebug*> OOSDebug::SkipList;

#ifndef VERSION_BW1W100

OOSDebug::OOSDebug(char* base)
{
	Base = base;
	Entries = NULL;
	BufferPosition = NULL;
	Registered.Add(this);
}

OOSDebug::~OOSDebug()
{
	Base = NULL;
	if (Entries)
	{
		delete Entries;
		Entries = NULL;
	}
	Registered.Remove(this);
	if (Registered.count == 0)
	{
		free(Buffer);
		Buffer = NULL;
	}
}

__int64 OOSDebug::GetChecksum()
{
	__int64 checksum = 0;
	for (int i = 0; i < EntryCount; i++)
	{
		for (int j = 1; Entries[j].Size >= 1; j++)
			checksum += (char)(Base + (Entries[j].Offset << 3));
	}
	return checksum;
}

bool OOSDebug::IsSkipped()
{
	return SkipList.IsThisInList(this) == true;
}

void OOSDebug::AddEntry(uint16_t offset, uint16_t size, const char* name)
{
	OOSDebugEntry* entry = NEW(90) OOSDebugEntry;
	entry->Offset = offset;
	entry->Size = size;
	strncpy(entry->Name, name, OOS_DEBUG_ENTRY_NAME_LENGTH);
	entry->Name[OOS_DEBUG_ENTRY_NAME_LENGTH] = '\0';
	entry->Mode = OOS_DEBUG_ENTRY_MODE_RAW;
	entry->LastAddress = NULL;
	entry->Kind = OOS_DEBUG_FIELD_KIND_NONE;
	PendingEntries.Add(entry);
}

void OOSDebug::AddFieldEntry(uint16_t offset, const char* name, char* address, int kind)
{
	OOSDebugEntry* entry = NEW(105) OOSDebugEntry;
	entry->Offset = offset;
	strncpy(entry->Name, LHSPrintf("Ptr:%s", name), OOS_DEBUG_ENTRY_NAME_LENGTH);
	entry->Name[OOS_DEBUG_ENTRY_NAME_LENGTH] = '\0';
	entry->Mode = OOS_DEBUG_ENTRY_MODE_FIELD;
	entry->LastAddress = address;
	entry->Kind = (OOS_DEBUG_FIELD_KIND)kind;
	switch (kind)
	{
	case OOS_DEBUG_FIELD_KIND_OBJECT_INDEX:
		entry->Size = sizeof(int);
		break;
	case OOS_DEBUG_FIELD_KIND_ADDRESS_CHANGED:
		entry->Size = sizeof(bool);
		break;
	}
	PendingEntries.Add(entry);
}

void OOSDebug::Reserved(int, int, int, int) {}

void OOSDebug::Finalise()
{
	Entries = NEW(146) OOSDebugEntry[PendingEntries.count];
	Size = 0;
	int index = 0;
	for (LHLinkedNode<OOSDebugEntry*>* node = PendingEntries.GetStart(); node != NULL; node = node->next.Get())
	{
		Entries[index] = *node->payload;
		Size += node->payload->Size;
		index++;
	}
	EntryCount = PendingEntries.count;
	LayoutBuffer();
	PendingEntries.DeleteAll();
}

void OOSDebug::LayoutBuffer()
{
	int total = 0;
	for (LHLinkedNode<OOSDebug*>* node = Registered.GetStart(); node != NULL; node = node->next.Get())
		total += node->payload->Size;
	BufferAllocation = total + total / 9 + 16;
	if (Buffer == NULL)
		Buffer = (char*)malloc(BufferAllocation);
	else
		Buffer = (char*)realloc(Buffer, BufferAllocation);
	memset(Buffer, 0, BufferAllocation);
	char* position = Buffer;
	BufferSize = 0;
	int offset = 0;
	for (LHLinkedNode<OOSDebug*>* debugNode = Registered.GetStart(); debugNode != NULL;
	     debugNode = debugNode->next.Get())
	{
		debugNode->payload->BufferPosition = position;
		int size = debugNode->payload->Size;
		BufferSize += size;
		position += size;
		OOSDebugEntry* entry = debugNode->payload->Entries;
		for (int i = 0; i < debugNode->payload->EntryCount; i++)
		{
			entry->BufferOffset = offset;
			offset += entry->Size;
			entry++;
		}
	}
}

void OOSDebug::CopyAllToBuffer()
{
	if (Buffer)
	{
		for (LHLinkedNode<OOSDebug*>* node = Registered.GetStart(); node != NULL; node = node->next.Get())
			node->payload->CopyToBuffer();
	}
}

OOSDebug* OOSDebug::FindByBufferOffset(uint32_t offset)
{
	for (LHLinkedNode<OOSDebug*>* node = Registered.GetStart(); node != NULL; node = node->next.Get())
	{
		for (int i = 0; i < node->payload->EntryCount; i++)
		{
			if (node->payload->Entries[i].BufferOffset <= offset &&
			    node->payload->Entries[i].BufferOffset + node->payload->Entries[i].Size > offset)
				return node->payload;
		}
	}
	return NULL;
}

void OOSDebug::CopyToBuffer()
{
	if (BufferPosition == NULL)
		return;
	char* position = BufferPosition;
	for (int i = 0; i < EntryCount; i++)
	{
		OOSDebugEntry* entry = &Entries[i];
		entry->BufferOffset = position - Buffer;
		switch (entry->Mode)
		{
		case OOS_DEBUG_ENTRY_MODE_FIELD:
			switch (entry->Kind)
			{
			case OOS_DEBUG_FIELD_KIND_SIZE_ONLY: {
				::Base* object = *(::Base**)(entry->Offset + Base);
				*(int*)position = object ? object->GetIndexOffset() : -1;
				position += sizeof(int);
				break;
			}
			case OOS_DEBUG_FIELD_KIND_ADDRESS_CHANGED: {
				char* address = entry->Offset + Base;
				bool  changed = address != entry[i].LastAddress;
				*position = changed;
				position++;
				if (changed)
					entry[i].LastAddress = address;
				break;
			}
			case OOS_DEBUG_FIELD_KIND_OBJECT_INDEX: {
				::Base* object = *(::Base**)(Base + entry->Offset);
				*(int*)position = object ? object->GetIndexOffset() : -1;
				position += sizeof(int);
				break;
			}
			}
			break;
		case OOS_DEBUG_ENTRY_MODE_RAW:
			memcpy(position, Base + entry->Offset, entry->Size);
			position += entry->Size;
			break;
		}
	}
}
#endif

unsigned long OOSDebug::GetOverallChecksum()
{
	unsigned long checksum = 0;
	char          index = 0;
	for (unsigned long i = 0; i < BufferSize; i++)
		checksum += Buffer[i] * (++index | 0x10);
	return checksum;
}

#ifndef VERSION_BW1W100
void OOSDebugBuffer::Release() {}

void OOSDebugBuffer::Allocate(const unsigned long& size, int reserved)
{
	Size = size;
	Data = (char*)malloc(Size);
}
#endif
