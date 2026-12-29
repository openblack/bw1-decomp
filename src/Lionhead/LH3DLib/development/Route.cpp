#include <Lionhead/LH3DLib/development/Route.h>

#include <Lionhead/LH3DLib/development/RPFollow.h>
#include <Lionhead/LH3DLib/development/RPHolder.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include <Lionhead/LH3DLib/development/LHCoord.h>

#include <math.h>   /* For sqrt */
#include <minmax.h> /* For max */
#include <stddef.h> /* For NULL */

static const float RP_GRID_SQUARE_SIZE = 80.0f;

void(__cdecl* RPHolder::SearchSquare)(int x, int z, RPHolder* holder) = NULL;
void(__cdecl* RPHolder::AddSpecialObjects)(RPHolder* holder) = NULL;

RPHolder::RPHolder()
{
	Follow = NULL;
	Empty();
}

void RPHolder::InitialiseSystem(void(__cdecl* search_square)(int, int, RPHolder*),
                                void(__cdecl* add_special_objects)(RPHolder*))
{
	SearchSquare = search_square;
	AddSpecialObjects = add_special_objects;
}

void RPHolder::Init(RPFollow* follow)
{
	Follow = follow;
}

void RPHolder::Empty()
{
	IgnoredStart = NULL;
	IgnoredDest = NULL;
	HasSquareBounds = false;
	AvoidCount = 0;
	ObjectMargin = 0.0f;
	LinkCount = 0;
	for (int i = 0; i < ARRAY_SIZE(Grid); i++)
	{
		Grid[i].FirstLink = RPHOLDER_NO_LINK;
		Grid[i].Searched = false;
	}
}

void RPHolder::SearchRPSquare(int x, int z)
{
	Grid[z * RPHOLDER_GRID_SIZE + x].Searched = true;
	int startX = x * RPHOLDER_GRID_SQUARE_SIZE;
	int startZ = z * RPHOLDER_GRID_SQUARE_SIZE;
	for (int dz = 0; dz < RPHOLDER_GRID_SQUARE_SIZE; dz++)
	{
		for (int dx = 0; dx < RPHOLDER_GRID_SQUARE_SIZE; dx++)
		{
			SearchSquare(startX + dx, startZ + dz, this);
		}
	}
}

bool32_t RPHolder::SquareDoesNotContain(int object_id, int x, int z)
{
	RPGridSquare* square = &Grid[(z >> 3) * RPHOLDER_GRID_SIZE + (x >> 3)];
	if (square->FirstLink == RPHOLDER_NO_LINK)
	{
		return true;
	}
	MapNode* link = &Links[square->FirstLink];
	while (link != NULL)
	{
		if (AvoidArray[link->Avoid].ObjectId == object_id)
		{
			return false;
		}
		link = link->Next == RPHOLDER_NO_LINK ? NULL : &Links[link->Next];
	}
	return true;
}

