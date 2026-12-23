#include "GameTimeConstants.h"
#include "GestureConstants.h"
#include "InterfaceStatus.h"
#include "LeashStatus.h"

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW, Atan2Positive */

#include "Citadel.h"          /* For class Citadel */
#include "ControlHand.h"      /* For class CHand */
#include "Game.h"             /* For class GGame */
#include "GameInfo.h"         /* For class GGameInfo */
#include "GameOSFile.h"       /* For class GameOSFile */
#include "GestureSystem.h"    /* For class GestureSystem */
#include "Influence.h"        /* For class Influence */
#include "Interface.h"        /* For class GInterface */
#include "Landscape.h"        /* For class GLandscape */
#include "Object.h"           /* For class Object */
#include "PSysProcessInfo.h"  /* For struct PSysProcessInfo */
#include "PhysicsObject.h"    /* For class PhysicsObject */
#include "Player.h"           /* For class GPlayer */
#include "Reaction.h"         /* For class Reaction */
#include "SoundGuidance.h"    /* For class GGuidance */
#include "Spell.h"            /* For class Spell */
#include "SpellSeed.h"        /* For class SpellSeed */
#include "VirtualInfluence.h" /* For class GVirtualInfluence */

GInterfaceStatus::GInterfaceStatus()
{
	LeashStatus = NULL;
	SetToZero(NULL);
	LeashStatus = NEW(37) GLeashStatus;
	LeashStatus->InterfaceStatus = this;
	guidance = NEW(39) GGuidance;
	influence = NULL;
}

const char* GInterfaceStatus::GetText()
{
	return "Interface Status";
}

uint32_t GInterfaceStatus::GetSaveType()
{
	return GAME_THING_TYPE_GPLAYER_INTERFACE_STATUS;
}

char* GInterfaceStatus::GetDebugText()
{
	return "InterfaceStatus:";
}

GInterfaceStatus::~GInterfaceStatus()
{
	if (guidance)
		delete guidance;
	if (influence)
		delete influence;
}

void GInterfaceStatus::SetToZero(GInterface* iface)
{
	HandHoldingSomething = 0;
	ObjectInteract = NULL;
	MultiPickupTicks = 0;
	UnlockValue = 0;
	field_0x94 = LHCoord(0, 0);
	CameraTurns = 0;
	NewHandPos = ReportedHandPos = HandMoveStart = HandVelocity = HandMoveDelta = LHPoint(0.0f, 0.0f, 0.0f);
	HandSideSpeed = HandTurnRate = HandDirection = HandSpeed = 0.0f;
	HandMoveTime = HandMoveDuration = 0;
	LastSpellGained = SPELL_SEED_TYPE_NONE;
	LastSpellGainedTurn = 0;
	if (LeashStatus)
	{
		LeashStatus->SetToZero();
		LeashStatus->InterfaceStatus = this;
	}
	LastPickedUpObject = LastDroppedObject = NULL;
	MultiPickupPlayer = NULL;
	this->iface = iface;
}

void GInterfaceStatus::ToBeDeleted(bool32_t delete_now)
{
	Reaction::RemoveAllReactionsInitiatedByObject(this);
	if (LeashStatus)
	{
		LeashStatus->ToBeDeleted(false);
		LeashStatus = NULL;
	}
	GameThingWithPos::ToBeDeleted(delete_now);
	iface = NULL;
}

void GInterfaceStatus::SetCameraAndHandToPointToCitadel()
{
	Citadel* citadel = GGame::g_game->GetPlayer(player_number)->GetCitadel();
	if (citadel)
	{
		GLandscape::ConvertMapCoordToLandscapePoint(citadel->Pos, CameraFoc);
		CameraPos = CameraFoc + LHPoint(0.0f, 20.0f, 20.0f);
		ReportedHandPos = CameraFoc;
		HandMoveStart = CameraFoc;
	}
}

void GInterfaceStatus::SetPlayerNumber(uint8_t number)
{
	player_number = number;
}

GPlayer* GInterfaceStatus::GetPlayer()
{
	return GGame::g_game->GetPlayer(player_number);
}

bool32_t GInterfaceStatus::IsMyInterfaceStatus()
{
	return GGame::g_game->MyInterface()->status == this;
}

