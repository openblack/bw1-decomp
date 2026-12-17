#include <float.h> /* For FLT_MAX */

const float DanceTownMaxDistance = FLT_MAX;
const float MinDanceSpeed = 0.0f;
const float MaxDanceSpeed = 4.0f;

#include "DanceInfo.h" /* For class GDanceInfo */
#include "GameTimeConstants.h"
#include "CreatureAttitudeConstants.h"
#include "Dance.h"
#include "DanceGroup.h"
#include "DanceShape.h" /* For DanceShapePoints */

#include "ColourConstants.h"    /* For White */
#include "LandscapeConstants.h" /* For LandscapeExtent */
#include "FootpathLink.h"
#include "DanceLight.h"   /* For class DanceLight */
#include "Game.h"         /* For class GGame */
#include "GameOSFile.h"   /* For class GameOSFile */
#include "GameInfo.h"     /* For class GGameInfo */
#include "Landscape.h"    /* For class GLandscape */
#include "Living.h"       /* For class Living */
#include "VillagerInfo.h" /* For class GVillagerInfo */
#include "Villager.h"     /* For class Villager */
#include "WorshipSite.h"  /* For class WorshipSite */
#include "Fixed.h"        /* For class Fixed */
#include "Footpath.h"     /* For class GFootpath */
#include "Rand.h"         /* For GAME_RAND */
#include "StoragePit.h"   /* For class StoragePit */
#include "Town.h"         /* For class Town */

#include <string.h> /* For strcpy */
#include <Black/Creature.h>
#include <Black/Interface.h>
#include <Black/InterfaceStatus.h>

// How close the hand has to be to a dance for the dance camera to start waiting for it, and for how many seconds.
#define DANCE_CAMERA_NEAR_DISTANCE_SQUARED 100.0f
#define DANCE_CAMERA_NEAR_SECONDS          10.0f

#define MAP_COORDS_HALF_CELL 0x8000

extern const char DanceGroupActionNames[][64] = {
	"SetShape",                    //
	"SetPos",                      //
	"SetSize",                     //
	"SetAction",                   //
	"AddPath",                     //
	"RemovePath",                  //
	"Proportion",                  //
	"ChangeGroup",                 //
	"WaitForSignal",               //
	"SetState",                    //
	"SetStateOfProportion",        //
	"SetAngle",                    //
	"ShowGroup",                   //
	"HideGroup",                   //
	"SetPath",                     //
	"SetLivingType",               //
	"SetVillagerType",             //
	"OffsetAngle",                 //
	"SetCamera",                   //
	"SetCameraTravelTime",         //
	"SetLightOnOrOff",             //
	"AttachLightToGroup",          //
	"SetLightBitmap",              //
	"SetLightSynchronisationOnOrOff", //
	"StandStill",                  //
	"RotateDancers",               //
	"LookAt",                      //
	"SpinAround",                  //
	"RandomDance",                 //
	"Pray",                        //
	"Funky",                       //
	"FaceIn",                      //
	"FaceOut",                     //
	"RotateShape",                 //
	"PlayAnim",                    //
	"ChangeSize",                  //
	"MoveToPos",                   //
	"FaceDirection",               //
	"Impressed",                   //
	"Sad",                         //
	"Happy",                       //
	"LookingForSomething",         //
	"Sex",                         //
	"Mourning",                    //
	"Talk",                        //
	"TalkAndPoint",                //
	"WorshipCreature",             //
	"DanceX",                      //
	"DanceXPartner",               //
	"FemaleA",                     //
	"FemaleB",                     //
	"FemaleC",                     //
	"MaleA",                       //
	"MaleB",                     //
	"MaleC",                       //
	"CreatureFaceIn",              //
	"CreatureFaceOut",             //
	"CreatureFaceDirection",       //
	"CreatureDance",               //
	"CreatureIndividual",          //
	"CreatureStatic",              //
	"CreatureLookAt",              //
	"CreatureFacial",              //
	"CreatureGesture",             //
	"CreaturePoint",               //
	"",                            //
	"",                            //
};




