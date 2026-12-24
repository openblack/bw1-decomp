#include "TextConversion.h"

#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include "TOMnavigator.h"

const int TOMNavigator::SearchBudget = 10;

TextConversion::TextConversion(wchar_t* text)
{
	int size = (int)wcslen(text) + 2;
	Wide = new wchar_t[size];
	wcscpy(Wide, text);
	Narrow = new char[size];
	int length = WideCharToMultiByte(CP_ACP, 0, text, -1, Narrow, size, NULL, NULL);
	Narrow[length] = 0;
}

TextConversion::TextConversion(char* text)
{
	Narrow = new char[strlen(text) + 2];
	strcpy(Narrow, text);
	int size = MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, text, -1, Wide, 0);
	Wide = new wchar_t[size + 1];
	int length = MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, text, (int)strlen(text), Wide, size);
	Wide[length] = 0;
}

TextConversion::~TextConversion()
{
	if (Narrow != NULL)
	{
		delete Narrow;
	}
	if (Wide != NULL)
	{
		delete Wide;
	}
}

#ifndef VERSION_BW1W100

TOMNavigatorNode TOMNavigatorHeap::Pop()
{
	Count--;
	Swap(0, Count);
	SiftDown(0);
	return Nodes[Count];
}

void TOMNavigatorHeap::Push(TOMNavigatorNode node)
{
	Nodes[Count] = node;
	Count++;
	SiftUp(Count - 1);
}

TOMNavigatorHeap::TOMNavigatorHeap(int capacity)
{
	Count = 0;
	Nodes = NEW(31) TOMNavigatorNode[capacity];
}

TOMNavigatorHeap::~TOMNavigatorHeap()
{
	delete[] Nodes;
}

void TOMNavigatorHeap::Swap(int first, int second)
{
	TOMNavigatorNode node;
	node = Nodes[first];
	Nodes[first] = Nodes[second];
	Nodes[second] = node;
}

void TOMNavigatorHeap::SiftDown(int index)
{
	int child = index * 2 + 1;
	int other = index * 2 + 2;
	if (other < Count)
	{
		if (Nodes[other].Deviation > Nodes[child].Deviation)
		{
			child = other;
		}
		if (Nodes[child].Deviation > Nodes[index].Deviation)
		{
			Swap(child, index);
			SiftDown(child);
		}
	}
	else if (child < Count && Nodes[child].Deviation > Nodes[index].Deviation)
	{
		Swap(child, index);
		SiftDown(child);
	}
}

void TOMNavigatorHeap::SiftUp(int index)
{
	if (index != 0)
	{
		int parent = (index - 1) / 2;
		if (Nodes[parent].Deviation < Nodes[index].Deviation)
		{
			Swap(parent, index);
			SiftUp(parent);
		}
	}
}

TOMNavigatorNode::TOMNavigatorNode(int deviation, int index)
{
	Index = index;
	Deviation = deviation;
}

TOMNavigatorNode::TOMNavigatorNode()
{
	Index = 0;
	Deviation = 0;
}

bool TOMNavigator::IsBlocked(const SubCollideBlockPos& pos, float radius, int mask)
{
	switch (pos.Collide(mask))
	{
	case SUB_COLLIDE_RESULT_FIXED:
	case SUB_COLLIDE_RESULT_WATER:
	case SUB_COLLIDE_RESULT_BLOCKED:
		return true;
	case SUB_COLLIDE_RESULT_CLEAR:
	case SUB_COLLIDE_RESULT_PASSABLE:
		return false;
	}
	return false;
}

bool TOMNavigator::IsWater(const SubCollideBlockPos& pos, float radius, int mask)
{
	switch (pos.Collide(mask))
	{
	case SUB_COLLIDE_RESULT_WATER:
		return true;
	case SUB_COLLIDE_RESULT_FIXED:
	case SUB_COLLIDE_RESULT_CLEAR:
	case SUB_COLLIDE_RESULT_PASSABLE:
	case SUB_COLLIDE_RESULT_BLOCKED:
		return false;
	}
	return false;
}

