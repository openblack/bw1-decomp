#include "MapCoordsMeters.h" /* For MapCoords::MetersX */
#include "GameTimeConstants.h"
#include "Whale.h"

#include "Game.h"         /* For GGame::g_game */
#include "Game3DObject.h" /* For class Game3DObject */
#include "Landscape.h"    /* For GLandscape */

#include <Lionhead/LH3DLib/development/ExtraBone.h>  /* For struct ExtraBone */
#include <Lionhead/LH3DLib/development/LH3DAnim.h>   /* For struct LH3DAnim */
#include <Lionhead/LH3DLib/development/LH3DDivers.h> /* For UpdateClippingPlane */
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For struct LandCell */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For LH3DMath::GetYAngle */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>   /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DTech.h>   /* For LH3DTech::GetGameTimeInc */
#include <Lionhead/LH3DLib/development/LHPlane.h>    /* For struct LHPlane */
#include <Lionhead/LH3DLib/development/Water.h>      /* For GWater */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */

Whale::Whale(const MapCoords& coords, const GMobileObjectInfo* info, Object* parent, float y_angle, float scale)
	: MobileObject(coords, info, parent, y_angle, scale)
{
	Heading = y_angle;
	Speed = 0.0f;
	GGame::g_game->GameLists.whales.AddToFirst(this);
}

void Whale::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.whales.Remove(this);
	MobileObject::ToBeDeleted(false);
}

Whale* Whale::Create(const MapCoords& coords, const GMobileObjectInfo* info, Object* parent, float y_angle, float scale)
{
	Whale* whale = NEW(42) Whale(coords, info, parent, y_angle, scale);
	if (whale != NULL)
	{
		whale->CallVirtualFunctionsForCreation(*(const MapCoords*)NULL);
	}
	return whale;
}

void Whale::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	SetScale(GetScale() * WHALE_SCALE);
	InitialiseIsFixedForMapList();
	Game3dObject = (Game3DObject*)LH3DObject::Create(LH3DObject::ANIMATED);
	Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(MSH_SHARK_BONED), NULL, NULL);
	SetPositionOnMap(Game3dObject, Pos, GetYAngle(), WHALE_SCALE);
	Game3dObject->SetDynamicLighting(true);
	Game3dObject->SetCurrentAnim(LH3DAnim::GetPackedAnim(ANM_SHARK_BONED_SWIM));
	Speed = 0.0f;
	Heading = 0.0f;
}

void Whale::Draw()
{
	Game3dObject->SetColorSpecular(LandCell::g_darkness_to_color[LAND_CELL_MAX_DARKNESS], 0);
	Game3dObject->DrawCutByPlane();
}

void Whale::PreDraw()
{
	long      inc = LH3DTech::GetGameTimeInc();
	long      frame = Game3dObject->GetCurrentCycleTime();
	LH3DAnim* anim = Game3dObject->GetCurrentAnim();
	Game3dObject->SetCurrentCycleTime(anim->IsCyclic() ? (inc + frame) % anim->Duration
	                                                   : min(anim->Duration - 1, inc + frame));

	float dx = Pos.MetersX() - coords.MetersX();
	float dz = Pos.MetersZ() - coords.MetersZ();
	float distance = sqrt(dx * dx + dz * dz);
	float angle;
	if (coords == Pos)
	{
		angle = Heading;
	}
	else
	{
		angle = LH3DMath::GetYAngle(&LHPoint(Pos.MetersX() - coords.MetersX(), 0.0f, Pos.MetersZ() - coords.MetersZ()));
	}

	LHPoint from;
	LHPoint to;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, from);
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, to);
	float   fraction = GGame::g_game->TurnFraction;
	float   inverse = 1.0f - fraction;
	LHPoint interpolated = from * inverse + to * fraction;
	LHPoint pos = from * inverse + to * fraction;
	((LH3DObject*)Game3dObject)->SetPosition(pos, angle, GetScale());
	Heading = angle;

	LHPlane plane;
	plane.Normal.Set(0.0f, -1.0f, 0.0f);
	plane.Distance = 0.0f;
	UpdateClippingPlane(&plane);
	Game3DObject* object = Game3dObject;
	object->SetColorSpecular(WHALE_COLOUR, 0);
	object->DrawCutByPlane();
	ExtraBone* bones = (ExtraBone*)object->GetMesh()->GetExtraBoneData();
	LHMatrix   matrix = LH3DMesh::GetListMatrix()[bones->BoneIndex[0]];
	matrix.PreMultiply(bones->Matrix[0]);
	{
		LHPoint spray;
		spray = LHPoint(&matrix.GetPos());
		Spray(&spray);
	}
	plane.Normal.Set(0.0f, 1.0f, 0.0f);
	plane.Distance = 0.0f;
	UpdateClippingPlane(&plane);
}

void Whale::PreDrawAll()
{
	for (Whale* whale = GGame::g_game->GameLists.whales.Get(); whale != NULL; whale = whale->next.Get())
	{
		whale->PreDraw();
	}
}

void Whale::ProcessAll()
{
	for (Whale* whale = GGame::g_game->GameLists.whales.Get(); whale != NULL; whale = whale->next.Get())
	{
		whale->Process();
	}
}

void Whale::Spray(LHPoint* pos)
{
	static long sprayTimer = 0;
	if (sprayTimer > WHALE_SPRAY_INTERVAL)
	{
		sprayTimer %= WHALE_SPRAY_INTERVAL;
		LHPoint start = *pos;
		start.y = 0.0f;
		float angle = Heading;
		for (unsigned long i = 0; i < GWATER_MAX_CIRCLES; i++)
		{
			if (!GWater::g_circle[i].IsValid())
			{
				GWater::g_circle[i].SetValid(true);
				GWater::g_circle[i].Pos.Set(start);
				GWater::g_circle[i].Growth = WHALE_SPRAY_GROWTH;
				GWater::g_circle[i].Age = 0;
				GWater::g_circle[i].Size = 1.0f;
				GWater::g_circle[i].Aspect = WHALE_SPRAY_ASPECT;
				GWater::g_circle[i].Frame = WHALE_SPRAY_FRAME;
				GWater::g_circle[i].Angle = angle;
				GWater::g_circle[i].Colour = WHALE_SPRAY_COLOUR;
				GWater::g_circle[i].AgeSpeed = WHALE_SPRAY_AGE_SPEED;
				GWater::g_count_activated_circle++;
				break;
			}
		}
	}
	sprayTimer += GGame::g_game->RenderTimeInc;
}

uint32_t Whale::Process()
{
	coords = Pos;
	return true;
}

void Whale::ResolveLoad()
{
	Object::ResolveLoad();
}

bool32_t Whale::Load(GameOSFile& file)
{
	return MobileObject::Load(file) != false;
}

bool32_t Whale::Save(GameOSFile& file)
{
	return MobileObject::Save(file) != false;
}
