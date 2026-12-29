#include "MapCellConstants.h"
#include "GameTimeConstants.h"
#include "ZeroPointConstants.h"
#include "SpellFlock.h"
#include "SpellFlockFlying.h"
#include "SpellFlockGround.h"
#include "Alignment.h"
#include "AnimalDove.h"
#include "AnimalInfo.h"
#include "AnimalWolf.h"
#include "ContainerInfo.h"
#include "DefensiveShield.h"
#include "Flock.h"
#include "Game.h"
#include "GameInfo.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Influence.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "JPSysInterface.h"
#include "Landscape.h"
#include "MagicEffectInfo.h"
#include "MagicFlockFlyingInfo.h"
#include "MagicFlockGroundInfo.h"
#include "MapCoordsMeters.h"
#include "ParticleContainer.h"
#include "Player.h"
#include "PSysInterface.h"
#include "Rand.h"
#include "SpellEventInfo.h"
#include "Utils.h"
#include "ControlHand.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LHMatrix.h>

// BW1W120 00d9d3a8 BW1M119 null
static uint32_t UnusedStatic[2] = {0};

extern const float FlyingNumToEmitPerSecond = 12.0f;
extern const float GroundNumToEmitPerSecond = 12.0f;
extern const float FlyingSpeed = 3.0f;
extern const float GroundSpeed = 1.5f;
extern const float FlyingAngleVariation = 2.0f;
extern const float GroundAngleVariation = 2.0f;
extern const int   MaxFlockSize = 256;
extern const float FlyingPosVariation = 0.1f;
extern const float FlyingMinScale = 2.8f;
extern const float FlyingMaxScale = 3.0f;
extern const float GroundPosVariation = 0.1f;
extern const float GroundMinScale = 1.5f;
extern const float GroundMaxScale = 2.0f;
extern const float MinDistanceToTravel = 10.0f;

float SpellFlockFlying::GetNumToEmitPerSecond()
{
	return FlyingNumToEmitPerSecond;
}

float SpellFlockGround::GetNumToEmitPerSecond()
{
	return GroundNumToEmitPerSecond;
}

Spell* GMagicFlockFlyingInfo::AllocSpell(GameThing* caster) const
{
	return NEW(52) SpellFlockFlying(GetMagicType(), caster);
}

MESH_LIST GMagicFlockFlyingInfo::GetMeshFromAlignment(float alignment) const
{
	return alignment < EvilAlignment ? MSH_A_BAT_1 : MSH_A_SPELL_DOVE;
}

int GMagicFlockFlyingInfo::GetAnimalsPerParticleTarget() const
{
	return 1;
}

float GMagicFlockGroundInfo::GetCorridorWidth() const
{
	return CorridorWidth;
}

Spell* GMagicFlockGroundInfo::AllocSpell(GameThing* caster) const
{
	return NEW(79) SpellFlockGround(GetMagicType(), caster);
}

SpellFlock::SpellFlock(MAGIC_TYPE type, GameThing* creator) : SpellWithObjects(type, creator)
{
	SetToZero();
}

void SpellFlock::SetToZero()
{
	FlockGroup = NULL;
	NumCreated = 0;
	NumToCreate = 0.0f;
	field_0x10c = 0;
	LastPos.Clear();
}

float SpellFlock::CalculateCostToMaintain()
{
	GMagicEffectInfo* effect = GetMagicEffectInfo();
	return Objects.count * effect->CostPerEvent + effect->CostToMaintain;
}

void SpellFlock::CloseDown()
{
	SpellWithObjects::CloseDown();
}

bool SpellFlock::NeedsContinualPackets(GInterfaceStatus* status)
{
	if (NumCreated < GetNumberToCreate() && IsHumanPlayerCasting() && status->GetPlayer() == GetPlayer())
	{
		return true;
	}
	return Spell::NeedsContinualPackets(status);
}

bool32_t SpellFlock::InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
                                 const PSysProcessInfo& process_info)
{
	GLandscape::ConvertLHPointToMapCoord(process_info.GesturePosition, LastPos);
	FlockGroup = NEW(144)
		Flock(pos, (const GFlockInfo*)&GContainerInfo::Definitions[CONTAINER_INFO_FLOCK], GetPlayer(), FLOCK_MAGIC);
	FlockGroup->FlockDistance = FlockGroup->DomainRadius;
	return Spell::InitWithPos(creator, pos, cast_data, process_info);
}

