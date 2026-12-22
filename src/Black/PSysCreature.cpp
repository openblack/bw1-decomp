#include "ParticleConstants.h"
#include "GameTimeConstants.h"
#include "ColourConstants.h"
#include "HalfLifeConstants.h"
#include <chlasm/SoundAction.h> /* For enum SOUND_SPELL_CREATURE_WHISPS */

#include <math.h> /* For cos, fmod, sin, sqrt */

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */

#include "Creature.h"               /* For class Creature */
#include "CreatureReceiveSpell.h"   /* For class CreatureReceiveSpell */
#include "GJUtils.h"                /* For boundf, GJUtils::Linterp */
#include "Game.h"                   /* For min */
#include "MagicCreatureSpellInfo.h" /* For class GMagicCreatureSpellInfo */
#include "PSysAtomCore.h"
#include "PSysManager.h"  /* For class PSysManager */
#include "PSysPCreator.h" /* For class RenderParticleCreatureRef */
#include "PSysRules.h"
#include "ParticleCreator.h" /* For class ParticleCreator */
#include "SpellCreature.h"   /* For class SpellCreature */

#define GENERIC_SPELL_HEIGHT_TAPER_START 0.7f
#define GENERIC_SPELL_ORBIT_SCALE        1.2f

// BW1W120 0093574c BW1M119 inlined
const float GenericSpellFadeInTime = 0.5f;

UR_CreatureSpell::UR_CreatureSpell(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags ^= PSYS_MODIFIER_FLAGS_CREATES_ATOMS;
	SoundCreatureSpell.Action = SOUND_SPELL_CREATURE_WHISPS;
	SoundCreatureSpell.Looping = true;
	SoundCreatureSpell.SoftRelease = true;
}

bool UR_CreatureSpell::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);
	if (data->FirstUpdate == true)
	{
		data->FirstUpdate = false;
		if (collection->Manager->Targets.GetNumObjects() != 0)
		{
			data->Target = dynamic_cast<Creature*>(collection->Manager->Targets.TakeTargetObject());
		}
		if (data->Target.Get() == NULL)
		{
			return false;
		}

		AtomCore* atom = AtomCore::Create();
		collection->InitNewAtom(atom, NextGroups);
		atom->Particle = NEW(60) RenderParticleCreatureRef(data->Target.Get());
		atom->LocalPos = data->Target.Get()->GetCreature3D()->position;
		atom->StartSound(SoundCreatureSpell);
		if (!collection->Manager->IsScriptCasting())
		{
			PSysSoundAction castSound = SoundCreatureSpellCast;
			if (collection->Manager->IsCreatureCasting())
			{
				castSound.Action = SOUND_SPELL_CREATURE_SPELL_CAST_BY_OTHER_CREATURE;
			}
			atom->StartSound(castSound);
		}
		if (collection->Manager->OwnerSpell != NULL)
		{
			SpellCreature* spell = static_cast<Spell*>(collection->Manager->OwnerSpell)->IsSpellCreature();
			if (spell != NULL)
			{
				spell->GetMagicInfo();
			}
		}
	}

	if (data->Target.Get() != NULL)
	{
		data->Target.IsValid();
	}

	if (collection->Manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN))
	{
		for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
		{
			atom->StopAllSounds();
		}
	}
	return true;
}

bool UR_CreatureSpellItch::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	CollectionData* data;
	collection->GetModifierData(this, data);
	if (data->FirstUpdate)
	{
		for (long i = 0; i < NumAtoms; i++)
		{
			AtomCore* atom = AtomCore::Create();
			collection->InitNewAtom(atom, NextGroups);
			atom->Particle = PCreator->CreateParticle(atom);
		}
		data->FirstUpdate = false;
	}

	AtomCore* parentAtom = collection->GetParentAtom();
	if (parentAtom == NULL)
	{
		return false;
	}
	AtomCollection*         parentCollection = parentAtom->Collection;
	const UR_CreatureSpell* spellRule;
	parentCollection->FindModifier(spellRule);
	if (spellRule == NULL)
	{
		return false;
	}
	UR_CreatureSpell::CollectionData* spellData;
	parentCollection->GetModifierData(spellRule, spellData);
	Creature* creature = spellData->Target.Pointer;
	if (creature == NULL)
	{
		return false;
	}
	LH3DCreature* creature3d = creature->GetCreature3D();
	if (creature3d == NULL)
	{
		return false;
	}

	LHPoint bonePos = *creature3d->GetBonePos(creature3d->GrowBone);
	LHPoint mirrorBonePos = *creature3d->GetBonePos(creature3d->GetMirrorBone(creature3d->GrowBone));
	LHPoint centre = (bonePos + mirrorBonePos) * 0.5f;
	LHPoint radius = (bonePos - centre) * 1.5f;
	LHPoint sideways;
	sideways.CrossProduct(LHPoint(0.0f, 1.0f, 0.0f), radius);
	sideways.SetLength(radius.GetNorme());

	for (AtomCore* atom = collection->Atoms.Head(); atom; atom = atom->Next)
	{
		if (collection->GetAge() > PauseBeforeGotoCreature)
		{
			float angle = (float)fmod(collection->GetAge() * OrbitSpeed, TWO_PI);
			atom->LocalPos = centre + radius * cos(angle) + sideways * sin(angle);
		}
		else
		{
			LHPoint pos;
			collection->Manager->GetCurrentGesturePosn(&pos);
			atom->LocalPos = pos;
		}
	}
	return true;
}

