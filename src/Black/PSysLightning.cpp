#include "MapCellConstants.h"
#include "GameTimeConstants.h"
#include "ParticleConstants.h"
#include "HalfLifeConstants.h"
#include "ColourConstants.h"

#include <math.h>

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DMeshVertices.h>
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>

#include "Chain.h"
#include "Creature.h"
#include "DefensiveShield.h"
#include "EffectInfo.h"
#include "EffectValues.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameInfo.h"
#include "GameThingWithPos.h"
#include "Landscape.h"
#include "Map.h"
#include "PSysAtomCore.h"
#include "PSysGlobal.h"
#include "PSysManager.h"
#include "PSysProperties.h"
#include "PSysRules.h"
#include "ParticleCreator.h"
#include "SpellEventInfo.h"
#include "Utils.h"

long UR_ObjectArcer::AtomData::NumInstances;
long UR_LightningStrike::AtomData::NumInstances;

GJDoubleLinkList<UR_Lightning_CollectionData> UR_Lightning_CollectionData::List;

UR_Lightning_CollectionData::UR_Lightning_CollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier), Previous(NULL), Next(NULL)
{
	TargetDistance = 1.0f;
	FirstUpdate = true;
	Heading = 0.0f;
	field_0x5a = false;
	TimeSinceSearch = 0.0f;
	CommonHelper = NULL;
	CommonHelped = NULL;
	NumLightningObjects = 0;
	NumTargets = 0;
	CreationTurn = GGame::g_game->data.GameTurn;
	ParentCollection = NULL;
	const UR_Lightning* rule = dynamic_cast<const UR_Lightning*>(modifier);
	if (rule)
	{
		CastingFromHand = rule->CastingFromHand;
	}
	List.InsertIntoList(this);
}

UR_Lightning_CollectionData::~UR_Lightning_CollectionData()
{
	if (CommonHelped)
	{
		CommonHelped->SetCommonHelper(NULL, -1);
	}
	if (CommonHelper)
	{
		CommonHelper->CommonHelped = NULL;
	}
	for (long i = 0; i < Collections.GetSize(); i++)
	{
		if (Collections[i].Collection && Collections[i].OwnsCollection)
		{
			delete Collections[i].Collection;
		}
	}
	List.RemoveFromList(this);
}

bool UR_Lightning::IsValidTarget(GameThingWithPos* thing) const
{
	if (thing->IsSpellSeed())
	{
		return false;
	}
	return true;
}

UR_Lightning::UR_Lightning(PersistentOwner* owner) : AtomCreateRule(owner)
{
	FP_ForkScale = NULL;
	SearchRadius = NULL;
	DefaultSearchRadius = 20.0f;
	MaxLightningObjects = 50;
	MinLightningObjects = 3;
	MaxLightningObjectsAtOnce = 10;
	field_0x5c = 50.0f;
	MaxJointsPerFork = 10;
	ForkGroup = -1;
	CommonGlowGroup = -1;
	LightMapGroup = -1;
	SplitAngle = HALF_PI_F;
	RandomFrac = 0.1f;
	ForkScale = 1.0f;
	PCreatorLightMapAtom = NULL;
	AverageLightmapLife = 0.5f;
	CastingFromHand = true;
	RenewTargetsOnMove = false;
	RenewTargetsOnMoveFrac = 0.5f;
	RenewSearchEvery = 1.0f;
	TakeTargetsFromManager = false;
	NumTexturesToTile = -1;
	CommonForkScale = 3.0f;
}

float UR_Lightning::GetSearchRadius() const
{
	if (SearchRadius)
	{
		return SearchRadius->GetValue();
	}
	return DefaultSearchRadius;
}

void LightningObjectInfo::GetTargetPos(LHPoint* pos) const
{
	if (Valid)
	{
		Object* target = GetTarget();
		if (target)
		{
			GLandscape::ConvertMapCoordToLandscapePoint(target->Pos, *pos);
			pos->y += target->GetHeight();
		}
	}
	else
	{
		*pos = Position;
	}
}

void UR_Lightning::CreateLightMapAtom(PSysManager* manager, const LHPoint& pos) const
{
	if (LightMapGroup != -1)
	{
		AtomCore* atom = manager->CreateAtomInBaseGroup(LightMapGroup, -1);
		if (atom)
		{
			if (PCreatorLightMapAtom)
			{
				atom->Particle = PCreatorLightMapAtom->CreateParticle(atom);
			}
			atom->SetLocalPos(pos);
		}
	}
}

