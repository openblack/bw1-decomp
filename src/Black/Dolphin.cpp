#ifdef VERSION_BW1WCI

#include "Dolphin.h"

#include <Lionhead/LH3DLib/development/LH3DAnim.h>   /* For struct LH3DAnim */
#include <Lionhead/LH3DLib/development/LH3DDivers.h> /* For UpdateClippingPlane */
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For struct LandCell */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For LHSinTable */
#include <Lionhead/LH3DLib/development/LHPlane.h>    /* For struct LHPlane */
#include <Lionhead/LH3DLib/development/LHRandom.h>   /* For Random */
#include <Lionhead/LH3DLib/development/Water.h>      /* For GWater */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */

#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "ColourConstants.h"   /* For White */
#include "Cannon.h"            /* For class Cannon, struct WaterDrop */
#include "Game.h"              /* For GGame::g_game */
#include "Game3DObject.h"      /* For SetPositionOnMap */
#include "GameInfo.h"          /* For GGameInfo::Info */
#include "GameOSFile.h"        /* For class GameOSFile */
#include "Landscape.h"         /* For GLandscape */
#include "MobileStatic.h"      /* For class MobileStatic */
#include "Rand.h"              /* For GAME_RAND */
#include "Script.h"            /* For class GScript */
#include "Utils.h"             /* For GUtils */

const int ScriptDolphin::MinWait = 50;
const int ScriptDolphin::MaxWait = 230;
const int ScriptDolphin::MinSpeed = 16000;
const int ScriptDolphin::MaxSpeed = 32000;

float ScriptDolphin::ScriptWait = 1.0f;
float ScriptDolphin::ScriptSpeed = 1.0f;

Dolphin::Dolphin() {}

Dolphin::Dolphin(const MapCoords& coords, const GMobileObjectInfo* info, float y_angle, float scale)
	: MobileObject(coords, info, NULL, y_angle, scale)
{
	GGame::g_game->GameLists.dolphins.AddToFirst(this);
	State = DOLPHIN_STATE_BOB;
	AnimationTime = 0;
	Destination.Clear();
	Speed = DOLPHIN_DEFAULT_SPEED;
}

Dolphin::~Dolphin()
{
	GGame::g_game->GameLists.dolphins.Remove(this);
}

Dolphin* Dolphin::Create(const MapCoords& coords, const GMobileObjectInfo* info, float y_angle, float scale)
{
	Dolphin* dolphin = NEW(40) Dolphin(coords, info, y_angle, scale);
	dolphin->CallVirtualFunctionsForCreation(coords);
	dolphin->SetState(DOLPHIN_STATE_BOB);
	return dolphin;
}

void Dolphin::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MobileObject::CallVirtualFunctionsForCreation(coords);
	Game3dObject->SetCurrentAnim(LH3DAnim::GetPackedAnim(ANM_DOLPHIN_HEAD_BOB));
}

void Dolphin::AddToRoutePlan(RPHolder* holder, Creature* creature, int update,
                             void(__cdecl* add_function)(int object_id, Point2D position, float radius, int update))
{
}

bool32_t Dolphin::Load(GameOSFile& file)
{
	if (MobileObject::Load(file))
	{
		file.ReadIt(State);
		file.ReadIt(NextState);
		file.ReadIt(Destination);
		file.ReadIt(Transition);
		file.ReadIt(AnimationTime);
		file.ReadIt(Speed);
		return true;
	}
	return false;
}

bool32_t Dolphin::Save(GameOSFile& file)
{
	if (MobileObject::Save(file))
	{
		file.WriteIt(State);
		file.WriteIt(NextState);
		file.WriteIt(Destination);
		file.WriteIt(Transition);
		file.WriteIt(AnimationTime);
		file.WriteIt(Speed);
		return true;
	}
	return false;
}