bool UR_CreatureSpellFreeze::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	PSysManager*    manager = collection->Manager;
	CollectionData* data;
	collection->GetModifierData(this, data);
	if (data->FirstUpdate)
	{
		data->FirstUpdate = false;
	}

	AtomCore* parentAtom = collection->GetParentAtom();
	if (parentAtom == NULL)
	{
		return false;
	}
	AtomCollection*         parentCollection = parentAtom->Collection;
	const UR_CreatureSpell* spellRule;
	parentCollection->FindModifier(spellRule);
	if (spellRule == NULL)
	{
		return false;
	}
	UR_CreatureSpell::CollectionData* spellData;
	parentCollection->GetModifierData(spellRule, spellData);
	Creature* creature = spellData->Target.Pointer;
	if (creature == NULL)
	{
		return false;
	}
	LH3DCreature* creature3d = creature->GetCreature3D();
	if (creature3d == NULL)
	{
		return false;
	}

	float emitRate = (float)MaxAtoms / DieAge;
	data->EmitTime += PSysManager::TimeStep * emitRate;
	if (!manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN))
	{
		while ((float)data->NumEmitted < data->EmitTime && collection->Atoms.GetCount() < MaxAtoms)
		{
			data->NumEmitted++;
			AtomCore* atom = AtomCore::Create();
			collection->InitNewAtom(atom, NextGroups);
			atom->Particle = PCreator->CreateParticle(atom);
			atom->BaseScale = atom->BaseScale * creature3d->Size1;

			float spread = 0.02f * 15.0f * creature3d->Size1;
			long  bone;
			if (PSysManager::PSysFloatRand(1.0f) < 0.5f)
			{
				bone = creature3d->RightFoot;
			}
			else
			{
				bone = creature3d->GetMirrorBone(creature3d->RightFoot);
			}
			const LHMatrix& boneMatrix = creature3d->GetSafeBuffer()[bone];
			LHPoint         pos(boneMatrix.GetPos().x, boneMatrix.GetPos().y, boneMatrix.GetPos().z);
			LHPoint         offset;
			PSysManager::PSysRandR3(&offset);
			pos += offset * spread;
			collection->GlobalToLocal(&pos);
			atom->LocalPos = pos;

			LHPoint direction;
			PSysManager::PSysRandR3(&direction);
			atom->Velocity = direction * (InitSpeed * creature3d->Size1);
		}
	}

	for (AtomCore* atom = collection->Atoms.Head(); atom != NULL;)
	{
		AtomCore* next = atom->Next;
		float     age = atom->GetAtomAge();
		LHPoint   pos = atom->LocalPos;
		float     altitude = LH3DIsland::GetAltitude(pos);
		if (pos.y - altitude < MinHeight * creature3d->Size1)
		{
			atom->LocalPos = LHPoint(pos.x, altitude + MinHeight * creature3d->Size1, pos.z);
		}
		if (age > DieAge)
		{
			collection->DeleteFromAtomList(atom);
		}
		atom = next;
	}
	return true;
}