void UR_Lightning::FindTargetsInTriangle(AtomCollection* collection, UR_Lightning_CollectionData* data) const
{
	float     radius = GetSearchRadius();
	LHPoint   centre = data->Position;
	float     heading = data->Heading;
	float     cosHeading = cosf(heading);
	float     sinHeading = sinf(heading);
	float     cosSplit = cosf(SplitAngle);
	long      maxTargets = data->NumTargets;
	MapCoords coords(centre.X(), centre.Z());
	long      size = (long)ceil(radius / MetresPerMapCell);
	long      count = 4 * size * size;
	float     maxDist = 0.0f;
	long      spiralX = 1;
	long      spiralZ = 1;
	while (count != 0)
	{
		LHPoint cellPos;
		cellPos.x = coords.WholeX() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
		cellPos.z = coords.WholeZ() * (MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL);
		float distSq = cellPos.GetDistance2DSq(centre);
		if (maxDist * maxDist < distSq)
		{
			maxDist = sqrt(distSq);
		}
		if (data->Targets.GetSize() < maxTargets && coords.InBounds() == true)
		{
			MapCellIterator it = coords.ToMap()->GetFirstIterator();
			while (it.object && data->Targets.GetSize() < maxTargets)
			{
				if (it->IsAvailable() == true && coords.IsEqual(it->Pos.ToMap()) && IsValidTarget(it.object))
				{
					LHPoint pos;
					GLandscape::ConvertMapCoordToLandscapePoint(it->Pos, pos);
					LHPoint dir(pos.x - centre.x, 0.0f, pos.z - centre.z);
					dir.Normalize();
					if (dir.x * cosHeading + dir.z * sinHeading > cosSplit)
					{
						LightningObjectInfo info;
						info.Target = it.object;
						info.Valid = true;
						info.InRange = true;
						data->Targets.PushBack(info);
					}
				}
				it.object = it.object->GetMapChild(*it.cell);
				it.MoveToMobileObsIfNeededAndPoss();
			}
		}
		coords += *GUtils::Spiral(spiralX, spiralZ);
		count--;
	}
	if (data->Targets.GetSize() < MinLightningObjects)
	{
		long missing = MinLightningObjects - data->Targets.GetSize();
		for (long i = 0; i < missing; i++)
		{
			LightningObjectInfo info;
			LHPoint             pos;
			pos.Set(centre);
			float   angle = PSysManager::PSysFloatRand(QUARTER_PI_F) + heading;
			float   distance = PSysManager::PSysFloatRand(radius * LIGHTNING_RANDOM_RADIUS_SCALE);
			LHPoint offset;
			offset.Set(cosf(angle), 0.0f, sinf(angle));
			pos += offset * distance;
			pos.y = LH3DIsland::GetAltitude(pos) + LIGHTNING_TARGET_HEIGHT;
			info.Position.Set(pos);
			info.Valid = false;
			info.InRange = true;
			data->Targets.PushBack(info);
		}
	}
	GJVector<Creature*> creatures;
	for (long j = 0; j < data->Targets.GetSize(); j++)
	{
		LightningObjectInfo& info = data->Targets[j];
		if (info.GetTarget() && info.GetTarget()->IsCreature())
		{
			Creature* creature = dynamic_cast<Creature*>(info.GetTarget());
			if (creature && creature->GetFizzCurr() < LIGHTNING_CREATURE_FIZZ_LIMIT)
				creatures.PushBack(creature);
		}
	}
	if (creatures.GetSize() > 0)
	{
		for (long k = 0; k < data->Targets.GetSize(); k++)
		{
			data->Targets[k].Target = creatures[k % creatures.GetSize()];
			data->Targets[k].Valid = true;
		}
	}
}

void UR_Lightning::FindTargetsInCircle(AtomCollection* collection, UR_Lightning_CollectionData* data) const
{
	float     radius = GetSearchRadius();
	LHPoint   centre = data->Position;
	long      maxTargets = data->NumTargets;
	MapCoords coords(centre.X(), centre.Z());
	long      size = (long)ceil(radius / MetresPerMapCell);
	float     radiusSq = radius * radius;
	long      count = size * size;
	long      spiralX = 1;
	long      spiralZ = 1;
	while (count != 0)
	{
		if (data->Targets.GetSize() < maxTargets && coords.InBounds() == true)
		{
			MapCellIterator it = coords.ToMap()->GetFirstIterator();
			while (it.object && data->Targets.GetSize() < maxTargets)
			{
				if (it->IsAvailable() == true && coords.IsEqual(it->Pos.ToMap()) && IsValidTarget(it.object))
				{
					LHPoint pos;
					GLandscape::ConvertMapCoordToLandscapePoint(it->Pos, pos);
					if (pos.GetDistance2DSq(centre) < radiusSq)
					{
						LightningObjectInfo info;
						info.Target = it.object;
						info.Valid = true;
						info.InRange = true;
						data->Targets.PushBack(info);
					}
				}
				it.object = it.object->GetMapChild(*it.cell);
				it.MoveToMobileObsIfNeededAndPoss();
			}
		}
		coords += *GUtils::Spiral(spiralX, spiralZ);
		count--;
	}
	if (data->Targets.GetSize() < MinLightningObjects)
	{
		long missing = MinLightningObjects - data->Targets.GetSize();
		for (long i = 0; i < missing; i++)
		{
			LightningObjectInfo info;
			LHPoint             pos;
			pos.Set(centre);
			float   angle = PSysManager::PSysFloatRand(TWO_PI);
			float   distance = PSysManager::PSysFloatRand(radius * LIGHTNING_RANDOM_RADIUS_SCALE);
			LHPoint offset;
			offset.Set(cosf(angle), 0.0f, sinf(angle));
			pos += offset * distance;
			pos.y = LH3DIsland::GetAltitude(pos) + LIGHTNING_TARGET_HEIGHT;
			info.Position.Set(pos);
			info.Valid = false;
			info.InRange = true;
			data->Targets.PushBack(info);
		}
	}
}

