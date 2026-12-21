#include "DefensiveSphere.h"
#include "GJUtils.h"

DefensiveSphere::DefensiveSphere() : DefensiveShield(NULL)
{
	Sphere.Radius = 0.0f;
	Sphere.Center.z = 0.0f;
	Sphere.Center.y = 0.0f;
	Sphere.Center.x = 0.0f;
}

uint32_t DefensiveSphere::GetSaveType()
{
	return GAME_THING_TYPE_DEFENSIVE_SPHERE;
}

char* DefensiveSphere::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

DefensiveSphere::DefensiveSphere(PSysManager* manager) : DefensiveShield(manager)
{
	Sphere.Radius = 0.0f;
	Sphere.Center.z = 0.0f;
	Sphere.Center.y = 0.0f;
	Sphere.Center.x = 0.0f;
}

void DefensiveSphere::FindIntersect(const LHPoint& from, const LHPoint& to, float radius, LHPoint* intersect)
{
	GJUtils::FindIntersect(Sphere, from, to, radius, intersect);
}

void DefensiveSphere::DeflectOffShield(const LHPoint& pos, LHPoint* velocity)
{
	GJUtils::DeflectOffSphere(Sphere, pos, velocity);
}

bool DefensiveSphere::IsPointInShield(const LHPoint& pos, float radius)
{
	return GJUtils::PointIsInSphere(Sphere, pos, radius);
}

bool DefensiveSphere::HasCrossedIntoShield(const LHPoint& from, const LHPoint& to, float radius)
{
	return GJUtils::PointIsInSphere(Sphere, to, radius) && !GJUtils::PointIsInSphere(Sphere, from, radius);
}
