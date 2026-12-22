#include "HelpSpirit.h"

#include <windows.h> /* For HINSTANCE in LHSystem.h */

#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_INTERRUPTION_01, HELP_TEXT_INTERRUPTION_06, HELP_TEXT_INTERRUPTION_14, HELP_TEXT_INTERRUPTION_19 */

#include <Lionhead/LHLib/ver5.0/LHSystem.h> /* For LHSys::TheSystem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>    /* For NEW */

#include "Game.h"
#include "HelpDudeControl.h"
#include "HelpSpiritInfo.h"
#include "HelpSystem.h"
#include "Landscape.h"
#include "Rand.h" /* For struct GRand */

HelpSpiritInfo HelpSpiritInfo::Infos[HELP_SPIRIT_TYPE_LAST];

HelpSpirit::HelpSpirit(const MapCoords& coords, HELP_SPIRIT_TYPE type)
	: Object(coords, &HelpSpiritInfo::GetInfo()[type]), Type(type)
{
}

HelpSpirit* HelpSpirit::Create(const MapCoords& coords, HelpSystem* help_system, HELP_SPIRIT_TYPE type)
{
	HelpSpirit* spirit = NEW(26) HelpSpirit(coords, type);
	if (spirit != NULL)
	{
		HelpDudeControl* dudeControl = help_system->DudeControl;
		HelpDude*        dude = dudeControl->Dudes[GetDudeType(type)];
		spirit->Game3dObject = (Game3DObject*)dude->DrawObject;
	}
	return spirit;
}

void HelpSpirit::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	InitialiseIsFixedForMapList();
	HelpDudeControl* dudeControl = GGame::g_game->help_system->DudeControl;
	HelpDude*        dude = dudeControl->Dudes[GetDudeType()];
	Game3dObject = (Game3DObject*)dude->DrawObject;
}

void HelpSpirit::Eject(bool32_t appear)
{
	LookObject = NULL;
	PointObject = NULL;
	if (appear)
	{
		HelpDudeControl* dudeControl = GGame::g_game->help_system->DudeControl;
		dudeControl->MakeAppear(GetDudeType());
	}
	else
	{
		HelpDudeControl* dudeControl = GGame::g_game->help_system->DudeControl;
		dudeControl->EmitDude(GetDudeType());
	}
}

void HelpSpirit::InterruptTalking(bool32_t disappear)
{
	HelpDudeControl* dudeControl = GGame::g_game->help_system->DudeControl;
	dudeControl->InterruptTalking(GetDudeType(), disappear);
}

bool32_t HelpSpirit::IsEjected() const
{
	return !IsHome();
}

bool32_t HelpSpirit::IsHome() const
{
	HelpDudeControl* dudeControl = GGame::g_game->help_system->DudeControl;
	return dudeControl->IsHome(GetDudeType());
}

void HelpSpirit::PlayAnim(float x, float y, ANIMLIST anim, float speed)
{
	HELPDUDE_ENUM dude = GetDudeType();
	float         width = LHSys::TheSystem.screen.Width();
	float         height = LHSys::TheSystem.screen.Height();
	float         screenX = x * width;
	float         screenY = y * height;
	GGame::g_game->help_system->DudeControl->EmitDude(dude);
	GGame::g_game->help_system->DudeControl->PlayAnimAtPos(dude, screenX, screenY, anim, speed);
}

#ifdef VERSION_BW1WCI
void HelpSpirit::PlayAnim(const LHPoint& pos, ANIMLIST anim, float speed)
{
	HELPDUDE_ENUM dude = GetDudeType();
	GGame::g_game->help_system->DudeControl->EmitDude(dude);
	GGame::g_game->help_system->DudeControl->PlayAnimAtPosFlyIn(dude, pos, anim, speed);
}
#endif

bool32_t HelpSpirit::IsPlayingAnim()
{
	return GGame::g_game->help_system->DudeControl->Dudes[GetDudeType()]->IsAnimPlaying();
}

