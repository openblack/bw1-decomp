#ifdef VERSION_BW1WCI

#include "CreatureIslesBuilding.h"

CreatureIslesBuilding* CreatureIslesBuilding::First;
LH3DObject*            CreatureIslesBuilding::TotemObject;

#include <math.h>   /* For cos, sin */
#include <stdio.h>  /* For sprintf */
#include <string.h> /* For _stricmp, memset, strlen */

#include <Lionhead/LH3DLib/development/LH3DIsland.h>                /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DMath.h>                  /* For TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DMeshVertices.h>          /* For LH3DMesh::GetVerticesCount */
#include <Lionhead/LH3DLib/development/LH3DStaticMorphableObject.h> /* For class LH3DStaticMorphableObject */
#include <Lionhead/LH3DLib/development/LH3DTech.h>                  /* For LH3DTech::GetGameTimeInc */
#include <Lionhead/LH3DLib/development/RPHolder.h>                  /* For struct RPHolder */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                            /* For NEW */

#include "CameraExclusion.h"           /* For struct CameraExclusion */
#include "CreatureIslesBuildingInfo.h" /* For class GCreatureIslesBuldingsInfo */
#include "Game.h"                      /* For GGame::g_game */
#include "Game3DObject.h"              /* For class Game3DObject */
#include "GameOSFile.h"                /* For class GameOSFile */
#include "HelpSystem.h"                /* For HelpSystem::SendFOVObject */
#include "Interface.h"                 /* For GInterface::SendObjectDrawCollision */
#include "Script.h"                    /* For SCRIPT_FEATURE_COMMANDS_CREATE_CREATURE_ISLES_BUILDING */
#include "Setup.h"                     /* For GSetup::WriteToFile */

GCreatureIslesBuldingsInfo GCreatureIslesBuldingsInfo::Infos[CREATURE_ISLES_BUILDINGS_INFO_LAST];

// BW1WCI 00a4d66c BW1MCI119 01a53820
static MESH_LIST TotemMeshes[DOJO_TOTEM_COUNT] = {
	MSH_B_DOJO_COW,        //
	MSH_B_DOJO_WOLF,       //
	MSH_B_DOJO_GORILLA,    //
	MSH_B_DOJO_POLAR_BEAR, //
	MSH_B_DOJO_CHICK,      //
	MSH_B_DOJO_LION,       //
	MSH_B_DOJO_SHEEP,      //
	MSH_B_DOJO_APE,        //
	MSH_B_DOJO_TIGER,      //
	MSH_B_DOJO_TORTOISE,   //
	MSH_B_DOJO_RHINO,      //
	MSH_B_DOJO_MANDRILL,   //
	MSH_B_DOJO_ZEBRA,      //
	MSH_B_DOJO_CROC,       //
	MSH_B_DOJO_BEAR,       //
	MSH_B_DOJO_LEOPARD,    //
	MSH_B_DOJO_CHIMP,      //
	MSH_B_DOJO_HORSE,      //
};

CreatureIslesBuilding::CreatureIslesBuilding()
{
	memset(TotemRaised, 0, sizeof(TotemRaised));
	Next = First;
	First = this;
}

CreatureIslesBuilding::CreatureIslesBuilding(const MapCoords& coords, const GCreatureIslesBuldingsInfo* info,
                                             float y_angle, float scale)
	: Feature(coords, info, y_angle, scale, 1.0f, false)
{
	memset(TotemRaised, 0, sizeof(TotemRaised));
	Next = First;
	First = this;
}

CreatureIslesBuilding::~CreatureIslesBuilding()
{
	CreatureIslesBuilding* previous = NULL;
	CreatureIslesBuilding* building = First;
	while (building != NULL && building != this)
	{
		previous = building;
		building = building->Next;
	}
	if (building != NULL)
	{
		if (previous == NULL)
		{
			First = Next;
		}
		else
		{
			previous->Next = Next;
		}
	}
}

CreatureIslesBuilding* CreatureIslesBuilding::Create(const MapCoords& coords, const GCreatureIslesBuldingsInfo* info,
                                                     float y_angle, float scale)
{
	CreatureIslesBuilding* building = NEW(86) CreatureIslesBuilding(coords, info, y_angle, scale);
	building->CallVirtualFunctionsForCreation(coords);
	return building;
}

