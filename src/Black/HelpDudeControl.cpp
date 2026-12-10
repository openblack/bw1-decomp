#include "HelpDudeControl.h"

void HelpDudeControl::DontTalk(HELPDUDE_ENUM dude)
{
	Dudes[dude]->StopSentence();
	InterruptCough[dude] = false;
	Talking[dude] = false;
}
