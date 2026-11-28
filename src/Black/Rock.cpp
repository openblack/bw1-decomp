const float  MaxRadiusForHand = 3.6f;
static float unused;

#include "GameTimeConstants.h"
#include "Rock.h"

#include "Audio.h"
#include "FireEffect.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "Global.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "MobileStaticInfo.h"
#include "PhysicsConstantsType.h" /* For enum PHYSICS_CONSTANTS_TYPE */
#include "PhysicsObject.h"
#include "Player.h"
#include "Rand.h"
#include "Utils.h"
#include <chlasm/AudioSFX.h>      /* For AUDIO_SFX_BANK_TYPE_IN_GAME */
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */
#include <chlasm/LHSample.h>      /* For LH_SAMPLE_G_ROCKTAP_01 */

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - 20)
#endif

const float SplitScale = 0.7935f;

// BW1W120 006e7020 BW1M119 null
bool32_t __stdcall UnreferencedEmptyFunction(int value);

Rock::Rock(const MapCoords& coords, const GMobileStaticInfo* info, Object* parent, GPlayer* player, float y_angle,
           float scale)
	: MobileStatic(coords, info, parent, y_angle, scale)
{
	Player = player;
	if (Player == NULL)
	{
		Player = GGame::g_game->GetNeutralPlayer();
	}
	UnusedZero = 0.0f;
	UnusedMinusOne = -1.0f;
}

PHYSICS_CONSTANTS_TYPE Rock::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_ROCK;
}

#ifndef VERSION_BW1WCI
Object* Rock::EndPhysics(PhysicsObject* physics_object, bool insert_back_into_map)
{
	return Fixed::EndPhysics(physics_object, insert_back_into_map);
}
#endif

bool32_t __stdcall UnreferencedEmptyFunction(int value)
{
	return false;
}

bool32_t Rock::ValidForPlaceInHand(GInterfaceStatus* status)
{
	if (IsRock() && Get2DRadius() > MaxRadiusForHand)
	{
		return false;
	}
	return true;
}

bool32_t Rock::CanBeThrownByPlayer()
{
	return Get2DRadius() <= MaxRadiusForHand;
}

int Rock::GetDefaultResource()
{
	return (int)(GetScale() * GetInfo()->WoodValue);
}

RESOURCE_TYPE Rock::GetResourceType()
{
	return RESOURCE_TYPE_WOOD;
}

uint32_t Rock::RemoveResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool* poisoned)
{
	uint32_t held = GetResource(type);
	if (held <= amount)
	{
		ToBeDeleted(false);
		return held;
	}
	float scale = ((float)(held - amount)) / GetInfo()->WoodValue;
	Pos.SetAltitude(Pos.Altitude() * scale / GetScale());
	SetScale(scale);
	return amount;
}

uint32_t Rock::AddResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool poisoned,
                           const MapCoords* coords, int from_other_player)
{
	if (GetResourceType() != type)
	{
		return 0;
	}
	int                      before = GetDefaultResource();
	const GMobileStaticInfo* rockInfo = (const GMobileStaticInfo*)info;
	float                    scale = (float)(before + amount) / rockInfo->WoodValue;
	scale = min(scale, rockInfo->MaxScale);
	SetScale(scale);
	return GetDefaultResource() - before;
}

void Rock::ActualMoveMapObject(const MapCoords& coords)
{
	Object::ActualMoveMapObject(coords);
	if (Game3dObject != NULL)
	{
		float            scale = GetScale();
		float            yAngle = GetYAngle();
		const MapCoords& pos = Pos;
		LH3DObject*      object3d = Game3dObject;
		{
			LHPoint position;
			GLandscape::ConvertMapCoordToLandscapePoint(pos, position);
			object3d->LH3DObject::SetPosition(position, yAngle, scale);
		}
	}
}

uint32_t Rock::InterfaceValidToTap(GInterfaceStatus* status)
{
	return GetHeight() > 0.7f;
}