void CreatureIslesBuilding::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Feature::CallVirtualFunctionsForCreation(coords);
	Game3dObject->UpdateMelting();
	if (IsStadium())
	{
		LH3DStaticMorphableObject* object = (LH3DStaticMorphableObject*)(LH3DObject*)Game3dObject;
		memset(object->LandAltitudes, 0, object->GetMesh()->GetVerticesCount() * sizeof(float));
	}
	Game3dObject->importance = CREATURE_ISLES_BUILDING_IMPORTANCE;
	Game3dObject->SetDisappear(false);
	if (IsStadium())
	{
		Exclusion = CameraExclusion::CreateDome(CAMERA_EXCLUSION_ID_STADIUM, *(LHPoint*)&Game3dObject->matrix._41,
		                                        STADIUM_CAMERA_EXCLUSION_RADIUS, STADIUM_CAMERA_EXCLUSION_HEIGHT);
	}
	else
	{
		LHPoint point(0.0f, 0.0f, DOJO_CAMERA_EXCLUSION_Z);
		Game3dObject->matrix.TransformPoint(point);
		Exclusion = CameraExclusion::CreateDome(CAMERA_EXCLUSION_ID_DOJO, point, DOJO_CAMERA_EXCLUSION_RADIUS,
		                                        DOJO_CAMERA_EXCLUSION_HEIGHT);
	}
	if (Exclusion != NULL)
	{
		Exclusion->Saved = false;
	}
}

uint32_t CreatureIslesBuilding::SaveObject(LHOSFile& file, const MapCoords* origin)
{
	const bool32_t shouldSave = CheckAndSetSaved();
	if (shouldSave)
	{
		char commandText[200];
		char coordText[100];
		char infoText[100];

		MapCoords   relativePos = (origin != NULL) ? (Pos - *origin) : Pos;
		const float scale = GetScale();
		const float yAngle = GetYAngle();
		sprintf(commandText, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_CREATURE_ISLES_BUILDING),
		        relativePos.ConvertToText(coordText), GetInfoText(infoText), (int)(yAngle * SCRIPT_SAVE_FLOAT_SCALE),
		        (int)(scale * SCRIPT_SAVE_FLOAT_SCALE));
		GSetup::WriteToFile(this, file, commandText, strlen(commandText));
	}
	return shouldSave;
}

void CreatureIslesBuilding::DrawAll()
{
	for (CreatureIslesBuilding* building = First; building != NULL; building = building->Next)
	{
		building->Draw2();
	}
}

void CreatureIslesBuilding::Draw2()
{
	if (IsDojo())
	{
		LHMatrix matrix;
		float    angle = 0.0f;
		GetWorldMatrix(&matrix);
		float scale = GetScale();
		for (int i = 0; i < DOJO_TOTEM_COUNT; i++)
		{
			if (TotemRaised[i] != 0.0f)
			{
				TotemRaised[i] += LH3DTech::GetGameTimeInc() * TOTEM_RAISE_SPEED;
				if (TotemRaised[i] >= 1.0f)
				{
					TotemRaised[i] = 1.0f;
				}
				if (TotemObject == NULL)
				{
					TotemObject = LH3DObject::Create(LH3DObject::STATIC);
					TotemObject->SetDynamicLighting(true);
				}
				TotemObject->SetMesh(LH3DMesh::GetPackedMesh(TotemMeshes[i]), NULL, NULL);
				LHPoint point((float)cos(angle) * TOTEM_CIRCLE_RADIUS, 0.0f, (float)sin(angle) * TOTEM_CIRCLE_RADIUS);
				matrix.TransformPoint(point);
				point.y = LH3DIsland::GetAltitude(point);
				point.y += (TOTEM_TOP_HEIGHT - (1.0f - TotemRaised[i]) * TOTEM_RAISE_HEIGHT) * scale;
				TotemObject->SetPosition(point, angle + GetYAngle() - HALF_PI_F, scale);
				TotemObject->color = Game3dObject->color;
				TotemObject->specular = Game3dObject->specular;

				LH3DObject* object = TotemObject;
				int         snowLevel = object->SnowLevel;
				if (object->Flags2 & LH3D_OBJECT_FLAGS2_NOT_AFFECTED_BY_SNOW)
				{
					object->SetSnowlevel(0);
				}
				else
				{
					if (!(object->Flags2 & LH3D_OBJECT_FLAGS2_OUT_OF_MAP))
					{
						object->SetSnowlevel(object->matrix.GetPos());
					}
					int step = (int)LH3DTech::g_game_time_inc >> 4;
					if (object->SnowLevel > snowLevel + step)
					{
						object->SetSnowlevel(snowLevel + step);
					}
					if (object->SnowLevel < snowLevel - step)
					{
						object->SetSnowlevel(snowLevel - step);
					}
				}
				object->AddDrawing();
				if (LH3DObject::g_b_last_on_screen)
				{
					GGame::g_game->help_system->SendFOVObject(this, LH3DObject::g_last_distance);
					if (LH3DObject::g_last_selected_box)
					{
						GGame::g_game->MyInterface()->SendObjectDrawCollision(this, 0.0f, object);
					}
				}
			}
			angle += TOTEM_ANGLE_STEP;
		}
	}
	Feature::Draw();
}

