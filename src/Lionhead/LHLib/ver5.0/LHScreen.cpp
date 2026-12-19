#include "Lionhead/LH3DLib/development/LH3DRender.h"
#include <Lionhead/LHLib/ver5.0/LHScreen.h>

#include <stddef.h> /* For size_t */
#include <string.h> /* For memcmp, memset, strcpy, strlen, strstr */
#include <ctype.h>  /* For tolower */
#include <stdio.h>  /* For sprintf */
#include <windows.h>
#include <ddraw.h>

#include <Lionhead/LH3DLib/development/LH3DTech.h>    /* For g_b_any_voodoo */
#include <Lionhead/LH3DLib/development/LH3DTexture.h> /* For g_b_banshee, g_b_voodoo2 */
#include <Lionhead/LH3DLib/development/LHColor.h>     /* For struct LHColor */
#include <Lionhead/LHLib/ver5.0/LHTimer.h>            /* For struct LHTimer */
#include <Lionhead/LHLib/ver5.0/LHMouse.h>            /* For LHMouse::Draw */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>           /* For LHSys::TheSystem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>              /* For operator new(size_t, const char*, uint32_t) */
#include <Lionhead/LHLog/ver4.0/LHRegistry.h>         /* For RegistryRetrieveULong */

// -----------------------------------------------------------------------------
// External symbols this translation unit depends on that have not been
// decompiled yet.
// -----------------------------------------------------------------------------

// BW1W120 0081bbd0 BW1M119 010bd5b0 (LHCombined Release)
void Report3D(const char* fmt, ...);

// LHGetBits(mask, &scale, &shift): scale = 8 - popcount(mask),
// shift = bitpos - popcount, returns max = 2^popcount - 1.
// BW1W120 007ddba0 BW1M119 0114df70 (LHCombined Release)
int LHGetBits(unsigned long mask, unsigned char* scale, unsigned char* shift);

// Peer LH subsystems (not yet decompiled).
int  LH3DRenderIsInit();
void LH3DVRAMTexReleaseAll();
void LH3DVRAMTexAllocAllVRAM();
void LHMouseInitDirectInput();
void LHSurfaceRestoreAll(int restore);
void LHSPrintfSetString(void* self, const char* fmt, ...);
void LHPixel16Set(uint16_t value);

// Fixed-address globals (MEMORY[...] in the dump).
__declspec(dllimport) int LHAssertIgnoreAllAsserts; // assert-suppression flag
extern int                dword_C3132C;             // 0xC3132C one-time DDraw-init guard

// Device enumeration state.
extern unsigned int DDrawDeviceCount;
// BW1W120 00e8c5cc BW1M119 0136d64c (LHCombined Release)
extern void (*WindowedNotifyCallBackFunction)(int in_window);
// BW1W120 00e8c5d0 BW1M119 0136d648 (LHCombined Release)
extern void (*WindowedNotifyAltTabCallbackFunction)(int active);
// BW1W120 00e8c5d4
extern GUID* PreferredDDrawGUID;

// Lock/Unlock bookkeeping and the mouse/render back-buffer publish target.
extern int unk_E8C5D8;                       // Lock() double-lock marker
extern int unk_E8C5DC;                       // Unlock() not-locked marker
void       sub_FC1285(uint32_t backAddress); // notify mouse/render of new back address

// Clear() statics.
extern uint8_t unk_E8C1AB; // "atexit registered" bit
extern LHColor unk_E8C1A8; // default clear colour
extern DDBLTFX unk_E8C130; // clear DDBLTFX (dwFillColor at +0x50 == unk_E8C180)
extern RECT    unk_E8C198; // clear rect
void           nullsub_93();
void           sub_87FC80(); // renderer clear

// ChangeMode clip-window globals + 256-colour marker.
extern int unk_E8C5B8;               // clip left
extern int unk_E8C5BC;               // clip top
extern int unk_E8C5C0;               // clip right  (width - 1)
extern int unk_E8C5C4;               // clip bottom (height - 1)
void       sub_7DECE0();             // restore/reset window state
void       sub_7DC9A0(int a, int b); // windowed window fit-up
void       sub_7DED10();             // fullscreen cooperative level setup
void       sub_7DB8F0();             // windowed extra setup

// Flip() overlay + present pump.
extern uint8_t unk_E8C5B1;      // Flip atexit-registered bit
extern char    byte_E8C1B0[64]; // FPS overlay text buffer (LHSPrintf)
void           nullsub_92();
void           sub_7E45F0(int x, int y, int text, int colour, int flags); // draw text
int            sub_7DB910();                                              // window-message pending?
void           sub_7DB940();                                              // pump window messages

// RunInMSWindow().
extern char unk_E8C5E4;   // re-entrancy guard (accessed as a byte)
void        sub_7E69B0(); // pre-mode-switch teardown

// AltTab().
// Defined here: it sits in this TU's screen-state .data cluster.
// BW1W120 00e8c5e0
int LHScreen::AltTabbedAway;

// SaveBitmap().
void sub_8A5440(char* scopeGuard);
int  sub_8A5590(const char* fileName, uint32_t backAddress);
void nullsub_203(char* scopeGuard);

