#include "FootballPositionInfo.h"
#include "GameTimeConstants.h"
#include "ColourConstants.h" /* For White */
#include "Football.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h> /* For LHFileLength, LHLoadData */
#include <Lionhead/LHLib/ver5.0/LHWin.h>     /* For operator new(size_t, const char*, uint32_t) */

#include "Ball.h"
#include "BallInfo.h"
#include "Creature.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameInfo.h"
#include "GameOSFile.h"
#include "Global.h"
#include "Landscape.h"
#include "MapCoordsMeters.h"
#include "PFootball.h"
#include "Rand.h"
#include "Reaction.h"
#include "Town.h"
#include "TownInfo.h"
#include "Utils.h"
#include "Villager.h"
#include "VillagerStates.h"

#ifdef VERSION_BW1W100
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - ((line) < 684 ? 1 : (line) < 705 ? 44 : (line) < 1120 ? 47 : 56))
#endif

// BW1W120 00531a00 BW1M119 012bff20
static void ComputeMatrixPosition(Object* object, LHMatrix* matrix);

GFootballPositionInfo GFootballPositionInfo::Infos[FOOTBALL_POSITION_INFO_LAST];
LH3DMesh*             Football::Mesh;

void Football::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Create3DObject();
	if (Mesh == NULL)
	{
		uint32_t length;
		LHFileLength(PFOOTBALL_MESH_PATH, &length);
		void* data = LH3DMem::Alloc(length);
		LHLoadData(PFOOTBALL_MESH_PATH, data, length, NULL);
		Mesh = LH3DMesh::Create(data, false);
		LH3DMem::Free(data);
	}
	Game3dObject->SetMesh(Mesh, NULL, NULL);
	float       scale = GetScale();
	float       yAngle = GetYAngle();
	LH3DObject* object = Game3dObject;
	{
		LHPoint point;
		GLandscape::ConvertAbsoluteMapCoordToLandscapePoint(coords, point);
		point.y += LH3DIsland::GetAltitudeAndSetColorSpecular(coords, (unsigned long*)&object->color,
		                                                      (unsigned long*)&object->specular);
		object->LH3DObject::SetPosition(point, yAngle, scale);
	}
	Game3dObject->SetShadowOnTexture(true);
	Game3dObject->UpdateMelting();
	InitialiseIsFixedForMapList();
	AllocateMultiChild();
	if (!IsInMagicHand() && !IsUnavailableOrFlying())
	{
		InsertMapObject();
	}
	GetPointInfoFromMesh();
}

uint32_t Football::GetCreatureBeliefType()
{
	return CREATURE_BELIEF_TYPE_FEATURE;
}

Football::Football(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale, float food,
                   int wood)
	: Abode(coords, info, town, y_angle, scale, food, wood), SavedThing(NULL)
{
	SetToZero();
	Functional = 0;
	PlayState = FOOTBALL_STATES_WAITING_FOR_PLAYERS;
	BallChaser = NULL;
	GoalTimer = 0;
	PlayStateTimer = 0;
	BallDirection.Set(1.0f, 0.0f, 0.0f);
	TheBall = NULL;
}

bool32_t Football::IsFootball()
{
	return true;
}

bool32_t Football::IsRepaired()
{
	return GetPercentRepaired() >= 1.0f;
}

bool32_t Football::IsBuilt()
{
	if ((FixedFlags & FIXED_FLAG_UNDER_CONSTRUCTION) == FIXED_FLAG_UNDER_CONSTRUCTION)
	{
		return false;
	}
	return GetPercentBuilt() >= 1.0f;
}

LH3DObject::ObjectType Football::Get3DType()
{
	return LH3DObject::MORPHABLE;
}

bool32_t Football::CreatureMustAvoid(Creature* creature)
{
	return false;
}

bool32_t Football::CanBeHiddenIn()
{
	return false;
}

uint32_t Football::GetSaveType()
{
	return GAME_THING_TYPE_FOOTBALL;
}

char* Football::GetDebugText()
{
	return "Football:";
}

void Football::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	Abode::ToBeDeleted(delete_now);
}

void Football::MakeFunctional()
{
	if (GetTown())
	{
		GetTown()->FootballPitch = this;
		Functional = 1;
		PlayState = FOOTBALL_STATES_WAITING_FOR_PLAYERS;
#ifdef VERSION_BW1W100
		if (GetBall() == NULL || GetBall()->IsAvailable())
#else
		if (GetBall() == NULL || GetBall()->IsAvailable() != true)
#endif
		{
			CreateBall();
		}
	}
	Abode::MakeFunctional();
}

