#ifndef BW1_DECOMP_MAP_INCLUDED_H
#define BW1_DECOMP_MAP_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint16_t, uint32_t, uint8_t */

#include <chlasm/Enum.h>                      /* For enum OBJECT_TYPE */
#include <Lionhead/LHLib/ver5.0/LHListHead.h> /* For struct LHListHead */

#include "Base.h"      /* For struct Base */
#include "MapCoords.h" /* For enum COLLIDE_TYPE */
#include "Object.h"    /* For class Object */

#define MAP_SIZE 0x200

// Forward Declares

class Fixed;
class GameArea;
struct MapCellIterator;
struct SafeMapCellIterator;
struct LH3DColor;
struct LHPoint;

struct MapCell
{
	Object* FirstObjectMobile; /* 0x0 */
	Object* FirstObjectFixed;

	// Constructors

	// BW1W120 inlined BW1M119 01560980
	MapCell()
	{
		FirstObjectFixed = NULL;
		FirstObjectMobile = NULL;
	}

	// Destructors

	// BW1W120 00601150 BW1M119 01568ee0
	~MapCell();

	// Static methods

	// BW1W120 00601510 BW1M119 0100cb60
	static bool32_t DoesObjectTypeCountAsFixed(OBJECT_TYPE type);

	// Non-virtual methods

	// BW1W120 00601180 BW1M119 null
	int RemoveDuplicateObjects(float distance);
	// BW1W120 00601290 BW1M119 null
	void DeleteAllObjects();
	// BW1W120 00601b60 BW1M119 01056a30
	void SetFirstObjectMobile(Object* object);
	// BW1W120 00601b70 BW1M119 015c0530
	void SetFirstObjectFixed(Object* object);
	// BW1W120 00601380 BW1M119 0156aec0
	void Clean();
	// BW1W120 006015e0 BW1M119 01014dc0
	Object* FindTypeOnMap(OBJECT_TYPE type, Object* object) const;
	// BW1W120 00601b80 BW1M119 01056e70
	uint32_t GetX() const;
	// BW1W120 00601ba0 BW1M119 01056fe0
	uint32_t GetZ() const;
	// BW1W120 00601690 BW1M119 01568c20
	Fixed* FindFixedOnMap(Object* object);
	// BW1W120 00601b10 BW1M119 null
	Object* FindObject(Object* object);
	// BW1W120 inlined BW1M119 013dcd10
	MapCellIterator GetFirstIterator() const;
	// BW1W120 inlined BW1M119 01029100
	MapCoords GetMapCoords();
	// BW1W120 inlined BW1M119 01029d80
	Object* GetFirstObjectFixed() const { return FirstObjectFixed; }
	// BW1W120 inlined BW1M119 0117d3e0
	Object* GetFirstObjectMobile() const { return FirstObjectMobile; }
	// BW1W120 00601bc0 BW1M119 0111edf0
	int Collide(COLLIDE_TYPE type);
	// BW1W120 00601bd0 BW1M119 010345f0
	int Collide();
	// BW1W120 00601cc0 BW1M119 null
	int Collide(const MapCoords& coords, COLLIDE_TYPE type);
	// BW1W120 00601ce0 BW1M119 01028fe0
	int Collide(const MapCoords& coords);
	// BW1W120 00601ea0 BW1M119 01301820
	bool32_t IsFixed();
	// BW1W120 00601e00 BW1M119 0102d430
	bool32_t InBounds() const;
	// BW1W120 00601d10 BW1M119 01506b50
	uint32_t CollideWithFixe(const MapCoords& coords);
	// BW1W120 00601dc0 BW1M119 null
	uint32_t CollideWithFixe(const MapCoords& coords, COLLIDE_TYPE type);
	// BW1W120 00601de0 BW1M119 null
	bool32_t IsField() const;
	// BW1W120 00601880 BW1M119 015687d0
	void ShowMapCell(LH3DColor* colour);
};

struct MapCellIterator
{
	Object*        object; /* 0x0 */
	bool32_t       IsFixed;
	const MapCell* cell;

	// Non-virtual methods

