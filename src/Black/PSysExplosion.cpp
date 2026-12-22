#include "MapCellConstants.h"
#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#include "ZeroPointConstants.h"

#include <search.h> /* For bsearch */
#include <stdlib.h> /* For qsort */

#include <Lionhead/LH3DLib/development/LH3DBoundingBox.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTriangle.h>
#include <Lionhead/LH3DLib/development/LH3DVertex.h>
#include <Lionhead/LH3DLib/development/LHPlane.h>
#include <Lionhead/LH3DLib/development/RootsPile.h>
#include <Lionhead/LH3DLib/development/Water.h>
#include "PSysModifiers.h"
#include "PSysRules.h"

#include "GJMesh.h"
#include "GJUtils.h"
#include "PSysPCreator.h"
#include "Game3DObject.h"
#include "Object.h"
#include "PSysGlobal.h"
#include "DefensiveShield.h"
#include "Game.h"
#include "GameInfo.h"
#include "MagicEffectInfo.h"
#include "MagicInfo.h"
#include "PSysAtomCore.h"
#include "PSysManager.h"
#include "SpellEventInfo.h"
#include "Utils.h"

uint32_t UR_Explosion::CollectionData::GetSaveType()
{
	return GAME_THING_TYPE_UR_EXPLOSION_COLLECTION_DATA;
}

char* UR_Explosion::CollectionData::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

#define EXPLOSION_DEFAULT_SHIELD_RADIUS  5.0f
#define EXPLOSION_SHIELD_PROBE_HEIGHT    200.0f
#define EXPLOSION_SHIELD_OBJECT_RADIUS   2.0f
#define EXPLOSION_MIN_TRIBAL_POWER_SCALE 1.0f
#define EXPLOSION_MAX_TRIBAL_POWER_SCALE 5.0f
#define EXPLOSION_SEARCH_MARGIN          20.0f
#define EXPLOSION_DEBRIS_COUNT           5
#define EXPLOSION_DEBRIS_SPREAD          4.0f
#define EXPLOSION_DEBRIS_MIN_SCALE       0.8f
#define EXPLOSION_DEBRIS_MAX_SCALE       1.2f
#define EXPLOSION_DEBRIS_BLAST_UNUSED    6.0f
#define EXPLOSION_BLAST_CENTRE_DEPTH     5.0f
#define EXPLOSION_BEAM_DURATION          60
#define EXPLODE_MESH_RANDOM_LIFT         0.5f

static const float ExplosionRootsScale = 8.0f;
static const float ExplosionWaterCircleGrowth = 10.0f;
static const float ExplosionDebrisScale = 1.0f;
static const float ExplosionSmokeScale = 8.0f;
static const float ExplosionSmokeSeconds = 4.0f;

struct TEdge
{
	LHPoint Start;
	LHPoint End;
	float   LengthSq;

	// BW1W120 0067dfd0 BW1M119 inlined
	void Set(LHPoint start, LHPoint end)
	{
		Start = start;
		End = end;
		float startSum = start.x + start.y + start.z;
		float endSum = end.x + end.y + end.z;
		if (startSum < endSum)
		{
			Start = start;
			End = end;
		}
		else
		{
			Start = end;
			End = start;
		}
		LengthSq = End.GetDistanceSq(Start);
	}
	// BW1W120 inlined BW1M119 inlined
	bool operator==(const TEdge& other) const { return Start == other.Start && End == other.End; }
	// BW1W120 inlined BW1M119 inlined
	float GetLengthSq() const { return LengthSq; }
	// BW1W120 inlined BW1M119 inlined
	bool operator<(const TEdge& other) const { return GetLengthSq() < other.GetLengthSq(); }
};
static_assert(sizeof(TEdge) == 0x1c, "Data type is of wrong size");

struct TEdgeInfo
{
	TEdge          Edge;
	GJVector<long> Triangles;
};
static_assert(sizeof(TEdgeInfo) == 0x30, "Data type is of wrong size");