void Football::CreateBall()
{
	TheBall = Ball::Create(Pos, GBallInfo::GetInfo(), 0, 0.0f, 0.0f);
}

Ball* Football::GetBall()
{
	if (TheBall == NULL)
	{
		CreateBall();
	}
	return TheBall;
}

void Football::DeleteDependancys()
{
	LHLinkedNode<Villager*>* node = HomeTeam.GetStart();
	while (node != NULL)
	{
		LHLinkedNode<Villager*>* next = node->next.Get();
		Villager*                villager = node->payload;
		if (node != NULL && villager->IsAvailable())
		{
			villager->SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		}
		node = next;
	}
	HomeTeam.RemoveAll();

	node = AwayTeam.GetStart();
	while (node != NULL)
	{
		LHLinkedNode<Villager*>* next = node->next.Get();
		Villager*                villager = node->payload;
		if (node != NULL && villager->IsAvailable())
		{
			villager->SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		}
		node = next;
	}
	AwayTeam.RemoveAll();

	for (int i = 0; i < ARRAY_SIZE(NearestToEnemyGoal); i++)
	{
		node = NearestToEnemyGoal[i].GetStart();
		while (node != NULL)
		{
			LHLinkedNode<Villager*>* next = node->next.Get();
			Villager*                villager = node->payload;
			if (node != NULL && villager->IsAvailable())
			{
				villager->SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
			}
			node = next;
		}
		NearestToEnemyGoal[i].RemoveAll();
	}
}

Football* Football::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                           float food, int wood)
{
	Football* football = NEW(182) Football(coords, info, town, y_angle, scale, food, wood);
	if (football != NULL)
	{
		football->CallVirtualFunctionsForCreation(coords);
	}
	return football;
}

void Football::Draw()
{
	MultiMapFixed::Draw();
}

#if !defined(VERSION_BW1W100)
int Football::AddPlayer(Villager* villager)
{
	if (villager->reaction.Get() != NULL)
	{
		return -1;
	}
	int i;
	for (i = 0; i < ARRAY_SIZE(Players); i++)
	{
		if (GetPlayersStatus() == FOOTBALL_PLAYERS_STATUS_READY)
		{
			SetFunctional(3);
		}
		if (villager == Players[i])
		{
			return i;
		}
	}
	for (i = 0; i < ARRAY_SIZE(Players); i++)
	{
		if (Players[i] == NULL)
		{
			Players[i] = villager;
			if (GetPlayersStatus() == FOOTBALL_PLAYERS_STATUS_READY)
			{
				SetFunctional(3);
			}
			return i;
		}
	}
	return -1;
}

int Football::GetPlayerIndex(Villager* villager)
{
	for (int i = 0; i < ARRAY_SIZE(Players); i++)
	{
		if (villager == Players[i])
		{
			return i;
		}
	}
	return -1;
}

FOOTBALL_PLAYERS_STATUS Football::GetPlayersStatus()
{
	for (int i = 0; i < ARRAY_SIZE(Players); i++)
	{
		Villager* player = Players[i];
		if (player == NULL)
		{
			return FOOTBALL_PLAYERS_STATUS_MISSING;
		}
		if (!player->IsAvailable())
		{
			return FOOTBALL_PLAYERS_STATUS_MISSING;
		}
		if (player->action.GetState(LIVING_ACTION_INDEX_TOP) != VILLAGER_STATE_FOOTBALL_WAIT_FOR_KICK_OFF)
		{
			return FOOTBALL_PLAYERS_STATUS_WAITING;
		}
	}
	return FOOTBALL_PLAYERS_STATUS_READY;
}

MapCoords Football::GetPlayerStartPos(Villager* villager)
{
	int index = GetPlayerIndex(villager);
	return Pos +
	       MapCoords(GFootballPositionInfo::Infos[index].XOffset, GFootballPositionInfo::Infos[index].ZOffset, 0.0f);
}

MapCoords Football::AddSpectatorAtEdge(Villager* villager)
{
	MapCoords pos;
	float     angle;
	if (NumSpectators < ARRAY_SIZE(Spectators))
	{
		angle = NumSpectators * (TWO_PI / ARRAY_SIZE(Spectators));
		Spectators[NumSpectators] = villager;
		NumSpectators++;
	}
	else
	{
		angle = GAME_FLOAT_RAND(312, TWO_PI);
	}
	pos = GetNearestEdge(angle, 2.0f);
	float dx = GAME_FLOAT_RAND(319, 4.0f) - 2.0f;
	pos.SetMetersX(pos.MetersX() + dx);
	float dz = GAME_FLOAT_RAND(320, 4.0f) - 2.0f;
	pos.SetMetersZ(pos.MetersZ() + dz);
	return pos;
}

