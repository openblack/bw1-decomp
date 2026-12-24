#include "Collide.h"

#include <Lionhead/LH3DLib/development/LH3DMem.h>  /* For LH3DMem */
#include <Lionhead/LH3DLib/development/LH3DMesh.h> /* For LH3DMesh */

#include "ColourConstants.h" /* For White */
#include "Game3DObject.h"    /* For Game3DObject */
#include "Game.h"            /* For GGame */
#include "Landscape.h"       /* For GLandscape */
#include "Object.h"          /* For Object */

// BW1W120 00c5e498 BW1M119 null
static uint32_t UnusedStatic[2] = {0};

NewCollideDescriptor::NewCollideDescriptor(Object* obj)
{
	Game3DObject* object = obj->Game3dObject;
	LHMatrix&     matrix = object->matrix;
	LHMatrix      backup = matrix;

	float scale = obj->GetScale();
	float y_angle = obj->GetYAngle();
	{
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(obj->Pos, point);
		object->LH3DObject::SetPosition(point, y_angle, scale);
	}
	Init(object);

	matrix = backup;
}

NewCollideDescriptor::NewCollideDescriptor(Game3DObject* obj)
{
	Init(obj);
}

NewCollideDescriptor::~NewCollideDescriptor()
{
	if (array != NULL)
	{
		LH3DMem::Free(array);
	}
	array = NULL;
}

void NewCollideDescriptor::Init(Game3DObject* obj)
{
	count = 0;
	array = NULL;

	NewCollide* collide = NEW(46) NewCollide(obj);
	LHPoint     pos = collide->obj->position;
	LH3DMesh*   mesh = obj->GetMesh();
	float       scale = obj->scale;
	float       radius = scale * mesh->BoundingBox.DiagonalLength + COLLIDE_DESCRIPTOR_RADIUS_MARGIN;

	MinX = (int)((pos.x - radius) / MAP_COORDS_METRES_PER_CELL);
	MaxX = (int)((pos.x + radius) / MAP_COORDS_METRES_PER_CELL);
	MinZ = (int)((pos.z - radius) / MAP_COORDS_METRES_PER_CELL);
	MaxZ = (int)((pos.z + radius) / MAP_COORDS_METRES_PER_CELL);

	if (MinX < 0)
	{
		MinX = 0;
		if (MaxX < MinX)
		{
			MaxX = MinX;
		}
	}
	if (MinZ < 0)
	{
		MinZ = 0;
		if (MaxZ < MinZ)
		{
			MaxZ = MinZ;
		}
	}

	ArrayIndex = 0;
	CurrentX = MinX;
	CurrentZ = MinZ;

	GMap*            map = &GGame::g_game->map;
	NewCollide::Obj* collide_obj = NEW(82) NewCollide::Obj(COLLIDE_DESCRIPTOR_CELL_RADIUS, &LHPoint(0.0f, 0.0f, 0.0f));

	array = (uint8_t*)LH3DMem::AllocClear((MaxX - MinX + 1) * (MaxZ - MinZ + 1));

	int index = 0;
	for (int cell_x = MinX; cell_x <= MaxX; cell_x++)
	{
		for (int cell_z = MinZ; cell_z <= MaxZ; cell_z++)
		{
			if (map->InBounds(cell_x, cell_z))
			{
				collide_obj->position.x =
					(float)(cell_x * COLLIDE_DESCRIPTOR_CELL_SIZE + COLLIDE_DESCRIPTOR_CELL_SIZE / 2);
				collide_obj->position.z =
					(float)(cell_z * COLLIDE_DESCRIPTOR_CELL_SIZE + COLLIDE_DESCRIPTOR_CELL_SIZE / 2);
				if (collide_obj->Collide(collide->obj))
				{
					array[index] = COLLIDE_DESCRIPTOR_CELL_COLLIDES;
					count++;
				}
			}
			index++;
		}
	}

	if (count == 0)
	{
		count = 1;
		array[(MaxX - MinX + 1) / 2 * (MaxZ - MinZ + 1) + (MaxZ - MinZ + 1) / 2] = COLLIDE_DESCRIPTOR_CELL_COLLIDES;
	}

	delete collide_obj;
	delete collide;
}

MapCell* NewCollideDescriptor::GetNext()
{
	int size = (MaxX - MinX + 1) * (MaxZ - MinZ + 1);
	while (true)
	{
		if (ArrayIndex >= size)
		{
			return NULL;
		}
		if (array[ArrayIndex] != 0)
		{
			MapCell* cell = GGame::g_game->map.ToMap(CurrentX, CurrentZ);
			ArrayIndex++;
			if (++CurrentZ > MaxZ)
			{
				CurrentZ = MinZ;
				if (++CurrentX > MaxX)
				{
					CurrentX = MinX;
				}
			}
			return cell;
		}
		ArrayIndex++;
		if (++CurrentZ > MaxZ)
		{
			CurrentZ = MinZ;
			if (++CurrentX > MaxX)
			{
				CurrentX = MinX;
			}
		}
	}
}
