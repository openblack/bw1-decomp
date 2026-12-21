#include "GameTimeConstants.h"
#include "PlayerComputer.h"

#include "ColourConstants.h" /* For White */
#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Player.h"     /* For class GPlayer */

CPDesireNode::~CPDesireNode()
{
	Children.DeleteAll();
}

bool32_t CPDesireNode::Save(GameOSFile& file)
{
	file.WriteIt(Suppression);
	file.WriteIt(Personality);
	for (LHLinkedNode<CPDesireNode*>* node = Children.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->Save(file);
	}
	return true;
}

bool32_t CPDesireNode::Load(GameOSFile& file)
{
	file.ReadIt(Suppression);
	file.ReadIt(Personality);
	for (LHLinkedNode<CPDesireNode*>* node = Children.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->Load(file);
	}
	return true;
}

SCRIPT_OBJECT_TYPE GComputerPlayer::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_COMPUTER_PLAYER;
}

void GComputerPlayer::Draw() {}

void GComputerPlayer::SaveExtraData(GameOSFile& file)
{
	uint32_t playerNumber = GetPlayer()->GetPlayerNumber();
	file.WriteIt(playerNumber);
}

bool32_t GComputerAttitudeToPlayer::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadIt(Attitude);
		return true;
	}
	return false;
}

bool32_t GComputerAttitudeToPlayer::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteIt(Attitude);
		return true;
	}
	return false;
}

bool32_t GComputerSeen::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadPtr((GameThing**)&Target);
		file.ReadIt(field_0x18);
		return true;
	}
	return false;
}

bool32_t GComputerSeen::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WritePtr(Target);
		file.WriteIt(field_0x18);
		return true;
	}
	return false;
}

bool32_t GComputerSeen::IsTargetAvailable()
{
	return Target->IsAvailable();
}

MapCoords GComputerPlayer::GetHandPos()
{
	return ActionState->Pos;
}

void GComputerPlayer::ValidateLookAndLearn()
{
	GComputerLookAndLearn* learn = LookAndLearn.head;
	while (learn != NULL)
	{
		GComputerLookAndLearn* next = learn->next;
		if (!learn->UpdateAndValidate())
		{
			LookAndLearn.Remove(learn);
			delete learn;
		}
		learn = next;
	}
}

void GComputerPlayer::OnEndOfClearMap()
{
	Reset();
	Init();
}