// BW1W120 00c31614 BW1M119 011dc044 (LHCombined Release)
long LHSinTable[2560] = {
	0,      201,    402,    603,    804,    1005,   1206,   1407,   1608,   1809,   2010,   2211,   2412,   2613,
	2814,   3014,   3215,   3416,   3617,   3818,   4018,   4219,   4420,   4620,   4821,   5021,   5222,   5422,
	5622,   5823,   6023,   6223,   6423,   6623,   6823,   7023,   7223,   7423,   7623,   7822,   8022,   8221,
	8421,   8620,   8819,   9019,   9218,   9417,   9616,   9814,   10013,  10212,  10410,  10609,  10807,  11006,
	11204,  11402,  11600,  11797,  11995,  12193,  12390,  12588,  12785,  12982,  13179,  13376,  13573,  13769,
	13966,  14162,  14359,  14555,  14751,  14946,  15142,  15338,  15533,  15728,  15923,  16118,  16313,  16508,
	16702,  16897,  17091,  17285,  17479,  17672,  17866,  18059,  18253,  18446,  18638,  18831,  19024,  19216,
	19408,  19600,  19792,  19983,  20175,  20366,  20557,  20748,  20938,  21129,  21319,  21509,  21699,  21889,
	22078,  22267,  22456,  22645,  22833,  23022,  23210,  23398,  23586,  23773,  23960,  24147,  24334,  24521,
	24707,  24893,  25079,  25265,  25450,  25635,  25820,  26005,  26189,  26373,  26557,  26741,  26925,  27108,
	27291,  27473,  27656,  27838,  28020,  28201,  28383,  28564,  28745,  28925,  29105,  29285,  29465,  29645,
	29824,  30003,  30181,  30360,  30538,  30715,  30893,  31070,  31247,  31424,  31600,  31776,  31952,  32127,
	32302,  32477,  32651,  32826,  32999,  33173,  33346,  33519,  33692,  33864,  34036,  34208,  34379,  34550,
	34721,  34891,  35061,  35231,  35400,  35569,  35738,  35906,  36074,  36242,  36409,  36576,  36743,  36909,
	37075,  37241,  37406,  37571,  37736,  37900,  38064,  38227,  38390,  38553,  38716,  38878,  39039,  39201,
	39362,  39522,  39682,  39842,  40002,  40161,  40319,  40478,  40636,  40793,  40950,  41107,  41263,  41419,
	41575,  41730,  41885,  42040,  42194,  42347,  42501,  42653,  42806,  42958,  43110,  43261,  43412,  43562,
	43712,  43862,  44011,  44160,  44308,  44456,  44603,  44750,  44897,  45043,  45189,  45335,  45480,  45624,
	45768,  45912,  46055,  46198,  46340,  46482,  46624,  46765,  46906,  47046,  47186,  47325,  47464,  47602,
	47740,  47878,  48015,  48151,  48288,  48423,  48558,  48693,  48828,  48961,  49095,  49228,  49360,  49492,
	49624,  49755,  49886,  50016,  50146,  50275,  50403,  50532,  50660,  50787,  50914,  51040,  51166,  51291,
	51416,  51541,  51665,  51788,  51911,  52033,  52155,  52277,  52398,  52518,  52639,  52758,  52877,  52996,
	53114,  53231,  53348,  53465,  53581,  53696,  53811,  53926,  54040,  54153,  54266,  54379,  54491,  54602,
	54713,  54823,  54933,  55043,  55152,  55260,  55368,  55475,  55582,  55688,  55794,  55899,  56004,  56108,
	56212,  56315,  56417,  56519,  56621,  56722,  56822,  56922,  57022,  57120,  57219,  57316,  57414,  57510,
	57606,  57702,  57797,  57892,  57986,  58079,  58172,  58264,  58356,  58447,  58538,  58628,  58718,  58807,
	58895,  58983,  59070,  59157,  59243,  59329,  59414,  59499,  59583,  59666,  59749,  59831,  59913,  59994,
	60075,  60155,  60235,  60313,  60392,  60470,  60547,  60624,  60700,  60775,  60850,  60924,  60998,  61071,
	61144,  61216,  61288,  61359,  61429,  61499,  61568,  61637,  61705,  61772,  61839,  61905,  61971,  62036,
	62100,  62164,  62228,  62291,  62353,  62414,  62475,  62536,  62596,  62655,  62714,  62772,  62829,  62886,
	62942,  62998,  63053,  63108,  63162,  63215,  63268,  63320,  63371,  63422,  63473,  63522,  63571,  63620,
	63668,  63715,  63762,  63808,  63854,  63899,  63943,  63987,  64030,  64073,  64115,  64156,  64197,  64237,
	64276,  64315,  64353,  64391,  64428,  64465,  64501,  64536,  64571,  64605,  64638,  64671,  64703,  64735,
	64766,  64796,  64826,  64855,  64884,  64912,  64939,  64966,  64992,  65018,  65043,  65067,  65091,  65114,
	65136,  65158,  65179,  65200,  65220,  65239,  65258,  65276,  65294,  65311,  65327,  65343,  65358,  65372,
	65386,  65400,  65412,  65424,  65436,  65446,  65457,  65466,  65475,  65483,  65491,  65498,  65505,  65511,
	65516,  65520,  65524,  65528,  65531,  65533,  65534,  65535,  65536,  65535,  65534,  65533,  65531,  65528,
	65524,  65520,  65516,  65511,  65505,  65498,  65491,  65483,  65475,  65466,  65457,  65446,  65436,  65424,
	65412,  65400,  65386,  65372,  65358,  65343,  65327,  65311,  65294,  65276,  65258,  65239,  65220,  65200,
	65179,  65158,  65136,  65114,  65091,  65067,  65043,  65018,  64992,  64966,  64939,  64912,  64884,  64855,
	64826,  64796,  64766,  64735,  64703,  64671,  64638,  64605,  64571,  64536,  64501,  64465,  64428,  64391,
	64353,  64315,  64276,  64237,  64197,  64156,  64115,  64073,  64030,  63987,  63943,  63899,  63854,  63808,
	63762,  63715,  63668,  63620,  63571,  63522,  63473,  63422,  63371,  63320,  63268,  63215,  63162,  63108,
	63053,  62998,  62942,  62886,  62829,  62772,  62714,  62655,  62596,  62536,  62475,  62414,  62353,  62291,
	62228,  62164,  62100,  62036,  61971,  61905,  61839,  61772,  61705,  61637,  61568,  61499,  61429,  61359,
	61288,  61216,  61144,  61071,  60998,  60924,  60850,  60775,  60700,  60624,  60547,  60470,  60392,  60313,
	60235,  60155,  60075,  59994,  59913,  59831,  59749,  59666,  59583,  59499,  59414,  59329,  59243,  59157,
	59070,  58983,  58895,  58807,  58718,  58628,  58538,  58447,  58356,  58264,  58172,  58079,  57986,  57892,
	57797,  57702,  57606,  57510,  57414,  57316,  57219,  57120,  57022,  56922,  56822,  56722,  56621,  56519,
	56417,  56315,  56212,  56108,  56004,  55899,  55794,  55688,  55582,  55475,  55368,  55260,  55152,  55043,
	54933,  54823,  54713,  54602,  54491,  54379,  54266,  54153,  54040,  53926,  53811,  53696,  53581,  53465,
	53348,  53231,  53114,  52996,  52877,  52758,  52639,  52518,  52398,  52277,  52155,  52033,  51911,  51788,
	51665,  51541,  51416,  51291,  51166,  51040,  50914,  50787,  50660,  50532,  50403,  50275,  50146,  50016,
	49886,  49755,  49624,  49492,  49360,  49228,  49095,  48961,  48828,  48693,  48558,  48423,  48288,  48151,
	48015,  47878,  47740,  47602,  47464,  47325,  47186,  47046,  46906,  46765,  46624,  46482,  46340,  46198,
	46055,  45912,  45768,  45624,  45480,  45335,  45189,  45043,  44897,  44750,  44603,  44456,  44308,  44160,
	44011,  43862,  43712,  43562,  43412,  43261,  43110,  42958,  42806,  42653,  42501,  42347,  42194,  42040,
	41885,  41730,  41575,  41419,  41263,  41107,  40950,  40793,  40636,  40478,  40319,  40161,  40002,  39842,
	39682,  39522,  39362,  39201,  39039,  38878,  38716,  38553,  38390,  38227,  38064,  37900,  37736,  37571,
	37406,  37241,  37075,  36909,  36743,  36576,  36409,  36242,  36074,  35906,  35738,  35569,  35400,  35231,
	35061,  34891,  34721,  34550,  34379,  34208,  34036,  33864,  33692,  33519,  33346,  33173,  32999,  32826,
	32651,  32477,  32302,  32127,  31952,  31776,  31600,  31424,  31247,  31070,  30893,  30715,  30538,  30360,
	30181,  30003,  29824,  29645,  29465,  29285,  29105,  28925,  28745,  28564,  28383,  28201,  28020,  27838,
	27656,  27473,  27291,  27108,  26925,  26741,  26557,  26373,  26189,  26005,  25820,  25635,  25450,  25265,
	25079,  24893,  24707,  24521,  24334,  24147,  23960,  23773,  23586,  23398,  23210,  23022,  22833,  22645,
	22456,  22267,  22078,  21889,  21699,  21509,  21319,  21129,  20938,  20748,  20557,  20366,  20175,  19983,
	19792,  19600,  19408,  19216,  19024,  18831,  18638,  18446,  18253,  18059,  17866,  17672,  17479,  17285,
	17091,  16897,  16702,  16508,  16313,  16118,  15923,  15728,  15533,  15338,  15142,  14946,  14751,  14555,
	14359,  14162,  13966,  13769,  13573,  13376,  13179,  12982,  12785,  12588,  12390,  12193,  11995,  11797,
	11600,  11402,  11204,  11006,  10807,  10609,  10410,  10212,  10013,  9814,   9616,   9417,   9218,   9019,
	8819,   8620,   8421,   8221,   8022,   7822,   7623,   7423,   7223,   7023,   6823,   6623,   6423,   6223,
	6023,   5823,   5622,   5422,   5222,   5021,   4821,   4620,   4420,   4219,   4018,   3818,   3617,   3416,
	3215,   3014,   2814,   2613,   2412,   2211,   2010,   1809,   1608,   1407,   1206,   1005,   804,    603,
	402,    201,    0,      -201,   -402,   -603,   -804,   -1005,  -1206,  -1407,  -1608,  -1809,  -2010,  -2211,
	-2412,  -2613,  -2814,  -3014,  -3215,  -3416,  -3617,  -3818,  -4018,  -4219,  -4420,  -4620,  -4821,  -5021,
	-5222,  -5422,  -5622,  -5823,  -6023,  -6223,  -6423,  -6623,  -6823,  -7023,  -7223,  -7423,  -7623,  -7822,
	-8022,  -8221,  -8421,  -8620,  -8819,  -9019,  -9218,  -9417,  -9616,  -9814,  -10013, -10212, -10410, -10609,
	-10807, -11006, -11204, -11402, -11600, -11797, -11995, -12193, -12390, -12588, -12785, -12982, -13179, -13376,
	-13573, -13769, -13966, -14162, -14359, -14555, -14751, -14946, -15142, -15338, -15533, -15728, -15923, -16118,
	-16313, -16508, -16702, -16897, -17091, -17285, -17479, -17672, -17866, -18059, -18253, -18446, -18638, -18831,
	-19024, -19216, -19408, -19600, -19792, -19983, -20175, -20366, -20557, -20748, -20938, -21129, -21319, -21509,
	-21699, -21889, -22078, -22267, -22456, -22645, -22833, -23022, -23210, -23398, -23586, -23773, -23960, -24147,
	-24334, -24521, -24707, -24893, -25079, -25265, -25450, -25635, -25820, -26005, -26189, -26373, -26557, -26741,
	-26925, -27108, -27291, -27473, -27656, -27838, -28020, -28201, -28383, -28564, -28745, -28925, -29105, -29285,
	-29465, -29645, -29824, -30003, -30181, -30360, -30538, -30715, -30893, -31070, -31247, -31424, -31600, -31776,
	-31952, -32127, -32302, -32477, -32651, -32826, -32999, -33173, -33346, -33519, -33692, -33864, -34036, -34208,
	-34379, -34550, -34721, -34891, -35061, -35231, -35400, -35569, -35738, -35906, -36074, -36242, -36409, -36576,
	-36743, -36909, -37075, -37241, -37406, -37571, -37736, -37900, -38064, -38227, -38390, -38553, -38716, -38878,
	-39039, -39201, -39362, -39522, -39682, -39842, -40002, -40161, -40319, -40478, -40636, -40793, -40950, -41107,
	-41263, -41419, -41575, -41730, -41885, -42040, -42194, -42347, -42501, -42653, -42806, -42958, -43110, -43261,
	-43412, -43562, -43712, -43862, -44011, -44160, -44308, -44456, -44603, -44750, -44897, -45043, -45189, -45335,
	-45480, -45624, -45768, -45912, -46055, -46198, -46340, -46482, -46624, -46765, -46906, -47046, -47186, -47325,
	-47464, -47602, -47740, -47878, -48015, -48151, -48288, -48423, -48558, -48693, -48828, -48961, -49095, -49228,
	-49360, -49492, -49624, -49755, -49886, -50016, -50146, -50275, -50403, -50532, -50660, -50787, -50914, -51040,
	-51166, -51291, -51416, -51541, -51665, -51788, -51911, -52033, -52155, -52277, -52398, -52518, -52639, -52758,
	-52877, -52996, -53114, -53231, -53348, -53465, -53581, -53696, -53811, -53926, -54040, -54153, -54266, -54379,
	-54491, -54602, -54713, -54823, -54933, -55043, -55152, -55260, -55368, -55475, -55582, -55688, -55794, -55899,
	-56004, -56108, -56212, -56315, -56417, -56519, -56621, -56722, -56822, -56922, -57022, -57120, -57219, -57316,
	-57414, -57510, -57606, -57702, -57797, -57892, -57986, -58079, -58172, -58264, -58356, -58447, -58538, -58628,
	-58718, -58807, -58895, -58983, -59070, -59157, -59243, -59329, -59414, -59499, -59583, -59666, -59749, -59831,
	-59913, -59994, -60075, -60155, -60235, -60313, -60392, -60470, -60547, -60624, -60700, -60775, -60850, -60924,
	-60998, -61071, -61144, -61216, -61288, -61359, -61429, -61499, -61568, -61637, -61705, -61772, -61839, -61905,
	-61971, -62036, -62100, -62164, -62228, -62291, -62353, -62414, -62475, -62536, -62596, -62655, -62714, -62772,
	-62829, -62886, -62942, -62998, -63053, -63108, -63162, -63215, -63268, -63320, -63371, -63422, -63473, -63522,
	-63571, -63620, -63668, -63715, -63762, -63808, -63854, -63899, -63943, -63987, -64030, -64073, -64115, -64156,
	-64197, -64237, -64276, -64315, -64353, -64391, -64428, -64465, -64501, -64536, -64571, -64605, -64638, -64671,
	-64703, -64735, -64766, -64796, -64826, -64855, -64884, -64912, -64939, -64966, -64992, -65018, -65043, -65067,
	-65091, -65114, -65136, -65158, -65179, -65200, -65220, -65239, -65258, -65276, -65294, -65311, -65327, -65343,
	-65358, -65372, -65386, -65400, -65412, -65424, -65436, -65446, -65457, -65466, -65475, -65483, -65491, -65498,
	-65505, -65511, -65516, -65520, -65524, -65528, -65531, -65533, -65534, -65535, -65536, -65535, -65534, -65533,
	-65531, -65528, -65524, -65520, -65516, -65511, -65505, -65498, -65491, -65483, -65475, -65466, -65457, -65446,
	-65436, -65424, -65412, -65400, -65386, -65372, -65358, -65343, -65327, -65311, -65294, -65276, -65258, -65239,
	-65220, -65200, -65179, -65158, -65136, -65114, -65091, -65067, -65043, -65018, -64992, -64966, -64939, -64912,
	-64884, -64855, -64826, -64796, -64766, -64735, -64703, -64671, -64638, -64605, -64571, -64536, -64501, -64465,
	-64428, -64391, -64353, -64315, -64276, -64237, -64197, -64156, -64115, -64073, -64030, -63987, -63943, -63899,
	-63854, -63808, -63762, -63715, -63668, -63620, -63571, -63522, -63473, -63422, -63371, -63320, -63268, -63215,
	-63162, -63108, -63053, -62998, -62942, -62886, -62829, -62772, -62714, -62655, -62596, -62536, -62475, -62414,
	-62353, -62291, -62228, -62164, -62100, -62036, -61971, -61905, -61839, -61772, -61705, -61637, -61568, -61499,
	-61429, -61359, -61288, -61216, -61144, -61071, -60998, -60924, -60850, -60775, -60700, -60624, -60547, -60470,
	-60392, -60313, -60235, -60155, -60075, -59994, -59913, -59831, -59749, -59666, -59583, -59499, -59414, -59329,
	-59243, -59157, -59070, -58983, -58895, -58807, -58718, -58628, -58538, -58447, -58356, -58264, -58172, -58079,
	-57986, -57892, -57797, -57702, -57606, -57510, -57414, -57316, -57219, -57120, -57022, -56922, -56822, -56722,
	-56621, -56519, -56417, -56315, -56212, -56108, -56004, -55899, -55794, -55688, -55582, -55475, -55368, -55260,
	-55152, -55043, -54933, -54823, -54713, -54602, -54491, -54379, -54266, -54153, -54040, -53926, -53811, -53696,
	-53581, -53465, -53348, -53231, -53114, -52996, -52877, -52758, -52639, -52518, -52398, -52277, -52155, -52033,
	-51911, -51788, -51665, -51541, -51416, -51291, -51166, -51040, -50914, -50787, -50660, -50532, -50403, -50275,
	-50146, -50016, -49886, -49755, -49624, -49492, -49360, -49228, -49095, -48961, -48828, -48693, -48558, -48423,
	-48288, -48151, -48015, -47878, -47740, -47602, -47464, -47325, -47186, -47046, -46906, -46765, -46624, -46482,
	-46340, -46198, -46055, -45912, -45768, -45624, -45480, -45335, -45189, -45043, -44897, -44750, -44603, -44456,
	-44308, -44160, -44011, -43862, -43712, -43562, -43412, -43261, -43110, -42958, -42806, -42653, -42501, -42347,
	-42194, -42040, -41885, -41730, -41575, -41419, -41263, -41107, -40950, -40793, -40636, -40478, -40319, -40161,
	-40002, -39842, -39682, -39522, -39362, -39201, -39039, -38878, -38716, -38553, -38390, -38227, -38064, -37900,
	-37736, -37571, -37406, -37241, -37075, -36909, -36743, -36576, -36409, -36242, -36074, -35906, -35738, -35569,
	-35400, -35231, -35061, -34891, -34721, -34550, -34379, -34208, -34036, -33864, -33692, -33519, -33346, -33173,
	-32999, -32826, -32651, -32477, -32302, -32127, -31952, -31776, -31600, -31424, -31247, -31070, -30893, -30715,
	-30538, -30360, -30181, -30003, -29824, -29645, -29465, -29285, -29105, -28925, -28745, -28564, -28383, -28201,
	-28020, -27838, -27656, -27473, -27291, -27108, -26925, -26741, -26557, -26373, -26189, -26005, -25820, -25635,
	-25450, -25265, -25079, -24893, -24707, -24521, -24334, -24147, -23960, -23773, -23586, -23398, -23210, -23022,
	-22833, -22645, -22456, -22267, -22078, -21889, -21699, -21509, -21319, -21129, -20938, -20748, -20557, -20366,
	-20175, -19983, -19792, -19600, -19408, -19216, -19024, -18831, -18638, -18446, -18253, -18059, -17866, -17672,
	-17479, -17285, -17091, -16897, -16702, -16508, -16313, -16118, -15923, -15728, -15533, -15338, -15142, -14946,
	-14751, -14555, -14359, -14162, -13966, -13769, -13573, -13376, -13179, -12982, -12785, -12588, -12390, -12193,
	-11995, -11797, -11600, -11402, -11204, -11006, -10807, -10609, -10410, -10212, -10013, -9814,  -9616,  -9417,
	-9218,  -9019,  -8819,  -8620,  -8421,  -8221,  -8022,  -7822,  -7623,  -7423,  -7223,  -7023,  -6823,  -6623,
	-6423,  -6223,  -6023,  -5823,  -5622,  -5422,  -5222,  -5021,  -4821,  -4620,  -4420,  -4219,  -4018,  -3818,
	-3617,  -3416,  -3215,  -3014,  -2814,  -2613,  -2412,  -2211,  -2010,  -1809,  -1608,  -1407,  -1206,  -1005,
	-804,   -603,   -402,   -201,   0,      201,    402,    603,    804,    1005,   1206,   1407,   1608,   1809,
	2010,   2211,   2412,   2613,   2814,   3014,   3215,   3416,   3617,   3818,   4018,   4219,   4420,   4620,
	4821,   5021,   5222,   5422,   5622,   5823,   6023,   6223,   6423,   6623,   6823,   7023,   7223,   7423,
	7623,   7822,   8022,   8221,   8421,   8620,   8819,   9019,   9218,   9417,   9616,   9814,   10013,  10212,
	10410,  10609,  10807,  11006,  11204,  11402,  11600,  11797,  11995,  12193,  12390,  12588,  12785,  12982,
	13179,  13376,  13573,  13769,  13966,  14162,  14359,  14555,  14751,  14946,  15142,  15338,  15533,  15728,
	15923,  16118,  16313,  16508,  16702,  16897,  17091,  17285,  17479,  17672,  17866,  18059,  18253,  18446,
	18638,  18831,  19024,  19216,  19408,  19600,  19792,  19983,  20175,  20366,  20557,  20748,  20938,  21129,
	21319,  21509,  21699,  21889,  22078,  22267,  22456,  22645,  22833,  23022,  23210,  23398,  23586,  23773,
	23960,  24147,  24334,  24521,  24707,  24893,  25079,  25265,  25450,  25635,  25820,  26005,  26189,  26373,
	26557,  26741,  26925,  27108,  27291,  27473,  27656,  27838,  28020,  28201,  28383,  28564,  28745,  28925,
	29105,  29285,  29465,  29645,  29824,  30003,  30181,  30360,  30538,  30715,  30893,  31070,  31247,  31424,
	31600,  31776,  31952,  32127,  32302,  32477,  32651,  32826,  32999,  33173,  33346,  33519,  33692,  33864,
	34036,  34208,  34379,  34550,  34721,  34891,  35061,  35231,  35400,  35569,  35738,  35906,  36074,  36242,
	36409,  36576,  36743,  36909,  37075,  37241,  37406,  37571,  37736,  37900,  38064,  38227,  38390,  38553,
	38716,  38878,  39039,  39201,  39362,  39522,  39682,  39842,  40002,  40161,  40319,  40478,  40636,  40793,
	40950,  41107,  41263,  41419,  41575,  41730,  41885,  42040,  42194,  42347,  42501,  42653,  42806,  42958,
	43110,  43261,  43412,  43562,  43712,  43862,  44011,  44160,  44308,  44456,  44603,  44750,  44897,  45043,
	45189,  45335,  45480,  45624,  45768,  45912,  46055,  46198,  46340,  46482,  46624,  46765,  46906,  47046,
	47186,  47325,  47464,  47602,  47740,  47878,  48015,  48151,  48288,  48423,  48558,  48693,  48828,  48961,
	49095,  49228,  49360,  49492,  49624,  49755,  49886,  50016,  50146,  50275,  50403,  50532,  50660,  50787,
	50914,  51040,  51166,  51291,  51416,  51541,  51665,  51788,  51911,  52033,  52155,  52277,  52398,  52518,
	52639,  52758,  52877,  52996,  53114,  53231,  53348,  53465,  53581,  53696,  53811,  53926,  54040,  54153,
	54266,  54379,  54491,  54602,  54713,  54823,  54933,  55043,  55152,  55260,  55368,  55475,  55582,  55688,
	55794,  55899,  56004,  56108,  56212,  56315,  56417,  56519,  56621,  56722,  56822,  56922,  57022,  57120,
	57219,  57316,  57414,  57510,  57606,  57702,  57797,  57892,  57986,  58079,  58172,  58264,  58356,  58447,
	58538,  58628,  58718,  58807,  58895,  58983,  59070,  59157,  59243,  59329,  59414,  59499,  59583,  59666,
	59749,  59831,  59913,  59994,  60075,  60155,  60235,  60313,  60392,  60470,  60547,  60624,  60700,  60775,
	60850,  60924,  60998,  61071,  61144,  61216,  61288,  61359,  61429,  61499,  61568,  61637,  61705,  61772,
	61839,  61905,  61971,  62036,  62100,  62164,  62228,  62291,  62353,  62414,  62475,  62536,  62596,  62655,
	62714,  62772,  62829,  62886,  62942,  62998,  63053,  63108,  63162,  63215,  63268,  63320,  63371,  63422,
	63473,  63522,  63571,  63620,  63668,  63715,  63762,  63808,  63854,  63899,  63943,  63987,  64030,  64073,
	64115,  64156,  64197,  64237,  64276,  64315,  64353,  64391,  64428,  64465,  64501,  64536,  64571,  64605,
	64638,  64671,  64703,  64735,  64766,  64796,  64826,  64855,  64884,  64912,  64939,  64966,  64992,  65018,
	65043,  65067,  65091,  65114,  65136,  65158,  65179,  65200,  65220,  65239,  65258,  65276,  65294,  65311,
	65327,  65343,  65358,  65372,  65386,  65400,  65412,  65424,  65436,  65446,  65457,  65466,  65475,  65483,
	65491,  65498,  65505,  65511,  65516,  65520,  65524,  65528,  65531,  65533,  65534,  65535,
};

