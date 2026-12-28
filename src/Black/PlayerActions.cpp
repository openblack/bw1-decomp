#include "GameTimeConstants.h"
#include "CreatureAttitudeConstants.h"
#include "ColourConstants.h"
#include "ParticleConstants.h"
#include "PlayerSubStateTableEntry.h"
#include "PlayerComputer.h"

#include <math.h>
#include <string.h>
#include <windows.h>

#include "AnimatedGesture.h"
#include "Creature.h"
#include "Creature3D.h"
#include "CreatureInfo.h"
#include "CreatureMental.h"
#include "CreatureReceiveSpell.h"
#include "Field.h"
#include "GameInfo.h"
#include "Global.h"
#include "Influence.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "LeashStatus.h"
#include "MagicEffectInfo.h"
#include "MagicInfo.h"
#include "PSysModifiers.h"
#include "PSysRules.h"
#include "Player.h"
#include "Pot.h"
#include "PotInfo.h"
#include "Rand.h"
#include "Script.h"
#include "TotemStatue.h"
#include "Town.h"
#include "Utils.h"
#include "WorshipSpellIcon.h"

// BW1W120 00932d04 BW1M119 016571e4
const float MaxHandDistance = 80.0f;
// BW1W120 00d47f48 BW1M119 01657230
const float MinHandDistance = MaxHandDistance * 0.33f;

