#ifndef BW1_DECOMP_FEATURE_INCLUDED_H
#define BW1_DECOMP_FEATURE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/HelpTextEnums.h> /* For enum HELP_TEXT */
#include <chlasm/ScriptEnums.h>   /* For enum SCRIPT_OBJECT_TYPE */

#include "MultiMapFixed.h" /* For struct MultiMapFixed */

#ifdef VERSION_BW1WCI
#define BOWLING_ROUTE_WIDTH      29.0f
#define BOWLING_ROUTE_HALF_WIDTH (BOWLING_ROUTE_WIDTH * 0.5f)
#define BOWLING_ROUTE_LENGTH     24.5f
#define BOWLING_ROUTE_FRONT      19.5f
#endif

// Forward Declares

class Base;
class Creature;
class GFeatureInfo;
class GMultiMapFixedInfo;
class GameThing;
class GameThingWithPos;
class LHOSFile;
struct MapCoords;
class Object;

class Feature : public MultiMapFixed
{
public:
	// Override methods

	// BW1W120 004220d0 BW1M119 010a84f0
	virtual MESH_LIST GetMesh() const { return info->GetMesh(); }
	// BW1W120 004220e0 BW1M119 010a8590
	virtual bool32_t IsFeature() { return true; }
	// BW1W120 004220f0 BW1M119 010a85c0
	virtual bool32_t IsRepaired() { return GetPercentRepaired() >= 1.0f; }
	// BW1W120 00422110 BW1M119 010a8630
	virtual bool32_t IsBuilt()
	{
		if ((FixedFlags & FIXED_FLAG_UNDER_CONSTRUCTION) == FIXED_FLAG_UNDER_CONSTRUCTION)
		{
			return false;
		}
		return GetPercentBuilt() >= 1.0f;
	}
	// BW1W120 00422140 BW1M119 010a86d0
	virtual uint32_t GetCreatureBeliefType() { return CREATURE_BELIEF_TYPE_FEATURE; }
	// BW1W120 00422150 BW1M119 010a8710
	virtual bool32_t CanBePickedUpByCreature(Creature* creature)
	{
		return IsMushroom(creature) && (Flags & GAME_THING_WITH_POS_FLAG_CANNOT_BE_PICKED_UP) == 0;
	}
	// BW1W120 00422e70 BW1M119 010d6340
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_FEATURE; }
	// BW1W120 00422e80 BW1M119 010d6380
	virtual char* GetDebugText() { return "Feature:"; }
	// BW1W120 00422e90 BW1M119 010ab260
	~Feature() {}
	// BW1W120 005273b0 BW1M119 010d5e20
	virtual GPlayer* GetPlayer();
	// BW1W120 00527790 BW1M119 0102a790
	virtual bool32_t IsDrawBuilding();
	// BW1W120 005273d0 BW1M119 010d5cb0
	virtual PlannedMultiMapFixed* ConvertToPlanned();
	// BW1W120 005276d0 BW1M119 010d5220
	virtual bool32_t IsMushroom(Creature* creature);
	// BW1W120 005277d0 BW1M119 010d4dd0
	virtual HELP_TEXT GetQueryFirstEnumText();
	// BW1W120 00527820 BW1M119 010d4cf0
	virtual HELP_TEXT GetQueryLastEnumText();
	// BW1W120 005276c0 BW1M119 01008280
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
	// BW1W120 00518690 BW1M119 01026430
	virtual void Draw();
	// BW1W120 005275b0 BW1M119 010d57e0
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* origin);
#ifdef VERSION_BW1WCI
	// BW1WCI 0053c520 BW1MCI119 010e61f0
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1WCI 0053c630 BW1MCI119 010e5b10
	virtual void AddToRoutePlan(RPHolder* holder, Creature* creature, bool32_t update,
	                            void(__cdecl* add_function)(intptr_t object_id, Point2D position, float radius,
	                                                        bool32_t update));
	// BW1WCI 0053c5b0 BW1MCI119 010e6110
	virtual float GetRoutePlanRadius(Creature* creature);
#endif

	// BW1W120 inlined BW1M119 0130dbd0
	Feature() {}
	// BW1W120 inlined BW1M119 010ab2f0
	Feature(const MapCoords& coords, const GFeatureInfo* info, float y_angle, float scale, float percent_built,
	        bool32_t under_construction)
		: MultiMapFixed(coords, (const GMultiMapFixedInfo*)info, y_angle, scale, percent_built, under_construction)
	{
	}

	// Non-virtual methods

	// BW1W120 inlined BW1M119 010d5df0
	const GFeatureInfo* GetInfo() const { return (const GFeatureInfo*)info; }
#ifdef VERSION_BW1WCI
	// BW1WCI 0053c5e0 BW1MCI119 010e5fb0
	bool32_t IsEggTree();
#endif
	// BW1W120 00527710 BW1M119 010d5160
	char* GetInfoText(char* buffer);

	// Static methods

	// BW1W120 00527350 BW1M119 010d5e70
	static Feature* Create(const MapCoords& coords, const GFeatureInfo* info, float y_angle, float scale,
	                       float percent_built, bool32_t under_construction);

	// BW1W120 00527740 BW1M119 010d4fa0
	static int GetInfoFromText(char* text);
};

#endif /* BW1_DECOMP_FEATURE_INCLUDED_H */
