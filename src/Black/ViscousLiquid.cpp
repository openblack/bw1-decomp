#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#include <Lionhead/LH3DLib/development/LH3DFragMesh.h>
#include "Fragment.h"

#include <windows.h> /* For min, max */

#include <string.h> /* For memcpy */

#include <Lionhead/LH3DLib/development/LH3DAtmos.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>
#include <Lionhead/LH3DLib/development/LiquidParticle.h>
#include <Lionhead/LH3DLib/development/SnowCover.h>
#include "Abode.h"
#include "EditorPhysics.h"
#include "GameOSFile.h"
#include "Landscape.h"
#include "Game.h"
#include "Game3DObject.h"
#include "MobileStaticInfo.h"
#include "ObjectInfo.h"
#include "PhysicsObject.h"
#include "Rand.h"
#include "Reaction.h"
#include "Utils.h"

#if defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) < 754 ? 1 : 7))
#endif

#define FRAGMENT_RANDOM_RANGE              100
#define FRAGMENT_SPLIT_SPIN_DIVISOR        50.0f
#define FRAGMENT_IMPACT_SPIN_SCALE         0.01f
#define FRAGMENT_MAX_POINTS                1024
#define FRAGMENT_PARTICLE_VELOCITY_DIVISOR 50.0f
#define FRAGMENT_PARTICLE_COLOUR           0x80706050
#define FRAGMENT_PARTICLE_SIZE             2.0f
#define FRAGMENT_MASS_PER_AREA             30.0f
#define FRAGMENT_MIN_MASS                  0.01f
#define FRAGMENT_THICKNESS                 0.45f
#define FRAGMENT_MIN_AREA_PER_DIAMETER     0.1f
#define FRAGMENT_WIND_RESIST_SCALE         2.0f
#define FRAGMENT_MIN_REATTACH_AREA         9.0f

#define FRAGMENT_GAME_RAND(line) ((int)(GAME_RAND(line, 2 * FRAGMENT_RANDOM_RANGE + 1) - FRAGMENT_RANDOM_RANGE))

// BW1W120 00dcb180 BW1M119 null
static uint32_t UnusedStatic = 0;

bool FragMesh::GetRandomSurfacePos(LHPoint* pos, float (*rand_func)(float))
{
	if (NumPrimitives == 0)
	{
		return false;
	}
	int index = (int)rand_func((float)NumPrimitives);
	index = max(NumPrimitives - 1, index);
	index = min(0, index);
	return Primitives[index]->GetRandomSurfacePos(pos, rand_func);
}

FragMesh::FragMesh(GameOSFile& file, LH3DMesh* mesh)
{
	LastHitter = NULL;
	file.ReadSafe(NumPrimitives);
	file.ReadSafe(NumTriangles);
	file.ReadSafe(Color);
	file.ReadSafe(Specular);
	Primitives = NEW(54) FragPrimitive* [NumPrimitives];
	for (int i = 0; i < NumPrimitives; i++)
	{
		Primitives[i] = NEW(60) FragPrimitive(file, mesh);
	}
}

FragPrimitive::FragPrimitive(GameOSFile& file, LH3DMesh* mesh)
{
	file.ReadSafe(NumTriangles);
	file.ReadSafe(SubMesh);
	file.ReadSafe(Primitive);
	Material = mesh->submeshes[SubMesh]->primitives_[Primitive]->GetMaterial();
	Triangles = NEW(91) FragTriangle[NumTriangles];
	file.ReadArray(Triangles);
}

void FragPrimitive::WriteToFile(GameOSFile& file)
{
	file.WriteSafe(NumTriangles);
	file.WriteSafe(SubMesh);
	file.WriteSafe(Primitive);
	file.WriteArray(Triangles, NumTriangles);
}

bool FragPrimitive::GetRandomSurfacePos(LHPoint* pos, float (*rand_func)(float))
{
	if (NumTriangles == 0)
	{
		return false;
	}
	int index = (int)rand_func((float)NumTriangles);
	index = min(NumTriangles - 1, index);
	index = max(0, index);
	FragTriangle& triangle = Triangles[index];
	LHPoint&      pos0 = triangle.Vertices[0].Pos;
	LHPoint&      pos1 = triangle.Vertices[1].Pos;
	LHPoint&      pos2 = triangle.Vertices[2].Pos;
	float         rand1 = rand_func(1.0f);
	float         rand2 = rand_func(1.0f);
	if (rand1 + rand2 > 1.0f)
	{
		rand1 = 1.0f - rand1;
		rand2 = 1.0f - rand2;
	}
	*pos = pos0 + (pos1 - pos0) * rand1 + (pos2 - pos0) * rand2;
	return true;
}