template <class T> class GJSortableVector : public GJVector<T>
{
public:
	// BW1W120 inlined BW1M119 inlined
	GJSortableVector() : Sorted(false) {}

	// BW1W120 inlined BW1M119 01402380
	void Add(const T& value)
	{
		PushBack(value);
		Sorted = false;
	}
	// BW1W120 inlined BW1M119 014023f0
	void Sort()
	{
		qsort(GetMemBuffer(), GetSize(), sizeof(T), CompareWithoutEquality);
		Sorted = true;
	}
	// BW1W120 inlined BW1M119 01402490
	long FindIndex(const T& value)
	{
		T* found = Find(value);
		return found != NULL ? (found - GetMemBuffer()) / sizeof(T) : -1;
	}
	// BW1W120 inlined BW1M119 01402560
	void RemoveDuplicates()
	{
		if (Sorted)
		{
			long count = 0;
			for (long i = 0; i < GetSize(); i++)
			{
				while (i < GetSize() - 1 && (*this)[i + 1] == (*this)[i])
				{
					i++;
				}
				(*this)[count++] = (*this)[i];
			}
			GJVector<T>::SetSize(count);
		}
	}
	// BW1W120 inlined BW1M119 01402730
	void SetSize(long size)
	{
		if (size > GetSize())
		{
			Sorted = false;
		}
		GJVector<T>::SetSize(size);
	}
	// BW1W120 inlined BW1M119 01404990
	T* Find(const T& value)
	{
		T* found = (T*)bsearch(&value, Data, Size, sizeof(T), CompareWithEquality);
		return found != NULL ? found : LinearFind(value);
	}
	// BW1W120 inlined BW1M119 01405770
	T* LinearFind(const T& value)
	{
		long index = LinearFindIndex(value);
		return index == -1 ? NULL : Data + index;
	}
	// BW1W120 inlined BW1M119 01405800
	long LinearFindIndex(const T& value)
	{
		for (long i = 0; i < Size; i++)
		{
			if (value == Data[i])
			{
				return i;
			}
		}
		return -1;
	}

	bool Sorted;

private:
	// BW1W120 00682550 BW1M119 01404920
	static int __cdecl CompareWithoutEquality(const void* a, const void* b)
	{
		return *(const T*)a < *(const T*)b ? -1 : 1;
	}
	// BW1W120 00682770 BW1M119 01405660
	static int __cdecl CompareWithEquality(const void* a, const void* b)
	{
		if (*(const T*)b == *(const T*)a)
		{
			return 0;
		}
		if (*(const T*)a < *(const T*)b)
		{
			return -1;
		}
		return 1;
	}
};

// BW1W120 0067df00 BW1M119 01401e10
static void GetEdge(long side, const LH3DVertex* vertices, const LH3DTriangle& triangle, TEdge* edge)
{
	if (side < 0 || side > 3)
	{
		return;
	}
	if (side == 0)
	{
		edge->Set(vertices[triangle.A].position, vertices[triangle.B].position);
	}
	else if (side == 1)
	{
		edge->Set(vertices[triangle.B].position, vertices[triangle.C].position);
	}
	else
	{
		edge->Set(vertices[triangle.C].position, vertices[triangle.A].position);
	}
}

// BW1W120 006812b0 BW1M119 inlined
static void AddExplodeObject(LH3DObject* object, const LHMatrix& matrix, const LHPoint& centre, float force,
                             float unused, bool use_second_rule);

// BW1W120 inlined BW1M119 inlined
static inline void AddWaterCircle(const LHPoint& position, float growth)
{
	for (unsigned long i = 0; i < GWATER_MAX_CIRCLES; i++)
	{
		if (!GWater::g_circle[i].IsValid())
		{
			GWater::g_circle[i].SetValid(true);
			GWater::g_circle[i].Pos.Set(position);
			GWater::g_circle[i].Growth = growth;
			GWater::g_circle[i].Age = 0;
			GWater::g_circle[i].Size = 1.0f;
			GWater::g_circle[i].Aspect = 1.0f;
			GWater::g_circle[i].Frame = GWATER_PLOUF_FRAME;
			GWater::g_circle[i].Angle = 0.0f;
			GWater::g_circle[i].Colour = LH3D_COLOR_WHITE;
			GWater::g_circle[i].AgeSpeed = 1.0f;
			GWater::g_count_activated_circle++;
			return;
		}
	}
}

UR_Explosion::UR_Explosion(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags ^= PSYS_MODIFIER_FLAGS_CREATES_ATOMS;
	MaxObjectsToDelete = 20;
	MaxObjectsToExplode = 20;
	InitialDelay = 3.5f;
	MaxDistance = 100.0f;
	BlastSpeed = 10.0f;
	SpreadSpeed = 10.0f;
	TimeToDoEventsFor = 5.0f;
	SmokeDelay = 3.0f;
	BeamDelay = 0.0f;
}

UR_Explosion::CollectionData::CollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier)
{
	ObjectsRemain = false;
	Radius = 0.0f;
	NumObjectsExploded = 0;
	NumObjectsDeleted = 0;
	SmokeStarted = false;
	BeamStarted = false;
	Beam = NULL;
	Blocked = false;
	FirstUpdate = true;
}