GBaseInfo* GDanceInfo::GetBaseInfo(uint32_t& num_infos)
{
	num_infos = DANCE_INFO_LAST;
	return Infos;
}

GDanceInfo GDanceInfo::Infos[DANCE_INFO_LAST];









// BW1W120 0050b6a0 BW1M119 012ad5a0
Dance::Dance(const MapCoords& pos, const GDanceInfo* info, const GameThingWithPos* target, uint32_t duration,
             bool32_t follow_target, Town* town)
{
	Initialise(info->FileName, (DANCE_INFO)(info - GDanceInfo::Infos), pos, (GameThingWithPos*)target, duration,
	           follow_target, town);
}

void Dance::Initialise(const char* file_name, DANCE_INFO type, const MapCoords& pos, GameThingWithPos* target,
                       uint32_t duration, bool32_t follow_target, Town* town)
{
	FootpathLink = NULL;
	UseDanceCamera = false;
	DanceCameraDisabled = false;
	Type = type;
	State = DANCE_STATE_WAITING;
	Target = target;
	DanceGroups.DeleteAll();
	DanceGroup* group = NEW(127) DanceGroup();
	group->Dancer = this;
	group->behaviour = this;
	group->Index = 0;
	DanceGroups.Add(group);
	Pos = pos;
	SetWorshipSpeed(DANCE_DEFAULT_WORSHIP_SPEED);
	GGame::g_game->GameLists.dances.AddToFirst(this);
	Duration = duration;
	WaitingForDancers = false;
	NumDancersExpected = 0;
	strcpy(Label, "begin");
	Unused = 0;
	LoadDance(file_name);
	FollowTarget = follow_target;
	if (type != DANCE_INFO_WORSHIP &&
	    (type <= DANCE_INFO_DANCE_AROUND_OBJECT_DIAMETER_GREATER_20 || type > DANCE_INFO_CITADEL_DANCE_6))
	{
		if (town == NULL)
		{
			town = Pos.GetNearestTown(DanceTownMaxDistance);
			if (town == NULL)
			{
				return;
			}
		}
		StoragePit* pit = town->GetStoragePit();
		if (pit != NULL)
		{
			GFootpath::GenerateRoutesBetween(pit, this);
		}
	}
}

Dance::~Dance() {}

