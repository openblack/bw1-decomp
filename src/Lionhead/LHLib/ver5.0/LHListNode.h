#ifndef BW1_DECOMP_LH_LIST_NODE_INCLUDED_H
#define BW1_DECOMP_LH_LIST_NODE_INCLUDED_H

#include <stddef.h> /* For NULL */

template <typename T> struct LHListNode
{
	T* value;

	// BW1W120 0056a7a0 BW1M119 0131da90
	T*   Get() { return value; }
	void Set(T* v) { value = v; }

	LHListNode() { Set(NULL); }
	// BW1W120 inlined BW1M119 inlined
	operator T*() const { return value; }
	// BW1W120 inlined BW1M119 inlined
	LHListNode& operator=(T* p)
	{
		Set(p);
		return *this;
	}
};

#endif
