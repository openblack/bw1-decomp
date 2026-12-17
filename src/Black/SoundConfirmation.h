#ifndef BW1_DECOMP_SOUND_CONFIRMATION_INCLUDED_H
#define BW1_DECOMP_SOUND_CONFIRMATION_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <re_common.h> /* For bool32_t */

#include "Base.h" /* For struct Base */

#define CONFIRMATION_SAMPLE_VOLUME     100
#define CONFIRMATION_SAMPLE_PAN_CENTRE 90
#define CONFIRMATION_SLOWDOWN_TURNS    100

class LH_SamplePlayOptions;

class GConfirmation : public Base
{
public:
	float*                Value;
	float                 Range;
	uint32_t              field_0x10;
	uint32_t              LastSlowdownTurn;
	bool32_t              Active;
	uint32_t              LastPlayTurn;
	LH_SamplePlayOptions* PlayOptions;

	// BW1W120 0071a4d0 BW1M119 01514a80
	GConfirmation();

	// BW1W120 0071a560 BW1M119 01514920
	static void Init();
	// BW1W120 0071a5f0 BW1M119 015148c0
	static void Close();
	// BW1W120 0071a610 BW1M119 01514860
	static void Start(float* value, float range, int type);
	// BW1W120 0071a640 BW1M119 01514820
	static void Stop();
	// BW1W120 0071a650 BW1M119 0108ffe0
	static void Process();

	// BW1W120 0071a730 BW1M119 01514690
	bool32_t PlayYes(float value);
#ifndef VERSION_BW1W100
	// BW1W120 0071a790 BW1M119 null
	bool32_t PlayBetter(float value);
#endif
	// BW1W120 0071a7f0 BW1M119 01514570
	bool32_t PlayNo(float value);
	// BW1W120 0071a850 BW1M119 015144d0
	bool32_t PlaySlowdown();
#ifndef VERSION_BW1W100
	// BW1W120 0071a890 BW1M119 null
	bool32_t PlayDone();
#endif
	// BW1W120 0071a8f0 BW1M119 inlined
	bool32_t CanPlay(float value);

	// BW1W120 0071a4e0 BW1M119 015149f0
	virtual ~GConfirmation();

	// BW1W120 0096ba04
	static const uint32_t MinPlayTurns;
	// BW1W120 00d99ba0
	static GConfirmation Confirmation;
};
static_assert(sizeof(GConfirmation) == 0x24, "Data type is of wrong size");

#endif /* BW1_DECOMP_SOUND_CONFIRMATION_INCLUDED_H */
