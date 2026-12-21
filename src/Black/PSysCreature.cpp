#include "ParticleConstants.h"
#include "GameTimeConstants.h"
#include "ColourConstants.h"
#include "HalfLifeConstants.h"
#include <chlasm/SoundAction.h> /* For enum SOUND_SPELL_CREATURE_WHISPS */

#include "PSysAtomCore.h"
#include "PSysRules.h"

UR_CreatureSpell::UR_CreatureSpell(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags ^= PSYS_MODIFIER_FLAGS_CREATES_ATOMS;
	SoundCreatureSpell.Action = SOUND_SPELL_CREATURE_WHISPS;
	SoundCreatureSpell.Looping = true;
	SoundCreatureSpell.SoftRelease = true;
}
