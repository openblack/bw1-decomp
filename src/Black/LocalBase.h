#ifndef BW1_DECOMP_LOCAL_BASE_INCLUDED_H
#define BW1_DECOMP_LOCAL_BASE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For size_t */
#include <stdint.h> /* For uint32_t */

#include "Base.h" /* For struct Base */

class UniqueKeyHeap;

// BW1W120 00cd3b14
extern UniqueKeyHeap* LocalObjectHeap;

class LocalBase : public Base
{
public:
	// Static methods

	// BW1W120 005f8790 BW1M119 null
	static void* operator new(size_t size, const char* file_name, uint32_t line);
	// BW1W120 005f87a0 BW1M119 null
	static void* operator new[](size_t size, const char* file_name, uint32_t line);
	// BW1W120 005f87b0 BW1M119 null
	static void operator delete(void* ptr, size_t size, const char* file_name, uint32_t line);
	// BW1W120 005f87d0 BW1M119 null
	static void operator delete[](void* ptr, size_t size, const char* file_name, uint32_t line);
	// BW1W120 005f87f0 BW1M119 010a09e0
	static void* operator new(size_t size);
	// BW1W120 005f8810 BW1M119 0110bb90
	static void operator delete(void* ptr, size_t size);
	// BW1W120 005f8830 BW1M119 null
	static void* operator new[](size_t size);
	// BW1W120 005f8840 BW1M119 null
	static void operator delete[](void* ptr, size_t size);

	// Constructors

	// BW1W120 005c2de0 BW1M119 01352d50
	LocalBase() {}
};

#endif /* BW1_DECOMP_LOCAL_BASE_INCLUDED_H */
