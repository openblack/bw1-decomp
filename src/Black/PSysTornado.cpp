#include "ParticleConstants.h"

#include "MapCellConstants.h"

#include "GameTimeConstants.h"
#include "PSysTornado.h"

#include "ColourConstants.h" /* For White */

#include <d3dtypes.h> /* For RGBA_MAKE */
#include <math.h>     /* For cos, sin, log, pow, ceil */

#include "HalfLifeConstants.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For PI_F, TWO_PI, FloatToInt */
#include <Lionhead/LH3DLib/development/LH3DObject.h> /* For class LH3DObject */
#include <Lionhead/LH3DLib/development/LH3DStorm.h>  /* For struct LH3DStorm, struct StormInfo */
#include <chlasm/Enum.h>                             /* For enum POWER_UP_TYPE */

#include "Climate.h"                  /* For GClimate::GetWindAtPoint */
#include "Creature.h"                 /* For class Creature */
#include "GJUtils.h"                  /* For boundf, GJUtils::Linterp */
#include "GJVnoise.h"                 /* For Noise */
#include "Game.h"                     /* For GGame */
#include "Game3DObject.h"             /* For class Game3DObject */
#include "Landscape.h"                /* For GLandscape::ConvertMapCoordToLandscapePoint */
#include "MagicVortex.h"              /* For class LandscapeVortex */
#include "MagicStormAndTornadoInfo.h" /* For class GMagicStormAndTornadoInfo */
#include "Map.h"                      /* For struct MapCell, struct MapCellIterator */
#include "MapCoords.h"                /* For struct MapCoords */
#include "Object.h"                   /* For class Object */
#include "ParticleCreator.h"          /* For class ParticleCreator */
#include "PileResource.h"             /* For class PileResource */
#include "PhysicsObject.h"            /* For PhysicsObject::RemoveObject */
#include "PotInfo.h"                  /* For class GPotInfo */
#include "PSysAtomCore.h"             /* For class AtomCollection, class AtomCore */
#include "PSysManager.h"              /* For class PSysManager */
#include "PSysPCreator.h"             /* For class RenderParticleGameObject */
#include "PSysRules.h"                /* For class UR_Tornado */
#include "Spell.h"                    /* For class Spell */
#include "SpellEventInfo.h"           /* For struct SpellEventInfo */
#include "SpellStormAndTornado.h"     /* For class SpellStormAndTornado */
#include "SpellTargets.h"             /* For class SpellTargets */
#include "Terrain.h"                  /* For Terrain::GetMaterialInfo */
#include "TerrainMaterialInfo.h"      /* For class GTerrainMaterialInfo */
#include "Utils.h"                    /* For GUtils */
#include "VortexObjectInfo.h"         /* For class VortexObjectInfo */

#include <windows.h> /* For min, max */

// BW1W120 006d56b0 BW1M119 inlined
inline float Bias(float bias, float t);
// BW1W120 inlined BW1M119 inlined
inline float SmoothStep(float from, float to, float t);

// BW1W120 00d4eec0 BW1M119 01b42ba8
static UR_Tornado::CollectionData* Data = NULL;
// BW1W120 00d4eec4 BW1M119 01b42ba4
static AtomCollection* Collection = NULL;

// BW1W120 00c09784 BW1M119 01996a7c
static bool32_t AverageLandHeight = true;
// BW1W120 00c09788 BW1M119 01996a80
static bool32_t AddLandHeight = true;
// BW1W120 00c0978c BW1M119 01996a84
static bool32_t CollectLightningAtoms = true;
// BW1W120 00c09790 BW1M119 01996a88
static bool32_t StormsAllowed = true;
// BW1W120 00c09794 BW1M119 01996a8c
static bool32_t UpdateAtoms = true;
// BW1W120 00c09798 BW1M119 01996a90
static bool32_t WobbleRadius = true;
// BW1W120 00c0979c BW1M119 01996a94
static bool32_t BiasProgress = true;
// BW1W120 00c097a0 BW1M119 01996a98
static bool32_t AgeAtoms = true;
// BW1W120 00c097a4 BW1M119 01996a9c
static bool32_t UpdateScales = true;
// BW1W120 00c097a8 BW1M119 01996aa0
static bool32_t UpdateColours = true;
// BW1W120 00c097ac BW1M119 01996aa4
static bool32_t UpdatePositions = true;
// BW1W120 00c097b0 BW1M119 01996aa8
static bool32_t VaryAngularSpeed = true;
// BW1W120 00c097b4 BW1M119 01996aac
static bool32_t WrapTheta = true;
// BW1W120 00c097b8 BW1M119 01996ab0
static bool32_t VarySize = true;

inline float Bias(float bias, float t)
{
	return pow(t, logf(bias) * OneOverLogHalf);
}

inline float SmoothStep(float from, float to, float t)
{
	t = boundf(0.0f, t, 1.0f);
	return (to - from) * (3.0f - 2.0f * t) * t * t + from;
}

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
	bias = bias > 0.0f ? min(bias, 1.0f) : 0.0f;
	float thetaDot = GJUtils::Linterp(BaseThetaDot, TopThetaDot, pow(height, logf(ThetaBias) * OneOverLogHalf)) *
	                 data->ThetaDotScale;
	return thetaDot * Data->Scale1;
}

float UR_Tornado::GetRadiusAtHeight(float height) const
{
	height = boundf(0.0f, height, 1.0f);
	return (BaseRadius + (TopRadius - BaseRadius) * (height * height)) * Data->Scale0;
}

