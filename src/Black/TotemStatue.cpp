#include "CellSize.h"                                        /* For CellSize, MaxFloat */
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h> /* For EighthScale */
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>  /* For PI, PI_OVER_2 */
#include "CreatureAttitudeConstants.h"                       /* For AttitudeFeedbackDecay */
#include "GameTimeConstants.h"                               /* For SecondsPerYear */
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string> /* For the std::ctype<unsigned short>::id guard */
#endif
#include "TotemStatue.h" /* For TotemStatue */

#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_TOOLTIP_PEOPLE_WORSHIPPING */
#include <math.h>                 /* For fabs */

#include <Lionhead/LH3DLib/development/LH3DMath.h>         /* For HALF_PI_F */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>         /* For LH3DMesh::GetPackedMesh */
#include <Lionhead/LH3DLib/development/LH3DObjectInline.h> /* For LH3DObject::SetPosition */
#include <Lionhead/LH3DLib/development/LH3DTech.h>         /* For LH3DTech::g_timer */
#include <Lionhead/LHLib/ver5.0/LHTimer.inl>               /* For LHTimer::MSeconds */

#include "Audio.h"           /* For GAudio */
#include "Citadel.h"         /* For Citadel */
#include "CitadelHeart.h"    /* For CitadelHeart */
#include "ControlHand.h"     /* For ControlHandUpdateInfo */
#include "Creature.h"        /* For Creature */
#include "Game.h"            /* For GGame */
#include "Game3DObject.h"    /* For Game3DObject */
#include "GameOSFile.h"      /* For GameOSFile */
#include "Global.h"          /* For GGlobal */
#include "Interface.h"       /* For GInterface */
#include "InterfaceStatus.h" /* For GInterfaceStatus */
#include "Player.h"          /* For GPlayer */
#include "Reaction.h"        /* For Reaction */
#include "SoundGuidance.h"   /* For GGuidance */
#include "SoundTag.h"        /* For SoundTag */
#include "ToolTips.h"        /* For ToolTips */
#include "TotemStatueInfo.h" /* For GTotemStatueInfo */
#include "Town.h"            /* For Town */
#include "TownCentre.h"      /* For TownCentre */
#include "Utils.h"           /* For GUtils */
#include "WorshipSite.h"     /* For WorshipSite */

#include "ColourConstants.h" /* For White */

GTotemStatueInfo GTotemStatueInfo::Infos[TRIBE_TYPE_LAST];

TotemStatue::TotemStatue(TownCentre* centre, const GTotemStatueInfo* info)
	: MultiMapFixed(centre->GetTotemPos(), info, centre->GetYAngle(), centre->GetScale(), 1.0f,
                    (centre->FixedFlags & FIXED_FLAG_UNDER_CONSTRUCTION) == FIXED_FLAG_UNDER_CONSTRUCTION)
{
	town_centre = centre;
	HeightOffset = 0.0f;
	Moving = false;
	zoomer.SetPosition(WorshipSpeed);
	LastUpdateTime = 0;
}

TotemStatue::~TotemStatue()
{
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
}

void TotemStatue::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	MultiMapFixed::ToBeDeleted(delete_now);
}

void TotemStatue::DeleteDependancys()
{
	if (town_centre.Get())
	{
		town_centre->totem_statue.Clear();
	}
}

float TotemStatue::IncreaseLife(float value)
{
	if (town_centre.Get() != NULL)
	{
		return town_centre->IncreaseLife(value);
	}
	return MultiMapFixed::IncreaseLife(value);
}

float TotemStatue::ReduceLife(float value, GPlayer* player)
{
	if (town_centre.Get() != NULL)
	{
		return town_centre->ReduceLife(value, player);
	}
	return MultiMapFixed::ReduceLife(value, player);
}

