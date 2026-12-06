#include "ZeroPointConstants.h"

#include <iostream>

#include "PSysEditor.h"

#include "ColourConstants.h" /* For White */
#include "HalfLifeConstants.h"
#include "GameTimeConstants.h"

bool32_t PSysEditorInterface::PCInput(LH_KEY key, unsigned short modifier)
{
	return false;
}

bool32_t PSysEditorInterface::IsActive()
{
	return false;
}

void PSysEditorInterface::Init() {}

void PSysEditorInterface::Close() {}

void PSysEditorInterface::ProcessFrameInputs() {}

void PSysEditorInterface::Draw3D() {}

void PSysEditorInterface::ProcessGameTurn() {}

int PSysEditorInterface::ProcessHand(const MapCoords& coords, int, int)
{
	return 1;
}