void UR_Tornado::GetCentrePointAtHeight(float height, LHPoint* point) const
{
	const LHPoint& base = Data->Point0;
	const LHPoint& top = Data->Point1;
	height = boundf(0.0f, height, 1.0f);
	point->y = (top.y - base.y) * height + base.y;
	float bend = FunnelBendParameter;
	float shape;
	if (height < 0.5f)
	{
		shape = 0.5f * (float)pow(2.0f * height, logf(1.0f - bend) * OneOverLogHalf);
	}
	else
	{
		shape = 1.0f - 0.5f * (float)pow(2.0f - 2.0f * height, logf(1.0f - bend) * OneOverLogHalf);
	}
	point->x = (top.x - base.x) * shape + base.x;
	point->z = (top.z - base.z) * shape + base.z;
	float angle = shape * WiggleCount * PI_F;
	float amplitude = Data->Scale0 * WiggleAmplitude;
	point->x += cosf(angle) * amplitude;
	point->z += sinf(angle) * amplitude;
}

void UR_Tornado::GetVelocityAtHeight(float height, LHPoint* velocity) const
{
	LHPoint delta = Data->Point3 - Data->Point2;
	*velocity = delta * height + Data->Point2;
}

float UR_Tornado::GetScaleAtHeight(float height) const
{
	height = boundf(0.0f, height, 1.0f);
	return (BaseScale + (TopScale - BaseScale) * (height * height)) * Data->Scale0;
}

float UR_Tornado::GetRadialSpeed(float radius, float distance, float time_step) const
{
	float startSpeed = (distance - radius) * -0.5f;
	float endSpeed = (startSpeed * time_step + distance - radius) * -0.5f;
	return (startSpeed + endSpeed) * 0.5f;
}

float UR_Tornado::GetHeightAcceleration(FlyingAtomData* data, float y, float stiffness) const
{
	float targetY = (Data->Point1.y - Data->Point0.y) * data->TargetHeight + Data->Point0.y;
	return -((y - targetY) * stiffness);
}

void UR_Tornado::fn_006D2A30(AtomCollection* collection) const {}

void UR_Tornado::UpdateMeshAtoms(AtomCollection* collection) const
{
	if (Data->FirstUpdate)
	{
		fn_006D2A30(collection);
	}
	collection->Alpha = Data->Flag0;
	float meshThetaDot = GetMeshThetaDot();
	long  index = 0;
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
	{
		atom->RotationMatrix.PostRotateY((index * 0.13f + 1.0f) * PSysManager::TimeStep * meshThetaDot);
		atom->LocalPos = Data->Point0;
		atom->Scale = Data->Scale0;
		index++;
	}
}

void UR_Tornado::UpdateDebrisAtoms(AtomCollection* collection) const
{
	if (DebrisSpriteCreator == NULL)
	{
		return;
	}
	collection->Alpha = Data->Flag0;
	DebrisCollectionData* data;
	collection->GetModifierData(this, data);
	data->EmitTime += PSysManager::TimeStep * DebrisEmitRate;
	if (Data->Flag1)
	{
		return;
	}
	MapCoords             coords(Data->Point0);
	GTerrainMaterialInfo* material = Terrain::GetMaterialInfo(coords.MapX(), coords.MapZ());
	uint32_t              terrainColour =
		RGBA_MAKE(material->ColourRed, material->ColourGreen, material->ColourBlue, LH3D_COLOR_OPAQUE);
	while (data->EmitTime > data->NumEmitted)
	{
		if (collection->Atoms.GetCount() >= TORNADO_MAX_DEBRIS_ATOMS)
		{
			break;
		}
		data->NumEmitted += 1.0f;
		AtomCore* core = AtomCore::Create();
		collection->InitNewAtom(core, -1);
		core->Particle = DebrisSpriteCreator->CreateParticle(core);
		uint32_t  colour = core->Colour.GetColor();
		LH3DColor modulated((unsigned long)GJUtils::ModulateColor(colour, terrainColour));
		core->Colour = LH3DColor((unsigned long)RGBA_MAKE(modulated.r, modulated.g, modulated.b, core->Colour.a));
		float z = PSysManager::PSysFloatRand(-DebrisRadius, DebrisRadius);
		float y = PSysManager::PSysFloatRand(DebrisHeight);
		float x = PSysManager::PSysFloatRand(-DebrisRadius, DebrisRadius);
		core->LocalPos = LHPoint(x, y, z) * Data->Scale0 + Data->Point0;
		core->BaseScale = core->BaseScale * Data->Scale0;
		float   spread = PSysManager::PSysFloatRand(DebrisSpreadAngle);
		float   heading = PSysManager::PSysFloatRand(TWO_PI);
		float   speed = PSysManager::PSysFloatRand(0.33f, 0.66f) * DebrisSpeed;
		float   horizontalSpeed = sinf(spread) * speed;
		LHPoint velocity(cosf(heading) * horizontalSpeed, cosf(spread) * speed, sinf(heading) * horizontalSpeed);
		core->Velocity = velocity * Data->Scale0 + Data->Point2;
	}
}

