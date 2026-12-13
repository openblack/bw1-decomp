#include <math.h> /* For fabs */

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */

#include "EffectInfo.h"
#include "EffectNumbers.h"
#include "EffectValues.h"
#include "Game.h"
#include "GameThing.h"
#include "MagicEffectInfo.h"
#include "Map.h"
#include "MapCoordsMeters.h"
#include "Object.h"
#include "Utils.h"

GEffectInfo GEffectInfo::Infos[EFFECT_INFO_LAST];

GMagicEffectInfo GMagicEffectInfo::Infos[MAGIC_TYPE_LAST];

GBaseInfo* GEffectInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = EFFECT_INFO_LAST;
	return Infos;
}

GBaseInfo* GMagicEffectInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = MAGIC_TYPE_LAST;
	return Infos;
}

void operator++(MAGIC_TYPE& type, int)
{
	type = (MAGIC_TYPE)(type + 1);
}

EffectValues::EffectValues(const GEffectInfo* info, GameThing* source, GPlayer* player) : AppliedBy(NULL), Info(NULL)
{
	Setup(info, source, player);
}

EffectValues::EffectValues(const EffectValues& rhs) : numbers(rhs.numbers), AppliedBy(NULL), Info(NULL)
{
	Radius = rhs.Radius;
	AppliedBy = rhs.AppliedBy;
	player = rhs.player;
	coords = rhs.coords;
	Info = rhs.Info;
}

EffectValues::EffectValues(EFFECT_INFO info, GameThing* source, GPlayer* player) : AppliedBy(NULL), Info(NULL)
{
	Setup(&GEffectInfo::Infos[info], source, player);
}

EffectValues::EffectValues(EFFECT_TYPE type, float value, GameThing* source, float radius, GPlayer* player)
	: AppliedBy(NULL), Info(NULL)
{
	SetToZero();
	numbers.values[type] = value;
	SetAppliedBy(source);
	Radius = radius;
	this->player = player;
}

void EffectValues::Setup(const GEffectInfo* info, GameThing* source, GPlayer* player)
{
	SetupValues(info);
	SetAppliedBy(source);
	this->player = player;
}

void EffectValues::SetupValues(const GEffectInfo* info)
{
	for (int i = 0; i < EFFECT_TYPE_LAST; i++)
		numbers.values[i] = info->GetValue(i);
	Radius = info->GetRadius();
	Info = info;
}

int EffectValues::ApplyEffectToMapPos(const MapCoords& coords)
{
	Object*   result = NULL;
	MapCoords min = coords;
	MapCoords max = coords;
	MapCoords current;
	bool      destructive = numbers.IsDestructive() == true;
	float     negRadius = -Radius;
	min.SetMetersX(negRadius + min.MetersX());
	min.SetMetersZ(negRadius + min.MetersZ());
	max.SetMetersX(Radius + max.MetersX());
	max.SetMetersZ(Radius + max.MetersZ());
	for (short x = min.MapX(); x <= (short)max.MapX(); x++)
	{
		for (short z = min.MapZ(); z <= (short)max.MapZ(); z++)
		{
			current.SetupMapXZ(x, z);
			if (current.InBounds())
			{
				MapCellIterator it = current.GetFirstIterator();
				while (it.object != NULL)
				{
					MapCellIterator next = it;
					next.object = it->GetMapChild(*it.cell);
					next.MoveToMobileObsIfNeededAndPoss();
					if (it->IsAvailable() == true && it->IsEffectReceiver(this))
					{
						MapCoords objectPos;
						it->GetDefaultFireCentrePos(&objectPos);
						if (GUtils::GetDistanceInMetres(coords, objectPos) <= it->GetDefaultFireRadius() + Radius)
						{
							float altitudeDifference =
								(float)fabs(LH3DIsland::GetAltitude(coords) + coords.Altitude() -
							                (LH3DIsland::GetAltitude(it->Pos) + it->Pos.Altitude()));
							if (altitudeDifference <= it->GetHeight() + Radius)
							{
								Object* target = (Object*)it->GetActualObjectToEffect(GetCausedPlayer(), destructive);
								if (target != NULL)
								{
									target->ApplyEffect(*this, 0);
									result = target;
								}
							}
						}
					}
					it = next;
				}
			}
		}
	}
	return (int)result;
}

int EffectValues::GetDestructiveType() const
{
	EFFECT_TYPE types[] = {EFFECT_TYPE_BURN, EFFECT_TYPE_CRUSH, EFFECT_TYPE_HIT, EFFECT_TYPE_APPLY_FORCE};
	for (int i = 0; i < ARRAY_SIZE(types); i++)
	{
		if (numbers.values[types[i]] > 0.0f)
			return 3;
	}
	return 4;
}

int EffectValues::ApplyEffectToPoint(const LHPoint& point)
{
	return ApplyEffectToMapPos(MapCoords(point));
}

GPlayer* EffectValues::GetPlayer() const
{
	if (AppliedBy)
		return AppliedBy->GetPlayer();
	if (player)
		return player;
	return GGame::g_game->GetNeutralPlayer();
}