void UR_Explosion::InitCollection(AtomCollection* collection, CollectionData* data) const
{
	PSysManager* manager = collection->Manager;
	float        shieldRadius = EXPLOSION_DEFAULT_SHIELD_RADIUS;
	if (manager->OwnerSpell != NULL)
	{
		shieldRadius = ((Spell*)manager->OwnerSpell)->GetMagicInfo()->GetMagicEffectInfo()->GetRadius();
	}
	DefensiveShield* shield = TDefensiveShields::IsPointInAMagicalShield(data->Origin, shieldRadius);
	if (shield != NULL)
	{
		LHPoint above(data->Origin.x, data->Origin.y + EXPLOSION_SHIELD_PROBE_HEIGHT, data->Origin.z);
		LHPoint hitPoint;
		shield->FindIntersect(above, data->Origin, shieldRadius, &hitPoint);
		shield->SetHitPoint(hitPoint);
		SpellEventInfo info(SPELL_EVENT_TYPE_SPELL, data->Origin);
		info.Target = shield->GetOwnerSpell();
		if (!manager->SpellEvent(info))
		{
			data->Blocked = true;
		}
	}
	data->Objects.Clear();
	if (data->Blocked == true || manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN) == true)
	{
		return;
	}

	if (MapCoords(data->Origin).IsDryLand())
	{
		NEW(184) RootsPile(data->Origin, PSysManager::PSysFloatRand(TWO_PI), ExplosionRootsScale, MSH_T_ROOTS_PILE);
	}
	else
	{
		AddWaterCircle(data->Origin, ExplosionWaterCircleGrowth * 0.5f);
		AddWaterCircle(data->Origin, ExplosionWaterCircleGrowth * 0.7f);
		AddWaterCircle(data->Origin, ExplosionWaterCircleGrowth);
	}

	MapCoords centre;
	centre.SetX(data->Origin.x);
	centre.SetZ(data->Origin.z);
	centre.SetAltitude(0.0f);
	MapCoords coords = centre;

	float maxDistance = MaxDistance;
	if (manager->OwnerSpell != NULL)
	{
		float power = ((Spell*)manager->OwnerSpell)->GetTribalPower();
		power = min(EXPLOSION_MAX_TRIBAL_POWER_SCALE, power);
		power = max(EXPLOSION_MIN_TRIBAL_POWER_SCALE, power);
		maxDistance *= power;
	}
	long size = (long)ceil((maxDistance + EXPLOSION_SEARCH_MARGIN) / MetresPerMapCell);
	long count = size * size;
	long spiralX = 1;
	long spiralZ = 1;
	while (count != 0)
	{
		if (coords.InBounds() == true)
		{
			MapCellIterator it = coords.ToMap()->GetFirstIterator();
			while (it.object != NULL)
			{
				if (coords.IsEqual(it->Pos.ToMap()) && it->IsAvailable() == true &&
				    it->Get2DRadius() + maxDistance > GUtils::GetDistanceInMetres(centre, it->Pos))
				{
					data->Objects.PushBack(GTPointer<Object>(it.object));
					data->ObjectsRemain = true;
				}
				it.object = it.object->GetMapChild(*it.cell);
				it.MoveToMobileObsIfNeededAndPoss();
			}
		}
		coords += *GUtils::Spiral(spiralX, spiralZ);
		count--;
	}

	data->Radius = 0.0f;
	for (long i = 0; i < EXPLOSION_DEBRIS_COUNT; i++)
	{
		LH3DObject* debris = LH3DObject::Create(LH3DObject::STATIC);
		if (debris == NULL)
		{
			continue;
		}
		debris->SetMesh(LH3DMesh::GetPackedMesh(MSH_Z_SPELLROCK01), NULL, NULL);
		float   offsetZ = PSysManager::PSysFloatRand(-EXPLOSION_DEBRIS_SPREAD, EXPLOSION_DEBRIS_SPREAD);
		LHPoint position(PSysManager::PSysFloatRand(-EXPLOSION_DEBRIS_SPREAD, EXPLOSION_DEBRIS_SPREAD) + data->Origin.x,
		                 data->Origin.y, offsetZ + data->Origin.z);
		float   scale = PSysManager::PSysFloatRand(ExplosionDebrisScale * EXPLOSION_DEBRIS_MIN_SCALE,
		                                           ExplosionDebrisScale * EXPLOSION_DEBRIS_MAX_SCALE);
		debris->SetPosition(position, PSysManager::PSysFloatRand(TWO_PI), scale);
		AddExplodeObject(debris, debris->matrix, data->GetBlastCentre(), BlastSpeed, EXPLOSION_DEBRIS_BLAST_UNUSED,
		                 false);
		debris->Release();
	}
}

LHPoint UR_Explosion::CollectionData::GetBlastCentre() const
{
	LHPoint centre = Origin;
	centre.y -= EXPLOSION_BLAST_CENTRE_DEPTH;
	return centre;
}

