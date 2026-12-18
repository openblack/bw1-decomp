#ifndef BW1_DECOMP_SPELL_FLOCK_INCLUDED_H
#define BW1_DECOMP_SPELL_FLOCK_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "SpellWithObjects.h" /* For struct SpellWithObjects */

#define SPELL_FLOCK_MIN_DISTANCE_TO_TRAVEL 10.0f

// Forward Declares

class Base;
class Flock;
class GInterfaceStatus;
class GameOSFile;
class GameThing;
struct MapCoords;
struct PSysProcessInfo;
class Spell;
struct SpellCastData;

class SpellFlock : public SpellWithObjects
{
public:
	Flock*    FlockGroup;
	int       NumCreated;
	float     NumToCreate;
	MapCoords LastPos;
	uint32_t  field_0x10c;

	// Override methods

	// BW1W120 00724780 BW1M119 01523ce0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 007248a0 BW1M119 01523b10
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00723280 BW1M119 01525dd0
	virtual bool NeedsContinualPackets(GInterfaceStatus* status);
	// BW1W120 007233d0 BW1M119 01525a20
	virtual uint32_t Process();
	// BW1W120 00723270 BW1M119 01525ed0
	virtual void CloseDown();
	// BW1W120 007232d0 BW1M119 01525c10
	virtual bool32_t InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
	                             const PSysProcessInfo& process_info);
	// BW1W120 00723240 BW1M119 01525f20
	virtual float CalculateCostToMaintain();

	// BW1W120 purecall BW1M119 purecall
	virtual float GetNumToEmitPerSecond() = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual int GetNumberToCreate() = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual float GetDistanceToTravel() = 0;
	// BW1W120 purecall BW1M119 purecall
	virtual float GetAngleVariation() = 0;

	// BW1W120 inlined BW1M119 01310e70
	SpellFlock() { SetToZero(); }
	// BW1W120 007231c0 BW1M119 01526060
	SpellFlock(MAGIC_TYPE type, GameThing* creator);

	// BW1W120 00723210 BW1M119 01525fc0
	void SetToZero();
	// BW1W120 00723570 BW1M119 01525390
	bool32_t GetDestPos(const MapCoords& from, MapCoords* dest);
};

#endif /* BW1_DECOMP_SPELL_FLOCK_INCLUDED_H */