int TOMNavigator::TracePath(SubCollideBlockPos from, SubCollideBlockPos to, SubCollideBlockPos* path,
                            TOMNavigatorState state, TOMNavigatorState* states, float radius, int mask, int max_length)
{
	SubCollideBlockPos otherPath[TOM_NAVIGATOR_MAX_PATH_LENGTH];
	TOMNavigatorState  otherStates[TOM_NAVIGATOR_MAX_PATH_LENGTH];
	int                length = 0;
	SubCollideBlockPos pos = from;
	SubCollideBlockPos otherPos = from;
	TOMNavigatorState  otherState = state;
	state.field_0x0_3 = false;
	int stepX;
	int stepZ;
	switch (state.Direction)
	{
	case TOM_NAVIGATOR_DIRECTION_POSITIVE_X:
		stepZ = 0;
		stepX = 1;
		break;
	case TOM_NAVIGATOR_DIRECTION_POSITIVE_Z:
		stepZ = 1;
		stepX = 0;
		break;
	case TOM_NAVIGATOR_DIRECTION_NEGATIVE_X:
		stepZ = 0;
		stepX = -1;
		break;
	case TOM_NAVIGATOR_DIRECTION_NEGATIVE_Z:
		stepZ = -1;
		stepX = 0;
		break;
	}
	int                otherStepX;
	int                otherStepZ;
	SubCollideBlockPos hugPos;
	SubCollideBlockPos lineStart = from;
	int                lineX = to.X() - from.X();
	int                lineZ = to.Z() - from.Z();
	int                hugStart = 0;
	int                signX = lineX > 0 ? 1 : -1;
	int                signZ = lineZ > 0 ? 1 : -1;
	SubCollideBlockPos next;
	while ((pos.X() - lineStart.X() != lineX || pos.Z() - lineStart.Z() != lineZ) &&
	       length < TOM_NAVIGATOR_MAX_PATH_LENGTH)
	{
		if (state.Direct)
		{
			path[length] = pos;
			states[length] = state;
			length++;
			bool moveZ = ((pos.X() - lineStart.X()) * lineZ - (pos.Z() - lineStart.Z()) * lineX) * signZ * signX > 0 ||
			             pos.X() == to.X();
			next = pos;
			if (moveZ)
			{
				next.Z() += signZ;
			}
			else
			{
				next.X() += signX;
			}
			if (IsBlocked(next, radius, mask))
			{
				state.Direct = false;
				hugStart = length;
				if (moveZ)
				{
					otherStepX = stepX = signZ;
					otherStepZ = stepZ = 0;
					state.Direction =
						signZ > 0 ? TOM_NAVIGATOR_DIRECTION_POSITIVE_X : TOM_NAVIGATOR_DIRECTION_NEGATIVE_X;
				}
				else
				{
					otherStepZ = stepZ = signX;
					otherStepX = stepX = 0;
					state.Direction =
						signX > 0 ? TOM_NAVIGATOR_DIRECTION_POSITIVE_Z : TOM_NAVIGATOR_DIRECTION_NEGATIVE_Z;
				}
				hugPos = pos;
				state.Distance = abs(to.X() - hugPos.X()) + abs(to.Z() - hugPos.Z());
				otherState = state;
				otherPos = pos;
			}
			else
			{
				pos = next;
			}
		}
		else
		{
			path[length] = pos;
			states[length] = state;
			otherPath[length] = otherPos;
			otherStates[length] = otherState;
			length++;
			next = pos;
			next.Z() += stepZ;
			next.X() -= stepX;
			if (IsBlocked(next, radius, mask))
			{
				state.Previous();
				int step = stepZ;
				stepZ = -stepX;
				stepX = step;
			}
			else
			{
				pos = next;
				state.Next();
				int step = stepX;
				stepX = -stepZ;
				stepZ = step;
			}
			if (abs(pos.X() - to.X()) + abs(pos.Z() - to.Z()) < state.Distance)
			{
				state.Direct = true;
				lineX = to.X() - pos.X();
				lineZ = to.Z() - pos.Z();
				lineStart = pos;
				signX = lineX > 0 ? 1 : -1;
				signZ = lineZ > 0 ? 1 : -1;
			}
			else if (hugStart + TOM_NAVIGATOR_MIN_HUG_LENGTH < length && pos.X() == hugPos.X() && pos.Z() == hugPos.Z())
			{
				return -hugStart;
			}
			next = otherPos;
			next.Z() -= otherStepZ;
			next.X() += otherStepX;
			if (IsBlocked(next, radius, mask))
			{
				otherState.Next();
				int step = otherStepX;
				otherStepX = -otherStepZ;
				otherStepZ = step;
			}
			else
			{
				otherPos = next;
				otherState.Previous();
				int step = otherStepZ;
				otherStepZ = -otherStepX;
				otherStepX = step;
			}
			if (abs(otherPos.X() - to.X()) + abs(otherPos.Z() - to.Z()) < otherState.Distance)
			{
				for (int i = hugStart; i < length; i++)
				{
					path[i] = otherPath[i];
					states[i] = otherStates[i];
				}
				state = otherState;
				state.Direct = true;
				pos = otherPos;
				lineX = to.X() - otherPos.X();
				lineZ = to.Z() - otherPos.Z();
				lineStart = otherPos;
				signX = lineX > 0 ? 1 : -1;
				signZ = lineZ > 0 ? 1 : -1;
			}
			else if (hugStart + TOM_NAVIGATOR_MIN_HUG_LENGTH < length && otherPos.X() == hugPos.X() &&
			         otherPos.Z() == hugPos.Z())
			{
				return -hugStart;
			}
		}
	}
	return length;
}