void GInterfaceStatus::ProcessHandInfo()
{
	LHPoint oldDelta = HandMoveDelta;
	HandMoveDelta = NewHandPos - ReportedHandPos;
	HandMoveAccumulated += HandMoveDelta;
	if (HandMoveAccumulated.GetNorme() < 1.0f)
	{
		CameraTurns++;
	}
	else
	{
		CameraTurns = 0;
		HandMoveAccumulated.SetNull();
	}
	float   scale = HAND_INFO_VELOCITY_SCALE / GGameInfo::Info.MillisecondsPerGameTurn;
	LHPoint velocity = HandMoveDelta * scale;
	HandVelocity += (velocity - HandVelocity) * HAND_INFO_SMOOTHING;
	LHPoint side(oldDelta.z, 0.0f, -oldDelta.x);
	float   sideSpeed = 0.0f;
	if (side.Normalise() != 0.0f)
		sideSpeed = HandMoveDelta * side;
	HandSideSpeed += (sideSpeed * scale * scale - HandSideSpeed) * HAND_INFO_SMOOTHING;
	HandSpeed = HandVelocity.GetNorme();
	HandDirection = Atan2Positive(HandVelocity.x, HandVelocity.z);
	if (HandSpeed > 0.0001f)
		HandTurnRate = -HandSideSpeed / HandSpeed;
	else
		HandTurnRate = 0.0f;
	ReportedHandPos = NewHandPos;
}

void GInterface::UpdateStatusInfo(const MapCoords& coords, const LHPoint& hand_pos, const LHPoint& camera_pos,
                                  const LHPoint& camera_focus, unsigned char sequence)
{
	status->UpdateInfo(coords, hand_pos, camera_pos, camera_focus, sequence);
}

void GInterface::UpdateStatusInfo(const MapCoords& coords, const LHPoint& hand_pos)
{
	status->UpdateHandInfo(coords, hand_pos);
}

void GInterface::UpdateStatusInfo(const LHPoint& camera_pos, const LHPoint& camera_focus)
{
	status->UpdateCameraInfo(camera_pos, camera_focus);
}

void GInterfaceStatus::UpdateInfo(const MapCoords& coords, const LHPoint& hand_pos, const LHPoint& camera_pos,
                                  const LHPoint& camera_focus, unsigned char sequence)
{
	NewHandPos = hand_pos;
	Pos = coords;
	CameraPos = camera_pos;
	CameraFoc = camera_focus;
	Sequence = sequence;
	HandMoveDuration = HandMoveTime;
	HandMoveTime = 0;
	HandMoveStart = ReportedHandPos;
}

void GInterfaceStatus::UpdateHandInfo(const MapCoords& coords, const LHPoint& hand_pos)
{
	NewHandPos = hand_pos;
	Pos = coords;
	HandMoveDuration = HandMoveTime;
	HandMoveTime = 0;
	HandMoveStart = ReportedHandPos;
}

void GInterfaceStatus::UpdateCameraInfo(const LHPoint& camera_pos, const LHPoint& camera_focus)
{
	CameraPos = camera_pos;
	CameraFoc = camera_focus;
}

void GInterfaceStatus::SetObjectInteract(Object* object)
{
	ObjectInteract = object;
	MultiPickupTicks = 0;
}

Object* GInterfaceStatus::GetFirstObjectInCurrentHand()
{
	GMagicHand* hand = GetCurrentHand();
	if (hand && hand->HasObjectInHand > 0)
		return hand->GetObjectFromHand();
	return NULL;
}

bool32_t GInterfaceStatus::CleanupHand(GMagicHand* hand)
{
	if (hand && !hand->HasObjectInHand && hand == GetCurrentHand())
	{
		HandHoldingSomething--;
		if (GetCurrentHand())
			CleanupHand(GetCurrentHand());
	}
	return true;
}

Object* GInterfaceStatus::RemoveFromCurrentHand()
{
	GMagicHand* hand = GetCurrentHand();
	if (!hand)
		return NULL;
	if (!(hand->HasObjectInHand > 0))
		return NULL;
	Object* object = hand->RemoveFromHand(this);
	if (object && GGame::g_game->MyInterface()->status == this)
		GGame::g_game->gesture_system->Reset();
	CleanupHand(hand);
	GInterfaceStatus* lastDropper = object->GetInterfaceStatusWhoLastDroppedMe();
	if (lastDropper)
		lastDropper->LastDroppedObject = NULL;
	LastDroppedObject = object;
	if (object)
		object->ConsiderCreatureMimickingWhenObjectLands();
	return object;
}

bool32_t GInterfaceStatus::AddToNewHand(Object* object)
{
	if (HandHoldingSomething < MAX_MAGIC_HANDS)
	{
		HandHoldingSomething++;
		GMagicHand* hand = GetCurrentHand();
		if (!hand)
		{
			HandHoldingSomething--;
			return false;
		}
		return hand->AddToHand(object, this);
	}
	return false;
}

bool32_t GInterfaceStatus::IsSpaceInHands()
{
	GMagicHand* hand = GetCurrentHand();
	if (HandHoldingSomething >= MAX_MAGIC_HANDS)
		return hand->HasObjectInHand != 1;
	return true;
}

