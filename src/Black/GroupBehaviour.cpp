#include "MapCellConstants.h"
#include "GameTimeConstants.h"
#include "GroupBehaviour.h"

#include "ColourConstants.h" /* For White */
#include "CreatureAttitudeConstants.h"

#include <Lionhead/LHLib/ver5.0/LHDynamicStack.h>       /* For class LHDynamicStack */
#include <Lionhead/LHLib/ver5.0/LHLinkedListIterator.h> /* For class LHLinkedListIterator */

#include "CameraModeDance.h" /* For class CameraModeDance */
#include "Dance.h"           /* For class Dance */
#include "DanceKey.h"        /* For class DanceKeyFrame, class DanceKeyAction */
#include "DanceLight.h"      /* For class DanceLight */
#include "Game3DObject.h"    /* For class Game3DObject */
#include "Game.h"            /* For class GGame */
#include "GameInfo.h"        /* For class GGameInfo */
#include "GameOSFile.h"      /* For class GameOSFile */
#include "Landscape.h"       /* For class GLandscape */
#include "Living.h"          /* For class Living */
#include "Rand.h"            /* For class GRand */
#include "Serialise.h"       /* For class Archive */
#include "Utils.h"           /* For class GUtils */
#include "Villager.h"        /* For class Villager */
#include "VillagerInfo.h"    /* For class GVillagerInfo */
#include "MapCoordsMeters.h" /* For MapCoords::MetersX */

#define GROUP_BEHAVIOUR_SECONDS_PER_MINUTE 60
#define GROUP_BEHAVIOUR_PERCENT            100

#define GROUP_BEHAVIOUR_DANCE_FILE_VERSION_NAMES       1
#define GROUP_BEHAVIOUR_DANCE_FILE_VERSION_GROUP_ANGLE 2

static unsigned long DanceFileVersion = 0;

// BW1W120 inlined BW1M119 011022e0
DancePos operator*(const DancePos& pos, float scale);

inline DancePos operator*(const DancePos& pos, float scale)
{
	DancePos result = pos;
	result.x *= scale;
	result.z *= scale;
	return result;
}

inline float DanceGroup::GetSize()
{
	return Size;
}

inline DancePos& DanceGroup::GetPos()
{
	return Pos;
}

inline float DanceGroup::GetAngle()
{
	return Angle;
}

GroupBehaviour::GroupBehaviour()
{
	Pos.Clear();
	Speed = LastSpeed = 1.0f;
	Unused2 = 0;
	Unused1 = 0;
	Unused3 = 0;
	Time = 0.0f;
	NumGroups = 0;
	EditorValue2 = 0;
	NumDancers = 0;
	ProportionCounter = 0;
	GroupAngle = 0.0f;
	UseDanceCamera = false;
	DanceCameraDisabled = false;
	DanceCameraCreated = false;
	MarkedForDeletion = false;
	CameraNearTurns = 0;
	EditorValue = GROUP_BEHAVIOUR_DEFAULT_EDITOR_VALUE;
	Denominator = GROUP_BEHAVIOUR_DEFAULT_DENOMINATOR;
	Length = GROUP_BEHAVIOUR_DEFAULT_LENGTH;
	CameraTravelTime = GROUP_BEHAVIOUR_DEFAULT_CAMERA_TRAVEL_TIME;
	for (int i = 0; i < GROUP_BEHAVIOUR_MAX_LIGHTS; i++)
	{
		Lights[i] = NULL;
	}
}

GroupBehaviour::~GroupBehaviour()
{
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
	while (!PathInfo.Paths.empty())
	{
		DancePath* path = PathInfo.Paths.back();
		if (path != NULL)
		{
			delete path;
		}
		PathInfo.Paths.pop_back();
	}
#endif
}

inline void GroupBehaviour::DeleteLights()
{
	for (int i = 0; i < GROUP_BEHAVIOUR_MAX_LIGHTS; i++)
	{
		if (Lights[i] != NULL)
		{
			delete Lights[i];
		}
	}
}

