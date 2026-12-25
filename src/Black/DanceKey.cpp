#include "GameTimeConstants.h"
#include "DanceKey.h"
#include "DanceShape.h" /* For DanceShapeInfos */
#include "GameOSFile.h" /* For class GameOSFile */
#include "GroupBehaviour.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strcpy, strlen */

#include <Lionhead/LHLib/ver5.0/LHStack.h> /* For class LHStack */

#include "GameInfo.h" /* For class GGameInfo */

#define DANCE_KEY_FRAME_MAX_REMOVED_GROUPS 256

// BW1W120 008d2874 BW1M119 null
extern const char DanceGroupActionTypeNames[_DANCE_GROUP_ACTION_TYPE_COUNT][64];
// BW1W120 008d2e74 BW1M119 null
extern const char DanceGroupMovementKindNames[][64];

DanceKeyAction::DanceKeyAction()
{
	Type = DANCE_GROUP_ACTION_TYPE_SET_SHAPE;
	Argument.Value2 = 0;
	Argument.Value = 0;
}

DanceKeyAction::DanceKeyAction(LHDynamicStack<unsigned long>& groups, DANCE_GROUP_ACTION_TYPE type,
                               const DanceGroupActionArgument& argument)
{
	for (uint32_t i = 0; i < groups.GetSize(); i++)
	{
		Groups.Push(groups.GetNthMember(i));
	}
	Type = type;
	Argument = argument;
}

const char* DanceKeyAction::GetActionText()
{
	static char text[256];

	sprintf(text, "%s on {", DanceGroupActionTypeNames[Type]);
	for (LHDynamicStackNode<unsigned long>* node = Groups.head; node != NULL; node = node->next)
	{
		sprintf(text + strlen(text), "%d, ", node->value);
	}
	strcpy(text + strlen(text), "} ");
	switch (Type)
	{
	case DANCE_GROUP_ACTION_TYPE_SET_SHAPE:
		sprintf(text + strlen(text), "(%s)", DanceShapeInfos[Argument.Value].Name);
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_POS:
		sprintf(text + strlen(text), "(%.2f, %.2f)", Argument.FloatValue, Argument.FloatValue2);
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_ACTION:
		sprintf(text + strlen(text), "(%s(%s))", DanceGroupMovementKindNames[Argument.Action.Kind],
		        Argument.Action.GetArgumentText());
		break;
	case DANCE_GROUP_ACTION_TYPE_PROPORTION:
		sprintf(text + strlen(text), "(%s, Proportion: %d, Numerator: %d)", Argument.Value ? "Fixed" : "Proportion",
		        Argument.Value2, Argument.Value3);
		break;
	case DANCE_GROUP_ACTION_TYPE_CHANGE_GROUP:
		sprintf(text + strlen(text), "(%d, %d)", Argument.Value, Argument.Value2);
		break;
	case DANCE_GROUP_ACTION_TYPE_ADD_PATH:
	case DANCE_GROUP_ACTION_TYPE_SHOW_GROUP:
	case DANCE_GROUP_ACTION_TYPE_HIDE_GROUP:
	case DANCE_GROUP_ACTION_TYPE_OFFSET_ANGLE:
		sprintf(text + strlen(text), "(%d)", Argument.Value);
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_PATH:
		sprintf(text + strlen(text), "(%s)", Argument.Value ? "True" : "False");
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_SIZE:
	case DANCE_GROUP_ACTION_TYPE_SET_ANGLE:
		sprintf(text + strlen(text), "(%.2f)", Argument.FloatValue);
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_CAMERA:
		sprintf(text + strlen(text), "((%.1f, %.1f, %.1f), (%.1f, %.1f, %.1f))", Argument.CameraPoints[0][0],
		        Argument.CameraPoints[0][1], Argument.CameraPoints[0][2], Argument.CameraPoints[1][0],
		        Argument.CameraPoints[1][1], Argument.CameraPoints[1][2]);
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_CAMERA_TRAVEL_TIME:
		sprintf(text + strlen(text), "%.1f", Argument.FloatValue);
		break;
	case DANCE_GROUP_ACTION_TYPE_ATTACH_LIGHT_TO_GROUP:
		sprintf(text + strlen(text), "(%d)", Argument.Value);
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_LIGHT_BITMAP:
		sprintf(text + strlen(text), "(%d)", Argument.Value);
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_LIGHT_ON_OR_OFF:
	case DANCE_GROUP_ACTION_TYPE_SET_LIGHT_SYNCHRONISATION_ON_OR_OFF:
		sprintf(text + strlen(text), Argument.Value ? "true" : "false");
		break;
	case DANCE_GROUP_ACTION_TYPE_REMOVE_PATH:
	case DANCE_GROUP_ACTION_TYPE_WAIT_FOR_SIGNAL:
	case DANCE_GROUP_ACTION_TYPE_SET_STATE:
	case DANCE_GROUP_ACTION_TYPE_SET_STATE_OF_PROPORTION:
	case DANCE_GROUP_ACTION_TYPE_SET_LIVING_TYPE:
	case DANCE_GROUP_ACTION_TYPE_SET_VILLAGER_TYPE:
		sprintf(text + strlen(text), "()");
		break;
	}
	return text;
}

