#include "GameArea.h"

#include <stdio.h>
#include <string.h>

#include "Setup.h"

bool32_t GameArea::SaveObject(LHOSFile& file, const MapCoords& origin)
{
	char      command[200];
	char      position[100];
	MapCoords coords = &origin != NULL ? Pos - origin : Pos;

	sprintf(command, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_AREA), coords.ConvertToText(position),
	        Radius);
	GSetup::WriteToFile(this, file, command, strlen(command));
	return true;
}
