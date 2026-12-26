#include "GameTimeConstants.h"
#include "ParticleConstants.h"
#include "HalfLifeConstants.h"
#include "PSysModifiers.h" /* For class BaseCollectionModifierData */
#include "PSysAtomCore.h"  /* For class AtomCollection, class AtomCore */
#include "PSysBaseModifiers.h"
#include "PSysEvents.h" /* For class TEventCondition */
#include "Chain.h"
#include "Game.h"
#include "GJUtils.h"
#include "GJVnoise.h"
#include "PSysManager.h"
#include "PSysProperties.h"
#include "PSysRules.h"
#include "ParticleCreator.h"
#include "Player.h"
#include "SimpleSpline.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMapCoords.h>

float FloatProvider::GetValueForCollection(AtomCollection* collection)
{
	return Value;
}

// BW1W120 00c022a0 BW1M119 01988104
static bool32_t BeamWiggleUsesNoise = true;
// BW1W120 00c022a4 BW1M119 01988108
static bool32_t BeamWiggleTapers = true;
// BW1W120 00c022a8 BW1M119 01988168
static bool32_t PlasmaWiggleUsesNoise = true;

AtomCollectionModifier::AtomCollectionModifier(PersistentOwner* owner) : Persistent(owner), Group(-1)
{
	Condition = NULL;
	ReferenceCount = 0;
	RemoveOnCloseDown = false;
	Flags = PSYS_MODIFIER_FLAGS_ATOM_COLLECTION_MODIFIER;
}

void AtomCollectionModifier::AddReference(AtomCollection* collection) const
{
	ReferenceCount++;
}

void AtomCollectionModifier::DeleteReference(AtomCollection* collection) const
{
	ReferenceCount--;
}

bool AtomCollectionModifier::PossiblyModifyAtomCollection(AtomCollection* collection) const
{
	if (Condition != NULL && !Condition->ConditionAlwaysTrueForCollection())
	{
		if (Condition->ConditionTrueForCollection(collection) == Condition->InvertResponse)
		{
			return true;
		}
	}
	return ModifyAtomCollection(collection);
}

bool AtomCollectionModifier::ModifyAtomCollection(AtomCollection* collection) const
{
	if (Condition != NULL && !Condition->ConditionAlwaysTrueForAtom())
	{
		for (AtomCore* atom = collection->Atoms.First; atom != NULL;)
		{
			AtomCore* next = atom->Next;
			if (Condition->ConditionTrueForAtom(atom) != Condition->InvertResponse)
			{
				ModifyAtomCore(atom);
			}
			atom = next;
		}
	}
	else
	{
		for (AtomCore* atom = collection->Atoms.First; atom != NULL;)
		{
			AtomCore* next = atom->Next;
			ModifyAtomCore(atom);
			atom = next;
		}
	}
	return true;
}

// BW1W120 inlined BW1M119 inlined
template <class T> static inline void FillArray(GJArray<T>& array, const T& value)
{
	array.FillWith(array.Size, value);
}

UR_SimpleBeam::UR_SimpleBeam(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags ^= PSYS_MODIFIER_FLAGS_CREATES_ATOMS;
	ForkScaleMin = ForkScaleMax = 1.0f;
	BeamGroup = -1;
	RandomFrac = 0.1f;
	field_0x30 = -1;
	NumSplinePoints = 5;
	NumBeams = 3;
	WiggleFreq = 4.0f;
	WiggleSpeed = 1.0f;
	SpeedV = 1.0f;
}

// BW1W120 inlined BW1M119 inlined
static inline float GetBeamLength(const LHPoint& start, const LHPoint& end)
{
	LHPoint beam(start.x - end.x, start.y - end.y, start.z - end.z);
	return sqrt((beam.x * beam.x) + (beam.y * beam.y) + (beam.z * beam.z));
}

// BW1W120 inlined BW1M119 inlined
static inline float GetStep(long count)
{
	return 1.0f / (count - 1.0f);
}

// BW1W120 inlined BW1M119 inlined
static inline float GetTaper(float t)
{
	float centred = 2.0f * t - 1.0f;
	return 1.0f - centred * centred;
}

