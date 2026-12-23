#ifndef BW1_DECOMP_LANGUAGE_INCLUDED_H
#define BW1_DECOMP_LANGUAGE_INCLUDED_H

#include <assert.h> /* For static_assert */

#include "Base.h" /* For struct Base */

class LHDLL;

class GLanguage : public Base
{
public:
	LHDLL* LanguageDLL;

	// Override methods

	// BW1W120 005e6790 BW1M119 01516d40
	virtual ~GLanguage();

	// Constructors

	// BW1W120 005e6750 BW1M119 0113ed40
	GLanguage();

	// Non-virtual methods

	// BW1W120 005e67c0 BW1M119 0143f4a0
	void Load();
};

#endif /* BW1_DECOMP_LANGUAGE_INCLUDED_H */