void Dance::ToBeDeleted(int delete_now)
{
	if (GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE)
	{
		return;
	}
	for (LHLinkedNode<DanceGroup*>* node = DanceGroups.GetStart(); node != NULL; node = node->next.Get())
	{
		DanceGroup*            group = node->payload;
		LHLinkedNode<Living*>* next;
		for (LHLinkedNode<Living*>* dancer = group->Dancers.GetStart(); dancer != NULL; dancer = next)
		{
			Living* living = dancer->payload;
			next = dancer->next.Get();
			if (!(living->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
			{
				living->RemoveFromDance(true);
				living->SetStateAfterFinishingDance();
			}
		}
		DanceMembers.RemoveAll();
		group->ToBeDeleted(false);
	}
	DanceGroups.RemoveAll();
	if (Target != NULL)
	{
		Target->RemoveDance();
	}
	GGame::g_game->GameLists.dances.Remove(this);
	GroupBehaviour::ToBeDeleted(false);
}

void Dance::SetState(DANCE_STATE state)
{
	State = state;
	for (int i = 0; i < GROUP_BEHAVIOUR_MAX_LIGHTS; i++)
	{
		if (Lights[i] != NULL)
		{
			delete Lights[i];
			Lights[i] = NULL;
		}
	}
}

void Dance::CleanUpBeforeReset()
{
	Target = NULL;
}

void Dance::StartDance()
{
	State = DANCE_STATE_DANCING;
	StartTurn = GGame::g_game->data.GameTurn;
}

void Dance::ProcessDances()
{
	DanceEditState::UpdateEveryGameTurn();
	FOREACH_LH_LIST_HEAD_SAFE(Dance, dance, GGame::g_game->GameLists.dances)
	{
		dance->Process();
	}
}

// BW1W120 0050bb90 BW1M119 012ac8e0
void Dance::Process()
{
	if (Target != NULL && !Target->IsAvailable())
	{
		if (!IsAvailable())
		{
			return;
		}
		Creature* creature = Target->CastCreature();
		if (creature != NULL)
		{
			creature->dance = NULL;
		}
		Target = NULL;
		ToBeDeleted(false);
		return;
	}
	if (FollowTarget)
	{
		Pos = Target->Pos;
	}
	if (State == DANCE_STATE_WAITING && GDanceInfo::Infos[Type].WaitsForDancers && HasDanceProperlyStarted())
	{
		StartDance();
	}
	else if (Duration > 0 && GGame::g_game->data.GameTurn - StartTurn > Duration)
	{
		State = DANCE_STATE_WAITING;
	}
	if (State == DANCE_STATE_DANCING && NumDancers > 0)
	{
		LHPoint dancePos;
		GLandscape::ConvertMapCoordToLandscapePoint(Pos, dancePos);
		LHPoint handPos = GGame::g_game->MyInterface()->status->ReportedHandPos;
		float   dx = dancePos.x - handPos.x;
		float   dy = dancePos.y - handPos.y;
		float   dz = dancePos.z - handPos.z;
		if (dx * dx + dy * dy + dz * dz < DANCE_CAMERA_NEAR_DISTANCE_SQUARED)
		{
			CameraNearTurns++;
			if (!DanceCameraDisabled &&
			    CameraNearTurns > GGameInfo::Info.ConvertRealWorldSecondsToGameTicks(DANCE_CAMERA_NEAR_SECONDS))
			{
				UseDanceCamera = true;
				GroupBehaviour::Process();
				return;
			}
		}
		else
		{
			CameraNearTurns = 0;
		}
		GroupBehaviour::Process();
	}
}
#ifndef VERSION_BW1W100

bool32_t Dance::AreMostDancersMoving()
{
	uint32_t movingDancers = 0;
	for (LHLinkedNode<DanceGroup*>* group = DanceGroups.GetStart(); group != NULL; group = group->next.Get())
	{
		for (LHLinkedNode<Living*>* dancer = group->payload->Dancers.GetStart(); dancer != NULL;
		     dancer = dancer->next.Get())
		{
			if (dancer->payload->IsMoving())
			{
				movingDancers++;
			}
		}
	}
	float moving = (float)movingDancers;
	float groups = (float)DanceGroups.count;
	return moving / groups > 0.55f;
}
#endif

#ifndef VERSION_BW1W100

float Dance::CalculateAverageFoodDesireByDancers()
{
	float    total = 0.0f;
	uint32_t numDancers = 0;
	for (LHLinkedNode<DanceGroup*>* group = DanceGroups.GetStart(); group != NULL; group = group->next.Get())
	{
		numDancers += group->payload->Dancers.count;
		for (LHLinkedNode<Living*>* dancer = group->payload->Dancers.GetStart(); dancer != NULL;
		     dancer = dancer->next.Get())
		{
			Villager* villager = dynamic_cast<Villager*>(dancer->payload);
			if (villager != NULL)
			{
				total += villager->GetDesireForFood();
			}
		}
	}
	if (numDancers != 0)
	{
		return total / numDancers;
	}
	return 0.0f;
}
#endif


float Dance::CalculateAverageLifeDesiredByDancers()
{
	float    total = 0.0f;
	uint32_t numDancers = 0;
	for (LHLinkedNode<DanceGroup*>* group = DanceGroups.GetStart(); group != NULL; group = group->next.Get())
	{
		numDancers += group->payload->Dancers.count;
		for (LHLinkedNode<Living*>* dancer = group->payload->Dancers.GetStart(); dancer != NULL;
		     dancer = dancer->next.Get())
		{
			total += dancer->payload->CalculateLifeDesire();
		}
	}
	if (numDancers != 0)
	{
		return total / numDancers;
	}
	return 0.0f;
}

float Dance::CalculateFoodNeededByDancers()
{
	float food = 0.0f;
	for (LHLinkedNode<DanceGroup*>* group = DanceGroups.GetStart(); group != NULL; group = group->next.Get())
	{
		for (LHLinkedNode<Living*>* dancer = group->payload->Dancers.GetStart(); dancer != NULL;
		     dancer = dancer->next.Get())
		{
			Villager* villager = dynamic_cast<Villager*>(dancer->payload);
			if (villager != NULL)
			{
				food += (1.0f - villager->food) * ((const GVillagerInfo*)villager->info)->FoodReqiredForDinner;
			}
		}
	}
	return food;
}
#ifndef VERSION_BW1W100

void Dance::CallFunctionOnDancersWithLife(void (Living::*function)(), float life)
{
	for (LHLinkedNode<DanceGroup*>* group = DanceGroups.GetStart(); group != NULL; group = group->next.Get())
	{
		DanceGroup* danceGroup = group->payload;
		while (danceGroup->Dancers.count > 0)
		{
			Living* dancer = danceGroup->Dancers.GetStart()->payload;
			if (1.0 - dancer->GetLife() > 1.0 - life)
			{
				(dancer->*function)();
				dancer->RemoveFromDance(false);
			}
		}
	}
}
#endif

#ifndef VERSION_BW1W100

void Dance::CallFunctionOnDancers(void (Living::*function)())
{
	for (LHLinkedNode<DanceGroup*>* group = DanceGroups.GetStart(); group != NULL; group = group->next.Get())
	{
		DanceGroup* danceGroup = group->payload;
		while (danceGroup->Dancers.count > 0)
		{
			Living* dancer = danceGroup->Dancers.GetStart()->payload;
			(dancer->*function)();
			dancer->RemoveFromDance(false);
		}
	}
}
#endif


void Dance::SetStateOfEveryVillagerDancing(VILLAGER_STATES state)
{
	for (LHLinkedNode<DanceGroup*>* group = DanceGroups.GetStart(); group != NULL; group = group->next.Get())
	{
		LHLinkedNode<Living*>* next;
		for (LHLinkedNode<Living*>* dancer = group->payload->Dancers.GetStart(); dancer != NULL; dancer = next)
		{
			next = dancer->next.Get();
			Villager* villager = dynamic_cast<Villager*>(dancer->payload);
			if (villager != NULL)
			{
				villager->SetTopState(state);
			}
		}
	}
}

void Dance::SetStateOfEveryVillagerDancingToDecideWhatToDo()
{
	for (LHLinkedNode<DanceGroup*>* group = DanceGroups.GetStart(); group != NULL; group = group->next.Get())
	{
		LHLinkedNode<Living*>* next;
		for (LHLinkedNode<Living*>* dancer = group->payload->Dancers.GetStart(); dancer != NULL; dancer = next)
		{
			next = dancer->next.Get();
			Villager* villager = dynamic_cast<Villager*>(dancer->payload);
			if (villager != NULL)
			{
				villager->SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
			}
		}
	}
}
#ifndef VERSION_BW1W100

void Dance::ValidateDancers(WorshipSite* site)
{
	if (site->GetFoodPot() == NULL)
	{
		return;
	}
	for (LHLinkedNode<DanceGroup*>* group = DanceGroups.GetStart(); group != NULL; group = group->next.Get())
	{
		for (LHLinkedNode<Living*>* dancer = group->payload->Dancers.GetStart(); dancer != NULL;
		     dancer = dancer->next.Get())
		{
			Villager* villager = dynamic_cast<Villager*>(dancer->payload);
			if (villager != NULL)
			{
			}
		}
	}
}
#endif

#ifndef VERSION_BW1W100

bool32_t Dance::GetRandomVillagerDancer(Living** dancer)
{
	*dancer = NULL;
	if (NumDancers == 0)
	{
		return false;
	}
	int index = GAME_RAND(521, NumDancers);
	for (LHLinkedNode<DanceGroup*>* group = DanceGroups.GetStart(); group != NULL; group = group->next.Get())
	{
		for (LHLinkedNode<Living*>* node = group->payload->Dancers.GetStart(); node != NULL; node = node->next.Get())
		{
			if (--index < 0 && node->payload->info->type == OBJECT_TYPE_VILLAGER)
			{
				*dancer = node->payload;
				return true;
			}
		}
	}
	return false;
}
#endif

#ifndef VERSION_BW1W100

void Dance::LoadDanceForAllDances(const char* file_name)
{
	FOREACH_LH_LIST_HEAD(Dance, dance, GGame::g_game->GameLists.dances)
	{
		dance->LoadDance(file_name);
	}
}
#endif


int Dance::Get3DSoundPos(LHPoint* pos)
{
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, *pos);
	return true;
}

bool32_t Dance::HasDanceProperlyStarted()
{
	if (NumDancers > 0)
	{
		if (!WaitingForDancers)
		{
			WaitingForDancers = true;
			WaitStartTurn = GGame::g_game->data.GameTurn;
		}
		if (NumDancers > NumDancersExpected / 2 ||
		    (GGame::g_game->data.GameTurn - WaitStartTurn) / GGameInfo::Info.NumGameTicksPerSecond() >=
		        DANCE_MAX_SECONDS_WAITING_FOR_DANCERS)
		{
			return true;
		}
	}
	return false;
}

float Dance::GetAngle()
{
	WorshipSite* site = dynamic_cast<WorshipSite*>(Target);
	if (site != NULL)
	{
		return site->GetAngleFromCitadel();
	}
	return 0.0f;
}

void Dance::SetWorshipSpeed(float speed)
{
	float step = (float)(uint32_t)(speed * DANCE_WORSHIP_SPEED_STEPS) / DANCE_WORSHIP_SPEED_STEPS;
	Speed = step * (MaxDanceSpeed - MinDanceSpeed) + MinDanceSpeed;
	if (State == DANCE_STATE_DANCING && Speed != LastSpeed)
	{
		LastSpeed = Speed;
		Time = 0.0f;
	}
	WorshipSpeed = speed;
}

SCRIPT_OBJECT_TYPE Dance::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_DANCE;
}

