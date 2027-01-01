#include "Reward.h"

#include "Audio.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "GameTimeConstants.h"
#include "Global.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "MagicInfo.h"
#include "MobileStatic.h"
#include "MobileStaticInfo.h"
#include "OneOffSpellSeed.h"
#include "ParticleContainer.h"
#include "Player.h"
#include "Pot.h"
#include "PSysGlobal.h"
#include "Rand.h"
#include "RewardInfo.h"
#include "Scaffold.h"
#include "ScaffoldInfo.h"
#include "SpellSeedGraphic.h"
#include "SpellSeedInfo.h"
#include "Town.h"
#include "TownCentre.h"
#include "Workshop.h"

#include <chlasm/HelpTextEnums.h>
#include <chlasm/LHSample.h>
#include <d3dtypes.h>
#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Lionhead/LH3DLib/development/LH3DCameraChecker.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LHRandom.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

Reward*   Reward::FirstDrawn;
LH3DMesh* Reward::OpenMesh;
LH3DMesh* Reward::ClosedMesh;
LH3DAnim* Reward::OpenAnim;

GRewardInfo     GRewardInfo::Infos[REWARD_OBJECT_INFO_LAST];
GRewardProgress GRewardProgress::InfosGood[REWARD_INFO_PROGRESS_GOOD_LAST];
GRewardProgress GRewardProgress::InfosEvil[REWARD_INFO_PROGRESS_EVIL_LAST];

Reward::Reward()
{
	NextDrawn = FirstDrawn;
	FirstDrawn = this;
}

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

void Reward::Swap3DObject()
{
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
	if (OpenMesh == NULL)
	{
		OpenMesh = LH3DMesh::CreateFromHD(REWARD_OPEN_MESH_PATH, false);
	}
	Game3dObject = Game3DObject::Create(LH3DObject::ANIMATED);
	Game3dObject->SetMesh(OpenMesh, NULL, NULL);
	Game3dObject->SetDynamicLighting(true);
	Game3dObject->SetCastDynamicShadow(true);
	Game3dObject->SetPosition(Pos, GetXAngle(), GetYAngle(), GetZAngle(), GetScale());
	Game3dObject->SetNeedSorting(true);
	Game3dObject->SetSpecialLight(true);
	LH3DMaterial& glow =
		Game3dObject->GetMesh()->GetListPtrSubmesh()[0]->GetListPtrPrimitive()[REWARD_GLOW_PRIMITIVE]->Material;
	glow.render_mode = LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ;
	glow.Flags |= LH3DMaterial::FLAG_NEED_TILLING;
	if (OpenAnim == NULL)
	{
		OpenAnim = LH3DAnim::Load(REWARD_ANIM_PATH);
	}
	Game3dObject->SetCurrentAnim(OpenAnim);
}

Reward::Reward(const MapCoords& coords, const GRewardInfo* info, GPlayer* player, float y_angle, float scale,
               Town* town)
	: MobileObject(coords, info, NULL, y_angle, scale)
{
	NextDrawn = FirstDrawn;
	FirstDrawn = this;
	Alignment = 0.0f;
	SeedGraphic = NULL;
	Player = player;
	GGame::g_game->GameLists.rewards.Add(this);
	this->town = town;
	OpenTimeLeft = REWARD_OPEN_DURATION;
}

Reward* Reward::Create(const MapCoords& coords, const GRewardInfo* info, GPlayer* player, bool32_t landed,
                       float saved_value, float unused, Town* town)
{
	Reward* reward = NEW(130) Reward(coords, info, player, 0.0f, 1.0f, NULL);
	if (reward != NULL)
	{
		if (town != NULL)
		{
			reward->town = town;
		}
		reward->CallVirtualFunctionsForCreation(coords);
		reward->Active = false;
		reward->field_0x80 = 0;
		reward->Landed = landed;
		reward->FallTime = 0.0f;
		reward->LastDrawnFrame = -1;
		reward->SavedValue = saved_value;
		reward->InsertPending = false;
		if (landed)
		{
			reward->State = REWARD_STATE_LANDED;
			reward->DustTimeLeft = 0;
			reward->DustSprites = NULL;
			reward->InsertMapObject();
			GLandscape::DrawListRebuildCount = 1;
		}
		else
		{
			reward->State = REWARD_STATE_FALLING;
			reward->DustTimeLeft = REWARD_DUST_TIME;
		}
	}
	return reward;
}

