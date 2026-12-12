#ifndef BW1_DECOMP_GLOBAL_INCLUDED_H
#define BW1_DECOMP_GLOBAL_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include "Debug.h" /* For struct GDebug */

#define GLOBAL_MESSAGE_COUNT          5
#define GLOBAL_MESSAGE_DURATION       12000
#define GLOBAL_MESSAGE_MAX_FRAME_TIME 100
#define GLOBAL_MESSAGE_BEEP           0xffffffff

// Forward Declares

class GAudio;
class Prss;

struct GGlobalMessage
{
	int  Player;
	int  TimeLeft;
	char Text[0x100];
};
static_assert(sizeof(GGlobalMessage) == 0x108, "Data type is of wrong size");

struct GGlobal
{
	// BW1W120 00cd3b20
	static GGlobal Global;
	// BW1W120 00590f00 BW1M119 013359c0
	GGlobal();
	GAudio*        audio; /* 0x0 */
	GDebug         debug;
	bool32_t       EditorMode;
	uint32_t       field_0x2d2b0;
	bool32_t       ReactionsEnabled;
	bool32_t       CreatureLookingEnabled;
	bool32_t       CreatureProcessingEnabled;
	bool32_t       CreatureTimePassingEnabled;
	bool32_t       CreatureBodyUpdatesEnabled;
	bool32_t       CreatureUpdatesEnabled;
	bool32_t       RandomiseCreatureMinds;
	bool32_t       LoadNewCreature;
	bool32_t       field_0x2d2d4;
	bool32_t       ShowCreatureFailureReasons;
	bool32_t       field_0x2d2dc;
	bool32_t       CreatureSpellsNeedPlayerMagic;
	Prss*          Editor;
	uint8_t        field_0x2d2e8[0xc];
	char           CurrentDirectory[0x100]; /* 0x2d2f4 */
	GGlobalMessage Messages[GLOBAL_MESSAGE_COUNT];

	// Non-virtual methods

#ifndef VERSION_BW1W100
	// BW1W120 00590f80 BW1M119 null
	void SetEditor(Prss* editor);
#endif
	// BW1W120 00591010 BW1M119 01335780
	void AddPlayerTextMessage(long player, char* text);
	// BW1W120 005910f0 BW1M119 013353e0
	void DisplayPlayerTextMessages();
	// BW1W120 005910a0 BW1M119 013356d0
	void ShuntMessages();
	// BW1W120 00590fd0 BW1M119 01335890
	void InitialiseAudio();
	// BW1W120 00590fb0 BW1M119 01335940
	void CloseAudio();
};
#ifdef VERSION_BW1WCI
static_assert(sizeof(GGlobal) == 0x2d920, "Data type is of wrong size");
#else
static_assert(sizeof(GGlobal) == 0x2d91c, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_GLOBAL_INCLUDED_H */
