#ifndef BW1_DECOMP_GLOBAL_INCLUDED_H
#define BW1_DECOMP_GLOBAL_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include "Debug.h" /* For struct GDebug */

// Forward Declares

class GAudio;
class Prss;

struct GGlobal
{
	// TODO: Original singleton name is unrecovered; this is an object, not a pointer.
	// BW1W120 00cd3b20
	static GGlobal Global;
	// BW1W120 00590f00 BW1M119 013359c0
	GGlobal();
	GAudio*  audio; /* 0x0 */
	GDebug   debug;
	bool32_t EditorMode;
	uint32_t field_0x2d2b0;
	bool32_t ReactionsEnabled;
	bool32_t CreatureLookingEnabled;
	bool32_t CreatureProcessingEnabled;
	bool32_t CreatureTimePassingEnabled;
	bool32_t CreatureBodyUpdatesEnabled;
	bool32_t CreatureUpdatesEnabled;
	bool32_t RandomiseCreatureMinds;
	bool32_t LoadNewCreature;
	uint32_t field_0x2d2d4;
	bool32_t ShowCreatureFailureReasons;
	uint32_t field_0x2d2dc;
	bool32_t CreatureSpellsNeedPlayerMagic;
	Prss*    Editor; // Active editor interface; concrete subtype unrecovered.
	uint8_t  field_0x2d2e8[0xc];
	char     CurrentDirectory[0x100]; /* 0x2d2f4 */
#if defined(VERSION_BW1WCI)
	uint8_t field_0x2d3f4[0x10c];
#else
	struct PlayerTextMessage
	{
		long Player;
		long TimeRemaining;
		char Text[0x100];
	};

	PlayerTextMessage PlayerTextMessages[5];
#endif

	// Non-virtual methods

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

#endif /* BW1_DECOMP_GLOBAL_INCLUDED_H */