// BW1W120 007dce20 BW1M119 0114f160 (LHCombined Release)
LHScreen::LHScreen()
{
	frameTimerSpeed = 1.0f;
	FrameTimerSavedSpeed = 0.0f;
	DWORD tick = GetTickCount();
	float speed = frameTimerSpeed;
	frameTimerTick = tick;
	FrameTimerAccum = 0;
	if (speed != 0.0f)
	{
		FrameTimerSavedSpeed = frameTimerSpeed;
		DWORD   delta = GetTickCount() - frameTimerTick;
		__int64 acc = (unsigned int)FrameTimerAccum;
		FrameTimerAccum = (int)((double)delta * frameTimerSpeed + (double)(int)acc);
		frameTimerTick = GetTickCount();
		frameTimerSpeed = 0.0f;
	}
	if (frameTimerSpeed != 0.0f)
	{
		FrameTimerSavedSpeed = frameTimerSpeed;
		DWORD   delta = GetTickCount() - frameTimerTick;
		__int64 acc = (unsigned int)FrameTimerAccum;
		FrameTimerAccum = (int)((double)delta * frameTimerSpeed + (double)(int)acc);
		frameTimerTick = GetTickCount();
		frameTimerSpeed = 0.0f;
	}

	opened = 0;
	PBackSurface = NULL;
	PPrimarySurface = NULL;

	// Allocate DeviceInfoArray: 4-byte count header (=5) followed by five 248-byte
	// display-device records. DeviceInfoArray points past the count header.
	int*  devices;
	void* mem = operator new(0x4dc, __FILE__, 43);
	if (mem)
	{
		*(int*)mem = 5;
		devices = (int*)mem + 1;
	}
	else
	{
		devices = NULL;
	}
	DeviceInfoArray = devices;

	SetFullscreenMode(0);

	ShowTimingStats = 0;
	TargetPercent = 0.0f;
	isLocked = 0;

	// VSync: registry read miss => 1 (wait); VSync value != 0 => 1; == 0 => 8 (no-vsync).
	unsigned long vsync;
	if (!RegistryRetrieveULong("Software\\Lionhead Studios Ltd\\Black & White\\BWSetup", "VSync", &vsync))
		flipFlags = vsync != 0 ? 1 : 8;
	else
		flipFlags = 1;

	DirectDrawCreateEx(NULL, (LPVOID*)&PDirectDraw, IID_IDirectDraw7, NULL);
}

