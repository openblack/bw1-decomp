#include "InterfaceCollide.h"

const float LeashCollisionRadius = 2.0f;
const float ParallelTolerance = 0.005f;

#include <Lionhead/LH3DLib/development/Leash.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LHMatrixHelpers.h>
#include "Game.h"
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#if defined(VERSION_BW1W130)
#include <P5/P5dll.h>
#include <P5/P5Motion.h>
#endif

#include "Abode.h"
#include "Bubble.h"
#include "Camera.h"
#include "Game3DObject.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "LeashStatus.h"
#include "Object.h"
#include "ObjectInfo.h"
#include "Utils.h"
#include <Lionhead/LH3DLib/development/LH3DFragMesh.h>

// BW1W120 005d5e80 BW1M119 0136cb00
bool32_t CheckMouseIntersection(Abode* abode);

inline void GInterfaceCollide::ClearPos()
{
	pos.Clear();
	PosDistance = FLT_MAX;
}

inline void GInterfaceCollide::ClearBubble()
{
	bubble = NULL;
	BubbleDistance = FLT_MAX;
}

inline void GInterfaceCollide::SetLeash(float distance)
{
	LeashHit = true;
	LeashDistance = distance;
}

inline float GInterfaceCollide::GetPosDistance() const
{
	return PosDistance;
}

inline float GInterfaceCollide::GetObjectDistance() const
{
	return ObjectDistance;
}

bool32_t GInterface::SendObjectDrawCollision(Object* object, float distance, LH3DObject* lh3d_object)
{
	if (!flags.IsLocked() && object->IsInteractable() && !object->IsInMagicHand())
	{
		bool32_t hit = true;
		if (distance != 0.0f)
		{
			if (Collide.GetObjectA() && Collide.GetObjectDistance() < distance)
				return false;
			if (distance < Collide.GetObjectDistance())
			{
				Collide.SetObject(object, distance);
				return true;
			}
			return false;
		}
		else
		{
			float depth;
			if (!lh3d_object)
				lh3d_object = object->Game3dObject;
			if (Collide.GetObjectA())
			{
				LHPoint          centre;
				float            radius;
				LH3DBoundingBox* box = &lh3d_object->GetMesh()->GetBoundingBox();
				if (box)
				{
					centre = box->centre;
					const LHMatrix& matrix = lh3d_object->matrix;
					const float     x = centre.x;
					const float     y = centre.y;
					const float     z = centre.z;
					centre.x = matrix.GetVectorX().x * x + matrix.GetVectorY().x * y + matrix.GetVectorZ().x * z +
					           matrix.GetPos().x;
					const float yFromX = matrix.GetVectorX().y * x;
					centre.y = yFromX + matrix.GetVectorY().y * y + matrix.GetVectorZ().y * z + matrix.GetPos().y;
					const float zFromY = matrix.GetVectorY().z * y;
					const float zFromX = matrix.GetVectorX().z * x;
					centre.z = zFromX + zFromY + matrix.GetVectorZ().z * z + matrix.GetPos().z;
					radius = box->DiagonalLength * lh3d_object->scale;
				}
				else
				{
					centre = lh3d_object->matrix.GetPos();
					radius = 1.0f;
				}
				if (Collide.GetObjectDistance() + radius < TransformZ(centre, LH3DTech::g_world_to_camera))
					return false;
			}
			if (lh3d_object->IsHuman())
			{
				LH3DBoundingBox& box = lh3d_object->GetMesh()->GetBoundingBox();
				LHPoint          centre = lh3d_object->matrix.GetPos();
				centre.y += box.size.y * lh3d_object->scale;
				depth = sqrt(LH3DTech::GetValueForZSorter(centre)) -
				        (box.DiagonalLength * lh3d_object->scale + LH3DTech::GetNearClipping());
			}
			else
			{
				if (object->info->type == OBJECT_TYPE_FOREST_TREE)
				{
					if (object->IsObjectInMap())
						object->GetWorldMatrix(&lh3d_object->matrix);
					hit = lh3d_object->CheckPixelCollide();
				}
				else if (object->IsAbode())
				{
					Abode* abode = (Abode*)object;
					if (abode->DestructionMesh)
						hit = CheckMouseIntersection(abode);
					else
						hit = lh3d_object->CheckTriangleCollide();
				}
				else
					hit = lh3d_object->CheckTriangleCollide();
				depth = LH3DTech::GetNearClipping() / LH3DPrimitive::g_vertex_inside_triangle.rhw;
			}
			if (hit && depth < Collide.GetObjectDistance())
			{
				Collide.SetObject(object, depth);
				return true;
			}
			return false;
		}
	}
	return false;
}

