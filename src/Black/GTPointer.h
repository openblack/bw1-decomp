#ifndef BW1_DECOMP_GT_POINTER_INCLUDED_H
#define BW1_DECOMP_GT_POINTER_INCLUDED_H

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

class GameThing;

// Non-owning pointer with a cached validation turn; member names reconstructed.
template <typename T> class GTPointer
{
public:
	uint32_t GameTurnValidated; /* 0x0 */
	T*       Pointer;           /* 0x4 */

	// Deliberately leaves the turn uninitialized (BW1M119 01305cc0 for GameThing).
	GTPointer() : Pointer(0) {}
	// BW1W120 inlined BW1M119 inlined
	GTPointer(T* pointer) : Pointer(pointer)
	{
		if (Pointer)
		{
			SetGameTurnValidated();
		}
	}
	// BW1W120 00693b90 BW1M119 0130d270
	GTPointer operator=(T* pointer)
	{
		Set(pointer);
		return *this;
	}
	// BW1W120 00677110 BW1M119 01422fd0
	void Set(T* pointer)
	{
		Pointer = pointer;
		if (Pointer)
		{
			SetGameTurnValidated();
		}
	}
	// BW1W120 inlined BW1M119 01407c20
	void SetGameTurnValidated();
	// BW1W120 inlined BW1M119 01022c70
	void ValidateGameTurn(unsigned char max_age) const {}
	// BW1W120 inlined BW1M119 inlined
	T* operator->() const { return Pointer; }
	// BW1W120 inlined BW1M119 inlined
	bool IsValid()
	{
		if (Pointer == NULL)
		{
			return false;
		}
		ValidateGameTurn(1);
		if (Pointer->IsAvailable() == true)
		{
			SetGameTurnValidated();
			return true;
		}
		Pointer = NULL;
		return false;
	}
	// BW1W120 inlined BW1M119 inlined
	T* Get() const
	{
		if (Pointer == NULL)
		{
			return NULL;
		}
		ValidateGameTurn(0);
		return Pointer;
	}
};

static_assert(sizeof(GTPointer<GameThing>) == 8, "GTPointer size is incorrect");
static_assert(offsetof(GTPointer<GameThing>, Pointer) == 4, "GTPointer pointer offset is incorrect");

#endif /* BW1_DECOMP_GT_POINTER_INCLUDED_H */
