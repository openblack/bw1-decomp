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

class GameThingWithPos;
struct MapCoords;
class LH_AudioBank;

class SoundTag : public LocalBase
{
public:
	LHListNode<SoundTag> next;
	GameThingWithPos*    AttachedThing;
	LHPoint              Pos;
	LHPoint              Offset;
	uint32_t             Sample;
	uint32_t             BankIndex;
	bool                 Follow;
	bool32_t             IsAtmospheric;
	uint32_t             PlayType;
	uint32_t             LoopCount;
	bool32_t             Doppler;
	bool32_t             Positional;
	int                  Delay;
	bool32_t             Active;
	uint16_t             TurnsElapsed;

	// Override methods

	// BW1W120 0071e5a0 BW1M119 0151c1b0
	virtual ~SoundTag();
	// BW1W120 0071ecb0 BW1M119 0151b5d0
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0071ec90 BW1M119 0151b650
	virtual bool32_t Get3DSoundPos(LHPoint* pos);

	// BW1W120 0071e5f0 BW1M119 01031110
	static void ProcessSoundTags();

	// BW1W120 0071e840 BW1M119 0151bd10
	static SoundTag* Create(GameThingWithPos* thing, unsigned long sample, bool follow, unsigned long play_type,
	                        unsigned long loop_count, bool32_t doppler, bool32_t positional,
	                        AUDIO_SFX_BANK_TYPE bank_type, bool32_t delay);
	// BW1W120 0071e8c0 BW1M119 0151bbf0
	static SoundTag* Create(GameThingWithPos* thing, const LHPoint& offset, unsigned long sample, bool follow,
	                        unsigned long play_type, unsigned long loop_count, bool32_t doppler, bool32_t positional,
	                        AUDIO_SFX_BANK_TYPE bank_type, bool32_t delay);
	// BW1W120 0071e920 BW1M119 0151ba70
	static SoundTag* Create(const LHPoint& pos, unsigned long sample, bool follow, unsigned long play_type,
	                        unsigned long loop_count, bool32_t doppler, bool32_t positional, ATMOS_TYPE atmos_type,
	                        bool32_t delay);
	// BW1W120 0071ea40 BW1M119 0109dc20
	static SoundTag* Create(const LHPoint& pos, unsigned long sample, bool follow, unsigned long play_type,
	                        unsigned long loop_count, bool32_t doppler, bool32_t positional,
	                        AUDIO_SFX_BANK_TYPE bank_type, bool32_t delay);
	// BW1W120 0071eb60 BW1M119 0109c5e0
	static SoundTag* Create(const MapCoords& coords, unsigned long sample, bool follow, unsigned long play_type,
	                        unsigned long loop_count, bool32_t doppler, bool32_t positional,
	                        AUDIO_SFX_BANK_TYPE bank_type, bool32_t delay);
	// BW1W120 0071ebe0 BW1M119 0151b7f0
	static void Remove(GameThingWithPos* thing, unsigned long sample, AUDIO_SFX_BANK_TYPE bank_type);
	// BW1W120 0071ec30 BW1M119 0151b6d0
	static void Remove(GameThingWithPos* thing, unsigned long sample, AUDIO_SFX_BANK_TYPE bank_type,
	                   bool32_t stop_playing);
	// BW1W120 0071ed40 BW1M119 010a05d0
	static LH_SAMPLE GetRandomSample(LH_SAMPLE first, unsigned long count);

	// BW1W120 0071e300 BW1M119 0151c580
	SoundTag(GameThingWithPos* thing, const LHPoint& offset, unsigned long sample, bool follow, unsigned long play_type,
	         unsigned long loop_count, bool32_t doppler, bool32_t positional, AUDIO_SFX_BANK_TYPE bank_type,
	         bool32_t delay);
	// BW1W120 0071e3e0 BW1M119 010a2060
	SoundTag(const LHPoint& pos, unsigned long sample, bool follow, unsigned long play_type, unsigned long loop_count,
	         bool32_t doppler, bool32_t positional, AUDIO_SFX_BANK_TYPE bank_type, bool32_t delay);
	// BW1W120 0071e460 BW1M119 0151c3d0
	SoundTag(const LHPoint& pos, unsigned long sample, bool follow, unsigned long play_type, unsigned long loop_count,
	         bool32_t doppler, bool32_t positional, ATMOS_TYPE atmos_type, bool32_t delay);

	// Non-virtual methods

	// BW1W120 0071e4f0 BW1M119 010a21f0
	void Set(GameThingWithPos* thing, const LHPoint& pos, const LHPoint& offset, unsigned long sample, bool follow,
	         unsigned long play_type, unsigned long loop_count, bool32_t doppler, bool32_t positional,
	         unsigned long bank_index, bool32_t delay, bool32_t is_atmospheric);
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