uint32_t SpellFlock::Process()
{
	if (!ClosedDown)
	{
		for (LHLinkedNode<Object*>* node = Objects.GetStart(); node != NULL; node = node->next.Get())
		{
			Object*          object = node->payload;
			LHPoint          pos = object->Pos.GetLHPoint();
			LHPoint          oldPos = object->coords.GetLHPoint();
			DefensiveShield* shield = TDefensiveShields::HasCrossedIntoMagicalShield(oldPos, pos, object->GetRadius());
			if (shield != NULL)
			{
				SpellEventInfo info(SPELL_EVENT_TYPE_SPELL, pos);
				info.Target = shield->GetOwnerSpell();
				if (!SpellEvent(info))
				{
					object->SetDying();
				}
				shield->SetHitPoint(pos);
			}
		}
	}
	uint32_t result = SpellWithObjects::Process();
	if (FlockGroup != NULL)
	{
		if (FlockGroup->IsAvailable() != true)
		{
			FlockGroup = NULL;
		}
		else
		{
			Living* leader = FlockGroup->Members.GetLast();
			if (leader != NULL)
			{
				FlockGroup->Pos = leader->Pos;
			}
		}
	}
	return result;
}

float SpellFlockFlying::GetDistanceToTravel()
{
	return ((GMagicFlockFlyingInfo*)GetMagicInfo())->DistanceToTravel;
}

float SpellFlockGround::GetDistanceToTravel()
{
	return ((GMagicFlockGroundInfo*)GetMagicInfo())->DistanceToTravel;
}

float SpellFlockFlying::GetAngleVariation()
{
	return FlyingAngleVariation;
}

float SpellFlockGround::GetAngleVariation()
{
	return GroundAngleVariation;
}

bool32_t SpellFlock::GetDestPos(const MapCoords& from, MapCoords* dest)
{
	LHPoint dir = ProcessInfo.CameraForwardUnitVector;
	float   cross;
	if (!IsHumanPlayerCasting())
	{
		dir = SpellCastPos.GetLHPoint() - ProcessInfo.GesturePosition;
		dir.y = 0.0f;
		if (dir.GetNormeSq() < 0.0001f)
		{
			dir = LHPoint(1.0f, 0.0f, 0.0f);
		}
		cross = 0.0f;
	}
	else
	{
		dir = ProcessInfo.CameraForwardUnitVector;
		dir.y = 0.0f;
		if (dir.GetNormeSq() < 0.0001f)
		{
			dir = LHPoint(1.0f, 0.0f, 0.0f);
		}
		LHPoint toFrom = MapCoords(from).GetLHPoint() - SpellCastPos.GetLHPoint();
		toFrom.y = 0.0f;
		if (toFrom.GetNormeSq() < 0.0001f)
		{
			toFrom = LHPoint(1.0f, 0.0f, 0.0f);
		}
		toFrom *= InverseSquareRoot(toFrom.GetSquareNorm());
		dir *= InverseSquareRoot(dir.GetSquareNorm());
		cross = dir.x * toFrom.z - dir.z * toFrom.x;
	}
	float sign;
	if (cross > 0.1f)
	{
		sign = 1.0f;
	}
	else if (cross < -0.1f)
	{
		sign = -1.0f;
	}
	else
	{
		sign = NumCreated % 2 == 0 ? 1.0f : -1.0f;
	}
	float    angle = GetAngleVariation() * NumCreated * sign / GetNumberToCreate();
	LHMatrix rotation;
	rotation.SetRotationY(angle);
	rotation.TransformVector(dir);
	float distance = GetDistanceToTravel();
	do
	{
		dir.SetSize(distance);
		*dest = from;
		dest->SetMapMetersX(dest->MapMetersX() + dir.x);
		dest->SetMapMetersZ(dest->MapMetersZ() + dir.z);
		distance *= 0.5f;
	} while (!dest->InBounds() && distance > SPELL_FLOCK_MIN_DISTANCE_TO_TRAVEL);
	return dest->InBounds() != false;
}

SpellFlockFlying::SpellFlockFlying(MAGIC_TYPE type, GameThing* creator) : SpellFlock(type, creator)
{
	SetToZero();
}

SpellFlockFlying::~SpellFlockFlying()
{
	if (PSys != NULL)
	{
		delete PSys;
		PSys = NULL;
	}
}

void SpellFlockFlying::SetToZero()
{
	PSys = NULL;
	field_0x114 = 0.0f;
	field_0x118 = 0.0f;
	field_0x11c = false;
}