void RPHolder::AddObject(int object_id, const Point2D& point, float radius, bool32_t update)
{
	if (IgnoredDest != NULL)
	{
		if ((*IgnoredDest - point).GetNormSq() < radius * radius)
		{
			return;
		}
	}
	if (IgnoredStart != NULL)
	{
		if ((*IgnoredStart - point).GetNormSq() < radius * radius)
		{
			return;
		}
	}
	if (AvoidCount >= RPHOLDER_MAX_AVOIDS)
	{
		return;
	}
	if (Follow != NULL)
	{
		float range = Follow->Pos.GetRange(point);
		if (range < RPHOLDER_MIN_FOLLOWER_RANGE)
		{
			return;
		}
		if (radius > range)
		{
			radius = range;
		}
	}

	int minX = (point.x - radius) / RP_GRID_SQUARE_SIZE;
	int maxX = (point.x + radius) / RP_GRID_SQUARE_SIZE;
	int minZ = (point.y - radius) / RP_GRID_SQUARE_SIZE;
	int maxZ = (point.y + radius) / RP_GRID_SQUARE_SIZE;
	if (LinkCount + (maxX - minX + 1) * (maxZ - minZ + 1) > RPHOLDER_MAX_LINKS)
	{
		return;
	}
	if (minX < 0 || maxX >= RPHOLDER_GRID_SIZE || minZ < 0 || maxZ >= RPHOLDER_GRID_SIZE)
	{
		return;
	}

	int row = minZ * RPHOLDER_GRID_SIZE + minX;
	for (int z = minZ; z <= maxZ; row += RPHOLDER_GRID_SIZE, z++)
	{
		RPGridSquare* square = &Grid[row];
		for (int x = minX; x <= maxX; square++, x++)
		{
			if (square->FirstLink == RPHOLDER_NO_LINK)
			{
				continue;
			}
			MapNode* link = &Links[square->FirstLink];
			while (link != NULL)
			{
				RPAvoid* avoid = &AvoidArray[link->Avoid];
				if (avoid->ObjectId == ROUTE_NODE_NO_AVOID && object_id == ROUTE_NODE_NO_AVOID &&
				    avoid->Centre == point)
				{
					return;
				}
				float range = avoid->Centre.GetRange(point);
				if (range + radius - RPHOLDER_EPSILON < avoid->Radius)
				{
					return;
				}
				if (range + avoid->Radius - RPHOLDER_EPSILON < radius)
				{
					avoid->Active = false;
				}
				if (link->Next == RPHOLDER_NO_LINK)
				{
					break;
				}
				link = &Links[link->Next];
			}
		}
	}

	RPAvoid* avoid = &AvoidArray[AvoidCount];
	avoid->Init(object_id, point, radius);
	RegisterOnMapSquares(avoid, AvoidCount);
	AvoidCount++;
	if (update == true)
	{
		Follow->CheckIfAnyRoutesAreBlockedByObject(avoid);
	}
}

void MapNode::Init(int avoid, int next)
{
	Avoid = avoid;
	Next = next;
}

void RPHolder::RegisterOnMapSquares(RPAvoid* avoid, int index)
{
	int minX = (avoid->Centre.x - avoid->Radius) / RP_GRID_SQUARE_SIZE;
	int maxX = (avoid->Centre.x + avoid->Radius) / RP_GRID_SQUARE_SIZE;
	int minZ = (avoid->Centre.y - avoid->Radius) / RP_GRID_SQUARE_SIZE;
	int maxZ = (avoid->Centre.y + avoid->Radius) / RP_GRID_SQUARE_SIZE;
	int row = minZ * RPHOLDER_GRID_SIZE + minX;
	for (int z = minZ; z <= maxZ; row += RPHOLDER_GRID_SIZE, z++)
	{
		RPGridSquare* square = &Grid[row];
		for (int x = minX; x <= maxX; square++, x++)
		{
			int16_t next = square->FirstLink;
			square->FirstLink = LinkCount;
			if (LinkCount < RPHOLDER_MAX_LINKS)
			{
				Links[LinkCount++].Init(index, next);
			}
		}
	}
}

bool32_t RPHolder::GetSidePointOfStartObject(int avoid, const Point2D& from, Point2D& side_point, int side)
{
	RPAvoid* object = &AvoidArray[avoid];
	Point2D  offset = object->Centre - from;
	float    distanceSq = offset.GetSizeSq();
	if (distanceSq < RPHOLDER_MIN_DISTANCE_SQ)
	{
		side_point.x = object->Centre.x;
		side_point.y = object->Centre.y + object->Radius;
		return false;
	}
	float radiusSq = object->Radius * object->Radius;
	if (distanceSq < radiusSq + RPHOLDER_EPSILON)
	{
		Point2D outward = from - object->Centre;
		outward.SetSize(object->Radius);
		side_point = object->Centre + outward;
		return false;
	}
	float ratio = radiusSq / (distanceSq - radiusSq);
	ratio = max(ratio, 0.0f);
	float root = sqrt(ratio);
	float along = 1.0f / (1.0f + ratio);
	float across = root * along;
	if (side == ROUTE_NODE_SIDE_ANTICLOCKWISE)
	{
		side_point.x = from.x + along * offset.x - across * offset.y;
		side_point.y = from.y + across * offset.x + along * offset.y;
	}
	else
	{
		side_point.x = from.x + along * offset.x + across * offset.y;
		side_point.y = from.y - across * offset.x + along * offset.y;
	}
	return true;
}