void GroupBehaviour::ToBeDeleted(bool32_t delete_now)
{
	KeyFrames.ToBeDeletedAll();
	MarkedForDeletion = true;
	DeleteLights();
	DanceGroups.ToBeDeletedAll();
	DanceMembers.ToBeDeletedAll();
	FixedGroups.RemoveAll();
	ProportionGroups.RemoveAll();
	GameThingWithPos::ToBeDeleted(delete_now);
}

static inline OrderedNode<DanceKeyFrame>* FindKeyFrameNode(LHOrderedLinkedList<DanceKeyFrame>& key_frames,
                                                           bool32_t (DanceKeyFrame::*test)(float), float argument)
{
	for (OrderedNode<DanceKeyFrame>* node = key_frames.GetHead(); node != NULL; node = node->next)
	{
		if ((node->data->*test)(argument))
		{
			return node;
		}
	}
	return NULL;
}

void GroupBehaviour::Process()
{
	OrderedNode<DanceKeyFrame>* node = FindKeyFrameNode(KeyFrames, &DanceKeyFrame::IsTimeEqualTo, Time);
	if (node != NULL)
	{
		UpdateGroupsFromKeyFrame(node->data);
	}
	ProcessGroups();
	for (int i = 0; i < GROUP_BEHAVIOUR_MAX_LIGHTS; i++)
	{
		if (Lights[i] != NULL)
		{
			Lights[i]->Process();
		}
	}
	Time += 1.0f;
	if ((uint32_t)Time >= GameInfo.ConvertRealWorldSecondsToGameTicks(1.0f) / DANCE_KEY_FRAMES_PER_SECOND * Length *
	                          GROUP_BEHAVIOUR_SECONDS_PER_MINUTE * DANCE_KEY_FRAMES_PER_SECOND)
	{
		Time = 0.0f;
	}
}

void GroupBehaviour::ProcessGroups()
{
	for (LHLinkedNode<DanceGroup*>* node = DanceGroups.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->Process();
	}
}

void GroupBehaviour::UpdateGroupsFromKeyFrame(DanceKeyFrame* key_frame)
{
	for (uint32_t i = 0; i < key_frame->Actions.count; i++)
	{
		UpdateGroupsBasedOnAction(key_frame->Actions.GetAtPosition(i));
	}
}

void GroupBehaviour::UpdateGroupsBasedOnAction(DanceKeyAction* action)
{
	for (uint32_t i = 0; i < action->Groups.GetSize(); i++)
	{
		uint32_t group = action->Groups.GetNthMember(i);
		if (group >= DanceGroups.count)
		{
			DanceGroup* danceGroup = NEW(130) DanceGroup();
			danceGroup->behaviour = this;
			Dance* dance = dynamic_cast<Dance*>(this);
			if (dance != NULL)
			{
				danceGroup->Dancer = dance;
			}
			danceGroup->Index = group;
			DanceGroups.AddToLast(danceGroup);
		}
		UpdateGroupBasedOnAction(DanceGroups.GetAtPosition(group), action->Type, action->Argument,
		                         action->Groups.GetNthMember(i));
	}
}