void UR_SimpleBeam::ModifiySubCollection(AtomCollection* collection, AtomData* data) const
{
	float              length = GetBeamLength(data->TargetPos, data->StartPos);
	SubCollectionData* beamData;
	collection->GetModifierData(this, beamData);
	beamData->Spline.SetSize(NumSplinePoints);
	float step = GetStep(NumSplinePoints);
	for (long i = 0; i < NumSplinePoints; i++)
	{
		float   t = i * step;
		LHPoint point;
		GJUtils::Linterp(data->StartPos, data->TargetPos, t, &point);
		if (i != 0 && i != NumSplinePoints - 1)
		{
			float taper = 1.0f;
			if (BeamWiggleTapers)
			{
				taper = GetTaper(t);
			}
			if (!BeamWiggleUsesNoise)
			{
				point.x += (PSysManager::PSysFloatRand(2.0f * RandomFrac) - RandomFrac) * taper * length;
				point.z += (PSysManager::PSysFloatRand(2.0f * RandomFrac) - RandomFrac) * taper * length;
			}
			else
			{
				float phaseX = collection->GetAge() * WiggleSpeed + t * WiggleFreq + beamData->Index;
				point.x += Noise::VSNoise1To1(phaseX) * RandomFrac * taper;
				float phaseZ =
					collection->GetAge() * WiggleSpeed * BEAM_NOISE_SPEED_Z + t * WiggleFreq + beamData->Index;
				point.z += Noise::VSNoise1To1(phaseZ) * RandomFrac * taper;
				float phaseY =
					collection->GetAge() * WiggleSpeed * BEAM_NOISE_SPEED_Y + t * WiggleFreq + beamData->Index;
				point.y += (Noise::VSNoise1To1(phaseY) + 1.0f) * RandomFrac * taper * BEAM_NOISE_HEIGHT;
			}
			float altitude = LH3DIsland::GetAltitude(point);
			if (point.y - altitude < MinHeight)
			{
				point.y = altitude + MinHeight;
			}
		}
		beamData->Spline.SetSP(i, t, point);
	}
	beamData->Spline.Comp();

	float magnitude = collection->GetManager()->GetMagnitude();
	float scaleMin = ForkScaleMin * magnitude;
	float scaleMax = ForkScaleMax * magnitude;
	float jointStep = GetStep(collection->GetAtoms().GetCount());
	long  index = 0;
	for (GJDoubleLinkList<AtomCore>::Iterator joint(collection->GetAtoms()); !joint.IsFinished(); joint++)
	{
		float   t = index * jointStep;
		LHPoint pos;
		beamData->Spline.EvalAtT(t, &pos);
		joint->SetLocalPos(pos);
		joint->SetScale(GJUtils::Linterp(scaleMin, scaleMax, GetTaper(t)));
		index++;
	}
}

