#ifdef VERSION_BW1WCI

#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "ColourConstants.h" /* For White */

#include "Joypad.h"

#include <windows.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <chlasm/AllMeshes.h>
#include <chlasm/CreatureEnum.h>

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DLine.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

#include "Camera.h"
#include "CameraModeFree.h"
#include "Citadel.h"
#include "Creature.h"
#include "Creature3D.h"
#include "CreatureInfo.h"
#include "CreatureMental.h"
#include "EditorIconBase.h"
#include "Game.h"
#include "Game3DObject.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "MagicEffectInfo.h"
#include "MagicInfo.h"
#include "PCMain.h"
#include "PlaceSupport.h"
#include "SubArgument.h"
#include "Utils.h"
#include "Villager.h"
#include "WorshipSite.h"
#include "WorshipSpellIcon.h"

// BW1WCI 009828c4 BW1MCI119 null
const float SpeedPerStickMovement = 1.2f;

float  Joypad::Scale = 1.5f;
Joypad g_joypad;

Joypad::Joypad()
{
	field_0x8 = 0.0f;
	field_0xc = 0.0f;
	field_0x0 = 40.0f;
	field_0x4 = 40.0f;
	LookPoint.SetNull();
	Looking = false;
	Moving = false;
	LookHeading = 0.0f;
	MoveHeading = 0.0f;
	SearchRadius = 10.0f;
	SearchLineAlpha = 1.0f;
	SearchStep = 0.5f;
	Scale = 1.0f;
}

Joypad::~Joypad() {}

void Joypad::Process()
{
	Pad = LHSys::TheSystem.joypads.GetJoypad(0);
	if (ARGS_JOYPAD && Pad != NULL)
	{
		Setup();
		ReadInput();
		ControlCreature();
	}
}

void Joypad::Setup()
{
	Creature* creature = GGame::g_game->MyPlayer()->creature.Get();
	if (creature == NULL)
	{
		LHPoint point(LH3DTech::GetCameraTarget());
		point.x = 2869.0f;
		point.z = 2795.0f;
		creature = Creature::CreateCreature(MapCoords(point), &CreatureInfo::Infos[0], GGame::g_game->MyPlayer());
		creature->mind->AddBeliefAboutObject(creature, creature);
		LookPoint = creature->Pos.GetLHPoint();
	}
	if (creature->IsLeashWorking() == NULL)
	{
		GGame::g_game->MyPlayer()->GetLeaderInterfaceStatus()->GetInterface()->ToggleLeash();
	}
	if (dynamic_cast<CameraModeJoyPad*>(GGame::g_game->GetCamera()->GetCurrentMode()) == NULL)
	{
		NEW(106) CameraModeJoyPad(GGame::g_game->GetCamera(), creature);
	}
	if (DestinationMarker == NULL)
	{
		DestinationMarker = Game3DObject::Create(LH3DObject::STATIC);
		DestinationMarker->SetDynamicLighting(true);
		DestinationMarker->SetCastDynamicShadow(true);
		DestinationMarker->importance = 1.0f;
		DestinationMarker->SetMesh(LH3DMesh::GetPackedMesh(MSH_B_CAMPFIRE), NULL, NULL);
	}
}

void Joypad::ReadInput()
{
	LHSys::TheSystem.joypads.Poll();
	GCamera* camera = GGame::g_game->GetCamera();
	LHPoint  origin;
	camera->GetPosition(origin);
	LHPoint focus;
	camera->GetFocus(focus);
	CameraHeading = GCamera::GetHeadingFromPoints(origin, focus);
	Spells.Update();
}

