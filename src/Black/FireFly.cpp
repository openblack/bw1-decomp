#include "MapCellConstants.h"
#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#include "FireFly.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <Lionhead/LH3DLib/development/LH3DColor.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>

#include "Game.h"
#include "GameInfo.h"
#include "GameOSFile.h"
#include "GJUtils.h"
#include <Lionhead/LHLib/ver5.0/LHWin.h>
#include "MagicInfo.h"
#include "MapCoordsMeters.h"
#include "MultiMapFixed.h"
#include "OneOffSpellSeed.h"
#include "Rand.h"
#include "Script.h"
#include "Setup.h"
#include "SingleMapFixedInfo.h"
#include "SpellSeedInfo.h"
#include "SpriteBank.h"
#include "Tree.h"
#include "Utils.h"

enum FIRE_FLY_STATE
{
	FIRE_FLY_STATE_HIDDEN = 0,
	FIRE_FLY_STATE_MILLING = 1,
	FIRE_FLY_STATE_GOING_HOME = 2,
	FIRE_FLY_STATE_GOING_TO_MILL = 3,
};

const float LargeOrbitHeightScale = 0.5f;
const float LargeOrbitRadius = 8.0f;
const float LargeOrbitPitchSpeed = 0.1f;
const float LargeOrbitYawSpeed = 0.1f;
const float LargeOrbitRollSpeed = 0.2f;
const float SmallOrbitHeightScale = 0.5f;
const float SmallOrbitRollSpeed = 0.2f;
const float SmallOrbitRadius = 1.0f;
const float SmallOrbitPitchSpeed = 1.21f;
const float SmallOrbitYawSpeed = 1.0f;
const float TravelSpeed = 3.0f;
const float SpriteSize = 0.3f;
const float FadeFarDistanceSquared = 90000.0f;
const float FadeNearDistanceSquared = 10000.0f;

static float SpellRewardProbabilities[MAGIC_TYPE_LAST];
static float CumulativeProbabilities[MAGIC_TYPE_LAST];
static bool  FirstNight = true;

// BW1W120 0052b1a0 BW1M119 null
static bool32_t IsHideObjectForFly(Object* object);
// BW1W120 0052b1d0 BW1M119 null
static bool32_t IsMillObjectForFly(Object* object);
// BW1W120 0052aea0 BW1M119 010dd7f0
static void Interp(const MapCoords& from, const MapCoords& to, float t, MapCoords* result);
// BW1W120 0052b5a0 BW1M119 inlined
static FireFly* FindFireFly(const MapCoords& coords);

void FireFly::ReactToPhysicsImpact(PhysicsObject* physics, bool transferred_damage) {}

bool FireFly::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t FireFly::CanBecomeAPhysicsObject()
{
	return false;
}

bool32_t FireFly::IsMoving() const
{
	return true;
}

void FireFly::OnClearMap()
{
	memset(SpellRewardProbabilities, 0, sizeof(SpellRewardProbabilities));
	FirstNight = true;
}

FireFly* FireFly::Create(const MapCoords& coords)
{
	FireFly* fireFly = NEW(89) FireFly(MapCoords(coords));
	if (fireFly != NULL)
	{
		fireFly->CallVirtualFunctionsForCreation(MapCoords(coords));
	}
	return fireFly;
}

FireFly::FireFly(const MapCoords& coords) : Object(coords, &GSingleMapFixedInfo::Infos[MISC_INFO_FIREFLY])
{
	SetToZero();
	GGame::g_game->GameLists.FireFlies.AddToFirst(this);
}

uint32_t FireFly::GetSaveType()
{
	return GAME_THING_TYPE_FIREFLY;
}

char* FireFly::GetDebugText()
{
	return "FireFly:";
}

FireFly::FireFly()
{
	SetToZero();
}

