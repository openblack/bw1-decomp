#include "PSysBase.h"

PSysBase::~PSysBase()
{
	Flags |= GAME_THING_FLAG_UNAVAILABLE | GAME_THING_FLAG_DEAD;
}