void CreatureIslesBuilding::AddToRoutePlan(RPHolder* holder, Creature* creature, bool32_t update,
                                           void(__cdecl* add_function)(int, Point2D, float, int))
{
	LHMatrix matrix;
	GetWorldMatrix(&matrix);
	float scale = GetScale();
	if (IsDojo())
	{
		LHPoint point;
		float   angle = 0.0f;
		for (int i = 0; i < DOJO_TOTEM_COUNT; i++)
		{
			point.Set((float)cos(angle) * TOTEM_CIRCLE_RADIUS, 0.0f, (float)sin(angle) * TOTEM_CIRCLE_RADIUS);
			matrix.TransformPoint(point);
			holder->AddObject((int)this, Point2D(point.x, point.z), scale * TOTEM_ROUTE_RADIUS, update);
			angle += TOTEM_ANGLE_STEP;
		}

		point.Set(-DOJO_GATE_POST_X, 0.0f, DOJO_GATE_POST_Z);
		matrix.TransformPoint(point);
		holder->AddObject((int)this, Point2D(point.x, point.z), scale * TOTEM_ROUTE_RADIUS, update);

		point.Set(DOJO_GATE_POST_X, 0.0f, DOJO_GATE_POST_Z);
		matrix.TransformPoint(point);
		holder->AddObject((int)this, Point2D(point.x, point.z), scale * TOTEM_ROUTE_RADIUS, update);

		point.Set(0.0f, 0.0f, DOJO_PORCH_Z);
		matrix.TransformPoint(point);
		holder->AddObject((int)this, Point2D(point.x, point.z), scale * DOJO_PORCH_ROUTE_RADIUS, update);

		point.Set(0.0f, 0.0f, DOJO_HALL_FRONT_Z);
		matrix.TransformPoint(point);
		holder->AddObject((int)this, Point2D(point.x, point.z), scale * DOJO_HALL_ROUTE_RADIUS, update);

		point.Set(0.0f, 0.0f, DOJO_HALL_BACK_Z);
		matrix.TransformPoint(point);
		holder->AddObject((int)this, Point2D(point.x, point.z), scale * DOJO_HALL_ROUTE_RADIUS, update);
	}
	else
	{
		float angle = STADIUM_ROUTE_ANGLE_STEP;
		int   i;
		for (i = 0; i < STADIUM_ROUTE_POINTS; i++)
		{
			if (i != STADIUM_FRONT_GAP_FIRST && i != STADIUM_FRONT_GAP_LAST && i != STADIUM_FRONT_GAP_FIRST + 1 &&
			    i != STADIUM_FRONT_GAP_FIRST + 2 && i != STADIUM_FRONT_GAP_FIRST + 3 && i != STADIUM_BACK_GAP_FIRST &&
			    i != STADIUM_BACK_GAP_FIRST + 1 && i != STADIUM_BACK_GAP_FIRST + 2 && i != STADIUM_BACK_GAP_FIRST + 3 &&
			    i != STADIUM_BACK_GAP_LAST)
			{
				LHPoint point((float)cos(angle) * STADIUM_ROUTE_RADIUS_X, 0.0f,
				              (float)sin(angle) * STADIUM_ROUTE_RADIUS_Z + STADIUM_ROUTE_CENTRE_Z);
				matrix.TransformPoint(point);
				holder->AddObject((int)this, Point2D(point.x, point.z), scale * STADIUM_WALL_ROUTE_RADIUS, update);
			}
			angle += STADIUM_ROUTE_ANGLE_STEP;
		}

		LHPoint start(0.0f, 0.0f, STADIUM_BARRIER_START_Z);
		LHPoint direction(0.0f, 0.0f, 1.0f);
		float   distance = 0.0f;
		for (i = 0; i < STADIUM_BARRIER_POINTS; i++)
		{
			LHPoint point(start.x + direction.x * distance, start.y + direction.y * distance,
			              start.z + direction.z * distance);
			distance += STADIUM_BARRIER_STEP;
			matrix.TransformPoint(point);
			holder->AddObject((int)this, Point2D(point.x, point.z), scale * STADIUM_BARRIER_ROUTE_RADIUS, update);
		}

		LHPoint corner;
		corner.x = STADIUM_BACK_RIGHT_CORNER_X;
		corner.y = 0.0f;
		corner.z = STADIUM_BACK_RIGHT_CORNER_Z;
		matrix.TransformPoint(corner);
		holder->AddObject((int)this, Point2D(corner.x, corner.z), scale * STADIUM_CORNER_ROUTE_RADIUS, update);

		corner.x = STADIUM_BACK_LEFT_CORNER_X;
		corner.y = 0.0f;
		corner.z = STADIUM_BACK_LEFT_CORNER_Z;
		matrix.TransformPoint(corner);
		holder->AddObject((int)this, Point2D(corner.x, corner.z), scale * STADIUM_CORNER_ROUTE_RADIUS, update);

		corner.x = STADIUM_FRONT_LEFT_CORNER_X;
		corner.y = 0.0f;
		corner.z = STADIUM_FRONT_LEFT_CORNER_Z;
		matrix.TransformPoint(corner);
		holder->AddObject((int)this, Point2D(corner.x, corner.z), scale * STADIUM_CORNER_ROUTE_RADIUS, update);

		corner.x = STADIUM_FRONT_RIGHT_CORNER_X;
		corner.y = 0.0f;
		corner.z = STADIUM_FRONT_RIGHT_CORNER_Z;
		matrix.TransformPoint(corner);
		holder->AddObject((int)this, Point2D(corner.x, corner.z), scale * STADIUM_CORNER_ROUTE_RADIUS, update);
	}
}