bool32_t RPHolder::WorkOutSidePoints(int avoid, int side, Point2D& side_point, int dest_avoid, int dest_side,
                                     Point2D& dest_point)
{
	RPAvoid* to = &AvoidArray[dest_avoid];
	RPAvoid* from = &AvoidArray[avoid];
	Point2D  offset = to->Centre - from->Centre;
	Point2D  normal;
	if (side == ROUTE_NODE_SIDE_CLOCKWISE)
	{
		float x = -offset.y;
		float y = offset.x;
		normal.x = x;
		normal.y = y;
	}
	else
	{
		float x = offset.y;
		float y = -offset.x;
		normal.x = x;
		normal.y = y;
	}
	float fromRadius = from->Radius;
	float toRadius = to->Radius;
	float cosine;
	if (dest_side == side)
	{
		cosine = fromRadius - toRadius;
	}
	else
	{
		cosine = fromRadius + toRadius;
	}
	float distance = offset.GetSize();
	float ratio = cosine / distance;
	float sineSq = 1.0f - ratio * ratio;
	if (sineSq <= 0.0f)
	{
		return false;
	}
	float   sine = sqrt(sineSq);
	Point2D direction = offset * (ratio / distance) + normal * (sine / distance);
	side_point = from->Centre + direction * fromRadius;
	if (dest_side == side)
	{
		dest_point = to->Centre + direction * toRadius;
	}
	else
	{
		dest_point = to->Centre - direction * toRadius;
	}
	return true;
}