void UR_Explosion::UpdateCollection(AtomCollection* collection, CollectionData* data) const
{
	if (data->Beam != NULL && data->Beam->IsAvailable() != true)
	{
		data->Beam = NULL;
	}
	data->Radius += PSysManager::TimeStep * SpreadSpeed;
	data->ObjectsRemain = false;
	for (long i = 0; i < data->Objects.Size; i++)
	{
		data->Objects[i].IsValid();
		if (data->Objects[i].Pointer != NULL)
		{
			data->ObjectsRemain = true;
		}
	}
	if (data->NumObjectsExploded >= MaxObjectsToExplode && data->NumObjectsDeleted >= MaxObjectsToDelete)
	{
		data->ObjectsRemain = false;
	}
	if (!data->ObjectsRemain)
	{
		data->Objects.Clear();
	}

	bool handled = false;
	for (i = 0; i < data->Objects.Size && !handled; i++)
	{
		GTPointer<Object>& slot = data->Objects[i];
		Object*            object = slot.Pointer;
		if (object == NULL || object->Game3dObject == NULL)
		{
			continue;
		}
		LHPoint position;
		GLandscape::ConvertMapCoordToLandscapePoint(object->Pos, position);
		float distanceSq = position.GetDistanceSq(data->Origin);
		if (distanceSq > (object->GetRadius() + data->Radius) * (object->GetRadius() + data->Radius))
		{
			continue;
		}

		DefensiveShield* shield = TDefensiveShields::IsPointInAMagicalShield(position, EXPLOSION_SHIELD_OBJECT_RADIUS);
		if (shield != NULL)
		{
			shield->SetHitPoint(position);
			SpellEventInfo info(SPELL_EVENT_TYPE_SPELL, position, position - data->Origin);
			info.Target = shield->GetOwnerSpell();
			if (!collection->Manager->SpellEvent(info))
			{
				slot.Pointer = NULL;
			}
		}
		slot.IsValid();
		if (slot.Pointer != NULL)
		{
			slot = (Object*)slot.Pointer->GetActualObjectToEffect(collection->GetPlayer(), true);
		}
		if (slot.Pointer != NULL)
		{
			LHPoint target;
			GLandscape::ConvertMapCoordToLandscapePoint(slot.Pointer->Pos, target);
			SpellEventInfo info(SPELL_EVENT_TYPE_DESTROY, target);
			info.Target = slot.Pointer;
			if (collection->Manager->SpellEvent(info) == true)
			{
				handled = true;
				slot.IsValid();
				Object* victim = slot.Pointer;
				if (victim != NULL && victim->IsCreature() == false && data->NumObjectsExploded < MaxObjectsToExplode)
				{
					data->NumObjectsExploded++;
					PSysGlobal::ExplodeObjectMesh(victim, data->GetBlastCentre(), BlastSpeed,
					                              EXPLOSION_DEBRIS_BLAST_UNUSED, false);
				}
				if (slot.Pointer != NULL && data->NumObjectsDeleted < MaxObjectsToDelete)
				{
					data->NumObjectsDeleted++;
					if (PSysGlobal::ExplosionsDestroyObjects)
					{
						slot.Pointer->DestroyedByBeam();
					}
				}
			}
			slot.Pointer = NULL;
		}
	}
}

bool UR_Explosion::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);
	data->Origin = *collection->GetCurrentParentPos();
	data->Origin.y = LH3DIsland::GetAltitude(data->Origin);
	if (!data->Blocked && !collection->Manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN) && data->FirstUpdate &&
	    collection->GetAge() > InitialDelay)
	{
		InitCollection(collection, data);
		data->FirstUpdate = false;
	}
	if (!data->Blocked && !collection->Manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN))
	{
		if (!data->FirstUpdate && collection->GetAge() < InitialDelay + TimeToDoEventsFor)
		{
			SpellEventInfo info(SPELL_EVENT_TYPE_ATOM, data->Origin);
			collection->Manager->SpellEvent(info);
		}
		if (!data->BeamStarted && collection->GetAge() > BeamDelay)
		{
			data->Beam = GParticleContainer::CreateSpotVisualWithSpecifiedDuration(
				MapCoords(data->Origin), SPOT_VISUAL_BEAM_EXPLOSION_FX, 1.0f, EXPLOSION_BEAM_DURATION, NULL);
			data->BeamStarted = true;
		}
		if (!data->SmokeStarted && collection->GetAge() > SmokeDelay)
		{
			data->SmokeStarted = true;
			SPOT_VISUAL_TYPE type = SPOT_VISUAL_SMOKE;
			if (!MapCoords(data->Origin).IsDryLand())
			{
				type = SPOT_VISUAL_STEAM;
			}
			GParticleContainer::CreateSpotVisualWithSpecifiedDuration(
				MapCoords(data->Origin), type, ExplosionSmokeScale,
				(uint16_t)GGameInfo::Info.ConvertRealWorldSecondsToGameTicks(ExplosionSmokeSeconds), NULL);
		}
	}
	else
	{
		if (data->Beam != NULL)
		{
			static_cast<GParticleContainer*>(data->Beam)->CloseDown();
			data->Beam = NULL;
		}
		data->Objects.Clear();
	}
	UpdateCollection(collection, data);
	return true;
}

