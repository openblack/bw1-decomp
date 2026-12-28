#ifndef BW1_DECOMP_LH3D_LIB_PCH_INCLUDED_H
#define BW1_DECOMP_LH3D_LIB_PCH_INCLUDED_H

#include <ctype.h>  /* For iswspace */
#include <math.h>   /* For sqrt */
#include <stdio.h>  /* For sprintf */
#include <stdlib.h> /* For abs */
#include <string.h> /* For memset, strncpy */

#ifndef VERSION_BW1W100
// Stand-in for declarations the original headers held here and ours lack so far.
enum LH3DLibPCHStandInCType
{
	LH3D_LIB_PCH_STAND_IN_CTYPE_0,
	LH3D_LIB_PCH_STAND_IN_CTYPE_1,
	LH3D_LIB_PCH_STAND_IN_CTYPE_2,
	LH3D_LIB_PCH_STAND_IN_CTYPE_3,
	LH3D_LIB_PCH_STAND_IN_CTYPE_4,
	LH3D_LIB_PCH_STAND_IN_CTYPE_5,
	LH3D_LIB_PCH_STAND_IN_CTYPE_6,
	LH3D_LIB_PCH_STAND_IN_CTYPE_7,
	LH3D_LIB_PCH_STAND_IN_CTYPE_8,
	LH3D_LIB_PCH_STAND_IN_CTYPE_9,
	LH3D_LIB_PCH_STAND_IN_CTYPE_10,
	LH3D_LIB_PCH_STAND_IN_CTYPE_11,
	LH3D_LIB_PCH_STAND_IN_CTYPE_12,
	LH3D_LIB_PCH_STAND_IN_CTYPE_13,
	LH3D_LIB_PCH_STAND_IN_CTYPE_14,
	LH3D_LIB_PCH_STAND_IN_CTYPE_15,
	LH3D_LIB_PCH_STAND_IN_CTYPE_16,
	LH3D_LIB_PCH_STAND_IN_CTYPE_17,
	LH3D_LIB_PCH_STAND_IN_CTYPE_18,
	LH3D_LIB_PCH_STAND_IN_CTYPE_19,
	LH3D_LIB_PCH_STAND_IN_CTYPE_20,
};

#endif

#include "LH3DTech.h" /* For LH3DTech */
#include "LH3DText.h" /* For FontCache, GatheringText */

#include "LH3DAtmos.h"

#endif /* BW1_DECOMP_LH3D_LIB_PCH_INCLUDED_H */
