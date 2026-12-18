#ifndef BW1_DECOMP_SOUND_TAG_INCLUDED_H
#define BW1_DECOMP_SOUND_TAG_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint16_t, uint32_t */

#include <chlasm/AudioSFX.h>                      /* For enum AUDIO_SFX_BANK_TYPE */
#include <chlasm/LHSample.h>                      /* For enum LH_SAMPLE */
#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>     /* For struct LHListNode */

#include "LocalBase.h" /* For struct LocalBase */
#include "Terrain.h"   /* For enum ATMOS_TYPE */

// Forward Declares

class Base;
class GameThingWithPos;
struct MapCoords;
class LH_AudioBank;

class SoundTag : public LocalBase
{
public:
	LHListNode<SoundTag> next;
	GameThingWithPos*    AttachedThing;
	LHPoint              field_0x10;
	LHPoint              field_0x1c;
	uint32_t             Sample;
	uint32_t             BankIndex;
	bool                 field_0x30;
	bool32_t             IsAtmospheric;
	uint32_t             field_0x38[0x2];
	int                  field_0x40[0x3];
	bool32_t             Active;
	uint16_t             field_0x50;

	// Override methods

	// BW1W120 0071e3c0 BW1M119 0151c1b0
	virtual ~SoundTag();
	// BW1W120 0071ecb0 BW1M119 0151b5d0
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0071ec90 BW1M119 0151b650
	virtual bool32_t Get3DSoundPos(LHPoint* pos);

	// Static methods

	// BW1W120 0071e5f0 BW1M119 01031110
	static void ProcessSoundTags();

	// BW1W120 0071e840 BW1M119 0151bd10
	static SoundTag* Create(GameThingWithPos* thing, unsigned long sample, bool follow, unsigned long play_type,
	                        unsigned long loop_count, bool32_t doppler, bool32_t positional,
	                        AUDIO_SFX_BANK_TYPE bank_type, int delay);
	// BW1W120 0071e8c0 BW1M119 0151bbf0
	static SoundTag* Create(GameThingWithPos* thing, const LHPoint& offset, unsigned long sample, bool follow,
	                        unsigned long play_type, unsigned long loop_count, bool32_t doppler, bool32_t positional,
	                        AUDIO_SFX_BANK_TYPE bank_type, int delay);
	// BW1W120 0071e920 BW1M119 0151ba70
	static SoundTag* Create(const LHPoint& pos, unsigned long sample, bool follow, unsigned long play_type,
	                        unsigned long loop_count, bool32_t doppler, bool32_t positional, ATMOS_TYPE atmos_type,
	                        int delay);
	// BW1W120 0071ea40 BW1M119 0109dc20
	static SoundTag* Create(const LHPoint& pos, unsigned long sample, bool follow, unsigned long play_type,
	                        unsigned long loop_count, bool32_t doppler, bool32_t positional,
	                        AUDIO_SFX_BANK_TYPE bank_type, int delay);
	// BW1W120 0071eb60 BW1M119 0109c5e0
	static SoundTag* Create(const MapCoords& coords, unsigned long sample, bool follow, unsigned long play_type,
	                        unsigned long loop_count, bool32_t doppler, bool32_t positional,
	                        AUDIO_SFX_BANK_TYPE bank_type, int delay);
	// BW1W120 0071ebe0 BW1M119 0151b7f0
	static void Remove(GameThingWithPos* thing, unsigned long sample, AUDIO_SFX_BANK_TYPE bank_type);
	// BW1W120 0071ec30 BW1M119 0151b6d0
	static void Remove(GameThingWithPos* thing, unsigned long sample, AUDIO_SFX_BANK_TYPE bank_type,
	                   bool32_t stop_playing);
	// BW1W120 0071ed40 BW1M119 010a05d0
	static LH_SAMPLE GetRandomSample(LH_SAMPLE first, unsigned long count);

	// Constructors

	// BW1W120 0071e300 BW1M119 0151c580
	SoundTag(GameThingWithPos* param_1, const LHPoint& param_2, uint32_t param_3, bool param_4, uint32_t param_5,
	         uint32_t param_6, int param_7, int param_8, AUDIO_SFX_BANK_TYPE param_9, int param_10);

	// Non-virtual methods

	// BW1W120 0071e4f0 BW1M119 010a21f0
	void Set(GameThingWithPos* param_1, const LHPoint& param_2, const LHPoint& param_3, uint32_t param_4, bool param_5,
	         uint32_t param_6, uint32_t param_7, int param_8, int param_9, uint32_t param_10, int param_11,
	         int param_12);
	// BW1W120 0071ecd0 BW1M119 0151b4e0
	bool32_t CreateSoundTagForDeadObject();
	// BW1W120 0071e760 BW1M119 0151be30
	void CheckDelay();
	// BW1W120 0071e610 BW1M119 01001e60
	LH_AudioBank* GetBank() const;
	// BW1W120 0071e640 BW1M119 0151c060
	void SetActive(bool32_t active);
	// BW1W120 0071e680 BW1M119 01031190
	void Process();
	// BW1W120 0071ed60 BW1M119 inlined
	bool32_t Matches(GameThingWithPos* thing, unsigned long sample, AUDIO_SFX_BANK_TYPE bank_type) const;
};

#endif /* BW1_DECOMP_SOUND_TAG_INCLUDED_H */