uint32_t Dolphin::Process()
{
	if (IsAvailable())
	{
		bool processState = true;
		coords = Pos;
		AnimationTime += GGameInfo::Info.MillisecondsPerGameTurn;
		if (Transition == DOLPHIN_TRANSITION_EXIT)
		{
			if (!HasFinishedAnimation())
			{
				processState = false;
			}
			else if (DolphinStateTableEntry::StateTable[State].EntryAnimation != ANM_INVALID)
			{
				SetAnim(DolphinStateTableEntry::StateTable[State].EntryAnimation, true);
				Transition = DOLPHIN_TRANSITION_ENTRY;
				processState = false;
			}
			else
			{
				SetAnim(DolphinStateTableEntry::StateTable[State].Animation, true);
				Transition = DOLPHIN_TRANSITION_NONE;
			}
		}
		else if (Transition == DOLPHIN_TRANSITION_ENTRY)
		{
			if (!HasFinishedAnimation())
			{
				processState = false;
			}
			else
			{
				SetAnim(DolphinStateTableEntry::StateTable[State].Animation, true);
				Transition = DOLPHIN_TRANSITION_NONE;
			}
		}
		if (processState)
		{
			(this->*DolphinStateTableEntry::StateTable[State].State)();
		}
	}
	return true;
}

void Dolphin::Draw() {}

void Dolphin::PreDrawScale()
{
	if (DolphinStateTableEntry::StateTable[State].Moves && Transition == DOLPHIN_TRANSITION_NONE)
	{
		float distance =
			(float)(GetSpeed() * GGame::g_game->RenderTimeInc) / (GetScale() * DOLPHIN_SPEED_DISTANCE_SCALE);
		Game3dObject->SetCurrentCycleTime(
			MoveAnimByDist(Game3dObject->GetCurrentAnim(), Game3dObject->GetCurrentCycleTime(), distance));
		LHPoint from;
		GLandscape::ConvertMapCoordToLandscapePoint(coords, from);
		LHPoint to;
		GLandscape::ConvertMapCoordToLandscapePoint(Pos, to);
		float fraction = GGame::g_game->TurnFraction;
		float inverse = 1.0f - fraction;
		((LH3DObject*)Game3dObject)->SetPosition(from * inverse + to * fraction, GetYAngle() + HALF_PI_F, GetScale());
	}
	else
	{
		SetPositionOnMap(Game3dObject, Pos, GetYAngle() + HALF_PI_F, GetScale());
		Game3dObject->SetCurrentCycleTime(MoveAnimByTime(Game3dObject->GetCurrentAnim(),
		                                                 Game3dObject->GetCurrentCycleTime(), GGame::g_game->TimeInc));
	}
}

void Dolphin::DrawA()
{
	long lastCycleTime = Game3dObject->GetCurrentCycleTime();
	PreDrawScale();
	LHPlane plane;
	plane.Normal.Set(0.0f, -1.0f, 0.0f);
	plane.Distance = 0.0f;
	UpdateClippingPlane(&plane);
	Game3DObject* object = Game3dObject;
	object->SetColorSpecular(DOLPHIN_UNDER_WATER_COLOUR, 0);
	object->DrawCutByPlane();
	plane.Normal.Set(0.0f, 1.0f, 0.0f);
	plane.Distance = 0.0f;
	UpdateClippingPlane(&plane);
	LH3DAnim* bob = LH3DAnim::GetPackedAnim(ANM_DOLPHIN_HEAD_BOB);
	if (Game3dObject->GetCurrentAnim() == bob && lastCycleTime > Game3dObject->GetCurrentCycleTime())
	{
		LHPoint pos;
		pos = Game3dObject->matrix.GetPos();
		pos.y = DOLPHIN_RIPPLE_HEIGHT;
		unsigned long colour =
			(LandCell::g_darkness_to_color[LAND_CELL_MAX_DARKNESS] & DOLPHIN_RIPPLE_COLOUR_MASK) | DOLPHIN_RIPPLE_ALPHA;
		float angle = Random(0.0f, TWO_PI);
		for (unsigned long i = 0; i < GWATER_MAX_CIRCLES; i++)
		{
			if (!GWater::g_circle[i].IsValid())
			{
				GWater::g_circle[i].SetValid(true);
				GWater::g_circle[i].Pos.Set(pos);
				GWater::g_circle[i].Growth = DOLPHIN_RIPPLE_GROWTH;
				GWater::g_circle[i].Age = 0;
				GWater::g_circle[i].Size = 1.0f;
				GWater::g_circle[i].Aspect = 1.0f;
				GWater::g_circle[i].Frame = DOLPHIN_RIPPLE_FRAME;
				GWater::g_circle[i].Angle = angle;
				GWater::g_circle[i].Colour = colour;
				GWater::g_circle[i].AgeSpeed = 1.0f;
				GWater::g_count_activated_circle++;
				break;
			}
		}
	}
}

