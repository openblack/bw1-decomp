#ifndef BW1_DECOMP_CREATURE_PEN_INCLUDED_H
#define BW1_DECOMP_CREATURE_PEN_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For LHLinkedList */

#include "CitadelPart.h" /* For struct CitadelPart */

// Forward Declares

class Base;
class LHOSFile;
struct MapCoords;
class MultiMapFixed;
class Citadel;
class GCreaturePenInfo;
class Object;
class PlannedMultiMapFixed;

class CreaturePen : public CitadelPart
{
public:
	LHListNode<CreaturePen> next;
	LHLinkedList<Object*>   Objects;

	// BW1W120 004eee60 BW1M119 01279150
	CreaturePen(const MapCoords& coords, const GCreaturePenInfo* info, Citadel* citadel, float y_angle, float scale,
	            float percent_built, bool32_t under_construction);

	// Override methods

	// BW1W120 004eeed0 BW1M119 01278f50
	virtual ~CreaturePen();
	// BW1W120 004ef100 BW1M119 01278790
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords);
	// BW1W120 004eefc0 BW1M119 01278c80
	virtual PlannedMultiMapFixed* ConvertToPlanned();

	// BW1W120 004eef60 BW1M119 01278e20
	static CreaturePen* Create(const MapCoords& coords, const GCreaturePenInfo* info, Citadel* citadel, float y_angle,
	                           float scale, float percent_built, bool32_t under_construction);
};

#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
static_assert(sizeof(CreaturePen) == 0x98, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_CREATURE_PEN_INCLUDED_H */