// BW1W120 0067ef90 BW1M119 013ffe80
void ClipToPlane(LHPlane& plane, GJMesh* source, GJMesh* front, GJMesh* back)
{
	front->SubMeshes.SetSize(source->SubMeshes.Size);
	back->SubMeshes.SetSize(source->SubMeshes.Size);
	for (long i = 0; i < source->SubMeshes.Size; i++)
	{
		GJSubMesh& sourceSubMesh = source->SubMeshes.Data[i];
		GJSubMesh& frontSubMesh = front->SubMeshes.Data[i];
		GJSubMesh& backSubMesh = back->SubMeshes.Data[i];
		frontSubMesh.Primitives.SetSize(sourceSubMesh.Primitives.Size);
		backSubMesh.Primitives.SetSize(sourceSubMesh.Primitives.Size);
		for (long j = 0; j < sourceSubMesh.Primitives.Size; j++)
		{
			GJPrimitive& primitive = sourceSubMesh.Primitives.Data[j];
			GJPrimitive& frontPrimitive = frontSubMesh.Primitives.Data[j];
			GJPrimitive& backPrimitive = backSubMesh.Primitives.Data[j];
			frontPrimitive.Material = primitive.Material;
			backPrimitive.Material = primitive.Material;
			bool hasNormals = primitive.Positions.GetSize() == primitive.Normals.GetSize();
			bool hasColours = primitive.Positions.GetSize() == primitive.Colours.GetSize();

			static GJVector<float> distances;
			distances.SetSize(primitive.Positions.GetSize());
			for (long vertex = 0; vertex < primitive.Positions.GetSize(); vertex++)
			{
				const LHPoint& position = primitive.Positions[vertex];
				distances[vertex] = position.DotProductInline(plane.Normal) + plane.Distance;
			}

			for (long triangle = 0; triangle < primitive.Triangles.GetSize(); triangle++)
			{
				const long* corners = &primitive.Triangles[triangle].A;
				if ((distances[corners[0]] > 0.0f) == (distances[corners[1]] > 0.0f) &&
				    (distances[corners[1]] > 0.0f) == (distances[corners[2]] > 0.0f))
				{
					GJPrimitive& whole = distances[corners[0]] > 0.0f ? frontPrimitive : backPrimitive;
					long         first = whole.Positions.GetSize();
					whole.Triangles.PushBack(SLONGTriangle(first, first + 1, first + 2));
					for (long corner = 0; corner < 3; corner++)
					{
						whole.Positions.PushBack(primitive.Positions[corners[corner]]);
						whole.UVs.PushBack(primitive.UVs[corners[corner]]);
						if (hasColours)
						{
							whole.Colours.PushBack(primitive.Colours[corners[corner]]);
						}
						if (hasNormals)
						{
							whole.Normals.PushBack(primitive.Normals[corners[corner]]);
						}
					}
				}
				else
				{
					long sides[3];
					long corner;
					for (corner = 0; corner < 3; corner++)
					{
						sides[corner] = distances[corners[corner]] > 0.0f ? 1 : -1;
					}
					long aloneSide = 1;
					for (corner = 0; corner < 3; corner++)
					{
						aloneSide *= sides[corner];
					}
					long alone = 0;
					for (corner = 0; corner < 3; corner++)
					{
						if (sides[corner] == aloneSide)
						{
							alone = corner;
							break;
						}
					}

					GJPrimitive* aloneTarget = &frontPrimitive;
					GJPrimitive* pairTarget = &backPrimitive;
					if (aloneSide == -1)
					{
						aloneTarget = &backPrimitive;
						pairTarget = &frontPrimitive;
					}

					LHPoint   cutPositions[2];
					LHPoint   cutNormals[2];
					UVCoord   cutUVs[2];
					LH3DColor cutColours[2];
					for (long cut = 0; cut < 2; cut++)
					{
						long  from = corners[alone];
						long  to = corners[(alone + cut + 1) % 3];
						float t = -distances[from] / (distances[to] - distances[from]);
						GJUtils::Linterp(primitive.Positions[from], primitive.Positions[to], t, &cutPositions[cut]);
						GJUtils::Linterp(primitive.UVs[from], primitive.UVs[to], t, &cutUVs[cut]);
						if (hasNormals)
						{
							GJUtils::Linterp(primitive.Normals[from], primitive.Normals[to], t, &cutNormals[cut]);
						}
						if (hasColours)
						{
							cutColours[cut] = LH3DColor(LH3D_COLOR_WHITE);
						}
					}

					long first = aloneTarget->Positions.GetSize();
					aloneTarget->Triangles.PushBack(SLONGTriangle(first, first + 1, first + 2));
					long index = corners[alone];
					aloneTarget->Positions.PushBack(primitive.Positions[index]);
					aloneTarget->Positions.PushBack(cutPositions[0]);
					aloneTarget->Positions.PushBack(cutPositions[1]);
					aloneTarget->UVs.PushBack(primitive.UVs[index]);
					aloneTarget->UVs.PushBack(cutUVs[0]);
					aloneTarget->UVs.PushBack(cutUVs[1]);
					if (hasNormals)
					{
						aloneTarget->Normals.PushBack(primitive.Normals[index]);
						aloneTarget->Normals.PushBack(cutNormals[0]);
						aloneTarget->Normals.PushBack(cutNormals[1]);
					}
					if (hasColours)
					{
						aloneTarget->Colours.PushBack(primitive.Colours[index]);
						aloneTarget->Colours.PushBack(cutColours[0]);
						aloneTarget->Colours.PushBack(cutColours[1]);
					}

					first = pairTarget->Positions.GetSize();
					pairTarget->Triangles.PushBack(SLONGTriangle(first, first + 1, first + 3));
					pairTarget->Triangles.PushBack(SLONGTriangle(first, first + 3, first + 2));
					long next = corners[(alone + 1) % 3];
					long last = corners[(alone + 2) % 3];
					pairTarget->Positions.PushBack(primitive.Positions[next]);
					pairTarget->Positions.PushBack(primitive.Positions[last]);
					pairTarget->Positions.PushBack(cutPositions[0]);
					pairTarget->Positions.PushBack(cutPositions[1]);
					pairTarget->UVs.PushBack(primitive.UVs[next]);
					pairTarget->UVs.PushBack(primitive.UVs[last]);
					pairTarget->UVs.PushBack(cutUVs[0]);
					pairTarget->UVs.PushBack(cutUVs[1]);
					if (hasNormals)
					{
						pairTarget->Normals.PushBack(primitive.Normals[next]);
						pairTarget->Normals.PushBack(primitive.Normals[last]);
						pairTarget->Normals.PushBack(cutNormals[0]);
						pairTarget->Normals.PushBack(cutNormals[1]);
					}
					if (hasColours)
					{
						pairTarget->Colours.PushBack(primitive.Colours[next]);
						pairTarget->Colours.PushBack(primitive.Colours[last]);
						pairTarget->Colours.PushBack(cutColours[0]);
						pairTarget->Colours.PushBack(cutColours[1]);
					}
				}
			}
		}
	}
}

