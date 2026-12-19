#ifndef BW1_DECOMP_POOL_INCLUDED_H
#define BW1_DECOMP_POOL_INCLUDED_H

#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint32_t */
#include <string.h> /* For memset */

#define POOL_BLOCK_DATA_SIZE 0x1ff0
#define POOL_FILL_BYTE       0xcd

class Pool
{
public:
	struct Element
	{
		Element* Next;
	};

	struct Block
	{
		Block* Next;
		char   Data[POOL_BLOCK_DATA_SIZE];
	};

	Block*   Blocks;
	uint32_t ElementSize;
	Element* FreeList;

	// BW1W120 006759e0 BW1M119 013ee8c0
	Pool();
	// BW1W120 006759f0 BW1M119 013ee840
	~Pool();

	// BW1W120 inlined BW1M119 inlined
	void SetElementSize(uint32_t size)
	{
		if (FreeList == NULL)
		{
			ElementSize = size;
		}
	}

	// BW1W120 006758e0 BW1M119 inlined
	void Grow()
	{
		if (ElementSize != 0)
		{
			Block* block = new Block;
			block->Next = Blocks;
			Blocks = block;
			uint32_t count = sizeof(block->Data) / ElementSize;
			char*    first = block->Data;
			char*    last = first + count * ElementSize - ElementSize;
			for (char* element = first; element < last; element += ElementSize)
			{
				((Element*)element)->Next = (Element*)(element + ElementSize);
			}
			((Element*)last)->Next = NULL;
			FreeList = (Element*)first;
		}
	}

	// BW1W120 inlined BW1M119 inlined
	void* Alloc()
	{
		if (FreeList == NULL)
		{
			Grow();
		}
		Element* element = FreeList;
		FreeList = element->Next;
		memset(element, POOL_FILL_BYTE, ElementSize);
		return element;
	}

	// BW1W120 inlined BW1M119 inlined
	void Free(void* element)
	{
		((Element*)element)->Next = FreeList;
		FreeList = (Element*)element;
	}
};

static_assert(sizeof(Pool) == 0xc, "Data type is of wrong size");

#endif /* BW1_DECOMP_POOL_INCLUDED_H */
