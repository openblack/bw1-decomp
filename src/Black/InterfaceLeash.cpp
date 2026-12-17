#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "ColourConstants.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/Leash.h>

#include "Camera.h"
#include "CameraMode.h"
#include "ControlHand.h"
#include "Creature.h"
#include "Creature3D.h"
#include "Game.h"
#include "Game3DObject.h"
#include "HelpSystem.h"
#include "Interface.h"
#include "InterfaceLeash.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "LeashStatus.h"
#include "MultiMapFixed.h"
#include "Object.h"
#include "Player.h"
#include "Script.h"

// BW1W120 00d18598 BW1M119 null
static uint32_t UnusedStatic[2] = {0};

void GInterface::GetLeashStartPoint(LHPoint* point, bool use_safe_buffer)
{
	GameThingWithPos* thing = status->LeashStatus->GetObjectAttachedTo();
	if (thing != NULL)
	{
		if (thing->IsCreature())
		{
			LH3DCreature* creature3D = ((Creature*)thing)->GetCreature3D();
			LHMatrix*     matrices = use_safe_buffer ? creature3D->SafeBuffer0 : creature3D->TransformedMatrices;
			*point = LHPoint(&matrices[creature3D->GetHeadGrowBone()].GetPos());
			return;
		}
		if (thing->IsObject())
		{
			Object*        object = (Object*)thing;
			MultiMapFixed* fixed = object->AsMultiMapFixed();
#ifdef VERSION_BW1WCI
			if (fixed != NULL &&
			    (fixed->GetPercentBuilt() <= 0.5 || fixed->info->type == OBJECT_TYPE_CREATURE_ISLES_BUILDING))
#else
			if (fixed != NULL && fixed->GetPercentBuilt() <= 0.5)
#endif
			{
				*point = object->Pos.GetLHPoint();
				return;
			}
			LHMatrix  worldMatrix;
			LHMatrix* matrix = &worldMatrix;
			if (object->Game3dObject != NULL && !use_safe_buffer)
			{
				matrix = &object->Game3dObject->matrix;
			}
			else
			{
				object->GetWorldMatrix(&worldMatrix);
			}
			*point = LHPoint(&matrix->GetPos());
			*point += matrix->GetVectorY() * (object->GetHeight() * 0.5f / object->GetScale());
			return;
		}
		*point = thing->Pos.GetLHPoint();
		point->y += thing->GetHeight() * 0.5f;
		return;
	}
	if (GGame::g_game->MyInterface() == this)
	{
		if (use_safe_buffer)
		{
			*point = status->GetHandPos();
		}
		else
		{
			*point = LHPoint(&GetRenderHand()->TransformedMatrices->GetPos());
		}
	}
	else
	{
		*point = status->GetCameraPos();
	}
}

void GInterface::UpdateAllLeashes()
{
	float dt = GGame::g_game->TimeInc / 1000.0f;
	for (GPlayer* player = GGame::g_game->GetNextPlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayer(player))
	{
		for (GInterfaceStatus* interfaceStatus = player->GetNextInterfaceStatus(NULL); interfaceStatus != NULL;
		     interfaceStatus = player->GetNextInterfaceStatus(interfaceStatus))
		{
			if (interfaceStatus->LeashStatus->Activated && player->GetCreature() != NULL)
			{
				LH3DCreature* creature3D = player->GetCreature()->GetCreature3D();
				LHPoint       creaturePos(&creature3D->TransformedMatrices[creature3D->GetHeadGrowBone()].GetPos());
				LHPoint       startPos;
				interfaceStatus->GetInterface()->GetLeashStartPoint(&startPos, false);
				interfaceStatus->GetInterface()->LocalLeash->Update(&creaturePos, &startPos, dt);
			}
		}
	}
	GInterface* myInterface = GGame::g_game->MyInterface();
	if (myInterface->GetActionState() == INTERFACE_ACTION_STATE_LEASH_INTERACT)
	{
		GameThingWithPos* attached = myInterface->status->LeashStatus->ObjectAttachedTo;
		LHPoint           attachedPos;
		LHPoint           handPos = myInterface->GetRenderHand()->GetPos();
		LH3DCreature*     creature3D = GGame::g_game->MyPlayer()->GetCreature()->GetCreature3D();
		if (attached != NULL)
		{
			GLandscape::ConvertMapCoordToLandscapePoint(attached->Pos, attachedPos);
			myInterface->CreatureInteractLeash->Update(
				&creature3D->TransformedMatrices[creature3D->GetHeadGrowBone()].GetPos(), &handPos, dt);
			myInterface->ObjectInteractLeash->Update(&attachedPos, &handPos, dt);
		}
	}
}