void FireFly::SetToZero()
{
	Sprite = NULL;
	State = FIRE_FLY_STATE_HIDDEN;
	Time = 0.0f;
	Progress = 0.0f;
	JourneyTime = 0.5f;
	Brightness = 0.0f;
	Speed = GAME_FLOAT_RAND(120, 0.8f) + 0.6f;
	WobbleSpeed = GAME_FLOAT_RAND(121, 0.8f) + 0.6f;
	LargeOrbitPhase[0] = (GAME_FLOAT_RAND(123, TWO_PI));
	LargeOrbitPhase[1] = (GAME_FLOAT_RAND(124, TWO_PI));
	LargeOrbitPhase[2] = (GAME_FLOAT_RAND(125, TWO_PI));
	SmallOrbitPhase[0] = (GAME_FLOAT_RAND(127, TWO_PI));
	SmallOrbitPhase[1] = (GAME_FLOAT_RAND(128, TWO_PI));
	SmallOrbitPhase[2] = (GAME_FLOAT_RAND(129, TWO_PI));
	Hiding = true;
}

FireFly::~FireFly()
{
	if (Sprite != NULL)
	{
		SpriteBank::ReleaseSprite(Sprite);
	}
}

void FireFly::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.FireFlies.Remove(this);
	Object::ToBeDeleted(false);
}

void FireFly::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Object::CallVirtualFunctionsForCreation(coords);
	HidePos = coords;
	OldPos = coords;
	Sprite = SpriteBank::CreateSprite(1);
	if (Sprite != NULL)
	{
		static LH3DMaterial* SpriteMaterial = NULL;
		if (SpriteMaterial == NULL)
		{
			SpriteMaterial =
				LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ,
			                               GJUtils::CreateSharedTexture(".\\data\\textures\\S_SpriteSheet3.raw"));
		}
		Sprite->SetMaterial(SpriteMaterial);
		Sprite->SetFrame(37);
		Sprite->SetSize(SpriteSize);
	}
}

void FireFly::FindLightToMillAt(const MapCoords& pos, MapCoords* result)
{
	Object* object = FindRandomMillObjectForFly(pos, 300.0f);
	if (object != NULL)
	{
		*result = object->Pos;
		result->altitude += (object->GetHeight() + 2.0f);
	}
	else
	{
		*result = pos;
		result->SetMetersX(result->MetersX() + 30.0f);
		result->SetAltitude(4.0f);
	}
}

Object* FireFly::FindRandomMillObjectForFly(const MapCoords& pos, float radius)
{
	Object*   found = NULL;
	float     bestDistance = 0.0f;
	MapCoords coords = pos;
	int       count = (int)ceil(radius * 2 / MetresPerMapCell);
	count *= count;
	long spiralX = 1;
	long spiralZ = 1;
	for (; count != 0; count--)
	{
		if (coords.InBounds() && GAME_RAND(202, 2))
		{
			for (Object* object = coords.FindType((OBJECT_TYPE)-1, NULL); object != NULL;
			     object = coords.FindType((OBJECT_TYPE)-1, object))
			{
				if (IsMillObjectForFly(object))
				{
					float distance = GUtils::GetDistanceInMetres(pos, object->Pos);
					if (distance < bestDistance || found == NULL)
					{
						bestDistance = distance;
						found = object;
						if (GAME_RAND(213, 3) == 0)
						{
							break;
						}
					}
				}
			}
		}
		coords += *GUtils::Spiral(spiralX, spiralZ);
	}
	return found;
}

Object* FireFly::FindRandomHideObjectForFly(const MapCoords& pos, float radius)
{
	Object*   found = NULL;
	float     bestDistance = 0.0f;
	MapCoords coords = pos;
	int       count = (int)ceil(radius * 2 / MetresPerMapCell);
	count *= count;
	long spiralX = 1;
	long spiralZ = 1;
	for (; count != 0; count--)
	{
		if (coords.InBounds() && GAME_RAND(238, 2))
		{
			for (Object* object = coords.FindType((OBJECT_TYPE)-1, NULL); object != NULL;
			     object = coords.FindType((OBJECT_TYPE)-1, object))
			{
				if (IsHideObjectForFly(object))
				{
					float distance = GUtils::GetDistanceInMetres(pos, object->Pos);
					if (distance < bestDistance || found == NULL)
					{
						bestDistance = distance;
						found = object;
						if (GAME_RAND(250, 3) == 0)
						{
							break;
						}
					}
				}
			}
		}
		coords += *GUtils::Spiral(spiralX, spiralZ);
	}
	return found;
}

