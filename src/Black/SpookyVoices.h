#ifndef BW1_DECOMP_SPOOKY_VOICES_INCLUDED_H
#define BW1_DECOMP_SPOOKY_VOICES_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "Base.h" /* For struct Base */

#define SOUNDEX_CHARACTER_MASK 0x60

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

class GSpookyVoices : public Base
{
public:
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
	// BW1W120 0072e630 BW1M119 01150870
	bool PerformSoundexComparison(wchar_t* first, wchar_t* second);
	// BW1W120 0072e6e0 BW1M119 01150790
	bool SoundexOverlap(wchar_t* name, wchar_t* words);
};

#endif /* BW1_DECOMP_SPOOKY_VOICES_INCLUDED_H */
