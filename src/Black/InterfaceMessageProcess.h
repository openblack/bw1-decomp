#ifndef BW1_DECOMP_INTERFACE_MESSAGE_PROCESS_INCLUDED_H
#define BW1_DECOMP_INTERFACE_MESSAGE_PROCESS_INCLUDED_H

#include <assert.h>    /* For static_assert */
#include <re_common.h> /* For bool32_t */

#include "InterfaceMessage.h" /* For enum INTERFACE_MESSAGE_TYPES */

// Forward Declares

class GInterface;
struct LHCoord;

enum INTERFACE_MESSAGE_PROCESS_TYPE
{
	INTERFACE_MESSAGE_PROCESS_TYPE_COORD = 0x0,
	INTERFACE_MESSAGE_PROCESS_TYPE_NO_ARGUMENT = 0x1,
};

typedef bool32_t (GInterface::*GInterfaceMessageCoordFunc)(LHCoord* coord);
typedef bool32_t (GInterface::*GInterfaceMessageFunc)();

struct GInterfaceMessageProcess
{
	GInterfaceMessageCoordFunc     Process;
	INTERFACE_MESSAGE_PROCESS_TYPE Type;
	GInterfaceMessageCoordFunc     LocalProcess;
	bool32_t                       AlwaysProcess;

	// BW1W120 00d186b8
	static GInterfaceMessageProcess Table[INTERFACE_MESSAGE_TYPES_NO_BUTTON_PRESSED];

	// BW1W120 inlined BW1M119 inlined
	static GInterfaceMessageProcess& Get(INTERFACE_MESSAGE_TYPES message) { return Table[message]; }
};
static_assert(sizeof(GInterfaceMessageProcess) == 0x38, "Data type is of wrong size");

#endif /* BW1_DECOMP_INTERFACE_MESSAGE_PROCESS_INCLUDED_H */
