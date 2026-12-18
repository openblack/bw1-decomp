#ifndef BW1_DECOMP_SPELL_DISPENSER_INCLUDED_H
#define BW1_DECOMP_SPELL_DISPENSER_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h>        /* For enum MAGIC_TYPE */
#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_OBJECT_TYPE */

#include "Abode.h" /* For struct Abode */

// Forward Declares

class Base;
class GameOSFile;
class GameThing;
class GameThingWithPos;
class GMagicInfo;
class LHOSFile;
struct MapCoords;
class Object;
class OneOffSpellSeed;
class PlannedAbode;
class PlannedMultiMapFixed;
class PSysInterface;
class Town;

class SpellDispenser : public Abode
{
public:
	uint32_t         ProduceCount;
	uint32_t         ProduceEvery;
	OneOffSpellSeed* SpellSeed;
	bool32_t         Active;
	MAGIC_TYPE       DispensedMagicType;
	PSysInterface*   Vortex;

	// Override methods

	// BW1W120 007226c0 BW1M119 01522110
	virtual bool32_t IsActive() const { return Active; }
	// BW1W120 007226d0 BW1M119 01522150
	virtual bool32_t IsSpellDispenser() { return true; }
	// BW1W120 007226e0 BW1M119 01522190
	virtual bool32_t IsSpellSeedReturnPoint() const { return true; }
	// BW1W120 007226f0 BW1M119 015221e0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_SPELL_DISPENSER; }
	// BW1W120 007228a0 BW1M119 01523180
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 00722fa0 BW1M119 01522430
	virtual char* GetDebugText();
	// BW1W120 00722e80 BW1M119 01522490
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00722d50 BW1M119 01522650
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00722fb0 BW1M119 015223e0
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
	// BW1W120 00722a70 BW1M119 01522d30
	virtual uint32_t Process();
	// BW1W120 00722940 BW1M119 01522e70
	virtual void Draw();
	// BW1W120 007227d0 BW1M119 01523220
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 00722c20 BW1M119 01522830
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords);
#ifdef VERSION_BW1WCI
	// BW1WCI 0073e620 BW1MCI119 015560e0
	virtual PlannedMultiMapFixed* ConvertToPlanned();
	// BW1WCI 0073e660 BW1MCI119 01556070
	virtual PlannedAbode* GetNewPlannedAbode(Abode* abode);
#endif

	// BW1W120 00722660 BW1M119 01523570
	SpellDispenser();
	// BW1W120 00722730 BW1M119 01523370
	SpellDispenser(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale, float food,
	               int wood);

	// BW1W120 007228d0 BW1M119 01523040
	static SpellDispenser* Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle,
	                              float scale, float food, int wood);
	// BW1W120 00723010 BW1M119 01522280
	static Town* GetTownFromTown(Town* town);

	// BW1W120 007227b0 BW1M119 inlined
	void SetToZero();
	// BW1W120 00723030 BW1M119 01522220
	void SetActive(bool32_t active);
	// BW1W120 00722fc0 BW1M119 01522300
	void SetTown(Town* town);
	// BW1W120 inlined BW1M119 015234b0
	void SetProduceEvery(unsigned long every)
	{
		ProduceEvery = every;
		if (every == 0)
		{
			SetActive(false);
		}
	}
	// BW1W120 inlined BW1M119 01523520
	void SetMagicTypeProduced(MAGIC_TYPE type) { DispensedMagicType = type; }
	// BW1W120 00722b20 BW1M119 01522ce0
	GMagicInfo* GetMagicInfoProduced();
	// BW1W120 00722b30 BW1M119 01522bb0
	MapCoords GetOneOffSpellSeedCreatePos();
	// BW1W120 00722b80 BW1M119 01522a70
	OneOffSpellSeed* CreateOneOffSpellSeed();
};
static_assert(sizeof(SpellDispenser) == 0xdc, "Data type is of wrong size");

#endif /* BW1_DECOMP_SPELL_DISPENSER_INCLUDED_H */