void FireFly::FindPlaceToHide(const MapCoords& pos, MapCoords* result)
{
	Object* object = FindRandomHideObjectForFly(pos, 300.0f);
	if (object != NULL)
	{
		*result = object->Pos;
	}
	else
	{
		*result = pos;
		result->SetMetersX(result->MetersX() + 30.0f);
		result->SetAltitude(0.0f);
	}
}

void FireFly::GoMillAtPos(const MapCoords& pos)
{
	State = FIRE_FLY_STATE_GOING_TO_MILL;
	MillPos = pos;
	OldPos = Pos;
	DrawPos = HidePos.GetLHPoint();
	Progress = 0.0f;
	JourneyTime = GUtils::GetDistanceInMetres(MillPos, HidePos) / (TravelSpeed * Speed);
	JourneyTime = max(JourneyTime, 0.5f);
}

void FireFly::GoHideAtPos(const MapCoords& pos)
{
	State = FIRE_FLY_STATE_GOING_HOME;
	HidePos = pos;
	Progress = 0.0f;
	JourneyTime = GUtils::GetDistanceInMetres(MillPos, HidePos) / (TravelSpeed * Speed);
	JourneyTime = max(JourneyTime, 0.5f);
}

void FireFly::Draw()
{
	DrawFly();
}

void FireFly::DrawFly()
{
	if (State == FIRE_FLY_STATE_HIDDEN)
	{
		return;
	}
	GGame::g_game->GetCamera();
	LHPoint cameraPos;
	cameraPos = *LH3DTech::GetCameraPosition();
	float distanceSquared = cameraPos.GetDistanceSq(DrawPos);
	if (distanceSquared > FadeFarDistanceSquared)
	{
		return;
	}
	uint8_t alpha;
	if (distanceSquared > FadeNearDistanceSquared)
	{
		alpha = (uint8_t)((1.0f - (distanceSquared - FadeNearDistanceSquared) /
		                              (FadeFarDistanceSquared - FadeNearDistanceSquared)) *
		                  190.0f);
	}
	else
	{
		alpha = 190;
	}
	Sprite->colour = LH3DColor((alpha << 24) | 0xffffff);
	UpdateDrawPos();
	Sprite->pos = DrawPos;
	Sprite->AddDrawing();
}

void FireFly::UpdateDrawPos()
{
	float time = Time + LH3DTech::GetGameTimeInc() * 0.001f;
	Time = time;
	float largeYaw = fmod((time * Speed) * LargeOrbitYawSpeed + LargeOrbitPhase[0], TWO_PI);
	float largePitch = fmod((time * Speed) * LargeOrbitPitchSpeed + LargeOrbitPhase[1], TWO_PI);
	float largeRoll = fmod((time * Speed) * LargeOrbitRollSpeed + LargeOrbitPhase[2], TWO_PI);
	float smallYaw = fmod((time * WobbleSpeed) * SmallOrbitYawSpeed + SmallOrbitPhase[0], TWO_PI);
	float smallPitch = fmod((time * WobbleSpeed) * SmallOrbitPitchSpeed + SmallOrbitPhase[1], TWO_PI);
	float smallRoll = fmod((time * WobbleSpeed) * SmallOrbitRollSpeed + SmallOrbitPhase[2], TWO_PI);
	switch (State)
	{
	case FIRE_FLY_STATE_HIDDEN:
		Brightness = 0.0f;
		break;
	case FIRE_FLY_STATE_MILLING:
		Brightness = 1.0f;
		break;
	case FIRE_FLY_STATE_GOING_HOME:
		Brightness = Progress > 0.8f ? 1.0f - (Progress - 0.8f) / (1.0f - 0.8f) : 1.0f;
		break;
	case FIRE_FLY_STATE_GOING_TO_MILL:
		Brightness = Progress < 0.2f ? Progress / 0.2f : 1.0f;
		break;
	}
	DrawPos = LHPoint((cos(largeYaw) * cos(largePitch)) * LargeOrbitRadius,
	                  sin(largePitch) * LargeOrbitHeightScale * LargeOrbitRadius,
	                  (sin(largeYaw) * cos(largePitch)) * LargeOrbitRadius) *
	              Brightness +
	          LHPoint((cos(smallYaw) * cos(smallPitch)) * SmallOrbitRadius,
	                  sin(smallPitch) * SmallOrbitHeightScale * SmallOrbitRadius,
	                  (sin(smallYaw) * cos(smallPitch)) * SmallOrbitRadius) *
	              Brightness;
	LHPoint lerp;
	GJUtils::Linterp(OldPos.GetLHPoint(), Pos.GetLHPoint(), GGame::g_game->TurnFraction, &lerp);
	DrawPos += lerp;
}