void UR_ExplodeObject2::ExplodeMesh2(AtomCollection* collection, const GJArray<long>& next_groups, LH3DMesh* mesh,
                                     const LHMatrix& matrix, long max_depth, const LHPoint& centre, float force) const
{
	GJMesh* whole = NEW(685) GJMesh;
	whole->CopyFromLH3DMesh(mesh, true, false);
	GJVector<GJMesh*>* pieces = NEW(689) GJVector<GJMesh*>;
	pieces->PushBack(whole);
	for (long depth = 0; depth < MaxDepth; depth++)
	{
		GJVector<GJMesh*>* halves = NEW(695) GJVector<GJMesh*>;
		for (long i = 0; i < pieces->GetSize(); i++)
		{
			GJMesh*         front = NEW(699) GJMesh;
			GJMesh*         back = NEW(700) GJMesh;
			LH3DBoundingBox box;
			(*pieces)[i]->GetBoundingBox(&box);
			LHPoint direction;
			PSysManager::PSysRandR3(&direction);
			direction.SetLength(1.0f);
			LHPlane plane(direction, 0.0f);
			LHPoint boxCentre(&box.centre);
			plane.Distance = -direction.DotProduct(boxCentre);
			ClipToPlane(plane, (*pieces)[i], front, back);
			if (front->GetNumVertices() == 0)
			{
				delete front;
				front = NULL;
			}
			else
			{
				halves->PushBack(front);
			}
			if (back->GetNumVertices() == 0)
			{
				delete back;
				back = NULL;
			}
			else
			{
				halves->PushBack(back);
			}
			delete (*pieces)[i];
			(*pieces)[i] = NULL;
		}
		delete pieces;
		pieces = halves;
	}

	for (long i = 0; i < pieces->GetSize(); i++)
	{
		AtomCore*             core = AtomCore::Create();
		RenderParticleGJMesh* particle = NEW(744) RenderParticleGJMesh;
		particle->UseLandscapeColour = true;
		GJMesh::CopyGJMesh(*(*pieces)[i], &particle->Mesh);
		core->Particle = particle;
		collection->InitNewAtom(core, next_groups);
		particle->Mesh.TransformAllPoints(matrix);
		LH3DBoundingBox box;
		particle->Mesh.GetBoundingBox(&box);
		LHMatrix toCentre;
		toCentre.Translation(box.centre * -1.0f);
		particle->Mesh.TransformAllPoints(toCentre);
		LHMatrix rotation;
		rotation.SetIdentity();
		core->SetRotationMatrix(rotation);
		core->LocalPos = box.centre;
		LHPoint blast = box.centre - centre;
		blast.SetLength(force);
		LHPoint velocity;
		PSysManager::PSysRandR3(&velocity);
		velocity.SetLength(blast.GetNorme() * RandomFactor);
		velocity.y *= EXPLODE_MESH_RANDOM_LIFT;
		velocity += blast;
		core->Velocity = velocity;
	}
}