bool32_t GInterface::SendScreenCursorCollision(LHCoord* coord)
{
	MapCoords pos;
	pos.Clear();
	float distance;
	if (GGame::g_game->landscape.GetMapCoordFromScreenCoord(coord, &pos, &distance))
	{
		distance += INTERFACE_LANDSCAPE_DEPTH_BIAS;
		Collide.SetPos(pos, distance);
		HandRenderCollide.SetPos(pos, distance);
		return true;
	}
	HandRenderCollide.ClearPos();
	return false;
}

bool32_t GInterface::SendBubbleCollision(Bubble* bubble, float distance)
{
	if (!flags.IsLocked())
	{
		if (distance < Collide.GetBubbleDistance())
		{
			Collide.bubble = bubble;
			Collide.BubbleDistance = distance;
		}
		else
			return false;
	}
	return true;
}

void GInterface::UpdateInterfaceCollide()
{
	LHCoord* cursor;
#if defined(VERSION_BW1W130)
	LHCoord glove;
	if (LHSystem::GloveActive)
	{
		glove.Set(nXPos, nYPos);
		cursor = &glove;
	}
	else
#endif
		cursor = &LocalScreenCursorXY;
	bool32_t hasLeash = status->LeashStatus->GetObjectAttachedTo() != NULL;
	if (!flags.IsLocked())
	{
		if (Collide.GetObjectDistance() <= Collide.GetBubbleDistance())
		{
			if (Collide.GetObjectDistance() >= Collide.GetPosDistance())
			{
				bool32_t      clearObject = true;
				Game3DObject* model = Collide.GetObjectA() ? Collide.GetObjectA()->Game3dObject : NULL;
				if (model && model->GetMesh())
				{
					LHPoint point;
					GLandscape::ConvertMapCoordToLandscapePoint(Collide.pos, point);
					const LH3DBoundingBox& box = model->GetMesh()->GetBoundingBox();
					float                  dz = point.z - model->matrix.GetPos().z;
					float                  dx = point.x - model->matrix.GetPos().x;
					if (dx * dx + dz * dz < box.size.x * box.size.x + box.size.z * box.size.z)
						clearObject = false;
				}
				if (clearObject)
					Collide.ClearObject();
				else
					Collide.ClearBubble();
			}
			else
				Collide.ClearBubble();
		}
		else
			Collide.ClearObject();
		float distance;
		if (!Collide.GetObjectA())
		{
			if (Collide.GetBubbleDistance() > Collide.GetPosDistance())
			{
				Collide.ClearBubble();
				if (hasLeash &&
				    LocalLeash->CheckCollide(cursor->X(), cursor->Y(), LeashCollisionRadius, NULL, &distance) &&
				    distance < Collide.GetPosDistance())
					Collide.SetLeash(distance);
			}
			else if (hasLeash &&
			         LocalLeash->CheckCollide(cursor->X(), cursor->Y(), LeashCollisionRadius, NULL, &distance) &&
			         distance < Collide.GetBubbleDistance())
			{
				Collide.ClearBubble();
				Collide.SetLeash(distance);
			}
		}
		else
		{
			if (hasLeash && LocalLeash->CheckCollide(cursor->X(), cursor->Y(), LeashCollisionRadius, NULL, &distance) &&
			    distance < Collide.GetObjectDistance() && Collide.GetObjectA() && !Collide.GetObjectA()->IsCreature())
			{
				Collide.ClearObject();
				Collide.SetLeash(distance);
			}
		}
	}
	if (Collide.GetObjectA())
		Collide.SetPos(Collide.GetObjectA()->Pos, Collide.GetObjectDistance());
	else if (Collide.bubble)
	{
		LHPoint point = Collide.bubble->Pos;
		Collide.SetPos(MapCoords(point), Collide.GetBubbleDistance());
	}
	if (Collide.GetObjectA() == LastCollideObject)
		ObjectHoverTime += LH3DTech::GetGameTimeInc() * INTERFACE_SECONDS_PER_MILLISECOND;
	else
	{
		ObjectHoverTime = 0.0f;
		LastCollideObject = Collide.GetObjectA();
	}
}

