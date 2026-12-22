#ifndef BW1_DECOMP_P_SYS_FILE_DATA_INCLUDED_H
#define BW1_DECOMP_P_SYS_FILE_DATA_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For offsetof */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For enum PARTICLE_TYPE */
#include <re_common.h>   /* For bool32_t */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For class LHLinkedList */

#include "GJBaseUtils.h" /* For class GJDoubleLinkList */
#include "Persistent.h"  /* For class PersistentOwner */

// Forward Declares

class AtomCollectionModifier;
class FloatProvider;
class ParticleCreator;
class PropertyList;
class TEventCondition;

#define PSYS_FILE_DATA_TRANSFORM_HIERARCHY (-2)
#define PSYS_FILE_DATA_MAX_GROUPS          25

struct PSysFileDataGroup
{
	LHLinkedList<const AtomCollectionModifier*> Modifiers;
	long                                        TransformHierarchy;
	bool                                        InitiallyCreated;

	// BW1W120 inlined BW1M119 inlined
	PSysFileDataGroup() : TransformHierarchy(0), InitiallyCreated(false) {}
};
static_assert(sizeof(PSysFileDataGroup) == 0x10, "Data type is of wrong size");

class PSysFileData : public PersistentOwner
{
public:
	// BW1W120 00672310 BW1M119 013e6620
	PSysFileData();

	// Override methods

	// BW1W120 00672620 BW1M119 013e5f70
	virtual void OnLoaded();
	// BW1W120 00672750 BW1M119 013e5eb0
	// BW1WCI 00687740 BW1MCI119 0140fb80
	void PreLoadData();
	// BW1W120 006724b0 BW1M119 013e63a0
	virtual ~PSysFileData();
	// BW1W120 006aaf80 BW1M119 01474480
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 00672860 BW1M119 013e5c70
	virtual void Clear();

	// BW1W120 006b4c40 BW1M119 0145d400
	bool LoadFromFile(PARTICLE_TYPE type, const char* filename);
	// Windows only, so the names of the two writers are invented. SaveToFile writes the text
	// LoadFromFile reads; SaveAsCode writes the same hierarchy as C++ statements.
	// BW1W120 006b4eb0 BW1M119 null
	bool32_t SaveToFile(const char* filename);
	// BW1W120 006b5130 BW1M119 null
	bool32_t SaveAsCode(const char* filename);

	// BW1W120 00672580 BW1M119 013e6360
	unsigned long GetMaxGroups();
	// BW1W120 00672590 BW1M119 013e6320
	void SetMaxGroups(unsigned long max_groups);
	// BW1W120 006725a0 BW1M119 013e62d0
	bool GetInitiallyCreated(unsigned long group);
	// BW1W120 006725b0 BW1M119 013e6280
	void SetInitiallyCreated(unsigned long group, bool initially_created);
	// BW1W120 006725d0 BW1M119 013e6220
	bool GetTransformHierarchy(unsigned long group);
	// BW1W120 006725f0 BW1M119 013e61c0
	void SetTransformHierarchy(unsigned long group, bool transform_hierarchy);

	// BW1W120 inlined BW1M119 inlined
	float GetMaxSpellAge() const { return MaxSpellAge; }
	// BW1W120 00672610 BW1M119 inlined
	void RemoveAllModifiers(long group);
	// BW1W120 00672770 BW1M119 null
	void SetGroupTransformHierarchy(long group, long transform_hierarchy);
	// BW1W120 00672790 BW1M119 null
	void SetAllTransformHierarchies(long transform_hierarchy);
	// BW1W120 006727b0 BW1M119 inlined
	void AddModifier(long group, const AtomCollectionModifier* modifier);
	// BW1W120 006727f0 BW1M119 inlined
	void RemoveModifiersOfType(long group, long flags);

	// BW1W120 00d4e0c8
	static GJDoubleLinkList<PSysFileData> List;

	PSysFileData*                  Previous;
	PSysFileData*                  Next;
	bool                           DeleteOnCloseDown;
	float                          MaxSpellAge;
	PARTICLE_TYPE                  ParticleType;
	PSysFileDataGroup              Groups[PSYS_FILE_DATA_MAX_GROUPS];
	LHLinkedList<FloatProvider*>   FloatProviders;
	LHLinkedList<ParticleCreator*> ParticleCreators;
	LHLinkedList<TEventCondition*> EventConditions;
};
static_assert(offsetof(PSysFileData, Groups) == 0x28, "Data member at wrong offset");
static_assert(sizeof(PSysFileData) == 0x1d0, "Data type is of wrong size");

#endif /* BW1_DECOMP_P_SYS_FILE_DATA_INCLUDED_H */