void Dolphin::DrawB()
{
	LH3DIsland::GetColorAndSpecular(&Game3dObject->matrix.GetPos(), &Game3dObject->color, &Game3dObject->specular);
	Game3dObject->DrawCutByPlane();
}

void Dolphin::DrawAll(bool32_t above_water)
{
	Dolphin* dolphin;
	if (above_water == true)
	{
		for (dolphin = GGame::g_game->GameLists.dolphins.Get(); dolphin != NULL; dolphin = dolphin->next.Get())
		{
			dolphin->DrawB();
		}
	}
	else
	{
		for (dolphin = GGame::g_game->GameLists.dolphins.Get(); dolphin != NULL; dolphin = dolphin->next.Get())
		{
			dolphin->DrawA();
		}
	}
}

void Dolphin::SetState(uint8_t state)
{
	long animation;
	if (DolphinStateTableEntry::StateTable[State].ExitAnimation != ANM_INVALID)
	{
		Transition = DOLPHIN_TRANSITION_EXIT;
		animation = DolphinStateTableEntry::StateTable[State].ExitAnimation;
	}
	else if (DolphinStateTableEntry::StateTable[state].EntryAnimation != ANM_INVALID)
	{
		Transition = DOLPHIN_TRANSITION_ENTRY;
		animation = DolphinStateTableEntry::StateTable[state].EntryAnimation;
	}
	else
	{
		Transition = DOLPHIN_TRANSITION_NONE;
		animation = DolphinStateTableEntry::StateTable[state].Animation;
	}
	State = state;
	SetAnim(animation, true);
	AnimationTime = 0;
}

void Dolphin::SetNextState(uint8_t state)
{
	NextState = state;
}

void Dolphin::SetStateToNextState()
{
	SetState(NextState);
}

void Dolphin::SetupMoveToPos(const MapCoords& pos, DOLPHIN_STATE state, DOLPHIN_STATE arrive_state)
{
	if (Destination.InBounds())
	{
		Destination.Set(pos);
		float angle = GUtils::ConvertGameAngleTo3D(GUtils::GetAngleFromXZ(Pos, Destination));
		if (state == DOLPHIN_STATE_MOVE_ON_TAIL)
		{
			angle += PI_F;
		}
		SetYAngle(angle);
		SetState(state);
		SetNextState(arrive_state);
	}
}

bool32_t Dolphin::Bob()
{
	return true;
}

void Dolphin::Move()
{
	uint16_t  angle = GUtils::GetAngleFromXZ(Pos, Destination);
	long      cosine = LHSinTable[angle + LH_SIN_TABLE_COSINE_OFFSET];
	long      dx = ((GetSpeed() >> 4) * cosine) >> 12;
	long      sine = LHSinTable[angle];
	long      dz = ((GetSpeed() >> 4) * sine) >> 12;
	MapCoords pos = Pos;
	if (AreWeThere(Destination, 0.0f))
	{
		pos = Destination;
		SetState(DOLPHIN_STATE_BOB);
	}
	else
	{
		pos.SetWholeX(pos.WholeX() + dx);
		pos.SetWholeZ(pos.WholeZ() + dz);
	}
	MoveMapObject(pos);
}

