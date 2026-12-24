#ifndef BW1_DECOMP_PLANNED_MULTI_MAP_FIXED_INCLUDED_H
#define BW1_DECOMP_PLANNED_MULTI_MAP_FIXED_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/Enum.h> /* For enum ABODE_TYPE */
#include <re_common.h>   /* For bool32_t */

#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include "GameThingWithPos.h" /* For struct GameThingWithPos */
#include "LHPTR.h"            /* For class LHPTR */

// Forward Declares

class BuildingSite;
class GFootpathLink;
class GMultiMapFixedInfo;
class GObjectInfo;
class GameOSFile;
class GameThing;
struct MapCoords;
class MultiMapFixed;

class PlannedMultiMapFixed : public GameThingWithPos
{
public:
	float                            YAngle;
	float                            scale;
	bool32_t                         WasConstructed;
	uint32_t                         field_0x34;
	LHPTR<GFootpathLink>             FootpathLink;
	int                              CreationTurn;
	LHPTR<const GMultiMapFixedInfo>  info;
	LHListNode<PlannedMultiMapFixed> next;

	// Override methods

	// BW1W120 00648af0 BW1M119 0111e820
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00648990 BW1M119 0111ea40
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055cbd0 BW1M119 0111b070
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PLANNED_MULTI_MAP_FIXED; }
	// BW1W120 0055cbe0 BW1M119 0111b0b0
	virtual char* GetDebugText() { return "PlannedMultiMapFixed:"; }
	// BW1W120 004050c0 BW1M119 01150d50
	virtual float GetScale() { return scale; }
	// BW1W120 004050d0 BW1M119 01155290
	virtual void SetScale(float scale_) { scale = scale_; }
	// BW1W120 00648940 BW1M119 0111ed50
	virtual const char* GetText();
	// BW1W120 00648950 BW1M119 0111ec80
	virtual BuildingSite* CreateBuildingSite();
	// BW1W120 00469660 BW1M119 010c09d0
	virtual MultiMapFixed* CreatePlanned(float food) { return NULL; }
	// BW1W120 00465540 BW1M119 010d6220
	virtual MultiMapFixed* CreatePlannedNoFixedCheck(float food) { return NULL; }
	// BW1W120 00648c50 BW1M119 0111e740
	virtual void PostCreatePlanned(MultiMapFixed& fixed);
	// BW1W120 00465550 BW1M119 010d6270
	virtual bool32_t IsCivic() { return false; }
	// BW1W120 00465560 BW1M119 010d62b0
	virtual bool32_t IsWonder() { return false; }
	// BW1W120 00465570 BW1M119 010d62f0
	virtual ABODE_TYPE GetAbodeType() { return ABODE_TYPE_GENERAL; }
	// BW1W120 00648910 BW1M119 01071cf0
	virtual float GetDesireToBeRepaired();
	// BW1W120 00648930 BW1M119 0111edb0
	virtual void Draw();

	// Non-virtual methods

	// BW1W120 inlined BW1M119 011c5700
	const GMultiMapFixedInfo* GetInfo() { return info.Get(); }
	// BW1W120 inlined BW1M119 0158e670
	float GetAngle() { return YAngle; }
	// BW1W120 006488e0 BW1M119 null
	uint32_t GetGameTurnsSinceCreation();
	// BW1W120 006488f0 BW1M119 null
	float GetInfluence();

	// Constructors

	// BW1W120 0055cb90 BW1M119 01310930
	PlannedMultiMapFixed() {}
	// BW1W120 00648780 BW1M119 0111f0f0
	PlannedMultiMapFixed(const MapCoords& coords, const GMultiMapFixedInfo* info, float y_angle, float scale);
	// BW1W120 00648820 BW1M119 0111ee60
	PlannedMultiMapFixed(MultiMapFixed* fixed);
};

#endif /* BW1_DECOMP_PLANNED_MULTI_MAP_FIXED_INCLUDED_H */
