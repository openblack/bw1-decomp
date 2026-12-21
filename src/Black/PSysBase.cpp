#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h> /* For EighthScale */

#include "PSysBase.h"

#include <Lionhead/LH3DLib/development/LH3DRender.h>

#include "Landscape.h"

void* PSysBase::operator new(size_t size, const char* file_name, uint32_t line)
{
	return operator new(size);
}

#ifndef VERSION_BW1W100
void* PSysBase::operator new[](size_t size, const char* file_name, uint32_t line)
{
	return NULL;
}

void PSysBase::operator delete(void* ptr, size_t size, const char* file_name, uint32_t line)
{
	operator delete(ptr, size);
}

void PSysBase::operator delete[](void* ptr, size_t size, const char* file_name, uint32_t line) {}
#endif

PSysBase::StaticData PSysBase::Data;

// BW1W120 00d4e168 BW1M119 null
static uint32_t UnusedStatic2[2] = {0};
// BW1W120 00d4e120 BW1M119 null
static uint32_t UnusedElementSize;

PSysBase::StaticData::StaticData()
{
	Pools[0].SetElementSize(PSYS_BASE_SMALLEST_POOL_ELEMENT_SIZE);
	Pools[1].SetElementSize(PSYS_BASE_SMALLEST_POOL_ELEMENT_SIZE * 2);
	Pools[2].SetElementSize(PSYS_BASE_SMALLEST_POOL_ELEMENT_SIZE * 4);
	Pools[3].SetElementSize(PSYS_BASE_SMALLEST_POOL_ELEMENT_SIZE * 8);
	Pools[4].SetElementSize(PSYS_BASE_SMALLEST_POOL_ELEMENT_SIZE * 16);
}

void* PSysBase::operator new(size_t size)
{
	size /= PSYS_BASE_SMALLEST_POOL_ELEMENT_SIZE;
	if (size == 0)
	{
		return Data.Pools[0].Alloc();
	}
	size /= 2;
	if (size == 0)
	{
		return Data.Pools[1].Alloc();
	}
	size /= 2;
	if (size == 0)
	{
		return Data.Pools[2].Alloc();
	}
	size /= 2;
	if (size == 0)
	{
		return Data.Pools[3].Alloc();
	}
	size /= 2;
	if (size == 0)
	{
		return Data.Pools[4].Alloc();
	}
	return NULL;
}

void PSysBase::operator delete(void* ptr, size_t size)
{
	size /= PSYS_BASE_SMALLEST_POOL_ELEMENT_SIZE;
	if (size == 0)
	{
		Data.Pools[0].Free(ptr);
		return;
	}
	size /= 2;
	if (size == 0)
	{
		Data.Pools[1].Free(ptr);
		return;
	}
	size /= 2;
	if (size == 0)
	{
		Data.Pools[2].Free(ptr);
		return;
	}
	size /= 2;
	if (size == 0)
	{
		Data.Pools[3].Free(ptr);
		return;
	}
	size /= 2;
	if (size == 0)
	{
		Data.Pools[4].Free(ptr);
	}
}

PSysBase::~PSysBase()
{
	Flags |= GAME_THING_FLAG_UNAVAILABLE | GAME_THING_FLAG_DEAD;
}

Pool::Pool()
{
	FreeList = NULL;
	Blocks = NULL;
	ElementSize = 0;
}

Pool::~Pool()
{
	for (Block* block = Blocks; block != NULL; block = block->Next)
	{
	}
}
