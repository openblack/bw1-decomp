#include "LandFeature.h"

#include "Game.h"
#include "Game3DObject.h"
#include "Map.h"
#include "Object.h"
#include "ScriptMarker.h"
#include "SoundTag.h"
#include "Waterfall.h"

#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DJustFootPrint.h>
#include <Lionhead/LH3DLib/development/LH3DMapCoords.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DMeshFootprint.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DTShadow.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/Water.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <chlasm/AllMeshes.h>

static Object*               s_object;
static MapCell*              s_cell;
static unsigned long         s_big_square_z;
static unsigned long         s_big_square_x;
static long                  s_z;
static long                  s_x;
static unsigned long         s_unused0;
static unsigned long         s_unused1;
bool32_t                     ForceMinimumNearClipping;
static LH3DObject*           s_worm_hole;
static LH3DObject*           s_worm;
static unsigned long         s_unused2;
static LHPoint               s_worm_pos(0.0f, 0.0f, 0.0f);
static long                  s_x_start;
static long                  s_x_end;
static long                  s_z_start;
static long                  s_z_end;
static long                  s_unused3 = 128;
static long                  s_unused4 = 5;
static long                  s_unused5 = 1;
static long                  s_unused6 = 1;
static long                  s_unused7 = -1;
static float                 s_unused8 = 3.5f;
float                        CameraFieldOfView = 1.2217305f;
static float                 s_unused9 = 14.0f;
static ENUM_BIG_SQUARE_STATE s_state = ENUM_BIG_SQUARE_STATE_LAST;

void __fastcall EnumLH3DObjectOnBigSquare::Init(unsigned long x, unsigned long z)
{
	bool32_t clearFlags = true;
	s_big_square_x = x % ENUM_BIG_SQUARE_COUNT;
	s_big_square_z = z % ENUM_BIG_SQUARE_COUNT;
	s_z_start = s_big_square_z * ENUM_BIG_SQUARE_CELLS - ENUM_BIG_SQUARE_BORDER;
	s_x_start = s_big_square_x * ENUM_BIG_SQUARE_CELLS - ENUM_BIG_SQUARE_BORDER;
	s_z_end = s_z_start + ENUM_BIG_SQUARE_SPAN;
	s_x_end = s_x_start + ENUM_BIG_SQUARE_SPAN;
	if (s_z_start < 0)
	{
		s_z_start = 0;
	}
	if (s_x_start < 0)
	{
		s_x_start = 0;
	}
	s_z_end = min(ENUM_BIG_SQUARE_LAST_CELL, s_z_end);
	s_x_end = min(ENUM_BIG_SQUARE_LAST_CELL, s_x_end);
	for (;;)
	{
		s_state = ENUM_BIG_SQUARE_STATE_FIRST_FIXED;
		s_unused0 = 0;
		s_unused1 = 0;
		s_x = s_x_start;
		s_z = s_z_start;
		s_object = NULL;
		s_cell = GGame::g_game->map.ToMap(s_x, s_z);
		if (!clearFlags)
		{
			break;
		}
		clearFlags = false;
		for (LH3DObject* object = GetNext(); object != NULL; object = GetNext())
		{
			object->SetEnumFlag(false);
		}
	}
}

void EnumLH3DObjectOnBigSquare::GetNextMapCell()
{
	s_z++;
	if (s_z > s_z_end)
	{
		s_z = s_z_start;
		s_x++;
	}
	if (s_x > s_x_end)
	{
		s_cell = NULL;
		return;
	}
	s_object = NULL;
	s_cell = GGame::g_game->map.ToMap(s_x, s_z);
}

