#include "HelpDudeLipSync.h"

#include <stdio.h>  /* For fread, fwrite */
#include <string.h> /* For memcpy, memmove */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

void LipSyncKeyList::Set(LipSyncKey* key)
{
	float time = key->Time;
	int   index = Find(time);
	if (index < 0)
	{
		InsertAt(0, key);
		return;
	}
	if (index < Count && Keys[index].Time == time)
	{
		Keys[index] = *key;
		return;
	}
	InsertAt(index + 1, key);
}

void LipSyncKeyList::Remove(float time)
{
	int index = Find(time);
	if (index >= 0)
	{
		RemoveAt(index);
	}
}

void LipSyncKeyList::RemoveAt(int index)
{
	if (index < Count && index >= 0)
	{
		Count--;
		memmove(&Keys[index], &Keys[index + 1], (Count - index) * sizeof(LipSyncKey));
		Current = 0;
	}
}

void LipSyncKeyList::InsertAt(int index, LipSyncKey* key)
{
	if (Keys == NULL)
	{
		Capacity = 4;
		Count = 0;
		Keys = NEW(55) LipSyncKey[Capacity];
	}
	if (Count >= Capacity)
	{
		Capacity *= 2;
		LipSyncKey* keys = NEW(60) LipSyncKey[Capacity];
		memcpy(keys, Keys, Count * sizeof(LipSyncKey));
		delete[] Keys;
		Keys = keys;
	}
	memmove(&Keys[index + 1], &Keys[index], (Count - index) * sizeof(LipSyncKey));
	Keys[index] = *key;
	Count++;
}

LipSyncKey LipSyncKeyList::Get(float time, int, int count)
{
	if (Count == 0)
	{
		return LipSyncKey(time);
	}
	LipSyncKey* from = &Keys[0];
	LipSyncKey* to = &Keys[Count - 1];
	int         index = Find(time);
	if (index >= 0)
	{
		from = &Keys[index];
	}
	if (index + 1 < Count)
	{
		to = &Keys[index + 1];
	}
	return LipSyncKey::Interp(from, to, time, count);
}

float LipSyncKeyList::GetPrevTime(float time)
{
	int index = Find(time);
	if (index >= 0 && Keys[index].Time == time)
	{
		index--;
	}
	if (index < 0)
	{
		return 0.0f;
	}
	return Keys[index].Time;
}

float LipSyncKeyList::GetNextTime(float time)
{
	int index = Find(time) + 1;
	if (index < 0)
	{
		return 0.0f;
	}
	if (index >= Count)
	{
		return time;
	}
	return Keys[index].Time;
}

int LipSyncKeyList::Find(float time)
{
	if (Keys == NULL || Count < 1)
	{
		return -1;
	}
	if (Current >= Count)
	{
		Current = Count - 1;
	}
	if (Current < 0)
	{
		Current = 0;
	}
	while (Current < Count && Keys[Current].Time <= time)
	{
		Current++;
	}
	Current--;
	while (Current >= 0 && Keys[Current].Time > time)
	{
		Current--;
	}
	return Current;
}

void LipSyncKeyList::Free()
{
	delete[] Keys;
	Count = Capacity = 0;
	Keys = NULL;
}

void LipSyncKeyList::Load(FILE* file)
{
	int count;
	Free();
	fread(&Count, 1, sizeof(Count), file);
	fread(&count, 1, sizeof(count), file);
	Capacity = Count;
	if (Count == 0)
	{
		Keys = NULL;
		return;
	}
	Keys = NEW(135) LipSyncKey[Count];
	for (int i = 0; i < Count; i++)
	{
		fread(&Keys[i].Time, 1, sizeof(Keys[i].Time), file);
		fread(Keys[i].Weight, count, sizeof(float), file);
	}
}

void LipSyncKeyList::Save(FILE* file, int count)
{
	fwrite(&Count, 1, sizeof(Count), file);
	fwrite(&count, 1, sizeof(count), file);
	for (int i = 0; i < Count; i++)
	{
		fwrite(&Keys[i].Time, 1, sizeof(Keys[i].Time), file);
		fwrite(Keys[i].Weight, count, sizeof(float), file);
	}
}