void UR_Lightning::FindTargetsFromManager(AtomCollection* collection, UR_Lightning_CollectionData* data) const
{
	float        radius = GetSearchRadius();
	LHPoint      centre = data->Position;
	MapCoords    coords(centre.X(), centre.Z());
	long         size = (long)ceil(radius / MetresPerMapCell);
	float        radiusSq = radius * radius;
	PSysManager* manager = collection->Manager;
	while (manager->Targets.GetSize() > 0)
	{
		LHPoint pos;
		manager->Targets.TakeTarget(&pos);
		if (pos.GetDistance2DSq(centre) < radiusSq)
		{
			LightningObjectInfo info;
			info.Position.Set(pos);
			info.Valid = false;
			info.InRange = true;
			data->Targets.PushBack(info);
		}
	}
	if (data->Targets.GetSize() < MinLightningObjects)
	{
		long missing = MinLightningObjects - data->Targets.GetSize();
		for (long i = 0; i < missing; i++)
		{
			LightningObjectInfo info;
			LHPoint             pos;
			pos.Set(centre);
			float   angle = PSysManager::PSysFloatRand(TWO_PI);
			float   distance = PSysManager::PSysFloatRand(radius * LIGHTNING_RANDOM_RADIUS_SCALE);
			LHPoint offset;
			offset.Set(cosf(angle), 0.0f, sinf(angle));
			pos += offset * distance;
			pos.y = LH3DIsland::GetAltitude(pos) + LIGHTNING_TARGET_HEIGHT;
			info.Position = pos;
			info.Valid = false;
			info.InRange = true;
			data->Targets.PushBack(info);
		}
	}
}

void UR_Lightning::CreateTargets(AtomCollection* collection, UR_Lightning_CollectionData* data) const
{
	data->TimeSinceSearch = 0.0f;
	data->Targets.Clear();
	data->LastSearchPosition = data->Position;
	if (CastingFromHand)
	{
		FindTargetsInTriangle(collection, data);
	}
	else if (TakeTargetsFromManager)
	{
		FindTargetsFromManager(collection, data);
	}
	else
	{
		FindTargetsInCircle(collection, data);
	}
	data->NumLightningObjects =
		MaxLightningObjectsAtOnce > data->Targets.GetSize() ? data->Targets.GetSize() : MaxLightningObjectsAtOnce;
	data->ForkTargets.SetSize((data->NumLightningObjects + 1) * 2);
	for (long i = 0; i < data->ForkTargets.GetSize(); i++)
	{
		data->ForkTargets[i].SetCapacity(data->NumLightningObjects);
		data->ForkTargets[i].SetExpandable(false);
	}
	long    ticks = (long)(AverageLightmapLife / (GameInfo.MillisecondsPerGameTurn * 0.001f));
	LHPoint centre(0, 0, 0);
	for (long j = 0; j < data->Targets.GetSize(); j++)
	{
		data->Targets[j].LightMapTicks = PSysManager::PSysRand(ticks);
		LHPoint pos;
		data->Targets[j].GetTargetPos(&pos);
		centre += pos;
	}
	centre *= 1.0f / data->Targets.GetSize();
	data->TargetDistance = centre.GetRange(data->Position);
	data->TargetCentre = centre;
}

PSysManager* UR_Lightning_CollectionData::GetManager() const
{
	return ParentCollection ? ParentCollection->Manager : NULL;
}

void UR_Lightning::CreateObjectArc(PSysManager* manager, UR_Lightning_CollectionData* data,
                                   LightningObjectInfo& info) const
{
	Object* target = info.GetTarget();
	if (target && target->Game3dObject && !target->Game3dObject->IsAnimated())
	{
		PSysGlobal::AddObjectArcer(info.GetTarget());
	}
}