uint32_t Rock::InterfaceTap(GInterfaceStatus* status)
{
	SplitInTwo();
	LHPoint              pos = status->GetHandPos();
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	static unsigned long rockTap = 0;
	options.SampleNumber = LH_SAMPLE_G_ROCKTAP_01 + rockTap;
	if (++rockTap == 4)
	{
		rockTap = 0;
	}
	options.AttachedObject = this;
	options.Positional = true;
	options.XPos = pos.x;
	options.YPos = pos.y;
	options.ZPos = pos.z;
	options.Follow = false;
	GGlobal::Global.audio->PlaySoundEffect(&options);
	if (status->GetPlayer() != NULL)
	{
		status->GetPlayer()->MakeCreatureEmpathiseWithPlayer(CREATURE_DESIRE_TO_PLAY, 0.5f, Pos);
	}
	return 1;
}

void Rock::SplitInTwo()
{
	float     angle = (GAME_FLOAT_RAND(251, TWO_PI));
	float     scale = GetScale() * SplitScale;
	MapCoords offset = GUtils::GetPosFromAngle(angle, Get2DRadius() * SplitScale);
	LHPoint   zero(0.0f, 0.0f, 0.0f);
	LHPoint   angularVelocity;
	LHPoint   velocity;
	if (InPhysics)
	{
		PhysicsObject* physicsObject = PhysicsObject::SearchForPhysicsObject(this);
		if (physicsObject == NULL)
		{
			return;
		}
		velocity = physicsObject->Physics.Velocity;
		angularVelocity = physicsObject->Physics.AngularVelocity * 0.5f;
	}
	else
	{
		angularVelocity.x = angularVelocity.y = angularVelocity.z = 0.0f;
		velocity.x = velocity.y = velocity.z = 0.0f;
	}
	MapCoords positions[2];
	positions[0] = Pos + offset;
	positions[1] = Pos - offset;
	for (int i = 0; i < 2; i++)
	{
		Object*                  parent = Parent;
		const GMobileStaticInfo* rockInfo = (const GMobileStaticInfo*)info;
		MobileStatic* rock = MobileStatic::Create(positions[i], rockInfo, parent, GetPlayer(), GetYAngle(), scale);
		if (rock != NULL)
		{
			rock->SetLife(1.0f);
			PhysicsObject* physicsObject = rock->InitialisePhysics(velocity, zero, NULL, true, NULL).Physics;
			if (physicsObject != NULL)
			{
				physicsObject->Physics.AngularVelocity = angularVelocity;
			}
			FireEffect::CopyFromObjectToObject(this, rock);
		}
	}
	ToBeDeleted(false);
}

GPlayer* Rock::GetPlayer()
{
	return Player;
}

bool32_t Rock::Save(GameOSFile& file)
{
	if (MobileStatic::Save(file))
	{
		WRITE_IT(file, UnusedZero);
		WRITE_IT(file, UnusedMinusOne);
		file.WritePtr(Player);
		return true;
	}
	return false;
}

bool32_t Rock::Load(GameOSFile& file)
{
	if (MobileStatic::Load(file))
	{
		file.ReadIt(UnusedZero);
		file.ReadIt(UnusedMinusOne);
		file.ReadPtr((GameThing**)&Player);
		return true;
	}
	return false;
}

void Rock::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage)
{
	float   damage = physics_object->ImpactDamage / (physics_object->Physics.Mass * 9.81f);
	Object* hitter = physics_object->GetGameObjectWhoHitMe();
	if (damage > 4.0f && GetHeight() > 0.7f && (hitter == NULL || !hitter->IsRock()))
	{
		float reduction = (damage - 4.0f) * 0.005f;
		SetLife(GetLife() - reduction);
		if (GetLife() < 0.01f)
		{
			SplitInTwo();
		}
	}
}

SCRIPT_OBJECT_TYPE Rock::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_ROCK;
}

void Rock::PhysicsEditorCreate(int type)
{
	LHPoint        zero(0.0f, 0.0f, 0.0f);
	PhysicsObject* physicsObject = InitialisePhysics(zero, zero, NULL, true, NULL).Physics;
	if (physicsObject != NULL)
	{
		if (!type)
		{
			physicsObject->Physics.AdjustToGroundLevel(false, true);
		}
		PhysicsObject::RaiseUntilNotIntersecting(&physicsObject);
	}
}

uint32_t Rock::GetOverwriteTapToolTip()
{
	return HELP_TEXT_TOOLTIP_133;
}

bool32_t Rock::CanBePickedUpByCreature(Creature* creature)
{
	return Object::CanBePickedUpByCreature(creature);
}