MapCoords Football::GetCentrePos()
{
	return Pos;
}

LH3DMapCoords Football::GetMeshPointForSide(bool home_team)
{
	LH3DMapCoords pos;
	if (!home_team)
	{
		pos = MeshPoints[1];
	}
	else
	{
		pos = MeshPoints[0];
	}
	return pos;
}
#endif

bool Football::InteractsWithPhysicsObjects()
{
	return false;
}

void Football::GoalHasBeenScored(int side)
{
	PlayState = FOOTBALL_STATES_SCORED;
	GoalTimer = 0;
	ScoringSide = side;
	for (LHLinkedNode<Villager*>* home = HomeTeam.GetStart(); home != NULL; home = home->next.Get())
	{
		home->payload->SetTopState(side == 0 ? VILLAGER_STATE_FOOTBALL_WON_GOAL : VILLAGER_STATE_FOOTBALL_LOST_GOAL);
	}
	for (LHLinkedNode<Villager*>* away = AwayTeam.GetStart(); away != NULL; away = away->next.Get())
	{
		away->payload->SetTopState(side != 0 ? VILLAGER_STATE_FOOTBALL_WON_GOAL : VILLAGER_STATE_FOOTBALL_LOST_GOAL);
	}
}

bool32_t Villager::FootballWonGoal()
{
	return true;
}

bool32_t Villager::FootballLostGoal()
{
	return true;
}

void Football::SetFunctional(uint32_t functional)
{
	Functional = functional;
}

uint32_t Football::GetFunctional()
{
	return Functional;
}

void ComputeMatrixPosition(Object* object, LHMatrix* matrix)
{
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(object->Pos, point);
	float yAngle = object->GetYAngle();
	float scale = object->GetScale();
	if (yAngle != 0.0f)
	{
		if (scale != 1.0f)
		{
			matrix->SetScale(scale);
			matrix->PostTranslation(point);
			matrix->RotateY(yAngle);
		}
		else
		{
			matrix->Translation(point);
			matrix->RotateY(yAngle);
		}
	}
	else
	{
		if (scale != 1.0f)
		{
			matrix->SetScale(scale);
			matrix->PostTranslation(point);
		}
		else
		{
			matrix->Translation(point);
		}
	}
}

bool32_t Football::StopGame()
{
	if (Functional == 2 || Functional == 3 || Functional == 4 || Functional == 5)
	{
		for (int i = 0; i < ARRAY_SIZE(Players); i++)
		{
			if (Players[i] != NULL)
			{
				Players[i]->SetTopState(VILLAGER_STATE_GO_HOME);
			}
		}
		SetToZero();
		return true;
	}

#if !defined(VERSION_BW1W100)
	LHLinkedNode<Villager*>* node = HomeTeam.GetStart();
	while (node != NULL)
	{
		LHLinkedNode<Villager*>* next = node->next.Get();
		if (node != NULL && node->payload != NULL)
		{
			node->payload->SetTopState(VILLAGER_STATE_GO_HOME);
		}
		node = next;
	}

	node = AwayTeam.GetStart();
	while (node != NULL)
	{
		LHLinkedNode<Villager*>* next = node->next.Get();
		if (node != NULL && node->payload != NULL)
		{
			node->payload->SetTopState(VILLAGER_STATE_GO_HOME);
		}
		node = next;
	}

	if (TheBall != NULL)
	{
		Reaction::RemoveAllReactionsInitiatedByObject(TheBall);
	}
#endif
	return false;
}