void GroupBehaviour::UpdateGroupBasedOnAction(DanceGroup* dance_group, DANCE_GROUP_ACTION_TYPE action_type,
                                              const DanceGroupActionArgument& argument, unsigned long light)
{
	switch (action_type)
	{
	case DANCE_GROUP_ACTION_TYPE_SET_SHAPE:
		dance_group->Shape = (DANCE_SHAPE)argument.Value;
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_POS:
		dance_group->Pos.x = argument.FloatValue;
		dance_group->Pos.z = argument.FloatValue2;
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_SIZE:
		dance_group->Size = argument.FloatValue;
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_ACTION:
		UpdateGroupBasedOnDancerAction(*dance_group, argument.Action, Time);
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_ANGLE:
		dance_group->Angle = argument.FloatValue;
		break;
	case DANCE_GROUP_ACTION_TYPE_SHOW_GROUP:
		dance_group->Hidden = false;
		break;
	case DANCE_GROUP_ACTION_TYPE_HIDE_GROUP:
		dance_group->Hidden = true;
		break;
	case DANCE_GROUP_ACTION_TYPE_ADD_PATH:
		if (dance_group->Parent != DanceGroups.GetAtPosition(argument.Value))
		{
			dance_group->Parent = DanceGroups.GetAtPosition(argument.Value);
			dance_group->IndexInParent = DanceGroups.GetAtPosition(argument.Value)->ChildGroups.Size();
			DanceGroups.GetAtPosition(argument.Value)->ChildGroups.Push(dance_group->Index);
		}
		break;
	case DANCE_GROUP_ACTION_TYPE_REMOVE_PATH:
		if (dance_group->Parent != NULL)
		{
			dance_group->Parent->ChildGroups.Remove(dance_group->Index);
			dance_group->Parent->ReassignChildGroupIndices();
			dance_group->Parent = NULL;
		}
		break;
	case DANCE_GROUP_ACTION_TYPE_PROPORTION:
		if (!dance_group->IsPath)
		{
			dance_group->Proportion.Fixed = argument.Value;
			if (dance_group->Proportion.Fixed)
			{
				dance_group->Proportion.Value = argument.Value2;
				if (ProportionGroups.IsThisInList(dance_group))
				{
					ProportionGroups.Remove(dance_group);
				}
				if (!FixedGroups.IsThisInList(dance_group))
				{
					FixedGroups.AddToLast(dance_group);
				}
			}
			else
			{
				dance_group->Proportion.Value = argument.Value2;
				if (FixedGroups.IsThisInList(dance_group))
				{
					FixedGroups.Remove(dance_group);
				}
				if (!ProportionGroups.IsThisInList(dance_group))
				{
					ProportionGroups.AddToLast(dance_group);
				}
				UpdateNumeratorsAndDenominator();
			}
		}
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_PATH:
		dance_group->IsPath = argument.Value;
		break;
	case DANCE_GROUP_ACTION_TYPE_CHANGE_GROUP: {
		unsigned long index = dance_group->Index;
		unsigned long group = argument.Value;
		unsigned long numMoved =
			DanceGroups.GetAtPosition(index)->Dancers.count * argument.Value2 / GROUP_BEHAVIOUR_PERCENT;
		for (unsigned long i = 0; i < numMoved; i++)
		{
			Living* living = DanceGroups.GetAtPosition(index)->Dancers.GetHead();
			DanceGroups.GetAtPosition(index)->Dancers.Remove(living);
			living->dance_group = NULL;
			living->AddToDanceGroup(DanceGroups.GetAtPosition(group));
		}
		break;
	}
	case DANCE_GROUP_ACTION_TYPE_WAIT_FOR_SIGNAL:
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_STATE: {
		for (LHLinkedListIterator<Living*> it(dance_group->Dancers); it.MoreToDo(); it++)
		{
			it.Get()->SetTopState(argument.Value);
		}
		break;
	}
	case DANCE_GROUP_ACTION_TYPE_SET_STATE_OF_PROPORTION: {
		for (LHLinkedListIterator<Living*> it(dance_group->Dancers); it.MoreToDo(); it++)
		{
			Living* living = it.Get();
			if (GAME_RAND(260, GROUP_BEHAVIOUR_PERCENT) < argument.Value2)
			{
				living->SetTopState(argument.Value);
			}
		}
		break;
	}
	case DANCE_GROUP_ACTION_TYPE_SET_LIVING_TYPE:
		dance_group->LivingType = (DANCE_TYPE)argument.Value;
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_VILLAGER_TYPE:
		dance_group->VillagerType = (DANCE_GROUP_VILLAGER_TYPE)argument.Value;
		break;
	case DANCE_GROUP_ACTION_TYPE_OFFSET_ANGLE: {
		uint32_t numDancers = DanceGroups.GetAtPosition(argument.Value)->Dancers.count;
		if (numDancers > 0)
		{
			dance_group->Angle = GAME_ANGLE_FULL_TURN / (numDancers * 2);
		}
		else
		{
			dance_group->Angle = 0.0f;
		}
		break;
	}
	case DANCE_GROUP_ACTION_TYPE_SET_CAMERA:
		if (!DanceCameraDisabled && UseDanceCamera)
		{
			if (GGame::g_game->GetCamera() != NULL)
			{
				if (!DanceCameraCreated)
				{
					CameraModeDance::Create(GGame::g_game->GetCamera(), this);
					DanceCameraCreated = true;
				}
				LHPoint point;
				GLandscape::ConvertMapCoordToLandscapePoint(Pos, point);
			}
		}
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_CAMERA_TRAVEL_TIME:
		CameraTravelTime = argument.FloatValue;
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_LIGHT_ON_OR_OFF:
		if (NumDancers > 0)
		{
			if (argument.Value)
			{
				if (Lights[light] == NULL)
				{
					Lights[light] = NEW(315) DanceLight(this);
				}
				Lights[light]->On = argument.Value;
			}
			else
			{
				if (Lights[light] != NULL)
				{
					delete Lights[light];
					Lights[light] = NULL;
				}
			}
		}
		break;
	case DANCE_GROUP_ACTION_TYPE_ATTACH_LIGHT_TO_GROUP:
		if (NumDancers > 0)
		{
			if (Lights[light] == NULL)
			{
				Lights[light] = NEW(334) DanceLight(this);
			}
			Lights[light]->Group = argument.Value;
			if (Lights[light]->IndexInGroup == DANCE_LIGHT_NOT_ATTACHED)
			{
				Lights[light]->IndexInGroup = DanceGroups.GetAtPosition(argument.Value)->NumLights++;
			}
		}
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_LIGHT_BITMAP:
		if (NumDancers > 0)
		{
			if (Lights[light] == NULL)
			{
				Lights[light] = NEW(348) DanceLight(this);
			}
			Lights[light]->Bitmap = (DANCE_LIGHT_BITMAP)argument.Value;
		}
		break;
	case DANCE_GROUP_ACTION_TYPE_SET_LIGHT_SYNCHRONISATION_ON_OR_OFF:
		if (NumDancers > 0)
		{
			if (Lights[light] == NULL)
			{
				Lights[light] = NEW(358) DanceLight(this);
			}
			Lights[light]->Synchronised = argument.Value;
		}
		break;
	}
}