TotemStatue* TotemStatue::Create(TownCentre* town_centre)
{
	TRIBE_TYPE   tribe = town_centre->GetTribeType();
	TotemStatue* statue = NEW(104) TotemStatue(town_centre, &GTotemStatueInfo::GetInfo()[tribe]);
	if (statue != NULL)
	{
		MapCoords coords = town_centre->GetTotemPos();
		statue->CallVirtualFunctionsForCreation(coords);
		statue->AddToPlayer();
	}
	return statue;
}

bool TotemStatue::InteractsWithPhysicsObjects()
{
	return false;
}

void TotemStatue::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage) {}

void TotemStatue::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MapCoords specialPos;
	Game3dObject = Game3DObject::Create(Get3DType());
	Game3dObject->SetShadowOnTexture(false);
	SetPositionOnMap(Game3dObject, Pos, GetYAngle(), GetScale());
	Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(GetMesh()), NULL, NULL);
	Game3dObject->SetDynamicLighting(true);
	if (Game3dObject->GetSpecialPos(0, specialPos) == true)
	{
		MultiMapFixed::CallVirtualFunctionsForCreation(specialPos);
		Object::Game3dObject->SetShadowOnTexture(false);
	}
	else
	{
		InitialiseIsFixedForMapList();
	}
	WorshipSpeed2 = zoomer.GetCurrentValue();
	LastHeight = WorshipSpeed2;
	PreviewHeight = WorshipSpeed2;
	SuppressToolTip = false;
}

uint32_t TotemStatue::Process()
{
	uint32_t now = LH3DTech::g_timer.MSeconds();
	float    elapsed = now - LastUpdateTime;
	zoomer.Update(elapsed);
	LastUpdateTime = now;
	if (fabs(zoomer.GetCurrentValue() - zoomer.GetDestination()) < TOTEM_STATUE_SETTLED_DISTANCE && Moving)
	{
		Moving = false;
		SoundTag::Remove(this, LH_SAMPLE_G_TOTUMMOVE, AUDIO_SFX_BANK_TYPE_IN_GAME, true);
		LH_SamplePlayOptions options;
		LHPoint              pos = GetPos().GetLHPoint();
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		options.SampleNumber = LH_SAMPLE_G_VILLAGEBELL;
		options.AttachedObject = this;
		options.Positional = true;
		options.XPos = pos.x;
		options.YPos = pos.y;
		options.ZPos = pos.z;
		options.Follow = false;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
	return true;
}

void TotemStatue::AddToPlayer()
{
	if (GetTown() != NULL)
	{
		if (GetTown()->GetWorshipSite() != NULL)
		{
			float angle = GUtils::Get3DAngleFromXZ(Pos, GetTown()->GetWorshipSite()->Pos) + HALF_PI_F;
			SetYAngle(angle);
		}
		SetPlayersCreature();
		GetTown()->SetWorshipPercentage(0.0f);
	}
	else
	{
		SetWorshipPercentage(0.0f);
	}
}

void TotemStatue::SetPlayersCreature()
{
	if (Object::Game3dObject != NULL)
	{
		RemoveMapObject();
		Object::Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(GetPlayer()->GetPlayerTotemForTown()), NULL, NULL);
		InsertMapObject();
		LastHeight = MaxFloat;
		PreviewHeight = MaxFloat;
		SuppressToolTip = true;
	}
}

bool32_t TotemStatue::HasNonNeutralPlayer()
{
	return !GetPlayer()->IsNeutral();
}

float TotemStatue::GetWorshipSpeed()
{
	return WorshipSpeed;
}

