#include <Lionhead/LHLib/ver5.0/LHSelfMod.h>

#include <stddef.h>
#include <stdint.h>

#pragma data_seg(".data")

// BW1W120 00c34e20 BW1M119 null
void (*SelfModPixelConverter)() = NULL;
// BW1W120 00c34e24 BW1M119 null
uint32_t SelfModReserved = 0;
// BW1W120 00c34e28 BW1M119 null
int32_t SelfModSpanStartColor[LH_SELF_MOD_COLOR_CHANNELS] = {0};
// BW1W120 00c34e34 BW1M119 null
int32_t SelfModSpanEndColor[LH_SELF_MOD_COLOR_CHANNELS] = {0};
// BW1W120 00c34e40 BW1M119 null
int32_t SelfModSpanColor[LH_SELF_MOD_COLOR_CHANNELS] = {0};
// BW1W120 00c34e4c BW1M119 null
int32_t SelfModLineOffsets[LH_SELF_MOD_MAX_LINES] = {0};
// BW1W120 00c35a4c BW1M119 null
int32_t SelfModColumnHeights[LH_SELF_MOD_MAX_COLUMNS] = {0};