void UR_Lightning::RecursiveUpdateForkStructure(long depth, UR_Lightning_CollectionData* data,
                                                CollectionAndOwnership& fork, const LHPoint& start,
                                                const GJVector<long>& targets, float scale) const
{
	AtomCollection* collection = static_cast<AtomCollection*>(fork.Collection);
	if (!collection || targets.GetSize() < 1)
		return;
	fork.OwnsCollection = false;
	collection->SetParentAtom(data->ParentCollection->Atoms.First);
	float        childScale = scale;
	PSysManager* manager = collection->Manager;
	bool         continueFork = false;
	if (IsCastingFromHand(manager))
	{
		LHPoint ref = data->Position;
		float   from = depth == 0 ? 1.0f : 0.0f;
		float   to = 0.0f;
		float   step = 1.0f / (collection->Atoms.GetCount() - 1.0f);
		long    index = 0;
		for (AtomCore* joint = collection->Atoms.First; joint; joint = joint->Next)
		{
			DrawOffset* offset = joint->GetDrawOffset();
			if (!offset)
				return;
			offset->SetRefPos(ref, GJUtils::Linterp(from, to, index * step));
			index++;
		}
	}
	bool    stop = false;
	LHPoint centre(0.0f, 0.0f, 0.0f);
	for (long i = 0; i < targets.GetSize(); i++)
	{
		if (data->Targets[targets[i]].InRange)
		{
			LHPoint pos;
			data->Targets[targets[i]].GetTargetPos(&pos);
			centre += pos;
		}
	}
	centre *= 1.0f / targets.GetSize();
	LHPoint end;
	if (depth == 0 && data->CommonHelped)
	{
		end = data->CommonForkPosition;
		stop = true;
	}
	else if (depth == 0 && data->CommonHelper)
	{
		end = data->CommonHelper->CommonForkPosition;
		childScale = scale * CommonForkScale;
		continueFork = true;
	}
	else if (targets.GetSize() >= 2)
	{
		GJUtils::Linterp(start, centre, PSysManager::PSysFloatRand(LIGHTNING_SPLIT_RANGE) + LIGHTNING_MIN_SPLIT, &end);
	}
	else
		end = centre;
	float hitX, hitZ;
	if (LH3DIsland::RayCast(start, end, &hitX, &hitZ))
	{
		hitX -= start.X();
		hitZ -= start.Z();
		if (end.GetDistance2DSq(start) > hitX * hitX + hitZ * hitZ)
			return;
	}
	DefensiveShield* shield = TDefensiveShields::IsPointInAMagicalShield(end, LIGHTNING_SHIELD_RADIUS);
	if (shield)
	{
		LHPoint hit;
		shield->FindIntersect(start, end, LIGHTNING_SHIELD_RADIUS, &hit);
		SpellEventInfo event(SPELL_EVENT_TYPE_SPELL, hit);
		event.Target = shield->GetOwnerSpell();
		event.Strength *= !data->CommonHelper ? 1.0f : LIGHTNING_COMBINED_STRENGTH;
		if (!manager->SpellEvent(event))
		{
			end = hit;
			stop = true;
		}
		shield->SetHitPoint(hit);
	}
	long  nextDepth = depth + 1;
	float startScale = scale * data->ForkScale / (depth + 1.0f);
	float endScale = scale * data->ForkScale / (nextDepth + 1.0f);
	float length = end.GetRange(start);
	if (collection->ParticleChain && NumTexturesToTile != -1)
	{
		long tiles = (long)(NumTexturesToTile * length / data->TargetDistance);
		collection->ParticleChain->NumTexturesForWholeChain = GJUtils::Max2(1L, tiles);
	}
	bool      opaque = scale > 1.0f;
	float     step = 1.0f / (collection->Atoms.GetCount() - 1.0f);
	long      index = 0;
	AtomCore* last = NULL;
	for (AtomCore* atom = collection->Atoms.First; atom; atom = atom->Next)
	{
		LHPoint pos;
		GJUtils::Linterp(start, end, index * step, &pos);
		if (index && index != collection->Atoms.GetCount() - 1)
		{
			pos.x += (PSysManager::PSysFloatRand(RandomFrac * 2.0f) - RandomFrac) * length;
			pos.z += (PSysManager::PSysFloatRand(RandomFrac * 2.0f) - RandomFrac) * length;
		}
		atom->SetLocalPos(pos);
		atom->SetScale(GJUtils::Linterp(startScale, endScale, index * step));
		atom->SetAlpha(opaque ? 255 : LIGHTNING_MIN_ALPHA + PSysManager::PSysRand(255 - LIGHTNING_MIN_ALPHA));
		last = atom;
		index++;
	}
	if (targets.GetSize() >= 2 && !stop)
	{
		GJVector<long>& first = data->ForkTargets[data->NextForkTargets++];
		GJVector<long>& second = data->ForkTargets[data->NextForkTargets++];
		LHPoint         direction(centre.x - start.x, 0.0f, centre.z - start.z);
		for (long j = 0; j < targets.GetSize(); j++)
		{
			LHPoint pos;
			data->Targets[targets[j]].GetTargetPos(&pos);
			LHPoint toTarget(pos.x - end.x, 0.0f, pos.z - end.z);
			if (toTarget * direction > 0.0f)
				first.PushBack(targets[j]);
			else
				second.PushBack(targets[j]);
		}
		if (first.GetSize() == 0)
		{
			long target;
			second.Pop(&target);
			first.PushBack(target);
		}
		else if (second.GetSize() == 0)
		{
			long target;
			first.Pop(&target);
			second.PushBack(target);
		}
		const LHPoint&          forkPos = last->GetLocalPos();
		CollectionAndOwnership& left = data->Collections[data->NextCollection++];
		if (!left.Collection)
			return;
		RecursiveUpdateForkStructure(nextDepth, data, left, forkPos, first, childScale);
		CollectionAndOwnership& right = data->Collections[data->NextCollection++];
		if (!right.Collection)
			return;
		RecursiveUpdateForkStructure(nextDepth, data, right, forkPos, second, childScale);
	}
	else if (targets.GetSize() == 1 && continueFork)
	{
		GJVector<long>& next = data->ForkTargets[data->NextForkTargets++];
		next.PushBack(targets[0]);
		CollectionAndOwnership& child = data->Collections[data->NextCollection++];
		if (!child.Collection)
			return;
		RecursiveUpdateForkStructure(nextDepth, data, child, last->GetLocalPos(), next, childScale);
	}
	else if (!stop)
	{
		LightningObjectInfo& target = data->Targets[targets[0]];
		target.LightMapTicks =
			PSysManager::PSysRand((long)(AverageLightmapLife / (GameInfo.MillisecondsPerGameTurn * 0.001f)));
		CreateLightMapAtom(manager, centre);
		if (!target.Hit && data->TimeSinceSearch > LIGHTNING_ARC_DELAY)
		{
			target.Hit = true;
			CreateObjectArc(manager, data, target);
		}
		LHPoint pos;
		target.GetTargetPos(&pos);
		SpellEventInfo event(SPELL_EVENT_TYPE_LANDSCAPE_COLLIDE, pos);
		event.Strength *= !data->CommonHelper ? 1.0f : LIGHTNING_COMBINED_STRENGTH;
		if (manager->OwnerSpell)
			manager->SpellEvent(event);
		else if (PSysGlobal::ApplyLightningEffect)
		{
			EffectValues effect;
			effect.Setup(&GEffectInfo::GetInfo()[EFFECT_INFO_WEATHER_LIGHTNING], NULL, NULL);
			effect.ApplyEffectToPoint(pos);
		}
		if (data->CommonHelper)
		{
			PSysManager* helper = data->CommonHelper->GetManager();
			if (helper)
				helper->SpellEvent(event);
		}
	}
}