void Football::SetToZero()
{
	MexicanWaveTimer = 0xff;
	MexicanWaveIndex = 0;
	TurnCounter = 0;
	NumInMexicanWave = 0;
	Referee = NULL;
	for (int i = 0; i < ARRAY_SIZE(MexicanWave); i++)
	{
		MexicanWave[i] = NULL;
	}
	ReadyForKickOff = false;
	AvailableToVillagers = true;
	HomeScore = 0;
	AwayScore = 0;
	TrackedThing = NULL;
	field_0x1e0 = 0;
	field_0x1e4 = 0;
	MatchTicks = 0;
	NumSpectators = 0;
	field_0x1f4 = 0;
	field_0x1f8 = 0;
	field_0x1fc = 0;
	field_0x20c = 0;
	MexicanWaveTimer = 0;
	TheBall = NULL;
#if !defined(VERSION_BW1W100)
	LastMatchTurn = 0;
#endif
	for (int j = 0; j < ARRAY_SIZE(Players); j++)
	{
		Players[j] = NULL;
	}
	for (int k = 0; k < ARRAY_SIZE(Spectators); k++)
	{
		Spectators[k] = NULL;
	}
	MarkTargets[0] = NULL;
	MarkTargets[1] = NULL;
	NearestDefenderToBall[0] = NULL;
	NearestDefenderToBall[1] = NULL;
	HomeTeam.RemoveAll();
	AwayTeam.RemoveAll();
	for (int l = 0; l < ARRAY_SIZE(NearestToEnemyGoal); l++)
	{
		NearestToEnemyGoal[l] = LHLinkedList<Villager*>(NULL);
	}
#if !defined(VERSION_BW1W100)
	GameThing::Flags |= GAME_THING_FLAG_FIREPROOF;
#endif
}

float Football::ReduceLife(float value, GPlayer* player)
{
	return 1.0f;
}

bool32_t Football::ProcessBall(Ball* ball)
{
	ball->LandscapePos = ball->Pos.GetLHPoint();
	LHPoint  point = ball->LandscapePos;
	LHMatrix matrix;
	ComputeMatrixPosition(this, &matrix);
	matrix.SetInverse();
	matrix.TransformPoint(point);
	if (PlayState == FOOTBALL_STATES_IN_PLAY)
	{
		if (IsInsideGoal(ball, 0))
		{
			GoalHasBeenScored(1);
			HomeScore++;
		}
		else if (IsInsideGoal(ball, 1))
		{
			GoalHasBeenScored(0);
			AwayScore++;
		}
	}
	ball->PrevLandscapePos = ball->Pos.GetLHPoint();
	return IsInsidePitch(Game3dObject->GetMesh()->GetBoundingBox(), point) == true;
}

void Football::GetPointInfoFromMesh() {}

bool32_t Football::IsInsidePitch(const LH3DBoundingBox& box, LHPoint point)
{
	if (point.X() > box.size.x || point.X() < -box.size.x)
	{
		return false;
	}
	return true;
}