void Joypad::ControlCreature()
{
	Creature*     creature = GGame::g_game->MyPlayer()->creature.Get();
	LH3DCreature* creature3d = creature->GetCreature3D();
	LHPoint       destination = creature->Pos.GetLHPoint();
	if (IsLeftStickMoved())
	{
		float stickX = Pad->LeftStick[0];
		float stickY = Pad->LeftStick[1];
		float x = -stickX;
		float y = stickY;
		float heading = creature->GetCreature3D()->Heading;
		if (!Moving)
		{
			MoveHeading = -heading;
		}
		Moving = true;
		float movement = Pad->LeftStick[0] * Pad->LeftStick[0] + Pad->LeftStick[1] * Pad->LeftStick[1];
		float speed = (movement > 2.0f ? 2.0f : movement) * SpeedPerStickMovement + 0.3f;
		if (fabs(creature3d->RequiredSpeed - speed) > 0.2f)
		{
			creature3d->SetRequiredSpeed(speed);
		}
		float moveX = x * cos(MoveHeading) + y * sin(MoveHeading);
		float moveZ = y * cos(MoveHeading) - x * sin(MoveHeading);
		destination += LHPoint(moveX * 5.0f, 0.0f, moveZ * 5.0f);
		if (!LH3DCreature::IsDestinationValid(&destination))
		{
			LHPoint direction(moveX, 0.0f, moveZ);
			direction.SetLength(1.0f);
			for (float distance = 1.0f; distance < 20.0f; distance += 1.0f)
			{
				destination = creature->Pos.GetLHPoint() + direction * distance;
				if (LH3DCreature::IsDestinationValid(&destination))
				{
					break;
				}
			}
		}
		MapCoords coords(destination);
		creature->mind->agenda.Destination = coords;
		bool32_t stopCurrentAction = true;
		if (creature->mind->agenda.CommandState.Commanded &&
		    creature->mind->agenda.SubActionAgenda.GetCurrentSubAction()->Action ==
		        CREATURE_SUB_STATE_ACTIONS_MOVE_TO_POS)
		{
			stopCurrentAction = false;
		}
		else
		{
			creature3d->EndAnyAnimsRapidly();
		}
		creature->ForceActivityAndForceAction(CREATURE_DESIRE_TO_OBEY_PLAYER, NULL, CREATURE_MOVE_TO_POS,
		                                      creature->mind->GetBeliefAboutObject(creature), NULL, true,
		                                      stopCurrentAction);
		creature->mind->agenda.CommandState.Commanded = true;
		creature->mind->agenda.SubActionAgenda.ClearSubActionAgenda();
		creature->GoingBackToConfinedArea = true;
		float height = creature->GetHeight();
		if (height > 8.0f)
		{
			height = 8.0f;
		}
		creature->mind->agenda.SubActionAgenda.AddSubAction(CREATURE_SUB_STATE_ACTIONS_MOVE_TO_POS,
		                                                    NEW(199) SubArgumentPointAndFloat(destination, height),
		                                                    &Creature::LookWhileGoingTowardsPoint, NULL);
	}
	else if (Moving)
	{
		creature3d->StopMoving();
		creature->FinishActionUnsuccessfully("finishing joypad control", true, true);
		Moving = false;
	}
	if (IsRightStickMoved())
	{
		float stickX = Pad->RightStick[0];
		float stickY = Pad->RightStick[1];
		float x = -stickX;
		float y = stickY * 5.0f;
		float heading = creature->GetCreature3D()->Heading;
		if (!Looking)
		{
			LookHeading = -heading;
		}
		Looking = true;
		LHPoint direction(x * cos(LookHeading) + y * sin(LookHeading), 0.0f,
		                  y * cos(LookHeading) - x * sin(LookHeading));
		direction.SetLength(1.0f);
		LookPoint = creature->Pos.GetLHPoint() + direction * 25.0f;
		creature3d->SetLookPoint(&LookPoint);
		if (!Moving && creature->mind->agenda.CurrentPlan.creature_action != CREATURE_LOOK_AT_HAND)
		{
			creature->ForceActivityAndForceAction(CREATURE_DESIRE_TO_OBEY_PLAYER, NULL, CREATURE_LOOK_AT_HAND,
			                                      creature->mind->GetBeliefAboutObject(creature), NULL, true, true);
		}
		creature3d->SetLookPoint(&LookPoint);
	}
	else
	{
		if (Looking)
		{
			if (!Moving)
			{
				creature->FinishActionUnsuccessfully("finishing joypad control", true, true);
			}
			Looking = false;
		}
		float stickX = Pad->RightStick[0];
		float stickY = Pad->RightStick[1];
		float x = -stickX;
		float y = stickY;
		float lookX = x * cos(CameraHeading) + y * sin(CameraHeading);
		float lookZ = y * cos(CameraHeading) - x * sin(CameraHeading);
		LookPoint.x += lookX;
		LookPoint.z += lookZ;
		LookPoint.y = LH3DIsland::GetAltitude(LookPoint);
	}
	if (IsButtonPressed(0))
	{
		for (LHLinkedNode<Object*>* node = ObjectsInFront.GetStart(); node != NULL; node = node->next.Get())
		{
			Villager* villager = dynamic_cast<Villager*>(node->payload);
			if (villager != NULL)
			{
				AddFollower(villager);
			}
		}
	}
}

bool Joypad::IsLeftStickMoved()
{
	return Pad != NULL && (Pad->LeftStick[0] != 0.0f || Pad->LeftStick[1] != 0.0f);
}

bool Joypad::IsRightStickMoved()
{
	return Pad != NULL && (Pad->RightStick[0] != 0.0f || Pad->RightStick[1] != 0.0f);
}