Living* Dance::FindLiving(int(__cdecl* callback)(GameThingWithPos*, SCRIPT_OBJECT_TYPE, uint32_t),
                          SCRIPT_OBJECT_TYPE type, uint32_t subtype)
{
	for (LHLinkedNode<DanceGroup*>* group = DanceGroups.GetStart(); group != NULL; group = group->next.Get())
	{
		for (LHLinkedNode<Living*>* dancer = group->payload->Dancers.GetStart(); dancer != NULL;
		     dancer = dancer->next.Get())
		{
			Living* living = dancer->payload;
			if (callback(living, type, subtype))
			{
				return living;
			}
		}
	}
	return NULL;
}

uint32_t Dance::GetGameTurnsActiveFor()
{
	return GGame::g_game->data.GameTurn - StartTurn;
}

GDanceInfo* Dance::GetInfo()
{
	return &GDanceInfo::Infos[Type];
}

bool32_t Dance::Save(GameOSFile& file)
{
	if (GroupBehaviour::Save(file))
	{
		file.WriteIt(Type);
		file.WriteIt(Unused);
		file.WriteIt(WorshipSpeed);
		file.WritePtr(Target);
		file.WriteIt(State);
		file.WriteIt(Duration);
		file.WriteIt(StartTurn);
		file.WriteIt(WaitingForDancers);
		file.WriteIt(WaitStartTurn);
		file.WriteIt(NumDancersExpected);
		file.WriteIt(Label);
		file.WriteIt(FollowTarget);
		file.WritePtr(FootpathLink);
		return true;
	}
	return false;
}

