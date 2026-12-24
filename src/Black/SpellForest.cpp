#include "GameTimeConstants.h"
#include "SpellForest.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Forest.h"
#include "GJUtils.h"
#include "Landscape.h"
#include "MagicEffectInfo.h"
#include "MagicForestInfo.h"
#include "MagicTree.h"
#include "PSysInterface.h"
#include "Rand.h"
#include "SpellEventInfo.h"
#include "Terrain.h"
#include "TerrainMaterialInfo.h"
#include "TreeInfo.h"
#include "Utils.h"

#include <Lionhead/LH3DLib/development/LH3DMath.h>

static int Unused = 0;

const float ForestRadius = 11.0f;
const float ForestInnerRadius = 2.0f;
const float ForestTurnsPerTree = 17.0f / 13.0f;

void SpellForest::SetToZero()
{
	TreeAdded = false;
}

void SpellForest::ToBeDeleted(bool32_t delete_now)
{
	if (MagicForest.Get() && !(MagicForest->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		MagicForest->ToBeDeleted(false);
		MagicForest = NULL;
	}
	Spell::ToBeDeleted(delete_now);
}

bool32_t SpellForest::InitWithPos(GameThing* game_thing, const MapCoords& coords, SpellCastData* cast_data,
                                  const PSysProcessInfo& process_info)
{
	return Spell::InitWithPos(game_thing, coords, cast_data, process_info);
}

float SpellForest::GetForestRadius()
{
	return ForestRadius;
}

float SpellForest::GetForestInnerRadius()
{
	return ForestInnerRadius;
}

const GTreeInfo* SpellForest::GetRandomTreeInfo(const MapCoords& pos)
{
	GTerrainMaterialInfo* material = Terrain::GetMaterialInfo(pos.MapX(), pos.MapZ());
	return &GTreeInfo::GetInfo()[material->MagicTreeTypes[GAME_RAND(63, MAGIC_TREE_TYPE_LAST)]];
}

float SpellForest::GetMaxSizeFromPos(const MapCoords& pos)
{
	return 1.0f - GUtils::GetDistanceInMetres(pos, InitialCastPos) * 0.5f / GetForestRadius();
}

MagicTree* SpellForest::AddTree(const MapCoords& pos, const GTreeInfo* info)
{
	GMagicForestInfo* magicInfo = GetMagicInfo();
	Forest*           forest = MagicForest.Get();
	if (!forest)
	{
		forest = NEW(91) Forest(pos, GetCreator());
		if (!forest)
		{
			return NULL;
		}
		MagicForest = forest;
		TreeAdded = true;
	}
	float      angle = GAME_FLOAT_RAND(99, TWO_PI);
	float      life = GetMagicInfo()->TreeLife;
	MagicTree* tree = MagicTree::Create(pos, this, info, forest, angle, 0.0f, life * GetTribalPower());
	if (tree)
	{
		tree->TargetScale = GetMaxSizeFromPos(pos);
	}
	return tree;
}

void SpellForest::SetMaxObjectsToCreate(int count)
{
	MaxObjects = count;
	if (count == -1)
	{
		MaxObjects = GetMagicInfo()->MaxTrees;
	}
}

int SpellForest::GetMaxObjectsToCreate()
{
	long count = GetMagicInfo()->MaxTrees;
	if (MagicForest.Get())
	{
		count = MagicForest->GetCount();
	}
	else if (TreeAdded)
	{
		count = 0;
	}
	return count < MaxObjects ? count : MaxObjects;
}

bool SpellForest::HasEnoughChantsAndLifeForRecast()
{
	return GetMaxObjectsToCreate() > 0;
}

void SpellForest::AdjustSpellSeedPos(MapCoords* pos)
{
	if (MagicForest.Get())
	{
		float height = MagicForest->GetHeightHighestTree();
		pos->SetAltitude(pos->GetAltitude() > height ? pos->GetAltitude() : height);
	}
	else
	{
		pos->SetAltitude(-5.0f);
	}
}

long SpellForest::GetTreesWeCanAfford()
{
	float multiplier = GetSpellStrength() > 0.0f ? 1.0f : 0.0f;
	long  count = GetMagicInfo()->MaxTrees;
	if (MaxObjects != -1)
	{
		count = MaxObjects;
	}
	return FloatToInt(count * multiplier);
}

bool32_t SpellForest::CanWeAffordANewTree()
{
	long afford = GetTreesWeCanAfford();
	return (MagicForest.Get() ? MagicForest->GetCount() : 0) < afford;
}

bool32_t SpellForest::SpellEvent(const SpellEventInfo& info)
{
	if (info.Type != SPELL_EVENT_TYPE_START && !MagicForest.Get() && ApplyDefaultSpellEffect(info) == true)
	{
		long  count = GetTreesWeCanAfford();
		float step = 1.0f;
		if (count > 1)
		{
			step = 1.0f / (count - 1.0f);
		}
		LHPoint centre = InitialCastPos.GetLHPoint();
		float   angleStep = count * ForestTurnsPerTree * TWO_PI;
		for (long i = 0; i < count; i++)
		{
			LHPoint point = centre;
			float   t = i * step;
			float   dist =
				GJUtils::Linterp(GetForestInnerRadius(), GetForestRadius(), SquareRoot(1.0f - (1.0f - t) * (1.0f - t)));
			float angle = t * angleStep;
			point += LHPoint(cosf(angle), 0.0f, sinf(angle)) * dist;
			MapCoords pos(point.x, point.z);
			if (ValidPlaceForTree(pos) && CanWeAffordANewTree())
			{
				AddTree(pos, GetRandomTreeInfo(InitialCastPos));
			}
		}
	}
	return true;
}

uint32_t SpellForest::Process()
{
	float strength = CoreProcess();
	return ProcessTrees(strength);
}

float SpellForest::CalculateCostToMaintain()
{
	GMagicEffectInfo* effect = GetMagicEffectInfo();
	float             cost = Spell::CalculateCostToMaintain();
	if (MagicForest.Get())
	{
		cost += MagicForest->GetCount() * effect->CostPerEvent;
	}
	return cost;
}

GMagicForestInfo* SpellForest::GetMagicInfo() const
{
	return (GMagicForestInfo*)GMagicInfo::Infos[magic_type];
}

uint32_t SpellForest::ProcessTrees(float strength)
{
	if (MagicForest.Get() && (MagicForest->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		MagicForest = NULL;
		CloseDown();
	}
	if (!MagicForest.Get())
	{
		return ParticleSystem ? PSysInterface::PROCESS_CONTINUE : PSysInterface::PROCESS_FINISHED;
	}
	uint32_t afford = GetTreesWeCanAfford();
	if (afford < MagicForest->GetCount())
	{
		DecayTrees(MagicForest->GetCount() - afford);
	}
	else if (afford > MagicForest->GetCount())
	{
		GrowAllTrees();
	}
	else
	{
		GrowAllTrees();
	}
	return PSysInterface::PROCESS_CONTINUE;
}

float SpellForest::GrowAllTrees()
{
	return MagicForest->GrowTrees(MagicForest->GetCount(), GetMagicInfo()->GrowSpeed);
}

float SpellForest::DecayTrees(long count)
{
	return MagicForest->DecayTrees(count, GetMagicInfo()->DecaySpeed);
}

void SpellForest::GetRandomPosInForest(MapCoords* pos)
{
	LHPoint centre = InitialCastPos.GetLHPoint();
	float   dist = (GetForestRadius() - GetForestInnerRadius()) * GAME_FLOAT_RAND(339, 1.0f) + GetForestInnerRadius();
	float   angle = GAME_FLOAT_RAND(340, TWO_PI);
	LHPoint point = centre + LHPoint(cosf(angle), 0.0f, sinf(angle)) * dist;
	pos->SetWholeX((long)(point.x * MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL));
	pos->SetWholeZ((long)(point.z * MAP_COORDS_UNITS_PER_CELL / MAP_COORDS_METRES_PER_CELL));
	pos->SetAltitude(0.0f);
}

bool32_t SpellForest::AddRandomTree()
{
	MapCoords pos;
	pos.Clear();
	GetRandomPosInForest(&pos);
	if (ValidPlaceForTree(pos))
	{
		return AddTree(pos, GetRandomTreeInfo(InitialCastPos)) != NULL;
	}
	return false;
}

bool32_t SpellForest::ValidPlaceForTree(const MapCoords& coords)
{
	return coords.InBounds() && coords.IsLand() && !coords.IsFixed();
}

bool32_t SpellForest::Save(GameOSFile& file)
{
	if (Spell::Save(file))
	{
		file.WriteIt(TreeAdded);
		file.WritePtr(MagicForest.Get());
		file.WriteIt(MaxObjects);
		return true;
	}
	return false;
}

bool32_t SpellForest::Load(GameOSFile& file)
{
	if (Spell::Load(file))
	{
		file.ReadIt(TreeAdded);
		file.ReadPtr((GameThing**)&MagicForest);
		file.ReadIt(MaxObjects);
		return true;
	}
	return false;
}
