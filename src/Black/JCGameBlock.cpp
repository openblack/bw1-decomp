#include "JCGameBlock.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland */
#include <string.h>                                  /* For memcpy */

#include <Lionhead/LH3DLib/development/LH3DMem.h> /* For LH3DMem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>          /* For NEW */

#include "Map.h"    /* For struct MapCell */
#include "Object.h" /* For class Object */

GameBlock  GameBlock::Everywhere;
GameBlock* GameBlocks[LAND_BLOCKS_SIDE][LAND_BLOCKS_SIDE];

void GameBlock::Reset()
{
	size = 0;
	LastInserted = NULL;
	LastRemoved = NULL;
}

GameBlock::GameBlock()
{
	size = 0;
	capacity = GAME_BLOCK_INITIAL_CAPACITY;
	array = (Object**)LH3DMem::AllocClear(capacity * sizeof(Object*));
	LastInserted = NULL;
	LastRemoved = NULL;
}

GameBlock::~GameBlock()
{
	if (array != NULL)
	{
		LH3DMem::Free(array);
		array = NULL;
	}
	size = 0;
	capacity = 0;
	LastInserted = NULL;
	LastRemoved = NULL;
}

void GameBlock::Open()
{
	Everywhere.Reset();
	for (int x = 0; x < LAND_BLOCKS_SIDE; x++)
	{
		for (int z = 0; z < LAND_BLOCKS_SIDE; z++)
		{
			GameBlocks[x][z] = NULL;
			int index = LH3DIsland::GetIndex(x, z);
			if (index != 0 && LH3DIsland::g_ptr_blocks[index] != NULL)
			{
				GameBlocks[x][z] = NEW(70) GameBlock;
			}
		}
	}
}

void GameBlock::Close()
{
	Everywhere.Reset();
	for (int x = 0; x < LAND_BLOCKS_SIDE; x++)
	{
		for (int z = 0; z < LAND_BLOCKS_SIDE; z++)
		{
			if (GameBlocks[x][z] != NULL)
			{
				delete GameBlocks[x][z];
			}
			GameBlocks[x][z] = NULL;
		}
	}
}

void GameBlock::Insert(Object* object, MapCell* cell)
{
	if (object == NULL || cell == NULL)
	{
		return;
	}
	int      block_x = cell->GetX() >> 4;
	int      block_z = cell->GetZ() >> 4;
	bool32_t everywhere = false;
	if (block_x < 0 || block_x > LAND_BLOCKS_SIDE - 1 || block_z < 0 || block_z > LAND_BLOCKS_SIDE - 1)
	{
		everywhere = true;
	}
	else if (GameBlocks[block_x][block_z] == NULL)
	{
		everywhere = true;
	}
	if (everywhere)
	{
		Everywhere.Insert(object);
	}
	else
	{
		GameBlocks[block_x][block_z]->Insert(object);
	}
}

void GameBlock::Remove(Object* obj, MapCell* cell)
{
	if (obj == NULL || cell == NULL)
	{
		return;
	}
	int      block_x = cell->GetX() >> 4;
	int      block_z = cell->GetZ() >> 4;
	bool32_t everywhere = false;
	if (block_x < 0 || block_x > LAND_BLOCKS_SIDE - 1 || block_z < 0 || block_z > LAND_BLOCKS_SIDE - 1)
	{
		everywhere = true;
	}
	else if (GameBlocks[block_x][block_z] == NULL)
	{
		everywhere = true;
	}
	if (everywhere)
	{
		Everywhere.Remove(obj);
	}
	else
	{
		GameBlocks[block_x][block_z]->Remove(obj);
	}
}

void GameBlock::Insert(Object* obj)
{
	LastRemoved = NULL;
	if (LastInserted == obj)
	{
		return;
	}
	if (size == capacity)
	{
		uint32_t new_capacity = capacity + GAME_BLOCK_GROW_AMOUNT;
		Object** new_array = (Object**)LH3DMem::AllocClear(new_capacity * sizeof(Object*));
		memcpy(new_array, array, capacity * sizeof(Object*));
		LH3DMem::Free(array);
		array = new_array;
		capacity = new_capacity;
	}
	array[size] = obj;
	size++;
	LastInserted = obj;
}

void GameBlock::Remove(Object* obj)
{
	LastInserted = NULL;
	if (LastRemoved == obj)
	{
		return;
	}
	if (size == 1)
	{
		array[0] = NULL;
	}
	else
	{
		int found = -1;
		for (int i = 0; i < size; i++)
		{
			if (array[i] == obj)
			{
				found = i;
				break;
			}
		}
		int last = size - 1;
		if (found != -1 && found != last)
		{
			array[found] = array[last];
		}
	}
	size--;
	LastRemoved = obj;
}

void GameBlock::Clean()
{
	Everywhere.Reset();
	for (int x = 0; x < LAND_BLOCKS_SIDE; x++)
	{
		for (int z = 0; z < LAND_BLOCKS_SIDE; z++)
		{
			if (GameBlocks[x][z] != NULL)
			{
				GameBlocks[x][z]->Reset();
			}
		}
	}
}