void UR_Tornado::CreatePretendObjects(AtomCollection* collection) const
{
	if (PretendObjectCreatorSmall == NULL || PretendObjectCreatorMedium == NULL || PretendObjectCreatorLarge == NULL)
	{
		return;
	}
	FlyingCollectionData* data;
	collection->GetModifierData(this, data);
	if (Data->Flag1)
	{
		return;
	}
	if (Data->Flag0 <= TORNADO_PRETEND_MIN_ALPHA)
	{
		return;
	}
	float     emitRate = Data->Scale0 * PretendEmitRate;
	MapCoords coords(Data->Point0);
	if (!coords.IsDryLand())
	{
		emitRate = 0.0f;
	}
	data->EmitTime += emitRate * PSysManager::TimeStep;
	while (data->EmitTime > data->NumEmitted)
	{
		data->NumEmitted += 1.0f;
		AtomCore* core = AtomCore::Create();
		collection->InitNewAtom(core, -1);
		float            choice = PSysManager::PSysFloatRand(1.0f);
		ParticleCreator* creator;
		if (choice < 0.33f)
		{
			creator = PretendObjectCreatorSmall;
		}
		else if (choice < 0.66f)
		{
			creator = PretendObjectCreatorMedium;
		}
		else
		{
			creator = PretendObjectCreatorLarge;
		}
		core->Particle = creator->CreateParticle(core);
		float x = PSysManager::PSysFloatRand(-PretendRadius, PretendRadius);
		float z = PSysManager::PSysFloatRand(-PretendRadius, PretendRadius);
		core->LocalPos = LHPoint(x, 0.0f, z) * Data->Scale0 + Data->Point0;
		if (Data->Scale0 < 1.0f)
		{
			core->BaseScale *= Data->Scale0;
		}
		float   spread = PSysManager::PSysFloatRand(PretendSpreadAngle);
		float   heading = PSysManager::PSysFloatRand(TWO_PI);
		float   speed = PSysManager::PSysFloatRand(0.33f, 0.66f) * PretendSpeed;
		float   horizontalSpeed = sinf(spread) * speed;
		LHPoint velocity(cosf(heading) * horizontalSpeed, cosf(spread) * speed, sinf(heading) * horizontalSpeed);
		core->Velocity = velocity * Data->Scale0 + Data->Point2;
		FlyingAtomData* atomData;
		core->GetModifierData(this, atomData);
		InitFlyingAtomData(core, atomData);
		atomData->TargetHeight = 1.0f;
		atomData->State = 1;
	}
}

void UR_Tornado::UpdateFlyingAtoms(AtomCollection* collection) const
{
	collection->Alpha = Data->Flag0;
	if (Data->FirstUpdate)
	{
		InitFlyingAtoms(collection);
	}
	CreatePretendObjects(collection);
	UpdateGameObjectSearch(collection);
	float timeStep = PSysManager::TimeStep;
	float oneOverTimeStep = 1.0f / timeStep;
	for (AtomCore* atom = collection->Atoms.First; atom != NULL;)
	{
		AtomCore*       next = atom->Next;
		FlyingAtomData* data;
		atom->GetModifierData(this, data);
		LHPoint position = atom->LocalPos;
		float   height = (position.y - Data->Point0.y) / (Data->Point1.y - Data->Point0.y);
		height = boundf(0.0f, height, 1.0f);
		if (data->State == 0 || data->State == 1)
		{
			if (Data->Flag1)
			{
				if (GroupToMoveToOnCloseDown == -1)
				{
					collection->DeleteFromAtomList(atom);
				}
				else
				{
					atom->MoveToBaseGroup(GroupToMoveToOnCloseDown);
				}
				atom = next;
				continue;
			}
			data->TargetHeight += PSysManager::TimeStep * 0.1f;
			data->TargetHeight = boundf(0.0f, data->TargetHeight, 1.0f);
			if (height > 0.7f && height > 0.9f)
			{
				if (GroupToMoveToOnceDone == -1)
				{
					collection->DeleteFromAtomList(atom);
				}
				else
				{
					atom->MoveToBaseGroup(GroupToMoveToOnceDone);
				}
				atom = next;
				continue;
			}
		}
		LHPoint centre;
		GetCentrePointAtHeight(height, &centre);
		float dx = position.x - centre.x;
		float dy = position.y - centre.y;
		float dz = position.z - centre.z;
		float distance = sqrtf(dz * dz + dx * dx);
		float radius = GetRadiusAtHeight(height);
		float thetaDot = GetThetaDotAtHeight(data, height, distance - radius);
		distance += GetRadialSpeed(radius, distance, timeStep) * timeStep;
		float heightAcceleration =
			GetHeightAcceleration(data, position.y, data->State == 0 ? HeightStiffnessState0 : HeightStiffnessState1);
		float theta = atan2f(dz, dx);
		if (distance > radius)
		{
			theta += radius / (distance + 0.1f) * thetaDot * timeStep;
		}
		else
		{
			theta += thetaDot * timeStep;
		}
		LHPoint target(centre.x + cosf(theta) * distance, heightAcceleration * timeStep + dy + centre.y,
		               centre.z + sinf(theta) * distance);
		LHPoint velocity = (target - position) * oneOverTimeStep;
		LHPoint fieldVelocity;
		GetVelocityAtHeight(height, &fieldVelocity);
		velocity += fieldVelocity;
		if (data->State == 1)
		{
			LHPoint gravity(0.0f, -PretendGravity, 0.0f);
			LHPoint acceleration = (velocity - atom->Velocity) * oneOverTimeStep;
			float   blend = boundf(0.0f, atom->GetAtomAge() / PretendBlendTime, 1.0f);
			atom->Velocity += GJUtils::Linterp(gravity, acceleration, blend) * timeStep;
		}
		else if (ShowVelocityField)
		{
			atom->Velocity = velocity;
		}
		else
		{
			atom->Velocity += (velocity - atom->Velocity) * Damping * timeStep;
		}
		atom->LocalPos += atom->Velocity * PSysManager::TimeStep;
		if (data->State == 2)
		{
			if (Data->Scale2 < TORNADO_MIN_ATOM_SCALE)
			{
				collection->DeleteFromAtomList(atom);
			}
			else
			{
				atom->Scale = GetScaleAtHeight(height) * Data->Scale2;
			}
		}
		atom = next;
	}
}