static void Interp(const MapCoords& from, const MapCoords& to, float t, MapCoords* result)
{
	MapCoords end = to;
	MapCoords start = from;
	LHPoint   point;
	GJUtils::Linterp(start.GetLHPoint(), end.GetLHPoint(), t, &point);
	*result = MapCoords(point);
}

void FireFly::ProcessFly()
{
	float elapsed = GGameInfo::Info.MillisecondsPerGameTurn * 0.001f;
	switch (State)
	{
	case FIRE_FLY_STATE_HIDDEN:
		Progress = 0.0f;
		break;
	case FIRE_FLY_STATE_MILLING:
		Progress = 1.0f;
		break;
	case FIRE_FLY_STATE_GOING_HOME:
		Progress += elapsed / JourneyTime;
		Progress = min(Progress, 1.0f);
		if (Progress == 1.0f)
		{
			OldPos = Pos;
			MoveMapObject(HidePos);
			State = FIRE_FLY_STATE_HIDDEN;
		}
		else
		{
			float     t = Progress * Progress * (3.0f - 2 * Progress);
			MapCoords pos;
			Interp(MillPos, HidePos, t, &pos);
			OldPos = Pos;
			MoveMapObject(pos);
		}
		break;
	case FIRE_FLY_STATE_GOING_TO_MILL:
		Progress += elapsed / JourneyTime;
		Progress = min(Progress, 1.0f);
		if (Progress == 1.0f)
		{
			OldPos = Pos;
			MoveMapObject(MillPos);
			State = FIRE_FLY_STATE_MILLING;
		}
		else
		{
			float     t = Progress * Progress * (3.0f - 2 * Progress);
			MapCoords pos;
			Interp(HidePos, MillPos, t, &pos);
			OldPos = Pos;
			MoveMapObject(pos);
		}
		break;
	}
}

static bool32_t IsHideObjectForFly(Object* object)
{
	if (object->IsRock())
	{
		return true;
	}
	return object->IsAnyKindOfTree() != false;
}

static bool32_t IsMillObjectForFly(Object* object)
{
	if (object->IsAbode())
	{
		return true;
	}
	return object->IsStreetLight() != false;
}

void FireFly::SendAllOutOnce()
{
	if (GGame::g_game->GameLists.FireFlies.count >= GGame::g_game->MaxFireFlies)
	{
		return;
	}
	for (int i = GGame::g_game->GameLists.FireFlies.count; i < (int)GGame::g_game->MaxFireFlies; i++)
	{
		if (GAME_RAND(494, 2))
		{
			if (GGame::g_game->GameLists.trees.count == 0)
			{
				return;
			}
			Tree* tree =
				GGame::g_game->GameLists.trees.GetAtPosition(GAME_RAND(499, GGame::g_game->GameLists.trees.count));
			MapCoords pos = tree->Pos;
			Create(pos);
		}
		else
		{
			if (GGame::g_game->GameLists.multi_map_fixed.count == 0)
			{
				return;
			}
			LHLinkedNode<MultiMapFixed*>* node = GGame::g_game->GameLists.multi_map_fixed.GetNodeAtPosition(
				GAME_RAND(508, GGame::g_game->GameLists.multi_map_fixed.count));
			while (node != NULL && !node->payload->IsRock())
			{
				node = node->next.Get();
			}
			if (node != NULL)
			{
				Create(node->payload->Pos);
			}
		}
	}
}