int RPHolder::GetFirstObject(const Point2D& start, Point2D& end, int ignore_avoid, Point2D& hit, int& hit_side,
                             float margin)
{
	Point2D direction = end - start;
	if (direction.GetNormSq() < RPHOLDER_MIN_DISTANCE_SQ)
	{
		return ROUTE_NODE_NO_AVOID;
	}
	float length = direction.MakeUnit();
	if (margin > 0.0f)
	{
		length -= margin;
		if (length < RPHOLDER_EPSILON)
		{
			end = start;
			return ROUTE_NODE_NO_AVOID;
		}
		end = start + direction * (length - RPHOLDER_MARGIN_BACK_OFF);
	}

	Point2D normal(-direction.y, direction.x);
	int     object = ROUTE_NODE_NO_AVOID;
	float   objectDistance;
	LHCoord current;
	current.Set(start.x / RP_GRID_SQUARE_SIZE, start.y / RP_GRID_SQUARE_SIZE);
	LHCoord last;
	last.Set(end.x / RP_GRID_SQUARE_SIZE, end.y / RP_GRID_SQUARE_SIZE);
	int               dx = last.x - current.x;
	int               dz = last.y - current.y;
	RP_GRID_DIRECTION gridDirection;
	if (dx == 0)
	{
		if (dz == 0)
		{
			gridDirection = RP_GRID_DIRECTION_NONE;
		}
		else
		{
			gridDirection = dz < 0 ? RP_GRID_DIRECTION_NEGATIVE_Z : RP_GRID_DIRECTION_POSITIVE_Z;
		}
	}
	else if (dx < 0)
	{
		if (dz == 0)
		{
			gridDirection = RP_GRID_DIRECTION_NEGATIVE_X;
		}
		else
		{
			gridDirection = dz < 0 ? RP_GRID_DIRECTION_NEGATIVE_X_NEGATIVE_Z : RP_GRID_DIRECTION_NEGATIVE_X_POSITIVE_Z;
		}
	}
	else
	{
		if (dz == 0)
		{
			gridDirection = RP_GRID_DIRECTION_POSITIVE_X;
		}
		else
		{
			gridDirection = dz < 0 ? RP_GRID_DIRECTION_POSITIVE_X_NEGATIVE_Z : RP_GRID_DIRECTION_POSITIVE_X_POSITIVE_Z;
		}
	}

	Point2D  pos = start;
	bool32_t finished;
	while (current.x > 0 && current.x < RPHOLDER_GRID_SIZE && current.y > 0 && current.y < RPHOLDER_GRID_SIZE)
	{
		RPGridSquare* square = &Grid[current.y * RPHOLDER_GRID_SIZE + current.x];
		if (!square->Searched)
		{
			SearchRPSquare(current.x, current.y);
		}
		if (square->FirstLink != RPHOLDER_NO_LINK)
		{
			MapNode* link = &Links[square->FirstLink];
			while (link != NULL)
			{
				RPAvoid* avoid = &AvoidArray[link->Avoid];
				if (avoid->Active && link->Avoid != ignore_avoid)
				{
					Point2D offset = avoid->Centre - start;
					float   along = direction * offset;
					if (along > 0.0f && along < length + avoid->Radius)
					{
						float across = normal * offset;
						float reach = avoid->Radius - RPHOLDER_RADIUS_MARGIN;
						if (across > -reach && across < reach)
						{
							float b = -2.0f * along;
							float discriminant = b * b - 4.0f * (offset.GetSizeSq() - avoid->Radius * avoid->Radius);
							if (discriminant >= 0.0f)
							{
								float distance = -0.5f * (b + (float)sqrt(discriminant));
								if (distance > -RPHOLDER_EPSILON && distance < length - RPHOLDER_EPSILON &&
								    (object == ROUTE_NODE_NO_AVOID || distance < objectDistance))
								{
									object = link->Avoid;
									objectDistance = distance;
									hit_side =
										across > 0.0f ? ROUTE_NODE_SIDE_ANTICLOCKWISE : ROUTE_NODE_SIDE_CLOCKWISE;
								}
							}
						}
					}
				}
				link = link->Next == RPHOLDER_NO_LINK ? NULL : &Links[link->Next];
			}
			if (object != ROUTE_NODE_NO_AVOID)
			{
				hit = start + direction * objectDistance;
				return object;
			}
		}

		switch (gridDirection)
		{
		case RP_GRID_DIRECTION_NONE:
			finished = true;
			break;
		case RP_GRID_DIRECTION_POSITIVE_X:
		case RP_GRID_DIRECTION_NEGATIVE_X:
			finished = current.x == last.x;
			break;
		case RP_GRID_DIRECTION_POSITIVE_Z:
		case RP_GRID_DIRECTION_NEGATIVE_Z:
			finished = current.y == last.y;
			break;
		case RP_GRID_DIRECTION_POSITIVE_X_POSITIVE_Z:
			finished = current.x >= last.x && current.y >= last.y;
			break;
		case RP_GRID_DIRECTION_POSITIVE_X_NEGATIVE_Z:
			finished = current.x >= last.x && current.y <= last.y;
			break;
		case RP_GRID_DIRECTION_NEGATIVE_X_POSITIVE_Z:
			finished = current.x <= last.x && current.y >= last.y;
			break;
		case RP_GRID_DIRECTION_NEGATIVE_X_NEGATIVE_Z:
			finished = current.x <= last.x && current.y <= last.y;
			break;
		}
		if (finished)
		{
			if (object == ROUTE_NODE_NO_AVOID)
			{
				hit = start;
			}
			return object;
		}

		switch (gridDirection)
		{
		case RP_GRID_DIRECTION_POSITIVE_X:
			current.x++;
			break;
		case RP_GRID_DIRECTION_NEGATIVE_X:
			current.x--;
			break;
		case RP_GRID_DIRECTION_POSITIVE_Z:
			current.y++;
			break;
		case RP_GRID_DIRECTION_NEGATIVE_Z:
			current.y--;
			break;
		case RP_GRID_DIRECTION_POSITIVE_X_POSITIVE_Z: {
			float edgeX = (current.x + 1) * RP_GRID_SQUARE_SIZE;
			float distanceX = (edgeX - pos.x) / direction.x;
			float edgeZ = (current.y + 1) * RP_GRID_SQUARE_SIZE;
			float distanceZ = (edgeZ - pos.y) / direction.y;
			if (distanceX > distanceZ)
			{
				current.y++;
				pos.y = edgeZ;
				pos.x += distanceZ * direction.x;
			}
			else
			{
				current.x++;
				pos.x = edgeX;
				pos.y += distanceX * direction.y;
			}
			break;
		}
		case RP_GRID_DIRECTION_POSITIVE_X_NEGATIVE_Z: {
			float edgeX = (current.x + 1) * RP_GRID_SQUARE_SIZE;
			float distanceX = (edgeX - pos.x) / direction.x;
			float edgeZ = current.y * RP_GRID_SQUARE_SIZE;
			float distanceZ = (edgeZ - pos.y) / direction.y;
			if (distanceX > distanceZ)
			{
				current.y--;
				pos.y = edgeZ;
				pos.x += distanceZ * direction.x;
			}
			else
			{
				current.x++;
				pos.x = edgeX;
				pos.y += distanceX * direction.y;
			}
			break;
		}
		case RP_GRID_DIRECTION_NEGATIVE_X_POSITIVE_Z: {
			float edgeX = current.x * RP_GRID_SQUARE_SIZE;
			float distanceX = (edgeX - pos.x) / direction.x;
			float edgeZ = (current.y + 1) * RP_GRID_SQUARE_SIZE;
			float distanceZ = (edgeZ - pos.y) / direction.y;
			if (distanceX > distanceZ)
			{
				current.y++;
				pos.y = edgeZ;
				pos.x += distanceZ * direction.x;
			}
			else
			{
				current.x--;
				pos.x = edgeX;
				pos.y += distanceX * direction.y;
			}
			break;
		}
		case RP_GRID_DIRECTION_NEGATIVE_X_NEGATIVE_Z: {
			float edgeX = current.x * RP_GRID_SQUARE_SIZE;
			float distanceX = (edgeX - pos.x) / direction.x;
			float edgeZ = current.y * RP_GRID_SQUARE_SIZE;
			float distanceZ = (edgeZ - pos.y) / direction.y;
			if (distanceX > distanceZ)
			{
				current.y--;
				pos.y = edgeZ;
				pos.x += distanceZ * direction.x;
			}
			else
			{
				current.x--;
				pos.x = edgeX;
				pos.y += distanceX * direction.y;
			}
			break;
		}
		}
	}
	hit = start;
	return ROUTE_NODE_NO_AVOID;
}