SpellFlockGround::SpellFlockGround(MAGIC_TYPE type, GameThing* creator) : SpellFlock(type, creator)
{
	SetToZero();
}

PARTICLE_TYPE SpellFlockFlying::GetParticleType()
{
	bool evil = GetPlayer()->GetAlignment()->GetValue() < ((GMagicFlockFlyingInfo*)GetMagicInfo())->EvilAlignment;
	return evil ? PARTICLE_TYPE_FLOCK_FLYING_RAIN_EVIL : PARTICLE_TYPE_FLOCK_FLYING_RAIN_GOOD;
}

bool32_t SpellFlockFlying::InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
                                       const PSysProcessInfo& process_info)
{
	GetMagicInfo();
	bool32_t result = SpellFlock::InitWithPos(creator, pos, cast_data, process_info);
	bool     evil = GetPlayer()->GetAlignment()->GetValue() < ((GMagicFlockFlyingInfo*)GetMagicInfo())->EvilAlignment;
	if (NetUnsafeIsMyInterfaceCasting())
	{
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(pos, point);
		PSys = GJPSysInterface::Create(
			NULL, evil ? PARTICLE_TYPE_FLOCK_FLYING_CAST_EVIL : PARTICLE_TYPE_FLOCK_FLYING_CAST_GOOD, point,
			LHPoint(0.0f, 0.0f, 0.0f), 1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
		if (PSys != NULL)
		{
			PSys->SetPlayer(GetPlayer());
		}
	}
	return result;
}

int SpellFlockFlying::GetNumberToCreate()
{
	return FloatToInt(((GMagicFlockFlyingInfo*)GetMagicInfo())->NumberToCreate * GetTribalPower());
}

// BW1W120 inlined BW1M119 inlined
static inline void InterpolatePosition(const MapCoords& from, const MapCoords& to, float t, MapCoords* result)
{
	result->SetWholeX(FloatToInt((to.WholeX() - from.WholeX()) * t) + from.WholeX());
	result->SetWholeZ(FloatToInt((to.WholeZ() - from.WholeZ()) * t) + from.WholeZ());
	result->SetAltitude(from.altitude + (to.altitude - from.altitude) * t);
}

uint32_t SpellFlockFlying::Process()
{
	if (FlockGroup != NULL)
	{
		Living* leader = FlockGroup->Members.GetLast();
		if (leader != NULL)
		{
			Pos = leader->Pos;
		}
	}
	GMagicFlockFlyingInfo* info = (GMagicFlockFlyingInfo*)GetMagicInfo();
	if (NumCreated < GetNumberToCreate())
	{
		float oldNumToCreate = NumToCreate;
		NumToCreate += GetNumToEmitPerSecond() * GGameInfo::Info.MillisecondsPerGameTurn * 0.001f;
		MapCoords oldPos = LastPos;
		GLandscape::ConvertLHPointToMapCoord(ProcessInfo.GesturePosition, LastPos);
		while (NumCreated < NumToCreate)
		{
			NumCreated++;
			const GAnimalInfo* animalInfo =
				&GAnimalInfo::GetInfo()[GetPlayer()->GetAlignment()->GetValue() < info->EvilAlignment
			                                ? ANIMAL_INFO_SPELL_BAT
			                                : ANIMAL_INFO_SPELL_DOVE];
			float     t = (NumCreated - oldNumToCreate) / (NumToCreate - oldNumToCreate);
			MapCoords interpolated;
			InterpolatePosition(oldPos, LastPos, t, &interpolated);
			MapCoords pos = interpolated;
			if (NumCreated != 0)
			{
				float offsetX = GAME_FLOAT_RAND(463, FlyingPosVariation + FlyingPosVariation) - FlyingPosVariation;
				pos.SetMetersX(pos.MetersX() + offsetX);
				float offsetZ = GAME_FLOAT_RAND(464, FlyingPosVariation + FlyingPosVariation) - FlyingPosVariation;
				pos.SetMetersZ(pos.MetersZ() + offsetZ);
			}
			if (!pos.InBounds())
			{
				continue;
			}
			if (IsHumanPlayerCasting())
			{
				GPlayer* player = GetPlayer();
				if (Influence::CalculatePlayerInfluence(Pos, player, 0, INFL_CALC_TYPE_DEFAULT, true) <= 0.0f)
				{
					continue;
				}
			}
			MapCoords dest;
			if (GetDestPos(interpolated, &dest) == true)
			{
				dest.SetAltitude(animalInfo->ageToScale.values[0]);
				Animal* animal = Animal::CreateFromType(pos, animalInfo, NULL, FlockGroup, 0);
				if (animal != NULL)
				{
					animal->SetPos(pos);
					animal->SetScale(GAME_FLOAT_RAND(490, FlyingMaxScale - FlyingMinScale) +
					                 GetScale() * FlyingMinScale);
					animal->SetGameAngle(GUtils::GetAngleFromXZ(pos, dest));
					Objects.Add(animal);
					GLandscape::DrawListRebuildCount = 1;
					if (ParticleSystem != NULL && NumCreated % info->GetAnimalsPerParticleTarget() == 0)
					{
						ParticleSystem->AddTarget(animal);
					}
				}
				if (FlockGroup != NULL)
				{
					Living* leader = FlockGroup->Members.GetLast();
					if (leader != NULL)
					{
						if (leader == animal)
						{
							LHPoint direction;
							leader->GetMovementDirection(&direction);
							SpellEventInfo event(SPELL_EVENT_TYPE_ATOM, leader->Pos.GetLHPoint(), direction);
							SpellEvent(event);
							animal->SetupMoveToPos(dest, ANIMAL_STATE_START_WANDER);
							animal->SetState(LIVING_ACTION_INDEX_TOP, ANIMAL_STATE_SPECIAL_MOVE_TO_POS);
							FlockGroup->FormationState = ANIMAL_STATE_FOLLOW_FLOCK;
							FlockGroup->Formation = FLOCK_FORMATION_TRIANGLE;
							FlockGroup->DestinationState = ANIMAL_STATE_DECIDE_WHAT_TO_DO;
						}
						else
						{
							animal->SetupMoveToPos(*leader->GetDestPos(), ANIMAL_STATE_START_WANDER);
							animal->SetState(LIVING_ACTION_INDEX_TOP, ANIMAL_STATE_SPECIAL_MOVE_TO_POS);
						}
					}
				}
			}
		}
	}
	else if (PSys != NULL)
	{
		PSys->CloseDown();
	}
	return SpellFlock::Process();
}

void SpellFlockFlying::Draw()
{
	if (PSys != NULL)
	{
		int elapsed = LH3DTech::g_game_time_inc;
		elapsed = max(elapsed, 1);
		PSys->SetMagnitude(GGame::g_game->MyInterface()->GetRenderHand()->GetDistanceScale());
		if (PSys->Process(PSysProcessInfo(), elapsed) == 5)
		{
			delete PSys;
			PSys = NULL;
		}
		else
		{
			PSys->Draw(1.0f, true);
		}
	}
	Spell::Draw();
}

bool32_t SpellFlockGround::InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
                                       const PSysProcessInfo& process_info)
{
	bool32_t result = SpellFlock::InitWithPos(creator, pos, cast_data, process_info);
	GetMagicInfo();
	return result;
}