bool Joypad::IsButtonPressed(int button)
{
	return Pad != NULL && Pad->Buttons[button];
}

void Joypad::Draw()
{
	Creature* creature = GGame::g_game->MyPlayer()->creature.Get();
	if (creature != NULL && ARGS_JOYPAD)
	{
		LHPoint destination = creature->mind->agenda.Destination.GetLHPoint();
		Spells.Draw();
		DestinationMarker->SetPosition(destination, 0.0f, 0.0f, 0.0f, 1.0f);
		DestinationMarker->AddDrawing();
		float   heading = creature->GetCreature3D()->Heading;
		LHPoint start = *creature->GetCreature3D()->GetHeadPos();
		LHPoint end;
		heading = (heading - HALF_PI_F);
		end = creature->Pos.GetLHPoint() + GUtils::GetPointFromAngle(heading, 25.0f);
		end.y = LH3DIsland::GetAltitude(end);
		LH3DLine::AddLine(start, end, &LH3DColor(LH3D_COLOR_CHANNEL_MAX, 0, 0), NULL);
		char text[100];
		sprintf(text, "Angle %.02f", CameraHeading);
		MapCoords coords(start);
		ShowLine::TextLine(ShowLine::SHOW_LINE_DEBUG, coords, text, 10.0f, NULL);
		start = creature->Pos.GetLHPoint();
		ObjectsInFront.RemoveAll();
		heading = creature->GetCreature3D()->Heading;
		heading = (heading - HALF_PI_F);
		ForEachPointInArc(start, heading - 1.0f, heading + 1.0f, SearchRadius, &Joypad::FindObjectsAtPoint, SearchStep);
		for (LHLinkedNode<Object*>* node = ObjectsInFront.GetStart(); node != NULL; node = node->next.Get())
		{
			Object* object = node->payload;
			start = object->Pos.GetLHPoint();
			end = start;
			end.y += 2.0f;
			sprintf(text, "%s:%d", object->GetDebugText(), GetIndexInFront(object));
			Villager* villager = dynamic_cast<Villager*>(object);
		}
	}
}

void Joypad::ForEachPointInArc(LHPoint centre, float start_angle, float end_angle, float radius,
                               void (Joypad::*callback)(LHPoint* point), float step)
{
	if (start_angle < -PI_F)
	{
		start_angle += TWO_PI;
		end_angle += TWO_PI;
	}
	if (end_angle > PI_F)
	{
		start_angle -= TWO_PI;
		end_angle -= TWO_PI;
	}
	if (start_angle > end_angle)
	{
		float angle = start_angle;
		start_angle = end_angle;
		end_angle = angle;
	}
	for (float angle = start_angle; angle <= end_angle; angle += step / radius)
	{
		for (float distance = step; distance < radius; distance += step)
		{
			LHPoint point = centre + GUtils::GetPointFromAngle(angle, distance);
			(this->*callback)(&point);
		}
	}
}

void Joypad::FindObjectsAtPoint(LHPoint* point)
{
	Creature* creature = GGame::g_game->MyPlayer()->creature.Get();
	point->y = LH3DIsland::GetAltitude(*point);
	LHPoint top = *point;
	top.y += 1.5f;
	LH3DColor topColor(LH3D_COLOR_CHANNEL_MAX, 0x7a, 0x7a, SearchLineAlpha * 60.0f);
	LH3DColor bottomColor(LH3D_COLOR_CHANNEL_MAX, 0x7a, 0x7a, SearchLineAlpha * 70.0f);
	LH3DLine::AddLine(*point, top, &bottomColor, &topColor);
	MapCoords coords(*point);
	Object*   object = coords.FindType(OBJECT_TYPE_ANY, NULL);
	while (object != NULL)
	{
		if (object != creature && !ObjectsInFront.IsThisInList(object) && object->Pos.GetDistance(coords) < SearchStep)
		{
			ObjectsInFront.Add(object);
		}
		object = coords.FindType(OBJECT_TYPE_ANY, object);
	}
}

void Joypad::AddFollower(Villager* villager)
{
	if (!Followers.IsThisInList(villager))
	{
		Followers.AddToEnd(villager);
	}
}

JoypadSpells::JoypadSpells()
{
	Clear();
}

void JoypadSpells::Clear()
{
	for (uint32_t type = 0; type < MAGIC_TYPE_LAST; ++type)
	{
		Available[type] = false;
		Chants[type] = 0.0f;
	}
	SpareChants = 0.0f;
}

float JoypadSpells::GetChants(MAGIC_TYPE type)
{
	return Available[type] ? Chants[type] : 0.0f;
}

