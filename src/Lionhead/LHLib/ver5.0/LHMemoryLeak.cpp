// LHLib saw an older LHLinkedList.h in which AddToLast was out of line; see the note there.
#define LH_LINKED_LIST_ADD_TO_LAST_OUT_OF_LINE
#include <Lionhead/LHLib/ver5.0/LHMemoryLeak.h>

#include <stddef.h> /* For size_t */
#include <stdio.h>  /* For FILE, fprintf */
#include <stdlib.h> /* For atexit */
#include <string.h> /* For strcpy, strlen */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For operator new(size_t, const char*, uint32_t) */

// The global call-stack tracer, provided by LHLogR. callstack is a plain global
// (accessed by address, not via the import table); its 512-byte frame slots hold
// the captured function names and the active depth byte sits at offset 0x4000.
class LHDebugStack
{
public:
	char          Frames[32][512]; /* 0x0000 one 512-byte name slot per frame */
	unsigned char Depth;           /* 0x4000 number of active frames */

	// Imported from LHLogR.
	// BW1W120 10002160
#if defined(VERSION_BW1W100)
	__declspec(dllimport) int Initialise() const;
#else
	static __declspec(dllimport) int Initialise();
#endif
	// Imported from LHLogR.
	// BW1W120 100024d0
	__declspec(dllimport) void UpdateStackInformation();

	inline unsigned char GetDepth() const { return Depth; }
	inline const char*   GetFunctionName(int i) { return (unsigned char)i < Depth ? Frames[(unsigned char)i] : NULL; }
};

// BW1W120 00e8c5e8 BW1M119 01369190 (LHCombined Release)
LHDebugStack callstack;

FILE* LHMemoryLeak::f;
// BW1W120 00e905f8 BW1M119 0136d191 (LHCombined Release)
static bool callstack_initialised;

LHLinkedList<LHMemoryLeak*> LHMemoryLeak::leak_logs;

template <> int LHLinkedList<char*>::AddToLast(char* val)
{
	LHLinkedNode<char*>* node;
	if (!val)
	{
		goto fail;
	}
	node = new LHLinkedNode<char*>(val, NULL);
	if (!node)
	{
		goto fail;
	}
	{
		LHLinkedNode<char*>* last = GetLastNode();
		if (last)
		{
			last->next.Set(node);
			++count;
			return 1;
		}
		head.Set(node);
		++count;
		return 1;
	}
fail:
	return 0;
}

void LHMemoryLeak::LeakNode::LogError(const char* msg, bool logStack, bool allocStack)
{
	if (f)
	{
		fprintf(f, "%s(%u): %s\n", FileName, Line, msg);
	}
	if (logStack)
	{
		LogCallStack(allocStack);
	}
}

void LHMemoryLeak::LeakNode::LogCallStack(bool allocStack)
{
	LHLinkedNode<char*>* node;
	if (allocStack)
	{
		node = AllocStack.head.Get();
		if (f)
		{
			fprintf(f, "Allocation call stack:\n");
		}
	}
	else
	{
		node = DeleteStack.head.Get();
		if (f)
		{
			fprintf(f, "Deletion call stack:\n");
		}
	}
	while (node)
	{
		if (f)
		{
			fprintf(f, "     |->%s\n", node->payload);
		}
		node = node->next.Get();
	}
	fprintf(f, "\n");
}

void LHMemoryLeak::LeakNode::GrabFunctionNamesFromDebugStack(LHDebugStack* debugStack, bool allocStack)
{
	for (int i = 1; i < debugStack->GetDepth() - 2; ++i)
	{
		const char* name = debugStack->GetFunctionName(i);
		char*       copy = NEW(63) char[strlen(name) + 1];
		strcpy(copy, name);
		if (allocStack)
		{
			AllocStack.AddToLast(copy);
		}
		else
		{
			DeleteStack.AddToLast(copy);
		}
	}
}

void LHMemoryLeak::LogAllocation(const char* file, int line, void* ptr, int size)
{
	LeakNode* node = NEW(80) LeakNode(file, line, size, ShouldLog, Tag);
	if (!callstack_initialised)
	{
		callstack.Initialise();
		callstack_initialised = true;
	}
	callstack.UpdateStackInformation();
	node->GrabFunctionNamesFromDebugStack(&callstack, true);
	Map[ptr] = node;
}

void LHMemoryLeak::LogDeletion(const char* file, int line, void* ptr)
{
	callstack.UpdateStackInformation();
	std::map<void*, LeakNode*>::iterator it = Map.find(ptr);
	if (it != Map.end())
	{
		LeakNode* node = (*it).second;
		if (node->DeletionLogged)
		{
			node->LogError("This memory has already been deleted!!.", false, true);
			if (f)
			{
				fprintf(f, "First ");
			}
			node->LogCallStack(false);
			if (f)
			{
				fprintf(f, "Second deletion call stack:\n");
			}
			for (int i = 1; i < callstack.GetDepth() - 3; ++i)
			{
				if (f)
				{
					fprintf(f, "     |->%s\n", callstack.GetFunctionName(i));
				}
			}
			fprintf(f, "\n");
		}
		else
		{
			node->GrabFunctionNamesFromDebugStack(&callstack, false);
			node->DeletionLogged = 1;
		}
	}
}

void LHMemoryLeak::DumpLeaks()
{
	for (std::map<void*, LeakNode*>::iterator it = Map.begin(); it != Map.end(); ++it)
	{
		LeakNode* node = (*it).second;
		if (!node->DeletionLogged && node->ShouldLog)
		{
			node->LogError("Memory leak!!", LogLeakStacks, true);
		}
	}
}
