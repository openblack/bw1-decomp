#include "ParticleConstants.h"

#include "MapCellConstants.h"

#include "GameTimeConstants.h"
#include "PSysTornado.h"

#include "ColourConstants.h" /* For White */

#include <math.h> /* For cos, sin, log, pow, ceil */

#include "HalfLifeConstants.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For PI_F, TWO_PI, FloatToInt */
#include <Lionhead/LH3DLib/development/LH3DObject.h> /* For class LH3DObject */

#include "Creature.h"        /* For class Creature */
#include "GJUtils.h"         /* For boundf, GJUtils::Linterp */
#include "GJVnoise.h"        /* For Noise */
#include "Game.h"            /* For GGame */
#include "Game3DObject.h"    /* For class Game3DObject */
#include "Landscape.h"       /* For GLandscape::ConvertMapCoordToLandscapePoint */
#include "Map.h"             /* For struct MapCell, struct MapCellIterator */
#include "MapCoords.h"       /* For struct MapCoords */
#include "Object.h"          /* For class Object */
#include "ParticleCreator.h" /* For class ParticleCreator */
#include "PileResource.h"    /* For class PileResource */
#include "PotInfo.h"         /* For class GPotInfo */
#include "PSysAtomCore.h"    /* For class AtomCollection, class AtomCore */
#include "PSysManager.h"     /* For class PSysManager */
#include "PSysPCreator.h"    /* For class RenderParticleGameObject */
#include "PSysRules.h"       /* For class UR_Tornado */
#include "Spell.h"           /* For class Spell */
#include "SpellEventInfo.h"  /* For struct SpellEventInfo */
#include "Utils.h"           /* For GUtils */

#include <windows.h> /* For min, max */

static UR_Tornado::CollectionData* Data = NULL;
static AtomCollection*             Collection = NULL;

UR_Tornado::UR_Tornado(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags ^= 4;
	SpriteCreator = NULL;
	DebrisSpriteCreator = NULL;
	PretendObjectCreatorSmall = NULL;
	PretendObjectCreatorMedium = NULL;
	PretendObjectCreatorLarge = NULL;
	FadeOutTime = 10.0f;
	FadeInTime = 4.0f;
	TopHeight = 100.0f;
	WiggleCount = 5;
	WiggleAmplitude = 10.0f;
	BaseRadius = 3.0f;
	TopRadius = 50.0f;
	BaseScale = 1.0f;
	TopScale = 10.0f;
	BaseThetaDot = 15.0f;
	TopThetaDot = 2.0f;
	MeshThetaDot = 2.0f;
	ThetaBias = 0.5f;
	FunnelBendParameter = 0.5f;
	MaxSearchDistance = 250.0f;
	MaxSearchDistanceWhenNoTargets = 100.0f;
	LocalSearchDistance = 10.0f;
	PauseBeforeAffectsGameObjects = 10.0f;
	UseTornadoStrength = true;
	NumAtomsToCreate = 100;
	GroupToMoveToOnCloseDown = -1;
	GroupToMoveToOnceDone = -1;
	K1_Accn = 0.1f;
	ShowVelocityField = true;
	ScaleWhipUp = 1.0f;
	HeightStiffnessState0 = 0.1f;
	HeightStiffnessState1 = 0.3f;
	TopMoveAmp = 40.0f;
	TopMoveFreq = 0.2f;
	TornadoScaleFloatProvider = NULL;
	DelayBeforeMove = 5.0f;
	Damping = 0.1f;
	DebrisSpeed = 10.0f;
	DebrisEmitRate = 2.0f;
	DebrisRadius = 10.0f;
	DebrisHeight = 10.0f;
	DebrisSpreadAngle = 0.33f * PI_F;
	ResourceAmountRemoveMin = 150.0f;
	ResourceAmountRemoveMax = 650.0f;
	PretendSpeed = 10.0f;
	PretendEmitRate = 2.0f;
	PretendRadius = 10.0f;
	PretendHeight = 10.0f;
	PretendGravity = 10.0f;
	PretendSpreadAngle = 0.33f * PI_F;
	PretendBlendTime = 4.0f;
	GroupFlying = -1;
	GroupDebris = -1;
	GroupMesh = -1;
}