int GetBlockDistance(SubCollideBlockPos& first, SubCollideBlockPos& second)
{
	return abs(first.X() - second.X()) + abs(first.Z() - second.Z());
}

bool TOMNavigator::Advance(int* budget, float radius, int mask)
{
	if (WaypointCount > 1)
	{
		if (*budget > 0)
		{
			SubCollideBlockPos path[TOM_NAVIGATOR_MAX_PATH_LENGTH];
			TOMNavigatorState  states[TOM_NAVIGATOR_MAX_PATH_LENGTH];
			WaypointCount--;
			int length = TracePath(Waypoints[WaypointCount], Waypoints[WaypointCount - 1], path, State, states, radius,
			                       mask, TOM_NAVIGATOR_MAX_PATH_LENGTH);
			if (length < 0)
			{
				length = -length;
			}
			int last = SimplifyPath(0, length - 1, path, radius, mask);
			RemoveBacktracks(0, length - 1, path, radius, mask);
			State = states[last];
			(*budget)--;
		}
		return true;
	}
	return false;
}

int TOMNavigator::SimplifyPath(int first, int last, SubCollideBlockPos* path, float radius, int mask)
{
	if (first > last)
	{
		return last;
	}
	uint32_t           deviations[TOM_NAVIGATOR_MAX_PATH_LENGTH];
	SubCollideBlockPos end = path[last];
	SubCollideBlockPos start = path[first];
	int                lineX = end.X() - start.X();
	int                lineZ = end.Z() - start.Z();
	SubCollideBlockPos previous = start;
	TOMNavigatorHeap   heap(last - first);
	int                i;
	for (i = first + 1; i < last; i++)
	{
		if (path[i].X() != TOM_NAVIGATOR_REMOVED)
		{
			if (path[i].X() == previous.X() && path[i].Z() == previous.Z())
			{
				path[i].X() = TOM_NAVIGATOR_REMOVED;
				deviations[i] = 0;
			}
			else
			{
				deviations[i] = abs((path[i].X() - end.X()) * lineZ - (path[i].Z() - end.Z()) * lineX);
				previous = path[i];
				heap.Push(TOMNavigatorNode(deviations[i], i));
			}
		}
	}
	while (heap.Count != 0)
	{
		while (heap.Count != 0)
		{
			TOMNavigatorNode node = heap.Pop();
			i = node.Index;
			if (deviations[i] != 0)
			{
				break;
			}
		}
		if (i == last)
		{
			break;
		}
		int x = path[i].X();
		int z = path[i].Z();
		int nextX;
		int nextZ;
		int next = i + 1;
		do
		{
			nextX = path[next].X();
			nextZ = path[next].Z();
			next++;
		} while (nextX == TOM_NAVIGATOR_REMOVED);
		int previousX;
		int previousZ;
		int before = i - 1;
		do
		{
			previousX = path[before].X();
			previousZ = path[before].Z();
			before--;
		} while (previousX == TOM_NAVIGATOR_REMOVED);
		SubCollideBlockPos pos = path[i];
		if (previousX == nextX && previousZ == nextZ)
		{
			path[i].X() = TOM_NAVIGATOR_REMOVED;
		}
		else if (x == nextX && z == nextZ)
		{
			path[i].X() = TOM_NAVIGATOR_REMOVED;
		}
		else if (x == previousX && z == previousZ)
		{
			path[i].X() = TOM_NAVIGATOR_REMOVED;
		}
		else
		{
			if (nextX != x)
			{
				if (previousZ != z)
				{
					pos.X() = nextX;
					pos.Z() = previousZ;
				}
			}
			else if (previousX != x)
			{
				pos.X() = previousX;
				pos.Z() = nextZ;
			}
			if (deviations[i] > abs((pos.X() - start.X()) * lineZ - (pos.Z() - start.Z()) * lineX))
			{
				if (IsBlocked(pos, radius, mask))
				{
					if (WaypointCount >= TOM_NAVIGATOR_MAX_WAYPOINTS)
					{
						WaypointCount = 1;
					}
					Waypoints[WaypointCount] = path[i];
					WaypointCount++;
					return SimplifyPath(first, i, path, radius, mask);
				}
				path[i] = pos;
				deviations[i] = abs((path[i].X() - start.X()) * lineZ - (path[i].Z() - start.Z()) * lineX);
				heap.Push(TOMNavigatorNode(deviations[i], i));
			}
			else
			{
				deviations[i] = 0;
			}
		}
	}
	return last;
}

