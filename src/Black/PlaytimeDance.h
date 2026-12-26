#ifndef BW1_DECOMP_PLAYTIME_DANCE_INCLUDED_H
#define BW1_DECOMP_PLAYTIME_DANCE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <re_common.h> /* For bool32_t */

#include "GameThing.h" /* For struct GameThing */
#include "LHPTR.h"     /* For class LHPTR */

// Forward Declares

class Base;
class Dance;
class GPlaytimeInfo;
struct MapCoords;
class MultiMapFixed;
class Town;
class Villager;

class PlaytimeElement : public GameThing
{
public:
	bool32_t                   Started;
	uint32_t                   field_0x18;
	uint32_t                   field_0x1c;
	uint32_t                   State;
	uint32_t                   StateStartTurn;
	uint32_t                   NumTimesStarted;
	uint32_t                   StartTurn;
	uint32_t                   EndTurn;
	LHPTR<MultiMapFixed>       Structure;
	LHPTR<const GPlaytimeInfo> info;
	LHPTR<Town>                town;
	LHPTR<Dance>               CurrentDance;

	// Override methods

	// BW1W120 0066c6b0 BW1M119 null
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0066c3e0 BW1M119 null
	virtual Town* GetTown();
	// BW1W120 0066c810 BW1M119 null
	virtual bool32_t IsFunctional();

	// Non-virtual methods

	// BW1W120 inlined BW1M119 inlined
	bool operator<(PlaytimeElement& other) { return GetPriority() > other.GetPriority(); }
	// BW1W120 0066c680 BW1M119 inlined
	void Init(const MapCoords& pos, const GPlaytimeInfo* playtime_info, Town* owner);
	// BW1W120 0066c6d0 BW1M119 inlined
	bool32_t Process();
	// BW1W120 0066c7b0 BW1M119 inlined
	void SetState(uint32_t state);
	// BW1W120 0066c860 BW1M119 inlined
	bool32_t IsInProgress();
	// BW1W120 0066c890 BW1M119 inlined
	Dance* CreateDance(const MapCoords& pos);
	// BW1W120 0066c9f0 BW1M119 inlined
	float GetPriority();
	// BW1W120 0066cad0 BW1M119 inlined
	bool32_t OnConvertUnstartedAbodesToPlanned();
	// BW1W120 0066c9d0 BW1M119 0111f460
	MultiMapFixed* GetStructure();
	// BW1W120 0066ca40 BW1M119 0111f300
	void AddStructure(MultiMapFixed* structure);
	// BW1W120 0066caa0 BW1M119 0111f250
	void RemoveStructure(MultiMapFixed* structure);
	// BW1W120 0066c7d0 BW1M119 0111f590
	void SetStructure(MultiMapFixed* structure);
	// BW1W120 0066c920 BW1M119 null
	bool32_t AddPlaytimeVillager(Villager* villager);
};

#endif /* BW1_DECOMP_PLAYTIME_DANCE_INCLUDED_H */