UR_Tornado::CollectionData::~CollectionData() {}

bool UR_Tornado::ModifyAtomCollection(AtomCollection* collection) const
{
	Collection = collection;
	collection->GetModifierData(this, Data);
	Data->Scale0 = TornadoScaleFloatProvider ? TornadoScaleFloatProvider->GetValue() : 1.0f;
	Data->Scale1 = 1.0f;
	UpdateBaseAndTopPoints();
	if (Data->FirstUpdate == true)
	{
		if (PCreator == NULL)
		{
			return false;
		}
		AtomCore*     core = AtomCore::Create();
		GJArray<long> groups;
		groups.SetSize(3);
		groups[0] = GroupFlying;
		groups[1] = GroupDebris;
		groups[2] = GroupMesh;
		Collection->InitNewAtom(core, groups);
		core->Particle = PCreator->CreateParticle(core);
		core->StartSound(SoundTornado);
		core->LocalPos = Data->Point0;
	}
	AtomCore* parent = collection->GetParentAtom();
	if (parent)
	{
		parent->LocalPos = Data->Point0;
	}
	AtomCore* atom = collection->Atoms.First;
	if (atom)
	{
		atom->LocalPos = Data->Point0;
		for (GJDoubleLinkList<AtomCollection>::Iterator it(atom->SubCollections); !it.IsFinished(); it++)
		{
			if (it->Group == GroupFlying)
			{
				UpdateFlyingAtoms(it.GetRef());
			}
			else if (it->Group == GroupMesh)
			{
				UpdateMeshAtoms(it.GetRef());
			}
			else if (it->Group == GroupDebris)
			{
				UpdateDebrisAtoms(it.GetRef());
			}
		}
	}
	Data->FirstUpdate = false;
	return true;
}

void UR_Tornado::InitFlyingAtoms(AtomCollection* collection) const
{
	if (SpriteCreator != NULL)
	{
		for (long i = 0; i < NumAtomsToCreate; i++)
		{
			AtomCore* core = AtomCore::Create();
			core->Particle = SpriteCreator->CreateParticle(core);
			collection->InitNewAtom(core, NextGroups);
			FlyingAtomData* data;
			core->GetModifierData(this, data);
			InitFlyingAtomData(core, data);
			float height = (float)(NumAtomsToCreate - i) / NumAtomsToCreate;
			data->TargetHeight = height;
			LHPoint position;
			GetCentrePointAtHeight(height, &position);
			float theta = PSysManager::PSysFloatRand(TWO_PI);
			position += LHPoint(cosf(theta), 0.0f, sinf(theta)) * GetRadiusAtHeight(data->TargetHeight);
			core->LocalPos = position;
		}
	}
}

void UR_Tornado::InitFlyingAtomData(AtomCore* core, FlyingAtomData* data) const
{
	data->ThetaDotScale = PSysManager::PSysFloatRand(1.0f) + 0.5f;
}

static inline float InterpolateInRange(float value, float low, float high, float value_at_low, float value_at_high)
{
	if (value >= low && value <= high)
	{
		return value_at_low + (value - low) * (value_at_high - value_at_low) / (high - low);
	}
	else if (value < low)
	{
		return value_at_low;
	}
	else
	{
		return value_at_high;
	}
}