UR_VortexAttract::UR_VortexAttract(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags ^= 4;
	RadialSpeed = 1.0f;
	ThetaSpeed = 1.0f;
	BlendTimeVel = 1.0f;
	DeletionRadius = 4.0f;
	MinRadius = 3.0f;
	BlendTime = 8.0f;
	YParam_YOffset = -80.0f;
	YParam_RZeroHeight = 10.0f;
	EjectionStrength = 2.0f;
}

bool UR_VortexAttract::ModifyAtomCollection(AtomCollection* collection) const
{
	PSysManager*  manager = collection->Manager;
	LHPoint       centre = *manager->GetOrigin();
	SpellTargets* targets = &manager->Targets;
	while (targets->GetNumObjects() > 0)
	{
		VortexObjectInfo* info = dynamic_cast<VortexObjectInfo*>(targets->TakeTargetGameThing());
		if (info == NULL)
		{
			continue;
		}
		if (info->FromPhysics)
		{
			Object* object = (Object*)info->Thing;
			if (object->InPhysics && !(object->GameThing::Flags & GAME_THING_FLAG_PSYS_FLYING))
			{
				info->Thing = PhysicsObject::RemoveObject(object, false, false);
			}
			else
			{
				info->Thing = NULL;
			}
		}
		Object* object = (Object*)info->Thing;
		if (object == NULL)
		{
			continue;
		}
		if (RenderParticleGameObject::InitialisePSysFlying(object) != true)
		{
			continue;
		}
		if (!info->Indestructible && info->Vortex != NULL)
		{
			((LandscapeVortexIn*)info->Vortex)->SaveVortexObject(object);
		}
		AtomCore*                 core = AtomCore::Create();
		RenderParticleGameObject* particle = NEW(936) RenderParticleGameObject;
		collection->InitNewAtom(core, -1);
		AtomData* data;
		core->GetModifierData(this, data);
		Game3DObject* object3d = object->Game3dObject;
		if (object3d != NULL)
		{
			data->WasPaper = object3d->IsPaper() == true;
			data->Importance = object3d->importance;
			data->WasDisappearing = object3d->IsDisappear() == true;
			object3d->SetPaper(false);
			object3d->importance = VORTEX_ATTRACT_OBJECT_IMPORTANCE;
			object3d->SetDisappear(false);
		}
		particle->SetGameObject(core, object);
		particle->KillLiving = false;
		core->Particle = particle;
		core->SetMatrix(info->Matrix);
		LHPoint position = core->LocalPos;
		data->Centre = info->Velocity;
		data->StartHeight = position.y - LH3DIsland::GetAltitude(LH3DMapCoords(position.x, position.z));
		data->Indestructible = info->Indestructible;
		delete info;
	}
	float yOffsetParameter = YParam_YOffset * YParam_YOffset / YParam_RZeroHeight;
	LH3DIsland::GetAltitude(LH3DMapCoords(centre.x, centre.z));
	for (AtomCore* atom = collection->Atoms.First; atom != NULL;)
	{
		AtomCore* next = atom->Next;
		AtomData* data;
		atom->GetModifierData(this, data);
		if (data->OutVortex != NULL && data->OutVortex->IsAvailable() != true)
		{
			data->OutVortex = NULL;
		}
		LHPoint position = atom->LocalPos;
		float   dx = position.x - centre.x;
		float   dz = position.z - centre.z;
		float   radius = sqrtf(dz * dz + dx * dx);
		float   theta = atan2f(dz, dx);
		float   blend = atom->GetAtomAge() / BlendTime;
		blend = boundf(0.0f, blend, 1.0f);
		float velocityBlend = atom->GetAtomAge() / BlendTimeVel;
		velocityBlend = boundf(0.0f, velocityBlend, 1.0f);
		radius -= blend * RadialSpeed * PSysManager::TimeStep * radius;
		if (MinRadius >= radius)
		{
			radius = MinRadius;
		}
		theta += blend * ThetaSpeed * PSysManager::TimeStep * VORTEX_ATTRACT_THETA_SPEED_SCALE / radius;
		if (radius < DeletionRadius && (blend >= 1.0f || (data->Indestructible && blend >= 0.5f)))
		{
			if (data->Indestructible && data->OutVortex != NULL)
			{
				RenderParticleGameObject* particle = dynamic_cast<RenderParticleGameObject*>(atom->Particle);
				if (particle != NULL)
				{
					particle->StopFlying();
					Object* object = particle->GameObject.Pointer;
					if (object != NULL)
					{
						particle->GameObject = NULL;
						Game3DObject* object3d = object->Game3dObject;
						if (object3d != NULL)
						{
							object3d->SetPaper(data->WasPaper);
							object3d->importance = data->Importance;
							object3d->SetDisappear(data->WasDisappearing);
						}
						data->OutVortex->ThrowOutObject(object, manager->GetPlayer(),
						                                PSysManager::PSysFloatRand(TWO_PI), EjectionStrength);
					}
				}
			}
			collection->DeleteFromAtomList(atom);
		}
		else
		{
			LHPoint target = centre + LHPoint(cosf(theta) * radius, 0.0f, sinf(theta) * radius);
			LHPoint velocity =
				GJUtils::Linterp(data->Centre, (target - position) * PSysManager::OneOverTimeStep, velocityBlend);
			LHPoint newPosition = position + velocity * PSysManager::TimeStep;
			float   groundHeight = LH3DIsland::GetAltitude(LH3DMapCoords(newPosition.x, newPosition.z));
			newPosition.y =
				GJUtils::Linterp(data->StartHeight, sqrtf(radius * yOffsetParameter) + YParam_YOffset, blend) +
				groundHeight;
			atom->Velocity = (newPosition - atom->LocalPos) * PSysManager::OneOverTimeStep;
			atom->LocalPos = newPosition;
		}
		atom = next;
	}
	return true;
}