int PlayerActionState::SubStateInitiatePickUpObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GLandscape::ConvertMapCoordToLandscapePoint(arguments.GetAtPosition(0)->Thing->GetInteractPos(), TargetPoint);
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformPickUpObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	if (GetPlayer()->GetLeaderInterfaceStatus()->IsSpaceInHands())
	{
		Object* object = dynamic_cast<Object*>(arguments.GetAtPosition(0)->Thing);
		if (!(object->Flags &
		      (GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE | GAME_THING_WITH_POS_FLAG_IN_CREATURE_HAND)))
		{
			GetPlayer()->GetLeaderInterfaceStatus()->PlaceObjectInMagicHand(object);
			if (object->IsField())
			{
				Object* inHand = GetPlayer()->GetLeaderInterfaceStatus()->GetFirstObjectInCurrentHand();
				if (inHand != NULL)
				{
					Field*   field = static_cast<Field*>(object);
					uint32_t amount = field->FoodAmount;
					field->RemoveFood(amount);
					inHand->AddResource(RESOURCE_TYPE_FOOD, amount, NULL, false, NULL, 0);
				}
			}
			return PLAYER_SUB_STATE_RESULT_FINISHED;
		}
		return PLAYER_SUB_STATE_RESULT_FAILURE;
	}
	DropObjectInHand();
	return PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStateFinishPickUpObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateMoveHandToPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	TargetPoint = arguments.GetAtPosition(0)->PointValue;
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformMoveHandToPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	float   distance = GUtils::GetDistance(HandPoint, TargetPoint);
	LHPoint direction = TargetPoint - HandPoint;
	direction.y = 0.0f;
	direction.Normalize();
	float step = min(distance, HandSpeed / GGameInfo::Info.NumGameTicksPerSecond());
	if (distance <= step)
	{
		HandPoint = TargetPoint;
		UpdateHandPointAltitude();
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	HandPoint += direction * step;
	GUtils::GetDistance(HandPoint, TargetPoint);
	UpdateHandPointAltitude();
	GUtils::GetDistance(HandPoint, TargetPoint);
	return PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStatePerformMoveHandToPosInInfluence(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	float   distance = GUtils::GetDistance(HandPoint, TargetPoint);
	LHPoint direction = TargetPoint - HandPoint;
	direction.y = 0.0f;
	direction.Normalize();
	float step = min(distance, HandSpeed / GGameInfo::Info.NumGameTicksPerSecond());
	if (distance <= step)
	{
		HandPoint = TargetPoint;
		UpdateHandPointAltitude();
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	HandPoint += direction * step;
	GUtils::GetDistance(HandPoint, TargetPoint);
	UpdateHandPointAltitude();
	GUtils::GetDistance(HandPoint, TargetPoint);
	MapCoords coords;
	GLandscape::ConvertLandscapePointToMapCoord(HandPoint, coords);
	if (Influence::CalculatePlayerInfluence(coords, ComputerPlayer->GetPlayer(), 0, INFL_CALC_TYPE_DEFAULT, true) ==
	    0.0f)
	{
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	return PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStatePerformMoveHandToPosDirectYInterpolation(
	LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	float   distance = GUtils::GetDistance(HandPoint, TargetPoint);
	LHPoint direction = TargetPoint - HandPoint;
	direction.Normalize();
	float step = min(distance, HandSpeed / GGameInfo::Info.NumGameTicksPerSecond());
	if (distance <= step)
	{
		HandPoint = TargetPoint;
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	HandPoint += direction * step;
	return PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStateFinishMoveHandToPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformSetHandToPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	PlayerSubActionArgument* argument = arguments.GetAtPosition(0);
	TargetPoint = argument->PointValue;
	HandPoint = argument->PointValue;
	UpdateHandPointAltitude();
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformSetHandToPosDirectY(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	PlayerSubActionArgument* argument = arguments.GetAtPosition(0);
	TargetPoint = argument->PointValue;
	HandPoint = argument->PointValue;
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateMoveHandToObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GLandscape::ConvertMapCoordToLandscapePoint(arguments.GetAtPosition(0)->Thing->GetInteractPos(), TargetPoint);
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformMoveHandToObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	LHPoint direction = TargetPoint - HandPoint;
	direction.y = 0.0f;
	float distance = direction.GetNorme();
	direction.Normalize();
	float step = min(distance, HandSpeed / GGameInfo::Info.NumGameTicksPerSecond());
	if (distance > PLAYER_ACTION_LONG_DISTANCE)
	{
		step = PLAYER_ACTION_LONG_STEP;
	}
	else if (distance > PLAYER_ACTION_MEDIUM_DISTANCE)
	{
		step = PLAYER_ACTION_MEDIUM_STEP;
	}
	HandPoint += direction * step;
	LHPoint hand = HandPoint;
	LHPoint target = TargetPoint;
	hand.y = target.y = 0.0f;
	distance = (hand - target).GetNorme();
	UpdateHandPointAltitude();
	if (distance <= PLAYER_ACTION_REACH_DISTANCE)
	{
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	return PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStateFinishMoveHandToObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateMoveHandToCreatureHead(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GameThingWithPos* object = arguments.GetAtPosition(0)->Thing;
	GLandscape::ConvertMapCoordToLandscapePoint(object->GetInteractPos(), TargetPoint);
	TargetPoint.y = object->GetInteractPos().GetAltitude() + object->GetHeight();
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformMoveHandToCreatureHead(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GameThingWithPos* object = arguments.GetAtPosition(0)->Thing;
	GLandscape::ConvertMapCoordToLandscapePoint(object->GetInteractPos(), TargetPoint);
	TargetPoint.y = object->GetInteractPos().GetAltitude() + object->GetHeight();
	LHPoint direction = TargetPoint - HandPoint;
	direction.y = 0.0f;
	float distance = direction.GetNorme();
	direction.Normalize();
	float step = min(distance, HandSpeed / GGameInfo::Info.NumGameTicksPerSecond());
	if (distance > PLAYER_ACTION_LONG_DISTANCE)
	{
		step = PLAYER_ACTION_LONG_STEP;
	}
	else if (distance > PLAYER_ACTION_MEDIUM_DISTANCE)
	{
		step = PLAYER_ACTION_MEDIUM_STEP;
	}
	HandPoint += direction * step;
	LHPoint hand = HandPoint;
	LHPoint target = TargetPoint;
	hand.y = target.y = 0.0f;
	distance = (hand - target).GetNorme();
	HandPoint.y = arguments.GetAtPosition(0)->Thing->GetHeight() + LH3DIsland::GetAltitude(HandPoint);
	if (distance <= PLAYER_ACTION_REACH_DISTANCE)
	{
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	return PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStateFinishMoveHandToCreatureHead(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateMoveHandNearPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	TargetPoint = arguments.GetAtPosition(0)->PointValue;
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformMoveHandNearPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	float   distance = HandPoint.GetDistance2D(TargetPoint);
	LHPoint direction = TargetPoint - HandPoint;
	direction.y = 0.0f;
	if (distance <= MinHandDistance)
	{
		direction.Set(1.0f, 1.0f, 0.0f);
		float step = min(PLAYER_ACTION_NEAR_POS_STEP, HandSpeed / GGameInfo::Info.NumGameTicksPerSecond());
		HandPoint = HandPoint + direction * step;
		UpdateHandPointAltitude();
		return PLAYER_SUB_STATE_RESULT_CONTINUE;
	}

	direction.Normalize();
	float step = min(distance, HandSpeed / GGameInfo::Info.NumGameTicksPerSecond());
	HandPoint += direction * step;
	LHPoint hand = HandPoint;
	LHPoint target = TargetPoint;
	hand.y = target.y = TargetPoint.y = 0.0f;
	distance = hand.GetRange(target);
	UpdateHandPointAltitude();
	if (distance <= MaxHandDistance)
	{
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	return PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStateFinishMoveHandNearPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateMoveHandNearObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GLandscape::ConvertMapCoordToLandscapePoint(arguments.GetAtPosition(0)->Thing->GetInteractPos(), TargetPoint);
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformMoveHandNearObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	LHPoint direction = TargetPoint - HandPoint;
	direction.y = 0.0f;
	float distance = TargetPoint.GetDistance2D(HandPoint);
	if (distance <= MinHandDistance)
	{
		direction.Set(1.0f, 1.0f, 0.0f);
		float step = min(PLAYER_ACTION_NEAR_OBJECT_STEP, HandSpeed / GGameInfo::Info.NumGameTicksPerSecond());
		HandPoint = HandPoint + direction * step;
		UpdateHandPointAltitude();
		return PLAYER_SUB_STATE_RESULT_CONTINUE;
	}

	direction.Normalize();
	float step = min(distance, HandSpeed / GGameInfo::Info.NumGameTicksPerSecond());
	HandPoint += direction * step;
	LHPoint hand = HandPoint;
	LHPoint target = TargetPoint;
	hand.y = target.y = 0.0f;
	distance = hand.GetRange(target);
	UpdateHandPointAltitude();
	if (distance <= MaxHandDistance)
	{
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	return PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStateFinishMoveHandNearObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateThrowObjectInHandAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformThrowObjectInHandAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GestureSystemPacketData data;
	data.SetCastPosition(MapCoords(HandPoint));
	HandPhysicsInfo& physics = GetPlayer()->GetLeaderInterfaceStatus()->GetHandPhysics();
	LHPoint          target = arguments.GetAtPosition(0)->PointValue;
	float            time = sqrt(target.GetRange(HandPoint) / OBJECT_GRAVITY);
	LHPoint          gravity(0.0f, -OBJECT_GRAVITY, 0.0f);
	physics.ThrowVelocity = (target - HandPoint - gravity * (0.5f * time * time)) * (1.0f / time);
	physics.ThrowAngularVelocity.Set(0.0f, 0.0f, 0.0f);
	physics.HandPos = HandPoint;
	physics.HandAngleX = 0.0f;
	physics.HandAngleY = 0.0f;
	physics.HandAngleZ = 0.0f;
	GetPlayer()->GetLeaderInterfaceStatus()->GetInterface()->ApplyCoordToHandObject(&data);
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateFinishThrowObjectInHandAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateDropObjectInHand(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformDropObjectInHand(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GestureSystemPacketData data;
	data.SetCastPosition(MapCoords(HandPoint));
	GInterfaceStatus* status = GetPlayer()->GetLeaderInterfaceStatus();
	status->GetHandPhysics().ThrowVelocity.Set(0.0f, 0.0f, 0.0f);
	status->GetHandPhysics().ThrowAngularVelocity.Set(0.0f, 0.0f, 0.0f);
	status->GetHandPhysics().HandPos = HandPoint;
	status->GetHandPhysics().HandAngleX = 0.0f;
	status->GetHandPhysics().HandAngleY = 0.0f;
	status->GetHandPhysics().HandAngleZ = 0.0f;
	GetPlayer()->GetLeaderInterfaceStatus()->GetInterface()->ApplyCoordToHandObject(&data);
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateFinishDropObjectInHand(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformSayText(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GGlobal::Global.AddPlayerTextMessage(-1, arguments.GetAtPosition(0)->Text);
	Timer = PLAYER_ACTION_SAY_SECONDS * GGameInfo::Info.NumGameTicksPerSecond();
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateFinishSayText(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Timer--;
	return Timer == 0 ? PLAYER_SUB_STATE_RESULT_FINISHED : PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStateInitiateGiveObjectInHandToCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformGiveObjectInHandToCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GestureSystemPacketData data;
	data.SetCastPosition(MapCoords(HandPoint));
	HandPhysicsInfo& physics = GetPlayer()->GetLeaderInterfaceStatus()->GetHandPhysics();
	LHPoint          target = arguments.GetAtPosition(0)->Thing->GetInteractPos().GetLHPoint();
	float            time = sqrt(target.GetRange(HandPoint) / OBJECT_GRAVITY);
	LHPoint          gravity(0.0f, -OBJECT_GRAVITY, 0.0f);
	physics.ThrowVelocity = (target - HandPoint - gravity * (0.5f * time * time)) * (1.0f / time);
	physics.ThrowAngularVelocity.Set(0.0f, 0.0f, 0.0f);
	physics.HandPos = HandPoint;
	physics.HandAngleX = 0.0f;
	physics.HandAngleY = 0.0f;
	physics.HandAngleZ = 0.0f;
	GetPlayer()->GetLeaderInterfaceStatus()->GetInterface()->ApplyCoordToHandObject(&data);
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateFinishGiveObjectInHandToCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateSetLeash(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformSetLeash(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Creature* creature = dynamic_cast<Creature*>(arguments.GetAtPosition(0)->Thing);
	if (creature != NULL && creature->GetPlayer() != NULL)
	{
		GLeashStatus*            leash = creature->GetPlayer()->GetLeaderInterfaceStatus()->LeashStatus;
		PlayerSubActionArgument* type = arguments.GetAtPosition(1);
		leash->SetType((LEASH_TYPE)type->IntValue, creature->GetPlayer());
	}
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

#ifndef VERSION_BW1W100
int PlayerActionState::fn_00653BE0(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}
#endif

int PlayerActionState::SubStateInitiateAttachLeashToObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Creature* creature = dynamic_cast<Creature*>(arguments.GetAtPosition(0)->Thing);
	if (creature != NULL && creature->GetPlayer() != NULL)
	{
		GLeashStatus* leash = creature->GetPlayer()->GetLeaderInterfaceStatus()->LeashStatus;
		if (leash->GetObjectAttachedTo() != NULL)
		{
			if (leash->GetObjectAttachedTo()->GetTown() != NULL)
			{
				leash->LeashLength = leash->GetObjectAttachedTo()->GetTown()->GetInfluence() * 0.5f;
				leash->HalfLeashLength = leash->GetLeashLength() * 0.5f;
			}
			leash->ObjectAttachedTo = NULL;
			leash->SetOn(creature, false);
		}
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	strcpy(FailureText, "No player for creature so can't attach leash");
	return PLAYER_SUB_STATE_RESULT_FAILURE;
}

int PlayerActionState::SubStatePerformAttachLeashToObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Creature* creature = dynamic_cast<Creature*>(arguments.GetAtPosition(0)->Thing);
	Object*   object = dynamic_cast<Object*>(arguments.GetAtPosition(1)->Thing);
	if (creature != NULL && creature->GetPlayer() != NULL && object != NULL)
	{
		GLeashStatus* leash = creature->GetPlayer()->GetLeaderInterfaceStatus()->LeashStatus;
		leash->SetOnObject(creature, object);
		Timer = PLAYER_ACTION_LEASH_SECONDS * GGameInfo::Info.NumGameTicksPerSecond();
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	strcpy(FailureText, "Invalid params");
	return PLAYER_SUB_STATE_RESULT_FAILURE;
}

int PlayerActionState::SubStateFinishAttachLeashToObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GameThingWithPos* object = arguments.GetAtPosition(1)->Thing;
	KeepHandOverObject(object);
	if (Timer <= 0)
	{
		MapCoords hand(HandPoint);
		if (hand.GetDistance(object->GetInteractPos()) < PLAYER_ACTION_LEASH_ATTACH_DISTANCE)
		{
			return PLAYER_SUB_STATE_RESULT_FINISHED;
		}
	}
	else
	{
		Timer--;
	}
	return PLAYER_SUB_STATE_RESULT_CONTINUE;
}

void PlayerActionState::KeepHandOverObject(GameThingWithPos* object)
{
	GLandscape::ConvertMapCoordToLandscapePoint(object->GetInteractPos(), TargetPoint);
	TargetPoint.y = object->GetInteractPos().GetAltitude() + object->GetHeight();
	LHPoint direction = TargetPoint - HandPoint;
	direction.y = 0.0f;
	float distance = direction.GetNorme();
	direction.Normalize();
	float step = min(distance, HandSpeed / GGameInfo::Info.NumGameTicksPerSecond());
	if (distance > PLAYER_ACTION_LONG_DISTANCE)
	{
		step = PLAYER_ACTION_LONG_STEP;
	}
	else if (distance > PLAYER_ACTION_MEDIUM_DISTANCE)
	{
		step = PLAYER_ACTION_MEDIUM_STEP;
	}
	HandPoint += direction * step;
	HandPoint.y = LH3DIsland::GetAltitude(HandPoint) + object->GetHeight() * PLAYER_ACTION_HAND_HEIGHT_FACTOR;
}

int PlayerActionState::SubStateInitiateSlapCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformSlapCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Creature* creature = dynamic_cast<Creature*>(arguments.GetAtPosition(0)->Thing);
	if (creature != NULL)
	{
		creature->mind->RespondToPlayerFeedback(-1.0f);
	}
	Timer = GGameInfo::Info.NumGameTicksPerSecond() *
	        (PLAYER_ACTION_FEEDBACK_MIN_SECONDS + GAME_FLOAT_RAND(663, PLAYER_ACTION_FEEDBACK_EXTRA_SECONDS));
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateFinishSlapCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	KeepHandOverObject(arguments.GetAtPosition(0)->Thing);
	Timer--;
	return Timer == 0 ? PLAYER_SUB_STATE_RESULT_FINISHED : PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStateInitiateStrokeCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformStrokeCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Creature* creature = dynamic_cast<Creature*>(arguments.GetAtPosition(0)->Thing);
	if (creature != NULL)
	{
		creature->mind->RespondToPlayerFeedback(1.0f);
	}
	Timer = GGameInfo::Info.NumGameTicksPerSecond() *
	        (PLAYER_ACTION_FEEDBACK_MIN_SECONDS + GAME_FLOAT_RAND(696, PLAYER_ACTION_FEEDBACK_EXTRA_SECONDS));
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateFinishStrokeCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	KeepHandOverObject(arguments.GetAtPosition(0)->Thing);
	Timer--;
	return Timer == 0 ? PLAYER_SUB_STATE_RESULT_FINISHED : PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStateInitiateCastSpellAtObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	ComputerPlayer->ConsiderTeachingCreatureSpell((MAGIC_TYPE)arguments.GetAtPosition(1)->IntValue);
	SpellTarget = arguments.GetAtPosition(0)->Thing;
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformCastSpellAtObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Object*           target = dynamic_cast<Object*>(arguments.GetAtPosition(0)->Thing);
	MAGIC_TYPE        magic = (MAGIC_TYPE)arguments.GetAtPosition(1)->IntValue;
	GameThingWithPos* creator = arguments.GetAtPosition(2)->Thing;
	if (GMagicEffectInfo::GetInfo()[magic].PerceivedPlayerDesire != CREATURE_DESIRE_ANGER)
	{
		KeepHandOverObject(arguments.GetAtPosition(0)->Thing);
	}
	MapCoords source(HandPoint);
	Spell*    spell = GScript::CastSpellOnObject(target, magic, source, creator, true, 1.0f,
	                                             GMagicInfo::Infos[magic]->GetTimerWhenComputerPlayerCasting(), 0.0f,
#ifdef VERSION_BW1WCI
	                                          true,
#endif
	                                          LHPoint(0.0f, 0.0f, 0.0f));
	if (spell != NULL)
	{
		ComputerPlayer->AddSpellCast(spell);
		Timer = GMagicEffectInfo::GetInfo()[magic].ComputerCastDuration * GGameInfo::Info.NumGameTicksPerSecond();
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	strcpy(FailureText, "No spell created");
	return PLAYER_SUB_STATE_RESULT_FAILURE;
}

int PlayerActionState::SubStateFinishCastSpellAtObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Timer--;
	if (Timer == 0)
	{
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	KeepHandOverObject(arguments.GetAtPosition(0)->Thing);
	return PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStateInitiateCastSpellAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	ComputerPlayer->ConsiderTeachingCreatureSpell((MAGIC_TYPE)arguments.GetAtPosition(1)->IntValue);
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformCastSpellAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	LHPoint   point = arguments.GetAtPosition(0)->PointValue;
	MapCoords target;
	GLandscape::ConvertLandscapePointToMapCoord(point, target);
	MAGIC_TYPE        magic = (MAGIC_TYPE)arguments.GetAtPosition(1)->IntValue;
	GameThingWithPos* creator = arguments.GetAtPosition(2)->Thing;
	MapCoords         source(HandPoint);
	Spell* spell = GScript::CastSpellAtPos(target, magic, source, creator, true, 1.0f,
	                                       GMagicInfo::Infos[magic]->GetTimerWhenComputerPlayerCasting(), 0.0f,
#ifdef VERSION_BW1WCI
	                                       true,
#endif
	                                       LHPoint(0.0f, 0.0f, 0.0f));
	if (spell != NULL)
	{
		ComputerPlayer->AddSpellCast(spell);
		Timer = GMagicEffectInfo::GetInfo()[magic].ComputerCastDuration * GGameInfo::Info.NumGameTicksPerSecond();
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	strcpy(FailureText, "No spell created");
	return PLAYER_SUB_STATE_RESULT_FAILURE;
}

int PlayerActionState::SubStateFinishCastSpellAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Timer--;
	return Timer == 0 ? PLAYER_SUB_STATE_RESULT_FINISHED : PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStatePerformCastShieldAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	LHPoint   point = arguments.GetAtPosition(0)->PointValue;
	MapCoords target;
	GLandscape::ConvertLandscapePointToMapCoord(point, target);
	MAGIC_TYPE magic = (MAGIC_TYPE)arguments.GetAtPosition(1)->IntValue;
	ComputerPlayer->ConsiderTeachingCreatureSpell(magic);
	float             radius = arguments.GetAtPosition(2)->FloatValue;
	GameThingWithPos* creator = arguments.GetAtPosition(3)->Thing;
	Spell* spell = GScript::CastSpellAtPos(target, magic, Pos, creator, true, radius,
	                                       GMagicInfo::Infos[magic]->GetTimerWhenComputerPlayerCasting(), 0.0f,
#ifdef VERSION_BW1WCI
	                                       true,
#endif
	                                       LHPoint(0.0f, 0.0f, 0.0f));
	if (spell != NULL)
	{
		ComputerPlayer->AddSpellCast(spell);
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	strcpy(FailureText, "No spell created");
	return PLAYER_SUB_STATE_RESULT_FAILURE;
}

int PlayerActionState::SubStatePerformCloseDownCurrentSpell(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateRaiseTotem(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	TotemStatue* totem = dynamic_cast<TotemStatue*>(arguments.GetAtPosition(0)->Thing);
	float        percentage = arguments.GetAtPosition(1)->FloatValue;
	totem->NetworkFriendlyStartLockedSelect(GetPlayer()->GetLeaderInterfaceStatus());
	Town* town = totem->GetTown();
	if (town != NULL)
	{
		town->GetPlayer()->MakeCreatureEmpathiseWithPlayer(CREATURE_DESIRE_TO_IMPRESS, 0.5f, totem->GetInteractPos());
		town->SetWorshipPercentage(percentage);
	}
	else
	{
		totem->SetWorshipPercentage(percentage);
	}
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformRaiseTotem(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateFinishRaiseTotem(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateLowerTotem(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	TotemStatue* totem = dynamic_cast<TotemStatue*>(arguments.GetAtPosition(0)->Thing);
	totem->NetworkFriendlyStartLockedSelect(GetPlayer()->GetLeaderInterfaceStatus());
	Town* town = totem->GetTown();
	if (town != NULL)
	{
		town->SetWorshipPercentage(0.0f);
	}
	else
	{
		totem->SetWorshipPercentage(0.0f);
	}
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformLowerTotem(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateFinishLowerTotem(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateMakeGesture(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	HandPointBeforeGesture = HandPoint;
	MAGIC_TYPE   magic = (MAGIC_TYPE)arguments.GetAtPosition(0)->IntValue;
	GESTURE_TYPE gesture = GetGesture(magic, arguments.GetAtPosition(1)->IntValue);
	GestureProgress = 0.0f;
	LHPoint point;
	GetGesturePoint(gesture, 0.0f, &point);
	HandPoint = point;
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformMakeGesture(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	static float distanceScale = 30.0f;

	MAGIC_TYPE   magic = (MAGIC_TYPE)arguments.GetAtPosition(0)->IntValue;
	GESTURE_TYPE gesture = GetGesture(magic, arguments.GetAtPosition(1)->IntValue);
	GestureProgress += 1.0f / (AnimatedGestures::RelativeTotalDistance(gesture) * distanceScale);
	GestureProgress = min(GestureProgress, 1.0f);
	if (GestureProgress >= 1.0f)
	{
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	LHPoint point;
	GetGesturePoint(gesture, GestureProgress, &point);
	HandPoint = point;
	return PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStateFinishMakeGesture(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	HandPoint = HandPointBeforeGesture;
	MAGIC_TYPE   magic = (MAGIC_TYPE)arguments.GetAtPosition(0)->IntValue;
	GESTURE_TYPE gesture = GetGesture(magic, arguments.GetAtPosition(1)->IntValue);
	UR_GesturingRecognised::FakeGestureOnLandscape(gesture, HandPoint, PLAYER_ACTION_GESTURE_SCALE,
	                                               GetPlayer()->GetLeaderInterfaceStatus());
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateWait(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Timer = arguments.GetAtPosition(0)->FloatValue * GGameInfo::Info.NumGameTicksPerSecond();
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformWait(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Timer--;
	return Timer == 0 ? PLAYER_SUB_STATE_RESULT_FINISHED : PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStateInitiateDropObjectOnObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformDropObjectOnObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	GestureSystemPacketData data;
	data.SetCastPosition(MapCoords(HandPoint));
	Object* object = dynamic_cast<Object*>(arguments.GetAtPosition(0)->Thing);
	GetPlayer()->GetLeaderInterfaceStatus()->GetInterface()->ApplyInterfaceObjectToHandObject(object, &data);
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateFinishDropObjectOnObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateForceCreatureToPerformAction(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Creature*         creature = dynamic_cast<Creature*>(arguments.GetAtPosition(0)->Thing);
	CREATURE_ACTION   action = (CREATURE_ACTION)arguments.GetAtPosition(1)->IntValue;
	GameThingWithPos* target = arguments.GetAtPosition(2)->Thing;
	CreatureBelief*   belief = creature->mind->AddBeliefAboutObject(creature, target);
	if (creature->mind->desires.CheatDominantDesire != INVALID_CREATURE_DESIRE)
	{
		creature->mind->desires.UnsuppressAllDesires();
	}
	creature->mind->desires.CheatDominantDesire = INVALID_CREATURE_DESIRE;
	CreatureBelief* activity = creature->mind->creature.Get()->AddBeliefAboutAssociatedObject(belief);
	creature->ForceActivityAndForceAction(CREATURE_DESIRE_TO_OBEY_PLAYER, activity, action, belief, NULL, true, true);
	if (creature->mind->agenda.CurrentPlan.IsValid())
	{
		creature->mind->agenda.CommandState.Commanded = true;
		creature->mind->agenda.CommandState.ForcedByPlayerAction = true;
	}
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformForceCreatureToPerformAction(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Creature* creature = dynamic_cast<Creature*>(arguments.GetAtPosition(0)->Thing);
	if (creature != NULL)
	{
		KeepHandOverObject(creature);
		if (creature->mind->agenda.CommandState.Commanded)
		{
			return PLAYER_SUB_STATE_RESULT_CONTINUE;
		}
	}
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateFinishForceCreatureToPerformAction(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateForceCreatureDominantDesire(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Creature*        creature = dynamic_cast<Creature*>(arguments.GetAtPosition(0)->Thing);
	CREATURE_DESIRES desire = (CREATURE_DESIRES)arguments.GetAtPosition(1)->IntValue;
	float            seconds = arguments.GetAtPosition(2)->FloatValue;
	creature->FinishActionUnsuccessfully("computer playing forcing dominant desire", true, true);
	creature->mind->SetCheatDominantDesire(desire, seconds, false);
	Timer = 0;
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformForceCreatureDominantDesire(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateWaitForObjectToBeNear(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Timer = 0;
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformWaitForObjectToBeNear(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Timer++;
	int timeout = PLAYER_ACTION_WAIT_SECONDS * GGameInfo::Info.NumGameTicksPerSecond();
	if (Timer > timeout)
	{
		strcpy(FailureText, "Waited too long");
		return PLAYER_SUB_STATE_RESULT_FAILURE;
	}
	LHPoint point;
	point.Set(arguments.GetAtPosition(0)->Thing->GetInteractPos().ConvertToLHPoint());
	LHPoint offset = point - arguments.GetAtPosition(1)->PointValue;
	float   distance = offset.GetNorme();
	float   range = arguments.GetAtPosition(1)->FloatValue;
	return distance < range ? PLAYER_SUB_STATE_RESULT_FINISHED : PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStatePerformWaitForSpellToWearOff(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Creature* creature = dynamic_cast<Creature*>(arguments.GetAtPosition(0)->Thing);
	if (creature != NULL && creature->ReceiveSpell->IsAnySpellActive())
	{
		return PLAYER_SUB_STATE_RESULT_CONTINUE;
	}
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStatePerformCreateFoodFromContainer(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return SupportSubStatePerformCreateResourceFromContainer(arguments, RESOURCE_TYPE_FOOD);
}

int PlayerActionState::SubStatePerformCreateWoodFromContainer(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return SupportSubStatePerformCreateResourceFromContainer(arguments, RESOURCE_TYPE_WOOD);
}

int PlayerActionState::SupportSubStatePerformCreateResourceFromContainer(
	LHLinkedList<PlayerSubActionArgument*>& arguments, RESOURCE_TYPE type)
{
	Object* pot = GetPlayer()->GetLeaderInterfaceStatus()->GetFirstObjectInCurrentHand();
	if (pot == NULL || !pot->IsPot() || pot->GetResourceType() != type)
	{
		pot = NULL;
	}
	if (!GetPlayer()->GetLeaderInterfaceStatus()->IsSpaceInHands() && pot == NULL)
	{
		return PLAYER_SUB_STATE_RESULT_CONTINUE;
	}

	GameThingWithPos* container = arguments.GetAtPosition(0)->Thing;
	GPotInfo*         info = &GPotInfo::GetInfo()[type == RESOURCE_TYPE_WOOD ? POT_INFO_HAND_WOOD : POT_INFO_HAND_FOOD];
	long              amount = arguments.GetAtPosition(1)->IntValue;
	if (pot != NULL)
	{
		amount -= pot->GetResource(type);
	}
	amount = min(amount, (long)container->GetResource(type));
	if (amount > 0)
	{
		container->RemoveResource(type, amount, NULL, NULL);
		if (pot == NULL)
		{
			pot = Pot::Create(container->GetInteractPos(), info, amount, NULL, container->GetTown(), false, 0.0f, 1.0f,
			                  false);
			GetPlayer()->GetLeaderInterfaceStatus()->PlaceObjectInMagicHand(pot);
		}
		else
		{
			pot->AddResource(type, amount, NULL, false, NULL, 0);
		}
	}
	if (pot != NULL)
	{
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	strcpy(FailureText, "Failed to create food from container");
	return PLAYER_SUB_STATE_RESULT_FAILURE;
}

int PlayerActionState::SubStatePerformSetCreatureSpeedForJourney(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Creature* creature = arguments.GetAtPosition(0)->Thing->CastCreature();
	if (creature != NULL)
	{
		LHPoint origin = creature->GetInteractPos().GetLHPoint();
		LHPoint destination = arguments.GetAtPosition(1)->PointValue;
		LHPoint offset = destination - origin;
		if (offset.GetNorme() > PLAYER_ACTION_LONG_JOURNEY)
		{
			creature->GetCreature3D()->SetRequiredSpeed(creature->GetInfo()->RunSpeed *
			                                            PLAYER_ACTION_JOURNEY_SPEED_SCALE);
		}
		else
		{
			GAME_FLOAT_RAND(1234, PLAYER_ACTION_JOURNEY_SPEED_VARIATION);
			creature->GetCreature3D()->SetRequiredSpeed(
				(creature->GetInfo()->WalkSpeed + creature->GetInfo()->RunSpeed) * 0.5f);
		}
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	strcpy(FailureText, "No creature");
	return PLAYER_SUB_STATE_RESULT_FAILURE;
}

int PlayerActionState::SubStateInitiateMakeWorshippersChantForSpell(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	SpellIcon* icon = dynamic_cast<SpellIcon*>(arguments.GetAtPosition(1)->Thing);
	Timer = 0;
	return icon->GetWorshipSite() != NULL ? PLAYER_SUB_STATE_RESULT_FINISHED : PLAYER_SUB_STATE_RESULT_FAILURE;
}

int PlayerActionState::SubStatePerformMakeWorshippersChantForSpell(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	MAGIC_TYPE        magic = (MAGIC_TYPE)arguments.GetAtPosition(0)->IntValue;
	POWER_UP_TYPE     powerUp = GMagicInfo::GetInfo()[magic]->PowerUpType;
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(arguments.GetAtPosition(1)->Thing);
	Timer++;
	if (icon == NULL)
	{
		return PLAYER_SUB_STATE_RESULT_FAILURE;
	}
	GInterfaceStatus* status = GetPlayer()->GetLeaderInterfaceStatus();
	if (icon->IsCharging(NULL))
	{
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	if (icon->ValidForStartCharge(status, powerUp, true))
	{
		icon->StartCharge(status, powerUp, true);
		return PLAYER_SUB_STATE_RESULT_FINISHED;
	}
	if (icon->GetWorshipSite() == NULL ||
	    Timer / GGameInfo::Info.NumGameTicksPerSecond() > PLAYER_ACTION_CHARGE_SECONDS)
	{
		return PLAYER_SUB_STATE_RESULT_FAILURE;
	}
	return PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStateFinishMakeWorshippersChantForSpell(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(arguments.GetAtPosition(1)->Thing);
	if (icon == NULL)
	{
		return PLAYER_SUB_STATE_RESULT_FAILURE;
	}
	if (icon->GetChantNeededForSpellSeed() > 0.0f)
	{
		Timer++;
		if (Timer / GGameInfo::Info.NumGameTicksPerSecond() > PLAYER_ACTION_CHANT_SECONDS)
		{
			return PLAYER_SUB_STATE_RESULT_FAILURE;
		}
		return PLAYER_SUB_STATE_RESULT_CONTINUE;
	}
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

float PlayerActionState::EstimateTimeForPickUp(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_ACTION_ESTIMATE_TIME_VERY_SHORT;
}

float PlayerActionState::EstimateTimeForMoveToPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	LHPoint target = arguments.GetAtPosition(0)->PointValue;
	float   distance = HandPoint.GetRange(target);
	return distance / HandSpeed;
}

float PlayerActionState::EstimateTimeForMoveToObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	LHPoint target;
	GLandscape::ConvertMapCoordToLandscapePoint(arguments.GetAtPosition(0)->Thing->GetInteractPos(), target);
	LHPoint offset = HandPoint - target;
	float   distance = offset.GetNorme();
	return distance / HandSpeed;
}

float PlayerActionState::EstimateTimeForMoveToCreatureHead(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return EstimateTimeForMoveToObject(arguments);
}

float PlayerActionState::EstimateTimeForMoveNearPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	LHPoint target = arguments.GetAtPosition(0)->PointValue;
	float   distance = HandPoint.GetRange(target) - MaxHandDistance;
	if (distance < 0.0f)
	{
		distance = 0.0f;
	}
	return distance / HandSpeed;
}

float PlayerActionState::EstimateTimeForMoveNearObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	LHPoint target;
	GLandscape::ConvertMapCoordToLandscapePoint(arguments.GetAtPosition(0)->Thing->GetInteractPos(), target);
	LHPoint offset = HandPoint - target;
	float   distance = offset.GetNorme() - MaxHandDistance;
	return distance / HandSpeed;
}

float PlayerActionState::EstimateTimeForThrowObjectAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_ACTION_ESTIMATE_TIME_VERY_SHORT;
}

float PlayerActionState::EstimateTimeGiveObjectToCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_ACTION_ESTIMATE_TIME_VERY_SHORT;
}

float PlayerActionState::EstimateTimeForWait(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return arguments.GetAtPosition(0)->FloatValue;
}

float PlayerActionState::EstimateTimeForGesture(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_ACTION_ESTIMATE_TIME_FOR_GESTURE;
}

float PlayerActionState::EstimateTimeVeryShort(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_ACTION_ESTIMATE_TIME_VERY_SHORT;
}
