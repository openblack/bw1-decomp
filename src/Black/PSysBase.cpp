#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h> /* For EighthScale */

#include "PSysBase.h"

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

// BW1W120 00d4e128
PSysBase::StaticData PSysBase::Data;

PSysBase::StaticData::StaticData()
{
	Pools[0].SetElementSize(32);
	Pools[1].SetElementSize(64);
	Pools[2].SetElementSize(128);
	Pools[3].SetElementSize(256);
	Pools[4].SetElementSize(512);
}

void* PSysBase::operator new(size_t size)
{
	size >>= 5;
	if (size == 0)
	{
		return Data.Pools[0].Alloc();
	}
	size >>= 1;
	if (size == 0)
	{
		return Data.Pools[1].Alloc();
	}
	size >>= 1;
	if (size == 0)
	{
		return Data.Pools[2].Alloc();
	}
	size >>= 1;
	if (size == 0)
	{
		return Data.Pools[3].Alloc();
	}
	size >>= 1;
	if (size == 0)
	{
		return Data.Pools[4].Alloc();
	}
	return NULL;
}

void PSysBase::operator delete(void* ptr, size_t size)
{
	size >>= 5;
	if (size == 0)
	{
		Data.Pools[0].Free(ptr);
		return;
	}
	size >>= 1;
	if (size == 0)
	{
		Data.Pools[1].Free(ptr);
		return;
	}
	size >>= 1;
	if (size == 0)
	{
		Data.Pools[2].Free(ptr);
		return;
	}
	size >>= 1;
	if (size == 0)
	{
		Data.Pools[3].Free(ptr);
		return;
	}
	size >>= 1;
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