int SpellFlockGround::GetNumberToCreate()
{
	return FloatToInt(((GMagicFlockGroundInfo*)GetMagicInfo())->NumberToCreate * GetTribalPower());
}

PARTICLE_TYPE SpellFlockGround::GetParticleType()
{
	return PARTICLE_TYPE_FLOCK_GROUND_DUST;
}

uint32_t SpellFlockGround::Process()
{
	if (FlockGroup != NULL)
	{
		Living* leader = FlockGroup->Members.GetLast();
		if (leader != NULL)
		{
			Pos = leader->Pos;
		}
	}
	GMagicFlockGroundInfo* info = (GMagicFlockGroundInfo*)GetMagicInfo();
#ifdef VERSION_BW1WCI
	if (NumCreated < GetNumberToCreate() && FlockGroup != NULL && FlockGroup->IsAvailable())
#else
	if (NumCreated < GetNumberToCreate())
#endif
	{
		float oldNumToCreate = NumToCreate;
		NumToCreate += GetNumToEmitPerSecond() * GGameInfo::Info.MillisecondsPerGameTurn * 0.001f;
		MapCoords oldPos = LastPos;
		GLandscape::ConvertLHPointToMapCoord(ProcessInfo.GesturePosition, LastPos);
		while (NumCreated < NumToCreate)
		{
			NumCreated++;
			const GAnimalInfo* animalInfo = &GAnimalInfo::GetInfo()[ANIMAL_INFO_SPELL_WOLF];
			float              t = (NumCreated - oldNumToCreate) / (NumToCreate - oldNumToCreate);
			MapCoords          interpolated;
			InterpolatePosition(oldPos, LastPos, t, &interpolated);
			MapCoords pos = interpolated;
			pos.SetAltitude(0.0f);
			if (NumCreated != 0)
			{
				float offsetX = GAME_FLOAT_RAND(674, GroundPosVariation + GroundPosVariation) - GroundPosVariation;
				pos.SetMetersX(pos.MetersX() + offsetX);
				float offsetZ = GAME_FLOAT_RAND(675, GroundPosVariation + GroundPosVariation) - GroundPosVariation;
				pos.SetMetersZ(pos.MetersZ() + offsetZ);
			}
			if (!pos.InBounds())
			{
				continue;
			}
			if (IsHumanPlayerCasting())
			{
				GPlayer* player = GetPlayer();
				if (Influence::CalculatePlayerInfluence(Pos, player, 0, INFL_CALC_TYPE_DEFAULT, true) <= 0.0f)
				{
					continue;
				}
			}
			MapCoords dest;
			if (GetDestPos(interpolated, &dest) == true)
			{
				dest.SetAltitude(0.0f);
				Animal* animal = Animal::CreateFromType(pos, animalInfo, NULL, FlockGroup, 0);
				if (animal != NULL)
				{
					animal->SetPlayer(GetPlayer());
					animal->SetScale(GAME_FLOAT_RAND(701, GroundMaxScale - GroundMinScale) +
					                 GetScale() * GroundMinScale);
					animal->SetGameAngle(GUtils::GetAngleFromXZ(pos, dest));
					Objects.Add(animal);
					GParticleContainer::CreateSpotVisual(pos, SPOT_VISUAL_MAGIC_OBJECT_CREATED, 1.0f, NULL);
					GLandscape::DrawListRebuildCount = 1;
					if (ParticleSystem != NULL)
					{
						ParticleSystem->AddTarget(animal);
					}
					SpellWolf* wolf = dynamic_cast<SpellWolf*>(animal);
					if (FlockGroup != NULL)
					{
						Living* leader = FlockGroup->Members.GetLast();
						if (leader != NULL && wolf != NULL)
						{
							if (leader == animal)
							{
								LHPoint direction;
								leader->GetMovementDirection(&direction);
								SpellEventInfo event(SPELL_EVENT_TYPE_ATOM, leader->Pos.GetLHPoint(), direction);
								SpellEvent(event);
								wolf->SetFinalDestPos(interpolated, dest, info->GetCorridorWidth());
							}
							else
							{
								wolf->SetFinalDestPos(interpolated, *leader->GetDestPos(), info->GetCorridorWidth());
							}
						}
					}
				}
			}
		}
	}
	return SpellFlock::Process();
}