void JoypadSpells::Update()
{
	float chants = g_joypad.Followers.count * JOYPAD_CHANTS_PER_VILLAGER + SpareChants;
	float chantsNeeded = 0.0f;
	float spellsToCharge = 0.0f;
	memset(Available, 0, sizeof(Available));
	for (uint32_t site = 0; site < MAX_WORSHIP_SITES; ++site)
	{
		WorshipSite* worshipSite = GGame::g_game->MyPlayer()->citadel->WorshipSites[site];
		if (worshipSite != NULL)
		{
			for (WorshipSpellIcon* icon = worshipSite->IconList.Get(); icon != NULL; icon = icon->next.Get())
			{
				MAGIC_TYPE type = icon->GetMagicType();
				Available[type] = true;
				if (GMagicInfo::Infos[type]->GetChantsRequiredToCreate() > Chants[type])
				{
					chantsNeeded += max(GMagicInfo::Infos[type]->GetChantsRequiredToCreate() - Chants[type], 0.0f);
					spellsToCharge += 1.0f;
				}
			}
		}
	}
	float share = chants / spellsToCharge;
	for (uint32_t type = 0; type < MAGIC_TYPE_LAST; ++type)
	{
		if (Available[type] && GMagicInfo::Infos[type]->GetChantsRequiredToCreate() > Chants[type])
		{
			float charged = share + Chants[type];
			charged = min(GMagicInfo::Infos[type]->GetChantsRequiredToCreate(), charged);
			chants -= charged - Chants[type];
			Chants[type] = charged;
		}
	}
	SpareChants += chants;
}

bool JoypadSpells::CastOnObject(MAGIC_TYPE type, Object* object)
{
	Creature* creature = GGame::g_game->MyPlayer()->creature.Get();
	if (creature != NULL && Available[type] && GMagicInfo::Infos[type]->GetChantsRequiredToCreate() <= Chants[type] &&
	    creature->CastSpellOnObject(type, object, 2.0f, false))
	{
		Chants[type] -= GMagicInfo::Infos[type]->GetChantsRequiredToCreate();
		return true;
	}
	return false;
}

bool JoypadSpells::CastAtPos(MAGIC_TYPE type, const MapCoords& coords)
{
	Creature* creature = GGame::g_game->MyPlayer()->creature.Get();
	if (creature != NULL && Available[type] && GMagicInfo::Infos[type]->GetChantsRequiredToCreate() <= Chants[type] &&
	    creature->CastSpellAtPos(type, coords, 2.0f, false))
	{
		Chants[type] -= GMagicInfo::Infos[type]->GetChantsRequiredToCreate();
		return true;
	}
	return false;
}

void JoypadSpells::Draw()
{
	long     screenWidth = LHSys::TheSystem.screen.Width();
	LHRegion textRegion(screenWidth - 116, 1, 116, EditorIconBase::TextHeight);
	LHRegion boxRegion(screenWidth - 118, 0, 118, EditorIconBase::TextHeight + 2.0f);
	for (uint32_t type = 0; type < MAGIC_TYPE_LAST; ++type)
	{
		if (Available[type])
		{
			LH3DColor boxColor(0, 0, 0, 0x60);
			EditorIconBase::DrawBox(&boxRegion, &boxColor, LH3D_COLOR_CHANNEL_MAX, false);
			LHRegion  barRegion = boxRegion;
			float     charged = min(Chants[type] / GMagicInfo::Infos[type]->GetChantsRequiredToCreate(), 1.0f);
			LH3DColor barColor;
			if (charged < 1.0f)
			{
				barColor.Set(0x60, 0x64, 0x46, 0x28);
			}
			else
			{
				barColor.Set(0x60, 0x78, 0x5a, 0x3c);
			}
			barRegion.end.x = barRegion.start.x + (long)(barRegion.Width() * charged);
			EditorIconBase::DrawBox(&barRegion, &barColor, LH3D_COLOR_CHANNEL_MAX, false);
			LH3DColor textColor(LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_CHANNEL_MAX, 0x60);
			char      text[200];
			sprintf(text, "%s: %.0f", GMagicInfo::Infos[type]->GetMagicEffectInfo()->name, Chants[type]);
			EditorIconBase::DrawText(textRegion, text, false, &textColor, NULL, EditorIconBase::DefaultIconFont);
			long height = EditorIconBase::TextHeight;
			boxRegion.start.y += height;
			boxRegion.end.y += height;
			textRegion.start.y += height;
			textRegion.end.y += height;
		}
	}
}

#endif /* VERSION_BW1WCI */