void Football::StopFootballGame()
{
	LHLinkedNode<Villager*>* node;
	for (node = HomeTeam.GetStart(); node != NULL; node = node->next.Get())
	{
		Villager* villager = node->payload;
		villager->action.SetState(LIVING_ACTION_INDEX_TOP, VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		villager->GoHome();
		villager->Flags &= ~VILLAGER_FLAG_PLAYING_FOOTBALL;
	}
	for (node = AwayTeam.GetStart(); node != NULL; node = node->next.Get())
	{
		Villager* villager = node->payload;
		villager->action.SetState(LIVING_ACTION_INDEX_TOP, VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		villager->GoHome();
		villager->Flags &= ~VILLAGER_FLAG_PLAYING_FOOTBALL;
	}
	for (int i = 0; i < ARRAY_SIZE(MexicanWave); i++)
	{
		if (MexicanWave[i].Get() != NULL)
		{
			MexicanWave[i].Get()->GoHome();
		}
	}
	float multiplier = GetTown()->GetInfo()->FootballBeliefMultiplier;
	float played =
		min((float)MatchTicks / GameInfo.ConvertRealWorldSecondsToGameTicks(GameInfo.ConvertRealWorldSecondsToGameTicks(
									GetTown()->GetInfo()->FootballMatchDuration)),
	        2.0f);
	GetTown()->belief.AddToBelief(GetPlayer(), multiplier * played, this, true, GUIDANCE_ALIGNMENT_GOOD);
	PlayState = FOOTBALL_STATES_WAITING_FOR_PLAYERS;
	SetToZero();
}

uint32_t Football::SetVillagerActivity(Villager* villager)
{
	Ball* ball = GetBall();
	if (!AvailableToVillagers || ball == NULL)
	{
		return false;
	}
	if (AddReferee(villager) != true && AddVillagerToTeam(villager, 1) != true &&
	    AddVillagerToTeam(villager, 0) != true)
	{
		AddSpectator(villager);
	}
#ifndef VERSION_BW1W100
	if (GetNumberOfPeoplePlayingFootball() == 1)
	{
		TurnCounter = 0;
	}
#endif
	villager->SetInFootballGame(this);
	return true;
}

float Football::GetVillagerActivityDesire(Villager* villager)
{
#if defined(VERSION_BW1W100)
	if (GetNumberOfPeopleInHomeTeam() >= FOOTBALL_TEAM_SIZE && GetNumberOfPeopleInAwayTeam() >= FOOTBALL_TEAM_SIZE &&
	    Referee != NULL)
	{
		return GAME_FLOAT_RAND(684, 1.0f);
	}
	return 1.0f;
#else
	if (villager->GetAge() < FOOTBALL_MIN_PLAYER_AGE)
	{
		return 0.0f;
	}
	if (GetNumberOfPeopleInHomeTeam() >= FOOTBALL_TEAM_SIZE && GetNumberOfPeopleInAwayTeam() >= FOOTBALL_TEAM_SIZE &&
	    Referee != NULL)
	{
		return 0.0f;
	}
	if (LastMatchTurn == 0)
	{
		return 1.0f;
	}
	return GAME_FLOAT_RAND(
		684, (float)(min(GGame::g_game->GetGameTurn() - LastMatchTurn, FOOTBALL_DESIRE_TURNS) / FOOTBALL_DESIRE_TURNS));
#endif
}

MapCoords Football::GetSpectatorPositionInWorld(Villager* villager)
{
	MapCoords pos;
	float     angle;
	if (NumInMexicanWave < ARRAY_SIZE(MexicanWave))
	{
		AddVillagerToMexicanWave(villager);
		angle = NumInMexicanWave * (TWO_PI / ARRAY_SIZE(MexicanWave));
	}
	else
	{
		angle = GAME_FLOAT_RAND(705, TWO_PI);
	}
	pos = GetNearestEdge(angle, 2.0f);
	float dx = GAME_FLOAT_RAND(709, 4.0f) - 2.0f;
	pos.SetMetersX(pos.MetersX() + dx);
	float dz = GAME_FLOAT_RAND(710, 4.0f) - 2.0f;
	pos.SetMetersZ(pos.MetersZ() + dz);
	return pos;
}

MapCoords Football::GetPlayerPositionInWorld(Villager* villager)
{
	MapCoords pos = Pos;
	float     dx = GAME_FLOAT_RAND(721, 8.0f) - 4.0f;
	pos.SetMetersX(pos.MetersX() + dx);
	float dz = GAME_FLOAT_RAND(722, 8.0f) - 4.0f;
	pos.SetMetersZ(pos.MetersZ() + dz);
	return pos;
}

bool32_t Football::AddVillagerToMexicanWave(Villager* villager)
{
	for (uint32_t i = 0; i < ARRAY_SIZE(MexicanWave); i++)
	{
		if (MexicanWave[i].Get() == NULL)
		{
			MexicanWave[i].Set(villager);
			NumInMexicanWave++;
			return true;
		}
	}
	return false;
}

bool32_t Football::RemoveVillagerFromMexicanWave(Villager* villager)
{
	for (uint32_t i = 0; i < ARRAY_SIZE(MexicanWave); i++)
	{
		if (MexicanWave[i].Get() == villager)
		{
			MexicanWave[i].Clear();
			NumInMexicanWave--;
			return true;
		}
	}
	return false;
}

bool32_t Football::AddReferee(Villager* villager)
{
	GetBall();
	if (Referee == NULL)
	{
		Referee = villager;
		return true;
	}
	return false;
}

bool32_t Football::AddSpectator(Villager* villager)
{
	return villager->SetupMoveToPos(GetSpectatorPositionInWorld(villager), VILLAGER_STATE_FOOTBALL_WATCH_MATCH) !=
	       false;
}

bool32_t Football::AddVillagerToTeam(Villager* villager, int side)
{
	if (side != 0 && GetNumberOfPeopleInHomeTeam() < FOOTBALL_TEAM_SIZE)
	{
		HomeTeam.Add(villager);
		villager->SetupMoveToPos(GetPlayerPositionInWorld(villager), VILLAGER_STATE_FOOTBALL_WAIT_FOR_KICK_OFF);
		return true;
	}
	if (GetNumberOfPeopleInAwayTeam() < FOOTBALL_TEAM_SIZE)
	{
		AwayTeam.Add(villager);
		villager->SetupMoveToPos(GetPlayerPositionInWorld(villager), VILLAGER_STATE_FOOTBALL_WAIT_FOR_KICK_OFF);
		return true;
	}
	return false;
}

bool32_t Football::RemoveVillagerFromTeam(Villager* villager)
{
	if (HomeTeam.Find(villager) != NULL)
	{
		HomeTeam.Remove(villager);
		return true;
	}
	AwayTeam.Remove(villager);
	return true;
}

#if !defined(VERSION_BW1W100)
bool32_t Football::MoveSpectatorToTeam()
{
	for (uint32_t i = 0; i < ARRAY_SIZE(MexicanWave); i++)
	{
		if (MexicanWave[i].Get() != NULL)
		{
			if (AddVillagerToTeam(MexicanWave[i].Get(), 1) == true)
			{
				RemoveVillagerFromMexicanWave(MexicanWave[i].Get());
				return true;
			}
			if (AddVillagerToTeam(MexicanWave[i].Get(), 0) == true)
			{
				RemoveVillagerFromMexicanWave(MexicanWave[i].Get());
				return true;
			}
			break;
		}
	}
	return false;
}
#endif

bool32_t Football::RemovePlayerFromSide(int side)
{
	if (GetNumberOfPeopleInHomeTeam() == 0 && GetNumberOfPeopleInAwayTeam() == 0)
	{
		return false;
	}
	if (side != 0)
	{
		HomeTeam.Remove(HomeTeam.GetHead());
	}
	else
	{
		AwayTeam.Remove(AwayTeam.GetHead());
	}
	return true;
}

bool32_t Football::HasMostPlayersGotIntoPosition()
{
	uint32_t                 numMoving = 0;
	LHLinkedNode<Villager*>* node;
	for (node = HomeTeam.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->IsMoving())
		{
			numMoving++;
		}
	}
	for (node = AwayTeam.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->IsMoving())
		{
			numMoving++;
		}
	}
	return numMoving < FOOTBALL_TEAM_SIZE;
}