bool32_t SpellFlock::Load(GameOSFile& file)
{
	if (SpellWithObjects::Load(file))
	{
		file.ReadPtr((GameThing**)&FlockGroup);
		file.ReadIt(NumCreated);
		file.ReadIt(NumToCreate);
		file.ReadIt(LastPos);
		file.ReadIt(field_0x10c);
		return true;
	}
	return false;
}

bool32_t SpellFlock::Save(GameOSFile& file)
{
	if (SpellWithObjects::Save(file))
	{
		file.WritePtr((GameThing*)FlockGroup);
		file.WriteIt(NumCreated);
		file.WriteIt(NumToCreate);
		file.WriteIt(LastPos);
		file.WriteIt(field_0x10c);
		return true;
	}
	return false;
}

bool32_t SpellFlockFlying::Load(GameOSFile& file)
{
	if (SpellFlock::Load(file))
	{
		file.ReadIt(field_0x114);
		file.ReadIt(field_0x118);
		file.ReadIt(field_0x11c);
		return true;
	}
	return false;
}

bool32_t SpellFlockFlying::Save(GameOSFile& file)
{
	if (SpellFlock::Save(file))
	{
		file.WriteIt(field_0x114);
		file.WriteIt(field_0x118);
		file.WriteIt(field_0x11c);
		return true;
	}
	return false;
}

bool32_t SpellFlockGround::Load(GameOSFile& file)
{
	return SpellFlock::Load(file) != false;
}

bool32_t SpellFlockGround::Save(GameOSFile& file)
{
	return SpellFlock::Save(file) != false;
}