const char* DancerAction::GetArgumentText() const
{
	static char text[256];

	text[0] = '\0';
	switch (Kind)
	{
	case DANCE_GROUP_MOVEMENT_KIND_ROTATE_DANCERS:
	case DANCE_GROUP_MOVEMENT_KIND_ROTATE_SHAPE:
	case DANCE_GROUP_MOVEMENT_KIND_CHANGE_SIZE:
	case DANCE_GROUP_MOVEMENT_KIND_FACE_DIRECTION:
	case DANCE_GROUP_MOVEMENT_KIND_CREATURE_FACE_DIRECTION:
	case DANCE_GROUP_MOVEMENT_KIND_CREATURE_POINT:
		sprintf(text, "%.2f", Param1.Value);
		break;
	case DANCE_GROUP_MOVEMENT_KIND_MOVE_TO_POS:
		sprintf(text, "%.2f, %.2f", Pos.x, Pos.z);
		break;
	}
	return text;
}

bool32_t DanceKeyAction::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		file.WriteSafe(Groups);
		WRITE_IT(file, Type);
		WRITE_IT(file, Argument);
		return true;
	}
	return false;
}

bool32_t DanceKeyAction::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadSafe(Groups);
		file.ReadIt(Type);
		file.ReadIt(Argument);
		return true;
	}
	return false;
}

DanceKeyFrame::DanceKeyFrame(int time, LHDynamicStack<unsigned long>& groups, DANCE_GROUP_ACTION_TYPE action_type,
                             const DanceGroupActionArgument& arguments)
{
	Time = (float)time;
	AddAction(groups, action_type, arguments);
	EditFlags = 0;
}

void DanceKeyFrame::ToBeDeleted(int delete_now)
{
	Actions.ToBeDeletedAll();
	GameThing::ToBeDeleted(delete_now);
}

bool32_t DanceKeyFrame::IsTimeEqualTo(float time)
{
	int32_t ticksPerHalfSecond = GGameInfo::Info.ConvertRealWorldSecondsToGameTicks(1.0f) / DANCE_KEY_FRAMES_PER_SECOND;
	return (int32_t)Time / ticksPerHalfSecond == (int32_t)time / ticksPerHalfSecond;
}

bool32_t DanceKeyFrame::GroupList1SubsumesGroupList2(LHDynamicStack<unsigned long>& group_list1,
                                                     LHDynamicStack<unsigned long>& group_list2)
{
	for (uint32_t i = 0; i < group_list2.GetSize(); i++)
	{
		if (!IsGroupInGroupList(group_list2.GetNthMember(i), group_list1))
		{
			return false;
		}
	}
	return true;
}

