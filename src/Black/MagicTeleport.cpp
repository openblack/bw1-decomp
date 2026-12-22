#include "MagicTeleport.h"
#if defined(VERSION_BW1WCI)
#include "Creature3D.h"
#endif
#include "GameOSFile.h" /* For class GameOSFile */
#include "Game3DObject.h"
#include "HalfLifeConstants.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "LH3DIsland.h"
#include "LH3DTech.h"
#include "Living.h"
#include "Landscape.h"
#include "MagicTeleportInfo.h"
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

// BW1W120 0092c108 BW1M119 inlined
static const float MagicTeleportRadius = 6.0f;
// BW1W120 00d381fc BW1M119 null
static float unused[2] = {0};

// BW1W120 005fbe90 BW1M119 013b9730
static bool32_t __cdecl NoGoodForTeleports(Object* object);

Spell* GMagicTeleportInfo::AllocSpell(GameThing* caster) const
{
	return NEW(27) SpellTeleport(GetMagicType(), caster);
}

bool32_t GMagicTeleportInfo::CanCast(const MapCoords& coords, GameThing* caster) const
{
	if (coords.FindObject(NoGoodForTeleports, GetRadius(), NULL) != NULL)
	{
		return false;
	}
#if defined(VERSION_BW1WCI)
	if (!LH3DCreature::IsDestinationValidForTeleport(&coords.GetLHPoint()))
	{
		return false;
	}
#endif
	return GMagicInfo::CanCast(coords, caster);
}

static bool32_t __cdecl NoGoodForTeleports(Object* object)
{
	return object->AsMultiMapFixed() != NULL;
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
		file.WritePtr(TeleportReaction.Get());
		file.WritePtr(Spell.Get());
		file.WritePtr(Player.Get());
		return true;
	}
	return false;
}

MagicTeleport::MagicTeleport()
{
	SetToZero();
}