bool32_t RPHolder::GetNearestPossiblePointRoundObjectToPoint(int avoid, int side, Point2D& point, const Point2D& from,
                                                             int& blocking_object)
{
	RPAvoid* object = &AvoidArray[avoid];
	Point2D  pointOffset = point - object->Centre;
	Point2D  fromOffset = from - object->Centre;
	bool32_t blocked = false;
	int      minX = (object->Centre.x - object->Radius) / RP_GRID_SQUARE_SIZE;
	int      maxX = (object->Centre.x + object->Radius) / RP_GRID_SQUARE_SIZE;
	int      minZ = (object->Centre.y - object->Radius) / RP_GRID_SQUARE_SIZE;
	int      maxZ = (object->Centre.y + object->Radius) / RP_GRID_SQUARE_SIZE;
	int      row = minZ * RPHOLDER_GRID_SIZE + minX;
	for (int z = minZ; z <= maxZ; row += RPHOLDER_GRID_SIZE, z++)
	{
		RPGridSquare* square = &Grid[row];
		for (int x = minX; x <= maxX; square++, x++)
		{
			if (!square->Searched)
			{
				SearchRPSquare(x, z);
			}
			if (square->FirstLink == RPHOLDER_NO_LINK)
			{
				continue;
			}
			MapNode* link = &Links[square->FirstLink];
			while (link != NULL)
			{
				RPAvoid* other = &AvoidArray[link->Avoid];
				if (other != object && other->Active)
				{
					float   reach = object->Radius + other->Radius;
					Point2D offset = other->Centre - object->Centre;
					float   distanceSq = offset.GetSizeSq();
					if (distanceSq < reach * reach)
					{
						if (distanceSq < RPHOLDER_MIN_OBJECT_DISTANCE_SQ)
						{
							return false;
						}
						Point2D fromNormal(-fromOffset.y, fromOffset.x);
						Point2D offsetNormal(-offset.y, offset.x);
						float   fromCross = offset.Cross(fromOffset);
						float   pointCross = offset.Cross(pointOffset);
						if (side == ROUTE_NODE_SIDE_CLOCKWISE)
						{
							bool32_t pastHalf = pointOffset * fromNormal >= 0.0f;
							if ((!pastHalf && fromCross <= 0.0f && pointCross >= 0.0f) ||
							    (pastHalf && (fromCross <= 0.0f || pointCross >= 0.0f)) ||
							    (other->Centre - point).GetNormSq() < other->Radius * other->Radius)
							{
								float radius = object->Radius;
								float otherRadius = other->Radius;
								float radiusSq = radius * radius;
								float otherRadiusSq = otherRadius * otherRadius;
								float distance = sqrt(distanceSq);
								float cosine = (otherRadiusSq - radiusSq - distanceSq) / (2.0f * radius * distance);
								float acrossSq = radiusSq * (1.0f - cosine * cosine);
								if (acrossSq <= 0.0f)
								{
									return false;
								}
								float across = sqrt(acrossSq);
								float along = sqrt(radiusSq - acrossSq);
								if (distanceSq < otherRadiusSq - radiusSq)
								{
									along = -along;
								}
								pointOffset = offset * (along / distance) + offsetNormal * (across / distance);
								point = object->Centre + pointOffset;
								blocking_object = link->Avoid;
								blocked = true;
							}
						}
						else
						{
							bool32_t pastHalf = pointOffset * fromNormal <= 0.0f;
							if ((!pastHalf && fromCross >= 0.0f && pointCross <= 0.0f) ||
							    (pastHalf && (fromCross >= 0.0f || pointCross <= 0.0f)) ||
							    (other->Centre - point).GetNormSq() < other->Radius * other->Radius)
							{
								float radius = object->Radius;
								float otherRadius = other->Radius;
								float radiusSq = radius * radius;
								float otherRadiusSq = otherRadius * otherRadius;
								float distance = sqrt(distanceSq);
								float cosine = (otherRadiusSq - radiusSq - distanceSq) / (2.0f * radius * distance);
								float acrossSq = radiusSq * (1.0f - cosine * cosine);
								if (acrossSq <= 0.0f)
								{
									return false;
								}
								float across = sqrt(acrossSq);
								float along = sqrt(radiusSq - acrossSq);
								if (distanceSq < otherRadiusSq - radiusSq)
								{
									along = -along;
								}
								pointOffset = offset * (along / distance) - offsetNormal * (across / distance);
								point = object->Centre + pointOffset;
								blocking_object = link->Avoid;
								blocked = true;
							}
						}
					}
				}
				link = link->Next == RPHOLDER_NO_LINK ? NULL : &Links[link->Next];
			}
		}
	}
	return blocked;
}