bool UR_CreatureSpellCompassion::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	PSysManager*    manager = collection->Manager;
	CollectionData* data;
	collection->GetModifierData(this, data);
	if (data->FirstUpdate)
	{
		data->FirstUpdate = false;
	}

	AtomCore* parentAtom = collection->GetParentAtom();
	if (parentAtom == NULL)
	{
		return false;
	}
	AtomCollection*         parentCollection = parentAtom->Collection;
	const UR_CreatureSpell* spellRule;
	parentCollection->FindModifier(spellRule);
	if (spellRule == NULL)
	{
		return false;
	}
	UR_CreatureSpell::CollectionData* spellData;
	parentCollection->GetModifierData(spellRule, spellData);
	Creature* creature = spellData->Target.Pointer;
	if (creature == NULL)
	{
		return false;
	}
	LH3DCreature* creature3d = creature->GetCreature3D();
	if (creature3d == NULL)
	{
		return false;
	}
	float emitRate = (float)MaxAtoms / DieAge;
	if (emitRate <= 0.0f)
	{
		return false;
	}

	data->EmitTime += PSysManager::TimeStep * emitRate;
	if (!manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN))
	{
		while ((float)data->NumEmitted < data->EmitTime && collection->Atoms.GetCount() < MaxAtoms)
		{
			data->NumEmitted++;
			AtomCore* atom = AtomCore::Create();
			collection->InitNewAtom(atom, NextGroups);
			atom->Particle = PCreator->CreateParticle(atom);
			atom->BaseScale = atom->BaseScale * creature3d->Size1;

			LHPoint pos;
			parentAtom->GetRandomSurfacePos(&pos);
			collection->GlobalToLocal(&pos);
			atom->LocalPos = pos;

			LHPoint direction;
			PSysManager::PSysRandR3(&direction);
			atom->Velocity = direction * (InitSpeed * creature3d->Size1);
		}
	}

	for (AtomCore* atom = collection->Atoms.Head(); atom != NULL;)
	{
		AtomCore* next = atom->Next;
		if (atom->GetAtomAge() > DieAge)
		{
			collection->DeleteFromAtomList(atom);
		}
		atom = next;
	}
	return true;
}