void FragMesh::WriteToFile(GameOSFile& file)
{
	file.WriteSafe(NumPrimitives);
	file.WriteSafe(NumTriangles);
	file.WriteSafe(Color);
	file.WriteSafe(Specular);
	for (int i = 0; i < NumPrimitives; i++)
	{
		Primitives[i]->WriteToFile(file);
	}
}

char* Fragment::GetDebugText()
{
	return "Fragment:";
}

void Fragment::ProcessTimer()
{
	if (Owner != NULL && !Owner->IsAvailable())
	{
		Owner = NULL;
	}
	if (--TimeToLive == 0)
	{
		ToBeDeleted(false);
	}
}

void Fragment::Draw()
{
	LHMatrix matrix;
	GetWorldMatrix(&matrix);
	if (frag_mesh != NULL)
	{
		frag_mesh->Draw(&matrix, matrix.GetPos());
	}
}

bool32_t Fragment::CreatureMustAvoid(Creature* creature)
{
	if (creature == NULL)
	{
		return false;
	}
	return IsOnFire();
}

bool32_t Fragment::Save(GameOSFile& file)
{
	if (Rock::Save(file))
	{
		file.WriteSafe(TimeToLive);
		file.WriteSafe(MeshId);
		file.WritePtr(Owner);
		frag_mesh->WriteToFile(file);
		return true;
	}
	return false;
}

bool32_t Fragment::Load(GameOSFile& file)
{
	if (Rock::Load(file))
	{
		file.ReadSafe(TimeToLive);
		file.ReadSafe(MeshId);
		file.ReadPtr((GameThing**)&Owner);
		LH3DMesh* mesh = LH3DMesh::GetPackedMesh(MeshId);
		frag_mesh = NEW(813) FragMesh(file, mesh);
		return true;
	}
	return false;
}

uint32_t Fragment::GetSaveType()
{
	return GAME_THING_TYPE_FRAGMENT;
}

SOUND_COLLISION_TYPE Fragment::GetCollideSoundType()
{
	return SOUND_COLLISION_TYPE_BUSH;
}

Fragment::Fragment() : frag_mesh(NULL), TimeToLive(0), Area(0.0f), Owner(NULL) {}

Fragment::Fragment(const MapCoords& coords, FragMesh* frag_mesh, GPlayer* player)
	: Rock(coords, &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_ROCK], NULL, player, 0.0f, 1.0f)
{
	TimeToLive = frag_mesh->Primitives[0]->NumTriangles * FRAGMENT_TIME_TO_LIVE_PER_TRIANGLE;
	this->frag_mesh = frag_mesh;
	Pos = coords;
	SetScale(1.0f);
	GGame::g_game->GameLists.fragments.Add(this);
}

void Fragment::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.fragments.Remove(this);
	if (frag_mesh != NULL)
	{
		delete frag_mesh;
	}
	frag_mesh = NULL;
	MobileStatic::ToBeDeleted(delete_now);
}

bool32_t Fragment::CanBePickedUpByCreature(Creature* creature)
{
	return false;
}

bool32_t Fragment::ValidForPlaceInHand(GInterfaceStatus* status)
{
	return false;
}

bool32_t Fragment::CanBeThrownByPlayer()
{
	return false;
}

bool Fragment::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t Fragment::ShouldFootpathsGoRound()
{
	return false;
}

uint32_t Fragment::InterfaceValidToTap(GInterfaceStatus*)
{
	return 0;
}

IMMERSION_EFFECT_TYPE Fragment::GetInHandImmersionTexture()
{
	return Object::GetInHandImmersionTexture();
}

void Fragment::ResolveLoad()
{
	Object::ResolveLoad();
}

SCRIPT_OBJECT_TYPE Fragment::GetScriptObjectType()
{
	return MobileStatic::GetScriptObjectType();
}

void Fragment::ReactToPhysicsImpact(PhysicsObject*, bool) {}