void UR_Lightning::UpdateForkStructure(AtomCollection* collection, UR_Lightning_CollectionData* data) const
{
	data->ForkScale = ForkScale;
	if (FP_ForkScale)
	{
		data->ForkScale *= FP_ForkScale->GetValue();
	}
	if (!collection->Atoms.First)
	{
		return;
	}
	for (long i = 0; i < data->ForkTargets.GetSize(); i++)
	{
		data->ForkTargets[i].Clear();
	}
	for (long j = 0; j < data->Targets.GetSize(); j++)
	{
		LightningObjectInfo& target = data->Targets[j];
		if (target.LightMapTicks > 0)
		{
			target.LightMapTicks--;
		}
	}
	GJVector<long>& targets = data->ForkTargets[0];
	if (data->CommonHelped || data->CommonHelper)
	{
		long start = PSysManager::PSysRand(data->Targets.GetSize());
		for (long k = 0; k < data->Targets.GetSize(); k++)
		{
			long index = (start + k) % data->Targets.GetSize();
			if (data->Targets[index].InRange)
			{
				targets.PushBack(index);
				break;
			}
		}
	}
	else
	{
		long  half = (data->Targets.GetSize() + 1L) / 2L;
		long  limit = data->NumLightningObjects > half ? half : data->NumLightningObjects;
		float chance = (float)limit / data->Targets.GetSize();
		for (long index = 0; index < data->Targets.GetSize(); index++)
		{
			if (data->Targets[index].InRange && PSysManager::PSysFloatRand(1.0f) < chance)
			{
				targets.PushBack(index);
				if (targets.GetSize() == limit)
				{
					break;
				}
			}
		}
	}
	if (data->Collections.GetSize() > 0 && targets.GetSize() > 0)
	{
		data->NextForkTargets = 1;
		LHPoint startPos = data->Position;
		data->NextCollection = 1;
		long fork = PSysManager::PSysRand(data->Collections.GetSize() * 2);
		if (fork < data->Collections.GetSize())
		{
			data->SelectedCollection = data->Collections[fork].Collection;
		}
		else
		{
			data->SelectedCollection = NULL;
		}
		RecursiveUpdateForkStructure(0, data, data->Collections[0], startPos, targets, 1.0f);
	}
}

void UR_Lightning::CreateForkStructure(AtomCollection* collection, UR_Lightning_CollectionData* data) const
{
	long numForks = data->Targets.GetSize() * 2;
	data->Collections.SetCapacity(numForks);
	if (ForkGroup == collection->Group)
	{
		return;
	}
	GJArray<long> groups;
	groups.SetSize(numForks);
	groups.FillWith(groups.GetSize(), ForkGroup);
	AtomCore* atom;
	while ((atom = collection->Atoms.Head()) != NULL)
	{
		collection->DeleteFromAtomList(atom);
	}
	AtomCore* parent = AtomCore::Create();
	collection->InitNewAtom(parent, groups);
	ParticleBaseChainCreator* creator = PCreator->IsParticleBaseChainCreator();
	if (!creator)
	{
		return;
	}
	for (GJDoubleLinkList<AtomCollection>::Iterator fork(parent->SubCollections); !fork.IsFinished(); fork++)
	{
		CollectionAndOwnership entry;
		entry.Collection = fork.GetRef();
		data->Collections.PushBack(entry);
		fork->InterpolateDrawPos = false;
		fork->ParticleChain = creator->CreateChain(MaxJointsPerFork);
		if (!fork->ParticleChain)
		{
			return;
		}
		for (long i = 0; i < MaxJointsPerFork; i++)
		{
			AtomCore* joint = AtomCore::Create();
			joint->Particle = creator->CreateChainParticle(joint, fork->ParticleChain, i);
			fork->InitNewAtom(joint, -1);
		}
		if (IsCastingFromHand(collection->Manager))
		{
			for (GJDoubleLinkList<AtomCore>::Iterator atom(fork->Atoms); !atom.IsFinished(); atom++)
			{
				atom->SetDrawOffset(NEW(467) DrawOffsetLT);
			}
		}
	}
}

