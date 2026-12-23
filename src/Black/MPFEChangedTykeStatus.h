#ifndef BW1_DECOMP_MPFE_CHANGED_TYKE_STATUS_INCLUDED_H
#define BW1_DECOMP_MPFE_CHANGED_TYKE_STATUS_INCLUDED_H

#include <wchar.h> /* For wchar_t */

#include "MPFEMessageObject.h" /* For struct MPFEMessageObject */

struct MPFEPlayerDetails;

class MPFEChangedTykeStatus : public MPFEMessageObject
{
public:
	// BW1WCI 006493d0 BW1MCI119 013c5c80
	virtual ~MPFEChangedTykeStatus() {}

	// BW1WCI 00649400 BW1MCI119 01632910
	static void ProcessIncoming(wchar_t* message, MPFEPlayerDetails* from);

	// BW1WCI 00649360 BW1MCI119 016329c0
	MPFEChangedTykeStatus();
};

#endif /* BW1_DECOMP_MPFE_CHANGED_TYKE_STATUS_INCLUDED_H */
