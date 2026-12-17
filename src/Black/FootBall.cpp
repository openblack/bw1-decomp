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
#include "Rand.h"
#include "Reaction.h"
#include "Town.h"
#include "TownInfo.h"
#include "Utils.h"
#include "Villager.h"
#include "VillagerStates.h"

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
		LHFileLength(".\\data\\football.l3d", &length);
		void* data = LH3DMem::Alloc(length);
		LHLoadData(".\\data\\football.l3d", data, length, NULL);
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
	PlayState = FOOTBALL_STATES_0;
	BallChaser = NULL;
	GoalTimer = 0;
	PlayStateTimer = 0;
	BallDirection.x = 1.0f;
	BallDirection.y = 0.0f;
	BallDirection.z = 0.0f;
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
		PlayState = FOOTBALL_STATES_0;
		if (GetBall() == NULL || GetBall()->IsAvailable() != true)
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

bool Football::InteractsWithPhysicsObjects()
{
	return false;
}

void Football::GoalHasBeenScored(int side)
{
	PlayState = FOOTBALL_STATES_3;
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
	field_0x210 = 0xff;
	field_0x21c = 0;
	field_0x208 = 0;
	NumInMexicanWave = 0;
	Referee = NULL;
	for (int i = 0; i < ARRAY_SIZE(MexicanWave); i++)
	{
		MexicanWave[i] = NULL;
	}
	field_0x204 = 0;
	AvailableToVillagers = true;
	HomeScore = 0;
	AwayScore = 0;
	field_0x140 = 0;
	field_0x1e0 = 0;
	field_0x1e4 = 0;
	MatchTicks = 0;
	field_0x1f0 = 0;
	field_0x1f4 = 0;
	field_0x1f8 = 0;
	field_0x1fc = 0;
	field_0x20c = 0;
	field_0x210 = 0;
	TheBall = NULL;
#if !defined(VERSION_BW1W100)
	LastMatchTurn = 0;
#endif
	for (int j = 0; j < ARRAY_SIZE(Players); j++)
	{
		Players[j] = NULL;
	}
	for (int k = 0; k < ARRAY_SIZE(field_0xf0); k++)
	{
		field_0xf0[k] = 0;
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
	if (PlayState == FOOTBALL_STATES_1)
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
	if (point.x > box.size.x || point.x < -box.size.x)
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
			MexicanWave[i]->GoHome();
		}
	}
	float multiplier = GetTown()->GetInfo()->FootballBeliefMultiplier;
	float played =
		min((float)MatchTicks /
	            GGameInfo::Info.ConvertRealWorldSecondsToGameTicks(
					GGameInfo::Info.ConvertRealWorldSecondsToGameTicks(GetTown()->GetInfo()->FootballMatchDuration)),
	        2.0f);
	GetTown()->belief.AddToBelief(GetPlayer(), multiplier * played, this, true, GUIDANCE_ALIGNMENT_GOOD);
	PlayState = FOOTBALL_STATES_0;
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
	if (GetNumberOfPeoplePlayingFootball() == 1)
	{
		field_0x208 = 0;
	}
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
			MexicanWave[i] = villager;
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
			MexicanWave[i] = NULL;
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
	float   length = sqrt(dir.y * dir.y + dir.x * dir.x + dir.z * dir.z);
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
		box = side == 0 ? &mesh->BoundingBox : NULL;
	}
	if (box == NULL)
	{
		return false;
	}
	float    goalX = box->centre.x;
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
		if (prevPos.y + t * (pos.y - prevPos.y) > box->size.y)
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
	GGlobal::Global.AddPlayerTextMessage(-1, "GOAL!!!!!");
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
		box = home_team == 0 ? &mesh->BoundingBox : NULL;
	}
	if (box == NULL)
	{
		return Pos;
	}
	LHPoint point;
	Game3dObject->matrix.TransformPoint(point, box->centre);
	MapCoords coords(point);
	return coords;
}

bool32_t Villager::IsPlayingFootball(Creature* creature)
{
	return VillagerStateTableEntry::StateTable[GetFinalState()].ExitState == &Villager::ExitFootball;
}

