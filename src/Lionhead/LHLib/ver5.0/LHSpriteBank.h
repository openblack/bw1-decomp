#ifndef BW1_DECOMP_LHSPRITEBANK_INCLUDED_H
#define BW1_DECOMP_LHSPRITEBANK_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LHLib/ver5.0/LHReturn.h> /* For enum LH_RETURN */

struct LHRegion;
struct LHSprite;

#define LH_SPRITE_SCALE_FULL 100
#define LH_SPRITE_NO_PART    -1

class LHSpritePart
{
public:
	unsigned long Flags;   /* 0x0 */
	short         XOffset; /* 0x4 */
	short         YOffset; /* 0x6 */
	LHSprite*     Sprite;  /* 0x8 */

	// BW1W120 007f04d0 BW1M119 0115c5e0 (LHCombined Release)
	void DrawCol(long x, long y, unsigned short scale);
	// BW1W120 007f05f0 BW1M119 0115c3a0 (LHCombined Release)
	void DrawCol(long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f0750 BW1M119 0115c280 (LHCombined Release)
	void Draw16(long x, long y, unsigned short scale);
	// BW1W120 007f0830 BW1M119 0115c160 (LHCombined Release)
	void Draw16(long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f0910 BW1M119 0115c050 (LHCombined Release)
	void Draw24(long x, long y, unsigned short scale);
	// BW1W120 007f09f0 BW1M119 0115bf40 (LHCombined Release)
	void Draw24(long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f0ad0 BW1M119 0115be20 (LHCombined Release)
	void Draw24To16(long x, long y, unsigned short scale);
	// BW1W120 007f0bb0 BW1M119 0115bd00 (LHCombined Release)
	void Draw24To16(long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f0c90 BW1M119 0115bb80 (LHCombined Release)
	void Draw24Col(long x, long y, unsigned short scale);
	// BW1W120 007f0da0 BW1M119 0115b900 (LHCombined Release)
	void Draw24Col(long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f0eb0 BW1M119 0115b840 (LHCombined Release)
	void GetBoundingRegion(LHRegion* region, long x, long y);
};
static_assert(sizeof(LHSpritePart) == 0xc, "Data type is of wrong size");

class LHSpriteFrame
{
public:
	LHSpritePart* Parts;     /* 0x0 */
	long          NoParts;   /* 0x4 */
	uint32_t      field_0x8; /* 0x8 */
	uint32_t      field_0xc; /* 0xc */

	// BW1W120 007f0ef0 BW1M119 0115b7a0 (LHCombined Release)
	void DrawCol(long x, long y, unsigned short scale);
	// BW1W120 007f0f30 BW1M119 0115b6f0 (LHCombined Release)
	void DrawCol(long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f0f70 BW1M119 0115b650 (LHCombined Release)
	void Draw16(long x, long y, unsigned short scale);
	// BW1W120 007f0fb0 BW1M119 0115b5a0 (LHCombined Release)
	void Draw16(long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f0ff0 BW1M119 0115b500 (LHCombined Release)
	void Draw24(long x, long y, unsigned short scale);
	// BW1W120 007f1030 BW1M119 0115b450 (LHCombined Release)
	void Draw24(long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f1070 BW1M119 0115b3b0 (LHCombined Release)
	void Draw24To16(long x, long y, unsigned short scale);
	// BW1W120 007f10b0 BW1M119 0115b300 (LHCombined Release)
	void Draw24To16(long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f10f0 BW1M119 0115b260 (LHCombined Release)
	void Draw24Col(long x, long y, unsigned short scale);
	// BW1W120 007f1130 BW1M119 0115b1b0 (LHCombined Release)
	void Draw24Col(long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f1170 BW1M119 0115b0b0 (LHCombined Release)
	void GetBoundingRegion(LHRegion* region, long x, long y);
	// BW1W120 007f11f0 BW1M119 0115b020 (LHCombined Release)
	void GetPartBoundingRegion(LHRegion* region, long part, long x, long y);
	// BW1W120 007f1220 BW1M119 0115aef0 (LHCombined Release)
	long GetPartCollision(long x, long y);
	// BW1W120 007f12a0 BW1M119 0115aea0 (LHCombined Release)
	LHSprite* GetSpritePtr(long part);
	// BW1W120 007f12b0 BW1M119 0115ae40 (LHCombined Release)
	void GetSpritePtrOffsets(long* x, long* y, long part);
};
static_assert(sizeof(LHSpriteFrame) == 0x10, "Data type is of wrong size");

struct LHSequenceBank
{
	uint32_t field_0x0; /* 0x0 */
	uint32_t field_0x4; /* 0x4 */
	long     NoFrames;  /* 0x8 */
	char     Name[64];  /* 0xc */
};

class LHSpriteFrameBank
{
public:
	LHSpriteFrame* Frames;    /* 0x0 */
	uint32_t       field_0x4; /* 0x4 */
	long           NoFrames;  /* 0x8 */
	char           Name[64];  /* 0xc */

	// BW1W120 007f12e0 BW1M119 0115ada0 (LHCombined Release)
	void Setup(LHSequenceBank* sequence_bank, LHSpriteFrame* frames);
	// BW1W120 007f1320 BW1M119 0115ad30 (LHCombined Release)
	void DrawCol(long frame, long x, long y, unsigned short scale);
	// BW1W120 007f1350 BW1M119 0115acb0 (LHCombined Release)
	void DrawCol(long frame, long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f1380 BW1M119 0115ac40 (LHCombined Release)
	void Draw16(long frame, long x, long y, unsigned short scale);
	// BW1W120 007f13b0 BW1M119 0115abc0 (LHCombined Release)
	void Draw16(long frame, long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f13e0 BW1M119 0115ab50 (LHCombined Release)
	void Draw24(long frame, long x, long y, unsigned short scale);
	// BW1W120 007f1410 BW1M119 0115aad0 (LHCombined Release)
	void Draw24(long frame, long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f1440 BW1M119 0115aa60 (LHCombined Release)
	void Draw24To16(long frame, long x, long y, unsigned short scale);
	// BW1W120 007f1470 BW1M119 0115a9e0 (LHCombined Release)
	void Draw24To16(long frame, long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f14a0 BW1M119 0115a970 (LHCombined Release)
	void Draw24Col(long frame, long x, long y, unsigned short scale);
	// BW1W120 007f14d0 BW1M119 0115a8f0 (LHCombined Release)
	void Draw24Col(long frame, long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f1500 BW1M119 0115a870 (LHCombined Release)
	void GetBoundingRegion(LHRegion* region, long frame, long x, long y);
	// BW1W120 007f1530 BW1M119 0115a7e0 (LHCombined Release)
	void GetFramePartBoundingRegion(LHRegion* region, long frame, long part, long x, long y);
	// BW1W120 007f1560 BW1M119 0115a770 (LHCombined Release)
	long GetPartCollision(long frame, long x, long y);
	// BW1W120 007f1580 BW1M119 0115a700 (LHCombined Release)
	LHSprite* GetSpritePtr(long frame, long part);
	// BW1W120 007f15a0 BW1M119 0115a6b0 (LHCombined Release)
	LHSpritePart* GetSpritePart(long frame, long part);
	// BW1W120 007f15c0 BW1M119 0115a630 (LHCombined Release)
	void GetSpritePtrOffsets(long* x, long* y, long frame, long part);
};
static_assert(sizeof(LHSpriteFrameBank) == 0x4c, "Data type is of wrong size");

class LHMultiSpriteBank
{
public:
	LHSpriteFrameBank* Banks;  /* 0x0 */
	LHSpriteFrame*     Frames; /* 0x4 */
	LHSpritePart*      Parts;  /* 0x8 */

	// BW1W120 007f15f0 BW1M119 0115a5e0 (LHCombined Release)
	void Setup();
	// BW1W120 007f1600 BW1M119 0115a570 (LHCombined Release)
	void Set(LHSpriteFrameBank* banks, LHSpriteFrame* frames, LHSpritePart* parts);
	// BW1W120 007f1620 BW1M119 0115a4b0 (LHCombined Release)
	LH_RETURN CloseDown();
	// BW1W120 007f1670 BW1M119 0115a430 (LHCombined Release)
	void DrawCol(unsigned long bank, long frame, long x, long y, unsigned short scale);
	// BW1W120 007f16a0 BW1M119 0115a3b0 (LHCombined Release)
	void DrawCol(unsigned long bank, long frame, long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f16d0 BW1M119 0115a330 (LHCombined Release)
	void Draw16(unsigned long bank, long frame, long x, long y, unsigned short scale);
	// BW1W120 007f1700 BW1M119 0115a2b0 (LHCombined Release)
	void Draw16(unsigned long bank, long frame, long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f1730 BW1M119 0115a230 (LHCombined Release)
	void Draw24(unsigned long bank, long frame, long x, long y, unsigned short scale);
	// BW1W120 007f1760 BW1M119 0115a1b0 (LHCombined Release)
	void Draw24(unsigned long bank, long frame, long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f1790 BW1M119 0115a130 (LHCombined Release)
	void Draw24To16(unsigned long bank, long frame, long x, long y, unsigned short scale);
	// BW1W120 007f17c0 BW1M119 0115a0b0 (LHCombined Release)
	void Draw24To16(unsigned long bank, long frame, long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f17f0 BW1M119 0115a030 (LHCombined Release)
	void Draw24Col(unsigned long bank, long frame, long x, long y, unsigned short scale);
	// BW1W120 007f1820 BW1M119 01159fb0 (LHCombined Release)
	void Draw24Col(unsigned long bank, long frame, long x, long y, unsigned long flags, unsigned short scale);
	// BW1W120 007f1850 BW1M119 01159f20 (LHCombined Release)
	void GetBoundingRegion(LHRegion* region, unsigned long bank, long frame, long x, long y);
	// BW1W120 007f1880 BW1M119 01159e90 (LHCombined Release)
	void GetFramePartBoundingRegion(LHRegion* region, unsigned long bank, long frame, long part, long x, long y);
	// BW1W120 007f18b0 BW1M119 01159e10 (LHCombined Release)
	long GetPartCollision(unsigned long bank, long frame, long x, long y);
	// BW1W120 007f18e0 BW1M119 01159dc0 (LHCombined Release)
	long GetNoFrames(unsigned long bank);
	// BW1W120 007f1900 BW1M119 01159d50 (LHCombined Release)
	LHSprite* GetSpritePtr(unsigned long bank, long frame, long part);
	// BW1W120 007f1930 BW1M119 01159ce0 (LHCombined Release)
	LHSpritePart* GetSpritePart(unsigned long bank, long frame, long part);
	// BW1W120 007f1960 BW1M119 01159c60 (LHCombined Release)
	void GetSpritePtrOffsets(long* x, long* y, unsigned long bank, long frame, long part);
};
static_assert(sizeof(LHMultiSpriteBank) == 0xc, "Data type is of wrong size");

#endif /* BW1_DECOMP_LHSPRITEBANK_INCLUDED_H */