bool32_t Football::IsPlayerOnHomeTeam(Villager* villager)
{
	return HomeTeam.Find(villager) != NULL;
}

bool32_t Football::IsInsideGoal(Ball* ball, unsigned long side)
{
	if (!ball->KickFlag)
	{
		return false;
	}
	LHMatrix matrix;
	ComputeMatrixPosition(this, &matrix);
	matrix.SetInverse();
	LHPoint prevPos = ball->PrevLandscapePos;
	LHPoint pos = ball->LandscapePos;
	matrix.TransformPoint(prevPos);
	matrix.TransformPoint(pos);
	LHPoint dir = pos - prevPos;
	float   length = SquareRoot(dir.y * dir.y + dir.x * dir.x + dir.z * dir.z);
	if (length >= 0.0001f)
	{
		dir *= 1.0f / length;
		BallDirection = dir;
	}
	LH3DMesh*        mesh = Mesh;
	LH3DBoundingBox* box;
	if (mesh->BoundingBoxes != NULL)
	{
		box = (int)side < *(int*)mesh->BoundingBoxes
		          ? (LH3DBoundingBox*)((char*)mesh->BoundingBoxes + sizeof(int)) + side
		          : NULL;
	}
	else
	{
		box = side != 0 ? NULL : &mesh->BoundingBox;
	}
#ifndef VERSION_BW1W100
	if (box == NULL)
	{
		return false;
	}
#endif
	float    goalX = box->centre.X();
	bool32_t onLine = false;
	if (prevPos.x >= goalX)
	{
		if (pos.x >= goalX)
		{
			return false;
		}
		if (prevPos.x == goalX)
		{
			onLine = true;
		}
	}
	else if (pos.x < goalX)
	{
		return false;
	}
	if (!onLine)
	{
		float t = (goalX - prevPos.x) / (pos.x - prevPos.x);
#ifdef VERSION_BW1W100
		if (prevPos.y + t * (pos.y - prevPos.y) > box->size.y * 2.0f)
#else
		if (prevPos.y + t * (pos.y - prevPos.y) > box->size.y)
#endif
		{
			return false;
		}
		float z = prevPos.z + t * (pos.z - prevPos.z);
		if (z > box->size.z)
		{
			return false;
		}
		if (z < -box->size.z)
		{
			return false;
		}
	}
#ifndef VERSION_BW1WCI
	GGlobal::Global.AddPlayerTextMessage(-1, "GOAL!!!!!");
#endif
	return true;
}

MapCoords Football::GetGoalPosition(unsigned long home_team)
{
	LH3DMesh*        mesh = Mesh;
	LH3DBoundingBox* box;
	if (mesh->BoundingBoxes != NULL)
	{
		box = (int)home_team < *(int*)mesh->BoundingBoxes
		          ? (LH3DBoundingBox*)((char*)mesh->BoundingBoxes + sizeof(int)) + home_team
		          : NULL;
	}
	else
	{
		box = home_team != 0 ? NULL : &mesh->BoundingBox;
	}
#ifndef VERSION_BW1W100
	if (box == NULL)
	{
		return Pos;
	}
#endif
	LHPoint point;
	TransformPoint(point, box->centre, Game3dObject->matrix);
	MapCoords coords(point);
	return coords;
}

