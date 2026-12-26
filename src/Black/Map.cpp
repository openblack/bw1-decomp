#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "MapCellConstants.h"
#include "GameTimeConstants.h"
#include "Map.h"

#include <stdio.h>

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DLine.h>
#include <Lionhead/LHLib/ver5.0/LHCollide.h>

#include "Citadel.h"
#include "Game.h"
#include "GameArea.h"
#include "Global.h"
#include "Influence.h"
#include "Object.h"
#include "Player.h"
#include "Town.h"
#include "Utils.h"

#define MAP_CELL_DEBUG_X         115
#define MAP_CELL_DEBUG_Z         140
#define MAP_CELL_MAX_DELETE      10000
#define MAP_BLOCKS_PER_CELL      8
#define MAP_CELLS_PER_LAND_BLOCK 16
#define MAP_NEUTRAL_ALIGNMENT    0x7f
#define MAP_CELL_LINE_HEIGHT     0.3f
#define MAP_CELL_COLLIDE_RADIUS  0.5f
#define CELLS_TO_METRES(cells)   ((cells) * MetresPerMapCell)

GMap::GMap()
{
	Dirty = true;
}

GMap::~GMap()
{
	Areas.DeleteEach();
}

MapCell::~MapCell()
{
	while (true)
	{
		Object* object = FirstObjectMobile;
		if (object == NULL)
		{
			break;
		}
		object->ToBeDeleted(false);
	}
	while (true)
	{
		Object* object = FirstObjectFixed;
		if (object == NULL)
		{
			break;
		}
		object->ToBeDeleted(false);
	}
}

int MapCell::RemoveDuplicateObjects(float distance)
{
	int     count = 0;
	Object* object;
	Object* other;
	Object* next;

	for (object = FirstObjectFixed; object != NULL; object = object->GetMapChild(*this))
	{
		for (other = object->GetMapChild(*this); other != NULL; other = next)
		{
			next = other->GetMapChild(*this);
			if (object->info->type == other->info->type && other->info->type != OBJECT_TYPE_ABODE &&
			    GUtils::GetDistanceInMetres(object->Pos, other->Pos) < distance)
			{
				other->ToBeDeleted(false);
				count++;
			}
		}
	}

	for (object = FirstObjectMobile; object != NULL; object = object->GetMapChild(*this))
	{
		for (other = object->GetMapChild(*this); other != NULL; other = next)
		{
			next = other->GetMapChild(*this);
			if (object->info->type == other->info->type && other->info->type != OBJECT_TYPE_ABODE &&
			    GUtils::GetDistanceInMetres(object->Pos, other->Pos) < distance)
			{
				other->ToBeDeleted(false);
				count++;
			}
		}
	}

	return count;
}

void MapCell::DeleteAllObjects()
{
	uint32_t count = 0;
	Object*  object;
	Object*  next;

	GGame::g_game->network.EmptyEventQ();

	if (GetX() == MAP_CELL_DEBUG_X && GetZ() == MAP_CELL_DEBUG_Z)
	{
		count = 0;
	}

	for (object = FirstObjectFixed; object != NULL; object = next)
	{
		next = object->GetMapChild(*this);
		if (count++ >= MAP_CELL_MAX_DELETE)
		{
			return;
		}
		object->ToBeDeleted(false);
	}

	for (object = FirstObjectMobile; object != NULL; object = next)
	{
		next = object->GetMapChild(*this);
		if (count++ >= MAP_CELL_MAX_DELETE)
		{
			return;
		}
		object->ToBeDeleted(false);
	}
}

void GMap::DeleteAllObjects()
{
	for (int x = 0; x < (long)CellExtentZx[0]; x++)
	{
		for (int z = 0; z < (long)CellExtentZx[1]; z++)
		{
			ToMap(x, z)->DeleteAllObjects();
		}
	}
}

void MapCell::Clean()
{
	char            text[128];
	MapCellIterator it = GetFirstIterator();
	if (it.object)
	{
		sprintf(text, "Jeremy: vbad, Cell not clear -> %s", it.object->GetDebugText());
	}
	SetFirstObjectFixed(NULL);
	SetFirstObjectMobile(NULL);
}

void GMap::Clean()
{
	for (int x = 0; x < (long)CellExtentZx[0]; x++)
	{
		for (int z = 0; z < (long)CellExtentZx[1]; z++)
		{
			ToMap(x, z)->Clean();
		}
	}
}

void GMap::Update(int) {}