void FragMesh::SplitUnconnectedGroups(bool split, Object* object, LHPoint& pos)
{
	int          i;
	FragTriangle triangles[FRAG_MAX_SORTED_TRIANGLES];
	int          counts[FRAG_MAX_GROUPS];
	bool         grounded[FRAG_MAX_GROUPS];
	for (i = 0; i < NumPrimitives; i++)
	{
		FragPrimitive* primitive = Primitives[i];
		FragTriangle*  triangle = primitive->Triangles;
		for (int j = 0; j < primitive->NumTriangles; j++)
		{
			triangle->Group = FRAG_TRIANGLE_NONE;
			triangle++;
		}
	}
	int group = 0;
	int numGroups = 0;
	counts[0] = 0;
	for (i = 0; i < NumPrimitives; i++)
	{
		FragPrimitive* primitive = Primitives[i];
		FragTriangle*  triangle = primitive->Triangles;
		for (int j = 0; j < primitive->NumTriangles; j++)
		{
			if (numGroups != FRAG_MAX_GROUPS)
			{
				if (triangle->Group == FRAG_TRIANGLE_NONE)
				{
					triangle->Group = group;
					counts[group] = 1;
					numGroups++;
					MarkTrianglesNeighbours(triangle, group, counts);
					group++;
				}
				triangle++;
			}
		}
	}
	if (split)
	{
		for (int g = 0; g < numGroups; g++)
		{
			grounded[g] = false;
		}
		for (int p = 0; p < NumPrimitives; p++)
		{
			FragPrimitive* primitive = Primitives[p];
			FragTriangle*  triangle = primitive->Triangles;
			for (int j = 0; j < primitive->NumTriangles; j++)
			{
				for (int k = 0; k < FRAG_TRIANGLE_VERTICES; k++)
				{
					if (triangle->Vertices[k].Pos.y <
					    LH3DIsland::GetAltitude(triangle->Vertices[k].Pos) + FRAG_GROUND_TOLERANCE)
					{
						grounded[triangle->Group] = true;
					}
				}
				triangle++;
			}
		}
	}
	else
	{
		for (int g = 0; g < numGroups; g++)
		{
			grounded[g] = g == 0;
		}
	}
	for (int g = 0; g < numGroups; g++)
	{
		if (!grounded[g] && counts[g] != 1)
		{
			int total = 0;
			for (int j = 0; j < NumPrimitives; j++)
			{
				int            count = 0;
				FragPrimitive* primitive = Primitives[j];
				FragTriangle*  triangle = primitive->Triangles;
				for (int k = 0; k < primitive->NumTriangles; k++)
				{
					if (triangle->Group == g)
					{
						triangle->StartLevel = triangle->Level + 1;
						triangles[count++] = *triangle;
						total++;
					}
					triangle++;
				}
				if (count != 0)
				{
					FragMesh*      mesh = NEW(269) FragMesh();
					FragPrimitive* piece = NEW(270)
						FragPrimitive(triangles, count, primitive->Material, primitive->SubMesh, primitive->Primitive);
					mesh->NumPrimitives = 1;
					mesh->Primitives = NEW(273) FragPrimitive* [1];
					mesh->Primitives[0] = piece;
					LHPoint centre(0.0f, 0.0f, 0.0f);
					for (int t = 0; t < piece->NumTriangles; t++)
					{
						for (int v = 0; v < FRAG_TRIANGLE_VERTICES; v++)
						{
							centre += piece->Triangles[t].Vertices[v].Pos;
						}
					}
					centre *= 1.0f / (piece->NumTriangles * FRAG_TRIANGLE_VERTICES);
					for (t = 0; t < piece->NumTriangles; t++)
					{
						for (int v = 0; v < FRAG_TRIANGLE_VERTICES; v++)
						{
							piece->Triangles[t].Vertices[v].Pos -= centre;
						}
					}
					centre += pos;
					piece->FixAttachedEdges();
					MapCoords coords;
					GLandscape::ConvertLandscapePointToMapCoord(centre, coords);
					coords.SetAltitude(centre.y - LH3DIsland::GetAltitude(centre));
					Fragment* fragment = Fragment::Create(coords, mesh, NULL, object);
					mesh->SnowLevel = SnowLevel;
					mesh->KeepSnowLevel = true;
					LHPoint        still(0.0f, 0.0f, 0.0f);
					LHPoint        spin(FRAGMENT_GAME_RAND(310) / FRAGMENT_SPLIT_SPIN_DIVISOR,
					                    FRAGMENT_GAME_RAND(310) / FRAGMENT_SPLIT_SPIN_DIVISOR,
					                    FRAGMENT_GAME_RAND(310) / FRAGMENT_SPLIT_SPIN_DIVISOR);
					PhysicsObject* physics = fragment->InitialisePhysics(still, spin, object, true, NULL).Physics;
					if (physics != NULL)
					{
						physics->SkipVertexChecks = true;
					}
				}
			}
		}
	}
	for (i = 0; i < NumPrimitives; i++)
	{
		FragPrimitive* primitive = Primitives[i];
		FragTriangle*  triangle = primitive->Triangles;
		int            j = 0;
		while (j < primitive->NumTriangles)
		{
			if (!grounded[triangle->Group])
			{
				for (int k = j; k < primitive->NumTriangles - 1; k++)
				{
					primitive->Triangles[k] = primitive->Triangles[k + 1];
				}
				primitive->NumTriangles--;
			}
			else
			{
				j++;
				triangle++;
			}
		}
		primitive->FixAttachedEdges();
	}
}

