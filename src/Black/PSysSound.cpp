#include "GameTimeConstants.h"
#include "PSysSound.h"
#include "PSysAtomCore.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>

#include "GameOSFile.h"

// BW1W120 00d4ee70 BW1M119 01b42b70
static PSysSounds Sounds;
// BW1W120 00d4ee80 BW1M119 01b42b6c
static long PSysSoundCount;

void PSysSound::AddToList()
{
	SoundDelay = 0.0f;
	PSysSoundCount++;
	Sounds.InsertIntoList(this);
}

PSysSound::PSysSound() : Previous(NULL), Next(NULL)
{
	AddToList();
}

PSysSound::~PSysSound()
{
	PSysSoundCount--;
	Sounds.RemoveFromList(this);
	Flags |= GAME_THING_FLAG_UNAVAILABLE | GAME_THING_FLAG_DEAD;
}

uint32_t PSysSound::GetSaveType()
{
	return GAME_THING_TYPE_PSYS_SOUND;
}

char* PSysSound::GetDebugText()
{
	return "SpellSound:";
}

bool32_t PSysSound::Get3DSoundPos(LHPoint* pos)
{
	if (Core != NULL)
	{
		pos->Set(Core->LastDrawPosInfo.Transform.GetPos());
		if (SoundAction.AtLandAltitude)
		{
			pos->y = LH3DIsland::GetAltitude(*pos);
		}
	}
	return true;
}

bool32_t PSysSound::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		LoadIt(file, PSysSoundCount);
		file.ReadSafe(SoundAction);
		LoadIt(file, SoundDelay);
		LoadSafe(file, (PSysBase*&)Core);
		LoadIt(file, SampleStarted);
		return true;
	}
	return false;
}

bool32_t PSysSound::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		SaveIt(file, PSysSoundCount);
		file.WriteSafe(SoundAction);
		SaveIt(file, SoundDelay);
		SaveSafe(file, (PSysBase*&)Core);
		SaveIt(file, SampleStarted);
		return true;
	}
	return false;
}

PSysSounds::PSysSounds()
{
	Count = 0;
	First = NULL;
}

PSysSounds::~PSysSounds()
{
	ClearAll();
}

void PSysSounds::InsertIntoList(PSysSound* sound)
{
	if (sound != NULL)
	{
		Node* node = new Node;
		if (node != NULL)
		{
			Node* first = First;
			node->Sound = sound;
			node->Next = first;
			First = node;
			Count++;
		}
	}
}

void PSysSounds::RemoveFromList(PSysSound* sound)
{
	Node* previous = NULL;
	Node* node = First;
	while (node != NULL)
	{
		Node* next = node->Next;
		if (node->Sound == sound)
		{
			if (node == First)
			{
				First = next;
			}
			else
			{
				previous->Next = next;
			}
			Count--;
			delete node;
		}
		else
		{
			previous = node;
		}
		node = next;
	}
}

void PSysSounds::ClearAll()
{
	while (First != NULL)
	{
		Node* node = First;
		node->Sound->Core = NULL;
		delete node->Sound;
	}
}

void PSysSounds::OnClearMap()
{
	ClearAll();
}

void PSysSoundsInterface::OnClearMap()
{
	Sounds.OnClearMap();
}