// BW1W120 007dd850 BW1M119 0114e510 (LHCombined Release)
LHScreen::~LHScreen()
{
	// LH3DMem leak check on teardown.
	extern int unk_EF6550; // LH3DMem open flag
	extern int unk_EF6548; // live-allocation count
	extern int unk_EF654C; // live-allocation byte total
	if (!unk_EF6550)
	{
		Report3D("Not Open!\n");
	}
	else if (unk_EF6548 || unk_EF654C)
	{
		Report3D("LH3DMem: Bad release: %d allocations, %d mem!\n", unk_EF6548, unk_EF654C);
	}
	LH3DRender::Close();
	if (PClipper)
	{
		PClipper->Release();
		PClipper = NULL;
	}
	if (PDirectDraw)
	{
		PDirectDraw->RestoreDisplayMode();
		if (IsWindow(MsWindowHandle))
			sub_7DECE0();
	}
	DirectDrawReleaseSurface();
	if (PDirectDraw)
	{
		PDirectDraw->Release();
		PDirectDraw = NULL;
	}
}

// BW1W120 007dd020 BW1M119 011c9768 (LHCombined Release)
void LHScreen::ResetDisplay()
{
	DEVMODEA dm;
	dm.dmSize = 148;
	dm.dmDriverExtra = 0;
	if (EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &dm))
	{
		int width = dm.dmPelsWidth;
		int height = dm.dmPelsHeight;
		dm.dmSize = 148;
		dm.dmDriverExtra = 0;
		dm.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT;
		dm.dmPelsWidth = 800;
		dm.dmPelsHeight = 600;
		ChangeDisplaySettingsA(&dm, 0x40000000);
		dm.dmSize = 148;
		dm.dmDriverExtra = 0;
		dm.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT;
		dm.dmPelsWidth = width;
		dm.dmPelsHeight = height;
		ChangeDisplaySettingsA(&dm, 0x40000000);
	}
}