bool32_t GMap::IsAreaClear(unsigned short x, unsigned short z, int count, int)
{
	MapCoords pos(x, z);
	long      spiral_x = 1;
	long      spiral_z = 1;
	while (count)
	{
		if (pos.InBounds() && pos.Collide(COLLIDE_TYPE_FIXED))
		{
			return false;
		}
		count--;
		pos += *GUtils::Spiral(spiral_x, spiral_z);
	}
	return true;
}

bool32_t GMap::Init(unsigned long x_size, unsigned long z_size, unsigned long flags)
{
	CellExtentZx[0] = x_size;
	CellExtentZx[1] = z_size;
	SizeX = x_size;
	SizeZ = z_size;
	Flags = flags;
	BlocksPerCell = MAP_BLOCKS_PER_CELL;
	BlockSize[0] = MAP_COORDS_UNITS_PER_BLOCK;
	BlockSize[1] = MAP_COORDS_UNITS_PER_BLOCK;
	BlockSize[2] = MAP_COORDS_UNITS_PER_BLOCK;
	UnitsPerCell[1] = MAP_COORDS_FRACTION_MAX + 1;
	UnitsPerCell[0] = MAP_COORDS_FRACTION_MAX + 1;
	UnitsPerCell[2] = MAP_COORDS_FRACTION_MAX + 1;
	CellsPerLandBlock = MAP_CELLS_PER_LAND_BLOCK;
	return true;
}

bool32_t MapCell::DoesObjectTypeCountAsFixed(OBJECT_TYPE type)
{
	switch (type)
	{
	case OBJECT_TYPE_ABODE:
		return true;
	case OBJECT_TYPE_CREATURE:
		return false;
	case OBJECT_TYPE_VILLAGER:
		return false;
	case OBJECT_TYPE_MAGIC:
		return false;
	case OBJECT_TYPE_ANIMAL:
		return false;
	case OBJECT_TYPE_LIGHTNING:
		return false;
	case OBJECT_TYPE_FOREST_TREE:
		return true;
	case OBJECT_TYPE_FIREWALL_SECTION:
		return true;
	case OBJECT_TYPE_CITADEL:
		return true;
	case OBJECT_TYPE_TERRAIN:
		return true;
	case OBJECT_TYPE_MAGIC_LIVING:
		return false;
	case OBJECT_TYPE_WALL_SECTION:
		return true;
	case OBJECT_TYPE_FAKE_WALL_SECTION:
		return true;
	case OBJECT_TYPE_SPELL:
		return false;
	case OBJECT_TYPE_BOUNDRY:
		return true;
	case OBJECT_TYPE_BALL:
		return false;
	case OBJECT_TYPE_SHOT:
		return false;
	case OBJECT_TYPE_COMPUTER_PLAYER:
		return false;
	case OBJECT_TYPE_FIELD:
		return true;
	case OBJECT_TYPE_FEATURE:
		return true;
	case OBJECT_TYPE_MOBILE_OBJECT:
		return false;
	case OBJECT_TYPE_POT:
		return true;
	case OBJECT_TYPE_FOOTBALL:
		return true;
	case OBJECT_TYPE_GROUND:
		return true;
	case OBJECT_TYPE_PRAYER:
		return true;
	case OBJECT_TYPE_SHOW_NEED:
		return true;
	case OBJECT_TYPE_PFOOTBALL:
		return true;
	case OBJECT_TYPE_PBALL:
		return false;
	case OBJECT_TYPE_MOBILE_STATIC:
		return true;
	case OBJECT_TYPE_DUMMY:
		return true;
	case OBJECT_TYPE_HELP_SPIRIT:
		return false;
	case OBJECT_TYPE_TOTEM_STATUE:
		return true;
	case OBJECT_TYPE_BIG_FOREST:
		return true;
	case OBJECT_TYPE_FISH_FARM:
		return true;
	case OBJECT_TYPE_REWARD:
		return true;
	case OBJECT_TYPE_SCRIPT_HIGHLIGHT:
		return true;
	case OBJECT_TYPE_WATERFALL:
		return true;
	case OBJECT_TYPE_HELP_ORB:
		return true;
	case OBJECT_TYPE_LEASH_SELECTOR:
		return true;
	case OBJECT_TYPE_ONE_OFF_SPELL:
		return true;
	case OBJECT_TYPE_FURNITURE:
		return true;
	case OBJECT_TYPE_FLOWERS:
		return true;
	case OBJECT_TYPE_FIREFLY:
		return false;
	case OBJECT_TYPE_ARENA_SPELL_ICON:
		return true;
	case OBJECT_TYPE_MAP_SHIELD:
		return true;
#ifdef VERSION_BW1WCI
	case OBJECT_TYPE_CREATURE_ISLES_BUILDING:
		return true;
#endif
	}
	return false;
}