void GroupBehaviour::UpdateGroupBasedOnDancerAction(DanceGroup& dance_group, const DancerAction& action, long time)
{
	dance_group.Action = action;
	float speed = (float)(action.EndTime - time) > 0 ? Speed / (float)(action.EndTime - time) : 0.0f;
	switch (dance_group.Action.Kind)
	{
	case DANCE_GROUP_MOVEMENT_KIND_ROTATE_DANCERS:
		if (action.EndTime > time)
		{
			dance_group.Change.DancerRotation = DANCE_DANCER_ANGLE_FULL_TURN * speed;
		}
		break;
	case DANCE_GROUP_MOVEMENT_KIND_ROTATE_SHAPE:
		if (action.EndTime > time)
		{
			float turn;
			if (action.Param1.Direction == true)
			{
				if (dance_group.GetAngle() < action.Param2)
					turn = action.Param2 - dance_group.GetAngle();
				else
					turn = action.Param2 + (DANCE_SHAPE_ANGLE_FULL_TURN - dance_group.GetAngle());
			}
			else
			{
				if (dance_group.GetAngle() > action.Param2)
					turn = action.Param2 - dance_group.GetAngle();
				else
					turn = action.Param2 + (DANCE_SHAPE_ANGLE_FULL_TURN - dance_group.GetAngle());
			}
			dance_group.Change.ShapeRotation = turn * speed;
		}
		break;
	case DANCE_GROUP_MOVEMENT_KIND_CHANGE_SIZE:
		if (action.EndTime > time)
		{
			dance_group.Change.Size = (action.Param1.Value - dance_group.GetSize()) * speed;
		}
		break;
	case DANCE_GROUP_MOVEMENT_KIND_MOVE_TO_POS:
		if (action.EndTime > time)
		{
			DancePos target = action.Pos;
			dance_group.Change.Move = target * speed;
		}
		break;
	}
	for (LHLinkedNode<Living*>* node = dance_group.Dancers.GetStart(); node != NULL; node = node->next.Get())
	{
		Living* living = node->payload;
		if (!living->IsCreature())
		{
			living->SetAnim(true);
			if (living->Game3dObject->GetCurrentAnim() != NULL && living->IsReadyForNewAnimation(1))
			{
				living->Game3dObject->SetCurrentCycleTime(0);
				living->action.TurnsSinceStateChange = 0;
			}
		}
	}
}