void TotemStatue::SetWorshipPercentage(float percentage)
{
	float moveTime = (float)fabs(WorshipSpeed - percentage) * TOTEM_STATUE_ZOOM_TIME_PER_PERCENTAGE;
	WorshipSpeed = percentage;
	zoomer.SetDestination(percentage, moveTime);
	Moving = true;
	GGlobal::Global.audio->ReleaseLoopOnSoundEffect(this, LH_SAMPLE_G_VILLAGEBELL, AUDIO_SFX_BANK_TYPE_IN_GAME);
	SoundTag::Create(this, LH_SAMPLE_G_TOTUMMOVE, false, LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, true,
	                 AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
}

float TotemStatue::GetWorshipPercentage()
{
	return WorshipSpeed;
}

Town* TotemStatue::GetTown()
{
	if (town_centre.Get() != NULL)
	{
		return town_centre.Get()->GetTown();
	}
	return NULL;
}

GPlayer* TotemStatue::GetPlayer()
{
	if (GetTown() != NULL)
	{
		return GetTown()->GetPlayer();
	}
	return GGame::g_game->GetNeutralPlayer();
}

WorshipSite* TotemStatue::GetWorshipSite()
{
	if (GetTown())
	{
		return GetTown()->GetWorshipSite();
	}
	return NULL;
}

bool32_t TotemStatue::ValidForLockedSelectProcess(GInterfaceStatus* status)
{
	if (GetPlayer() != status->GetPlayer() || !IsFunctional())
	{
		return false;
	}
	Citadel* citadel = GetPlayer()->GetCitadel();
	if (citadel == NULL || citadel->GetCitadelHeart() == NULL || !citadel->GetCitadelHeart()->IsBuilt())
	{
		return false;
	}
	Town* town = GetTown();
	if (town == NULL)
	{
		return false;
	}
	WorshipSite* site = town->GetWorshipSite();
	return site != NULL && site->IsBuilt();
}

bool32_t TotemStatue::NetworkFriendlyStartLockedSelect(GInterfaceStatus* status)
{
	Creature* creature = status->GetPlayer()->creature.Get();
	if (creature != NULL)
	{
		creature->UpdateDesiresAfterObservingPlayerAction(CREATURE_DESIRE_TO_IMPRESS);
	}
	Reaction::CreateReaction(this, REACTION_REACT_TO_HAND_USING_TOTEM, status->GetPlayer(), true);
	return true;
}

bool32_t TotemStatue::NetworkUnfriendlyStartLockedSelect()
{
	WorshipSpeed2 = GetWorshipSpeed();
	GGame::g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_HEAVY);
	GGuidance::StartRaiseTotemSFX(*GGame::g_game->MyInterface()->GetStatus(), WorshipSpeed2);
	return true;
}

bool32_t TotemStatue::NetworkUnfriendlyEndLockedSelect()
{
	GGame::g_game->SetPacket(PACKET_TYPE_SET_WORSHIP_PERCENTAGE, GetIndexOffset(), WorshipSpeed2);
	GGuidance::EndRaiseTotemSFX(*GGame::g_game->MyInterface()->GetStatus(), WorshipSpeed2);
	GGame::g_game->MyInterface()->StopImmersion(IMMERSION_EFFECT_TYPE_HEAVY);
	return true;
}

bool32_t TotemStatue::NetworkFriendlyEndLockedSelect(GInterfaceStatus* status)
{
	return true;
}

bool32_t TotemStatue::NetworkUnfriendlyLockedSelect(ControlHandUpdateInfo* info)
{
	if (Flags & GAME_THING_WITH_POS_FLAG_INTERACTING)
	{
		float percentage = WorshipSpeed2 + info->HeightChange / TOTEM_STATUE_DRAG_RANGE;
		CLAMP(percentage, 0.0f, 1.0f);
		WorshipSpeed2 = percentage;
	}
	return true;
}

bool32_t TotemStatue::Save(GameOSFile& file)
{
	if (MultiMapFixed::Save(file))
	{
		file.WritePtr(town_centre.Get());
		file.WriteIt(WorshipSpeed);
		file.WriteIt(field_0x84);
		file.WriteIt(WorshipSpeed2);
		return true;
	}
	return false;
}

bool32_t TotemStatue::Load(GameOSFile& file)
{
	if (MultiMapFixed::Load(file))
	{
		file.ReadSafe(town_centre);
		file.ReadIt(WorshipSpeed);
		zoomer.SetPosition(WorshipSpeed);
		file.ReadIt(field_0x84);
		file.ReadIt(WorshipSpeed2);
		Game3dObject = NULL;
		return true;
	}
	return false;
}

