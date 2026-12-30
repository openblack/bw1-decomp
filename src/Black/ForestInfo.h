#ifndef BW1_DECOMP_FOREST_INFO_INCLUDED_H
#define BW1_DECOMP_FOREST_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "ContainerInfo.h" /* For struct GContainerInfo */

// Forward Declares

class Base;

class GForestInfo : public GContainerInfo
{
public:
	uint32_t DefaultNoTrees;

	// Static data

	// BW1W120 00cd04a8 BW1M119 01a14dd4
	static GForestInfo Info;

	// Static methods

	// BW1W120 inlined BW1M119 010fbb70
	static GForestInfo* GetInfo() { return &Info; }
};

#endif /* BW1_DECOMP_FOREST_INFO_INCLUDED_H */