bool32_t DanceKeyFrame::IsGroupInGroupList(unsigned long group, LHDynamicStack<unsigned long>& group_list)
{
	for (uint32_t i = 0; i < group_list.GetSize(); i++)
	{
		if (group_list.GetNthMember(i) == group)
		{
			return true;
		}
	}
	return false;
}

void DanceKeyFrame::RemoveActionsWithSubsumedGroupLists(unsigned long index, DANCE_GROUP_ACTION_TYPE action_type,
                                                        LHDynamicStack<unsigned long>& groups)
{
	for (uint32_t i = index + 1; i < Actions.count; i++)
	{
		if (Actions.GetAtPosition(i)->Type == action_type &&
		    GroupList1SubsumesGroupList2(groups, Actions.GetAtPosition(i)->Groups))
		{
			Actions.Remove(Actions.GetAtPosition(i));
			i--;
		}
	}
}

void DanceKeyFrame::AddAction(LHDynamicStack<unsigned long>& groups, DANCE_GROUP_ACTION_TYPE action_type,
                              const DanceGroupActionArgument& arguments)
{
	for (uint32_t i = 0; i < Actions.count; i++)
	{
		if (Actions.GetAtPosition(i)->Type != action_type)
		{
			continue;
		}
		if (GroupList1SubsumesGroupList2(groups, Actions.GetAtPosition(i)->Groups))
		{
			for (uint32_t j = 0; j < groups.GetSize(); j++)
			{
				if (!IsGroupInGroupList(groups.GetNthMember(j), Actions.GetAtPosition(i)->Groups))
				{
					Actions.GetAtPosition(i)->Groups.Push(groups.GetNthMember(j));
				}
			}
			Actions.GetAtPosition(i)->Argument = arguments;
			RemoveActionsWithSubsumedGroupLists(i, action_type, groups);
			return;
		}
		if (GroupList1SubsumesGroupList2(Actions.GetAtPosition(i)->Groups, groups))
		{
			LHStack<unsigned long, DANCE_KEY_FRAME_MAX_REMOVED_GROUPS> removedGroups;
			uint32_t                                                   numRemovedGroups = 0;
			while (Actions.GetAtPosition(i)->Groups.GetSize() > 0)
			{
				removedGroups[numRemovedGroups] = Actions.GetAtPosition(i)->Groups.Pop();
				numRemovedGroups++;
			}
			for (uint32_t j = 0; j < numRemovedGroups; j++)
			{
				if (!IsGroupInGroupList(removedGroups[j], groups))
				{
					Actions.GetAtPosition(i)->Groups.Push(removedGroups[j]);
				}
			}
			break;
		}
	}
	Actions.AddToLast(NEW(278) DanceKeyAction(groups, action_type, arguments));
}

void GroupBehaviour::DumpKeyFrames()
{
	for (LHOrderedLinkedListIterator<DanceKeyFrame> keyFrame(KeyFrames); keyFrame.MoreToDo(); keyFrame++)
	{
		for (LHLinkedNode<DanceKeyAction*>* action = keyFrame.Get()->Actions.GetStart(); action != NULL;
		     action = action->next.Get())
		{
			for (LHDynamicStackNode<unsigned long>* group = action->payload->Groups.head; group != NULL;
			     group = group->next)
			{
			}
		}
	}
}

bool32_t DanceKeyFrame::Save(GameOSFile& file)
{
	if (GameThing::Save(file))
	{
		WRITE_IT(file, Time);
		file.WriteSafe(Actions);
		WRITE_IT(file, EditFlags);
		return true;
	}
	return false;
}

bool32_t DanceKeyFrame::Load(GameOSFile& file)
{
	if (GameThing::Load(file))
	{
		file.ReadIt(Time);
		file.ReadSafe(Actions);
		file.ReadIt(EditFlags);
		return true;
	}
	return false;
}
