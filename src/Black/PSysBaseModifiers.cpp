#include "GameTimeConstants.h"
#include "PSysModifiers.h" /* For class BaseCollectionModifierData */
#include "PSysAtomCore.h"  /* For class AtomCollection, class AtomCore */
#include "PSysBaseModifiers.h"
#include "PSysEvents.h" /* For class TEventCondition */

AtomCollectionModifier::AtomCollectionModifier(PersistentOwner* owner) : Persistent(owner)
{
	Condition = NULL;
	ReferenceCount = 0;
	RemoveOnCloseDown = false;
	Group = -1;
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