bool32_t Dolphin::Swim()
{
	Move();
	return true;
}

bool32_t Dolphin::Glide()
{
	return true;
}

bool32_t Dolphin::MoveOnTail()
{
	Move();
	return true;
}

bool32_t Dolphin::JumpSomersault()
{
	Move();
	return true;
}

bool32_t Dolphin::Turn180()
{
	return true;
}

DolphinStateTableEntry DolphinStateTableEntry::StateTable[DOLPHIN_STATE_COUNT] = {
	{&Dolphin::Bob, ANM_DOLPHIN_HEAD_BOB, ANM_INVALID, ANM_INVALID, false, 0},                        //
	{&Dolphin::Swim, ANM_DOLPHIN_SWIM, ANM_INVALID, ANM_INVALID, true, 1},                            //
	{&Dolphin::Glide, ANM_DOLPHIN_SWIM_GLIDE, ANM_INVALID, ANM_INVALID, true, 0},                     //
	{&Dolphin::MoveOnTail, ANM_DOLPHIN_ON_TAIL, ANM_INVALID, ANM_INVALID, true, 3},                   //
	{&Dolphin::JumpSomersault, ANM_DOLPHIN_DIVE_JUMP_SUMMERSAULT, ANM_INVALID, ANM_INVALID, true, 0}, //
	{&Dolphin::Turn180, ANM_DOLPHIN_SWIM_TURN180, ANM_INVALID, ANM_INVALID, false, 0},                //
};

int Dolphin::GetSpeed() const
{
	return Speed;
}

void Dolphin::SetSpeed(int speed)
{
	Speed = speed;
}

bool Dolphin::HasFinishedAnimation()
{
	return AnimationTime >= Game3dObject->GetCurrentAnim()->Duration;
}

void Dolphin::SetAnim(long animation, bool32_t restart)
{
	if (animation >= 0)
	{
		LH3DAnim* anim = LH3DAnim::GetPackedAnim(animation);
		if (anim != Game3dObject->GetCurrentAnim())
		{
			Game3dObject->SetCurrentAnim(anim);
			if (restart)
			{
				Game3dObject->SetCurrentCycleTime(0);
			}
		}
	}
}

ScriptDolphin::ScriptDolphin() {}

ScriptDolphin::ScriptDolphin(const MapCoords& coords, const GMobileObjectInfo* info, float y_angle, float scale)
	: Dolphin(coords, info, y_angle, scale)
{
	MovingRandomly = false;
	From.Clear();
	To.Clear();
	WaitTime = 0;
}

ScriptDolphin::~ScriptDolphin() {}

ScriptDolphin* ScriptDolphin::Create(const MapCoords& coords, const GMobileObjectInfo* info, float y_angle, float scale)
{
	ScriptDolphin* dolphin = NEW(430) ScriptDolphin(coords, info, y_angle, scale);
	dolphin->CallVirtualFunctionsForCreation(coords);
	dolphin->SetState(DOLPHIN_STATE_BOB);
	return dolphin;
}

void ScriptDolphin::MoveRandomlyBetween(const MapCoords& from, const MapCoords& to)
{
	MovingRandomly = true;
	From = from;
	To = to;
	SetupMoveToPos(From, GetRandomState(), DOLPHIN_STATE_BOB);
}