void GroupBehaviour::UpdateNumeratorsAndDenominator()
{
	uint32_t                   maxProportion = 0;
	LHLinkedNode<DanceGroup*>* node;
	for (node = ProportionGroups.GetStart(); node != NULL; node = node->next.Get())
	{
		maxProportion = max(node->payload->Proportion.Value, maxProportion);
	}
	for (uint32_t divisor = maxProportion; divisor >= 1; divisor--)
	{
		bool32_t dividesAll = true;
		for (node = ProportionGroups.GetStart(); node != NULL; node = node->next.Get())
		{
			if (node->payload->Proportion.Value % divisor != 0)
			{
				dividesAll = false;
			}
		}
		if (dividesAll)
		{
			for (node = ProportionGroups.GetStart(); node != NULL; node = node->next.Get())
			{
				node->payload->Proportion.Numerator = node->payload->Proportion.Value / divisor;
			}
			Denominator = GROUP_BEHAVIOUR_DEFAULT_DENOMINATOR / divisor;
			return;
		}
	}
}

static inline DanceKeyFrame* FindKeyFrame(LHOrderedLinkedList<DanceKeyFrame>& key_frames,
                                          bool32_t (DanceKeyFrame::*test)(float), float argument)
{
	for (OrderedNode<DanceKeyFrame>* node = key_frames.GetHead(); node != NULL; node = node->next)
	{
		if ((node->data->*test)(argument))
		{
			return node->data;
		}
	}
	return NULL;
}

void GroupBehaviour::IncrementEditFlags(float time)
{
	DanceKeyFrame* keyFrame = FindKeyFrame(KeyFrames, &DanceKeyFrame::IsTimeEqualTo, time);
	keyFrame->EditFlags++;
}

void GroupBehaviour::AddAction(float time, unsigned long group, DANCE_GROUP_ACTION_TYPE action_type,
                               const DanceGroupActionArgument& argument)
{
	LHDynamicStack<unsigned long> groups;
	groups.Push(group);
	AddAction(time, groups, action_type, argument);
}

DanceKeyFrame* GroupBehaviour::AddAction(float time, LHDynamicStack<unsigned long>& groups,
                                         DANCE_GROUP_ACTION_TYPE action_type, const DanceGroupActionArgument& argument)
{
	DanceKeyFrame* keyFrame = FindKeyFrame(KeyFrames, &DanceKeyFrame::IsTimeEqualTo, time);
	if (keyFrame != NULL)
	{
		keyFrame->AddAction(groups, action_type, argument);
		return keyFrame;
	}
	keyFrame = NEW(527) DanceKeyFrame((int)time, groups, action_type, argument);
	KeyFrames.Insert(keyFrame);
	return keyFrame;
}

bool32_t GroupBehaviour::FindDanceGroup(Living* living)
{
	uint32_t  numerator = 0;
	uint32_t  villagerType = DANCE_GROUP_VILLAGER_TYPE_ANY;
	Villager* villager = dynamic_cast<Villager*>(living);
	if (villager != NULL)
	{
		villagerType =
			villager->GetInfo()->sex == SEX_MALE ? DANCE_GROUP_VILLAGER_TYPE_MALE : DANCE_GROUP_VILLAGER_TYPE_FEMALE;
	}
	LHLinkedNode<DanceGroup*>* node;
	for (node = FixedGroups.GetStart(); node != NULL; node = node->next.Get())
	{
		DanceGroup* group = node->payload;
		DANCE_TYPE  danceType = group->LivingType;
		if (danceType == living->DanceType() && group->NumDancersAssigned < group->Proportion.Value &&
		    (group->VillagerType & villagerType))
		{
			living->AddToDanceGroup(group);
			group->NumDancersAssigned++;
			NumDancers++;
			return true;
		}
	}
	for (node = ProportionGroups.GetStart(); node != NULL; node = node->next.Get())
	{
		DanceGroup* group = node->payload;
		numerator += group->Proportion.Numerator;
		DANCE_TYPE danceType = group->LivingType;
		if (danceType == living->DanceType() && ProportionCounter < numerator && (group->VillagerType & villagerType))
		{
			ProportionCounter++;
			if (ProportionCounter >= Denominator)
			{
				ProportionCounter = 0;
			}
			living->AddToDanceGroup(group);
			NumDancers++;
			return true;
		}
	}
	return false;
}

