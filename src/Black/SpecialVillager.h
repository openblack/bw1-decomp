#ifndef BW1_DECOMP_SPECIAL_VILLAGER_INCLUDED_H
#define BW1_DECOMP_SPECIAL_VILLAGER_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "SpecialVillagerInfo.h" /* For class GSpecialVillagerInfo */
#include "Villager.h"            /* For struct Villager */

// Forward Declares

class Base;
class GVillagerInfo;
class GameOSFile;
class GameThing;
struct MapCoords;
class Object;

struct GatheringText;
struct LH3DColor;

#define SPECIAL_VILLAGER_SPEECH_LENGTH         1024
#define SPECIAL_VILLAGER_BUBBLE_WIDTH          250.0f
#define SPECIAL_VILLAGER_BUBBLE_HEIGHT         175.0f
#define SPECIAL_VILLAGER_BUBBLE_TEXT_SIZE      19.0f
#define SPECIAL_VILLAGER_BUBBLE_SCROLL_POS     1000.0f
#define SPECIAL_VILLAGER_BUBBLE_DISPLAY_TIME   6.0f
#define SPECIAL_VILLAGER_BUBBLE_ABOVE_VILLAGER 1.5f
#define SPECIAL_VILLAGER_NAME_HEIGHT           1.75f
#define SPECIAL_VILLAGER_NAME_FADE_MINIMUM     0.01f

class SpecialVillager : public Villager
{
public:
	uint32_t InfoIndex; /* 0x130 */

	// Static data

	// BW1W120 00d9c36c BW1M119 01a6986c
	static SpecialVillager* Speaker;

	// Override methods

	// BW1W120 0071f170 BW1M119 0114f530
	virtual ~SpecialVillager();
	// BW1W120 0071f0c0 BW1M119 0114f770
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 00560fd0 BW1M119 0114fc50
	virtual char* GetDebugText() { return "SpecialVillager:"; }
	// BW1W120 0071f5d0 BW1M119 0114ef00
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 0071f560 BW1M119 0114efe0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00560fc0 BW1M119 0114fc10
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_SPECIAL_VILLAGER; }
	// BW1W120 0071f3d0 BW1M119 0102ff00
	virtual void Draw();
	// BW1W120 0071f490 BW1M119 0114f210
	virtual const char* GetVillagerName();
	// BW1W120 0071f240 BW1M119 0106b580
	virtual bool DrawVillagerInfo();

	// BW1W120 inlined BW1M119 inlined
	SpecialVillager() {}
	// BW1W120 0071f0e0 BW1M119 0114f640
	SpecialVillager(const MapCoords& coords, const GVillagerInfo* villager_info, uint32_t age, bool32_t skeleton,
	                GSpecialVillagerInfo* info);

	// Static methods
	// BW1W120 0071f8f0 BW1M119 0114e8e0
	static void InitOnStartup();

	// BW1W120 0071f1a0 BW1M119 0114f3c0
	static SpecialVillager* Create(const MapCoords& coords, const GVillagerInfo* villager_info, uint32_t age,
	                               bool32_t skeleton, GSpecialVillagerInfo* info);

	// Non-virtual methods

	// BW1W120 0071f090 BW1M119 null
	void SpecialVillagerDead(DEATH_REASON reason, GPlayer* player, float damage);
	// BW1W120 0071ef70 BW1M119 0114f7f0
	void MakeHimSpeak(wchar_t* text);
	// BW1W120 0071eee0 BW1M119 0114fa50
	bool32_t BubbleCallBack(int index, LH3DColor* colour, wchar_t** text, float* scale, GatheringText** font);
	// BW1W120 0071ef40 BW1M119 0114f9b0
	static int __stdcall BubbleCallBackStub(int index, unsigned long user, LH3DColor* colour, wchar_t** text,
	                                        float* scale, GatheringText** font);
	// BW1W120 inlined BW1M119 0114f5f0
	GSpecialVillagerInfo* GetSpecialInfo() { return &GSpecialVillagerInfo::InfoList[InfoIndex]; }
	// BW1W120 0071f470 BW1M119 0114f270
	bool CanShowName();
};

#endif /* BW1_DECOMP_SPECIAL_VILLAGER_INCLUDED_H */
