#ifndef BW1_DECOMP_P_SYS_SOUND_INCLUDED_H
#define BW1_DECOMP_P_SYS_SOUND_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For offsetof */
#include <stdint.h> /* For uint32_t */

#include "PSysBase.h"        /* For struct PSysBase */
#include "PSysSoundAction.h" /* For class PSysSoundAction */

// Forward Declares

class AtomCore;
class Base;
class GameOSFile;
class GameThing;
struct LHPoint;

template <class T> class GJDoubleLinkList_Node
{
public:
	// BW1W120 inlined BW1M119 01152a90
	GJDoubleLinkList_Node() : Previous(NULL), Next(NULL) {}

	T* Previous;
	T* Next;
};

class PSysSound : public PSysBase
{
public:
	GJDoubleLinkList_Node<PSysSound> Links;
	PSysSoundAction                  SoundAction;
	float                            SoundDelay;
	AtomCore*                        Core;
	uint8_t                          SampleStarted;

	// Override methods

	// BW1W120 006d0fc0 BW1M119 0148f430
	virtual ~PSysSound();
	// BW1W120 006d1000 BW1M119 0148f340
	virtual bool32_t Get3DSoundPos(LHPoint* pos);
	// BW1W120 006d0f30 BW1M119 0148edc0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PSYS_SOUND; }
	// BW1W120 006d0f40 BW1M119 0148ee00
	virtual char* GetDebugText() { return "SpellSound:"; }
	// BW1W120 006d13a0 BW1M119 0148efd0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006d14a0 BW1M119 0148ee40
	virtual bool32_t Save(GameOSFile& file);

	// BW1W120 006d0ee0 BW1M119 0148f690
	PSysSound();
	// BW1W120 006d0f70 BW1M119 0148f550
	PSysSound(AtomCore* core, const PSysSoundAction& action);

	// BW1W120 006d0ec0 BW1M119 inlined
	void AddToList();
	// BW1W120 006d1090 BW1M119 0148f2b0
	bool IsActive() const;
};

// BW1W120 inlined BW1M119 inlined
inline PSysSound*& GJListNext(PSysSound* sound)
{
	return sound->Links.Next;
}

// BW1W120 inlined BW1M119 inlined
inline PSysSound*& GJListPrevious(PSysSound* sound)
{
	return sound->Links.Previous;
}

static_assert(offsetof(PSysSound, SoundAction) == 0x1c, "PSysSound action offset is incorrect");
static_assert(offsetof(PSysSound, Core) == 0x38, "PSysSound core offset is incorrect");
static_assert(sizeof(PSysSound) == 0x40, "PSysSound size is incorrect");

class PSysSounds
{
public:
	struct Node
	{
		Node*      Next;
		PSysSound* Sound;
	};

	// BW1W120 006d10c0 BW1M119 inlined
	PSysSounds();
	// BW1W120 006d10d0 BW1M119 0148f1f0
	~PSysSounds();
	// BW1W120 006d10e0 BW1M119 inlined
	void InsertIntoList(PSysSound* sound);
	// BW1W120 006d1110 BW1M119 inlined
	void RemoveFromList(PSysSound* sound);
	// BW1W120 006d1160 BW1M119 inlined
	void ClearAll();
	// BW1W120 006d1190 BW1M119 inlined
	void OnClearMap();
	// BW1W120 006d11a0 BW1M119 0108fa30
	void Process();

	Node* First;
	long  Count;
};

class PSysSoundsInterface
{
public:
	// BW1W120 006d0ea0 BW1M119 0108fd10
	static void Process();
	// BW1W120 006d0eb0 BW1M119 0148f7b0
	static void OnClearMap();
};

#endif /* BW1_DECOMP_P_SYS_SOUND_INCLUDED_H */