void GroupBehaviour::SaveDance(const char* file_name)
{
	Archive archive(file_name, LH_FILE_NEW, ARCHIVE_DIRECTION_SAVE);
	archive << (unsigned long)GROUP_BEHAVIOUR_DANCE_FILE_VERSION;
	archive << (unsigned long)KeyFrames.GetSize();
	for (OrderedNode<DanceKeyFrame>* node = KeyFrames.GetHead(); node != NULL; node = node->next)
	{
		archive << node->GetData()->Time;
		archive << (unsigned long)node->GetData()->EditFlags;
		archive << (unsigned long)node->GetData()->Actions.count;
		for (long i = 0; i < node->GetData()->Actions.count; i++)
		{
			archive << (unsigned long)node->GetData()->Actions.GetAtPosition(i)->Groups.GetSize();
			for (uint32_t j = 0; j < node->GetData()->Actions.GetAtPosition(i)->Groups.GetSize(); j++)
			{
				archive << node->GetData()->Actions.GetAtPosition(i)->Groups.GetNthMember(j);
			}
			archive << node->GetData()->Actions.GetAtPosition(i)->Type;
			for (uint32_t k = 0; k < sizeof(DanceGroupActionArgument); k++)
			{
				archive << ((uint8_t*)&node->GetData()->Actions.GetAtPosition(i)->Argument)[k];
			}
		}
	}
	archive << Time;
	archive << (unsigned long)NumGroups;
	archive << (unsigned long)EditorValue;
	archive << (unsigned long)EditorValue2;
	archive << (unsigned long)Length;
	archive << GroupAngle;
	for (long group = 0; group < NumGroups; group++)
	{
		uint32_t nameLength = strlen(DanceGroups.GetAtPosition(group)->Name);
		archive << (unsigned long)nameLength;
		for (uint32_t c = 0; c < nameLength; c++)
		{
			archive << DanceGroups.GetAtPosition(group)->Name[c];
		}
	}
}

static inline void RemoveKeyFrames(LHOrderedLinkedList<DanceKeyFrame>& key_frames,
                                   bool32_t (DanceKeyFrame::*test)(long), long argument)
{
	OrderedNode<DanceKeyFrame>* previous = NULL;
	OrderedNode<DanceKeyFrame>* next;
	for (OrderedNode<DanceKeyFrame>* node = key_frames.GetHead(); node != NULL; node = next)
	{
		next = node->next;
		if ((node->data->*test)(argument))
		{
			if (previous == NULL)
			{
				key_frames.head = key_frames.head->next;
			}
			else
			{
				previous->next = node->next;
			}
			delete node;
			key_frames.count--;
		}
		else
		{
			previous = node;
		}
	}
}

