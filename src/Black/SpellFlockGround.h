#ifndef BW1_DECOMP_SPELL_FLOCK_GROUND_INCLUDED_H
#define BW1_DECOMP_SPELL_FLOCK_GROUND_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "SpellFlock.h" /* For struct SpellFlock */

// Forward Declares

struct SpellCastData;
struct PSysProcessInfo;
struct MapCoords;
class Base;
class GameOSFile;
class GameThing;
class Spell;

class SpellFlockGround : public SpellFlock
{
public:
	// Override methods

	// BW1W120 00724220 BW1M119 01524560
	virtual bool32_t InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
	                             const PSysProcessInfo& process_info);
	// BW1W120 0055d2e0 BW1M119 01523700
	virtual char* GetDebugText() { return "SpellFlockGround:"; }
	// BW1W120 00724bb0 BW1M119 015237b0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00724bd0 BW1M119 01523740
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055d2d0 BW1M119 015236c0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_SPELL_FLOCK_GROUND; }
	// BW1W120 00724290 BW1M119 01524470
	virtual PARTICLE_TYPE GetParticleType();
	// BW1W120 007242a0 BW1M119 01523ea0
	virtual uint32_t Process();
	// BW1W120 007230f0 BW1M119 01526320
	virtual float GetNumToEmitPerSecond();
	// BW1W120 00724250 BW1M119 015244b0
	virtual int GetNumberToCreate();
	// BW1W120 00723540 BW1M119 01525960
	virtual float GetDistanceToTravel();
	// BW1W120 00723560 BW1M119 015258c0
	virtual float GetAngleVariation();

	// BW1W120 inlined BW1M119 inlined
	SpellFlockGround() { SetToZero(); }
	// BW1W120 00723a00 BW1M119 01525150
	SpellFlockGround(MAGIC_TYPE type, GameThing* creator);
};

#endif /* BW1_DECOMP_SPELL_FLOCK_GROUND_INCLUDED_H */