void Reward::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	if (OpenAnim == NULL)
	{
		OpenAnim = LH3DAnim::Load(REWARD_ANIM_PATH);
	}
	if (ClosedMesh == NULL)
	{
		ClosedMesh = LH3DMesh::CreateFromHD(REWARD_CLOSED_MESH_PATH, false);
	}
	if (OpenMesh == NULL)
	{
		OpenMesh = LH3DMesh::CreateFromHD(REWARD_OPEN_MESH_PATH, false);
	}
	Game3dObject = Game3DObject::Create(LH3DObject::STATIC);
	InitialiseIsFixedForMapList();
	Game3dObject->SetMesh(ClosedMesh, NULL, NULL);
	Game3dObject->SetDynamicLighting(true);
	Game3dObject->SetCastDynamicShadow(true);
	Game3dObject->SetShadowOnTexture(true);
	Game3dObject->SetPosition(Pos, GetXAngle(), GetYAngle(), GetZAngle(), GetScale());
	if (!(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		DustSprites = LH3DSprite::Create(REWARD_DUST_SPRITE_COUNT, true);
		for (int i = 0; i < REWARD_DUST_SPRITE_COUNT; i++)
		{
			LH3DSprite* sprite = &DustSprites[i];
			sprite->pos.Set(Random(-2.0f, 2.0f), Random(0.0f, 2.0f), Random(-2.0f, 2.0f));
			sprite->pos += Game3dObject->matrix.GetPos();
			sprite->SetMaterial(g_smoke_mat);
			sprite->SetOffset((int)Random(0.0f, 15.0f));
			sprite->SetSize(0.7f);
			float shade = Random(0.25f, 1.0f);
			sprite->colour = LH3DColor(RGB_MAKE((int)(shade * 212.0f), (int)(shade * 180.0f), (int)(shade * 140.0f)));
		}
		if (State == REWARD_STATE_OPENED)
		{
			Swap3DObject();
		}
		if (Landed)
		{
			InsertPending = false;
			if (!IsInMagicHand())
			{
				InsertMapObject();
			}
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

uint32_t Reward::InterfaceTap(GInterfaceStatus* status)
{
	if (status == GGame::g_game->MyInterfaceStatus())
	{
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
		options.SampleNumber = LH_SAMPLE_G_CLICKSIGNPOST;
		options.AttachedObject = NULL;
		options.Positional = false;
		options.Follow = false;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
	if (State != REWARD_STATE_LANDED)
	{
		return true;
	}
	if (Active)
	{
		return true;
	}
	Active = true;
	State = REWARD_STATE_OPENED;
	Swap3DObject();
	const GRewardInfo* rewardInfo = GetInfo();
	GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_REWARDSTING, LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
	                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
	GGlobal::Global.audio->PlaySoundEffect(NULL, LH_SAMPLE_G_OPENCHEST, LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
	                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
	SPELL_SEED_TYPE seedType = rewardInfo->SpellSeedType;
	MAGIC_TYPE      magicType = rewardInfo->MagicType;
	float           food = rewardInfo->FoodValue;
	uint32_t        wood = rewardInfo->WoodValue;
	float           belief = rewardInfo->BeliefValue;
	int             mobileStatic = rewardInfo->MobileStaticIndex;
	if (food > 0.0)
	{
		Pot::AddResourceToPos(Pos, GGame::g_game->MyInterfaceStatus(), RESOURCE_TYPE_FOOD, food, false, false);
		return true;
	}
	if (wood > 0)
	{
		Pot::AddResourceToPos(Pos, GGame::g_game->MyInterfaceStatus(), RESOURCE_TYPE_WOOD, wood, false, false);
		return true;
	}
	if (belief != 0.0)
	{
		if (town != NULL)
		{
			GParticleContainer::CreateSpotVisualWithSpecifiedDuration(Pos, SPOT_VISUAL_MAGIC_OBJECT_CREATED, 1.0f, 20,
			                                                          NULL);
			town->belief.AddToBelief(GetPlayer(), belief, NULL, true, GUIDANCE_ALIGNMENT_GOOD);
		}
		return true;
	}
	if (mobileStatic != -1)
	{
		MobileStatic::Create(Pos, &GMobileStaticInfo::Infos[mobileStatic], NULL, GetPlayer(), 0.0f, 1.0f);
		return true;
	}
	if (rewardInfo->IsScaffold)
	{
		if (town == NULL)
		{
			return true;
		}
		if (town->WorkshopList.count > 0)
		{
			Workshop* workshop = town->WorkshopList.head;
			Scaffold* scaffold = Scaffold::Create(Pos, GScaffoldInfo::Infos, town, workshop, 0.0f, 1.0f);
			if (scaffold != NULL)
			{
				scaffold->SetScaffoldValue(1);
				workshop->AddScaffold(scaffold);
			}
		}
		return true;
	}
	if (rewardInfo == &GRewardInfo::Infos[REWARD_OBJECT_INFO_INCREMENT])
	{
		if (town == NULL)
		{
			Town*             next;
			LHListHead<Town>* towns = &GetPlayer()->towns;
			for (Town* candidate = towns->head; candidate != NULL; candidate = next)
			{
				next = candidate->next;
				if (candidate->GetTownCentre() != NULL &&
				    candidate->GetTownCentre()->GetNumberOfSpells() < REWARD_MAX_TOWN_SPELLS)
				{
					town = candidate;
					break;
				}
			}
		}
		MAGIC_TYPE nextMagicType = GetPlayer()->GetNextMagicTypeToEnable();
		if (nextMagicType == MAGIC_TYPE_NONE)
		{
			float            alignment = GetPlayer()->GetAlignmentValue();
			GRewardProgress* progress;
			uint32_t         numRewards;
			if (alignment == 0.0f)
			{
				if (GAME_RAND(390, 2))
				{
					progress = GRewardProgress::GetInfoGood();
					numRewards = REWARD_INFO_PROGRESS_GOOD_LAST;
				}
				else
				{
					progress = GRewardProgress::GetInfoEvil();
					numRewards = REWARD_INFO_PROGRESS_EVIL_LAST;
				}
			}
			else if (alignment > 0.0f)
			{
				progress = GRewardProgress::GetInfoGood();
				numRewards = REWARD_INFO_PROGRESS_GOOD_LAST;
			}
			else
			{
				progress = GRewardProgress::GetInfoEvil();
				numRewards = REWARD_INFO_PROGRESS_EVIL_LAST;
			}
			MAGIC_TYPE magic = MAGIC_TYPE_NONE;
			while (magic == MAGIC_TYPE_NONE)
			{
				uint32_t index = GAME_RAND(409, numRewards);
#ifdef VERSION_BW1WCI
				if (GGame::g_game->LandNumber >= GAME_NUM_CAMPAIGN_LANDS - 1 ||
				    progress[index].AvailableOnLand[GGame::g_game->LandNumber])
#else
				if (progress[index].AvailableOnLand[GGame::g_game->LandNumber])
#endif
				{
					magic = progress[index].MagicType;
				}
			}
			SPELL_SEED_TYPE seed = GSpellSeedInfo::GetFirstSpellSeedForMagicType(magic);
			MapCoords       coords = Pos;
			coords.altitude += REWARD_SEED_HEIGHT;
			OneOffSpellSeed::Create(coords, seed, POWER_UP_TYPE_NONE, 1.0f);
			return true;
		}
		seedType = GSpellSeedInfo::GetFirstSpellSeedForMagicType(nextMagicType);
	}
	if (seedType == SPELL_SEED_TYPE_NONE && magicType != MAGIC_TYPE_NONE)
	{
		GESTURE_TYPE gesture = GMagicInfo::Infos[magicType]->GestureType;
		if (gesture != GESTURE_TYPE_NONE)
		{
			LHPoint point;
			GLandscape::ConvertMapCoordToLandscapePoint(Pos, point);
			PSysGlobal::FakeGestureOnLandscape(gesture, point, REWARD_GESTURE_SCALE, status);
		}
		return true;
	}
	MAGIC_TYPE magic = GSpellSeedInfo::GetInfo()[seedType].GetMagicType(GESTURE_TYPE_NONE);
	if (!GetPlayer()->IsMagicTypeEnabled(magic))
	{
		if (town == NULL)
		{
			MapCoords coords = Pos;
			coords.altitude += REWARD_SEED_HEIGHT;
			OneOffSpellSeed::Create(coords, seedType, POWER_UP_TYPE_NONE, 1.0f);
			return true;
		}
		if (town != NULL)
		{
			if (town->AddMagicTypesHeld(magic))
			{
				MapCoords coords = Pos;
				coords.altitude += 2.6f;
				SeedGraphic = SpellSeedGraphic::Create(coords, seedType, GetPlayer(), 0.8f, POWER_UP_TYPE_NONE);
				return true;
			}
			MapCoords coords = Pos;
			coords.altitude += REWARD_SEED_HEIGHT;
			OneOffSpellSeed::Create(coords, seedType, POWER_UP_TYPE_NONE, 1.0f);
			return true;
		}
		return true;
	}
	int count = GSpellSeedInfo::GetInfo()[seedType].GetNumMagicTypes();
	int level;
	for (level = 0; level < count; level++)
	{
		magic = GSpellSeedInfo::GetInfo()[seedType].GetMagicTypeFromPULevel((POWER_UP_TYPE)level);
		if (!GetPlayer()->IsMagicTypeEnabled(magic))
		{
			break;
		}
	}
	if (level == count)
	{
		MapCoords coords = Pos;
		coords.altitude += REWARD_SEED_HEIGHT;
		OneOffSpellSeed::Create(coords, seedType, POWER_UP_TYPE_NONE, 1.0f);
		return true;
	}
	if (magic != MAGIC_TYPE_NONE)
	{
		if (town != NULL)
		{
			town->AddMagicTypesHeld(magic);
		}
		else
		{
			GetPlayer()->SetMagicTypeEnabled(magic, true);
		}
		GESTURE_TYPE gesture = GMagicInfo::Infos[magic]->GestureType;
		if (gesture != GESTURE_TYPE_NONE)
		{
			LHPoint point;
			GLandscape::ConvertMapCoordToLandscapePoint(Pos, point);
			PSysGlobal::FakeGestureOnLandscape(gesture, point, REWARD_GESTURE_SCALE, status);
		}
		return true;
	}
	MapCoords coords = Pos;
	coords.altitude += REWARD_SEED_HEIGHT;
	OneOffSpellSeed::Create(coords, seedType, POWER_UP_TYPE_NONE, 1.0f);
	return true;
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

float Reward::GetAltitutdFalling(float time)
{
	if (time <= 0.0f)
	{
		return REWARD_FALL_HEIGHT;
	}
	float altitude = REWARD_FALL_HEIGHT - time * REWARD_FALL_SPEED;
	if (altitude <= 0.0f)
	{
		altitude = 0.0f;
		ProcessReachFloor();
	}
	return altitude;
}

void Reward::ProcessDrawing()
{
	if (LastDrawnFrame == LH3DRender::g_frame)
	{
		return;
	}
	LastDrawnFrame = LH3DRender::g_frame;
	long cycleTime = 0;
	if (State == REWARD_STATE_OPENED)
	{
		int       timeInc = LH3DTech::GetGameTimeInc();
		long      time = Game3dObject->GetCurrentCycleTime();
		LH3DAnim* anim = Game3dObject->GetCurrentAnim();
		cycleTime = anim->IsCyclic() ? (time + timeInc) % anim->Duration : min(anim->Duration - 1, time + timeInc);
	}
	Game3dObject->SetCurrentCycleTime(cycleTime);
	LH3DIsland::GetColorAndSpecularWithFog(&Game3dObject->matrix.GetPos(), &Game3dObject->color,
	                                       &Game3dObject->specular);
	int alpha = (OpenTimeLeft - 10) * 255 / 20;
	alpha = max(alpha, 0);
	alpha = min(alpha, 255);
	alpha *= Game3dObject->color >> 24;
	Game3dObject->color &= 0xffffff;
	Game3dObject->color |= alpha << 24;
	switch (State)
	{
	case REWARD_STATE_FALLING: {
		Pos.SetAltitude(GetAltitutdFalling(FallTime));
		float angle = GetAngleFalling(FallTime);
		SetYAngle(angle);
		SetPositionOnMap(Game3dObject, Pos, GetYAngle(), GetScale());
		break;
	}
	case REWARD_STATE_LANDED:
		break;
	}
	FallTime += LH3DTech::GetGameTimeInc() / 1000.0f;
	if (Active)
	{
		float fade = Game3dObject->GetCurrentCycleTime() * 0.3f / Game3dObject->GetCurrentAnim()->Duration;
		Game3dObject->specular =
			LH3DColor(RGBA_MAKE((int)(fade * 32.0f), (int)(fade * 61.0f), (int)(fade * 232.0f), 0xff)).GetColor();
		if (SeedGraphic != NULL)
		{
			SeedGraphic->DrawSpellGraphic(this, false, true, alpha);
		}
	}
	Game3DObject* object = Game3dObject;
	LH3DIsland::GetColorAndSpecularWithFog(&object->matrix.GetPos(), &object->color, &object->specular);
	object->AddForDrawing(this);
	if (LH3DObject::g_b_last_on_screen && LH3DObject::g_last_selected_box)
	{
		GGame::g_game->MyInterface()->SendObjectDrawCollision(this, 0.0f, NULL);
	}
	DrawDust();
}

void Reward::DrawDust()
{
	if (State == REWARD_STATE_LANDED && DustTimeLeft != 0)
	{
		float fade = DustTimeLeft / (float)REWARD_DUST_TIME;
		int   alpha = (int)(fade * 255.0f);
		for (int i = 0; i < REWARD_DUST_SPRITE_COUNT; i++)
		{
			LH3DSprite* sprite = &DustSprites[i];
			sprite->colour = LH3DColor(RGBA_SETALPHA(sprite->GetAlphaColor(), alpha));
			sprite->SetSize((1.0f - fade) * 1.8f + 0.7f);
			sprite->AddDrawing();
		}
		DustTimeLeft -= LH3DTech::GetGameTimeInc();
		if (DustTimeLeft < 0)
		{
			DustTimeLeft = 0;
		}
	}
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

void Reward::ProcessList()
{
	Reward* reward = GGame::g_game->GameLists.rewards.GetHead();
	while (reward != NULL)
	{
		Reward* next = GGame::g_game->GameLists.rewards.FindNext(reward);
		reward->Process();
		reward = next;
	}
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

bool32_t Reward::CanBecomeAPhysicsObject()
{
	return State == REWARD_STATE_LANDED;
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
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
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
		file.ReadIt(FallTime);
		file.ReadIt(LastDrawnFrame);
		file.ReadIt(SavedValue);
		file.ReadIt(DustTimeLeft);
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
		file.WriteIt(FallTime);
		file.WriteIt(LastDrawnFrame);
		file.WriteIt(SavedValue);
		file.WriteIt(DustTimeLeft);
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