// BW1W120 007dd0d0 BW1M119 0114f080 (LHCombined Release)
void LHScreen::SetFullscreenMode(int mode)
{
	if (mode)
	{
		LHAssertIgnoreAllAsserts = 1;
		windowed = 0;
		SetWindowLongA(LHSys::GetScreen().MsWindowHandle, GWL_STYLE, WS_POPUP);
		SetWindowLongA(LHSys::GetScreen().MsWindowHandle, GWL_EXSTYLE, WS_EX_TOPMOST);
		TurnOffMenu();
	}
	else
	{
		windowed = 1;
	}
}

// BW1W120 007dd130 BW1M119 0114f000 (LHCombined Release)
int LHScreen::DDrawInitialise()
{
	int result = DDrawInitialiseDevices();
	PDirectDraw->CreateClipper(0, &PClipper, NULL);
	return result;
}

// BW1W120 007dd160 BW1M119 0114eef0 (LHCombined Release)
int CheckDescForVoodoo(char* deviceIdentifier)
{
	char buf[1024];
	strcpy(buf, deviceIdentifier);
	for (unsigned int i = 0; i < strlen(buf); i++)
		buf[i] = tolower(buf[i]);
	if (strstr(buf, "3dfx") || strstr(buf, "voodoo"))
		return 1;
	return 0;
}

// BW1W120 007dd210 BW1M119 0114ee10 (LHCombined Release)
int CheckDescForBanshee(char* deviceIdentifier)
{
	char buf[1024];
	strcpy(buf, deviceIdentifier);
	for (unsigned int i = 0; i < strlen(buf); i++)
		buf[i] = tolower(buf[i]);
	return strstr(buf, "banshee") != 0;
}

// BW1W120 007dd2a0 BW1M119 0114ecf0 (LHCombined Release)
int CheckDescForPowerVRKYRO(char* deviceIdentifier)
{
	char buf[1024];
	strcpy(buf, deviceIdentifier);
	for (unsigned int i = 0; i < strlen(buf); i++)
		buf[i] = tolower(buf[i]);
	if (strstr(buf, "kyro") || strstr(buf, "PowerVR"))
		return 1;
	Report3D("NOT A KYRO\n");
	return 0;
}

// BW1W120 007dd5c0 BW1M119 0114e730 (LHCombined Release)
// NOTE: the Report3D debug-string contents are best-guess placeholders (real
// .rdata text not yet confirmed); the call structure matches the target.
int __stdcall DDEnumCallback(GUID* guid, char* driverDesc, char* driverName, void* ctx)
{
	Report3D("DDEnumCallback\n");
	Report3D("  Driver: %s\n", (uint32_t)driverDesc);
	Report3D("  Name: %s\n", (uint32_t)driverName);

	unsigned int count = DDrawDeviceCount;
	char*        rec;
	if (guid)
	{
		rec = (char*)ctx + count * 248;
		GUID* g = (GUID*)(rec + 0xcc);
		*g = *guid;
		*(GUID**)(rec + 0xc8) = g;
		Report3D("  Specific device.\n");
		*(int*)(rec + 0xec) = 1;
	}
	else
	{
		Report3D("  Primary device.\n");
		rec = (char*)ctx + count * 248;
		*(GUID**)(rec + 0xc8) = NULL;
		memset(rec + 0xcc, 0, 16);
		*(int*)(rec + 0xec) = 0;
	}
	*(int*)(rec + 0xf4) = *(int*)(rec + 0xec);
	*(int*)(rec + 0xf0) = 0;
	memset(rec + 0xdc, 0, 16);
	strncpy(rec, driverDesc, 0xc7);

	IDirectDraw* dd;
	DirectDrawCreate(guid, &dd, NULL);
	IDirectDraw7* dd7 = NULL;
	if (dd->QueryInterface(IID_IDirectDraw7, (void**)&dd7) == 0 && dd7)
	{
		DDDEVICEIDENTIFIER2 ident;
		if (dd7->GetDeviceIdentifier(&ident, 0) == 0)
		{
			*(GUID*)(rec + 0xdc) = ident.guidDeviceIdentifier;
			strncpy(rec, ident.szDescription, 0xc7);
			Report3D("  DeviceIdentifier: %s\n", (uint32_t)ident.szDriver);
		}
		dd7->Release();
	}

	*(int*)(rec + 0xf4) |= CheckDescForVoodoo(rec);
	*(int*)(rec + 0xf0) |= CheckDescForBanshee(rec);

	DDCAPS caps;
	DDCAPS helCaps;
	memset(&caps, 0, 0x17c);
	memset(&helCaps, 0, 0x17c);
	caps.dwSize = 0x17c;
	helCaps.dwSize = 0x17c;
	dd->GetCaps(&caps, &helCaps);
	if (caps.dwCaps & 1)
	{
		Report3D("  Accelerated.\n");
		++DDrawDeviceCount;
	}
	else
	{
		Report3D("  Not accelerated.\n");
		dd->Release();
	}
	Report3D("DDEnumCallback done.\n");
	return 1;
}

