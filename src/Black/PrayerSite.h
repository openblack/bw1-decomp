#ifndef BW1_DECOMP_PRAYER_SITE_INCLUDED_H
#define BW1_DECOMP_PRAYER_SITE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include "MultiMapFixed.h" /* For struct MultiMapFixed */

#define PRAYER_SITE_SCALE 0.2f

// Forward Declares

class Base;
class Creature;
class GPrayerSiteInfo;
class GPlayer;
class GameThing;
class Object;
class PrayerIcon;
class Town;

class PrayerSite : public MultiMapFixed
{
public:
	PrayerIcon*            FirstIcon;
	PrayerIcon*            SecondIcon;
	LHListNode<PrayerSite> next;
	uint32_t               field_0x88;
	uint32_t               field_0x8c;

	// Override methods
	// BW1W120 00670830 BW1M119 null
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 006708c0 BW1M119 null
	virtual GPlayer* GetPlayer();
	// BW1W120 006708e0 BW1M119 null
	virtual Town* GetTown();
	// BW1W120 006708b0 BW1M119 null
	virtual uint32_t Process();
	// BW1W120 006707f0 BW1M119 null
	virtual MESH_LIST GetMesh() const { return info->GetMesh(); }
	// BW1W120 00670a10 BW1M119 null
	virtual bool32_t CreatureMustAvoid(Creature* creature);

	// Constructors

	// BW1W120 006707a0 BW1M119 null
	PrayerSite(const MapCoords& coords, const GPrayerSiteInfo* info, float y_angle, float scale);

	// Non-virtual methods

	// BW1W120 00670840 BW1M119 null
	int fn_00670840();
	// BW1W120 00670850 BW1M119 null
	void fn_00670850();
	// BW1W120 00670860 BW1M119 null
	bool32_t fn_00670860();
	// BW1W120 00670870 BW1M119 null
	PrayerIcon* GetIcon(int index);
	// BW1W120 00670880 BW1M119 null
	MapCoords fn_00670880(int);
	// BW1W120 006708d0 BW1M119 null
	int fn_006708D0();
	// BW1W120 006708f0 BW1M119 null
	int fn_006708F0();
};

#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
static_assert(sizeof(PrayerSite) == 0x90, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_PRAYER_SITE_INCLUDED_H */
