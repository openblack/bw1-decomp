#include "MagicTeleport.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Game3DObject.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "LH3DIsland.h"
#include "LH3DTech.h"
#include "Living.h"
#include "Landscape.h"
#include "MagicTeleportInfo.h"
#include "MapCoordsMeters.h"
#include "MobileStaticInfo.h"
#include "ParticleContainer.h"
#include "Player.h"
#include "PSysInterface.h"
#include "Reaction.h"
#include "SpellEventInfo.h"
#include "SpellSeed.h"
#include "SpellTeleport.h"
#include "Utils.h"
#include "Villager.h"
#include "GameReturns.h"

#if defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) < 100 ? 1 : 8))
#endif

Spell* GMagicTeleportInfo::AllocSpell(GameThing* caster) const
{
	return NEW(27) SpellTeleport(GetMagicType(), caster);
}

bool32_t SpellTeleport::InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
                                    const PSysProcessInfo& process_info)
{
	MagicTeleport* teleport = MagicTeleport::Create(pos, this);
	if (teleport != NULL)
	{
		Objects.Add(teleport);
	}
	return Spell::InitWithPos(creator, pos, cast_data, process_info);
}

float SpellTeleport::PayForTeleport(float cost)
{
	return PayFor(cost, true);
}

GMagicTeleportInfo* SpellTeleport::GetMagicInfo() const
{
	GMagicInfo* info = GMagicInfo::Infos[magic_type];
	if (dynamic_cast<GMagicTeleportInfo*>(info) != NULL)
	{
		return (GMagicTeleportInfo*)info;
	}
	return NULL;
}

bool32_t MagicTeleport::Load(GameOSFile& file)
{
	if (MobileStatic::Load(file))
	{
		file.ReadPtr((GameThing**)&TeleportReaction);
		file.ReadPtr((GameThing**)&Spell);
		file.ReadPtr((GameThing**)&Player);
		return true;
	}
	return false;
}

bool32_t MagicTeleport::Save(GameOSFile& file)
{
	if (MobileStatic::Save(file))
	{
		file.WritePtr(TeleportReaction);
		file.WritePtr(Spell);
		file.WritePtr(Player);
		return true;
	}
	return false;
}

bool32_t MagicTeleport::CanBePickedUpByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeSetOnFire(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeStompedOnByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeThrownByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBePutInAStoragePit(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeDestroyedByStoning(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeStonedAndEatenByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeExaminedByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeFoughtByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanActAsAContainer(Creature* creature)
{
	return false;
}

uint32_t MagicTeleport::GetSaveType()
{
	return GAME_THING_TYPE_MAGIC_TELEPORT;
}

char* MagicTeleport::GetDebugText()
{
	return "MagicTeleport:";
}

void MagicTeleport::SetToZero()
{
	PSys = NULL;
}

MagicTeleport* MagicTeleport::Create(const MapCoords& pos, SpellTeleport* spell)
{
	MagicTeleport* teleport = NEW(164) MagicTeleport(pos, spell);
	if (teleport != NULL)
	{
		teleport->CallVirtualFunctionsForCreation(pos);
		teleport->SetScale(teleport->GetScale() * 1.18f);
	}
	return teleport;
}

void MagicTeleport::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MobileStatic::CallVirtualFunctionsForCreation(coords);
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
	if (!(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		PSys = PSysInterface::Create(NULL, PARTICLE_TYPE_TELEPORT_VORTEX, point, LHPoint(0.0f, 0.0f, 0.0f), 1.0f,
		                             PSysInterface::NET_GAME_TYPE_LOCAL);
		if (PSys != NULL)
		{
			PSys->SetPlayer(GetPlayer());
		}
	}
}

MagicTeleport::~MagicTeleport() {}

GMobileStaticInfo* MagicTeleport::GetMobileStaticInfo()
{
	return &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_TELEPORT];
}

GPlayer* MagicTeleport::GetPlayer()
{
	return Player;
}

bool32_t MagicTeleport::ValidForPlaceInHand(GInterfaceStatus* status)
{
	if (Spell != NULL && Spell->SpellSeedLink.Get() != NULL)
	{
		return Spell->SpellSeedLink.Get()->ValidForPlaceInHand(status);
	}
	return false;
}

bool32_t MagicTeleport::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	if (Spell != NULL && Spell->SpellSeedLink.Get() != NULL)
	{
		status->PlaceObjectInMagicHand(Spell->SpellSeedLink.Get());
	}
	return false;
}

bool32_t MagicTeleport::IsSolidToNewAbode()
{
	return true;
}

bool32_t MagicTeleport::ValidToApplyVillagerDirectlyToTeleport(GInterfaceStatus* status, Villager* villager)
{
	if (status->GetPlayer() != GetPlayer())
	{
		return false;
	}
	return GetPlayer()->teleports.count != 1;
}

bool32_t MagicTeleport::ApplyVillagerDirectlyToTeleport(GInterfaceStatus* status, Villager* villager)
{
	villager->SetTopState(VILLAGER_STATE_FLYING);
	status->GetInterface()->RemoveCurrentHandObjectAndPlaceOnMap(Pos, villager);
	villager->SetTopState(VILLAGER_STATE_LANDED);
	villager->DecideWhatToDo();
	MapCoords dest;
	villager->GetFinalDestPos(&dest);
	AddLivingMapCoordsPair(villager, dest);
	if (DoTeleport(villager, true) == true)
	{
		villager->DecideWhatToDo();
		return GAME_RETURNS_KEEP_IN_HAND;
	}
	return GAME_RETURNS_PLACE_ON_MAP;
}

bool MagicTeleport::ShouldLivingThingReact(Living* living)
{
	bool     result = false;
	GPlayer* player = GetPlayer();
	if (player == NULL)
	{
		return false;
	}
	if (!living->IsMoving())
	{
		return false;
	}
	MapCoords dest;
	living->GetFinalDestPos(&dest);
	for (MagicTeleport* teleport = player->teleports.head; teleport != NULL; teleport = teleport->next)
	{
		if (teleport == this)
		{
			continue;
		}
		uint32_t distanceToDest = GUtils::FastDistance(living->Pos, dest);
		uint32_t distanceViaOther = GUtils::FastDistance(teleport->Pos, dest) + GUtils::FastDistance(living->Pos, Pos);
		if (distanceToDest > distanceViaOther * 1.2f)
		{
			result = true;
			break;
		}
	}
	return result;
}

void GPlayer::ProcessTeleports()
{
	FOREACH_LH_LIST_HEAD_SAFE(MagicTeleport, teleport, teleports)
	{
		if (teleport->IsAvailable() == true)
		{
			teleport->ProcessTeleport();
		}
	}
}

float GMagicTeleportInfo::GetRadius() const
{
	return MAGIC_TELEPORT_RADIUS_METRES;
}

bool MagicTeleport::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t MagicTeleport::CanBecomeAPhysicsObject()
{
	return false;
}

bool32_t MagicTeleport::IsEffectReceiver(EffectValues* values)
{
	return false;
}
