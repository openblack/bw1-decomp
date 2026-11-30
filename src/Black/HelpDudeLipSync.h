#ifndef BW1_DECOMP_HELP_DUDE_LIP_SYNC_INCLUDED_H
#define BW1_DECOMP_HELP_DUDE_LIP_SYNC_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdio.h>  /* For FILE */
#include <string.h> /* For memset */

struct LipSyncKey
{
	float Time;      /* 0x0 */
	float Weight[3]; /* 0x4 */

	// BW1W120 inlined BW1M119 null
	LipSyncKey()
	{
		Time = 0.0f;
		memset(Weight, 0, sizeof(Weight));
	}

	// BW1W120 inlined BW1M119 null
	LipSyncKey(float time)
	{
		Time = time;
		memset(Weight, 0, sizeof(Weight));
	}

	// BW1W120 005bab10 BW1M119 null
	static LipSyncKey Interp(LipSyncKey* from, LipSyncKey* to, float time, int count);
};
static_assert(sizeof(LipSyncKey) == 0x10, "Data type is of wrong size");

struct LipSyncKeyList
{
	int         Count;    /* 0x0 */
	int         Capacity; /* 0x4 */
	LipSyncKey* Keys;     /* 0x8 */
	int         Current;  /* 0xc */

	// BW1W120 005c3dc0 BW1M119 null
	void Set(LipSyncKey* key);
	// BW1W120 005c3e40 BW1M119 null
	void Remove(float time);
	// BW1W120 005c3e60 BW1M119 null
	void RemoveAt(int index);
	// BW1W120 005c3eb0 BW1M119 null
	void InsertAt(int index, LipSyncKey* key);
	// BW1W120 005c3fe0 BW1M119 null
	LipSyncKey Get(float time, int, int count);
	// BW1W120 005c4060 BW1M119 null
	float GetPrevTime(float time);
	// BW1W120 005c40b0 BW1M119 null
	float GetNextTime(float time);
	// BW1W120 005c40f0 BW1M119 null
	int Find(float time);
	// BW1W120 005c4180 BW1M119 null
	void Free();
	// BW1W120 005c41a0 BW1M119 null
	void Load(FILE* file);
	// BW1W120 005c4270 BW1M119 null
	void Save(FILE* file, int count);
};
static_assert(sizeof(LipSyncKeyList) == 0x10, "Data type is of wrong size");

#endif /* BW1_DECOMP_HELP_DUDE_LIP_SYNC_INCLUDED_H */
