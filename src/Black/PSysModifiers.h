#ifndef BW1_DECOMP_P_SYS_MODIFIERS_INCLUDED_H
#define BW1_DECOMP_P_SYS_MODIFIERS_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For offsetof */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LHLib/ver5.0/LHListNode.h>

#include "GJBaseUtils.h" /* For GJDoubleLinkList */
#include "PSysBase.h"    /* For struct PSysBase */

// Forward Declares

class AtomCollectionModifier;
class Base;
class GameOSFile;
class GameThing;
struct LHPoint;

#define DRAW_OFFSET_DECAY_DEFAULT_RATE            0.5f
#define DRAW_OFFSET_DECAY_SECONDS_PER_MILLISECOND 0.001f

class BaseAtomModifierData : public PSysBase
{
public:
	BaseAtomModifierData*         Previous;
	BaseAtomModifierData*         Next;
	const AtomCollectionModifier* Modifier;

	// BW1W120 006939d0 BW1M119 0130d4d0
	BaseAtomModifierData(const AtomCollectionModifier* modifier) : Previous(NULL), Next(NULL), Modifier(modifier) {}

	// Override methods

	// BW1W120 0055f1f0 BW1M119 0140a5c0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_NONE; }
	// BW1W120 0055f200 BW1M119 0140a600
	virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
	// BW1W120 0055f210 BW1M119 0130d430
	virtual ~BaseAtomModifierData() {}
	// BW1W120 006947e0 BW1M119 01426660
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006cb340 BW1M119 0148dcb0
	virtual bool32_t Save(GameOSFile& file);
};
static_assert(sizeof(BaseAtomModifierData) == 0x20, "Data type is of wrong size");

class BaseCollectionModifierData : public PSysBase
{
public:
	BaseCollectionModifierData*   Previous;
	BaseCollectionModifierData*   Next;
	const AtomCollectionModifier* Modifier;

	// BW1W120 00676950 BW1M119 0130d730
	BaseCollectionModifierData(const AtomCollectionModifier* modifier) : Previous(NULL), Next(NULL), Modifier(modifier)
	{
	}

	// Override methods

	// BW1W120 0055f280 BW1M119 0140a700
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_NONE; }
	// BW1W120 0055f290 BW1M119 0140a750
	virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
	// BW1W120 0055f2a0 BW1M119 0130d690
	virtual ~BaseCollectionModifierData() {}
	// BW1W120 00694810 BW1M119 014265b0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006cb370 BW1M119 0148dc00
	virtual bool32_t Save(GameOSFile& file);
};
static_assert(sizeof(BaseCollectionModifierData) == 0x20, "Data type is of wrong size");

class DrawOffset : public PSysBase
{
public:
	uint16_t ReferenceCount;

	// BW1W120 inlined BW1M119 inlined
	DrawOffset() : ReferenceCount(0) {}

	// Override methods

	// BW1W120 006c7520 BW1M119 01486480
	virtual ~DrawOffset();
	// BW1W120 006c7530 BW1M119 0142ca80
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_NONE; }
	// BW1W120 006c7540 BW1M119 0142cac0
	virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
	// BW1W120 00694d90 BW1M119 01425d80
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006cb8b0 BW1M119 0148cae0
	virtual bool32_t Save(GameOSFile& file);

	// Virtual methods

	// BW1W120 purecall BW1M119 purecall
	virtual void GetOffset(LHPoint* offset) = 0;
	// BW1W120 006c7510 BW1M119 01486510
	virtual void SetRefPos(const LHPoint& pos, float amount);

	// BW1W120 006c7570 BW1M119 01486440
	void AddReference();
	// BW1W120 006c7580 BW1M119 014863c0
	void DecReference();
};

class DrawOffsetDecay : public DrawOffset
{
public:
	LHListNode<DrawOffsetDecay> Previous;
	LHListNode<DrawOffsetDecay> Next;
	LHPoint                     StartOffset;
	LHPoint                     CurrentOffset;
	float                       Age;
	float                       DecayRate;

	// Override methods

	// BW1W120 006c78a0 BW1M119 01485f20
	virtual ~DrawOffsetDecay();
	// BW1W120 006c7800 BW1M119 0142c8f0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_DRAW_OFFSET_DECAY; }
	// BW1W120 006c7810 BW1M119 0142c930
	virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
	// BW1W120 00694ea0 BW1M119 01425c20
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006cb9c0 BW1M119 0148c980
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 006c7960 BW1M119 01485ed0
	virtual void GetOffset(LHPoint* offset);

	// BW1W120 006c77d0 BW1M119 014860e0
	DrawOffsetDecay();
	// BW1W120 006c7840 BW1M119 01485fd0
	DrawOffsetDecay(const LHPoint& offset);
	// BW1W120 006c78e0 BW1M119 inlined
	void Update();
	// BW1W120 006c7980 BW1M119 01485e90
	static void OnClearMap();
	// BW1W120 006c7990 BW1M119 010178e0
	static void ProcessList();

	static GJDoubleLinkList<DrawOffsetDecay> List;

private:
	// BW1W120 006c7760 BW1M119 inlined
	void Init();
};

// BW1W120 inlined BW1M119 inlined
inline DrawOffsetDecay*& GJListNext(DrawOffsetDecay* offset)
{
	return offset->Next.value;
}

// BW1W120 inlined BW1M119 inlined
inline DrawOffsetDecay*& GJListPrevious(DrawOffsetDecay* offset)
{
	return offset->Previous.value;
}

static_assert(offsetof(DrawOffsetDecay, Previous) == 0x18, "DrawOffsetDecay previous link offset is incorrect");
static_assert(offsetof(DrawOffsetDecay, Next) == 0x1c, "DrawOffsetDecay next link offset is incorrect");
static_assert(offsetof(DrawOffsetDecay, StartOffset) == 0x20, "DrawOffsetDecay start offset is incorrect");
static_assert(offsetof(DrawOffsetDecay, CurrentOffset) == 0x2c, "DrawOffsetDecay current offset is incorrect");
static_assert(sizeof(DrawOffsetDecay) == 0x40, "Data type is of wrong size");

class DrawOffsetLT : public DrawOffset
{
public:
	float   Amount;
	LHPoint RefPos;

	// Override methods

	// BW1W120 006c75c0 BW1M119 0142ca00
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_DRAW_OFFSET_LT; }
	// BW1W120 006c75d0 BW1M119 0142ca40
	virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
	// BW1W120 00694df0 BW1M119 01425ce0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006cb910 BW1M119 0148ca40
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 006c7690 BW1M119 0102a850
	virtual void GetOffset(LHPoint* offset);
	// BW1W120 006c7600 BW1M119 0101bf60
	virtual void SetRefPos(const LHPoint& pos, float amount);

	// BW1W120 006c75a0 BW1M119 01486330
	DrawOffsetLT();
};
static_assert(sizeof(DrawOffsetLT) == 0x28, "Data type is of wrong size");

#endif /* BW1_DECOMP_P_SYS_MODIFIERS_INCLUDED_H */