UR_CloudMoverNew::UR_CloudMoverNew(PersistentOwner* owner) : UpdateRule(owner)
{
	DelayBeforeMove = 0.0f;
	WindDamping = 0.06f;
	WindMagnification = 60.0f;
}

bool UR_CloudMoverNew::ModifyAtomCollection(AtomCollection* collection) const
{
	float           timeStep = PSysManager::TimeStep;
	PSysManager*    manager = collection->Manager;
	CollectionData* data;
	collection->GetModifierData(this, data);
	if (data->FirstUpdate)
	{
		data->FirstUpdate = false;
		PSysManager* originManager = collection->Manager;
		for (AtomCore* core = collection->Atoms.First; core != NULL; core = core->Next)
		{
			core->LocalPos = *originManager->GetOrigin();
		}
	}
	if (manager->Age < DelayBeforeMove)
	{
		return true;
	}
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
	{
		LHPoint velocity = atom->Velocity;
		LHPoint position = atom->LocalPos;
		LHPoint previousPosition = position;
		LHPoint wind;
		if (collection->Manager->IsScriptCasting())
		{
			wind = LHPoint(0.0f, 0.0f, 0.0f);
		}
		else
		{
			wind = GClimate::GetWindAtPoint(&position, true);
		}
		velocity += (wind * WindMagnification * 0.1f - velocity) * WindDamping * timeStep;
		atom->Velocity = velocity;

		LHPoint landVelocity(velocity.x, 0.0f, velocity.z);
		LHPoint landPosition = position;
		LHPoint nextPosition = position;
		nextPosition += landVelocity * timeStep;
		LHPoint movement = nextPosition - landPosition;
		float   altitude = LH3DIsland::GetAltitude(LH3DMapCoords(landPosition.x, landPosition.z));
		float   climb = LH3DIsland::GetAltitude(LH3DMapCoords(nextPosition.x, nextPosition.z)) - altitude;
		if (fabsf(climb) > CLOUD_MOVER_MIN_CLIMB)
		{
			float slope = atan2f(fabsf(climb), movement.GetNorme()) / (PI_F * 0.5f);
			landVelocity *= GJUtils::Linterp(1.0f, 0.1f, boundf(0.0f, slope, 1.0f));
		}
		LHPoint slowedPosition = position + landVelocity * timeStep;
		atom->LocalPos = position + velocity * PSysManager::TimeStep;

		Spell* spell = (Spell*)atom->Collection->Manager->OwnerSpell;
		if (spell != NULL)
		{
			spell->Pos.Set(atom->LocalPos);
		}
		if (collection->Manager->GetPowerUpLevel() == POWER_UP_TYPE_TWO)
		{
			UpdateRuleGravityWithFloor::DoAnyShieldDeflections(atom, previousPosition);
		}
	}
	return true;
}

UR_CloudGather::UR_CloudGather(PersistentOwner* owner) : AtomCreateRule(owner)
{
	MaxRadius = 100.0f;
	NumAtoms = 20;
	MaxAngularSpeed = 0.3f;
	TimeToForm = 10.0f;
	FracToMaxSize = 0.5f;
	MaxColor = 255;
	MinColor = 50;
	CloudHeight = NULL;
	ScaleFloatProvider = NULL;
	RadiusFloatProvider = NULL;
	MinScaleFactor = 0.0f;
	MaxScaleFactor = 1.0f;
	MinAlpha = 100;
	MaxAlpha = 100;
	SpecLife = 0.2f;
	LightningLife = 0.5f;
	LightningDelay = 4.0f;
	SwitchLife = 0.5f;
	LightningGroup = -1;
	CreateAllAtOnce = false;
	HeightVaryAmount = 0.0f;
	CloudRatioMaxCollection = 2.0f;
	CollectionRadiusInitialScale = 3.0f;
	MaxCloudRatio = 5.0f;
	MinCloudRatio = 1.0f;
	TornadoGroup = 10;
	MaxRadiusSmallSound = 25.0f;
	MaxRadiusMediumSound = 50.0f;
	WindMaxSpeed = 100.0f;
	WindMinSpeed = 40.0f;
	MagnitudeForWindMaxSpeed = 100.0f;
	MagnitudeForWindMinSpeed = 20.0f;
}

void UR_CloudGather::InitAtom(AtomCore* core, AtomData* data, const LHPoint& centre) const
{
	data->Radius = RadiusFloatProvider->GetValue() * (PSysManager::PSysFloatRand(0.7f, 1.0f) + 0.7f);
	data->Theta = PSysManager::PSysFloatRand(TWO_PI);
	core->SetAtomAge(0.0f);
	data->SpecActive = false;
	data->HeightOffset = PSysManager::PSysFloatRand(HeightVaryAmount);
	core->Specular = LH3D_COLOR_BLACK;
}

UR_CloudGather::CollectionData::~CollectionData()
{
	if (LightningCollection != NULL && LightningDetached)
	{
		delete LightningCollection;
		LightningCollection = NULL;
		LightningDetached = false;
	}
	KillStorm();
}

