#ifndef BW1_DECOMP_SPOOKY_VOICES_INCLUDED_H
#define BW1_DECOMP_SPOOKY_VOICES_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "Base.h" /* For struct Base */

#define SOUNDEX_CHARACTER_MASK 0x60

#define SPOOKY_VOICES_CHECK_INTERVAL           100
#define SPOOKY_VOICES_MAX_CHECKS_BETWEEN_PLAYS 1000.0f
#define SPOOKY_VOICES_NAME_COUNT               100
#define SPOOKY_VOICES_PITCH_VARIATION          0.65f
#define SPOOKY_VOICES_VOLUME_VARIATION         0.8f
#define SPOOKY_VOICES_MAX_PAN                  180
#define SPOOKY_VOICES_PITCH_NORMAL             100.0f
#define SPOOKY_VOICES_USER_NAME_LENGTH         0x200
#define SPOOKY_VOICES_USER_INFO_REGISTRY_KEY   "Software\\Microsoft\\MS Setup (ACME)\\User Info"
#define SPOOKY_VOICES_USER_NAME_REGISTRY_VALUE "DefName"

enum SOUNDEX_CODE
{
	SOUNDEX_CODE_NONE = 0,
	SOUNDEX_CODE_BFPV,
	SOUNDEX_CODE_CGJKQSXZ,
	SOUNDEX_CODE_DT,
	SOUNDEX_CODE_L,
	SOUNDEX_CODE_MN,
	SOUNDEX_CODE_R,
};

class LH_AudioBank;
class LH_SamplePlayOptions;

class GSpookyVoices : public Base
{
public:
	LH_AudioBank*         Bank;            /* 0x08 */
	LH_SamplePlayOptions* PlayOptions;     /* 0x0c */
	unsigned long         NameSample;      /* 0x10 */
	uint32_t              ChecksSincePlay; /* 0x14 */
	uint32_t              CheckCountdown;  /* 0x18 */

	// BW1W120 0072e240 BW1M119 01150f30
	GSpookyVoices();

	// BW1W120 0072e870 BW1M119 01150520
	static void GetPlayerName();
	// BW1W120 0072e2a0 BW1M119 01150d90
	static void Init();
	// BW1W120 0072e280 BW1M119 01150e40
	static void Close();
	// BW1W120 0072e310 BW1M119 010913c0
	static void Process();

	// BW1W120 0072e250 BW1M119 01150ea0
	virtual ~GSpookyVoices();

	// BW1W120 00da0830
	static GSpookyVoices Voices;

	// BW1W120 0072e4e0 BW1M119 01150a80
	int SoundExCode(wchar_t* text);
	// BW1W120 0072e5c0 BW1M119 011509a0
	int GetNextSoundexCode(wchar_t*& text);
	// BW1W120 0072e3b0 BW1M119 01150cb0
	bool32_t RightTime();
	// BW1W120 0072e3f0 BW1M119 01150b30
	void Play();
	// BW1W120 0072e630 BW1M119 01150870
	bool PerformSoundexComparison(wchar_t* first, wchar_t* second);
	// BW1W120 0072e6e0 BW1M119 01150790
	bool SoundexOverlap(wchar_t* name, wchar_t* words);
	// BW1W120 0072e740 BW1M119 01150680
	unsigned long GetName();
	// BW1W120 0072e7e0 BW1M119 01150590
	bool32_t TrySoundex(wchar_t* name, unsigned long& sample);
};
static_assert(sizeof(GSpookyVoices) == 0x1c, "Data type is of wrong size");

#endif /* BW1_DECOMP_SPOOKY_VOICES_INCLUDED_H */