void UR_Lightning::RenewTargets(AtomCollection* collection, UR_Lightning_CollectionData* data) const
{
	if ((RenewSearchEvery > 0.0f && data->TimeSinceSearch > RenewSearchEvery) ||
	    (RenewTargetsOnMove &&
	     data->LastSearchPosition.GetDistanceSq(data->Position) >
	         (GetSearchRadius() * RenewTargetsOnMoveFrac) * (GetSearchRadius() * RenewTargetsOnMoveFrac)))
	{
		CreateTargets(collection, data);
	}
}

bool UR_Lightning::ActualModify(AtomCollection* collection) const
{
	UR_Lightning_CollectionData* data;
	collection->GetModifierData(this, data);
	data->ParentCollection = collection;
	PSysManager* manager = collection->Manager;
	if (manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN))
	{
		AtomCore* atom;
		while ((atom = collection->Atoms.Head()) != NULL)
		{
			collection->DeleteFromAtomList(atom);
		}
		return false;
	}
	if (CastingFromHand)
	{
		collection->Manager->GetCurrentGesturePosn(&data->Position);
		data->Heading = collection->Manager->GetCurrentHeading();
	}
	else
	{
		data->Position = *collection->GetCurrentParentPos();
		data->Heading = 0.0f;
	}
	if (data->FirstUpdate == true)
	{
		data->FirstUpdate = false;
		data->NumTargets = MaxLightningObjects;
		CreateTargets(collection, data);
		data->NumTargets = data->Targets.GetSize();
		CreateForkStructure(collection, data);
	}
	if (collection->Atoms.Head() == NULL)
	{
		return false;
	}
	AtomCore* atom = collection->Atoms.Head();
	atom->SetLocalPos(data->Position);
	CheckForCommonLightning(collection, data);
	RenewTargets(collection, data);
	bool enabled = true;
	if (!manager->IsInState(PSYS_MANAGER_STATE_ENABLED))
	{
		enabled = false;
	}
	if (SoundLightning.Action != PSYS_SOUND_ACTION_NONE)
	{
		PSysSound* sound = atom->GetSoundOfAction(SoundLightning.Action);
		if (enabled)
		{
			if (!sound)
			{
				atom->StartSound(SoundLightning);
			}
		}
		else if (sound)
		{
			atom->StopSound(sound);
		}
	}
	for (long i = 0; i < data->Collections.GetSize(); i++)
	{
		CollectionAndOwnership& entry = data->Collections[i];
		if (entry.Collection)
		{
			static_cast<AtomCollection*>(entry.Collection)->SetParentAtom(NULL);
			entry.OwnsCollection = true;
		}
	}
	if (enabled)
	{
		UpdateForkStructure(collection, data);
	}
	data->TimeSinceSearch += PSysManager::TimeStep;
	return true;
}

void UR_Lightning::CheckForCommonLightning(AtomCollection* collection, UR_Lightning_CollectionData* data) const
{
	if (!data->CastingFromHand || data->CommonHelper)
		return;
	data->CommonForkPosition = LHPoint(0.0f, 0.0f, 0.0f);
	for (UR_Lightning_CollectionData* other = UR_Lightning_CollectionData::List.First; other; other = other->Next)
	{
		if (!other->CastingFromHand || !other->Targets.GetSize() ||
		    (other->CommonHelper != data && other->CommonHelper))
			continue;
		if (other->CreationTurn < data->CreationTurn)
		{
			LHPoint direction = other->TargetCentre - other->Position;
			LHPoint toTarget = other->TargetCentre - data->Position;
			float   length = direction.Normalize();
			float   distance = toTarget.Normalize();
			LHPoint heading(cosf(data->Heading), 0.0f, sinf(data->Heading));
			LHPoint otherHeading(cosf(other->Heading), 0.0f, sinf(other->Heading));
			if (otherHeading * heading > 0.0f)
			{
				LHPoint average = (direction + heading) * 0.5f;
				LHPoint fork = other->TargetCentre - average * LIGHTNING_COMMON_FORK_FRACTION * min(length, distance);
				LHPoint toFork = fork - data->Position;
				float   forkDistance = toFork.Normalize();
				if (GetSearchRadius() > forkDistance &&
				    toFork.X() * heading.X() + toFork.Z() * heading.Z() > cosf(PI_F * LIGHTNING_COMMON_ANGLE_FRACTION))
				{
					data->CommonForkPosition = fork;
					other->SetCommonHelper(data, CommonGlowGroup);
					return;
				}
			}
		}
		if (other->CommonHelper)
			other->SetCommonHelper(NULL, -1);
	}
}

bool UR_Lightning::IsCastingFromHand(PSysManager* manager) const
{
	if (manager == NULL)
	{
		return false;
	}
	return CastingFromHand && manager->NetUnsafeIsMyInterfaceCasting();
}