// BW1W120 00d4e350 BW1M119 01b420f8
static GJVector<TEdgeInfo> EdgeInfos;
// BW1W120 00d4e338 BW1M119 01b420d4
static GJSortableVector<TEdge> Edges;

void UR_ExplodeObject::ExplodeMesh(AtomCollection* collection, const GJArray<long>& next_groups, LH3DMesh* mesh,
                                   const LHMatrix& matrix, long max_trigs_per_frag, const LHPoint& centre,
                                   float force) const
{
	for (long i = 0; i < mesh->SubmeshCount; i++)
	{
		LH3DSubMesh* subMesh = mesh->submeshes[i];
		if (!(subMesh->GetLod() & LH3D_MESH_LOD_NEAR) || subMesh->GetStatus() != 0)
		{
			continue;
		}
		for (long j = 0; j < subMesh->GetPrimitiveCount(); j++)
		{
			LH3DPrimitive* primitive = subMesh->GetListPtrPrimitive()[j];
			LH3DVertex*    vertices = primitive->Vertices;
			long           numTriangles = primitive->NumTriangles;
			EdgeInfos.SetSize(0);
			EdgeInfos.SetCapacity(numTriangles * 3);
			Edges.SetCapacity(numTriangles * 3);
			Edges.SetSize(0);
			long triangle;
			for (triangle = 0; triangle < numTriangles; triangle++)
			{
				LH3DTriangle& corners = primitive->Triangles[triangle];
				for (long side = 0; side < 3; side++)
				{
					TEdge edge;
					GetEdge(side, vertices, corners, &edge);
					Edges.Add(edge);
				}
			}
			Edges.Sort();
			Edges.RemoveDuplicates();
			EdgeInfos.SetSize(Edges.GetSize());
			for (long k = 0; k < Edges.GetSize(); k++)
			{
				EdgeInfos[k].Edge = Edges[k];
			}
			for (triangle = 0; triangle < numTriangles; triangle++)
			{
				LH3DTriangle& corners = primitive->Triangles[triangle];
				for (long side = 0; side < 3; side++)
				{
					TEdge edge;
					GetEdge(side, vertices, corners, &edge);
					long index = Edges.FindIndex(edge);
					if (index >= 0)
					{
						EdgeInfos[index].Triangles.PushBack(triangle);
					}
				}
			}

			GJArray<bool> used;
			used.SetSize(primitive->NumTriangles);
			for (triangle = 0; triangle < numTriangles; triangle++)
			{
				used[triangle] = false;
			}

			long first = 0;
			while (first < numTriangles)
			{
				AtomCore*             core = AtomCore::Create();
				RenderParticleGJMesh* particle = NEW(878) RenderParticleGJMesh;
				particle->UseLandscapeColour = true;
				core->Particle = particle;
				collection->InitNewAtom(core, next_groups);
				particle->Mesh.SubMeshes.SetSize(1);
				particle->Mesh.SubMeshes[0].Primitives.SetSize(1);
				GJPrimitive& fragment = particle->Mesh.SubMeshes[0].Primitives[0];
				fragment.Material = &primitive->Material;

				long count = 0;
				long current = first;
				bool found;
				for (;;)
				{
					found = false;
					fragment.AddPoly(primitive, current);
					count++;
					used[current] = true;
					for (long side = 0; side < 3 && !found; side++)
					{
						TEdge edge;
						GetEdge(side, vertices, primitive->Triangles[current], &edge);
						long index = Edges.FindIndex(edge);
						if (index >= 0)
						{
							TEdgeInfo& info = EdgeInfos[index];
							for (long k = 0; k < info.Triangles.GetSize() && !found; k++)
							{
								if (!used[info.Triangles[k]])
								{
									current = info.Triangles[k];
									found = true;
								}
							}
						}
					}
					if (!found || count > max_trigs_per_frag)
					{
						break;
					}
				}
				while (first < numTriangles && used[first])
				{
					first++;
				}

				LHPoint middle(0.0f, 0.0f, 0.0f);
				long    vertex;
				for (vertex = 0; vertex < fragment.Positions.GetSize(); vertex++)
				{
					matrix.TransformPoint(fragment.Positions[vertex]);
					middle += fragment.Positions[vertex];
				}
				middle *= 1.0f / fragment.Positions.GetSize();
				for (vertex = 0; vertex < fragment.Positions.GetSize(); vertex++)
				{
					fragment.Positions[vertex] -= middle;
				}
				LHMatrix rotation;
				rotation.SetIdentity();
				core->SetRotationMatrix(rotation);
				core->LocalPos = middle;
				LHPoint blast = middle - centre;
				blast.SetLength(force);
				LHPoint velocity;
				PSysManager::PSysRandR3(&velocity);
				velocity.SetLength(blast.GetNorme() * RandomFactor);
				velocity.y *= EXPLODE_MESH_RANDOM_LIFT;
				velocity += blast;
				core->Velocity = velocity;
			}
		}
	}
}