Object* MapCell::FindTypeOnMap(OBJECT_TYPE type, Object* object) const
{
	if (type == OBJECT_TYPE_ANY)
	{
		if (object == NULL)
		{
			return FirstObjectFixed ? FirstObjectFixed : FirstObjectMobile;
		}
		Object* next = object->GetMapChild(*this);
		if (next == NULL)
		{
			OBJECT_TYPE objectType = object->info->type;
			if (DoesObjectTypeCountAsFixed(objectType))
			{
				return FirstObjectMobile;
			}
		}
		return next;
	}

	Object* found;
	if (object == NULL)
	{
		found = DoesObjectTypeCountAsFixed(type) ? FirstObjectFixed : FirstObjectMobile;
	}
	else
	{
		found = object->GetMapChild(*this);
	}
	while (found != NULL)
	{
		if (found->info->type == type || type == OBJECT_TYPE_ANY)
		{
			return found;
		}
		found = found->GetMapChild(*this);
	}
	return NULL;
}

Fixed* MapCell::FindFixedOnMap(Object* object)
{
	Object* found = object == NULL ? FirstObjectFixed : object->GetMapChild(*this);
	while (found != NULL && !found->IsFixed())
	{
		found = found->GetMapChild(*this);
	}
	return (Fixed*)found;
}

void GMap::UpdateControlMap()
{
	for (GPlayer* player = GGame::g_game->GetNextPlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayer(player))
	{
		Citadel* citadel = player->GetCitadel();
		if (citadel != NULL)
		{
			citadel->UpdateInfluence(citadel->influence);
		}
		for (Town* town = player->towns.head; town != NULL; town = town->next)
		{
			town->UpdateInfluence(town->influence);
		}
	}
	InfluenceRing* ring = GGame::g_game->GameLists.InfluenceRingList.head;
	while (ring != NULL)
	{
		InfluenceRing* next = ring->next;
		float          influence = ring->Influence;
		ring->UpdateInfluence(influence);
		ring = next;
	}
	GGame::g_game->map.Dirty = true;
	GGame::g_game->ControlMapDirty = false;
}

void GMap::Dump() {}

int GMap::CalculateAlignment(const MapCoords& pos)
{
	float total = 0.0f;
	float alignment;
	for (GPlayer* player = GGame::g_game->GetNextPlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayer(player))
	{
		float influence = Influence::CalculatePlayerInfluence(pos, player, 0, INFL_CALC_TYPE_DEFAULT, true);
		total += influence;
		alignment = player->GetAlignmentValue() * influence;
	}
	if (total != 0.0f)
	{
		return (int)((alignment / total + 1.0f) * 127.5f) & 0xff;
	}
	return MAP_NEUTRAL_ALIGNMENT;
}

void GMap::CalculateMapInfluence()
{
	InfluenceX = 0;
	for (int i = 0; i < (long)CellExtentZx[1]; i++)
	{
		CalculateMapInfluenceX();
	}
}

void GMap::CalculateMapInfluenceX()
{
	if (++InfluenceX >= (long)CellExtentZx[0])
	{
		InfluenceX = 0;
	}
}

void MapCell::ShowMapCell(LH3DColor* colour)
{
	LH3DColor col = colour ? *colour : LH3DColor(0xff, 0xff, 0xff, 0xff);
	LHPoint   p0(GetX() * MetresPerMapCell, 0.0f, GetZ() * MetresPerMapCell);
	LHPoint   p1 = p0;
	p1.x += CELLS_TO_METRES(1);
	p1.z += CELLS_TO_METRES(0);
	LHPoint p2 = p0;
	p2.x += CELLS_TO_METRES(1);
	p2.z += CELLS_TO_METRES(1);
	LHPoint p3 = p0;
	p3.x += CELLS_TO_METRES(0);
	p3.z += CELLS_TO_METRES(1);
	p0.y = LH3DIsland::GetAltitude(p0) + MAP_CELL_LINE_HEIGHT;
	p1.y = LH3DIsland::GetAltitude(p1) + MAP_CELL_LINE_HEIGHT;
	p2.y = LH3DIsland::GetAltitude(p2) + MAP_CELL_LINE_HEIGHT;
	p3.y = LH3DIsland::GetAltitude(p3) + MAP_CELL_LINE_HEIGHT;
	LH3DLine::AddLine(p0, p1, &col, NULL);
	LH3DLine::AddLine(p1, p2, &col, NULL);
	LH3DLine::AddLine(p2, p3, &col, NULL);
	LH3DLine::AddLine(p3, p0, &col, NULL);
}

