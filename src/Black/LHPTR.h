#ifndef BW1_DECOMP_LHPTR_INCLUDED_H
#define BW1_DECOMP_LHPTR_INCLUDED_H

#include <stddef.h> /* For NULL */

// A one-pointer smart pointer. The Mac symbols keep it for many object references (LHPTR<Object>, LHPTR<Town>,
// LHPTR<GPlayer>, ...) with these members; the header that declared it is unknown.
template <typename T> class LHPTR
{
	T* Pointer;

public:
	LHPTR() : Pointer(NULL) {}
	// BW1W120 00727e40 BW1M119 0152c370
	LHPTR(T* pointer) : Pointer(pointer) {}
	// BW1W120 inlined BW1M119 0152c400
	LHPTR(T& object) : Pointer(&object) {}
	T*    Get() const { return Pointer; }
	void  Set(T* pointer) { Pointer = pointer; }
	void  Clear() { Pointer = NULL; }
	T*    operator->() const { return Pointer; }
	LHPTR operator=(T* pointer)
	{
		Pointer = pointer;
		return *this;
	}
	friend bool operator==(LHPTR lhs, LHPTR rhs) { return lhs.Pointer == rhs.Pointer; }
};

#endif /* BW1_DECOMP_LHPTR_INCLUDED_H */