struct ExplodeObjectInf
{
	LH3DMesh* Mesh;
	LHMatrix  Matrix;
	LHPoint   Centre;
	float     Force;
	float     Unused;
};

struct ExplodeObjectInf2 : public ExplodeObjectInf
{
};

// BW1W120 00d4e320 BW1M119 01b420b4
static GJVector<ExplodeObjectInf> Explosions;

// BW1W120 00d4e308 BW1M119 01b42094
static GJVector<ExplodeObjectInf2> SecondaryExplosions;

static void AddExplodeObject(LH3DObject* object, const LHMatrix& matrix, const LHPoint& centre, float force,
                             float unused, bool use_second_rule)
{
	LH3DMesh* mesh = object->GetMesh();
	if (mesh == NULL)
	{
		return;
	}
	if (use_second_rule)
	{
		ExplodeObjectInf2 inf;
		inf.Mesh = mesh;
		inf.Matrix = matrix;
		inf.Centre = centre;
		inf.Force = force;
		inf.Unused = unused;
		SecondaryExplosions.PushBack(inf);
	}
	else
	{
		ExplodeObjectInf inf;
		inf.Mesh = mesh;
		inf.Matrix = matrix;
		inf.Centre = centre;
		inf.Force = force;
		inf.Unused = unused;
		Explosions.PushBack(inf);
	}
}

void UR_ExplodeObject2::OnClearMap()
{
	SecondaryExplosions.Clear();
}

void UR_ExplodeObject::OnClearMap()
{
	Explosions.Clear();
}

void PSysGlobal::ExplodeObjectMesh(Object* object, bool unused)
{
	ExplodeObjectMesh(object, object->Pos.GetLHPoint(), PSYS_GLOBAL_EXPLODE_OBJECT_MESH_FORCE,
	                  PSYS_GLOBAL_EXPLODE_OBJECT_MESH_UNUSED, false);
}

void PSysGlobal::ExplodeObjectMesh(Object* object, const LHPoint& point, float force, float unused,
                                   bool use_second_rule)
{
	if (object != NULL && object->Game3dObject != NULL)
	{
		LHMatrix matrix;
		object->GetWorldMatrix(&matrix);
		AddExplodeObject(object->Game3dObject, matrix, point, force, unused, use_second_rule);
	}
}

bool UR_ExplodeObject::ModifyAtomCollection(AtomCollection* collection) const
{
	while (Explosions.GetSize() != 0)
	{
		ExplodeObjectInf inf;
		Explosions.Pop(&inf);
		ExplodeMesh(collection, NextGroups, inf.Mesh, inf.Matrix, MaxTrigsPerFrag, inf.Centre, inf.Force);
	}
	return true;
}

bool UR_ExplodeObject2::ModifyAtomCollection(AtomCollection* collection) const
{
	while (SecondaryExplosions.GetSize() != 0)
	{
		ExplodeObjectInf2 inf;
		SecondaryExplosions.Pop(&inf);
		ExplodeMesh2(collection, NextGroups, inf.Mesh, inf.Matrix, MaxDepth, inf.Centre, inf.Force);
	}
	return true;
}