#ifndef VERSION_BW1W100
bool32_t GInterfaceCollide::IsObjectInteractable() const
{
	if (object.Get() && !object.Get()->IsInteractable())
		return false;
	return true;
}
#endif

void GInterfaceCollide::Validate()
{
	Object* obj = GetObjectA();
	if (obj && (!dynamic_cast<Object*>(obj) || !obj->IsInteractable()))
		SetObject(NULL, FLT_MAX);
}

void GInterfaceCollide::SetObject(Object* obj, float distance)
{
	if (obj && obj->IsInteractable() == true)
	{
		object.Set(obj);
		ObjectDistance = distance;
	}
	else
		ClearObject();
}

static inline LHPoint TriangleNormal(const LHPoint& ab, const LHPoint& ac)
{
	const float abX = ab.x;
	const float acX = ac.x;
	const float acZ = ac.z;
	return LHPoint(ab.y * acZ - ab.z * ac.y, ab.z * acX - abX * acZ, abX * ac.y - ab.y * acX);
}

bool32_t CheckMouseIntersection(Abode* abode)
{
	FragMesh* mesh = abode->DestructionMesh;
	LHPoint   origin;
	GGame::g_game->GetCamera()->GetPosition(origin);
	LHPoint direction;
	GUtils::SetUnitDirectionVectorFromScreenPoint(LHSystem::GetMouse().Pos(), &direction);
	bool32_t found = false;
	float    nearest = 0.0f;
	for (int i = 0; i < mesh->NumPrimitives; ++i)
	{
		FragPrimitive* primitive = abode->DestructionMesh->Primitives[i];
		FragTriangle*  triangle = primitive->Triangles;
		for (int j = 0; j < primitive->NumTriangles; ++triangle, ++j)
		{
			LHPoint a = triangle->Vertices[0].Pos;
			LHPoint b = triangle->Vertices[1].Pos;
			LHPoint c = triangle->Vertices[2].Pos;
			LHPoint ab, ac;
			ab = b - a;
			ac = c - a;
			LHPoint normal = TriangleNormal(ab, ac);
			normal.Normalize();
			float dot = normal * direction;
			if ((float)fabs(dot) > ParallelTolerance)
			{
				float   planeDistance = normal * a;
				float   cameraDistance = normal * origin;
				float   depth = (planeDistance - cameraDistance) / dot;
				LHPoint hit = direction * depth + origin;
				LHPoint toHit = hit - a;
				int     sides = (((b - a) ^ (hit - a)) * normal > 0.0f) + (((c - b) ^ (hit - b)) * normal > 0.0f) +
				                (((a - c) ^ (hit - c)) * normal > 0.0f);
				if ((sides == 0 || sides == 3) && (!found || depth < nearest))
				{
					nearest = depth;
					found = true;
				}
			}
		}
	}
	if (found)
	{
		LH3DPrimitive::g_vertex_inside_triangle.rhw = LH3DTech::GetNearClipping() / nearest;
		return true;
	}
	return false;
}