void UR_Lightning_CollectionData::ValidateRefs()
{
	for (UR_Lightning_CollectionData* data = List.First; data != NULL; data = data->Next)
	{
		for (long i = 0; i < data->Targets.GetSize(); i++)
		{
			data->Targets[i].ValidateTarget();
		}
	}
}

void LightningObjectInfo::ValidateTarget()
{
	if (InRange && Valid && Target.Get() && !Target.IsValid())
	{
		InRange = false;
	}
}

void UR_Lightning_CollectionData::SetCommonHelper(UR_Lightning_CollectionData* helper, long index)
{
	if (CommonHelper == helper)
	{
		return;
	}
	if (CommonHelper)
	{
		CommonHelper->CommonHelped = NULL;
	}
	if (!helper)
	{
		if (CommonHelper)
		{
			AtomCore* atom = GetLastForkAtom();
			if (atom)
			{
				atom->DeleteSubCollections();
			}
		}
	}
	else
	{
		helper->CommonHelped = this;
		if (!CommonHelper)
		{
			AtomCore* atom = GetLastForkAtom();
			if (atom && !atom->SubCollections.First)
			{
				atom->AddSubCollection(index);
				if (atom->SubCollections.First)
				{
					atom->SubCollections.First->InterpolateDrawPos = false;
				}
			}
		}
	}
	CommonHelper = helper;
}

AtomCore* UR_Lightning_CollectionData::GetLastForkAtom()
{
	AtomCollection* collection = static_cast<AtomCollection*>(Collections[0].Collection);
	if (!collection)
	{
		return NULL;
	}
	AtomCore* last = NULL;
	for (AtomCore* atom = collection->Atoms.First; atom; atom = atom->Next)
	{
		last = atom;
	}
	return last;
}

bool UR_Lightning::ModifyAtomCollection(AtomCollection* collection) const
{
	return ActualModify(collection);
}

GJVector<UR_ObjectArcer::ObjectArcerInf> UR_ObjectArcer::ObjectArcers;

void UR_ObjectArcer::OnClearMap()
{
	ObjectArcers.Clear();
}

void PSysGlobal::AddObjectArcer(Object* target)
{
	if (ProcessObjectArcs == true && UR_ObjectArcer::AtomData::NumInstances < OBJECT_ARCER_MAX_ATOMS)
	{
		UR_ObjectArcer::ObjectArcerInf arc;
		arc.Target = target;
		UR_ObjectArcer::ObjectArcers.PushBack(arc);
	}
}

void UR_ObjectArcer::ModifySubCollection(AtomCollection* collection, AtomData* data) const
{
	if (collection->Atoms.Count == 0)
	{
		CreateArc(collection);
	}
	UpdateArc(collection, data);
}

void UR_ObjectArcer::CreateArc(AtomCollection* collection) const
{
	ParticleBaseChainCreator* creator = ChainCreator->IsParticleBaseChainCreator();
	if (creator)
	{
		collection->InterpolateDrawPos = false;
		collection->ParticleChain = creator->CreateChain(JointsPerArc);
		if (collection->ParticleChain)
		{
			for (long i = 0; i < JointsPerArc; i++)
			{
				AtomCore* atom = AtomCore::Create();
				collection->InitNewAtom(atom, -1);
				atom->Particle = creator->CreateChainParticle(atom, collection->ParticleChain, i);
			}
		}
	}
}

void UR_ObjectArcer::UpdateArc(AtomCollection* collection, AtomData* data) const
{
	float   distance = (data->Start - data->End).GetNorme();
	LHPoint startTangent = data->StartTangent;
	LHPoint endTangent = data->EndTangent;
	LHPoint random;
	PSysManager::PSysRandR3(&random);
	startTangent += random * RandomTangents;
	PSysManager::PSysRandR3(&random);
	endTangent += random * RandomTangents;
	startTangent *= distance * ScaleTangents;
	endTangent *= distance * ScaleTangents;
	SimpleSpline<LHPoint> spline;
	spline.InitParams(data->Start, data->End, startTangent, endTangent);
	float step = 1.0f / (collection->Atoms.GetCount() - 1.0f);
	long  i = 0;
	for (GJDoubleLinkList<AtomCore>::Iterator atom(collection->Atoms); !atom.IsFinished(); atom++)
	{
		LHPoint pos = spline.EvalAtT(i * step);
		LHPoint offset;
		PSysManager::PSysRandR3(&offset);
		pos += offset * distance * RandomFrac;
		atom->SetLocalPos(pos);
		i++;
	}
}

void UR_ObjectArcer::SetUpArcPoints(AtomData* data) const
{
	Object* target = data->Arc.Target.Get();
	if (!target || !target->Game3dObject)
	{
		return;
	}
	Game3DObject* object = target->Game3dObject;
	LH3DMesh*     mesh = object->GetMesh();
	if (!mesh)
	{
		return;
	}
	if (mesh->GetVerticesCount() <= 0)
	{
		return;
	}
	LH3DSubMesh*   submesh = mesh->GetListPtrSubmesh()[PSysManager::PSysRand(mesh->GetSubmeshCount())];
	LH3DPrimitive* primitive = submesh->GetListPtrPrimitive()[PSysManager::PSysRand(submesh->GetPrimitiveCount())];
	data->Points.SetSize(OBJECT_ARCER_POINT_COUNT);
	data->Tangents.SetSize(OBJECT_ARCER_POINT_COUNT);
	for (long j = 0; j < data->Points.GetSize(); j++)
	{
		long index = PSysManager::PSysRand(primitive->GetVerticesCount());
		data->Points[j] = primitive->GetListVertex()[index].position;
		object->matrix.TransformPoint(data->Points[j]);
		data->Tangents[j] = primitive->GetListVertex()[index].normal;
		object->matrix.TransformPoint(data->Tangents[j]);
		data->Tangents[j].Normalize();
	}
}

