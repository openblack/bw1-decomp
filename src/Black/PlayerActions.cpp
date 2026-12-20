#include "PlayerSubStateTableEntry.h"
#include "PlayerComputer.h"

int PlayerActionState::SubStateFinishPickUpObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateMoveHandToPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	TargetPoint = arguments.GetAtPosition(0)->PointValue;
	return PLAYER_SUB_STATE_RESULT_FINISHED;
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

int PlayerActionState::SubStateFinishMoveHandToObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateFinishMoveHandToCreatureHead(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateFinishMoveHandNearPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateFinishMoveHandNearObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateThrowObjectInHandAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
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

int PlayerActionState::SubStateFinishDropObjectInHand(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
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

int PlayerActionState::SubStateFinishGiveObjectInHandToCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateSetLeash(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateSlapCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateInitiateStrokeCreature(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateFinishCastSpellAtPos(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	Timer--;
	return Timer == 0 ? PLAYER_SUB_STATE_RESULT_FINISHED : PLAYER_SUB_STATE_RESULT_CONTINUE;
}

int PlayerActionState::SubStatePerformCloseDownCurrentSpell(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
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

int PlayerActionState::SubStatePerformLowerTotem(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateFinishLowerTotem(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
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

int PlayerActionState::SubStateFinishDropObjectOnObject(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_SUB_STATE_RESULT_FINISHED;
}

int PlayerActionState::SubStateFinishForceCreatureToPerformAction(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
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

int PlayerActionState::SubStatePerformCreateFoodFromContainer(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return SupportSubStatePerformCreateResourceFromContainer(arguments, RESOURCE_TYPE_FOOD);
}

int PlayerActionState::SubStatePerformCreateWoodFromContainer(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return SupportSubStatePerformCreateResourceFromContainer(arguments, RESOURCE_TYPE_WOOD);
}

float PlayerActionState::EstimateTimeForPickUp(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return PLAYER_ACTION_ESTIMATE_TIME_VERY_SHORT;
}

float PlayerActionState::EstimateTimeForMoveToCreatureHead(LHLinkedList<PlayerSubActionArgument*>& arguments)
{
	return EstimateTimeForMoveToObject(arguments);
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
