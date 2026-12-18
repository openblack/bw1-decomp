#ifndef BW1_DECOMP_MAGIC_RADIUS_SPELL_INFO_INCLUDED_H
#define BW1_DECOMP_MAGIC_RADIUS_SPELL_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "MagicInfo.h" /* For struct GMagicInfo */

// Forward Declares

class Base;

class GMagicRadiusSpellInfo : public GMagicInfo
{
public:
	float MinRadius;
	float MaxRadius;
	float NormalRadius;

	// Override methods

	// Non-virtual methods

	// TODO(#377): The original declared this class in MagicShieldInfo.h.
	INFO_DATA_BLOCK(MinRadius, NormalRadius)
	INFO_DERIVED_LOADERS(10, "MagicShieldInfo.h", GMagicInfo)
};
static_assert(sizeof(GMagicRadiusSpellInfo) == 0x64, "Data type is of wrong size");

#endif /* BW1_DECOMP_MAGIC_RADIUS_SPELL_INFO_INCLUDED_H */
