#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#include <Lionhead/LH3DLib/development/LH3DFragMesh.h>
#include "Fragment.h"

#include <windows.h> /* For min, max */

#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>
#include "GameOSFile.h"
#include "Landscape.h"
#include "Game.h"
#include "Game3DObject.h"
#include "MobileStaticInfo.h"

#if defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) < 813 ? 1 : 7))
#endif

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