#if !defined(VERSION_BW1W100)
bool32_t Football::IsNearestToBall(Villager* villager)
{
	return (HomeTeam.count > 0 && HomeTeam.GetHead() == villager) ||
	       (AwayTeam.count > 0 && AwayTeam.GetHead() == villager);
}
#endif

bool32_t Villager::IsPlayingFootball(Creature* creature)
{
	return VillagerStateTableEntry::StateTable[GetFinalState()].ExitState == &Villager::ExitFootball;
}

bool32_t Villager::IsPlayingFootballAndMySideHasJustScored(Creature* creature)
{
	if (IsPlayingFootball(creature))
	{
		Football* football = GetFootball();
		if (football != NULL && football->PlayState == Football::FOOTBALL_STATES_SCORED &&
		    football->ScoringSide == creature->IsOnHomeTeam())
		{
			return true;
		}
	}
	return false;
}

bool32_t Villager::IsPlayingFootballAndOtherSideHasJustScored(Creature* creature)
{
	if (IsPlayingFootball(creature))
	{
		Football* football = GetFootball();
		if (football != NULL && football->PlayState == Football::FOOTBALL_STATES_SCORED)
		{
			bool32_t onHomeTeam = creature->IsOnHomeTeam();
			if (football->ScoringSide == !onHomeTeam)
			{
				return true;
			}
		}
	}
	return false;
}

void Football::PerturbTarget(MapCoords* target, Villager* player)
{
	float halfDistance = GUtils::GetDistanceInMetres(target, &player->Pos) * 0.5f;
	float range = halfDistance * 2.0f;
	float dx = GAME_FLOAT_RAND(1120, range) - halfDistance;
	target->SetMetersX(target->MetersX() + dx);
	float dz = GAME_FLOAT_RAND(1121, range) - halfDistance;
	target->SetMetersZ(target->MetersZ() + dz);
}

MapCoords Football::GetHomePos(Villager* villager, unsigned long side)
{
	switch (villager->GetFinalState())
	{
	case VILLAGER_STATE_FOOTBALL_ATTACKER:
		return GetAttackerHomePos(villager->FootballPositionIndex, side);
	case VILLAGER_STATE_FOOTBALL_GOALIE:
		return GetGoalPosition(side);
	case VILLAGER_STATE_FOOTBALL_DEFENDER:
		return GetDefenderHomePos(villager->FootballPositionIndex, side);
	}
	return Pos;
}

MapCoords Football::GetAttackerHomePos(unsigned long index, unsigned long side)
{
	unsigned long count = NearestToEnemyGoal[side].count / 2;
	unsigned long row = 0;
	while (index >= FOOTBALL_ATTACKERS_PER_ROW)
	{
		index -= FOOTBALL_ATTACKERS_PER_ROW;
		row++;
	}
	float across = GetPosAcrossRow(index, count, FOOTBALL_ATTACKER_ROW_WIDTH);
	return GetPosFromCentre(across, FOOTBALL_ATTACKER_LINE - row * FOOTBALL_ROW_SPACING, side);
}

MapCoords Football::GetDefenderHomePos(unsigned long index, unsigned long side)
{
	unsigned long count = (NearestToEnemyGoal[side].count - 1) / 2;
	unsigned long row = 0;
	while (index >= FOOTBALL_DEFENDERS_PER_ROW)
	{
		index -= FOOTBALL_DEFENDERS_PER_ROW;
		row++;
	}
	float across = GetPosAcrossRow(index, count, FOOTBALL_DEFENDER_ROW_WIDTH);
	return GetPosFromCentre(across, FOOTBALL_DEFENDER_LINE - row * FOOTBALL_ROW_SPACING, side);
}

float Football::GetPosAcrossRow(unsigned long index, unsigned long count, float width)
{
	if (count == 1)
		return 0.0f;
	if (count == 2)
		return ((float)index - 0.5f) * width;
	return (float)index * (width / (float)(count - 1)) - width * 0.5f;
}

