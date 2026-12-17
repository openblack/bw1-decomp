#include "LocalBase.h"

#include <Lionhead/LHLib/ver5.0/LHHeap2.h> /* For class UniqueKeyHeap */

#include "SpellSeedGraphic.h"

void* LocalBase::operator new(size_t size, const char* file_name, uint32_t line)
{
	return operator new(size);
}

void* LocalBase::operator new[](size_t size, const char* file_name, uint32_t line)
{
	return operator new[](size);
}

void LocalBase::operator delete(void* ptr, size_t size, const char* file_name, uint32_t line)
{
	operator delete(ptr, size);
}

void LocalBase::operator delete[](void* ptr, size_t size, const char* file_name, uint32_t line)
{
	operator delete[](ptr, size);
}

void* LocalBase::operator new(size_t size)
{
	return LocalObjectHeap->New(size);
}

void LocalBase::operator delete(void* ptr, size_t size)
{
	LocalObjectHeap->Delete(ptr, size);
}

void* LocalBase::operator new[](size_t size)
{
	return NULL;
}

void LocalBase::operator delete[](void* ptr, size_t size) {}

void* SpellSeedGraphic::operator new(size_t size)
{
	return LocalObjectHeap->New(size);
}

void SpellSeedGraphic::operator delete(void* ptr, size_t size)
{
	LocalObjectHeap->Delete(ptr, size);
}
