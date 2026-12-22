#ifndef BW1_DECOMP_P_SYS_ANIM_INFO_INCLUDED_H
#define BW1_DECOMP_P_SYS_ANIM_INFO_INCLUDED_H

#include <assert.h>
#include <stddef.h>

// AtomCore +0x110: construction at 00673830, BW1M119 CalculateDrawPos at 01054544.
// InitAnimParticle (1043d980) copies both bools from AddBoolProperty-backed fields.
// fabricated class tag: the nonpolymorphic Mac symbols do not distinguish class/struct.
class PSysAnimInfo
{
public:
	float FrameRate;  /* 0x0 */
	int   FrameCount; /* 0x4: signed conversion and wraparound in CalculateDrawPos */
	bool  Loop;       /* 0x8 */
	bool  LoopAnim;   /* 0x9 */

	// BW1W120 inlined BW1M119 inlined
	PSysAnimInfo() : FrameRate(1.0f), FrameCount(1), Loop(false), LoopAnim(false) {}
};

static_assert(offsetof(PSysAnimInfo, FrameCount) == 0x4, "PSysAnimInfo frame count offset is incorrect");
static_assert(offsetof(PSysAnimInfo, Loop) == 0x8, "PSysAnimInfo loop offset is incorrect");
static_assert(offsetof(PSysAnimInfo, LoopAnim) == 0x9, "PSysAnimInfo loop anim offset is incorrect");
static_assert(sizeof(PSysAnimInfo) == 0xc, "PSysAnimInfo size is incorrect");

#endif /* BW1_DECOMP_P_SYS_ANIM_INFO_INCLUDED_H */
