#include "ParticleConstants.h"

#include "HalfLifeConstants.h"

#include "DefensiveShield.h"
#include "DefensiveSphere.h"
#include "GJBaseUtils.h"
#include "PSysManager.h"

struct TDefensiveShields::TStaticData
{
	GJDoubleLinkList<DefensiveShield> Shields;

	// BW1W120 006d0a10 BW1M119 0148e630
	~TStaticData();
};

// BW1W120 006d0be0 BW1M119 inlined
static DefensiveShield* FindShieldAroundPoint(const LHPoint& pos, float radius);
// BW1W120 006d0c40 BW1M119 inlined
static DefensiveShield* FindShieldCrossedInto(const LHPoint& from, const LHPoint& to, float radius);

TDefensiveShields::TStaticData TDefensiveShields::StaticData;

TDefensiveShields::TStaticData::~TStaticData()
{
	while (Shields.Head())
	{
		Shields.DeleteFromList(Shields.Head());
	}
}

DefensiveShield::DefensiveShield(PSysManager* manager) : Previous(NULL), Next(NULL), Manager(manager)
{
	TDefensiveShields::StaticData.Shields.InsertIntoList(this);
}

void DefensiveShield::SetHitPoint(const LHPoint& pos)
{
	Manager->Targets.AddTarget(pos);
}

GameThing* DefensiveShield::GetOwnerSpell()
{
	return Manager->OwnerSpell;
}

DefensiveSphere* TDefensiveShields::AddDefensiveSphere(PSysManager* manager, const LHPoint& pos, float radius)
{
	DefensiveSphere* sphere = NEW(47) DefensiveSphere(manager);
	sphere->Sphere.Center = pos;
	sphere->Sphere.Radius = radius;
	return sphere;
}

void TDefensiveShields::Delete(DefensiveShield* shield)
{
	StaticData.Shields.DeleteFromList(shield);
}

DefensiveShield* TDefensiveShields::IsPointInAMagicalShield(const LHPoint& pos, float radius)
{
	return FindShieldAroundPoint(pos, radius);
}

static DefensiveShield* FindShieldAroundPoint(const LHPoint& pos, float radius)
{
	for (GJDoubleLinkList<DefensiveShield>::Iterator it(TDefensiveShields::StaticData.Shields); !it.IsFinished(); it++)
	{
		if (it->IsPointInShield(pos, radius))
		{
			return it.GetRef();
		}
	}
	return NULL;
}

DefensiveShield* TDefensiveShields::HasCrossedIntoMagicalShield(const LHPoint& from, const LHPoint& to, float radius)
{
	return FindShieldCrossedInto(from, to, radius);
}

static DefensiveShield* FindShieldCrossedInto(const LHPoint& from, const LHPoint& to, float radius)
{
	for (GJDoubleLinkList<DefensiveShield>::Iterator it(TDefensiveShields::StaticData.Shields); !it.IsFinished(); it++)
	{
		if (it->HasCrossedIntoShield(from, to, radius))
		{
			return it.GetRef();
		}
	}
	return NULL;
}