void TOMNavigator::RemoveBacktracks(int first, int last, SubCollideBlockPos* path, float radius, int mask)
{
	int currentX = -1;
	int currentZ = -1;
	int previous;
	int current;
	int previousX = -1;
	int previousZ = -1;
	for (int i = first; i < last; i++)
	{
		if (path[i].X() != TOM_NAVIGATOR_REMOVED)
		{
			if (previousX == path[i].X() && previousZ == path[i].Z())
			{
				path[current].X() = TOM_NAVIGATOR_REMOVED;
				path[i].X() = TOM_NAVIGATOR_REMOVED;
				current = previous;
				currentX = previousX;
				currentZ = previousZ;
				while (previous > 0)
				{
					previous--;
					previousX = path[previous].X();
					previousZ = path[previous].Z();
					if (previousX != TOM_NAVIGATOR_REMOVED)
					{
						break;
					}
				}
			}
			else
			{
				previous = current;
				previousX = currentX;
				previousZ = currentZ;
				current = i;
				currentX = path[i].X();
				currentZ = path[i].Z();
			}
		}
	}
}

#pragma optimize("gt", off)

bool32_t TOMNavigator::FindPath(SubCollideBlockPos from, SubCollideBlockPos to, SubCollideBlockPos* next, int* budget,
                                float radius, int mask, SubCollideBlockPos* path)
{
	SubCollideBlockPos buffer[TOM_NAVIGATOR_MAX_PATH_LENGTH];
	TOMNavigatorState  states[TOM_NAVIGATOR_MAX_PATH_LENGTH];
	path = path != NULL ? path : buffer;
	Failed = false;
	WaypointCount = 1;
	Waypoints[0] = to;
	if (*budget <= 0)
	{
		Waypoints[WaypointCount] = to;
		WaypointCount++;
	}
	else
	{
		int len = TracePath(from, to, path, TOMNavigatorState::MakeDirect(), states, radius, mask,
		                    TOM_NAVIGATOR_MAX_PATH_LENGTH);
		if (len < 0)
		{
			int startDistance = GetBlockDistance(to, from);
			int endDistance = GetBlockDistance(to, path[-len - 1]);
			if (startDistance <= endDistance)
			{
				if (from.X() != to.X() || from.Z() != to.Z())
				{
					WaypointCount = 1;
					Failed = true;
					return false;
				}
				len = -len;
			}
			else
			{
				len = -len;
			}
		}
		int last = SimplifyPath(0, len - 1, path, radius, mask);
		(*budget)--;
		RemoveBacktracks(0, last, path, radius, mask);
		int i = 0;
		do
		{
			i++;
			while (i < len && i > last)
			{
				Advance(budget, radius, mask);
				i = 0;
			}
		} while (i < len && path[i].X() == TOM_NAVIGATOR_REMOVED &&
		         (path[i].X() != next->X() || path[i].Z() != next->Z()));
		if (i < len)
		{
			*next = path[i];
		}
		else
		{
			*next = from;
		}
		State = states[last];
	}
	return true;
}

TOMNavigatorState TOMNavigatorState::MakeDirect()
{
	TOMNavigatorState state;
	state.Direction = TOM_NAVIGATOR_DIRECTION_POSITIVE_X;
	state.Direct = true;
	state.field_0x0_3 = false;
	return state;
}

#endif