uint32_t ScriptDolphin::Process()
{
	Pos.SetAltitude(0.0f);
	Dolphin::Process();
	if (MovingRandomly)
	{
		if (AreWeThere(To, 0.0f))
		{
			WaitTime++;
			if (WaitTime >= GetRandomWait())
			{
				WaitTime = 0;
				SetSpeed(GetRandomSpeed());
				SetupMoveToPos(From, GetRandomState(), DOLPHIN_STATE_BOB);
			}
		}
		else if (AreWeThere(From, 0.0f))
		{
			WaitTime++;
			if (WaitTime >= GetRandomWait())
			{
				WaitTime = 0;
				SetSpeed(GetRandomSpeed());
				SetupMoveToPos(To, GetRandomState(), DOLPHIN_STATE_BOB);
			}
		}
	}
	CheckCollisionWithAmmo();
	return true;
}

DOLPHIN_STATE ScriptDolphin::GetRandomState()
{
	long total = 0;
	int  i;
	for (i = 0; i < DOLPHIN_STATE_COUNT; i++)
	{
		total += DolphinStateTableEntry::StateTable[i].Weight;
	}
	long value = GAME_RAND(483, total);
	for (i = 0; i < DOLPHIN_STATE_COUNT; i++)
	{
		value -= DolphinStateTableEntry::StateTable[i].Weight;
		if (value < 0)
		{
			return (DOLPHIN_STATE)i;
		}
	}
	return DOLPHIN_STATE_SWIM;
}

int ScriptDolphin::GetRandomWait()
{
	float value = GAME_FLOAT_RAND(498, 1.0f);
	return (MinWait - (int)(value * value * (MinWait - MaxWait))) * ScriptWait;
}

int ScriptDolphin::GetRandomSpeed()
{
	float value = GAME_FLOAT_RAND(508, 1.0f);
	return (MinSpeed - (int)(value * (MinSpeed - MaxSpeed))) * ScriptSpeed;
}

bool32_t ScriptDolphin::Load(GameOSFile& file)
{
	if (MobileObject::Load(file))
	{
		file.ReadIt(MovingRandomly);
		file.ReadIt(From);
		file.ReadIt(To);
		file.ReadIt(WaitTime);
		file.ReadIt(ScriptWait);
		file.ReadIt(ScriptSpeed);
		return true;
	}
	return false;
}

bool32_t ScriptDolphin::Save(GameOSFile& file)
{
	if (MobileObject::Save(file))
	{
		file.WriteIt(MovingRandomly);
		file.WriteIt(From);
		file.WriteIt(To);
		file.WriteIt(WaitTime);
		file.WriteIt(ScriptWait);
		file.WriteIt(ScriptSpeed);
		return true;
	}
	return false;
}

bool32_t ScriptDolphin::CheckCollisionWithAmmo()
{
	for (Cannon* cannon = GGame::g_game->GameLists.cannons.Get(); cannon != NULL; cannon = cannon->next.Get())
	{
		for (LHLinkedNode<MobileStatic*>* node = cannon->Ammo.GetStart(); node != NULL; node = node->next.Get())
		{
			LHPoint ammoPos;
			GLandscape::ConvertMapCoordToLandscapePoint(node->payload->Pos, ammoPos);
			static float dolphinRadius = 4.0f;
			static float ammoRadius = 8.0f;
			LHPoint      delta = Game3dObject->matrix.GetPos();
			delta -= ammoPos;
			float distance = ammoRadius + dolphinRadius;
			if (delta.x * delta.x + delta.y * delta.y + delta.z * delta.z < distance * distance)
			{
				GGame::g_game->script->SetHitObject(this, node->payload);
				for (int i = 0; i < SCRIPT_DOLPHIN_SPLASH_DROPS; i++)
				{
					WaterDrop::Create(*(LHPoint*)&node->payload->Game3dObject->matrix._41, LHPoint(0.0f, 0.0f, 0.0f),
					                  SCRIPT_DOLPHIN_SPLASH_DROP_LIFE, SCRIPT_DOLPHIN_SPLASH_DROP_SIZE,
					                  SCRIPT_DOLPHIN_SPLASH_DROP_SPREAD, SCRIPT_DOLPHIN_SPLASH_DROP_TYPE);
				}
				return true;
			}
		}
	}
	return false;
}

#endif