	// BW1W120 inlined BW1M119 010d0fb0
	Object* operator->() { return object; }
	// BW1W120 inlined BW1M119 011474a0
	operator Object*() { return object; }
	// BW1W120 inlined BW1M119 inlined
	void operator++()
	{
		object = object->GetMapChild(*cell);
		MoveToMobileObsIfNeededAndPoss();
	}
	// BW1W120 006827e0 BW1M119 0102f190
	void MoveToMobileObsIfNeededAndPoss()
	{
		if (object == NULL && IsFixed)
		{
			object = cell->FirstObjectMobile;
			IsFixed = false;
		}
	}
};

inline MapCellIterator MapCell::GetFirstIterator() const
{
	MapCellIterator iter;
	iter.object = FirstObjectFixed;
	iter.IsFixed = true;
	iter.cell = this;
	iter.MoveToMobileObsIfNeededAndPoss();
	return iter;
}

static_assert(sizeof(MapCellIterator) == 0xc, "MapCellIterator size is incorrect");

struct SafeMapCellIterator : public MapCellIterator
{
	Object* next;

	// BW1W120 007252d0 BW1M119 01526fa0
	void SafeMoveToMobileObsIfNeededAndPoss();
};

static_assert(sizeof(SafeMapCellIterator) == 0x10, "SafeMapCellIterator size is incorrect");

class GMap : public Base
{
public:
	uint8_t              Dirty : 1; /* 0x8 */
	uint8_t              Initialised : 1;
	uint8_t              field_0x9[0x3];
	uint32_t             CellExtentZx[0x2];
	uint32_t             SizeX;
	uint32_t             SizeZ;
	uint32_t             UnitsPerCell[0x3];
	uint32_t             BlocksPerCell;
	uint32_t             BlockSize[0x3];
	uint32_t             CellsPerLandBlock;
	uint8_t              field_0x3c[0x4];
	uint32_t             Flags;
	MapCell              cells[MAP_SIZE][MAP_SIZE];
	uint16_t             InfluenceX;
	uint8_t              field_0x200046[0x2];
	LHListHead<GameArea> Areas;

	// Constructors

	// BW1W120 00601080 BW1M119 015697d0
	GMap();

	// Destructors

	// BW1W120 006010f0 BW1M119 01568da0
	virtual ~GMap();

	// Static methods

	// BW1W120 00601ae0 BW1M119 null
	static void UpdateAllLandBlocks();
	// BW1W120 00601e80 BW1M119 null
	static long GetCollideStep();

	// Non-virtual methods

	// BW1W120 00601330 BW1M119 null
	void DeleteAllObjects();
	// BW1W120 006013d0 BW1M119 01562a20
	void Clean();
	// BW1W120 00601420 BW1M119 null
	void Update(int);
	// BW1W120 00601430 BW1M119 null
	bool32_t IsAreaClear(unsigned short x, unsigned short z, int count, int);
	// BW1W120 006014c0 BW1M119 011c6cb0
	bool32_t Init(unsigned long x_size, unsigned long z_size, unsigned long flags);
	// BW1W120 006016d0 BW1M119 0155b770
	void UpdateControlMap();
	// BW1W120 00601780 BW1M119 null
	int CalculateAlignment(const MapCoords& pos);
	// BW1W120 00601820 BW1M119 01568560
	void CalculateMapInfluence();
	// BW1W120 00601850 BW1M119 01090d60
	void CalculateMapInfluenceX();
	// BW1W120 00601e40 BW1M119 null
	bool32_t InBounds(const LHPoint& point);
	// BW1W120 00612690 BW1M119 0104c5d0
	bool32_t InBounds(long x, long z) const
	{
		return (unsigned long)x < CellExtentZx[1] && (unsigned long)z < CellExtentZx[0];
	}
	// BW1W120 00612660 BW1M119 0150df10
	MapCell* ToMap(long cell_x, long cell_z)
	{
		if (!InBounds(cell_x, cell_z))
		{
			return NULL;
		}
		return &cells[0][cell_x * CellExtentZx[0] + cell_z];
	}
	// BW1W120 inlined BW1M119 0104c500
	long ToMapPos(long cell_x, long cell_z) const { return cell_x * CellExtentZx[0] + cell_z; }
#ifdef VERSION_BW1WCI
	// BW1WCI 0062a030 BW1MCI119 inlined
	bool IsPositionBlocked(long x, long z);
#endif

	// Override methods

	// BW1W120 00601770 BW1M119 0155b960
	virtual void Dump();
};

static_assert(sizeof(GMap) == 0x200050, "GMap size is incorrect");

#endif /* BW1_DECOMP_MAP_INCLUDED_H */