void UR_CloudGather::CollectionData::KillStorm()
{
	if (Storm != NULL)
	{
		LH3DStorm::KillStorm(Storm);
		Storm = NULL;
	}
}

void UR_CloudGather::CreateAllAtoms(AtomCollection* collection, CollectionData* data, const LHPoint& centre) const
{
	for (long i = 0; i < NumAtoms; i++)
	{
		data->NumEmitted++;
		AtomCore* core = AtomCore::Create();
		collection->InitNewAtom(core, -1);
		core->Particle = PCreator->CreateParticle(core);
		AtomData* atomData;
		core->GetModifierData(this, atomData);
		InitAtom(core, atomData, centre);
		core->SetAtomAge(PSysManager::PSysFloatRand(TimeToForm));
	}
}

bool UR_CloudGather::ModifyAtomCollection(AtomCollection* collection) const
{
	if (RadiusFloatProvider == NULL || ScaleFloatProvider == NULL || CloudHeight == NULL)
	{
		return false;
	}
	CollectionData* data;
	collection->GetModifierData(this, data);
	PSysManager* manager = collection->Manager;
	if (manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN))
	{
		data->KillStorm();
		data->StormEnabled = false;
	}
	LHPoint centre = *collection->GetCurrentParentPos();
	long    powerUpLevel = manager->GetPowerUpLevel();
	if (data->FirstUpdate == true)
	{
		if (PCreator == NULL)
		{
			return false;
		}
		data->LightningEnabled = powerUpLevel != POWER_UP_TYPE_NONE;
		data->RainEnabled = true;
		data->StormEnabled = false;
		manager->GetCurrentHeading(&data->Heading);
		AtomCore* parent = collection->GetParentAtom();
		if (parent != NULL && parent->GetIndexInCollection() == 0 && StormsAllowed)
		{
			data->StormEnabled = true;
			if (powerUpLevel == POWER_UP_TYPE_TWO)
			{
				parent->AddSubCollection(TornadoGroup);
			}
		}
		data->EmitRate = NumAtoms / TimeToForm;
		data->SpinDirection = PSysManager::PSysFloatRand(1.0f) < 0.5f ? -1.0f : 1.0f;
		data->NextLightningTime = PSysManager::PSysFloatRand(0.5f, 1.0f) * SwitchLife + LightningDelay;
		if (CreateAllAtOnce)
		{
			CreateAllAtoms(collection, data, centre);
		}
	}
	data->NumToEmit += PSysManager::TimeStep * data->EmitRate;
	while (data->NumEmitted < data->NumToEmit)
	{
		if (collection->Atoms.GetCount() >= NumAtoms)
		{
			break;
		}
		data->NumEmitted++;
		AtomCore* core = AtomCore::Create();
		collection->InitNewAtom(core, -1);
		core->Particle = PCreator->CreateParticle(core);
		AtomData* atomData;
		core->GetModifierData(this, atomData);
		InitAtom(core, atomData, centre);
	}
	if (data->LightningAtom != NULL && collection->GetAge() > data->LightningEndTime)
	{
		AtomData* lightningData;
		data->LightningAtom->GetModifierData(this, lightningData);
		data->LightningCollection->SetParentAtom(NULL);
		data->LightningAtom = NULL;
		data->LightningDetached = true;
	}
	float cloudRatioScale = SmoothStep(CloudRatioMaxCollection, 1.0f, collection->GetAge() / CLOUD_GATHER_FORM_TIME);
	float radiusScale = SmoothStep(CollectionRadiusInitialScale, 1.0f, collection->GetAge() / CLOUD_GATHER_FORM_TIME);
	// BW1W120 00d4ee88 BW1M119 01b42b84
	static GJVector<AtomCore*> lightningAtoms;
	if (CollectLightningAtoms)
	{
		lightningAtoms.SetCapacity(collection->Atoms.GetCount());
		lightningAtoms.SetSize(0);
	}
	if (UpdateAtoms)
	{
		float timeStep = PSysManager::TimeStep;
		float oneOverTimeToForm = 1.0f / TimeToForm;
		float angularSpeed = data->SpinDirection * MaxAngularSpeed;
		float oneOverShrinkFraction = 1.0f / (1.0f - FracToMaxSize);
		float oneOverSpecLife = 1.0f / SpecLife;
		float oneOverGrowFraction = 1.0f / FracToMaxSize;
		for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
		{
			AtomData* atomData;
			atom->GetModifierData(this, atomData);
			if (!AgeAtoms)
			{
				continue;
			}
			float age = atom->GetAtomAge();
			if (age > TimeToForm)
			{
				InitAtom(atom, atomData, centre);
				age = atom->GetAtomAge();
			}
			float progress = age * oneOverTimeToForm;
			if (BiasProgress && progress >= 0.5f)
			{
				Bias(0.2f, 2.0f - 2.0f * progress);
			}
			if (CollectLightningAtoms && progress > 0.5f)
			{
				lightningAtoms.PushBack(atom);
			}
			float thetaDot = angularSpeed;
			if (VaryAngularSpeed)
			{
				float offset = 2.0f * progress - 1.0f;
				thetaDot = (1.0f - offset * offset) * angularSpeed;
			}
			atomData->Theta += thetaDot * timeStep;
			if (WrapTheta)
			{
				atomData->Theta = fmod(atomData->Theta, TWO_PI);
			}
			float wobble = 1.0f;
			if (WobbleRadius)
			{
				wobble = cosf(collection->GetAge() * 0.1f + atomData->Theta) * 0.3f + 1.0f;
			}
			float   radius = (1.0f - progress) * atomData->Radius * wobble * radiusScale;
			LHPoint position;
			if (UpdatePositions)
			{
				position = LHPoint(cosf(atomData->Theta) * radius + centre.x, centre.y,
				                   sinf(atomData->Theta) * radius + centre.z);
			}
			float size = 0.5f;
			if (VarySize)
			{
				size = progress < FracToMaxSize ? progress * oneOverGrowFraction
				                                : 1.0f - (progress - FracToMaxSize) * oneOverShrinkFraction;
			}
			if (!UpdateScales)
			{
				continue;
			}
			float   cloudRatio = GJUtils::Linterp(MaxCloudRatio, MinCloudRatio, progress);
			uint8_t shade = GJUtils::Linterp((float)MaxColor, (float)MinColor, progress);
			float   scale = GJUtils::Linterp(MinScaleFactor, MaxScaleFactor, size) * ScaleFloatProvider->GetValue();
			if (!UpdateColours)
			{
				continue;
			}
			uint8_t alpha = GJUtils::Linterp((float)MinAlpha, (float)MaxAlpha, size);
			atom->Colour = LH3DColor(shade, shade, shade, alpha);
			atom->SetScale(scale);
			atom->SetStretchHeight(cloudRatio * cloudRatioScale);
			position.y = atom->BaseScale * atomData->HeightOffset * atom->Scale + CloudHeight->GetValue();
			atom->LocalPos = position;
			if (atomData->SpecActive == true)
			{
				if (age - atomData->SpecStartAge > SpecLife)
				{
					atomData->SpecActive = false;
					atom->Specular = LH3D_COLOR_BLACK;
				}
				if (atomData->SpecActive == true)
				{
					uint8_t   flash = (1.0f - (age - atomData->SpecStartAge) * oneOverSpecLife) * 255.0f;
					LH3DColor specular((flash * 200) >> 8, (flash * 200) >> 8, (flash * 255) >> 8, (flash * 255) >> 8);
					atom->Specular = specular.GetColor();
				}
			}
		}
	}
	if (data->LightningEnabled && lightningAtoms.GetSize() != 0 &&
	    collection->GetAge() - data->NextLightningTime > 0.0f && !manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN))
	{
		float  delay = PSysManager::PSysFloatRand(0.5f, 1.0f) * SwitchLife;
		Spell* spell = (Spell*)manager->OwnerSpell;
		if (spell != NULL)
		{
			float power = spell->GetTribalPower();
			delay /= max(power, 1.0f);
		}
		data->NextLightningTime = collection->GetAge() + delay;
		AtomCore* core = lightningAtoms[PSysManager::PSysRand(lightningAtoms.GetSize())];
		if (data->LightningAtom != NULL)
		{
			data->LightningAtom = NULL;
		}
		if (data->LightningCollection == NULL)
		{
			core->AddSubCollection(LightningGroup);
			data->LightningCollection = core->SubCollections.First;
			data->LightningDetached = false;
		}
		if (data->LightningCollection != NULL)
		{
			AtomData* atomData;
			core->GetModifierData(this, atomData);
			core->StopAllSounds();
			PSysSoundAction sound = SoundLightning;
			float           choice = PSysManager::PSysFloatRand(1.0f);
			if (choice < 0.33f)
			{
				sound.Level = 3;
			}
			else if (choice < 0.66f)
			{
				sound.Level = 2;
			}
			else
			{
				sound.Level = 1;
			}
			sound.TravelsAtSpeedOfSound = 1;
			sound.AtLandAltitude = 1;
			core->StartSound(sound);
			data->LightningAtom = core;
			data->LightningCollection->SetParentAtom(core);
			data->LightningDetached = false;
			float life = PSysManager::PSysFloatRand(0.5f, 1.0f) * LightningLife;
			data->LightningEndTime = collection->GetAge() + life;
			atomData->SpecActive = true;
			atomData->SpecStartAge = core->GetAtomAge();
		}
	}
	float landHeight = 0.0f;
	if (AverageLandHeight && powerUpLevel != POWER_UP_TYPE_TWO)
	{
		float spacing = RadiusFloatProvider->GetValue() * 0.33f;
		for (long x = -1; x < 2; x++)
		{
			for (long z = -1; z < 2; z++)
			{
				landHeight += LH3DIsland::GetAltitude(LH3DMapCoords(x * spacing + centre.x, z * spacing + centre.z));
			}
		}
		landHeight /= CLOUD_GATHER_NUM_LAND_SAMPLES;
	}
	else
	{
		landHeight = manager->GetOrigin()->y;
	}
	if (AddLandHeight)
	{
		for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
		{
			LHPoint position = atom->LocalPos;
			position.y += landHeight;
			atom->LocalPos = position;
		}
	}
	if (data->Storm == NULL && data->StormEnabled)
	{
		StormInfo info;
		FillStormInfo(&info, collection, data, centre);
		data->Storm = LH3DStorm::CreateStorm(info);
	}
	if (data->Storm != NULL)
	{
		data->Storm = LH3DStorm::ValidateStormPointer(data->Storm);
		if (data->Storm != NULL)
		{
			UpdateStormInfo(&data->Storm->Info, collection, data, centre);
		}
	}
	data->FirstUpdate = false;
	return true;
}