int FragPrimitive::Impact(LHPoint* pos, LHPoint* velocity, float radius, FragPrimitive** pieces, Object* object)
{
	FragTriangle oldTriangles[FRAG_MAX_SORTED_TRIANGLES];
	FragTriangle newTriangles[FRAG_MAX_SORTED_TRIANGLES];
	num_in_new_primitive = 0;
	num_in_old_primitive = 0;
	FragTriangle* triangle = Triangles;
	for (int i = 0; i < NumTriangles; i++)
	{
		triangle->Index = i;
		triangle->AddToPrimitive(pos, velocity, radius, 0, oldTriangles, newTriangles);
		triangle++;
	}
	int count = 0;
	if (num_in_old_primitive != 0)
	{
		pieces[count++] = NEW(383) FragPrimitive(oldTriangles, num_in_old_primitive, Material, SubMesh, Primitive);
	}
	if (num_in_new_primitive != 0)
	{
		FragMesh*      mesh = NEW(390) FragMesh();
		FragPrimitive* piece = NEW(391) FragPrimitive(newTriangles, num_in_new_primitive, Material, SubMesh, Primitive);
		mesh->NumPrimitives = 1;
		mesh->Primitives = NEW(394) FragPrimitive* [1];
		mesh->Primitives[0] = piece;
		mesh->SnowLevel = 0;
		if (object != NULL)
		{
			Abode* abode = dynamic_cast<Abode*>(object);
			if (abode != NULL && abode->DestructionMesh != NULL)
			{
				mesh->SnowLevel = abode->DestructionMesh->SnowLevel;
			}
		}
		mesh->KeepSnowLevel = true;
		LHPoint centre(0.0f, 0.0f, 0.0f);
		for (int t = 0; t < piece->NumTriangles; t++)
		{
			for (int v = 0; v < FRAG_TRIANGLE_VERTICES; v++)
			{
				centre += piece->Triangles[t].Vertices[v].Pos;
			}
		}
		centre *= 1.0f / (piece->NumTriangles * FRAG_TRIANGLE_VERTICES);
		for (t = 0; t < piece->NumTriangles; t++)
		{
			for (int v = 0; v < FRAG_TRIANGLE_VERTICES; v++)
			{
				piece->Triangles[t].Vertices[v].Pos -= centre;
			}
		}
		piece->FixAttachedEdges();
		MapCoords coords;
		GLandscape::ConvertLandscapePointToMapCoord(centre, coords);
		coords.SetAltitude(centre.y - LH3DIsland::GetAltitude(centre));
		Fragment* fragment = Fragment::Create(coords, mesh, NULL, object);
		LHPoint   oldCentre = centre;
		centre.Set(0.0f, 0.0f, 0.0f);
		for (t = 0; t < piece->NumTriangles; t++)
		{
			for (int v = 0; v < FRAG_TRIANGLE_VERTICES; v++)
			{
				centre += piece->Triangles[t].Vertices[v].Pos;
			}
		}
		centre *= 1.0f / (piece->NumTriangles * FRAG_TRIANGLE_VERTICES);
		for (t = 0; t < piece->NumTriangles; t++)
		{
			for (int v = 0; v < FRAG_TRIANGLE_VERTICES; v++)
			{
				piece->Triangles[t].Vertices[v].Pos -= centre;
			}
		}
		centre += oldCentre;
		MapCoords newCoords;
		GLandscape::ConvertLandscapePointToMapCoord(centre, newCoords);
		newCoords.SetAltitude(centre.y - LH3DIsland::GetAltitude(centre));
		fragment->ActualMoveMapObject(newCoords);
		float          scale = 0.0f;
		LHPoint        push = *velocity + LHPoint(FRAGMENT_GAME_RAND(468) * scale, FRAGMENT_GAME_RAND(468) * scale,
		                                          FRAGMENT_GAME_RAND(468) * scale);
		LHPoint        spin(FRAGMENT_GAME_RAND(470) * FRAGMENT_IMPACT_SPIN_SCALE,
		                    FRAGMENT_GAME_RAND(470) * FRAGMENT_IMPACT_SPIN_SCALE,
		                    FRAGMENT_GAME_RAND(470) * FRAGMENT_IMPACT_SPIN_SCALE);
		PhysicsObject* physics = fragment->InitialisePhysics(push, spin, object, true, NULL).Physics;
		if (physics != NULL)
		{
			physics->SkipVertexChecks = true;
		}
	}
	return count;
}