void GMap::UpdateAllLandBlocks()
{
	for (int i = 1; i < LH3DIsland::g_block_count; i++)
	{
		LH3DIsland::g_ptr_blocks[i]->SetNeedUpdate();
	}
}

Object* MapCell::FindObject(Object* object)
{
	MapCellIterator it = GetFirstIterator();
	if (object != NULL)
	{
		while (it.object != object && it.object != NULL)
		{
			it.object = it.object->GetMapChild(*it.cell);
			it.MoveToMobileObsIfNeededAndPoss();
		}
	}
	return it;
}

void MapCell::SetFirstObjectMobile(Object* object)
{
	FirstObjectMobile = object;
}

void MapCell::SetFirstObjectFixed(Object* object)
{
	FirstObjectFixed = object;
}

uint32_t MapCell::GetX() const
{
	return (this - GGame::g_game->map.cells[0]) / GGame::g_game->map.CellExtentZx[0];
}

uint32_t MapCell::GetZ() const
{
	return (this - GGame::g_game->map.cells[0]) % GGame::g_game->map.CellExtentZx[0];
}

int MapCell::Collide(COLLIDE_TYPE type)
{
	return Collide() & type;
}

int MapCell::Collide()
{
	MapCoords coords((unsigned short)GetX(), (unsigned short)GetZ());
	bool32_t  water = LH3DIsland::IsWater(coords.MapX(), coords.MapZ());
	if (!InBounds())
	{
		return COLLIDE_TYPE_OFF_MAP;
	}
	int result = water ? COLLIDE_TYPE_WATER : COLLIDE_TYPE_LAND;
	for (Object* object = FirstObjectFixed; object != NULL; object = object->GetMapChild(*this))
	{
		switch (object->info->type)
		{
		case OBJECT_TYPE_FOREST_TREE:
			result |= COLLIDE_TYPE_TREE;
			break;
		case OBJECT_TYPE_FIELD:
			result |= COLLIDE_TYPE_FIELD;
			break;
		}
	}
	return result;
}

int MapCell::Collide(const MapCoords& coords, COLLIDE_TYPE type)
{
	return Collide(coords) & type;
}

int MapCell::Collide(const MapCoords& coords)
{
	int result = Collide();
	if (result & COLLIDE_TYPE_FIXED)
	{
		result |= CollideWithFixe(coords);
	}
	return result;
}

uint32_t MapCell::CollideWithFixe(const MapCoords& coords)
{
	uint32_t result = Collide();
	LHPoint  point;
	point.x = coords.WholeX() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
	point.z = coords.WholeZ() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
	point.y = coords.Altitude();
	NewCollide::Obj obj(MAP_CELL_COLLIDE_RADIUS, &point);
	for (Object* object = FirstObjectFixed; object != NULL; object = object->GetMapChild(*this))
	{
		NewCollide* data = object->GetCollideData();
		if (data != NULL && data->obj->Collide(&obj))
		{
			return result | COLLIDE_TYPE_FIXED;
		}
	}
	return result;
}

uint32_t MapCell::CollideWithFixe(const MapCoords& coords, COLLIDE_TYPE type)
{
	return CollideWithFixe(coords) & type;
}

bool32_t MapCell::IsField() const
{
	return FindTypeOnMap(OBJECT_TYPE_FIELD, NULL) ? true : false;
}

bool32_t MapCell::InBounds() const
{
	return GGame::g_game->map.InBounds(GetX(), GetZ());
}

bool32_t GMap::InBounds(const LHPoint& point)
{
	return (unsigned long)GUtils::ConvertDistance3DToGame(point.x) < CellExtentZx[1] &&
	       (unsigned long)GUtils::ConvertDistance3DToGame(point.z) < CellExtentZx[0];
}

long GMap::GetCollideStep()
{
	return GGlobal::Global.debug.FineCollide ? MAP_COORDS_UNITS_PER_BLOCK : MAP_COORDS_FRACTION_MAX + 1;
}

bool32_t MapCell::IsFixed()
{
	return FirstObjectFixed ? FirstObjectFixed->IsFixed() : false;
}
