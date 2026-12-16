#include "HelpSpirit.h"

#include "Game.h"
#include "HelpDudeControl.h"
#include "HelpSystem.h"
#include "Landscape.h"

uint32_t HelpSpirit::SaveObject(LHOSFile& param_1, const MapCoords* param_2)
{
	return 0;
}

bool32_t HelpSpirit::ValidForPlaceInHand(GInterfaceStatus* param_1)
{
	return false;
}

void HelpSpirit::Look(const LHPoint& point)
{
	HELPDUDE_ENUM dude = GetDudeType();
	GGame::g_game->help_system->DudeControl->EmitDude(dude);
	GGame::g_game->help_system->DudeControl->SetLookPoint(dude, point);
	LookObject = NULL;
}

void HelpSpirit::Look(GameThingWithPos* thing)
{
	if (thing != NULL && thing->IsAvailable())
	{
		HELPDUDE_ENUM dude = GetDudeType();
		GGame::g_game->help_system->DudeControl->EmitDude(dude);
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(thing->Pos, point);
		GGame::g_game->help_system->DudeControl->SetLookPoint(dude, point);
		LookObject = thing;
	}
}

void HelpSpirit::Point(const LHPoint& point, bool32_t in_world)
{
	HELPDUDE_ENUM dude = GetDudeType();
	GGame::g_game->help_system->DudeControl->EmitDude(dude);
	GGame::g_game->help_system->DudeControl->SetPoint(dude, point, in_world, HELP_SPIRIT_POINT_SIDE_OFFSET,
	                                                  HELP_SPIRIT_POINT_HEIGHT_OFFSET);
	FlyToPoint = in_world;
	PointObject = NULL;
}

void HelpSpirit::Point(const LHCoord& coord)
{
	HELPDUDE_ENUM dude = GetDudeType();
	GGame::g_game->help_system->DudeControl->EmitDude(dude);
	GGame::g_game->help_system->DudeControl->SetPoint(dude, coord);
	FlyToPoint = false;
	PointObject = NULL;
}

void HelpSpirit::Point(GameThingWithPos* thing, bool32_t in_world)
{
	if (thing != NULL && thing->IsAvailable())
	{
		HELPDUDE_ENUM dude = GetDudeType();
		GGame::g_game->help_system->DudeControl->EmitDude(dude);
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(thing->Pos, point);
		point.y += thing->GetHeight();
		GGame::g_game->help_system->DudeControl->SetPoint(dude, point, in_world, HELP_SPIRIT_POINT_SIDE_OFFSET,
		                                                  HELP_SPIRIT_POINT_HEIGHT_OFFSET);
		FlyToPoint = in_world;
		PointObject = thing;
	}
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