bool UR_CreatureSpellGeneric::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	PSysManager* manager = collection->Manager;
	LHPoint      gesturePos;
	manager->GetCurrentGesturePosn(&gesturePos);
	CollectionData* data;
	collection->GetModifierData(this, data);

	AtomCore* parentAtom = collection->GetParentAtom();
	if (parentAtom == NULL)
	{
		return false;
	}
	AtomCollection*         parentCollection = parentAtom->Collection;
	const UR_CreatureSpell* spellRule;
	parentCollection->FindModifier(spellRule);
	if (spellRule == NULL)
	{
		return false;
	}
	UR_CreatureSpell::CollectionData* spellData;
	parentCollection->GetModifierData(spellRule, spellData);
	Creature* creature = spellData->Target.Pointer;
	if (creature == NULL)
	{
		return false;
	}
	LH3DCreature* creature3d = creature->GetCreature3D();
	if (creature3d == NULL)
	{
		return false;
	}

	SpellCreature* spell = NULL;
	if (manager->OwnerSpell != NULL)
	{
		spell = static_cast<Spell*>(manager->OwnerSpell)->IsSpellCreature();
	}
	if (spell == NULL)
	{
		return false;
	}
	int spellType = spell->GetMagicInfo()->SpellType;
	if (spellType == CREATURE_RECEIVE_SPELL_ANTI_SPELL)
	{
		return false;
	}

	if (data->FirstUpdate)
	{
		data->FirstUpdate = false;
		data->Start = creature3d->position;
		data->End = gesturePos;
	}

	if (collection->GetAge() > DelayBeforeEmit)
	{
		if ((float)NumAtoms > data->EmitTime)
		{
			data->EmitTime += (float)NumAtoms * PSysManager::TimeStep / EmitDuration;
			data->EmitTime = min(data->EmitTime, (float)NumAtoms);
		}
	}
	while ((float)data->NumEmitted < data->EmitTime)
	{
		data->NumEmitted++;
		AtomCore* atom = AtomCore::Create();
		collection->InitNewAtom(atom, NextGroups);
		atom->Particle = PCreator->CreateParticle(atom);
		AtomData* atomData;
		atom->GetModifierData(this, atomData);
		atomData->BaseScale = atom->BaseScale;
		atomData->ThetaSpeed = PSysManager::PSysFloatRand(0.5f, 1.5f) * ThetaSpeed;
		if (PSysManager::PSysFloatRand(1.0f) < 0.5f)
		{
			atomData->ThetaSpeed *= -1.0f;
		}
		atomData->PhiSpeed = PSysManager::PSysFloatRand(0.5f, 1.5f) * PhiSpeed;
	}

	if (spellType == CREATURE_RECEIVE_SPELL_INVISIBLE && !manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN) &&
	    creature3d->DynamicShadow != NULL)
	{
		collection->Alpha =
			(uint8_t)((1.0f - creature->ReceiveSpell->data[CREATURE_RECEIVE_SPELL_INVISIBLE].GetTimeRatio()) *
		              LH3D_COLOR_OPAQUE);
	}

	if (!manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN) && manager->IsCreatureCasting())
	{
		LHPoint startDirection(data->Start.x - data->End.x, 0.0f, data->Start.z - data->End.z);
		LHPoint creatureDirection(creature3d->position.x - gesturePos.x, 0.0f, creature3d->position.z - gesturePos.z);
		startDirection *= InverseSquareRoot(startDirection.x * startDirection.x + startDirection.z * startDirection.z);
		creatureDirection *=
			InverseSquareRoot(creatureDirection.x * creatureDirection.x + creatureDirection.z * creatureDirection.z);
		float dot = creatureDirection * startDirection;
		if (dot < cos(spell->GetMaxDirnChangeWhenCtrCasting()))
		{
			spell->CloseDown();
		}
	}

	LH3DIsland::GetAltitude(creature->Pos);
	creature->Get2DRadius();
	creature->GetHeight();

	LHMatrix* bones = creature3d->GetSafeBuffer();
	LHPoint   minPos;
	LHPoint   maxPos;
	for (int i = 0; i < creature3d->NumBoneMatrices; i++)
	{
		LHPoint bonePos = bones[i].GetPos();
		if (i == 0)
		{
			minPos = bonePos;
			maxPos = bonePos;
		}
		else
		{
			if (bonePos.x < minPos.x)
			{
				minPos.x = bonePos.x;
			}
			if (bonePos.y < minPos.y)
			{
				minPos.y = bonePos.y;
			}
			if (bonePos.z < minPos.z)
			{
				minPos.z = bonePos.z;
			}
			if (bonePos.x > maxPos.x)
			{
				maxPos.x = bonePos.x;
			}
			if (bonePos.y > maxPos.y)
			{
				maxPos.y = bonePos.y;
			}
			if (bonePos.z > maxPos.z)
			{
				maxPos.z = bonePos.z;
			}
		}
	}

	LHPoint centre((maxPos.x + minPos.x) * 0.5f, (maxPos.y + minPos.y) * 0.5f, (maxPos.z + minPos.z) * 0.5f);
	centre.y = minPos.y;
	float sizeX = maxPos.x - minPos.x;
	float height = maxPos.y - minPos.y;
	float sizeZ = maxPos.z - minPos.z;
	float radius = (float)sqrt(sizeZ * sizeZ + sizeX * sizeX) * 0.5f;

	AtomCore* next;
	for (AtomCore* atom = collection->Atoms.Head(); atom != NULL; atom = next)
	{
		next = atom->Next;
		float     atomAge = atom->GetAtomAge();
		AtomData* atomData;
		atom->GetModifierData(this, atomData);

		atomData->Theta = (float)fmod(PSysManager::TimeStep * atomData->ThetaSpeed + atomData->Theta, TWO_PI);
		atomData->Phi = (float)fmod(PSysManager::TimeStep * atomData->PhiSpeed + atomData->Phi, TWO_PI);
		float heightFraction = ((float)cos(atomData->Phi) + 1.0f) * 0.5f;
		float taper;
		if (heightFraction < GENERIC_SPELL_HEIGHT_TAPER_START)
		{
			taper = 1.0f;
		}
		else
		{
			float edge =
				(heightFraction - GENERIC_SPELL_HEIGHT_TAPER_START) / (1.0f - GENERIC_SPELL_HEIGHT_TAPER_START);
			taper = 1.0f - edge * edge * TaperFrac;
		}

		LHPoint orbit(centre);
		LHPoint offset((float)cos(atomData->Theta) * taper * radius * GENERIC_SPELL_ORBIT_SCALE,
		               heightFraction * height * GENERIC_SPELL_ORBIT_SCALE,
		               (float)sin(atomData->Theta) * taper * radius * GENERIC_SPELL_ORBIT_SCALE);
		orbit += offset;

		float   phase = atomAge * OscillationAgeScale;
		LHPoint wobble((float)sin(phase * 1.3f) + (float)sin(phase),
		               (float)sin(phase * 1.13f) + (float)sin(phase * 0.53f),
		               (float)sin(phase * 0.9f) + (float)sin(phase * 2.72f));
		wobble *= OscillationAmplitude;
		orbit += wobble * radius;

		LHPoint pos;
		GJUtils::Linterp(gesturePos, orbit, boundf(0.0f, atom->GetAtomAge() / PositionBlendDuration, 1.0f), &pos);
		atom->LocalPos = pos;
		atom->BaseScale = atomData->BaseScale * creature3d->Size1;

		atom->SetAlpha(
			(uint8_t)GJUtils::Linterp(20.0f, 50.0f, boundf(0.0f, atom->GetAtomAge() / GenericSpellFadeInTime, 1.0f)));
	}
	return true;
}
