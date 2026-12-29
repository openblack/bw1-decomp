#ifndef BW1_DECOMP_TOWN_SPELL_ICON_INCLUDED_H
#define BW1_DECOMP_TOWN_SPELL_ICON_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For POWER_UP_TYPE_LAST, enum POWER_UP_TYPE */

#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For LHListNode */

#include "SpellIcon.h" /* For struct SpellIcon */
#include "LHPTR.h"     /* For LHPTR */

// Forward Declares

class GSpellSeedInfo;
class GSpellIconInfo;
class Base;
class GPlayer;
class GameOSFile;
class GameThing;
class GameThingWithPos;
class LHOSFile;
struct MapCoords;
class Object;
class Town;
class TownCentre;
class WorshipSite;
class WorshipSpellIcon;

class TownSpellIcon : public SpellIcon
{
public:
	LHListNode<TownSpellIcon> next;
	LHPTR<Town>               town;

	// Override methods

	// BW1W120 00748ad0 BW1M119 0156abe0
	virtual ~TownSpellIcon();
	// BW1W120 00748ae0 BW1M119 0156ab30
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 00748b90 BW1M119 0156aa90
	virtual GPlayer* GetPlayer();
	// BW1W120 0055e040 BW1M119 01569ae0
	virtual Town* GetTown() { return town.Get(); }
	// BW1W120 0055e060 BW1M119 0156ada0
	virtual char* GetDebugText() { return "TownSpellIcon:"; }
	// BW1W120 00748fb0 BW1M119 0156a030
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00748f70 BW1M119 0156a0c0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055e050 BW1M119 0156ad60
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_TOWN_SPELL_ICON; }
	// BW1W120 00748f00 BW1M119 0156a200
	virtual WorshipSite* GetWorshipSite();
	// BW1W120 00748be0 BW1M119 0156aa40
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords);
	// BW1W120 00748f30 BW1M119 0156a150
	virtual WorshipSpellIcon* GetWorshipSpellIcon();

	// BW1W120 inlined BW1M119 0130efa0
	TownSpellIcon() {}
	// BW1W120 00748a70 BW1M119 0156ac70
	TownSpellIcon(const MapCoords& coords, const GSpellIconInfo* icon_info, const GSpellSeedInfo* seed_info, Town* town,
	              float y_angle, float scale, float percent_built, bool32_t under_construction);

#ifndef VERSION_BW1W100
	// BW1W120 00748b20 BW1M119 null
	static TownSpellIcon* Create(const MapCoords& coords, const GSpellIconInfo* icon_info,
	                             const GSpellSeedInfo* seed_info, Town* town, float y_angle, float scale,
	                             float percent_built, bool32_t under_construction);

	// BW1W120 00748bb0 BW1M119 null
	char* GetInfoText(char* buffer);
#endif
};

class TownCentreSpellIcon : public TownSpellIcon
{
public:
	LHPTR<TownCentre> Centre;
	bool32_t          PowerUpEnabled[POWER_UP_TYPE_LAST];

	// Override methods

	// BW1W120 00748c50 BW1M119 0156a870
	virtual ~TownCentreSpellIcon();
	// BW1W120 00748c80 BW1M119 0156a780
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0055e0b0 BW1M119 01569aa0
	virtual char* GetDebugText() { return "TownCentreSpellIcon:"; }
	// BW1W120 007490e0 BW1M119 01569b20
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00748ff0 BW1M119 01569dd0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055e0a0 BW1M119 01569a60
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_TOWN_CENTRE_SPELL_ICON; }
	// BW1W120 00519640 BW1M119 010cafd0
	virtual void Draw();
	// BW1W120 00748d20 BW1M119 0156a460
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 00748e90 BW1M119 0156a3d0
	virtual int GetSpellIconPlacementIndex();

	// BW1W120 inlined BW1M119 inlined
	TownCentreSpellIcon() { SetToZero(); }
	// BW1W120 00748bf0 BW1M119 0156a910
	TownCentreSpellIcon(const MapCoords& coords, const GSpellIconInfo* icon_info, const GSpellSeedInfo* seed_info,
	                    TownCentre* town_centre, float y_angle, float scale, float percent_built,
	                    bool32_t under_construction);

	// BW1W120 00748c60 BW1M119 0156a820
	void SetToZero();

	// Non-virtual methods
	// BW1W120 00748cb0 BW1M119 0156a620
	static TownCentreSpellIcon* Create(const MapCoords& coords, const GSpellIconInfo* icon_info,
	                                   const GSpellSeedInfo* seed_info, TownCentre* town_centre, float y_angle,
	                                   float scale, float percent_built, bool32_t under_construction);

	// BW1W120 00748eb0 BW1M119 0156a350
	void SetPULevel(POWER_UP_TYPE power_up_type, bool enabled);
	// BW1W120 00748ed0 BW1M119 0156a2a0
	void UpdateGraphicWithPULevels();
};

#endif /* BW1_DECOMP_TOWN_SPELL_ICON_INCLUDED_H */