bool32_t Dance::Load(GameOSFile& file)
{
	if (GroupBehaviour::Load(file))
	{
		file.ReadIt(Type);
		file.ReadIt(Unused);
		file.ReadIt(WorshipSpeed);
		file.ReadPtr((GameThing**)&Target);
		file.ReadIt(State);
		file.ReadIt(Duration);
		file.ReadIt(StartTurn);
		file.ReadIt(WaitingForDancers);
		file.ReadIt(WaitStartTurn);
		file.ReadIt(NumDancersExpected);
		file.ReadIt(Label);
		file.ReadIt(FollowTarget);
		file.ReadPtr((GameThing**)&FootpathLink);
		return true;
	}
	return false;
}

DANCE_INFO Fixed::GetArtifactDanceInfo()
{
	float diameter = Get2DRadius() * 2.0f;
	if (diameter < 7.0f)
	{
		return DANCE_INFO_DANCE_AROUND_OBJECT_DIAMETER_LESS_7;
	}
	if (diameter < 10.0f)
	{
		return DANCE_INFO_DANCE_AROUND_OBJECT_DIAMETER_LESS_10;
	}
	return DANCE_INFO_DANCE_AROUND_OBJECT_DIAMETER_GREATER_20;
}

bool32_t Dance::AddFootpath(GFootpath* footpath)
{
	if (GetFootpathLink() == NULL)
	{
		FootpathLink = NEW(724) GFootpathLink();
	}
	GetFootpathLink()->AddFootpath(footpath);
	return true;
}

