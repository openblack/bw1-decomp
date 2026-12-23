#ifndef BW1_DECOMP_JC_MISC_INCLUDED_H
#define BW1_DECOMP_JC_MISC_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint8_t */

#include <Lionhead/LH3DLib/development/LH3DMem.h> /* For LH3DMem::Free */
#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "TattooInfo.h" /* For struct TattooInfo */

#define GTATTOO_PLAYERS 8
#define GTATTOO_SLOTS   8
#define GTATTOO_SIZE    64
#define GTATTOO_DATA_SIZE                                                                                              \
	(GTATTOO_SIZE * GTATTOO_SIZE + (GTATTOO_SIZE / 2) * (GTATTOO_SIZE / 2) + (GTATTOO_SIZE / 4) * (GTATTOO_SIZE / 4) + \
	 (GTATTOO_SIZE / 8) * (GTATTOO_SIZE / 8) + (GTATTOO_SIZE / 16) * (GTATTOO_SIZE / 16))

#define FLYING_OBJECTS_LIST_SIZE      14
#define FLYING_OBJECTS_INDEX_HELD     1
#define FLYING_OBJECTS_INDEX_CREATURE 2
#define FLYING_OBJECTS_CELL_SIZE      10.0f

class Creature;
struct HBITMAP__;
class LH3DSurfDesc;
struct LH3DTexture;

class GTattoo
{
public:
	uint8_t* Data[GTATTOO_SLOTS]; /* 0x0 */

	// BW1W120 005df310 BW1M119 0137a190
	static void Draw(long flip, long rotate, LH3DTexture* skin, float x, float y, float scale, long player,
	                 TattooInfo* info, int index, unsigned char* data);
	// BW1W120 005df4a0 BW1M119 01379ca0
	static void AddDefaultTattoo(long player, long tattoo, long slot, LH3DSurfDesc* surface);
	// BW1W120 005df570 BW1M119 01379b20
	static void AddCompressTattoo(long player, long slot, unsigned char* data);

	// BW1W120 inlined BW1M119 0137cb70
	GTattoo()
	{
		for (int i = 0; i < GTATTOO_SLOTS; i++)
		{
			Data[i] = NULL;
		}
	}
	// BW1W120 inlined BW1M119 0137cad0
	~GTattoo()
	{
		for (int i = 0; i < GTATTOO_SLOTS; i++)
		{
			if (Data[i] != NULL)
			{
				LH3DMem::Free(Data[i]);
				Data[i] = NULL;
			}
		}
	}
};
static_assert(sizeof(GTattoo) == 0x20, "Data type is of wrong size");

class CompressTattoo
{
public:
	uint32_t Size;                   /* 0x0 */
	uint8_t  NumBlocks;              /* 0x4 */
	uint8_t  UsedSlots;              /* 0x5 */
	uint32_t Offsets[GTATTOO_SLOTS]; /* 0x8 */

	// BW1W120 005de010 BW1M119 0137c530
	static uint32_t* Create(Creature* creature);

	// BW1W120 005de1a0 BW1M119 inlined
	void CompressBlock(uint8_t* dest, uint8_t* source);
};
static_assert(sizeof(CompressTattoo) == 0x28, "Data type is of wrong size");

struct FlyingObjects
{
	LHPoint Pos;    /* 0x0 */
	float   Radius; /* 0xc */

	// BW1W120 00d19a48 BW1M119 01b1de6c
	static FlyingObjects g_list[FLYING_OBJECTS_LIST_SIZE];

	// BW1W120 inlined BW1M119 01003700
	static FlyingObjects* Getg_list() { return g_list; }
	// BW1W120 005df1b0 BW1M119 0102d0b0
	static void Add(LHPoint* pos, long index, float radius);
};

// BW1W120 005de1e0 BW1M119 0137c370
void SaveAsRaw(LH3DSurfDesc* surface, char* alpha_path, char* colour_path);
// BW1W120 005de490 BW1M119 0137bcd0
void LoadBMPSymbol(HBITMAP__* bitmap, uint8_t* symbol);

#endif /* BW1_DECOMP_JC_MISC_INCLUDED_H */
