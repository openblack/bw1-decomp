#ifndef BW1_DECOMP_VIRTUAL_INFLUENCE_INCLUDED_H
#define BW1_DECOMP_VIRTUAL_INFLUENCE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <re_common.h> /* For bool32_t */

#include "Base.h"         /* For struct Base */
#include "InflCalcType.h" /* For enum INFL_CALC_TYPE */

// Forward Declares

class GInterfaceStatus;
class Object;
struct MapCoords;

class GVirtualInfluence : public Base
{
public:
	uint32_t          field_0x8;
	uint32_t          field_0xc;
	uint32_t          field_0x10;
	uint32_t          field_0x14;
	uint32_t          field_0x18;
	uint32_t          field_0x1c;
	uint32_t          field_0x20;
	Object*           field_0x24;
	uint32_t          field_0x28;
	uint32_t          field_0x2c;
	float             field_0x30;
	float             field_0x34;
	GInterfaceStatus* InterfaceStatus;
	uint32_t          field_0x3c;
	float             field_0x40;
	bool32_t          Disabled;
	uint32_t          field_0x48;
	uint32_t          field_0x4c;
	uint32_t          field_0x50;
	uint8_t           field_0x54[0xc];

	// Override methods

	// BW1W120 0076cd10 BW1M119 01162840
	virtual ~GVirtualInfluence();

	// Constructors

	// BW1W120 0076cca0 BW1M119 011628d0
	GVirtualInfluence(GInterfaceStatus* status);

	// Non-virtual methods

	// BW1W120 0076cd40 BW1M119 01052220
	void Process();
	// BW1W120 0076d000 BW1M119 010761e0
	void Draw();
	// BW1W120 0076d330 BW1M119 0104cf50
	float GetInterfaceStatusInfluence(const MapCoords& pos, INFL_CALC_TYPE type);
};

#endif /* BW1_DECOMP_VIRTUAL_INFLUENCE_INCLUDED_H */
