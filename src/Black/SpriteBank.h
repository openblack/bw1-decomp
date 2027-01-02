#ifndef BW1_DECOMP_SPRITE_BANK_INCLUDED_H
#define BW1_DECOMP_SPRITE_BANK_INCLUDED_H

#include <re_common.h> /* For bool32_t */

#include "GJBaseUtils.h" /* For class GJVector */

// Forward Declares

struct LH3DSprite;

#define SPRITE_BANK_MAX_POOLED_SPRITES 2000

class SpriteBank
{
public:
	// Static methods

	// BW1W120 006a84c0 BW1M119 0101d230
	static LH3DSprite* CreateSprite(bool32_t use_material);
	// BW1W120 006a8510 BW1M119 01093fc0
	static void ReleaseSprite(LH3DSprite* sprite);
	// BW1W120 006a8460 BW1M119 01448e80
	static void Reset();

private:
	// BW1W120 00d4ed60 BW1M119 01b42a90
	static GJVector<LH3DSprite*> Pool;
};

#endif /* BW1_DECOMP_SPRITE_BANK_INCLUDED_H */