// BW1W120 007dd360 BW1M119 0114ea10 (LHCombined Release)
int LHScreen::DDrawInitialiseDevices()
{
	char deviceIdentifierA[512];
	char deviceIdentifierB[560];

	DDrawDeviceCount = 0;
	DirectDrawEnumerateA((LPDDENUMCALLBACKA)DDEnumCallback, DeviceInfoArray);
	unsigned int selected = 0;
	if (!DDrawDeviceCount)
		return 2;

	if (PDirectDraw)
	{
		PDirectDraw->Release();
		PDirectDraw = NULL;
	}

	unsigned int i = 0;
	if (PreferredDDrawGUID && DDrawDeviceCount)
	{
		char* records = (char*)DeviceInfoArray;
		char* rec = records + 220; // GUID lives at +220 within each 248-byte record
		while (memcmp(rec, PreferredDDrawGUID, 0x10u))
		{
			++i;
			rec += 248;
			if (i >= DDrawDeviceCount)
				goto fallback;
		}
		int v7 = 248 * i;
		DirectDrawCreateEx((GUID*)&records[248 * i + 204], (LPVOID*)&PDirectDraw, IID_IDirectDraw7, NULL);
		selected = i;
		if (*((int*)DeviceInfoArray + 62 * i + 59))
			g_b_voodoo2 = true;
		if (*(int*)((char*)DeviceInfoArray + v7 + 244))
			g_b_any_voodoo = true;
		if (*(int*)((char*)DeviceInfoArray + v7 + 240))
			g_b_banshee = true;
		PDirectDraw->GetDeviceIdentifier((LPDDDEVICEIDENTIFIER2)deviceIdentifierA, 0);
		g_b_any_kyro |= CheckDescForPowerVRKYRO(deviceIdentifierB);
		g_b_any_kyro |= CheckDescForPowerVRKYRO(deviceIdentifierA);
	}
	else
	{
	fallback:
		DirectDrawCreateEx(NULL, (LPVOID*)&PDirectDraw, IID_IDirectDraw7, NULL);
		PDirectDraw->GetDeviceIdentifier((LPDDDEVICEIDENTIFIER2)deviceIdentifierA, 0);
		g_b_any_voodoo |= CheckDescForVoodoo(deviceIdentifierB);
		g_b_any_voodoo |= CheckDescForVoodoo(deviceIdentifierA);
		g_b_banshee |= CheckDescForBanshee(deviceIdentifierB);
		g_b_banshee |= CheckDescForBanshee(deviceIdentifierA);
		g_b_any_kyro |= CheckDescForPowerVRKYRO(deviceIdentifierB);
		g_b_any_kyro |= CheckDescForPowerVRKYRO(deviceIdentifierA);
	}

	if (g_b_voodoo2)
		LHSys::GetScreen().SetFullscreenMode(1);
	Report3D("Display selected: %s.\n", (char*)DeviceInfoArray + 248 * selected);
	return 0;
}

// BW1W120 007dd930 BW1M119 0114e4a0 (LHCombined Release)
int LHScreen::SetMSTitle(char* title)
{
	int result = 0;
	if (!SetWindowTextA(MsWindowHandle, title))
		result = 2;
	return result;
}

// BW1W120 007dd960 BW1M119 0114e380 (LHCombined Release)
int LHScreen::DirectDrawReleaseSurface()
{
	if (PBackSurface)
	{
		int refs = PBackSurface->AddRef();
		if (refs > 0)
		{
			int i = refs;
			do
				PBackSurface->Release();
			while (--i);
		}
		PBackSurface = NULL;
	}
	if (PPrimarySurface)
	{
		int refs = PPrimarySurface->AddRef();
		if (refs > 0)
		{
			int i = refs;
			do
				PPrimarySurface->Release();
			while (--i);
		}
		PPrimarySurface = NULL;
	}
	return 0;
}

// BW1W120 007dd9c0 BW1M119 0114e310 (LHCombined Release)
int LHScreen::Lock(unsigned long flags)
{
	if (isLocked)
	{
		unk_E8C5D8 = 0;
		return 2;
	}

	DDSURFACEDESC2 desc;
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = 124;
	HRESULT hr = PBackSurface->Lock(NULL, &desc, 0x820, NULL);
	if (hr)
		return (hr != 0x8876021C) + 2; // soft (2) unless surface lost -> hard (3)

	uint32_t newBackAddr = (uint32_t)desc.lpSurface;
	bool     same = (backAddress == newBackAddr);
	isLocked = 1;
	if (!same)
	{
		backAddress = newBackAddr;
		backPixelPitch = 8 * desc.lPitch / depth;
		sub_FC1285(newBackAddr);
	}
	uint32_t addr = backAddress;
	int      pitch = backPixelPitch;
	LHSys::GetDraw().pixelPitch = pitch;
	LHSys::GetDraw().drawAddress = addr;
	return 0;
}

// BW1W120 007dda90 BW1M119 0114e250 (LHCombined Release)
int LHScreen::Unlock()
{
	if (!isLocked)
	{
		unk_E8C5DC = 0;
		return 2;
	}
	if (PBackSurface->Unlock(NULL))
		return 2;
	isLocked = 0;
	return 0;
}

// BW1W120 007ddad0 BW1M119 0114e1c0 (LHCombined Release)
int LHScreen::Close()
{
	if (opened)
	{
		if (PDirectDraw)
		{
			PDirectDraw->RestoreDisplayMode();
			sub_7DECE0();
		}
		DirectDrawReleaseSurface();
		opened = 0;
	}
	return 0;
}

// BW1W120 007ddb00 BW1M119 0114e170 (LHCombined Release)
// DirectDraw mode-enumeration callback; always continue (DDENUMRET_OK).
long __stdcall EnumModesCallback(DDSURFACEDESC2* desc, void* ctx)
{
	return 1;
}

// BW1W120 007ddb10 BW1M119 0114e080 (LHCombined Release)
void LHScreen::SetRGBInfo(_DDPIXELFORMAT* pixel_format)
{
	RedMask = pixel_format->dwRBitMask;
	GreenMask = pixel_format->dwGBitMask;
	BlueMask = pixel_format->dwBBitMask;
	maxRed = LHGetBits(RedMask, &redScale, &RedShift);
	MaxGreen = LHGetBits(GreenMask, &GreenScale, &GreenShift);
	MaxBlue = LHGetBits(BlueMask, &BlueScale, &BlueShift);
	// Clears the least-significant bit of each RGB channel.
	ColorLSBMask = ~((1 << GreenShift) + (1 << RedShift) + (1 << BlueShift));
}

// BW1W120 007ddba0 BW1M119 0114df70 (LHCombined Release)
// Scans the 32 bits of a channel mask: counts set bits (n), records the run-edge
// positions, then writes *scale = 8 - n, *shift = <start pos> - n, and returns
// the maximum channel value 2^n - 1.
int LHGetBits(unsigned long mask, unsigned char* scale, unsigned char* shift)
{
	unsigned short positions[10];
	int            pos = 0;
	int            idx = 0;
	int            prev = 0;
	int            n = 0;
	int            p = 0;
	unsigned short i = 0;

	do
	{
		int bit = mask & 1;
		if (bit)
			++n;
		if ((unsigned short)prev != bit)
		{
			positions[(unsigned short)idx] = (unsigned short)(bit ? pos : pos - 1);
			++idx;
			p = i;
			prev = bit;
		}
		++pos;
		++i;
		mask >>= 1;
	} while (i < 32);

	if (scale)
		*scale = 8 - n;
	if (shift)
		*shift = (unsigned char)(p - n);
	return (2 << (n - 1)) - 1;
}

// BW1W120 007ddc40 BW1M119 0114de50 (LHCombined Release)
int LHScreen::Open(uint16_t width, uint16_t height, uint8_t depth)
{
	if (dword_C3132C)
	{
		dword_C3132C = 0;
		int result = DDrawInitialise();
		if (result)
			return result;
		SetMSWindowHandle((OpaqueWindowPtr*)LHSys::GetWindow());
		LHMouseInitDirectInput();
	}
	LH3DRender::Close();
	int result = ChangeMode(width, height, depth);
	int v6 = result;
	if (result != 3)
	{
		opened = 1;
		LH3DRender::Open();
		return v6;
	}
	return result;
}

