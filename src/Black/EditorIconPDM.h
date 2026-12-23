#ifndef BW1_DECOMP_EDITOR_ICON_PDM_INCLUDED_H
#define BW1_DECOMP_EDITOR_ICON_PDM_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LH3DLib/development/LHRegion.h> /* For struct LHRegion */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>    /* For class LHLinkedList */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For operator new(size_t, const char*, uint32_t) */
#include <re_common.h>                             /* For bool32_t */

#include "EditorIcon.h"      /* For class EditorIconBool */
#include "EditorIconPlace.h" /* For class EditorIconPlace */

#define EDITOR_ICON_PDM_ITEM_INDENT 12

class EditorIconPDM : public EditorIconBool
{
public:
	// Static data

	// BW1W120 00be92f8
	static int ItemIndent;

	EditorIconPlace               Place; /* 0x150 */
	LHRegion                      PDMRegion;
	uint32_t                      field_0x180;
	bool32_t                      Open;
	LHLinkedList<EditorIconShow*> Items; /* 0x188 */

	// Constructors

	// BW1W120 005220e0 BW1M119 null
	EditorIconPDM(LHRegion* region, char* text, int reserved, unsigned long flags);

	// Destructor

	// BW1W120 005221d0 BW1M119 null
	virtual ~EditorIconPDM();

	// Override methods

	// BW1W120 005221a0 BW1M119 null
	virtual LHRegion* GetPDMRegion() { return &PDMRegion; }
	// BW1W120 005222d0 BW1M119 null
	virtual bool32_t Process();
	// BW1W120 00522260 BW1M119 null
	virtual void Draw(bool32_t parent_active);
	// BW1W120 005223e0 BW1M119 null
	virtual void SetRegion(EditorIconPlace& place);

	// Virtual methods

	// BW1W120 00522610 BW1M119 null
	virtual EditorIconPDM* CreatePDM(LHRegion* region, char* text, int reserved, unsigned long flags);

	// Non-virtual methods

	// BW1W120 inlined BW1M119 null
	void AddShow(const char* text)
	{
		Items.AddToLast(NEW(43) EditorIconShow(*GetRegion(), text, 2, NULL, NULL, NULL, NULL));
	}
	// BW1W120 inlined BW1M119 null
	void AddBool(const char* text, bool32_t& value, const char* false_text, unsigned long flags)
	{
		Items.AddToLast(NEW(87) EditorIconBool(*GetRegion(), value, text, false_text, flags));
	}
	// BW1W120 00522530 BW1M119 null
	EditorIconPDM* AddPDM(char* text, int reserved, unsigned long flags);
	// BW1W120 005225b0 BW1M119 null
	EditorIconShow* AddItem(EditorIconShow* item);
	// BW1W120 00522330 BW1M119 null
	bool32_t Arrange(EditorIconPlace& place);
	// BW1W120 005223a0 BW1M119 null
	void Layout();
	// BW1W120 005224e0 BW1M119 null
	bool32_t HasText(const char* text);
	// BW1W120 00522650 BW1M119 null
	EditorIconPDM* FindPDM(const char* text);
	// BW1W120 005226e0 BW1M119 null
	EditorIconShow* FindItem(const char* text);
	// BW1W120 00522770 BW1M119 null
	bool32_t IsItemActive(const char* text);
	// BW1W120 00522800 BW1M119 null
	int GetContentHeight();
	// BW1W120 00522870 BW1M119 null
	void DeleteItems();
	// BW1W120 005228e0 BW1M119 null
	void RemoveItem(EditorIconShow* item);
};
static_assert(sizeof(EditorIconPDM) == 0x190, "Data type is of wrong size");

#endif /* BW1_DECOMP_EDITOR_ICON_PDM_INCLUDED_H */
