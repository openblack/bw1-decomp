#include "HelpSpirit.h"

#include "Game.h"
#include "HelpDudeControl.h"
#include "HelpSystem.h"

uint32_t HelpSpirit::SaveObject(LHOSFile& param_1, const MapCoords* param_2)
{
	return 0;
}

bool32_t HelpSpirit::ValidForPlaceInHand(GInterfaceStatus* param_1)
{
	return false;
}

void HelpSpirit::ClearPointing()
{
	PointObject = NULL;
	HelpDudeControl* dudeControl = GGame::g_game->help_system->DudeControl;
	dudeControl->ClearPoint(GetDudeType());
}

void HelpSpirit::ClearLooking()
{
	LookObject = NULL;
	HelpDudeControl* dudeControl = GGame::g_game->help_system->DudeControl;
	dudeControl->ClearLookPoint(GetDudeType());
}

HELPDUDE_ENUM HelpSpirit::GetDudeType() const
{
	return Type == HELP_SPIRIT_TYPE_GOOD ? HELPDUDE_GOOD : HELPDUDE_EVIL;
}