MapCoords Football::GetPosFromCentre(float across, float along, unsigned long side)
{
	LHPoint centre = Pos.GetLHPoint();
	LHPoint goal = GetGoalPosition(!side).GetLHPoint();
	LHPoint dir = goal - centre;
	dir.y = 0.0f;
	LHPoint   perp(-dir.Z(), 0.0f, dir.X());
	LHPoint   pos = centre + dir * along + perp * across;
	MapCoords coords(pos);
	return coords;
}

MapCoords Football::GetDoorPos()
{
	LHPoint point(0.0f, 0.0f, FOOTBALL_DOOR_DISTANCE);
	Game3dObject->matrix.TransformPoint(point);
	MapCoords coords(point);
	return coords;
}

bool32_t Football::Save(GameOSFile& file)
{
	if (Abode::Save(file))
	{
		file.WritePtr(SavedThing);
		file.WritePtrArray((GameThing**)Players, ARRAY_SIZE(Players));
		file.WritePtrArray((GameThing**)Spectators, ARRAY_SIZE(Spectators));
		file.WritePtr(TrackedThing);
		for (int i = 0; i < ARRAY_SIZE(MeshPoints); i++)
		{
			file.WriteIt(MeshPoints[i]);
		}
		file.WriteIt(Functional);
		file.WriteIt(field_0x1e0);
		file.WriteIt(field_0x1e4);
		file.WriteIt(MatchTicks);
		file.WriteIt(NumSpectators);
		file.WriteIt(field_0x1f4);
		file.WriteIt(field_0x1f8);
		file.WriteIt(field_0x1fc);
		file.WriteIt(PlayState);
		file.WriteIt(ReadyForKickOff);
		file.WriteIt(TurnCounter);
		file.WriteIt(field_0x20c);
		file.WriteIt(MexicanWaveTimer);
		file.WriteIt(HomeScore);
		file.WriteIt(AwayScore);
		file.WriteIt(NumInMexicanWave);
		file.WriteIt(MexicanWaveIndex);
		file.WritePtr(Referee);
		file.WriteSafe(HomeTeam);
		file.WriteSafe(AwayTeam);
		file.WriteSafe(NearestToEnemyGoal[0]);
		file.WriteSafe(NearestToEnemyGoal[1]);
		file.WritePtrArray((GameThing**)MarkTargets, ARRAY_SIZE(MarkTargets));
		file.WritePtrArray((GameThing**)NearestDefenderToBall, ARRAY_SIZE(NearestDefenderToBall));
		file.WritePtr(BallChaser);
		file.WritePtrArray((GameThing**)MexicanWave, ARRAY_SIZE(MexicanWave));
		file.WriteIt(BallDirection);
		file.WritePtr(TheBall);
		return true;
	}
	return false;
}

bool32_t Football::Load(GameOSFile& file)
{
	if (Abode::Load(file))
	{
		file.ReadPtr((GameThing**)&SavedThing);
		file.ReadPtrArray((GameThing**)Players);
		file.ReadPtrArray((GameThing**)Spectators);
		file.ReadPtr((GameThing**)&TrackedThing);
		for (int i = 0; i < ARRAY_SIZE(MeshPoints); i++)
		{
			file.ReadIt(MeshPoints[i]);
		}
		file.ReadIt(Functional);
		file.ReadIt(field_0x1e0);
		file.ReadIt(field_0x1e4);
		file.ReadIt(MatchTicks);
		file.ReadIt(NumSpectators);
		file.ReadIt(field_0x1f4);
		file.ReadIt(field_0x1f8);
		file.ReadIt(field_0x1fc);
		file.ReadIt(PlayState);
		file.ReadIt(ReadyForKickOff);
		file.ReadIt(TurnCounter);
		file.ReadIt(field_0x20c);
		file.ReadIt(MexicanWaveTimer);
		file.ReadIt(HomeScore);
		file.ReadIt(AwayScore);
		file.ReadIt(NumInMexicanWave);
		file.ReadIt(MexicanWaveIndex);
		file.ReadPtr((GameThing**)&Referee);
		file.ReadSafe(HomeTeam);
		file.ReadSafe(AwayTeam);
		file.ReadSafe(NearestToEnemyGoal[0]);
		file.ReadSafe(NearestToEnemyGoal[1]);
		file.ReadPtrArray((GameThing**)MarkTargets);
		file.ReadPtrArray((GameThing**)NearestDefenderToBall);
		file.ReadPtr((GameThing**)&BallChaser);
		file.ReadPtrArray((GameThing**)MexicanWave);
		file.ReadIt(BallDirection);
		file.ReadPtr((GameThing**)&TheBall);
		return true;
	}
	return false;
}