bool UR_SimpleBeam::ModifyAtomCollection(AtomCollection* collection) const
{
	if (!collection->Manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN))
	{
		SpellTargets& targets = collection->Manager->Targets;
		while (targets.GetSize() > 0)
		{
			GJArray<long> groups;
			groups.SetSize(NumBeams);
			FillArray(groups, BeamGroup);
			AtomCore* atom = AtomCore::Create();
			collection->InitNewAtom(atom, groups);
			AtomData* data;
			atom->GetModifierData(this, data);
			data->StartPos = *collection->GetCurrentParentPos();
			if (targets.GetNumObjects() > 0)
			{
				targets.TakeTargetObject(data->Target);
			}
			else
			{
				targets.TakeTarget(&data->TargetPos);
			}
			atom->LocalPos = data->StartPos;
			ParticleBaseChainCreator* creator = PCreator->IsParticleBaseChainCreator();
			long                      index = 0;
			for (GJDoubleLinkList<AtomCollection>::Iterator beam(atom->SubCollections); !beam.IsFinished(); beam++)
			{
				SubCollectionData* beamData;
				beam->GetModifierData(this, beamData);
				beamData->Index = index;
				beamData->NumBeams = NumBeams;
				if (creator != NULL)
				{
					beam->ParticleChain = creator->CreateChain(MaxJointsPerFork);
					beam->ParticleChain->ScrollSpeed = SpeedV;
					if (beam->ParticleChain == NULL)
					{
						return false;
					}
				}
				for (long i = 0; i < MaxJointsPerFork; i++)
				{
					AtomCore* joint = AtomCore::Create();
					beam->InitNewAtom(joint, -1);
					if (creator != NULL)
					{
						joint->Particle = creator->CreateChainParticle(joint, beam->ParticleChain, i);
					}
					else
					{
						joint->Particle = PCreator->CreateParticle(joint);
					}
				}
				index++;
			}
		}
	}
	GJDoubleLinkList<AtomCore>::Iterator it(collection->Atoms);
	while (!it.IsFinished())
	{
		GJDoubleLinkList<AtomCore>::Iterator next = it;
		next++;
		AtomData* data;
		it->FindModifierData(this, data);
		if (data->Target.Pointer != NULL && data->Target.IsValid())
		{
			data->Target.Get()->GetPSysBeamTargetPos(&data->TargetPos);
		}
		data->StartPos = *collection->GetCurrentParentPos();
		if (data != NULL)
		{
			for (GJDoubleLinkList<AtomCollection>::Iterator beam(it->SubCollections); !beam.IsFinished(); beam++)
			{
				ModifiySubCollection(beam.GetRef(), data);
			}
		}
		it = next;
	}
	return true;
}

UR_Plasma::UR_Plasma(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags ^= PSYS_MODIFIER_FLAGS_CREATES_ATOMS;
	ForkScaleMin = ForkScaleMax = 1.0f;
	BeamGroup = -1;
	RandomFrac = 0.1f;
	field_0x3c = -1;
	NumSplinePoints = 5;
	NumBeams = 3;
	WiggleFreq = 4.0f;
	WiggleSpeed = 1.0f;
	SpeedV = 1.0f;
	MaxAlpha = 255;
	ChainCreator = NULL;
	ScaleTangents = 1.0f;
	RandomTangents = 0.2f;
	JointsPerArc = 19;
}

bool UR_Plasma::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	SpellTargets& targets = collection->Manager->Targets;
	while (targets.GetNumObjects() > 0)
	{
		GameThing*    target = targets.TakeTargetGameThing();
		UR_PlasmaInf* info = dynamic_cast<UR_PlasmaInf*>(target);
		if (info != NULL)
		{
			GJArray<long> groups;
			groups.SetSize(NumBeams);
			FillArray(groups, BeamGroup);
			AtomCore* atom = AtomCore::Create();
			collection->InitNewAtom(atom, groups);
			atom->Particle = PCreator->CreateParticle(atom);
			AtomData* data;
			atom->GetModifierData(this, data);
			data->Start = info->Start;
			data->End = info->End;
			data->StartNormal = info->StartNormal;
			data->EndNormal = info->EndNormal;
			data->Duration = info->Duration;
			data->Speed = info->Speed;
			data->Alpha = info->Alpha;
			delete info;
			long index = 0;
			for (GJDoubleLinkList<AtomCollection>::Iterator arc(atom->SubCollections); !arc.IsFinished(); arc++)
			{
				CreateArc(arc.GetRef(), index, data);
				index++;
			}
		}
	}
	GJDoubleLinkList<AtomCore>::Iterator it(collection->Atoms);
	while (!it.IsFinished())
	{
		GJDoubleLinkList<AtomCore>::Iterator next = it;
		next++;
		AtomData* data;
		it->GetModifierData(this, data);
		if (it->GetAtomAge() > data->Duration + PLASMA_REMOVE_DELAY)
		{
			collection->DeleteFromAtomList(it.GetRef());
		}
		else
		{
			for (GJDoubleLinkList<AtomCollection>::Iterator arc(it->SubCollections); !arc.IsFinished(); arc++)
			{
				ModifySubCollection(arc.GetRef(), data);
			}
		}
		it = next;
	}
	return true;
}

void UR_Plasma::ModifySubCollection(AtomCollection* collection, AtomData* data) const
{
	UpdateArc(collection, data);
}