CREATURE_ISLES_BUILDINGS_INFO CreatureIslesBuilding::GetInfoFromText(char* text)
{
	int index = 0;
	for (GCreatureIslesBuldingsInfo* info = GCreatureIslesBuldingsInfo::Infos;
	     info < &GCreatureIslesBuldingsInfo::Infos[CREATURE_ISLES_BUILDINGS_INFO_LAST]; info++)
	{
		if (_stricmp(text, info->GetInfoText()) == 0)
		{
			return (CREATURE_ISLES_BUILDINGS_INFO)index;
		}
		index++;
	}
	return CREATURE_ISLES_BUILDINGS_INFO_LAST;
}

bool32_t CreatureIslesBuilding::Load(GameOSFile& file)
{
	if (MultiMapFixed::Load(file))
	{
		if (GameOSFile::ReadEnabled)
		{
			uint32_t count;
			file.ReadIt(count);
			for (uint32_t i = 0; i < count; i++)
			{
				file.ReadIt(TotemRaised[i]);
			}
		}
		return true;
	}
	return false;
}

bool32_t CreatureIslesBuilding::Save(GameOSFile& file)
{
	if (MultiMapFixed::Save(file))
	{
		uint32_t count = DOJO_TOTEM_COUNT;
		if (GameOSFile::WriteEnabled)
		{
			file.WriteIt(count);
			for (uint32_t i = 0; i < count; i++)
			{
				file.WriteIt(TotemRaised[i]);
				if (!GameOSFile::WriteEnabled)
				{
					break;
				}
			}
		}
		return true;
	}
	return false;
}

LH3DObject::ObjectType CreatureIslesBuilding::Get3DType()
{
	return LH3DObject::MORPHABLE;
}

bool32_t CreatureIslesBuilding::IsDojo()
{
	LH3DMesh* mesh = Game3dObject->GetMesh();
	if (mesh != NULL)
	{
		return mesh == LH3DMesh::GetPackedMesh(MSH_B_CREATURE_DOJO);
	}
	return false;
}

bool32_t CreatureIslesBuilding::IsStadium()
{
	LH3DMesh* mesh = Game3dObject->GetMesh();
	if (mesh != NULL)
	{
		return mesh == LH3DMesh::GetPackedMesh(MSH_B_CREATURE_STADIUM_2_5);
	}
	return false;
}

void CreatureIslesBuilding::RaiseTotem(long totem)
{
	if (totem < 0)
	{
		totem = 0;
	}
	else if (totem >= DOJO_TOTEM_COUNT)
	{
		totem = DOJO_TOTEM_COUNT - 1;
	}
	TotemRaised[totem] = TOTEM_RAISE_START;
}

SCRIPT_OBJECT_TYPE CreatureIslesBuilding::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_CREATURE_ISLE_BUILDING;
}

void CreatureIslesBuilding::ToBeDeleted(bool32_t delete_now)
{
	if (Exclusion != NULL)
	{
		CameraExclusion::Remove(Exclusion);
		Exclusion = NULL;
	}
	MultiMapFixed::ToBeDeleted(delete_now);
}

#endif