GMagicStormAndTornadoInfo* UR_CloudGather::GetMagicInfo(AtomCollection* collection) const
{
	Spell*                spell = (Spell*)collection->Manager->OwnerSpell;
	SpellStormAndTornado* storm = dynamic_cast<SpellStormAndTornado*>(spell);
	return storm != NULL ? storm->GetMagicInfo() : NULL;
}

void UR_CloudGather::FillStormInfo(StormInfo* info, AtomCollection* collection, CollectionData* data,
                                   const LHPoint& centre) const
{
	float innerRadius = RadiusFloatProvider->GetValue();
	float outerRadius = RadiusFloatProvider->GetValue() * 2.5f;
	innerRadius = max(innerRadius, 60.0f);
	outerRadius = max(innerRadius + 20.0f, outerRadius);
	outerRadius = max(outerRadius, 80.0f);
	PSysManager* manager = collection->Manager;
	float        windScale = boundf(
		0.0f, (manager->Magnitude - MagnitudeForWindMinSpeed) / (MagnitudeForWindMaxSpeed - MagnitudeForWindMinSpeed),
		1.0f);
	float   windSpeed = GJUtils::Linterp(manager->ProcessInfo.Strength * WindMinSpeed,
	                                     manager->ProcessInfo.Strength * WindMaxSpeed, windScale);
	LHPoint wind;
	wind.x = data->Heading.x * windSpeed;
	wind.z = data->Heading.z * windSpeed;
	info->Weather.WindX = FloatToInt(boundf(-128.0f, wind.x, 128.0f));
	info->Weather.WindZ = FloatToInt(boundf(-128.0f, wind.z, 128.0f));
	info->InnerRadius = innerRadius;
	info->OuterRadius = outerRadius;
	info->Fade = TimeToForm * 0.5f;
	info->Time = CLOUD_GATHER_STORM_TIME;
	info->Intensity = 1.0f;
	info->Clouds = 0;
	info->Height = CloudHeight->GetValue();
	GMagicStormAndTornadoInfo* magicInfo = GetMagicInfo(collection);
	info->Weather.Temperature = 20;
	info->Weather.Rain =
		data->RainEnabled
			? (magicInfo != NULL ? max((uint8_t)(collection->Manager->ProcessInfo.Strength * magicInfo->RainAmount),
	                                   CLOUD_GATHER_MIN_RAIN)
	                             : CLOUD_GATHER_MIN_RAIN)
			: 0;
	info->Weather.SnowDepth = 0;
	info->Weather.Snow = 0;
	info->Weather.Cloud = 80;
}