MagicTeleport::MagicTeleport(const MapCoords& pos, SpellTeleport* spell)
	: MobileStatic(pos, GetMobileStaticInfo(), NULL, 0.0f, 1.0f)
{
	SetToZero();
	Spell = spell;
	Player = spell->GetPlayer();
	if (Player.Get() != NULL)
	{
		Player->teleports.AddToFirst(this);
		TeleportReaction = Reaction::CreateReaction(this, REACTION_REACT_TO_TELEPORT, GetPlayer(), false);
	}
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
		teleport->SetScale(teleport->GetScale() * MAGIC_TELEPORT_SCALE);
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

void MagicTeleport::ToBeDeleted(bool32_t delete_now)
{
	Reaction::RemoveAllReactionsInitiatedByObject(this);
	if (PSys != NULL)
	{
		delete PSys;
		PSys = NULL;
	}
	if (!(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		GPlayer* player = GetPlayer();
		if (player == NULL)
		{
			return;
		}
		player->teleports.Remove(this);
		LivingMapCoordsPairs.RemoveAll();
	}
	MobileStatic::ToBeDeleted(delete_now);
}

GMobileStaticInfo* MagicTeleport::GetMobileStaticInfo()
{
	return &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_TELEPORT];
}

GPlayer* MagicTeleport::GetPlayer()
{
	return Player.Get();
}

bool32_t MagicTeleport::ValidForPlaceInHand(GInterfaceStatus* status)
{
	if (Spell.Get() != NULL && Spell->SpellSeedLink.Get() != NULL)
	{
		return Spell->SpellSeedLink.Get()->ValidForPlaceInHand(status);
	}
	return false;
}

bool32_t MagicTeleport::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	if (Spell.Get() != NULL && Spell->SpellSeedLink.Get() != NULL)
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
#if defined(VERSION_BW1WCI)
	if (GetPlayer()->teleports.count == 1)
	{
		return false;
	}
	return !villager->IsDead();
#else
	return GetPlayer()->teleports.count != 1;
#endif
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

void MagicTeleport::AddLivingMapCoordsPair(Living* living, const MapCoords& pos)
{
	LivingDestPosPair pair(living, pos);
	if (LivingMapCoordsPairs.Find(pair) != NULL)
	{
		LivingMapCoordsPairs.Remove(pair);
	}
	LivingMapCoordsPairs.Add(pair);
}

int MagicTeleport::DoTeleport(Living* living, bool force)
{
	GPlayer* player = GetPlayer();
	if (player == NULL)
	{
		return false;
	}
	LHLinkedNode<LivingDestPosPair>* node = LivingMapCoordsPairs.Find(LivingDestPosPair(living));
	if (node != NULL)
	{
		const MapCoords& dest = node->payload.Pos;
		float            bestSaving = 0.0f;
		if (force)
		{
			bestSaving = MAGIC_TELEPORT_FORCED_MIN_SAVING;
		}
		MagicTeleport* best = NULL;
		for (MagicTeleport* teleport = player->teleports.head; teleport != NULL; teleport = teleport->next)
		{
			if (teleport != this)
			{
				float distance = GUtils::GetDistanceInMetres(&dest, &living->Pos);
				float saving = GUtils::GetDistanceInMetres(&dest, &teleport->Pos);
				if (distance - saving > bestSaving)
				{
					bestSaving = distance - saving;
					best = teleport;
				}
			}
		}
		if (best != NULL)
		{
			if (Spell.Get() != NULL)
			{
				LHPoint point;
				point.x = Pos.WholeX() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
				point.z = Pos.WholeZ() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
				point.y = Pos.Altitude();
				Spell->SpellEvent(SpellEventInfo(SPELL_EVENT_TYPE_ATOM, point));
				bestSaving = -bestSaving;
				float cost = bestSaving * Spell->GetMagicInfo()->CostPerKilometre * MAGIC_TELEPORT_KILOMETRES_PER_METRE;
				Spell->PayForTeleport(cost);
			}
			GParticleContainer::CreateSpotVisual(living->Pos, SPOT_VISUAL_VILLAGER_TELEPORT, 1.0f, NULL);
			GParticleContainer::CreateSpotVisual(best->Pos, SPOT_VISUAL_VILLAGER_TELEPORT, 1.0f, NULL);
			living->MoveByTeleport(MapCoords(best->Pos));
			return true;
		}
	}
	return false;
}

void MagicTeleport::ActualMoveMapObject(const MapCoords& coords)
{
	Object::ActualMoveMapObject(coords);
	if (Game3dObject != NULL)
	{
		float            scale = GetScale();
		float            yAngle = GetYAngle();
		const MapCoords& pos = Pos;
		LH3DObject*      object = Game3dObject;
		{
			LHPoint point;
			GLandscape::ConvertMapCoordToLandscapePoint(pos, point);
			object->LH3DObject::SetPosition(point, yAngle, scale);
		}
	}
}

bool32_t MagicTeleport::ProcessTeleport()
{
	LHLinkedNode<LivingDestPosPair>* node = LivingMapCoordsPairs.GetStart();
	while (node != NULL)
	{
		LHLinkedNode<LivingDestPosPair>* next = node->next.Get();
		if (node->payload.LivingThing == NULL || node->payload.LivingThing->IsAvailable() != true ||
		    node->payload.LivingThing->GetReaction() != TeleportReaction.Get())
		{
			LivingMapCoordsPairs.Remove(node->payload);
		}
		node = next;
	}
	return true;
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

float GMagicTeleportInfo::GetRadius()
{
	return MagicTeleportRadius;
}

float MagicTeleport::Get2DRadius()
{
	return GMagicTeleportInfo::GetRadius();
}

void MagicTeleport::Draw()
{
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, point);
	if (Spell.Get() != NULL && Spell->SpellSeedLink.Get() != NULL)
	{
		GInterface::SendInvisibleDrawCollision(this, &point, MAGIC_TELEPORT_COLLISION_RADIUS);
	}
	if (PSys != NULL)
	{
		PSysProcessInfo info;
		info.Strength = 1.0f;
		PSys->Process(info, LH3DTech::g_game_time_inc);
		PSys->Draw(1.0f, true);
	}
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