// BW1W120 007ddcb0 BW1M119 0114d850 (LHCombined Release)
int LHScreen::ChangeMode(uint16_t width, uint16_t height, uint8_t depth)
{
	if (LH3DRender::b_open)
	{
		LH3DVRAMTexReleaseAll();
		LH3DRender::CloseD3D();
	}
	if (PDirectDraw)
	{
		PDirectDraw->RestoreDisplayMode();
		sub_7DECE0();
	}
	DirectDrawReleaseSurface();

	this->width = width;
	this->height = height;
	this->depth = depth;

	if (windowed)
	{
		sub_7DC9A0(0, 0);
	}
	else
	{
		sub_7DED10();
		PDirectDraw->SetDisplayMode(width, height, depth, 0, 0);
	}

	if (!windowed)
	{
		sub_7DED10();
		SetWindowLongA(LHSys::GetScreen().MsWindowHandle, GWL_STYLE, WS_POPUP);
		int desktopHeight = GetSystemMetrics(SM_CYSCREEN);
		SetWindowPos(LHSys::GetScreen().MsWindowHandle, HWND_TOPMOST, 0, 0, GetSystemMetrics(SM_CXSCREEN),
		             desktopHeight, SWP_NOACTIVATE);
		TurnOffMenu();
	}
	else
	{
		SetWindowLongA(LHSys::GetScreen().MsWindowHandle, GWL_STYLE, WS_OVERLAPPEDWINDOW); // 0x00CF0000
		SetWindowLongA(LHSys::GetScreen().MsWindowHandle, GWL_EXSTYLE, 0);
		sub_7DECE0();
		sub_7DB8F0();
	}

	DDSURFACEDESC2 desc;
	if (windowed)
	{
		memset(&desc, 0, sizeof(desc));
		desc.dwSize = 124;
		desc.dwFlags = DDSD_CAPS;
		desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE; // 0x200
		PDirectDraw->CreateSurface(&desc, &PPrimarySurface, NULL);

		desc.dwHeight = height;
		desc.dwWidth = width;
		desc.dwSize = 124;
		desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;                                   // 7
		desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE | DDSCAPS_VIDEOMEMORY; // 0x6040
		if (PDirectDraw->CreateSurface(&desc, &PBackSurface, NULL))
		{
			LHSys::TheSystem.field_0x70b8 = 1;
			MessageBoxA(0, "In Screen Settings, please increase the number of colours to more than 256",
			            "Screen Depth Problem", MB_ICONHAND);
			return 3;
		}
		PPrimarySurface->SetClipper(PClipper);
	}
	else
	{
		sub_7DED10();
		memset(&desc, 0, sizeof(desc));
		desc.dwSize = 124;
		// 0x2218: complex flip primary + 3D device.
		desc.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT; // 0x21
		desc.ddsCaps.dwCaps = DDSCAPS_COMPLEX | DDSCAPS_FLIP | DDSCAPS_PRIMARYSURFACE | DDSCAPS_3DDEVICE;
		desc.dwBackBufferCount = 1;
		PDirectDraw->CreateSurface(&desc, &PPrimarySurface, NULL);

		DDSCAPS2 caps;
		memset(&caps, 0, sizeof(caps));
		caps.dwCaps = DDSCAPS_BACKBUFFER; // 4
		PPrimarySurface->GetAttachedSurface(&caps, &PBackSurface);
	}

	// Read the primary surface pitch/depth/address.
	PPrimarySurface->Lock(NULL, &desc, DDLOCK_WAIT, NULL);
	frontPitchBytes = desc.lPitch;
	this->depth = (uint8_t)desc.ddpfPixelFormat.dwRGBBitCount;
	FrontPixelPitch = 8 * frontPitchBytes / (unsigned int)this->depth;
	FrontAddress = (uint32_t)desc.lpSurface;
	PPrimarySurface->Unlock(NULL);

	if (windowed)
	{
		sub_7DC9A0(0, 0);
		if (windowed)
		{
			RECT dst;
			dst.left = MsClientOffset.x;
			int v20 = MsClientOffset.y + this->height;
			dst.top = MsClientOffset.y;
			dst.bottom = v20;
			dst.right = dst.left + this->width;
			PPrimarySurface->Blt(&dst, PBackSurface, NULL, DDBLT_WAIT, NULL);
		}
	}

	if (LH3DRender::b_open)
	{
		LH3DRender::OpenD3D();
		LH3DVRAMTexAllocAllVRAM();
	}

	LHFlip(true);
	LHFlip(true);

	// Read the back surface pitch/address + pixel format.
	PBackSurface->Lock(NULL, &desc, DDLOCK_WAIT, NULL);
	backPitchBytes = desc.lPitch;
	backAddress = (uint32_t)desc.lpSurface;
	backPixelPitch = 8 * backPitchBytes / this->depth;
	PBackSurface->Unlock(NULL);
	SetRGBInfo(&desc.ddpfPixelFormat);

	int v24 = this->width - 1;
	unk_E8C5C4 = this->height - 1;
	unk_E8C5C0 = v24;
	unk_E8C5B8 = 0;
	unk_E8C5BC = 0;

	TextWindow.start.x = 0;
	TextWindow.start.y = 0;
	TextWindow.end.y = this->height - 2; // bottom before right
	TextWindow.end.x = this->width - 2;

	GraphicsWindow.start.x = 0;
	GraphicsWindow.start.y = 0;
	GraphicsWindow.end.x = this->width - 2;
	GraphicsWindow.end.y = this->height - 2;
	return 0;
}

// BW1W120 007de090 BW1M119 0114d6c0 (LHCombined Release)
int LHScreen::Flip(bool32_t clear)
{
	++flipCount;
	if (ShowTimingStats)
	{
		if ((unk_E8C5B1 & 1) == 0)
		{
			byte_E8C1B0[0] = 0;
			unk_E8C5B1 |= 1u;
			atexit(nullsub_92);
		}
		if (SetTimingStats())
		{
			if (TargetPercent != 0.0f)
				LHSPrintfSetString(byte_E8C1B0, "%5.1f<%d%%> fps", MeasuredFPS, (int)TargetPercent);
			else
				LHSPrintfSetString(byte_E8C1B0, "%5.1f fps", MeasuredFPS);
		}
		short v7 = -1; // {0xFFFF, 0xFF} passed by address
		char  v8 = -1;
		sub_7E45F0(width - 7 * strlen(byte_E8C1B0), 0, (int)byte_E8C1B0, (int)&v7, 0);
	}

	EnterCriticalSection(&LHScreen::CriticalSection);
	EnterCriticalSection(&LHScreen::CriticalSection);
	LHSys::GetMouse().Locked = true;
	LeaveCriticalSection(&LHScreen::CriticalSection);
	LHSys::GetMouse().Draw(LH_SCREEN_BUFFER_0x0, LH_MOUSE_EVENT_TYPE_0x1);
	int flipResult = LHFlip(clear);
	LeaveCriticalSection(&LHScreen::CriticalSection);

	if ((unsigned char)sub_7DB910())
		sub_7DB940();
	return flipResult;
}

// BW1W120 007de200 BW1M119 0114d500 (LHCombined Release)
int LHScreen::Clear(LHColor* colour, LHRegion* region)
{
	if (LH3DRenderIsInit())
	{
		sub_87FC80();
		return 0;
	}

	if ((unk_E8C1AB & 1) == 0)
	{
		unk_E8C1AB |= 1u;
		atexit(nullsub_93);
	}

	RECT*    rect = region ? &unk_E8C198 : NULL;
	LHColor* c = colour;
	if (!colour)
		c = &unk_E8C1A8;
	unk_E8C130.dwSize = 100;
	if (region)
		region->GetRect(&unk_E8C198);

	if (depth == 16)
	{
		LHPixel16Set(*(uint16_t*)&c->b);
		unk_E8C130.dwFillColor = (uint16_t)(uintptr_t)region; // NOTE: decompiler artifact; verify against a 16bpp build
	}
	else
	{
		// Pack B,G,R into a 0x00RRGGBB colour-fill value.
		unk_E8C130.dwFillColor = c->b | (*(uint16_t*)&c->g << 8);
	}

	PBackSurface->Blt(rect, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &unk_E8C130);
	return 0;
}

// BW1W120 007de2f0 BW1M119 0114d470 (LHCombined Release)
void LHScreen::SetMSWindowHandle(OpaqueWindowPtr* window)
{
	IDirectDrawClipper* clipper = PClipper;
	MsWindowHandle = (HWND)window;
	clipper->SetHWnd(0, (HWND)window);
	SetMSOffset();
}

// BW1W120 007de320 BW1M119 01009bf0 (LHCombined Release)
uint16_t LHScreen::SetTimingStats()
{
	if (frameTimerSpeed == 0.0f)
	{
		LHTimer* t = (LHTimer*)fpsTimer;
		DWORD    tick = GetTickCount();
		float    speed = t->SpeedUpFactor;
		t->TickCount = tick;
		t->ElapsedTime = 0;
		if (speed != 0.0f)
		{
			t->SpeedUpFactor2 = t->SpeedUpFactor;
			t->SetSpeedUpFactor(0.0f);
		}
		float saved = t->SpeedUpFactor2;
		t->SpeedUpFactor = 0.0000099999997f;
		t->ElapsedTime = (int)((double)(GetTickCount() - t->TickCount) * t->SpeedUpFactor + t->ElapsedTime);
		t->TickCount = GetTickCount();
		t->SpeedUpFactor = saved;
	}

	++FrameAccum;
	if ((unsigned int)(int)((double)(GetTickCount() - frameTimerTick) * frameTimerSpeed + FrameTimerAccum) <= 0x7D0)
		return 0;

	DWORD   now = GetTickCount();
	double  v7 = (double)FrameAccum * 1000.0;
	__int64 ms = (unsigned int)(int)((double)(now - frameTimerTick) * frameTimerSpeed + FrameTimerAccum);
	FrameAccum = 0;
	MeasuredFPS = (float)(v7 / (double)ms);

	DWORD tick = GetTickCount();
	float speed = frameTimerSpeed;
	frameTimerTick = tick;
	FrameTimerAccum = 0;
	if (speed != 0.0f)
	{
		FrameTimerSavedSpeed = frameTimerSpeed;
		FrameTimerAccum = (int)((double)(GetTickCount() - frameTimerTick) * frameTimerSpeed + FrameTimerAccum);
		frameTimerTick = GetTickCount();
		frameTimerSpeed = 0.0f;
	}
	float saved = FrameTimerSavedSpeed;
	frameTimerSpeed = 0.0000099999997f;
	FrameTimerAccum = (int)((double)(GetTickCount() - frameTimerTick) * frameTimerSpeed + FrameTimerAccum);
	frameTimerTick = GetTickCount();
	frameTimerSpeed = saved;
	return 1;
}