LH3DObject* EnumLH3DObjectOnBigSquare::GetNext()
{
	for (;;)
	{
		switch (s_state)
		{
		case ENUM_BIG_SQUARE_STATE_FIRST_FIXED:
			s_object = s_cell->FirstObjectFixed;
			s_state = ENUM_BIG_SQUARE_STATE_FIXED;
			break;
		case ENUM_BIG_SQUARE_STATE_FIXED:
#ifdef VERSION_BW1W100
			if (s_object != NULL)
#else
			if (s_object != NULL && (s_object->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
#endif
			{
				if (s_object->Game3dObject != NULL)
				{
					LH3DObject* object = s_object->Game3dObject;
					s_object = s_object->GetMapChild(*s_cell);
					return object;
				}
				s_object = s_object->GetMapChild(*s_cell);
			}
			else
			{
				s_object = s_cell->FirstObjectMobile;
				s_state = ENUM_BIG_SQUARE_STATE_MOBILE;
			}
			break;
		case ENUM_BIG_SQUARE_STATE_MOBILE:
			if (s_object != NULL)
			{
				if (s_object->Game3dObject != NULL)
				{
					LH3DObject* object = s_object->Game3dObject;
					s_object = s_object->GetMapChild(*s_cell);
					return object;
				}
				s_object = s_object->GetMapChild(*s_cell);
			}
			else
			{
				GetNextMapCell();
				s_state = s_cell != NULL ? ENUM_BIG_SQUARE_STATE_FIRST_FIXED : ENUM_BIG_SQUARE_STATE_FINISHED;
			}
			break;
		case ENUM_BIG_SQUARE_STATE_FINISHED:
			return NULL;
		default:
			return NULL;
		}
	}
}

void __fastcall LandFeature::DrawWorm(LHPoint* pos)
{
	pos->y = LH3DIsland::GetAltitude(LH3DMapCoords(pos->x, pos->z));
	if (s_worm == NULL)
	{
		s_worm_hole = LH3DObject::Create(LH3DObject::STATIC);
		s_worm_hole->SetMesh(LH3DMesh::GetPackedMesh(MSH_Z_APPLE_BARREL), NULL, NULL);
		s_worm_hole->SetDynamicLighting(true);
		s_worm = LH3DObject::Create(LH3DObject::ANIMATED);
		s_worm->SetMesh(LH3DMesh::GetPackedMesh(MSH_A_WORM), NULL, NULL);
		s_worm->SetDynamicLighting(true);
		s_worm->SetCurrentAnim(LH3DAnim::GetPackedAnim(ANM_A_WORM));
		s_worm->importance = 1.0f;
	}
	s_worm_hole->SetPosition(*pos, 0.0f, 1.0f);
	s_worm_hole->GetChimneyPos(&s_worm_pos);
	s_worm->SetPosition(s_worm_pos, 0.0f, 1.0f);
	long      timeInc = GGame::g_game->TimeInc;
	long      time = s_worm->GetCurrentCycleTime();
	LH3DAnim* anim = s_worm->GetCurrentAnim();
	s_worm->SetCurrentCycleTime(anim->IsCyclic() ? (time + timeInc) % anim->Duration
	                                             : min(anim->Duration - 1, time + timeInc));
	LH3DIsland::GetColorAndSpecularWithFog(&s_worm_hole->matrix.GetPos(), &s_worm_hole->color, &s_worm_hole->specular);
	s_worm->color = s_worm_hole->color;
	s_worm->specular = s_worm_hole->specular;
	s_worm_hole->AddDrawing();
	s_worm->AddDrawing();
}

float LandFeature::GetNearClipping()
{
	if (ForceMinimumNearClipping)
	{
		return LAND_FEATURE_NEAR_CLIPPING_FORCED;
	}
	LHPoint       pos = LH3DTech::g_camera.pos;
	LH3DMapCoords coords(pos.x, pos.z);
	float         height = LH3DTech::g_camera.pos.y - LH3DIsland::GetAltitude(coords);
	if (height <= 0.0f)
	{
		return LAND_FEATURE_NEAR_CLIPPING_MIN;
	}
	if (height > LAND_FEATURE_NEAR_CLIPPING_MAX_HEIGHT)
	{
		return LAND_FEATURE_NEAR_CLIPPING_MAX;
	}
	return (height / LAND_FEATURE_NEAR_CLIPPING_MAX_HEIGHT) * LAND_FEATURE_NEAR_CLIPPING_RANGE +
	       LAND_FEATURE_NEAR_CLIPPING_MIN;
}

void RequestChangeTexture(Object* object)
{
	if (object == NULL || object->Game3dObject == NULL)
	{
		return;
	}
	Game3DObject* game3dObject = object->Game3dObject;
	LHMatrix      matrix = game3dObject->matrix;
	float         scale = object->GetScale();
	float         yAngle = object->GetYAngle();
	Game3DObject* object3d = object->Game3dObject;
	{
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(object->Pos, point);
		object3d->LH3DObject::SetPosition(point, yAngle, scale);
	}
	RequestChangeTexture(game3dObject);
	game3dObject->matrix = matrix;
}

void RequestChangeTexture(LH3DObject* object)
{
	if (!LH3DIsland::g_b_already_drawn_island || object == NULL)
	{
		return;
	}
	if (!object->IsShadowOnTexture() && !object->IsFootPrintOnTexture())
	{
		return;
	}

	float maxX = object->matrix.GetPos().x;
	float minX = maxX;
	float maxZ = object->matrix.GetPos().z;
	float minZ = maxZ;

	if (object->IsShadowOnTexture())
	{
		LH3DBoundingBox& box = object->GetMesh()->GetBoundingBox();
		box.unknown = 0;
		LHMatrix matrix = object->matrix;
		float    y = -object->matrix._42;
		matrix._42 += y;
		for (int i = 0; i < 8; i++)
		{
			LHPoint corner;
			switch (i)
			{
			case 0:
				corner.x = box.centre.x + box.size.x;
				corner.y = box.centre.y + box.size.y;
				corner.z = box.centre.z + box.size.z;
				break;
			case 1:
				corner.x = box.centre.x - box.size.x;
				corner.y = box.centre.y + box.size.y;
				corner.z = box.centre.z + box.size.z;
				break;
			case 2:
				corner.x = box.centre.x + box.size.x;
				corner.y = box.centre.y + box.size.y;
				corner.z = box.centre.z - box.size.z;
				break;
			case 3:
				corner.x = box.centre.x + box.size.x;
				corner.y = box.centre.y - box.size.y;
				corner.z = box.centre.z + box.size.z;
				break;
			case 4:
				corner.x = box.centre.x - box.size.x;
				corner.y = box.centre.y + box.size.y;
				corner.z = box.centre.z - box.size.z;
				break;
			case 5:
				corner.x = box.centre.x + box.size.x;
				corner.y = box.centre.y - box.size.y;
				corner.z = box.centre.z - box.size.z;
				break;
			case 6:
				corner.x = box.centre.x - box.size.x;
				corner.y = box.centre.y - box.size.y;
				corner.z = box.centre.z - box.size.z;
				break;
			default:
				corner.x = box.centre.x - box.size.x;
				corner.y = box.centre.y - box.size.y;
				corner.z = box.centre.z + box.size.z;
				break;
			}
			matrix.TransformPoint(corner);
			corner.x += LH3DTShadow::g_factorX * corner.y;
			corner.z += LH3DTShadow::g_factorZ * corner.y;
			if (corner.x < minX)
			{
				minX = corner.x;
			}
			else if (corner.x > maxX)
			{
				maxX = corner.x;
			}
			if (corner.z < minZ)
			{
				minZ = corner.z;
			}
			else if (corner.z > maxZ)
			{
				maxZ = corner.z;
			}
		}
	}

	if (object->IsFootPrintOnTexture())
	{
		LH3DMeshFootprintData* data = (LH3DMeshFootprintData*)object->GetMesh()->GetFootprintData();
		if (data != NULL && data->Count != 0)
		{
			LH3DMeshFootprint* footprint = data->First;
			for (int i = 0; i < footprint->NumTriangles; i++)
			{
				LHPoint point;
				point.x = ((LH3DMeshFootprintTriangle*)(footprint + 1))[i].Points[0].x;
				point.y = 0.0f;
				point.z = ((LH3DMeshFootprintTriangle*)(footprint + 1))[i].Points[0].y;
				object->matrix.TransformPoint(point);
				if (point.x < minX)
				{
					minX = point.x;
				}
				else if (point.x > maxX)
				{
					maxX = point.x;
				}
				if (point.z < minZ)
				{
					minZ = point.z;
				}
				else if (point.z > maxZ)
				{
					maxZ = point.z;
				}
				point.x = ((LH3DMeshFootprintTriangle*)(footprint + 1))[i].Points[1].x;
				point.y = 0.0f;
				point.z = ((LH3DMeshFootprintTriangle*)(footprint + 1))[i].Points[1].y;
				object->matrix.TransformPoint(point);
				if (point.x < minX)
				{
					minX = point.x;
				}
				else if (point.x > maxX)
				{
					maxX = point.x;
				}
				if (point.z < minZ)
				{
					minZ = point.z;
				}
				else if (point.z > maxZ)
				{
					maxZ = point.z;
				}
				point.x = ((LH3DMeshFootprintTriangle*)(footprint + 1))[i].Points[2].x;
				point.y = 0.0f;
				point.z = ((LH3DMeshFootprintTriangle*)(footprint + 1))[i].Points[2].y;
				object->matrix.TransformPoint(point);
				if (point.x < minX)
				{
					minX = point.x;
				}
				else if (point.x > maxX)
				{
					maxX = point.x;
				}
				if (point.z < minZ)
				{
					minZ = point.z;
				}
				else if (point.z > maxZ)
				{
					maxZ = point.z;
				}
			}
		}
	}

	long x0 = (long)(minX * (1.0f / LAND_BLOCK_WIDTH));
	long x1 = (long)(maxX * (1.0f / LAND_BLOCK_WIDTH));
	long z0 = (long)(minZ * (1.0f / LAND_BLOCK_WIDTH));
	long z1 = (long)(maxZ * (1.0f / LAND_BLOCK_WIDTH));
	if (x0 < 0)
	{
		x0 = 0;
	}
	if (z0 < 0)
	{
		z0 = 0;
	}
	if ((uint32_t)x1 >= LAND_MAP_SIZE)
	{
		x1 = LAND_MAP_MAX;
	}
	if ((uint32_t)z1 >= LAND_MAP_SIZE)
	{
		z1 = LAND_MAP_MAX;
	}
	for (long x = x0; x <= x1; x++)
	{
		for (long z = z0; z <= z1; z++)
		{
			int        index = LH3DIsland::GetIndex(x, z);
			LandBlock* block = index != 0 ? LH3DIsland::g_ptr_blocks[index] : NULL;
			if (block != NULL)
			{
				block->SetNeedUpdate();
			}
		}
	}
}

bool32_t GWaterfall::DesignedWaterFallNeedsReset = true;

void DesignedWaterFall()
{
	static LH3DObject*   object = NULL;
	static LH3DMesh*     mesh = NULL;
	static LH3DObject*   dinosaur = NULL;
	static LH3DMesh*     dinosaurMesh = NULL;
	static long          lastLand = LAND_FEATURE_UNSET_LAND_NUMBER;
	static ScriptMarker* marker = NULL;
	static SoundTag*     sound = NULL;
	long                 land = GGame::g_game->LandNumber;
	if (GWaterfall::DesignedWaterFallNeedsReset)
	{
		sound = NULL;
		marker = NULL;
		GWaterfall::DesignedWaterFallNeedsReset = false;
	}
	if (land != lastLand)
	{
		GWaterfall::DesignedWaterFallNeedsReset = false;
		lastLand = land;
		if (object != NULL)
		{
			object->Release();
			object = NULL;
		}
		if (dinosaur != NULL)
		{
			dinosaur->Release();
			dinosaur = NULL;
		}
		if (marker != NULL)
		{
			marker->ToBeDeleted(false);
			marker = NULL;
		}
		if (sound != NULL)
		{
			sound->ToBeDeleted(false);
			sound = NULL;
		}
		if (mesh != NULL)
		{
			mesh->Release();
			mesh = NULL;
		}
		if (dinosaurMesh != NULL)
		{
			dinosaurMesh->Release();
			dinosaurMesh = NULL;
		}
	}
	if (land == LAND_FEATURE_WATERFALL_LAND_NUMBER)
	{
		if (object == NULL)
		{
			mesh = LH3DMesh::CreateFromHD(LAND_FEATURE_WATERFALL_MESH_PATH, 0);
			static LHPoint pos(3059.23f, 0.0f, 3145.33f);
			static float   angle = 4.7f;
			static float   scale = 1.0f;
			object = LH3DObject::Create(LH3DObject::STATIC);
			object->SetMesh(mesh, NULL, NULL);
			object->SetDynamicLighting(true);
			object->SetPosition(pos, angle, scale);
			object->importance = 1.0f;
			MapCoords coords(pos);
			marker = ScriptMarker::Create(coords);
			sound = SoundTag::Create(marker, LH_SAMPLE_G_WATERFLOW, false, LH_SAMPLE_PLAY_TYPE_ONCE, -1, false, true,
			                         AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
		}
		static float animTime = 0.0f;
		float        delta = (long)LH3DTech::g_game_time_inc / LAND_FEATURE_MILLISECONDS_PER_SECOND;
		animTime -= delta * LAND_FEATURE_WATERFALL_ANIM_SPEED;
		animTime -= (long)animTime;
		object->SetAnimatedUV(0.0f, animTime);
		LH3DIsland::GetColorAndSpecularWithFog(&object->matrix.GetPos(), &object->color, &object->specular);
		object->SetSnowlevel(object->matrix.GetPos());
		object->AddDrawing();
		static float timer = 0.0f;
		static float delay = 0.7f;
		static float growth = 30.0f;
		static float ageSpeed = 0.3f;
		static long  alpha = 128;
		timer += delta;
		if (timer > delay)
		{
			timer = 0.0f;
			LHPoint       splash(3018.8f, 0.2f, 3130.15f);
			unsigned long colour = (alpha << 24) | (LandCell::g_darkness_to_color[LAND_CELL_MAX_DARKNESS] & 0xffffff);
			for (unsigned long i = 0; i < GWATER_MAX_CIRCLES; i++)
			{
				if (!GWater::g_circle[i].IsValid())
				{
					GWater::g_circle[i].SetValid(true);
					GWater::g_circle[i].Pos.Set(splash);
					GWater::g_circle[i].Growth = growth;
					GWater::g_circle[i].Age = 0;
					GWater::g_circle[i].Size = 1.0f;
					GWater::g_circle[i].Aspect = 1.0f;
					GWater::g_circle[i].Frame = LAND_FEATURE_WATERFALL_CIRCLE_FRAME;
					GWater::g_circle[i].Angle = 0.0f;
					GWater::g_circle[i].Colour = colour;
					GWater::g_circle[i].AgeSpeed = ageSpeed;
					GWater::g_count_activated_circle++;
					break;
				}
			}
		}
	}
	if (land == LAND_FEATURE_ARCH_LAND_NUMBER)
	{
		static LHPoint archPos(3538.0f, 0.0f, 2129.0f);
		static float   archAngle = 8.9728f;
		static float   archScale = 1.1f;
		if (object == NULL)
		{
			mesh = LH3DMesh::CreateFromHD(LAND_FEATURE_ARCH_MESH_PATH, 0);
			object = LH3DObject::Create(LH3DObject::MORPHABLE);
			object->SetMesh(mesh, NULL, NULL);
			object->SetDynamicLighting(true);
			object->importance = 10.0f;
			object->SetDisappear(false);
			MapCoords coords(archPos);
			marker = NEW(547) ScriptMarker(coords);
			sound = SoundTag::Create(marker, LH_SAMPLE_G_WATERFLOW, false, LH_SAMPLE_PLAY_TYPE_ONCE, -1, false, true,
			                         AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
			archPos.y = LH3DIsland::GetAltitude(LH3DMapCoords(archPos.x, archPos.z));
			object->SetPosition(archPos, archAngle, archScale);
			object->UpdateMelting();
		}
		LH3DIsland::GetColorAndSpecularWithFog(&object->matrix.GetPos(), &object->color, &object->specular);
		object->SetSnowlevel(object->matrix.GetPos());
		object->AddDrawing();
		if (dinosaur == NULL)
		{
			static LHPoint dinosaurPos(2690.0f, 0.0f, 2590.0f);
			static float   dinosaurAngle = 1.57f;
			static float   dinosaurScale = 1.0f;
			dinosaurMesh = LH3DMesh::CreateFromHD(LAND_FEATURE_DINOSAUR_MESH_PATH, 0);
			dinosaur = LH3DObject::Create(LH3DObject::MORPHABLE);
			dinosaur->SetMesh(dinosaurMesh, NULL, NULL);
			dinosaur->SetDynamicLighting(true);
			dinosaur->importance = 10.0f;
			dinosaur->SetDisappear(false);
			dinosaurPos.y = LH3DIsland::GetAltitude(LH3DMapCoords(dinosaurPos.x, dinosaurPos.z));
			dinosaur->SetPosition(dinosaurPos, dinosaurAngle, dinosaurScale);
			dinosaur->UpdateMelting();
			LH3DJustFootPrint::Create(dinosaur);
		}
		LH3DIsland::GetColorAndSpecularWithFog(&dinosaur->matrix.GetPos(), &dinosaur->color, &dinosaur->specular);
		dinosaur->SetSnowlevel(dinosaur->matrix.GetPos());
		dinosaur->AddDrawing();
	}
#ifdef VERSION_BW1WCI
	if (GGame::g_game->LandNumber == LAND_FEATURE_COAST_FIX_LAND_NUMBER)
	{
		LandCell* cell;
		cell = LH3DIsland::GetCell(226, 156);
		if (cell != NULL)
		{
			cell->Flags &= ~LAND_CELL_COAST;
		}
		cell = LH3DIsland::GetCell(226, 155);
		if (cell != NULL)
		{
			cell->Flags &= ~LAND_CELL_COAST;
		}
		cell = LH3DIsland::GetCell(226, 154);
		if (cell != NULL)
		{
			cell->Flags &= ~LAND_CELL_COAST;
		}
		cell = LH3DIsland::GetCell(230, 145);
		if (cell != NULL)
		{
			cell->Flags &= ~LAND_CELL_COAST;
		}
		cell = LH3DIsland::GetCell(229, 146);
		if (cell != NULL)
		{
			cell->Flags &= ~LAND_CELL_COAST;
		}
		cell = LH3DIsland::GetCell(228, 150);
		if (cell != NULL)
		{
			cell->Flags &= ~LAND_CELL_COAST;
		}
		cell = LH3DIsland::GetCell(227, 152);
		if (cell != NULL)
		{
			cell->Flags &= ~LAND_CELL_COAST;
		}
	}
#endif
}
