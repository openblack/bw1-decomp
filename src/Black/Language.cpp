#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string>
#endif

#include "Language.h"

#include <Lionhead/LHDLL/ver1.0/LHDLL.h>

#include "ColourConstants.h"

#define LANGUAGE_PLUGIN_PATH "Plug Ins\\Language"

GLanguage::GLanguage()
{
	LanguageDLL = NULL;
}

GLanguage::~GLanguage()
{
	if (LanguageDLL != NULL)
	{
		LanguageDLL->UnInitialise();
		LanguageDLL->UnLoad();
		LanguageDLL = NULL;
	}
}

void GLanguage::Load()
{
	LanguageDLL = LHDLL::Create(LANGUAGE_PLUGIN_PATH);
	if (LanguageDLL != NULL)
	{
		LanguageDLL->Load(NULL);
		LanguageDLL->Initialise();
	}
}