bool32_t GInterfaceStatus::AddToCurrentHandArray(Object* object)
{
	if (object->IsFlying())
	{
		Object* removed = PhysicsObject::RemoveObject(object, false, false);
		Reaction::RemoveAllReactionsOfTypeInitiatedByObject(object, REACTION_REACT_TO_FLYING_OBJECT);
		if (removed)
		{
			object = removed;
			if (object->IsAvailable() != true)
				return false;
		}
		else
		{
			return false;
		}
	}
	else if (object->IsObjectInMap())
	{
		object->RemoveMapObject();
	}
	Reaction::DisableReactionsWhenInitiatorInHand(object);
	if (!(GetCurrentHand() && GetCurrentHand()->AddToHand(object, this) == true) && AddToNewHand(object) != true)
		return false;
	GInterfaceStatus* lastPicker = object->GetInterfaceStatusWhoLastPickedMeUp();
	if (lastPicker)
		lastPicker->LastPickedUpObject = NULL;
	LastPickedUpObject = object;
	MultiPickupPlayer = object->Pos.CalculateMostInfluentialPlayer();
	if (GGame::g_game->MyInterfaceStatus() == this)
		GGame::g_game->gesture_system->Reset();
	if (GGame::g_game->MyInterfaceStatus() == this)
		GGame::g_game->MyInterface()->GetRenderHand()->SetHeldObject(object);
	return true;
}

bool32_t GInterfaceStatus::RemoveFromHands(Object* object)
{
	GMagicHand* hand = GetCurrentHand();
	if (hand)
	{
		for (int i = 0; i < HandHoldingSomething; i++)
		{
			hand = &magic_hand[i];
			if (hand->RemoveFromHand(object, this) == true)
			{
				CleanupHand(hand);
				return true;
			}
		}
	}
	return false;
}

void GInterfaceStatus::Process()
{
	ProcessHandInfo();
	influence->Process();
	if (this == GGame::g_game->MyInterface()->status)
		guidance->ProcessHeartBeatSFX();
	if (ObjectInteract)
	{
		MultiPickupTicks++;
		bool32_t canInteract = false;
		if (ObjectInteract->IsAvailable() == true)
		{
			canInteract = true;
			if (!ObjectInteract->IsCreature())
			{
				GPlayer*  player = GetPlayer();
				MapCoords coords(GetHandPos());
				canInteract =
					Influence::CalculatePlayerInfluence(coords, player, 0, INFL_CALC_TYPE_DEFAULT, true) > 0.0f;
			}
			if (canInteract && ObjectInteract->ProcessInInteract(this) != true)
			{
				canInteract = false;
			}
		}
		if (!canInteract)
		{
			ObjectInteract = NULL;
			MultiPickupTicks = 0;
			if (GGame::g_game->MyInterface()->status == this)
				GGame::g_game->MyInterface()->InterfaceActionForceToNormal();
		}
	}
	if (LastPickedUpObject && LastPickedUpObject->IsAvailable() != true)
		LastPickedUpObject = NULL;
	if (LastDroppedObject && LastDroppedObject->IsAvailable() != true)
		LastDroppedObject = NULL;
	ValidateHands();
	LeashStatus->Validate();
	ProcessHands();
}

void GInterfaceStatus::DebugText(int y) {}

void GInterfaceStatus::ValidateHands()
{
	bool32_t changed = false;
	for (uint32_t i = 0; i < HandHoldingSomething; i++)
		changed |= magic_hand[i].Validate(this);
	if (changed)
	{
		TidyHands();
		if (this == GGame::g_game->MyInterface()->status && GGame::g_game->MyInterface()->GetRenderHand()->HeldObject)
			GGame::g_game->MyInterface()->GetRenderHand()->ThrowObject();
	}
}

void GInterfaceStatus::ProcessHands()
{
	bool32_t changed = false;
	for (uint32_t i = 0; i < HandHoldingSomething; i++)
		changed |= magic_hand[i].Process(this);
	if (changed)
		TidyHands();
}

void GInterfaceStatus::TidyHands()
{
	for (int i = 0; i < HandHoldingSomething; i++)
	{
		if (!magic_hand[i].HasObjectInHand)
		{
			HandHoldingSomething--;
			if (i < HandHoldingSomething)
			{
				magic_hand[i] = magic_hand[i + 1];
				TidyHands();
				return;
			}
		}
	}
}

bool GInterfaceStatus::NeedsContinualPackets()
{
	GetSpellSeedInMagicHand();
	if (Spell::SpellsNeedContinualPackets(this))
		return true;
	return false;
}

SpellSeed* GInterfaceStatus::GetSpellSeedInMagicHand()
{
	if (ObjectHeldInHand())
	{
		Object* object = GetFirstObjectInCurrentHand();
		if (object->info->type == OBJECT_TYPE_MAGIC || object->info->type == OBJECT_TYPE_MAGIC_LIVING ||
		    object->IsSpellSeed() != NULL)
			return (SpellSeed*)GetFirstObjectInCurrentHand();
	}
	return NULL;
}