void TotemStatue::ResolveLoad()
{
	Object::ResolveLoad();
	SetPlayersCreature();
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
}

void TotemStatue::Draw()
{
	uint32_t now = LH3DTech::g_timer.MSeconds();
	zoomer.Update(now - LastUpdateTime);
	LastUpdateTime = now;

	if (IsBuilt() && GetLife() > 0.0f)
	{
		float previewHeight = WorshipSpeed2 * TOTEM_STATUE_RISE;
		float height = zoomer.GetCurrentValue() * TOTEM_STATUE_RISE;
		if (Flags & GAME_THING_WITH_POS_FLAG_INTERACTING)
		{
			float swapHeight = previewHeight;
			previewHeight = height;
			height = swapHeight;
		}

		LHPoint pos = Game3dObject->matrix.GetPos();
		bool    drewPreview = false;
		if (previewHeight != height)
		{
			pos.y += previewHeight - HeightOffset;
			MapCoords coords(pos);
			SetPositionOnMap(Game3dObject, coords, GetYAngle(), GetScale());
			coords.SetAltitude(coords.GetAltitude() + TOTEM_STATUE_MESH_OFFSET);
			SetPositionOnMap(Object::Game3dObject, coords, GetYAngle(), GetScale());
			PreviewHeight = height;

			Game3DObject* statue = Object::Game3dObject;
			Object::Game3dObject = Game3dObject;
			Game3DObject* base = Game3dObject;
			base->SetDrawWithGlobalAlpha(true);
			((LH3DColor*)&base->color)->a = TOTEM_STATUE_PREVIEW_ALPHA;
			Object::Game3dObject->AddForDrawing(NULL);
			Object::Game3dObject->SetDrawWithGlobalAlpha(false);
			Object::Game3dObject = statue;
			Object::Game3dObject->SetDrawWithGlobalAlpha(true);
			((LH3DColor*)&Object::Game3dObject->color)->a = TOTEM_STATUE_PREVIEW_ALPHA;
			Object::Game3dObject->AddForDrawing(NULL);
			Object::Game3dObject->SetDrawWithGlobalAlpha(false);
			pos.y += HeightOffset - previewHeight;
			drewPreview = true;
		}
		if (height != LastHeight || drewPreview)
		{
			if (!SuppressToolTip && GetPlayer() == GGame::g_game->MyPlayer())
			{
				ToolTips::ForceToolTips(HELP_TEXT_TOOLTIP_PEOPLE_WORSHIPPING, WorshipSpeed2 * 100.0f);
			}
			SuppressToolTip = false;
			pos.y += height - HeightOffset;
			MapCoords coords(pos);
			SetPositionOnMap(Game3dObject, coords, GetYAngle(), GetScale());
			coords.SetAltitude(coords.GetAltitude() + TOTEM_STATUE_MESH_OFFSET);
			SetPositionOnMap(Object::Game3dObject, coords, GetYAngle(), GetScale());
			HeightOffset = height;
			LastHeight = height;
		}

		Game3DObject* statue = Object::Game3dObject;
		Object::Game3dObject = Game3dObject;
		Game3DObject* base = Game3dObject;
		LH3DIsland::GetColorAndSpecularWithFog(&base->matrix.GetPos(), &base->color, &base->specular);
		base->AddForDrawing(this);
		bool32_t onScreen = LH3DObject::g_b_last_on_screen;
		Object::Game3dObject = statue;
		LH3DIsland::GetColorAndSpecularWithFog(&statue->matrix.GetPos(), &statue->color, &statue->specular);
		statue->AddForDrawing(this);
		LH3DObject::g_b_last_on_screen |= onScreen;
	}
}

SCRIPT_OBJECT_TYPE TotemStatue::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_TOTEM_STATUE;
}

MESH_LIST GTotemStatueInfo::GetMesh() const
{
	return Mesh;
}

GBaseInfo* GTotemStatueInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = TRIBE_TYPE_LAST;
	return Infos;
}