void UR_Tornado::UpdateBaseAndTopPoints() const
{
	Data->Scale2 = 1.0f;
	Data->Flag1 |= Collection->Manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN);
	if (Data->Flag1)
	{
		float closeDownTime = Collection->Manager->Age - Collection->Manager->CloseDownAge;
		Data->Scale2 = InterpolateInRange(closeDownTime, 0.0f, FadeOutTime, 1.0f, 0.0f);
	}
	float fadeIn = GJUtils::Linterp(0.0f, 1.0f, boundf(0.0f, Collection->GetAge() / FadeInTime, 1.0f));
	Data->Flag0 = boundf(0.0f, min(fadeIn, Data->Scale2), 1.0f) * PSYS_MAX_ALPHA;
	if (Data->FirstUpdate)
	{
		Data->Point0 = Data->Point1 = *Collection->Manager->GetOrigin();
	}
	LHPoint oldBase = Data->Point0;
	LHPoint oldTop = Data->Point1;
	if (Collection->GetAge() >= DelayBeforeMove)
	{
		Data->Point1 = *Collection->GetCurrentParentPos();
	}
	Data->Point0 = Data->Point1;
	float   t = Collection->GetAge() * TopMoveFreq;
	float   x1 = Noise::VSNoise1To1(t);
	float   z1 = Noise::VSNoise1To1(t * 1.3f);
	LHPoint p1(x1, 0.0f, z1);
	LHPoint p2;
	p2.x = Noise::VSNoise1To1(t * 2.0f);
	p2.y = 0.0f;
	p2.z = Noise::VSNoise1To1(t * 2.6f);
	Data->Point0 += (p1 + p2 * 0.5f) * (Data->Scale0 * TopMoveAmp);
	Data->Point0.y = LH3DIsland::GetAltitude(Data->Point0);
	Collection->Manager->SetOrigin(Data->Point0);
	Data->Point1.y = Data->Scale0 * TopHeight + Data->Point0.y;
	if (Data->FirstUpdate == true)
	{
		Data->Point2 = LHPoint(0.0f, 0.0f, 0.0f);
		Data->Point3 = LHPoint(0.0f, 0.0f, 0.0f);
	}
	else
	{
		Data->Point2 = (Data->Point0 - oldBase) * PSysManager::OneOverTimeStep;
		Data->Point3 = (Data->Point1 - oldTop) * PSysManager::OneOverTimeStep;
	}
	if (!Data->Flag1)
	{
		SpellEventInfo info(SPELL_EVENT_TYPE_ATOM, Data->Point0, Data->Point2);
		Collection->Manager->SpellEvent(info);
	}
}

bool UR_Tornado::CanPickUpObject(Object* object) const
{
	float radius = object->Get2DRadius();
	return object->CanBecomeAPhysicsObject() && !(object->Flags & GAME_THING_WITH_POS_FLAG_IMMOVABLE) &&
	       object->Game3dObject != NULL && radius < GetRadiusAtHeight(0.0f) * 2.0f && radius < GetRadiusAtHeight(1.0f);
}

