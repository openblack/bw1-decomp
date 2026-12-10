#include "Global.h"
#include "Audio.h"

#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

void GGlobal::InitialiseAudio()
{
	audio = NEW(46) GAudio;
	LHResetFPU();
}

void GGlobal::CloseAudio()
{
	if (audio != NULL)
	{
		audio->ToBeDeleted(false);
	}
	audio = NULL;
}