void GroupBehaviour::LoadDance(const char* file_name)
{
	Archive archive(file_name, LH_FILE_READ_ONLY, ARCHIVE_DIRECTION_LOAD);
	if (!archive.IsOpen())
	{
		return;
	}
	OrderedNode<DanceKeyFrame>* node;
	for (node = KeyFrames.GetHead(); node != NULL; node = node->next)
	{
		delete node->data;
	}
	while (KeyFrames.GetSize() > 0)
	{
		RemoveKeyFrames(KeyFrames, &DanceKeyFrame::ConstantTrueFunction, 0);
	}
	archive >> DanceFileVersion;
	uint32_t numKeyFrames;
	archive >> numKeyFrames;
	for (uint32_t i = 0; i < numKeyFrames; i++)
	{
		DanceKeyFrame* keyFrame = NEW(680) DanceKeyFrame();
		archive >> keyFrame->Time;
		archive >> keyFrame->EditFlags;
		uint32_t numActions;
		archive >> numActions;
		for (uint32_t j = 0; j < numActions; j++)
		{
			DanceKeyAction* action = NEW(690) DanceKeyAction();
			uint32_t        numGroups;
			archive >> numGroups;
			for (uint32_t k = 0; k < numGroups; k++)
			{
				unsigned long group;
				archive >> group;
				action->Groups.Push(group);
			}
			archive >> (unsigned long&)action->Type;
			for (uint32_t b = 0; b < sizeof(DanceGroupActionArgument); b++)
			{
				archive >> ((uint8_t*)&action->Argument)[b];
			}
			keyFrame->Actions.AddToLast(action);
		}
		KeyFrames.Insert(keyFrame);
	}
	archive >> Time;
	archive >> NumGroups;
	archive >> EditorValue;
	archive >> EditorValue2;
	archive >> Length;
	if (DanceFileVersion >= GROUP_BEHAVIOUR_DANCE_FILE_VERSION_GROUP_ANGLE)
	{
		archive >> GroupAngle;
	}
	for (uint32_t group = 0; group < NumGroups; group++)
	{
		while (group >= DanceGroups.count)
		{
			DanceGroup* danceGroup = NEW(732) DanceGroup();
			danceGroup->behaviour = this;
			Dance* dance = dynamic_cast<Dance*>(this);
			if (dance != NULL)
			{
				danceGroup->Dancer = dance;
			}
			danceGroup->Index = DanceGroups.count;
			DanceGroups.AddToLast(danceGroup);
		}
		DanceGroups.GetAtPosition(group)->Initialise();
	}
	for (node = KeyFrames.GetHead(); node != NULL; node = node->next)
	{
		if (node->data->Time <= Time)
		{
			UpdateGroupsFromKeyFrame(node->data);
		}
		else
		{
			break;
		}
	}
	UpdateNumeratorsAndDenominator();
	if (DanceFileVersion >= GROUP_BEHAVIOUR_DANCE_FILE_VERSION_NAMES)
	{
		for (uint32_t group = 0; group < NumGroups; group++)
		{
			uint32_t nameLength;
			archive >> nameLength;
			uint32_t c;
			for (c = 0; c < nameLength; c++)
			{
				archive >> DanceGroups.GetAtPosition(group)->Name[c];
			}
			DanceGroups.GetAtPosition(group)->Name[c] = '\0';
		}
	}
}

#ifndef VERSION_BW1W100
void GroupBehaviour::ReassignDancers()
{
	ProportionCounter = 0;
	UpdateNumeratorsAndDenominator();
	LHLinkedNode<Living*>* node;
	for (node = DanceMembers.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->RemoveFromDance(true);
	}
	for (node = DanceMembers.GetStart(); node != NULL; node = node->next.Get())
	{
		FindDanceGroup(node->payload);
	}
}
#endif

Living* GroupBehaviour::GetFirstDancer()
{
	if (DanceGroups.GetAtPosition(0)->Dancers.count > 0)
	{
		return DanceGroups.GetAtPosition(0)->Dancers.GetHead();
	}
	return NULL;
}

void GroupBehaviour::CalculateDancePosition(const MapCoords& centre, MapCoords* pos, DanceGroup* dance_group,
                                            unsigned long index)
{
	MapCoords offset;
	uint32_t  numPositions;
	if (dance_group->IsPath)
	{
		numPositions = dance_group->NumLights;
	}
	else if (dance_group->Proportion.Fixed)
	{
		numPositions = dance_group->Proportion.Value;
		numPositions = max(dance_group->Dancers.count, numPositions);
	}
	else
	{
		numPositions = dance_group->Dancers.count;
	}
	*pos = centre;
	float angle = (float)index * DANCE_DANCER_ANGLE_FULL_TURN / numPositions + dance_group->DancerAngle;
	if (angle >= DANCE_DANCER_ANGLE_FULL_TURN)
	{
		angle -= DANCE_DANCER_ANGLE_FULL_TURN;
	}
	DancePos shapePos = dance_group->InterpolatedShapePosition(dance_group->Shape, angle);
	offset.SetMetersX(dance_group->GetSize() * GUtils::ShapePosToMeters(shapePos.x) + dance_group->GetPos().x);
	offset.SetMetersZ(dance_group->GetSize() * GUtils::ShapePosToMeters(shapePos.z) + dance_group->GetPos().z);
	DanceGroup* child = dance_group;
	for (DanceGroup* parent = dance_group->Parent; parent != NULL; parent = parent->Parent)
	{
		float parentAngle =
			(float)child->IndexInParent * DANCE_DANCER_ANGLE_FULL_TURN / (uint8_t)parent->ChildGroups.Size() +
			parent->DancerAngle;
		if (parentAngle >= DANCE_DANCER_ANGLE_FULL_TURN)
		{
			parentAngle -= DANCE_DANCER_ANGLE_FULL_TURN;
		}
		DancePos parentPos = parent->InterpolatedShapePosition(parent->Shape, parentAngle);
		float    x = parent->GetSize() * GUtils::ShapePosToMeters(parentPos.x) + parent->GetPos().x;
		offset.SetMetersX(offset.MetersX() + x);
		float z = parent->GetSize() * GUtils::ShapePosToMeters(parentPos.z) + parent->GetPos().z;
		offset.SetMetersZ(offset.MetersZ() + z);
		child = parent;
	}
	DanceGroup::RotateMapCoordsByAngle(&offset, dance_group->behaviour->GetAngle());
	float offsetX = offset.MetersX();
	pos->SetMetersX(offsetX + pos->MetersX());
	float offsetZ = offset.MetersZ();
	pos->SetMetersZ(offsetZ + pos->MetersZ());
	GUtils::GetDistanceInMetres(centre, *pos);
}

