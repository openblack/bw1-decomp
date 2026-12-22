#ifndef BW1_DECOMP_P_SYS_PROPERTIES_INCLUDED_H
#define BW1_DECOMP_P_SYS_PROPERTIES_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "CollectionAndOwnership.h" /* For class CollectionAndOwnership */
#include "GJBaseUtils.h"            /* For class GJArray, class GJVector */
#include "LightningObjectInfo.h"    /* For class LightningObjectInfo */
#include "PSysBase.h"               /* For struct PSysBase */
#include "PSysModifiers.h"          /* For struct BaseAtomModifierData, struct BaseCollectionModifierData */

// Forward Declares

class AtomCollection;
class AtomCore;
class AtomCollectionModifier;
class Base;
class GameOSFile;
class PSysManager;
class GameThing;

class UR_Lightning_CollectionData : public BaseCollectionModifierData
{
public:
	// BW1W120 00d4ec60
	static GJDoubleLinkList<UR_Lightning_CollectionData> List;

	UR_Lightning_CollectionData*     CommonHelper;
	UR_Lightning_CollectionData*     CommonHelped;
	UR_Lightning_CollectionData*     Previous;
	UR_Lightning_CollectionData*     Next;
	LHPoint                          Position;
	LHPoint                          LastSearchPosition;
	LHPoint                          TargetCentre;
	float                            Heading;
	bool                             FirstUpdate;
	bool                             CastingFromHand;
	bool                             field_0x5a;
	float                            TimeSinceSearch;
	float                            TargetDistance;
	long                             NumTargets;
	long                             NumLightningObjects;
	GJVector<LightningObjectInfo>    Targets;
	GJArray<GJVector<long> >         ForkTargets;
	long                             NextForkTargets;
	GJVector<CollectionAndOwnership> Collections;
	long                             NextCollection;
	PSysBase*                        SelectedCollection;
	AtomCollection*                  ParentCollection;
	float                            ForkScale;
	uint32_t                         CreationTurn;
	LHPoint                          CommonForkPosition;

	// Override methods

	// BW1W120 0068ff00 BW1M119 01429420
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_LIGHTNING_COLLECTION_DATA; }
	// BW1W120 0068ff10 BW1M119 01429470
	virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
	// BW1W120 0068ff50 BW1M119 0141de80
	virtual ~UR_Lightning_CollectionData();
	// BW1W120 00697870 BW1M119 01422a70
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006ce3b0 BW1M119 01489b60
	virtual bool32_t Save(GameOSFile& file);

	// BW1W120 0068fe20 BW1M119 0141e000
	UR_Lightning_CollectionData(const AtomCollectionModifier* modifier);

	// Non-virtual methods

	// BW1W120 00691430 BW1M119 010910c0
	static void ValidateRefs();
	// BW1W120 00690070 BW1M119 inlined
	PSysManager* GetManager() const;
	// BW1W120 00691b50 BW1M119 inlined
	AtomCore* GetLastForkAtom();
	// BW1W120 00691ad0 BW1M119 0141ba90
	void SetCommonHelper(UR_Lightning_CollectionData* helper, long index);
};

class UR_PlasmaInf : public PSysBase
{
public:
	LHPoint Start;       /* 0x14 */
	LHPoint End;         /* 0x20 */
	LHPoint StartNormal; /* 0x2c */
	LHPoint EndNormal;   /* 0x38 */
	float   Duration;    /* 0x44 */
	float   Speed;       /* 0x48 */
	uint8_t Alpha;       /* 0x4c */

	// Override methods

	// BW1W120 00466530 BW1M119 0142b7f0
	virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
	// BW1W120 00696200 BW1M119 01424af0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006ccd60 BW1M119 0148b950
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00466520 BW1M119 0142b7b0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_UR_PLASMA_INF; }

	// BW1W120 0055f2d0 BW1M119 inlined
	UR_PlasmaInf() {}
	// BW1W120 inlined BW1M119 inlined
	UR_PlasmaInf(const LHPoint& start, const LHPoint& end, const LHPoint& start_normal, const LHPoint& end_normal,
	             float duration, float speed, uint8_t alpha)
		: Start(start), End(end), StartNormal(start_normal), EndNormal(end_normal), Duration(duration), Speed(speed),
		  Alpha(alpha)
	{
	}
};

static_assert(sizeof(UR_PlasmaInf) == 0x50, "Data type is of wrong size");

#endif /* BW1_DECOMP_P_SYS_PROPERTIES_INCLUDED_H */