void UR_Tornado::UpdateGameObjectSearch(AtomCollection* collection) const
{
	PSysManager* manager = collection->Manager;
	if (Collection->GetAge() < FadeInTime)
	{
		return;
	}
	if (Data->Flag1)
	{
		return;
	}
	if (GGame::g_game->data.GameTurn % TORNADO_GAME_OBJECT_SEARCH_TURNS != 0)
	{
		return;
	}
	float radius = (0.5f * (GetRadiusAtHeight(0.0f) + GetRadiusAtHeight(1.0f))) * 2.0f;
	if (manager->OwnerSpell != NULL)
	{
		float power = ((Spell*)manager->OwnerSpell)->GetTribalPower();
		power = min(TORNADO_MAX_TRIBAL_POWER_SCALE, power);
		power = max(TORNADO_MIN_TRIBAL_POWER_SCALE, power);
		radius *= power;
	}
	MapCoords pos;
	pos.SetX(Data->Point0.x);
	pos.SetZ(Data->Point0.z);
	pos.SetAltitude(0.0f);
	long      size = (long)ceil(radius / MetresPerMapCell) + 2;
	long      count = size * size;
	MapCoords coords = pos;
	Object*   found = NULL;
	long      spiralX = 1;
	long      spiralZ = 1;
	while (count != 0)
	{
		if (found == NULL && coords.InBounds() == true)
		{
			MapCellIterator it = coords.ToMap()->GetFirstIterator();
			while (true)
			{
				if (it.object == NULL || found != NULL)
				{
					break;
				}
				if (it->Game3dObject != NULL && coords.IsEqual(it->Pos.ToMap()) && it->IsAvailable() == true &&
				    (radius + it->Get2DRadius()) > GUtils::GetDistanceInMetres(pos, it->Pos))
				{
					if (CanPickUpObject(it.object) == true)
					{
						LHPoint point;
						GLandscape::ConvertMapCoordToLandscapePoint(it->Pos, point);
						SpellEventInfo info(SPELL_EVENT_TYPE_DESTROY, point);
						info.Target = it.object;
						PSysManager* psysManager = Collection->Manager;
						if (psysManager->SpellEvent(info) == true)
						{
							found = it.object;
						}
					}
					else if (it->IsCreature(NULL))
					{
						Creature* creature = dynamic_cast<Creature*>(it.object);
						if (creature != NULL)
						{
							creature->ForceToFallOver();
						}
					}
					else
					{
						PileResource* pile = it->IsPileResource();
						if (pile != NULL)
						{
							const GPotInfo* potInfo = &GPotInfo::GetInfo()[pile->GetHandPotInfoType()];
							Object*         pot = pile->TakeResourceAndCreateHandPot(FloatToInt(GJUtils::Linterp(
								ResourceAmountRemoveMin, ResourceAmountRemoveMax, boundf(0.0f, Data->Scale0, 1.0f))));
							if (pot != NULL)
							{
								pot->SetScale(pot->GetScale() * PSysManager::PSysFloatRand(0.7f, 1.2f) *
								              boundf(0.2f, Data->Scale0, 1.0f));
								found = pot;
							}
						}
					}
					if (found != NULL)
					{
						AtomCore* core = AtomCore::Create();
						collection->InitNewAtom(core, NextGroups);
						RenderParticleGameObject* particle = NEW(385) RenderParticleGameObject;
						if (found->Game3dObject != NULL)
						{
							found->Game3dObject->SetPaper(false);
						}
						particle->SetGameObject(core, found);
						core->Particle = particle;
						LHMatrix matrix;
						found->GetWorldMatrix(&matrix);
						core->SetMatrix(matrix);
						FlyingAtomData* data;
						core->GetModifierData(this, data);
						data->State = 0;
						data->TargetHeight = PSysManager::PSysFloatRand(0.7f);
						InitFlyingAtomData(core, data);
					}
				}
				it.object = it.object->GetMapChild(*it.cell);
				it.MoveToMobileObsIfNeededAndPoss();
			}
		}
		coords += *GUtils::Spiral(spiralX, spiralZ);
		count--;
	}
}

float UR_Tornado::GetMeshThetaDot() const
{
	return MeshThetaDot * Data->Scale1;
}

float UR_Tornado::GetThetaDotAtHeight(FlyingAtomData* data, float height, float distance_outside_funnel) const
{
	float& bias = ThetaBias;
	bias = bias > 0.0f ? (bias < 1.0f ? bias : 1.0f) : 0.0f;
	float thetaDot = GJUtils::Linterp(BaseThetaDot, TopThetaDot, pow(height, logf(ThetaBias) * OneOverLogHalf)) *
	                 data->ThetaDotScale;
	return thetaDot * Data->Scale1;
}

UR_CloudMoverNew::UR_CloudMoverNew(PersistentOwner* owner) : UpdateRule(owner)
{
	DelayBeforeMove = 0.0f;
	WindDamping = 0.06f;
	WindMagnification = 60.0f;
}