void FireFly::SendAllOut()
{
	FireFly* fireFly = GGame::g_game->GameLists.FireFlies.Get();
	if (fireFly == NULL || !fireFly->Hiding)
	{
		return;
	}
	bool32_t alone = true;
	for (Object* object = fireFly->Pos.GetFirstObjectFixed(); object != NULL;
	     object = object->GetMapChild(*fireFly->Pos.ToMap()))
	{
		if (IsHideObjectForFly(object) && object->Pos == fireFly->Pos)
		{
			alone = false;
		}
		if (object != fireFly)
		{
			FireFly* other = dynamic_cast<FireFly*>(object);
			if (other != NULL && other->Pos == fireFly->Pos)
			{
				alone = true;
				break;
			}
		}
	}
	if (alone)
	{
		fireFly->ToBeDeleted(false);
		return;
	}
	MapCoords pos;
	FindLightToMillAt(fireFly->Pos, &pos);
	fireFly->GoMillAtPos(pos);
	fireFly->Hiding = false;
	GGame::g_game->GameLists.FireFlies.Remove(fireFly);
	GGame::g_game->GameLists.FireFlies.AddToLast(fireFly);
}

void FireFly::SendAllHome()
{
	FireFly* fireFly = GGame::g_game->GameLists.FireFlies.Get();
	if (fireFly == NULL || fireFly->Hiding == true)
	{
		return;
	}
	MapCoords pos;
	FindPlaceToHide(fireFly->Pos, &pos);
	fireFly->GoHideAtPos(pos);
	fireFly->Hiding = true;
	GGame::g_game->GameLists.FireFlies.Remove(fireFly);
	GGame::g_game->GameLists.FireFlies.AddToLast(fireFly);
}

static FireFly* FindFireFly(const MapCoords& coords)
{
	for (Object* object = coords.FindType((OBJECT_TYPE)-1, NULL); object != NULL;
	     object = coords.FindType((OBJECT_TYPE)-1, object))
	{
		if (coords == object->Pos)
		{
			FireFly* fireFly = dynamic_cast<FireFly*>(object);
			if (fireFly != NULL)
			{
				return fireFly;
			}
		}
	}
	return NULL;
}

void FireFly::CheckForFireFly(const MapCoords& coords)
{
	FireFly* fireFly = FindFireFly(coords);
	if (fireFly != NULL)
	{
		fireFly->ToBeDeleted(false);
		CreateRandomSpell(coords);
	}
}

void FireFly::SetSpellRewardProbability(MAGIC_TYPE type, float probability)
{
	if (type >= 0 && type < MAGIC_TYPE_LAST)
	{
		SpellRewardProbabilities[type] = probability;
		float total = 0.0f;
		for (int i = 0; i < MAGIC_TYPE_LAST; i++)
		{
			total += SpellRewardProbabilities[i];
			CumulativeProbabilities[i] = total;
		}
	}
}

void FireFly::SaveSpellRewardProbs(LHOSFile& file)
{
	char text[200];
	for (int i = 0; i < MAGIC_TYPE_LAST; i++)
	{
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_FIRE_FLY_SPELL_REWARD_PROB),
		        GMagicInfo::Infos[i]->GetMagicInfoText(), SpellRewardProbabilities[i]);
		file.Write(text, strlen(text), NULL);
	}
}