void UR_Plasma::CreateArc(AtomCollection* collection, long index, AtomData* data) const
{
	ParticleBaseChainCreator* creator = ChainCreator->IsParticleBaseChainCreator();
	if (creator == NULL)
	{
		return;
	}
	SubCollectionData* arcData;
	collection->GetModifierData(this, arcData);
	arcData->Index = index;
	arcData->NumBeams = NumBeams;
	if (creator != NULL)
	{
		collection->ParticleChain = creator->CreateChain(JointsPerArc);
		collection->ParticleChain->ScrollSpeed = data->Speed * SpeedV;
		if (collection->ParticleChain == NULL)
		{
			return;
		}
	}
	GPlayer*      player = collection->Manager->GetPlayer();
	unsigned long colour;
	if (player != NULL && player != GGame::g_game->GetNeutralPlayer())
	{
		colour = player->GetPlayerColour();
	}
	else
	{
		colour = 0xffffffff;
	}
	colour &= PLASMA_COLOUR_MASK;
	for (long i = 0; i < JointsPerArc; i++)
	{
		AtomCore* joint = AtomCore::Create();
		collection->InitNewAtom(joint, -1);
		joint->Particle = creator->CreateChainParticle(joint, collection->ParticleChain, i);
		joint->Colour = (joint->GetAlpha() << 24) | colour;
	}
}

void UR_Plasma::UpdateArc(AtomCollection* collection, AtomData* data) const
{
	float t = boundf(0.0f, collection->GetAge() / data->Duration, 1.0f);
	float centred = 2.0f * t - 1.0f;
	collection->Alpha = (uint8_t)(data->Alpha * MaxAlpha * (1.0f - centred * centred) / 255.0f);

	float   length = GetBeamLength(data->Start, data->End);
	LHPoint startTangent = data->StartNormal;
	LHPoint endTangent = data->EndNormal;
	LHPoint random;
	PSysManager::PSysRandR3(&random);
	startTangent += random * RandomTangents;
	PSysManager::PSysRandR3(&random);
	endTangent += random * RandomTangents;
	startTangent *= length * ScaleTangents;
	endTangent *= length * ScaleTangents;
	SimpleSpline<LHPoint> path;
	path.InitParams(data->Start, data->End, startTangent, endTangent);

	SubCollectionData* arcData;
	collection->GetModifierData(this, arcData);
	arcData->Spline.SetSize(NumSplinePoints);
	float step = GetStep(NumSplinePoints);
	for (long i = 0; i < NumSplinePoints; i++)
	{
		float   u = i * step;
		LHPoint point = path.EvalAtT(u);
		if (i != 0 && i != NumSplinePoints - 1 && PlasmaWiggleUsesNoise)
		{
			float taper = GetTaper(u);
			float phase = collection->GetAge() * data->Speed * WiggleSpeed;
			float noiseX = u * WiggleFreq + arcData->Index + phase;
			point.x += Noise::VSNoise1To1(noiseX) * RandomFrac * taper;
			float noiseZ = u * WiggleFreq + phase * BEAM_NOISE_SPEED_Z + arcData->Index;
			point.z += Noise::VSNoise1To1(noiseZ) * RandomFrac * taper;
			float noiseY = u * WiggleFreq + phase * BEAM_NOISE_SPEED_Y + arcData->Index;
			point.y += (Noise::VSNoise1To1(noiseY) + 1.0f) * RandomFrac * taper * BEAM_NOISE_HEIGHT;
		}
		arcData->Spline.SetSP(i, u, point);
	}
	arcData->Spline.Comp();

	float jointStep = GetStep(collection->GetAtoms().GetCount());
	long  index = 0;
	for (GJDoubleLinkList<AtomCore>::Iterator joint(collection->GetAtoms()); !joint.IsFinished(); joint++)
	{
		float   u = index * jointStep;
		LHPoint pos;
		arcData->Spline.EvalAtT(u, &pos);
		joint->SetLocalPos(pos);
		joint->SetScale(GJUtils::Linterp(ForkScaleMin, ForkScaleMax, GetTaper(u)));
		index++;
	}
}