void HelpSpirit::Cling(float x, float y)
{
	HELPDUDE_ENUM dude = GetDudeType();
	float         width = LHSys::TheSystem.screen.Width();
	float         height = LHSys::TheSystem.screen.Height();
	float         screenX = x * width;
	float         screenY = y * height;
	GGame::g_game->help_system->DudeControl->ClingDude(dude, screenX, screenY);
}

void HelpSpirit::Fly(float x, float y)
{
	HELPDUDE_ENUM dude = GetDudeType();
	float         width = LHSys::TheSystem.screen.Width();
	float         height = LHSys::TheSystem.screen.Height();
	float         screenX = x * width;
	float         screenY = y * height;
	GGame::g_game->help_system->DudeControl->FlyToPos(dude, screenX, screenY);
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

void HelpSpirit::ProcessPointAtObject()
{
	if (PointObject != NULL)
	{
		if (!PointObject->IsAvailable())
		{
			ClearPointing();
			return;
		}

		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(PointObject->Pos, point);
		point.y += PointObject->GetHeight();
		HelpDudeControl* dudeControl = GGame::g_game->help_system->DudeControl;
		dudeControl->SetPoint(GetDudeType(), point, FlyToPoint, HELP_SPIRIT_POINT_SIDE_OFFSET,
		                      HELP_SPIRIT_POINT_HEIGHT_OFFSET);
	}
}

void HelpSpirit::ProcessLookAtObject()
{
	if (LookObject != NULL)
	{
		if (!LookObject->IsAvailable())
		{
			ClearLooking();
			return;
		}

		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(LookObject->Pos, point);
		HelpDudeControl* dudeControl = GGame::g_game->help_system->DudeControl;
		dudeControl->SetPoint(GetDudeType(), point, false, HELP_SPIRIT_POINT_SIDE_OFFSET,
		                      HELP_SPIRIT_POINT_HEIGHT_OFFSET);
	}
}

void HelpSpirit::Home(bool32_t disappear)
{
	PointObject = NULL;
	LookObject = NULL;
	if (disappear)
	{
		HelpDudeControl* dudeControl = GGame::g_game->help_system->DudeControl;
		dudeControl->MakeDisappear(GetDudeType());
	}
	else
	{
		HelpDudeControl* dudeControl = GGame::g_game->help_system->DudeControl;
		dudeControl->SendHome(GetDudeType());
	}
}

HELPDUDE_ENUM HelpSpirit::GetDudeType() const
{
	return Type == HELP_SPIRIT_TYPE_GOOD ? HELPDUDE_GOOD : HELPDUDE_EVIL;
}

HELPDUDE_ENUM HelpSpirit::GetDudeType(HELP_SPIRIT_TYPE type)
{
	return type == HELP_SPIRIT_TYPE_GOOD ? HELPDUDE_GOOD : HELPDUDE_EVIL;
}

uint32_t HelpSpirit::Process()
{
	ProcessPointAtObject();
	ProcessLookAtObject();
	return true;
}

uint32_t HelpSpirit::GetBitterInterruptComment(HELP_SPIRIT_TYPE type)
{
	if (type == HELP_SPIRIT_TYPE_GOOD)
	{
		return HELP_TEXT_INTERRUPTION_06 + GRand::LocalRand(HELP_SPIRIT_BITTER_INTERRUPT_COMMENT_COUNT);
	}
	return HELP_TEXT_INTERRUPTION_19 + GRand::LocalRand(HELP_SPIRIT_BITTER_INTERRUPT_COMMENT_COUNT);
}

uint32_t HelpSpirit::GetInterruptCough(HELP_SPIRIT_TYPE type)
{
	if (type == HELP_SPIRIT_TYPE_GOOD)
	{
		return HELP_TEXT_INTERRUPTION_01 + GRand::LocalRand(HELP_SPIRIT_INTERRUPT_COUGH_COUNT);
	}
	return HELP_TEXT_INTERRUPTION_14 + GRand::LocalRand(HELP_SPIRIT_INTERRUPT_COUGH_COUNT);
}