#include "DanceAnimEntry.h" /* For DanceAnimEntry::Table */

// BW1W120 00be68f0
DanceAnimEntry DanceAnimEntry::Table[DANCE_ANIM_ENTRY_COUNT] = {
	{"DanceA", ANM_P_M_DANCE_A, ANM_P_F_DANCE_A}, //
	{"DanceB", ANM_P_M_DANCE_B, ANM_P_F_DANCE_B}, //
	{"DanceC", ANM_P_M_DANCE_C, ANM_P_F_DANCE_C}, //
	{"Playful", ANM_P_DANCE_PISS_TAKE_, ANM_P_DANCE_PISS_TAKE_}, //
	{"TogetherArmLink", ANM_P_DANCE_TOGETHER_ARMLINK, ANM_P_DANCE_TOGETHER_ARMLINK}, //
	{"TogetherCircling", ANM_P_DANCE_TOGETHER_CIRCLING, ANM_P_DANCE_TOGETHER_CIRCLING}, //
	{"TogetherCirclingPartner", ANM_P_DANCE_TOGETHER_CIRCLING_PARTNER, ANM_P_DANCE_TOGETHER_CIRCLING_PARTNER}, //
	{"TogetherSideways", ANM_P_DANCE_X, ANM_P_DANCE_X}, //
	{"TogetherSidewaysPartner", ANM_P_DANCE_X_PARTNER, ANM_P_DANCE_X_PARTNER}, //
	{"Gossip", ANM_P_GOSSIP_MAN, ANM_P_GOSSIP_WOMAN_1}, //
	{"FrightDuck", ANM_P_FRIGHT_DUCK, ANM_P_FRIGHT_DUCK}, //
	{"FrightJump", ANM_P_FRIGHT_JUMP, ANM_P_FRIGHT_JUMP}, //
	{"ScaredStiff", ANM_P_SCARED_STIFF, ANM_P_SCARED_STIFF}, //
	{"InspectObject1", ANM_P_INSPECT_OBJECT_1, ANM_P_INSPECT_OBJECT_1}, //
	{"InspectObject2", ANM_P_INSPECT_OBJECT_2, ANM_P_INSPECT_OBJECT_2}, //
	{"InspectObject3", ANM_P_INSPECT_OBJECT_3, ANM_P_INSPECT_OBJECT_3}, //
	{"IntoMourning", ANM_P_INTO_MOURNING, ANM_P_INTO_MOURNING}, //
	{"Mourning", ANM_P_MOURNING, ANM_P_MOURNING}, //
	{"OutOfMourning", ANM_P_OUT_OF_MOURNING, ANM_P_OUT_OF_MOURNING}, //
	{"IntoPointing", ANM_P_INTO_POINTING, ANM_P_INTO_POINTING}, //
	{"OutOfPointing", ANM_P_OUT_OF_POINTING, ANM_P_OUT_OF_POINTING}, //
	{"IntoPray", ANM_P_INTO_PRAY, ANM_P_INTO_PRAY}, //
	{"Pray", ANM_P_PRAY, ANM_P_PRAY}, //
	{"OutOfPray", ANM_P_OUT_OF_PRAY, ANM_P_OUT_OF_PRAY}, //
	{"Puzzled", ANM_P_PUZZLED, ANM_P_PUZZLED}, //
	{"IntoSitting1", ANM_P_SITTING_DOWN1_INTO, ANM_P_SITTING_DOWN1_INTO}, //
	{"Sitting1", ANM_P_SITTING_DOWN1_SITTING, ANM_P_SITTING_DOWN1_SITTING}, //
	{"OutOfSitting1", ANM_P_SITTING_DOWN1_OUT_OF, ANM_P_SITTING_DOWN1_OUT_OF}, //
	{"IntoSitting2", ANM_P_SITTING_DOWN2_INTO, ANM_P_SITTING_DOWN2_INTO}, //
	{"Sitting2", ANM_P_SITTING_DOWN2_SITTING, ANM_P_SITTING_DOWN2_SITTING}, //
	{"OutOfSitting2", ANM_P_SITTING_DOWN2_OUT_OF, ANM_P_SITTING_DOWN2_OUT_OF}, //
	{"IntoSitting3", ANM_P_SITTING_DOWN2_INTO, ANM_P_SITTING_DOWN2_INTO}, //
	{"Sitting3", ANM_P_SITTING_SWINGING_LEGS, ANM_P_SITTING_SWINGING_LEGS}, //
	{"OutOfSitting3", ANM_P_SITTING_DOWN2_OUT_OF, ANM_P_SITTING_DOWN2_OUT_OF}, //
	{"Despair1", ANM_P_STAND_DESPAIR_1, ANM_P_STAND_DESPAIR_1}, //
	{"Despair2", ANM_P_STAND_DESPAIR_2, ANM_P_STAND_DESPAIR_2}, //
	{"Despair3", ANM_P_STAND_DESPAIR_3, ANM_P_STAND_DESPAIR_3}, //
	{"Yawn1", ANM_P_YAWN, ANM_P_YAWN}, //
	{"Yawn2", ANM_P_YAWN2, ANM_P_YAWN2}, //
	{"Overworked1", ANM_P_OVERWORKED1, ANM_P_OVERWORKED1}, //
	{"Overworked2", ANM_P_OVERWORKED2, ANM_P_OVERWORKED2}, //
	{"Kiss", ANM_P_COUPLE_KISS_MAN, ANM_P_COUPLE_KISS_WOMAN}, //
	{"Impressed", ANM_P_CROWD_IMPRESSED_1, ANM_P_CROWD_IMPRESSED_1}, //
	{"Happy", ANM_P_CROWD_WON, ANM_P_CROWD_WON}, //
	{"Happy2", ANM_P_CROWD_WON_2, ANM_P_CROWD_WON_2}, //
	{"Sad", ANM_P_CROWD_LOST, ANM_P_CROWD_LOST}, //
	{"Sad2", ANM_P_CROWD_LOST_2, ANM_P_CROWD_LOST_2}, //
	{"WaitImpatiently", ANM_P_WAITING_IMPATEINTLY, ANM_P_WAITING_IMPATEINTLY}, //
};

bool32_t Dance::RemoveFootpath(GFootpath* footpath)
{
	if (GetFootpathLink() != NULL)
	{
		FootpathLink->RemoveFootpath(footpath);
	}
	return true;
}

MapCoords Dance::GetArrivePos()
{
	MapCoords pos = Pos;
	pos.x += MAP_COORDS_HALF_CELL;
	return pos;
}

// BW1W120 00cadb70
JustXZ DanceShapePoints[DANCE_SHAPE_LAST][DANCE_SHAPE_NUM_POINTS];