// BW1W120 007de580 BW1M119 0114d2f0 (LHCombined Release)
int LHScreen::LHFlip(bool32_t clear)
{
	if (windowed)
	{
		RECT dst;
		dst.left = MsClientOffset.x;
		dst.right = MsClientOffset.x + width;
		dst.top = MsClientOffset.y;
		dst.bottom = MsClientOffset.y + height;
		PPrimarySurface->Blt(&dst, PBackSurface, NULL, DDBLT_WAIT, NULL);
	}
	else
	{
		PPrimarySurface->Flip(NULL, flipFlags);
	}

	if (clear)
	{
		if (!windowed)
		{
			uint32_t oldFront = FrontAddress;
			int      oldBackPixelPitch = backPixelPitch;
			FrontAddress = backAddress;
			int oldFrontPixelPitch = FrontPixelPitch;
			backAddress = oldFront;
			FrontPixelPitch = oldBackPixelPitch;
			backPixelPitch = oldFrontPixelPitch;
			sub_FC1285(oldFront);
		}
		Clear(NULL, NULL);
	}
	return 0;
}

// BW1W120 007de630 BW1M119 0114d1d0 (LHCombined Release)
int LHScreen::BlitToMSWindow(LHRegion* region, LHCoord* coord, int param_3)
{
	RECT src;
	region->GetRect(&src);
	RECT dst;
	dst.left = MsClientOffset.x + coord->x;
	dst.top = MsClientOffset.y + coord->y;
	dst.right = dst.left - src.left + src.right;
	dst.bottom = dst.top - src.top + src.bottom;
	PPrimarySurface->Blt(&dst, PBackSurface, &src, DDBLT_WAIT, NULL);
	if (param_3)
		Clear(NULL, region);
	return 0;
}

// BW1W120 007de6c0 BW1M119 0114d180 (LHCombined Release)
int LHScreen::GetMSDesktopParams(uint16_t* width, uint16_t* height, uint8_t* depth)
{
	return 0;
}

// BW1W120 007de6d0 BW1M119 0114d100 (LHCombined Release)
void LHScreen::AltTabDeactivate()
{
	if (WindowedNotifyAltTabCallbackFunction)
		WindowedNotifyAltTabCallbackFunction(0);
	LH3DVRAMTexReleaseAll();
	AltTabbedAway = 1;
}

// BW1W120 007de6f0 BW1M119 0114d050 (LHCombined Release)
void LHScreen::AltTabReactivate()
{
	PPrimarySurface->Restore();
	PBackSurface->Restore();
	LH3DRender::ZBufferSurface->Restore();
	LH3DVRAMTexAllocAllVRAM();
	if (WindowedNotifyAltTabCallbackFunction)
		WindowedNotifyAltTabCallbackFunction(1);
	AltTabbedAway = 0;
}

// BW1W120 007de730 BW1M119 0114cef0 (LHCombined Release)
int LHScreen::RunInMSWindow(int in_window)
{
	if (g_b_voodoo2)
		return 0;

	int result = 0;
	if (!unk_E8C5E4)
	{
		unk_E8C5E4 = 1;
		EnterCriticalSection(&LHScreen::CriticalSection);
		LeaveCriticalSection(&LHScreen::CriticalSection);
		int wasOpened = opened;
		if (in_window == windowed)
			return 0;
		sub_7E69B0();
		windowed = (windowed == 0);
		if (wasOpened == 1)
			result = ChangeMode(width, height, depth);
		EnterCriticalSection(&LHScreen::CriticalSection);
		LHSurfaceRestoreAll(1);
		LeaveCriticalSection(&LHScreen::CriticalSection);
		SetMSOffset();
		if (WindowedNotifyCallBackFunction)
			WindowedNotifyCallBackFunction(in_window);
		unk_E8C5E4 = 0;
	}
	return result;
}

// BW1W120 007de820 BW1M119 0114ce00 (LHCombined Release)
int LHScreen::SetMSOffset()
{
	POINT point;
	point.y = 0;
	point.x = 0;
	if (windowed)
	{
		if (ClientToScreen(MsWindowHandle, &point))
		{
			MsClientOffset.x = (int16_t)point.x;
			MsClientOffset.y = (int16_t)point.y;
			// Byte address of the window client origin within the primary surface.
			DrawAddress = FrontAddress + (((unsigned int)depth * (point.x + point.y * FrontPixelPitch)) >> 3);
			return 0;
		}
		return 2;
	}
	MsClientOffset.x = 0;
	MsClientOffset.y = 0;
	return 0;
}

// BW1W120 007de930 BW1M119 0114cc60 (LHCombined Release)
int LHScreen::SaveBitmap()
{
	char fileName[MAX_PATH];
	sub_8A5440(fileName);

	int count = 1;
	CreateDirectoryA("Screen Shots", NULL);
	WIN32_FIND_DATAA findData;
	HANDLE           find = FindFirstFileA(".\\Screen Shots\\*.bmp", &findData);
	if (find != INVALID_HANDLE_VALUE)
	{
		count = 2;
		if (FindNextFileA(find, &findData))
		{
			do
				++count;
			while (FindNextFileA(find, &findData));
		}
	}
	sprintf(fileName, ".\\Screen Shots\\B&W Screen %i.bmp", count);

	// Bitmap header captured for the save scope guard.
	int   bmpWidth = width;
	int   bmpHeight = height;
	short bmpBitCount = 24;
	int   bmpPitch = backPixelPitch;
	short bmpRedMask = (short)RedMask;
	short bmpGreenMask = (short)GreenMask;
	short bmpBlueMask = (short)BlueMask;
	short bmpAlignPad = 0;
	(void)bmpWidth;
	(void)bmpHeight;
	(void)bmpBitCount;
	(void)bmpPitch;
	(void)bmpRedMask;
	(void)bmpGreenMask;
	(void)bmpBlueMask;
	(void)bmpAlignPad;

	EnterCriticalSection(&LHScreen::CriticalSection);
	EnterCriticalSection(&LHScreen::CriticalSection);
	LHSys::GetMouse().Locked = true;
	LeaveCriticalSection(&LHScreen::CriticalSection);
	LHSys::GetMouse().Draw(LH_SCREEN_BUFFER_0x0, LH_MOUSE_EVENT_TYPE_0x1);
	LeaveCriticalSection(&LHScreen::CriticalSection);

	int result = sub_8A5590(fileName, backAddress);
	nullsub_203(fileName);
	return result;
}

// BW1W120 007dec80 BW1M119 0114c650 (LHCombined Release)
int LHScreen::GetAvailableVidMem()
{
	IDirectDraw2* dd2;
	LHSys::GetScreen().PDirectDraw->QueryInterface(IID_IDirectDraw2, (void**)&dd2);
	DDSCAPS caps;
	caps.dwCaps = DDSCAPS_VIDEOMEMORY; // 0x4000
	DWORD total;
	DWORD freeMem;
	dd2->GetAvailableVidMem(&caps, &total, &freeMem);
	return freeMem;
}

// BW1W120 007decc0 BW1M119 0114c5d0 (LHCombined Release)
int LHScreen::WaitForVerticalBlank()
{
	return PDirectDraw->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN, 0) != 0 ? 2 : 0;
}

void LHScreen::SetDriver(unsigned long driver) {}

// BW1W120 007ded50 BW1M119 0103d180 (LHCombined Release)
int LHScreen::IsAppMinimized()
{
	return LHSys::TheSystem.AppMinimized;
}