bool32_t Villager::IsPlayingFootballAndMySideHasJustScored(Creature* creature)
{
	if (IsPlayingFootball(creature))
	{
		Football* football = GetFootball();
		if (football != NULL && football->PlayState == Football::FOOTBALL_STATES_3 &&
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
		if (football != NULL && football->PlayState == Football::FOOTBALL_STATES_3)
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
	LHPoint   perp(-dir.z, 0.0f, dir.x);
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
		file.WritePtrArray((GameThing**)Players, 10);
		file.WritePtrArray((GameThing**)field_0xf0, 20);
		file.WritePtr((GameThing*)field_0x140);
		for (int i = 0; i < 12; i++)
		{
			file.WriteIt(field_0x14c[i]);
		}
		file.WriteIt(Functional);
		file.WriteIt(field_0x1e0);
		file.WriteIt(field_0x1e4);
		file.WriteIt(MatchTicks);
		file.WriteIt(field_0x1f0);
		file.WriteIt(field_0x1f4);
		file.WriteIt(field_0x1f8);
		file.WriteIt(field_0x1fc);
		file.WriteIt(PlayState);
		file.WriteIt(field_0x204);
		file.WriteIt(field_0x208);
		file.WriteIt(field_0x20c);
		file.WriteIt(field_0x210);
		file.WriteIt(HomeScore);
		file.WriteIt(AwayScore);
		file.WriteIt(NumInMexicanWave);
		file.WriteIt(field_0x21c);
		file.WritePtr(Referee);
		file.WriteSafe(HomeTeam);
		file.WriteSafe(AwayTeam);
		file.WriteSafe(NearestToEnemyGoal[0]);
		file.WriteSafe(NearestToEnemyGoal[1]);
		file.WritePtrArray((GameThing**)MarkTargets, 2);
		file.WritePtrArray((GameThing**)NearestDefenderToBall, 2);
		file.WritePtr(BallChaser);
		file.WritePtrArray((GameThing**)MexicanWave, 40);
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
		file.ReadPtrArray((GameThing**)field_0xf0);
		file.ReadPtr((GameThing**)&field_0x140);
		for (int i = 0; i < 12; i++)
		{
			file.ReadIt(field_0x14c[i]);
		}
		file.ReadIt(Functional);
		file.ReadIt(field_0x1e0);
		file.ReadIt(field_0x1e4);
		file.ReadIt(MatchTicks);
		file.ReadIt(field_0x1f0);
		file.ReadIt(field_0x1f4);
		file.ReadIt(field_0x1f8);
		file.ReadIt(field_0x1fc);
		file.ReadIt(PlayState);
		file.ReadIt(field_0x204);
		file.ReadIt(field_0x208);
		file.ReadIt(field_0x20c);
		file.ReadIt(field_0x210);
		file.ReadIt(HomeScore);
		file.ReadIt(AwayScore);
		file.ReadIt(NumInMexicanWave);
		file.ReadIt(field_0x21c);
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

void Football::AssignTeamMembersTasks(LHLinkedList<Villager*>& team)
{
	unsigned long index = 0;
	for (LHLinkedNode<Villager*>* node = team.GetStart(); node != NULL; node = node->next.Get(), index++)
	{
		VILLAGER_STATES state;
		if (index == team.count - 1)
		{
			state = VILLAGER_STATE_FOOTBALL_GOALIE;
		}
		else if (index >= team.count / 2)
		{
			state = VILLAGER_STATE_FOOTBALL_DEFENDER;
			node->payload->FootballPositionIndex = index - team.count / 2;
		}
		else
		{
			state = VILLAGER_STATE_FOOTBALL_ATTACKER;
			node->payload->FootballPositionIndex = index;
		}
		Villager* villager = node->payload;
		if (villager->GetFinalState() != state)
		{
			Villager* player = node->payload;
			player->SetTopState(state);
			player->TurnsUntilNextStateChange = FOOTBALL_SUB_STATE_TURNS;
			player->FootballSubStateDone = true;
		}
		villager->AssignFootballSubState();
	}
}

void Football::AssignTeamMembersSubTasks(LHLinkedList<Villager*>& team)
{
	for (LHLinkedNode<Villager*>* node = team.GetStart(); node != NULL; node = node->next.Get())
	{
		node->payload->AssignFootballSubState();
	}
}

// BW1W120 inlined BW1M119 inlined
static inline int GetIndexInList(LHLinkedList<Villager*>& list, Villager* villager);

static inline int GetIndexInList(LHLinkedList<Villager*>& list, Villager* villager)
{
	int index = 0;
	for (LHLinkedNode<Villager*>* node = list.GetStart(); node != NULL; node = node->next.Get(), index++)
	{
		if (node->payload == villager)
		{
			return index;
		}
	}
	return -1;
}

int Football::GetHowCloseToBallIndex(Villager* villager)
{
	if (IsPlayerOnHomeTeam(villager))
	{
		return GetIndexInList(HomeTeam, villager);
	}
	return GetIndexInList(AwayTeam, villager);
}

int Football::GetHowCloseToGoalIndex(Villager* villager)
{
	bool32_t onHomeTeam = IsPlayerOnHomeTeam(villager);
	return GetIndexInList(NearestToEnemyGoal[!onHomeTeam], villager);
}

void Football::SetPlayState(FOOTBALL_STATES state)
{
	PlayState = state;
	PlayStateTimer = (uint32_t)(FOOTBALL_PLAY_STATE_SECONDS * GGameInfo::Info.NumGameTicksPerSecond());
}

void Football::SortList(LHLinkedList<Villager*>& list, unsigned long side)
{
	Ball* ball = GetBall();
	if (ball == NULL || !ball->IsAvailable())
	{
		CreateBall();
		ball = GetBall();
	}
	if (list.count > 0 && ball != NULL)
	{
		bool32_t sorted;
		do
		{
			LHLinkedNode<Villager*>* node = list.GetStart();
			sorted = true;
			for (unsigned long i = 0; i < list.count - 1; i++)
			{
				Villager*     current = node->payload;
				Villager*     next = node->next.Get()->payload;
				unsigned long distance = GUtils::FastDistance(current->Pos, ball->Pos);
				if (GUtils::FastDistance(next->Pos, ball->Pos) < distance)
				{
					node->payload = next;
					node->next.Get()->payload = current;
					sorted = false;
				}
				node = node->next.Get();
			}
		} while (!sorted);

		unsigned long            nearest = 0xffffffff;
		LHLinkedNode<Villager*>* node;
		for (node = list.GetStart(); node != NULL; node = node->next.Get())
		{
			Villager*     villager = node->payload;
			unsigned long distance = GUtils::FastDistance(villager->Pos, ball->Pos);
			if (villager->GetFinalState() == VILLAGER_STATE_FOOTBALL_ATTACKER && distance < nearest)
			{
				nearest = distance;
				MarkTargets[side] = villager;
			}
		}
		for (node = list.GetStart(); node != NULL; node = node->next.Get())
		{
			Villager*     villager = node->payload;
			unsigned long distance = GUtils::FastDistance(villager->Pos, ball->Pos);
			if (villager->GetFinalState() == VILLAGER_STATE_FOOTBALL_DEFENDER && distance < nearest)
			{
				nearest = distance;
				NearestDefenderToBall[side] = villager;
			}
		}
	}
}

void Football::SortNearestToEnemyGoal()
{
	for (unsigned long side = 0; side < 2; side++)
	{
		LHLinkedList<Villager*>& list = NearestToEnemyGoal[side];
		list.RemoveAll();
		LHLinkedList<Villager*>& team = side == 0 ? HomeTeam : AwayTeam;
		MapCoords                goal = GetGoalPosition(!side);
		for (LHLinkedNode<Villager*>* node = team.GetStart(); node != NULL; node = node->next.Get())
		{
			Villager* villager = node->payload;
			if (NearestToEnemyGoal[side].count == 0)
			{
				list.Add(villager);
				continue;
			}
			unsigned long            distance = GUtils::FastDistance(goal, villager->Pos);
			bool32_t                 inserted = false;
			LHLinkedNode<Villager*>* other;
			for (other = list.GetStart(); other != NULL; other = other->next.Get())
			{
				if (distance < GUtils::FastDistance(goal, other->payload->Pos))
				{
					LHLinkedNode<Villager*>* previous = NULL;
					for (LHLinkedNode<Villager*>* search = list.GetStart(); search != NULL && search != other;
					     search = search->next.Get())
					{
						previous = search;
					}
					list.InsertAfter(villager, previous);
					inserted = true;
					break;
				}
			}
			if (!inserted)
			{
				list.AddToEnd(villager);
			}
		}
	}
}