void EffectValues::SetToZero()
{
	for (int i = 0; i < EFFECT_TYPE_LAST; i++)
		numbers.values[i] = 0.0f;
	numbers.values[EFFECT_TYPE_ALIGNMENT_MODIFICATION] = 1.0f;
	Radius = 0.0f;
	Info = NULL;
	AppliedBy = NULL;
	player = NULL;
}

float EffectValues::CancelWith(const EffectValues& other, float* other_fraction)
{
	float cancelled = 0.0f;
	float ownTotal = 0.0f;
	float otherTotal = 0.0f;
	for (int i = 0; i < EFFECT_TYPE_ALIGNMENT_MODIFICATION; i++)
	{
		float own = numbers.values[i];
		float theirs = other.numbers.values[i];
		float sum = theirs + own;
		ownTotal += (float)fabs(own);
		otherTotal += (float)fabs(theirs);
		if (!(own < 0.0f ? theirs < 0.0f : theirs >= 0.0f))
		{
			if (own >= 0.0f)
			{
				if (sum < 0.0f)
				{
					cancelled += own;
					numbers.values[i] = 0.0f;
				}
				else
				{
					cancelled -= theirs;
					numbers.values[i] = sum;
				}
			}
			else
			{
				if (sum < 0.0f)
				{
					cancelled += theirs;
					numbers.values[i] = sum;
				}
				else
				{
					cancelled -= own;
					numbers.values[i] = 0.0f;
				}
			}
		}
	}
	float ratio;
	if (ownTotal != 0.0f)
		ratio = cancelled / ownTotal;
	else
		ratio = 1.0f;
	if (otherTotal != 0.0f)
		*other_fraction = cancelled / otherTotal;
	else
		*other_fraction = 1.0f;
	return ratio;
}

void EffectValues::ModifyWithMultiplier(float multiplier)
{
	if (multiplier != 1.0f)
		numbers *= multiplier;
}

void EffectValues::AddAll(const EffectValues& rhs)
{
	for (int i = 0; i < EFFECT_TYPE_LAST + 1; i++)
		numbers.values[i] = rhs.numbers.values[i] + numbers.values[i];
}

void EffectValues::SetAppliedBy(GameThing* source)
{
	AppliedBy = source;
}

EffectNumbers& EffectNumbers::operator=(const EffectNumbers& rhs)
{
	for (int i = 0; i < EFFECT_TYPE_LAST; i++)
		values[i] = rhs.values[i];
	return *this;
}

void EffectNumbers::operator+=(const EffectNumbers& rhs)
{
	for (int i = 0; i < EFFECT_TYPE_LAST; i++)
		values[i] = rhs.values[i] + values[i];
}

void EffectNumbers::operator*=(const float& rhs)
{
	for (int i = 0; i < EFFECT_TYPE_LAST; i++)
		values[i] = rhs * values[i];
}

EffectNumbers operator+(const EffectNumbers& lhs, const EffectNumbers& rhs)
{
	EffectNumbers result = lhs;
	result += rhs;
	return result;
}

EffectNumbers operator+(const EffectNumbers& lhs, const GEffectInfo& rhs)
{
	EffectNumbers result = lhs;
	result += rhs;
	return result;
}

void EffectNumbers::operator+=(const GEffectInfo& rhs)
{
	for (int i = 0; i < EFFECT_TYPE_LAST; i++)
		values[i] = rhs.Values[i] + values[i];
}

EffectValues operator+(const EffectValues& lhs, const EffectValues& rhs)
{
	EffectValues result = lhs;
	result += rhs;
	return result;
}

void EffectValues::operator+=(const EffectValues& rhs)
{
	numbers += rhs.numbers;
	if (rhs.Radius > Radius)
		Radius = rhs.Radius;
}

EffectValues operator+(const EffectValues& lhs, const GEffectInfo& rhs)
{
	EffectValues result = lhs;
	result += rhs;
	return result;
}

void EffectValues::operator+=(const GEffectInfo& rhs)
{
	numbers += rhs;
	if (rhs.Radius > Radius)
		Radius = rhs.Radius;
}

bool32_t EffectNumbers::IsDestructive()
{
	if (values[EFFECT_TYPE_BURN] > 0.0f || values[EFFECT_TYPE_CRUSH] > 0.0f || values[EFFECT_TYPE_HIT] > 0.0f ||
	    values[EFFECT_TYPE_APPLY_FORCE] > 0.0f)
		return true;
	return false;
}

GPlayer* EffectValues::GetCausedPlayer() const
{
	if (player)
		return player;
	if (AppliedBy)
		return AppliedBy->GetPlayer();
	return NULL;
}

void EffectValues::operator*=(const EffectNumbers& rhs)
{
	for (int i = 0; i < EFFECT_TYPE_LAST; i++)
		numbers.values[i] *= rhs.values[i];
}

void EffectValues::operator/=(const EffectNumbers& rhs)
{
	for (int i = 0; i < EFFECT_TYPE_LAST; i++)
		numbers.values[i] /= rhs.values[i];
}