void UR_CloudGather::UpdateStormInfo(StormInfo* info, AtomCollection* collection, CollectionData* data,
                                     const LHPoint& centre) const
{
	info->Pos = centre;
}

bool UR_StormCast::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);
	AtomCore* parent = collection->GetParentAtom();
	if (parent == NULL)
	{
		return true;
	}
	if (data->FirstUpdate)
	{
		data->FirstUpdate = false;
		data->Origin += *collection->Manager->GetOrigin();
		data->Radius = MaxRadius;
		collection->Manager->GetCurrentHeading(&data->Velocity);
		data->Velocity.SetLength(MaxSpeed);
		for (long i = 0; i < NumAtoms; i++)
		{
			AtomCore* core = AtomCore::Create();
			collection->InitNewAtom(core, NextGroups);
			core->Particle = PCreator->CreateParticle(core);
			AtomData* atomData;
			core->GetModifierData(this, atomData);
			core->BaseScale *= PSysManager::PSysFloatRand(1.0f - InitScaleSpread, InitScaleSpread + 1.0f);
			atomData->Theta = PSysManager::PSysFloatRand(TWO_PI);
			atomData->ThetaDotScale = PSysManager::PSysFloatRand(-ThetaDotSpread, ThetaDotSpread) + 1.0f;
			atomData->RadiusScale = PSysManager::PSysFloatRand(1.0f - InitRadiusSpread, 1.0f);
		}
	}
	parent->Scale = collection->Manager->Magnitude;
	float scale = parent->Scale;
	float accn = boundf(0.0f, (collection->GetAge() - AccnStartTime) / (AccnEndTime - AccnStartTime), 1.0f);
	parent->LocalPos =
		parent->LocalPos + GJUtils::Linterp(LHPoint(0.0f, 0.0f, 0.0f), data->Velocity * PSysManager::TimeStep, accn);
	if (collection->GetAge() < DispersalAge)
	{
		data->Radius -= PSysManager::TimeStep * RadiusDot;
		data->Radius = max(MinRadius, data->Radius);
	}
	else
	{
		data->Radius += PSysManager::TimeStep * RadiusDot;
		float fadeAge = collection->GetAge() - DispersalAge;
		if (fadeAge > FadeOutTime)
		{
			while (collection->Atoms.First != NULL)
			{
				collection->DeleteFromAtomList(collection->Atoms.First);
			}
			return false;
		}
		collection->Alpha = 255.0f - fadeAge / FadeOutTime * 255.0f;
	}
	float thetaDot = GJUtils::Linterp(ThetaDotMinRadius, ThetaDotMaxRadius,
	                                  boundf(0.0f, (data->Radius - MinRadius) / (MaxRadius - MinRadius), 1.0f));
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
	{
		AtomData* atomData;
		atom->GetModifierData(this, atomData);
		atomData->Theta += PSysManager::TimeStep * atomData->ThetaDotScale * thetaDot;
		LHPoint position(cosf(atomData->Theta), 0.0f, sinf(atomData->Theta));
		position *= atomData->RadiusScale * data->Radius;
		collection->LocalToGlobal(&position);
		position.y = LH3DIsland::GetAltitude(LH3DMapCoords(position.x, position.z)) + scale * InitHeight;
		collection->GlobalToLocal(&position);
		atom->LocalPos = position;
	}
	return true;
}
