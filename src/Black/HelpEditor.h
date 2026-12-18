#ifndef BW1_DECOMP_HELP_EDITOR_INCLUDED_H
#define BW1_DECOMP_HELP_EDITOR_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <re_common.h> /* For bool32_t */

class EditorIconPDM;
class PDMStrip;
struct MapCoords;

class HelpEditor
{
public:
	uint32_t  Unused; /* 0x0 */
	bool32_t  Changed;
	PDMStrip* Strip;
	bool32_t  SetHelp;

	// BW1W120 005c4320 BW1M119 null
	HelpEditor();
	// BW1W120 005c4410 BW1M119 null
	~HelpEditor();

	// BW1W120 005c4430 BW1M119 null
	void InitialiseIcons();
	// BW1W120 005c4440 BW1M119 null
	void ReleaseIcons();
	// BW1W120 005c4450 BW1M119 null
	void Process();
	// BW1W120 005c44b0 BW1M119 null
	void Draw();
	// BW1W120 005c44c0 BW1M119 null
	int ProcessHand(const MapCoords& coords, int, int);
	// BW1W120 005c44d0 BW1M119 null
	EditorIconPDM* GetPDM(int index);
};
static_assert(sizeof(HelpEditor) == 0x10, "Data type is of wrong size");

#endif /* BW1_DECOMP_HELP_EDITOR_INCLUDED_H */