void UR_ObjectArcer::PickArcPoints(AtomData* data) const
{
	long first = PSysManager::PSysRand(data->Points.GetSize());
	long second = PSysManager::PSysRand(data->Points.GetSize());
	data->Start = data->Points[first];
	data->StartTangent = data->Tangents[first];
	data->End = data->Points[second];
	data->EndTangent = data->Tangents[second];
}

bool UR_ObjectArcer::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	while (ObjectArcers.GetSize() != 0)
	{
		AtomCore* atom = AtomCore::Create();
		collection->InitNewAtom(atom, NextGroups);
		atom->Particle = PCreator->CreateParticle(atom);
		AtomData* data;
		atom->GetModifierData(this, data);
		ObjectArcers.Pop(&data->Arc);
		data->ValidateTarget();
		SetUpArcPoints(data);
		if (data->Points.GetSize() == 0)
		{
			collection->DeleteFromAtomList(atom);
		}
	}
	GJDoubleLinkList<AtomCore>::Iterator atom(collection->Atoms);
	while (!atom.IsFinished())
	{
		GJDoubleLinkList<AtomCore>::Iterator next(atom);
		next++;
		AtomData* data;
		atom->GetModifierData(this, data);
		data->ValidateTarget();
		data->TicksUntilUpdate--;
		if (data->Arc.Target.Get() == NULL)
		{
			collection->DeleteFromAtomList(atom.GetRef());
		}
		else
		{
			if (data->TicksUntilUpdate < 0)
			{
				data->TicksUntilUpdate = PSysManager::PSysRand(AverageTicksPerUpdate);
				PickArcPoints(data);
			}
			if (atom->SubCollections.First == NULL)
			{
				return false;
			}
			ModifySubCollection(atom->SubCollections.First, data);
		}
		atom = next;
	}
	return true;
}

GJVector<UR_LightningStrike::LightningStrikeInf> UR_LightningStrike::LightningStrikes;

void PSysGlobal::AddLightningStrike(const LHPoint& pos, float radius)
{
	if (ProcessLightningStrikes == true)
	{
		UR_LightningStrike::LightningStrikeInf strike;
		strike.Position = pos;
		strike.Radius = radius;
		UR_LightningStrike::LightningStrikes.PushBack(strike);
	}
}

bool UR_LightningStrike::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	while (LightningStrikes.GetSize() != 0)
	{
		LightningStrikeInf strike;
		LightningStrikes.Pop(&strike);
		if (AtomData::NumInstances < LIGHTNING_STRIKE_MAX_ATOMS)
		{
			AtomCore* atom = AtomCore::Create();
			collection->InitNewAtom(atom, NextGroups);
			atom->Particle = PCreator->CreateParticle(atom);
			AtomData* data;
			atom->GetModifierData(this, data);
			data->Position = strike.Position;
			data->Duration = PSysManager::PSysFloatRand(LIGHTNING_STRIKE_MIN_DURATION, LIGHTNING_STRIKE_MAX_DURATION);
			atom->LocalPos = strike.Position;
			PSysSoundAction sound = SoundLightning;
			float           roll = PSysManager::PSysFloatRand(1.0f);
			if (roll < LIGHTNING_STRIKE_LOUD_CHANCE)
			{
				sound.Level = LIGHTNING_STRIKE_LEVEL_LOUD;
			}
			else if (roll < LIGHTNING_STRIKE_MEDIUM_CHANCE)
			{
				sound.Level = LIGHTNING_STRIKE_LEVEL_MEDIUM;
			}
			else
			{
				sound.Level = LIGHTNING_STRIKE_LEVEL_QUIET;
			}
			sound.TravelsAtSpeedOfSound = true;
			sound.AtLandAltitude = true;
			atom->StartSound(sound);
		}
	}
	GJDoubleLinkList<AtomCore>::Iterator atom(collection->Atoms);
	while (!atom.IsFinished())
	{
		GJDoubleLinkList<AtomCore>::Iterator next(atom);
		next++;
		AtomData* data;
		atom->GetModifierData(this, data);
		if (atom->GetAtomAge() > data->Duration)
		{
			collection->DeleteFromAtomList(atom.GetRef());
		}
		atom = next;
	}
	return true;
}

UR_LightningStrike::UR_LightningStrike(PersistentOwner* owner) : AtomCreateRule(owner) {}

void UR_LightningStrike::OnClearMap()
{
	LightningStrikes.Clear();
}

void UR_ObjectArcer::AtomData::ValidateTarget()
{
	if (Arc.Target.Get())
	{
		Arc.Target.IsValid();
	}
}