void FireFly::CreateRandomSpell(const MapCoords& coords)
{
	float random = GAME_FLOAT_RAND(670, CumulativeProbabilities[MAGIC_TYPE_LAST - 1]);
	if (random == 0.0f)
	{
		return;
	}
	for (int type = 0; type < MAGIC_TYPE_LAST; type++)
	{
		if (random <= CumulativeProbabilities[type])
		{
			if (type == MAGIC_TYPE_NONE)
			{
				return;
			}
			GSpellSeedInfo* info = GMagicInfo::Infos[type]->GetSpellSeedInfo();
			SPELL_SEED_TYPE seedType = GSpellSeedInfo::GetTypeFromInfo(info);
			POWER_UP_TYPE   powerUp = info->GetPowerUpFromMagicType((MAGIC_TYPE)type);
			if (info->Enabled)
			{
				OneOffSpellSeed::Create(coords, seedType, powerUp, 1.0f);
			}
			return;
		}
	}
}

void FireFly::DrawAll() {}

void FireFly::ProcessAll()
{
	if (GGameInfo::Info.GetVisualTime() > 6.0f && LH3DSky::Time2SkyType(GGameInfo::Info.GetVisualTime()) > 1.0)
	{
		if (FirstNight)
		{
			SendAllOutOnce();
		}
		SendAllOut();
		FirstNight = false;
	}
	else if (GGameInfo::Info.GetVisualTime() < 6.0f && LH3DSky::Time2SkyType(GGameInfo::Info.GetVisualTime()) < 1.0)
	{
		SendAllHome();
		FirstNight = true;
	}
	for (FireFly* fireFly = GGame::g_game->GameLists.FireFlies.Get(); fireFly != NULL;
	     fireFly = GGame::g_game->GameLists.FireFlies.GetNext(fireFly))
	{
		fireFly->ProcessFly();
	}
}

bool32_t FireFly::Save(GameOSFile& file)
{
	if (Object::Save(file))
	{
		file.WriteIt(State);
		file.WriteIt(HidePos);
		file.WriteIt(MillPos);
		file.WriteIt(OldPos);
		file.WriteIt(DrawPos);
		file.WriteIt(Time);
		file.WriteIt(Brightness);
		file.WriteIt(Progress);
		file.WriteIt(JourneyTime);
		file.WriteIt(Speed);
		file.WriteIt(WobbleSpeed);
		file.WriteIt(LargeOrbitPhase[0]);
		file.WriteIt(LargeOrbitPhase[1]);
		file.WriteIt(LargeOrbitPhase[2]);
		file.WriteIt(SmallOrbitPhase[0]);
		file.WriteIt(SmallOrbitPhase[1]);
		file.WriteIt(SmallOrbitPhase[2]);
		file.WriteIt(FireFlyFlags);
		file.WriteArray(CumulativeProbabilities, MAGIC_TYPE_LAST);
		file.WriteArray(SpellRewardProbabilities, MAGIC_TYPE_LAST);
		file.WriteIt(FirstNight);
		return true;
	}
	return false;
}

bool32_t FireFly::Load(GameOSFile& file)
{
	if (Object::Load(file))
	{
		file.ReadIt(State);
		file.ReadIt(HidePos);
		file.ReadIt(MillPos);
		file.ReadIt(OldPos);
		file.ReadIt(DrawPos);
		file.ReadIt(Time);
		file.ReadIt(Brightness);
		file.ReadIt(Progress);
		file.ReadIt(JourneyTime);
		file.ReadIt(Speed);
		file.ReadIt(WobbleSpeed);
		file.ReadIt(LargeOrbitPhase[0]);
		file.ReadIt(LargeOrbitPhase[1]);
		file.ReadIt(LargeOrbitPhase[2]);
		file.ReadIt(SmallOrbitPhase[0]);
		file.ReadIt(SmallOrbitPhase[1]);
		file.ReadIt(SmallOrbitPhase[2]);
		file.ReadIt(FireFlyFlags);
		file.ReadArray(CumulativeProbabilities);
		file.ReadArray(SpellRewardProbabilities);
		file.ReadIt(FirstNight);
		return true;
	}
	return false;
}

uint32_t FireFly::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	char text[200];
	char coordText[100];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords relative = (coords != NULL) ? (Pos - *coords) : Pos;
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_FIRE_FLY),
		        relative.ConvertToText(coordText));
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
	return saved;
}
