#include "FootballPositionInfo.h"
#include "GameTimeConstants.h"
#include "ColourConstants.h" /* For White */
#include "Football.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h> /* For LHFileLength, LHLoadData */
#include <Lionhead/LHLib/ver5.0/LHWin.h>     /* For operator new(size_t, const char*, uint32_t) */

#include "Ball.h"
#include "BallInfo.h"
#include "Game3DObject.h"
#include "Landscape.h"
#include "Reaction.h"
#include "Town.h"
#include "Villager.h"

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
	field_0x310 = 0;
	field_0x314 = 0;
	TheBall = NULL;
	field_0x30c = 1.0f;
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
	field_0x218 = 0;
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
	field_0x1e8 = 0;
	field_0x1f0 = 0;
	field_0x1f4 = 0;
	field_0x1f8 = 0;
	field_0x1fc = 0;
	field_0x20c = 0;
	field_0x210 = 0;
	TheBall = NULL;
#if !defined(VERSION_BW1W100)
	field_0x1ec = 0;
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
	field_0x24c = 0;
	field_0x250 = 0;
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