Fragment* Fragment::Create(const MapCoords& coords, FragMesh* frag_mesh, GPlayer* player, Object* object)
{
	Fragment* fragment = NEW(527) Fragment(coords, frag_mesh, player);
	fragment->CallVirtualFunctionsForCreation(coords);
	LHPoint pos;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, pos);
	fragment->Owner = object;
	fragment->MeshId = object->info->GetMesh();
	fragment->frag_mesh->SplitUnconnectedGroups(false, object, pos);
	fragment->Game3dObject->SetShadowOnTexture(false);
	if (object != NULL && object->Game3dObject != NULL && fragment->frag_mesh != NULL)
	{
		fragment->frag_mesh->SnowLevel = object->Game3dObject->SnowLevel;
	}
	return fragment;
}

void Fragment::SetUpPhysOb(PhysOb* phys_ob)
{
	FragPrimitive* primitive = frag_mesh->Primitives[0];
	LHPoint        points[FRAGMENT_MAX_POINTS];
	LHPoint        normals[FRAGMENT_MAX_POINTS];
	int            numPoints = 0;
	LHPoint        origin;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, origin);
	FragTriangle* triangle = primitive->Triangles;
	Area = 0.0f;
	int i, j, k;
	for (i = 0; i < primitive->NumTriangles; i++)
	{
		LHPoint edge1 = triangle->Vertices[1].Pos - triangle->Vertices[0].Pos;
		LHPoint edge2 = triangle->Vertices[2].Pos - triangle->Vertices[0].Pos;
		LHPoint normal = edge1 ^ edge2;
		Area += normal.Normalize() * 0.5f;
		for (j = 0; j < FRAG_TRIANGLE_VERTICES; j++)
		{
			if (numPoints == 0)
			{
				points[numPoints] = triangle->Vertices[j].Pos;
				normals[numPoints] = normal;
				numPoints++;
			}
			else
			{
				bool found = false;
				for (k = 0; k < numPoints && !found; k++)
				{
					if (triangle->Vertices[j].Pos == points[k])
					{
						found = true;
					}
				}
				if (!found)
				{
					points[numPoints] = triangle->Vertices[j].Pos;
					normals[numPoints] = normal;
					numPoints++;
					float         size = FRAGMENT_PARTICLE_SIZE;
					LHPoint       pos = origin + points[numPoints - 1];
					LHPoint       velocity(FRAGMENT_GAME_RAND(637) / FRAGMENT_PARTICLE_VELOCITY_DIVISOR,
					                       FRAGMENT_GAME_RAND(637) / FRAGMENT_PARTICLE_VELOCITY_DIVISOR,
					                       FRAGMENT_GAME_RAND(637) / FRAGMENT_PARTICLE_VELOCITY_DIVISOR);
					unsigned long colour = FRAGMENT_PARTICLE_COLOUR;
					if (LH3DAtmos::scv != NULL)
					{
						int depth = (int)LH3DAtmos::scv->GetDepth(pos);
						depth = CLAMPED(depth, 0, LH3D_COLOR_CHANNEL_MAX);
						unsigned long snow = (LH3DSky::topcol.GetColor() & LH3D_COLOR_RGB_MASK) |
						                     (FRAGMENT_PARTICLE_COLOUR & LH3D_COLOR_ALPHA_MASK);
						colour = LH3D_BLEND_COLOR(FRAGMENT_PARTICLE_COLOUR, snow, depth);
						float scale = depth * (1.0f / LH3D_COLOR_CHANNEL_MAX) + 1.0f;
						size *= scale;
					}
					AddLiquidParticle(pos, velocity, colour, size, LIQUID_PARTICLE_TYPE_PUFF);
				}
			}
		}
		triangle++;
	}
	float mass = Area * FRAGMENT_MASS_PER_AREA;
	if (mass < FRAGMENT_MIN_MASS)
	{
		mass = FRAGMENT_MIN_MASS;
	}
	phys_ob->obj = NULL;
	phys_ob->SetUpConstants(mass, &EditorPhysics::PhysicsConstants[PHYSICS_CONSTANTS_TYPE_FRAGMENT], true);
	phys_ob->NumVertices = numPoints * 2;
	phys_ob->Vertices = NEW(676) IPoint[phys_ob->NumVertices];
	phys_ob->CentreOfMass.Set(0.0f, 0.0f, 0.0f);
	phys_ob->Radius = 0.0f;
	IPoint* vertex = phys_ob->Vertices;
	for (int p = 0; p < numPoints; p++)
	{
		vertex->Clear();
		vertex->Pos = points[p];
		phys_ob->Radius = max(phys_ob->Radius, vertex->Pos.GetNorme());
		vertex++;
		vertex->Clear();
		vertex->Pos = points[p] - normals[p] * FRAGMENT_THICKNESS;
		phys_ob->Radius = max(phys_ob->Radius, vertex->Pos.GetNorme());
		vertex++;
	}
	float diameter = phys_ob->Radius * 2.0f;
	if (Area / diameter < diameter * FRAGMENT_MIN_AREA_PER_DIAMETER)
	{
		ToBeDeleted(false);
	}
	phys_ob->NumFaces = 0;
	phys_ob->Faces = NULL;
	phys_ob->SetUpMoi();
	phys_ob->WindResist *= FRAGMENT_WIND_RESIST_SCALE;
	GetWorldMatrix(&phys_ob->Matrix);
	phys_ob->OldMatrix = phys_ob->Matrix;
	vertex = phys_ob->Vertices;
	for (int v = 0; v < phys_ob->NumVertices; v++, vertex++)
	{
		phys_ob->Matrix.TransformPoint(vertex->WorldPos, vertex->Pos);
		vertex->Contact = vertex->WorldPos;
		vertex->LastCompression = 0.0f;
		vertex->Compression = 0.0f;
	}
	phys_ob->CollideBoxes = NULL;
}

