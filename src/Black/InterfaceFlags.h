#ifndef BW1_DECOMP_INTERFACE_FLAGS_INCLUDED_H
#define BW1_DECOMP_INTERFACE_FLAGS_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "Base.h" /* For struct Base */

class GInterfaceFlags : public Base
{
public:
	union {
		uint8_t  LockFlags;
		uint32_t Flags;
		struct
		{
			uint8_t LandscapeLocked : 1;
			uint8_t RSystemInProgress : 1;
			uint8_t SelectLock : 1;
			uint8_t ApplyLock : 1;
			uint8_t Locked : 1;
			uint8_t WaitForGive : 1;
			uint8_t field_0x8_6 : 2;
			uint8_t Select : 1;
			uint8_t Apply : 1;
			uint8_t Drop : 1;
			uint8_t DoubleApply : 1;
			uint8_t RSystemStopped : 1;
			uint8_t SelectLockOff : 1;
			uint8_t ApplyLockOff : 1;
			uint8_t field_0x9_7 : 1;
			uint8_t field_0xa[2];
		};
	};
	uint32_t LockGameTurn;
	union {
		uint8_t ClickFlags;
		struct
		{
			uint8_t Zoom : 1;
			uint8_t SelectHeld : 1;
			uint8_t DoubleClicked : 1;
			uint8_t ContinuousRecognition : 1;
			uint8_t field_0x10_4 : 4;
		};
	};
	uint8_t field_0x11[3];

	// Non-virtual methods

	// BW1W120 inlined BW1M119 0107de10
	bool32_t IsLocked() const { return LockFlags; }
	// BW1W120 inlined BW1M119 01000000
	void ClearDoubleClicked() { DoubleClicked = 0; }
	// BW1W120 inlined BW1M119 010141a0
	bool32_t IsDoubleClicked() const { return DoubleClicked; }
	// BW1W120 inlined BW1M119 011af240
	bool32_t IsSelect() const { return Select == 1; }
	// BW1W120 inlined BW1M119 01088790
	bool32_t IsApply() const { return Apply == 1; }
	// BW1W120 inlined BW1M119 011f7580
	void ClearWaitForGive() { WaitForGive = 0; }
	// BW1W120 inlined BW1M119 inlined
	void SetZoom() { Zoom = 1; }
	// BW1W120 inlined BW1M119 01369050
	void SetLocked() { Locked = 1; }
	// BW1W120 inlined BW1M119 01370b80
	void SetApply() { Apply = 1; }
	// BW1W120 inlined BW1M119 0136adb0
	bool32_t IsLandscapeLocked() const { return LandscapeLocked; }
	// BW1W120 005d6520
	void SetSelectLock();
	// BW1W120 005d6540 BW1M119 015e1820
	void SetApplyLock();

	// Override methods

	// BW1W120 005ce340 BW1M119 01364290
	virtual ~GInterfaceFlags() {}
};

#endif /* BW1_DECOMP_INTERFACE_FLAGS_INCLUDED_H */
