#include "PowerSpin.h"

// TODO: Original BSS is currently included in the preceding Pot split.
PowerSpinRunner* PowerSpinRunner::First;

PowerSpinRunner::PowerSpinRunner()
{
	Next = First;
	First = this;
}

PowerSpinRunner::~PowerSpinRunner()
{
	if (First == this)
	{
		First = Next;
		return;
	}
	for (PowerSpinRunner* runner = First; runner != NULL && runner->Next != NULL; runner = runner->Next)
	{
		if (runner->Next == this)
		{
			runner->Next = Next;
			return;
		}
	}
}
