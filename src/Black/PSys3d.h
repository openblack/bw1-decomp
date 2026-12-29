#ifndef BW1_DECOMP_PSYS_3D_INCLUDED_H
#define BW1_DECOMP_PSYS_3D_INCLUDED_H

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "PSysUtilityPSys.h" /* For PSysUtilityPSys */
#include "JPSysInterface.h"  /* For GJPSysInterface */

inline void PSysUtilityPSys::Create()
{
	Instance = NEW(244) PSysUtilityPSys();
}

inline GJPSysInterface::GJPSysInterface(const PSysFileData& file_data, Spell* spell)
{
	manager = NEW(524) PSysManager(file_data);
	manager->OwnerSpell = (GameThing*)spell;
}

#endif /* BW1_DECOMP_PSYS_3D_INCLUDED_H */