void GInterface::DrawAllLeashes()
{
	GInterface* myInterface = GGame::g_game->MyInterface();
	for (GPlayer* player = GGame::g_game->GetNextPlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayer(player))
	{
		for (GInterfaceStatus* interfaceStatus = player->GetNextInterfaceStatus(NULL); interfaceStatus != NULL;
		     interfaceStatus = player->GetNextInterfaceStatus(interfaceStatus))
		{
			if (interfaceStatus->LeashStatus->Activated)
			{
#ifdef VERSION_BW1WCI
				if (!(GGame::g_game->GetCamera() != NULL &&
				      GGame::g_game->GetCamera()->GetCurrentMode()->IsScriptedMode()) ||
				    GGame::g_game->script->DrawLeash)
#else
				if (!GGame::g_game->help_system->IsInScriptWideScreen() || GGame::g_game->script->DrawLeash)
#endif
				{
					if (interfaceStatus->GetInterface() == GGame::g_game->MyInterface() &&
					    player->GetRenderHand()->CursorOn && !GGame::g_game->script->DrawLeash)
					{
						continue;
					}
					if (player != GGame::g_game->MyPlayer() ||
					    myInterface->ActionState != INTERFACE_ACTION_STATE_LEASH_INTERACT)
					{
						if (player->GetCreature() == NULL ||
						    player->GetCreature()->GetFizzCurr() < LEASH_MAX_CREATURE_FIZZ ||
						    player == GGame::g_game->MyPlayer())
						{
							interfaceStatus->GetInterface()->LocalLeash->Draw();
						}
					}
				}
			}
		}
	}
	if (GGame::g_game->script->DrawLeash && myInterface->ActionState == INTERFACE_ACTION_STATE_LEASH_INTERACT)
	{
		myInterface->CreatureInteractLeash->Draw();
		myInterface->ObjectInteractLeash->Draw();
	}
}

void GInterface::UpdateLocalLeashesFromInterfaceStatus()
{
	for (GPlayer* player = GGame::g_game->GetNextPlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayer(player))
	{
		for (GInterfaceStatus* interfaceStatus = player->GetNextInterfaceStatus(NULL); interfaceStatus != NULL;
		     interfaceStatus = player->GetNextInterfaceStatus(interfaceStatus))
		{
			if (interfaceStatus->LeashStatus->Activated)
			{
				interfaceStatus->GetInterface()->SetLocalLeashFromInterfaceStatus();
			}
		}
	}
}

void GInterface::SetLocalLeashFromInterfaceStatus()
{
	GLeashStatus* leashStatus = status->LeashStatus;
	LocalLeash->SetRestLength(leashStatus->HalfLeashLength);
	LocalLeash->SetTautLength(leashStatus->LeashLength);
	switch (leashStatus->LeashType)
	{
	case LEASH_TYPE_EVIL:
		LocalLeash->SetStyle(LEASH_TEXTURE_SCALE, LEASH_EVIL_TEXTURE_V0, LEASH_EVIL_TEXTURE_V1, LEASH_RADIUS, false);
		break;
	case LEASH_TYPE_GOOD:
		LocalLeash->SetStyle(LEASH_TEXTURE_SCALE, LEASH_GOOD_TEXTURE_V0, LEASH_GOOD_TEXTURE_V1, LEASH_GOOD_RADIUS,
		                     false);
		break;
	default:
		LocalLeash->SetStyle(LEASH_TEXTURE_SCALE, LEASH_NEUTRAL_TEXTURE_V0, LEASH_NEUTRAL_TEXTURE_V1, LEASH_RADIUS,
		                     false);
		break;
	}
}

float GInterface::GetLocalLeashAppliedForce()
{
	return LocalLeash->Tautness;
}