Object* Fragment::EndPhysics(PhysicsObject* physics_object, bool insert_back_into_map)
{
#ifdef VERSION_BW1WCI
	float distance = 0.0f;
#endif
	Reaction::RemoveAllReactionsOfTypeInitiatedByObject(this, REACTION_REACT_TO_FLYING_OBJECT);
	Object* result = Fixed::EndPhysics(physics_object, insert_back_into_map);
	if (frag_mesh == NULL)
	{
		return result;
	}
	FragMesh* mesh;
#ifdef VERSION_BW1WCI
	if (Owner != NULL)
	{
		distance = GUtils::GetDistanceInMetres(Pos, Owner->Pos);
	}
	if (Area > FRAGMENT_MIN_REATTACH_AREA && Owner != NULL && Owner->IsAvailable() && Owner->Get2DRadius() > distance &&
	    (mesh = ((Abode*)Owner)->DestructionMesh) != NULL)
#else
	if (Area > FRAGMENT_MIN_REATTACH_AREA && Owner != NULL && Owner->IsAvailable() &&
	    (mesh = ((Abode*)Owner)->DestructionMesh) != NULL)
#endif
	{
		int             count = mesh->NumPrimitives++;
		FragPrimitive** primitives = NEW(754) FragPrimitive * [mesh->NumPrimitives];
		primitives[count] = frag_mesh->Primitives[0];
		FragTriangle* triangle = primitives[count]->Triangles;
		for (int i = 0; i < primitives[count]->NumTriangles; i++)
		{
			for (int j = 0; j < FRAG_TRIANGLE_VERTICES; j++)
			{
				LHPoint pos = triangle->Vertices[j].Pos;
				physics_object->Physics.Matrix.TransformPoint(triangle->Vertices[j].Pos, pos);
			}
			triangle++;
		}
		memcpy(primitives, mesh->Primitives, count * sizeof(FragPrimitive*));
		delete[] mesh->Primitives;
		mesh->Primitives = primitives;
		frag_mesh->NumPrimitives = 0;
		ToBeDeleted(false);
	}
	else
	{
		Owner = NULL;
		if (frag_mesh != NULL)
		{
			frag_mesh->KeepSnowLevel = false;
		}
	}
	return result;
}