Living* GroupBehaviour::FindFirstDanceMember(GameThingWithPos* exclude)
{
	for (uint32_t i = 0; i < NumGroups; i++)
	{
		for (LHLinkedNode<Living*>* node = DanceGroups.GetAtPosition(i)->Dancers.GetStart(); node != NULL;
		     node = node->next.Get())
		{
			if (node->payload != exclude)
			{
				return node->payload;
			}
		}
	}
	return NULL;
}

bool32_t GroupBehaviour::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WriteIt(Time);
		file.WriteIt(Unused1);
		file.WriteIt(Unused2);
		file.WriteIt(Unused3);
		file.WriteSafe(KeyFrames);
		file.WriteIt(NumGroups);
		file.WriteIt(EditorValue);
		file.WriteIt(EditorValue2);
		file.WriteIt(Length);
		file.WriteSafe(DanceGroups);
		file.WriteSafe(FixedGroups);
		file.WriteSafe(ProportionGroups);
		file.WriteIt(NumDancers);
		file.WriteIt(ProportionCounter);
		file.WriteIt(Denominator);
		file.WriteIt(Speed);
		file.WriteIt(LastSpeed);
		file.WriteSafe(DanceMembers);
		file.WriteIt(GroupAngle);
		file.WriteIt(UseDanceCamera);
		file.WriteIt(DanceCameraDisabled);
		file.WriteIt(DanceCameraCreated);
		file.WriteIt(MarkedForDeletion);
		file.WriteIt(CameraTravelTime);
		file.WriteIt(CameraNearTurns);
		return true;
	}
	return false;
}

bool32_t GroupBehaviour::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadIt(Time);
		file.ReadIt(Unused1);
		file.ReadIt(Unused2);
		file.ReadIt(Unused3);
		file.ReadSafe(KeyFrames);
		file.ReadIt(NumGroups);
		file.ReadIt(EditorValue);
		file.ReadIt(EditorValue2);
		for (int i = 0; i < GROUP_BEHAVIOUR_MAX_LIGHTS; i++)
		{
			Lights[i] = NULL;
		}
		file.ReadIt(Length);
		file.ReadSafe(DanceGroups);
		file.ReadSafe(FixedGroups);
		file.ReadSafe(ProportionGroups);
		file.ReadIt(NumDancers);
		file.ReadIt(ProportionCounter);
		file.ReadIt(Denominator);
		file.ReadIt(Speed);
		file.ReadIt(LastSpeed);
		file.ReadSafe(DanceMembers);
		file.ReadIt(GroupAngle);
		file.ReadIt(UseDanceCamera);
		file.ReadIt(DanceCameraDisabled);
		file.ReadIt(DanceCameraCreated);
		file.ReadIt(MarkedForDeletion);
		file.ReadIt(CameraTravelTime);
		file.ReadIt(CameraNearTurns);
		return true;
	}
	return false;
}
