#include "CellSize.h"          /* For CellSize */
#include "ParticleConstants.h" /* For ParticleZeroPoint */
#include "PSysModifiers.h"     /* For class BaseCollectionModifierData */
#include "PSysAtomCore.h"      /* For class AtomCollection, class AtomCore */
#include "PSysBaseModifiers.h"
#include "PSysEvents.h" /* For class TEventCondition */

float FloatProvider::GetValueForCollection(AtomCollection* collection)
{
	return Value;
}

AtomCollectionModifier::AtomCollectionModifier(PersistentOwner* owner) : Persistent(owner), Group(-1)
{
	Condition = NULL;
	ReferenceCount = 0;
	RemoveOnCloseDown = false;
	Flags = PSYS_MODIFIER_FLAGS_ATOM_COLLECTION_MODIFIER;
}

bool AtomCollectionModifier::PossiblyModifyAtomCollection(AtomCollection* collection) const
{
	if (Condition != NULL && !Condition->ConditionAlwaysTrueForCollection() &&
	    Condition->ConditionTrueForCollection(collection) == Condition->InvertResponse)
	{
		return true;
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

void AtomCollectionModifier::ModifyAtomCore(AtomCore* core) const {}
