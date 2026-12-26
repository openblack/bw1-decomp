#ifndef BW1_DECOMP_EDITOR_ICON_STRIP_INCLUDED_H
#define BW1_DECOMP_EDITOR_ICON_STRIP_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint8_t, uint32_t */

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LHRegion.h>  /* For struct LHRegion */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>     /* For class LHLinkedList */
#include <re_common.h>                              /* For bool32_t */

#include "EditorIcon.h"      /* For class EditorIconShow */
#include "EditorIconBase.h"  /* For class EditorIconBase */
#include "EditorIconPDM.h"   /* For class EditorIconPDM */
#include "EditorIconPlace.h" /* For class EditorIconPlace */

#define PDM_STRIP_DEFAULT_WIDTH 148
#define PDM_STRIP_GRIP_OFFSET   5
#define PDM_STRIP_GRIP_SIZE     6
#define PDM_STRIP_MIN_SIZE      19
#define PDM_STRIP_INACTIVE_GREY 0xeb
#define PDM_STRIP_TEXT_PADDING  2.0f

#define PDM_STRIP_BUBBLE_COLOUR 0x80a08060

enum PDM_STRIP_FLAGS
{
	PDM_STRIP_FLAG_FIXED = 0x1,
	PDM_STRIP_FLAG_BUBBLE = 0x2,
};

enum PDM_STRIP_STYLE
{
	PDM_STRIP_STYLE_BUBBLE = 0x1,
};

class PDMStrip : public EditorIconBase
{
public:
	uint8_t                       Flags; /* 0x4 */
	uint32_t                      Style;
	LHLinkedList<EditorIconShow*> Shows;
	LHLinkedList<EditorIconPDM*>  PDMs;
	uint32_t                      field_0x1c;
	EditorIconPlace               Place;
	LHRegion                      Region;
	LH3DColor                     ActiveColor;
	LH3DColor                     InactiveColor;
	uint32_t                      field_0x58;
	bool32_t                      MouseOver;
	bool32_t                      Dragging;

	// Constructors

	// BW1W120 00523800 BW1M119 null
	PDMStrip(uint8_t flags);
	// BW1W120 005238b0 BW1M119 null
	PDMStrip(LHRegion region, uint8_t flags);
	// BW1W120 00523910 BW1M119 null
	~PDMStrip();

	// Virtual methods

	// BW1W120 00523860 BW1M119 null
	virtual LHRegion* GetRegion() { return &Region; }
	// BW1W120 00523ab0 BW1M119 null
	virtual bool32_t Process();
	// BW1W120 00523bd0 BW1M119 null
	virtual void Draw(bool32_t parent_active);
	// BW1W120 00523870 BW1M119 null
	virtual bool32_t IsActive() { return MouseOver; }
	// BW1W120 00523d80 BW1M119 null
	virtual float GetTextHeight();
	// BW1W120 00523880 BW1M119 null
	virtual LH3DColor* GetActiveColor() { return &ActiveColor; }
	// BW1W120 00523890 BW1M119 null
	virtual LH3DColor* GetInactiveColor() { return &InactiveColor; }
	// BW1W120 005238a0 BW1M119 null
	virtual bool32_t IsScrollable() { return true; }
	// BW1W120 00523ed0 BW1M119 null
	virtual EditorIconPDM* CreatePDM(LHRegion* region, char* text, int reserved, unsigned long flags);

	// Non-virtual methods

	// Inliner IL size: 66, plus the nested LHCoord::Set
	// BW1W120 inlined BW1M119 null
	void SetRegionCorners(long x1, long y1, long x2, long y2)
	{
		LHRegion* region = GetRegion();
		region->start.Set(x1, y1);
		region->end.Set(x2, y2);
	}
	// BW1W120 00523980 BW1M119 null
	void Init(uint8_t flags);
	// BW1W120 00523b80 BW1M119 null
	bool32_t StartPlace();
	// BW1W120 00523d20 BW1M119 null
	float GetStringWidth(char* text);
	// BW1W120 00523d90 BW1M119 null
	LHRegion GetNextPDMRegion(uint32_t flags);
	// BW1W120 00523e40 BW1M119 null
	EditorIconPDM* GetNextPDM(EditorIconPDM* pdm);
	// BW1W120 00523e80 BW1M119 null
	EditorIconPDM* AddPDM(char* text, int reserved, unsigned long flags);
	// BW1W120 00523f10 BW1M119 null
	EditorIconPDM* AppendPDM(EditorIconPDM* pdm);
	// BW1W120 00523f60 BW1M119 null
	void RemovePDM(EditorIconPDM* pdm);
	// BW1W120 00523fb0 BW1M119 null
	EditorIconPDM* FindPDM(char* text);
	// BW1W120 00524010 BW1M119 null
	bool32_t HasScrollBar();
	// BW1W120 00524020 BW1M119 null
	void ClearPDMs();
	// BW1W120 00524050 BW1M119 null
	void ClearPDM(EditorIconPDM* pdm);
	// BW1W120 005240d0 BW1M119 null
	void ClearPDMByText(char* text);
	// BW1W120 005240f0 BW1M119 null
	void HandleResize();
	// BW1W120 005244e0 BW1M119 null
	void DrawGrip();
	// BW1W120 00524550 BW1M119 null
	void AddShow(EditorIconShow* show);
	// BW1W120 00524580 BW1M119 null
	void RemoveShow(EditorIconShow* show);
	// BW1W120 005245d0 BW1M119 null
	void DeleteAllShows(int unused);
	// BW1W120 00524640 BW1M119 null
	void UnreferencedEmptyFunction(int unused_1, int unused_2);
};
static_assert(sizeof(PDMStrip) == 0x64, "Data type is of wrong size");

#endif /* BW1_DECOMP_EDITOR_ICON_STRIP_INCLUDED_H */