void GInterfaceStatus::PlaceObjectInMagicHand(Object* object)
{
	GetInterface()->PlaceObjectInMagicHand(object);
}

bool32_t GInterfaceStatus::IsHandReadyForObject()
{
	return IsSpaceInHands() && !(Flags & GAME_THING_WITH_POS_FLAG_LOCKED_SELECT);
}

GInterface* GInterfaceStatus::GetInterface()
{
	return iface;
}

void GInterfaceStatus::SetInterface(GInterface* iface)
{
	this->iface = iface;
}

MapCoords GInterfaceStatus::GetHandMapCoords()
{
	return MapCoords(ReportedHandPos);
}

void GInterfaceStatus::UpdateSpellInfo(Spell* spell, PSysProcessInfo* info)
{
	info->GesturePosition = GetHandPos();
	GLandscape::ConvertMapCoordToLandscapePoint(GetHandCollide(), info->InterfacePosition);
	info->CameraForwardUnitVector = GetCameraFocus() - GetCameraPos();
	info->CameraForwardUnitVector.SetLength(1.0f);
	info->HandVelocity = *GetHandVelocity();
}

void GInterfaceStatus::SetLastSpellGained(SPELL_SEED_TYPE type)
{
	LastSpellGained = type;
	LastSpellGainedTurn = GGame::g_game->GetGameTurn();
}

SPELL_SEED_TYPE GInterfaceStatus::GetLastSpellGained()
{
	return LastSpellGained;
}

bool32_t GInterfaceStatus::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		uint32_t version = INTERFACE_STATUS_SAVE_VERSION;
		file.WriteIt(version);
		file.WriteIt(player_number);
		file.WriteIt(MultiPickupTicks);
		file.WriteIt(HandPhysics);
		magic_hand[0].Save(file);
		file.WriteIt(HandHoldingSomething);
		file.WriteIt(field_0x94);
		file.WriteIt(UnlockValue);
		file.WriteIt(CameraTurns);
		file.WriteIt(NewHandPos);
		file.WriteIt(CameraPos);
		file.WriteIt(CameraFoc);
		file.WriteIt(ReportedHandPos);
		file.WriteIt(HandMoveDelta);
		file.WriteIt(HandSpeed);
		file.WriteIt(HandDirection);
		file.WriteIt(HandTurnRate);
		file.WriteIt(HandVelocity);
		file.WriteIt(HandSideSpeed);
		file.WriteIt(Sequence);
		file.WritePtr(iface);
		file.WritePtr(LeashStatus);
		file.WriteIt(LastSpellGained);
		file.WriteIt(LastSpellGainedTurn);
		return true;
	}
	return false;
}

bool32_t GInterfaceStatus::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		uint32_t version;
		file.ReadIt(version);
		file.ReadIt(player_number);
		file.ReadIt(MultiPickupTicks);
		file.ReadIt(HandPhysics);
		magic_hand[0].Load(file);
		file.ReadIt(HandHoldingSomething);
		file.ReadIt(field_0x94);
		file.ReadIt(UnlockValue);
		file.ReadIt(CameraTurns);
		file.ReadIt(NewHandPos);
		file.ReadIt(CameraPos);
		file.ReadIt(CameraFoc);
		file.ReadIt(ReportedHandPos);
		file.ReadIt(HandMoveDelta);
		file.ReadIt(HandSpeed);
		file.ReadIt(HandDirection);
		file.ReadIt(HandTurnRate);
		file.ReadIt(HandVelocity);
		file.ReadIt(HandSideSpeed);
		file.ReadIt(Sequence);
		file.ReadPtr((GameThing**)&iface);
		file.ReadPtr((GameThing**)&LeashStatus);
		file.ReadIt(LastSpellGained);
		file.ReadIt(LastSpellGainedTurn);
		return true;
	}
	return false;
}

void GInterfaceStatus::SaveExtraData(GameOSFile& file)
{
	uint32_t playerNumber = GetPlayer()->GetPlayerNumber();
	file.WriteIt(playerNumber);
}

void GInterfaceStatus::ResolveLoad()
{
	guidance->Init(*this);
}

void GInterfaceStatus::Init(uint8_t player_number, GInterface* iface)
{
	SetToZero(iface);
	SetPlayerNumber(player_number);
	if (LeashStatus)
		LeashStatus->player_number = player_number;
	guidance->Init(*this);
	if (!influence)
		influence = NEW(869) GVirtualInfluence(this);
}

void GInterfaceStatus::UnInit()
{
	guidance->Close();
	if (influence)
		delete influence;
	influence = NULL;
}

uint32_t GLeashStatus::GetSaveType()
{
	return GAME_THING_TYPE_GLEASH_STATUS;
}
