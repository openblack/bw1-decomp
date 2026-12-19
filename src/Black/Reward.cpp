#include "GameTimeConstants.h"
#include "Reward.h"
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */
#include "RewardInfo.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Town.h"
#include "Player.h"
#include "SpellSeedGraphic.h"                               /* For class SpellSeedGraphic */
#include "Game.h"                                           /* For class GGame */
#include "Landscape.h"                                      /* For class GLandscape */
#include "InterfaceStatus.h"                                /* For class GInterfaceStatus */
#include "Global.h"                                         /* For class GGlobal */
#include "Audio.h"                                          /* For class GAudio */
#include "Game3DObject.h"                                   /* For class Game3DObject */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>   /* For struct LH_SamplePlayOptions */
#include <chlasm/LHSample.h>                                /* For enum LH_SAMPLE */
#include <Lionhead/LH3DLib/development/LH3DCameraChecker.h> /* For class LH3DCameraChecker */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For PI_F */
#include <Lionhead/LH3DLib/development/LH3DSprite.h>        /* For struct LH3DSprite */

Reward* Reward::FirstDrawn;

uint32_t Reward::GetSaveType()
{
	return GAME_THING_TYPE_REWARD;
}

Reward::~Reward()
{
	Reward* previous = NULL;
	Reward* reward = FirstDrawn;
	while (reward != NULL && reward != this)
	{
		previous = reward;
		reward = reward->NextDrawn;
	}
	if (reward == this)
	{
		if (previous == NULL)
		{
			FirstDrawn = NextDrawn;
		}
		else
		{
			previous->NextDrawn = NextDrawn;
		}
	}
}

void Reward::ToBeDeleted(bool32_t delete_now)
{
	if (SeedGraphic != NULL)
	{
		SeedGraphic->ToBeDeleted(false);
		SeedGraphic = NULL;
	}
	if (DustSprites != NULL)
	{
		DustSprites->Release();
		DustSprites = NULL;
	}
	GGame::g_game->GameLists.rewards.Remove(this);
	MobileObject::ToBeDeleted(delete_now);
}

uint32_t Reward::InterfaceValidToTap(GInterfaceStatus* status)
{
	if (status->GetPlayer() == GetPlayer())
	{
		return State != REWARD_STATE_OPENED;
	}
	return false;
}

float Reward::GetAngleFalling(float time)
{
	if (time <= 0.0f)
	{
		return 0.0f;
	}
	return time * PI_F;
}

void Reward::ProcessReachFloor()
{
	if (Landed)
	{
		return;
	}
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	options.SampleNumber = LH_SAMPLE_G_PLANTSCAFFOLD_01;
	options.Follow = false;
	options.AttachedObject = NULL;
	options.Positional = false;
	GGlobal::Global.audio->PlaySoundEffect(&options);
	InsertPending = true;
	Landed = true;
	State = REWARD_STATE_LANDED;
	LH3DCameraChecker::Create(REWARD_LAND_SHAKE_RADIUS, LHPoint(0.0f, 0.0f, 0.0f), 1.0f, REWARD_LAND_SHAKE_TIME, false);
}

void Reward::DrawAll()
{
	for (Reward* reward = FirstDrawn; reward != NULL; reward = reward->NextDrawn)
	{
		if (reward->State == REWARD_STATE_FALLING)
		{
			reward->ProcessDrawing();
		}
	}
}

float Reward::GetWeight()
{
	return REWARD_WEIGHT;
}

uint32_t Reward::Process()
{
	if (InsertPending)
	{
		InsertPending = false;
		InsertMapObject();
		if (GLandscape::DrawObjectCount != GLANDSCAPE_MAX_DRAW_OBJECTS - 1 && !InDrawList &&
		    !(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) && (Game3dObject == NULL || !Game3dObject->GetDontDraw()))
		{
			GLandscape::DrawObjects[GLandscape::DrawObjectCount] = this;
			InDrawList = true;
			GLandscape::DrawObjectCount++;
		}
	}
	if (State == REWARD_STATE_OPENED)
	{
		OpenTimeLeft--;
		if (OpenTimeLeft <= 0)
		{
			ToBeDeleted(false);
		}
	}
	return true;
}

void Reward::PhysicsEditorCreate(int param_1) {}

bool32_t Reward::ValidForPlaceInHand(GInterfaceStatus* param_1)
{
	return false;
}

uint32_t Reward::GetOverwriteTapToolTip()
{
	return HELP_TEXT_TOOLTIP_134;
}

GBaseInfo* GRewardInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = REWARD_OBJECT_INFO_LAST;
	return Infos;
}

GBaseInfo* GRewardProgress::GetBaseInfo(uint32_t& info_count)
{
	info_count = REWARD_INFO_PROGRESS_GOOD_LAST;
	return InfosGood;
}

SCRIPT_OBJECT_TYPE Reward::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_REWARD;
}

char* Reward::GetDebugText()
{
	return "Reward:";
}

void Reward::ResolveLoad()
{
	Object::ResolveLoad();
}

bool32_t Reward::Load(GameOSFile& file)
{
	if (MobileObject::Load(file))
	{
		file.ReadPtr((GameThing**)&SeedGraphic);
		file.ReadPtr((GameThing**)&Player);
		file.ReadPtr((GameThing**)&town);
		file.ReadIt(Alignment);
		file.ReadIt(Active);
		file.ReadIt(field_0x80);
		file.ReadIt(State);
		file.ReadIt(Landed);
		file.ReadIt(InsertPending);
		file.ReadIt(field_0x90);
		file.ReadIt(field_0x98);
		file.ReadIt(field_0x9c);
		file.ReadIt(field_0xa4);
		return true;
	}
	return false;
}

bool32_t Reward::Save(GameOSFile& file)
{
	if (MobileObject::Save(file))
	{
		file.WritePtr(SeedGraphic);
		file.WritePtr(Player);
		file.WritePtr(town);
		file.WriteIt(Alignment);
		file.WriteIt(Active);
		file.WriteIt(field_0x80);
		file.WriteIt(State);
		file.WriteIt(Landed);
		file.WriteIt(InsertPending);
		file.WriteIt(field_0x90);
		file.WriteIt(field_0x98);
		file.WriteIt(field_0x9c);
		file.WriteIt(field_0xa4);
		return true;
	}
	return false;
}

GPlayer* Reward::GetPlayer()
{
	return Player;
}

void Reward::Draw()
{
	ProcessDrawing();
}

bool32_t Reward::IsReward() const
{
	return true;
}

bool32_t Reward::IsActive() const
{
	return Active;
}
