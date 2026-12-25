#ifndef BW1_DECOMP_LH_HEAP2_INCLUDED_H
#define BW1_DECOMP_LH_HEAP2_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint16_t, uint32_t */
#include <string.h> /* For memset */

#include <map>

#include <re_common.h> /* For bool32_t */

// Forward declares
class Heap;

template <class T> class LHListNode2
{
public:
	// BW1W120 inlined BW1M119 01138900 (LHCombined Release)
	LHListNode2(const LHListNode2& other) : Ptr(other.Ptr) {}
	// BW1W120 inlined BW1M119 0113a940 (LHCombined Release)
	T* Get() const { return Ptr; }
	// BW1W120 inlined BW1M119 0113b270 (LHCombined Release)
	LHListNode2 operator=(T* ptr)
	{
		Ptr = ptr;
		return *this;
	}

private:
	T* Ptr; /* 0x0 */
};

struct FreeList
{
	uint32_t              Size; /* 0x0 */
	LHListNode2<FreeList> Next; /* 0x4 */
	LHListNode2<FreeList> Prev; /* 0x8 */

	// Non-virtual methods

	// BW1W120 007e1620 BW1M119 0113a700 (LHCombined Release)
	void Init(unsigned long size);
	// BW1W120 007e1630 BW1M119 0113a690 (LHCombined Release)
	bool32_t ExtendSizeIfAddressNextTo(const uint8_t* addr, unsigned long size);
	// BW1W120 007e1660 BW1M119 0113a640 (LHCombined Release)
	void* UseMemory(unsigned long size);
};
static_assert(sizeof(FreeList) == 0xc, "Data type is of wrong size");

struct LHPoolBlock
{
	LHPoolBlock* Next;      /* 0x0 */
	int          UsedCount; /* 0x4 */
};

enum LH_POOL_RELEASE
{
	LH_POOL_RELEASE_NOT_IN_POOL = 0,
	LH_POOL_RELEASE_DONE = 1,
	LH_POOL_RELEASE_POOL_EMPTY = 2,
};

struct LHPool
{
	LHPool*      Next;     /* 0x0 */
	LHPoolBlock* FreeHead; /* 0x4 */
#ifdef VERSION_BW1WCI
	uint32_t Size; /* 0x8 */
#endif

	// Static methods

	// BW1W120 007e1f70 BW1M119 0103fc70 (LHCombined Release)
	static void* AllocateFromPool(LHPool*& slot, int block_size, Heap* heap);
	// BW1W120 007e2010 BW1M119 01138250 (LHCombined Release)
	static void ReleaseFromPool(LHPool*& slot, void* ptr, int block_size, Heap* heap);
	// BW1W120 007e2170 BW1M119 01138010 (LHCombined Release)
	static int GetCapacity(int block_size);

	// Non-virtual methods

	// BW1W120 inlined BW1M119 011383c0 (LHCombined Release)
	int GetSize(int block_size) { return block_size * GetCapacity(block_size); }
	// BW1W120 inlined BW1M119 inlined
	void* Pop()
	{
		LHPoolBlock* block = FreeHead;
		FreeHead = block->Next;
		return block;
	}
	// BW1W120 inlined BW1M119 inlined
	LH_POOL_RELEASE Release(void* ptr, int block_size)
	{
		int offset = (char*)ptr - (char*)this - sizeof(LHPool);
		if (offset >= 0 && offset < GetSize(block_size))
		{
			LHPoolBlock* block = (LHPoolBlock*)ptr;
			if (FreeHead)
			{
				block->Next = FreeHead;
				block->UsedCount = FreeHead->UsedCount;
				FreeHead = block;
			}
			else
			{
				FreeHead = block;
				block->Next = NULL;
				block->UsedCount = GetCapacity(block_size);
			}
			return --FreeHead->UsedCount ? LH_POOL_RELEASE_DONE : LH_POOL_RELEASE_POOL_EMPTY;
		}
		return LH_POOL_RELEASE_NOT_IN_POOL;
	}
};
#ifdef VERSION_BW1WCI
static_assert(sizeof(LHPool) == 0xc, "Data type is of wrong size");
#else
static_assert(sizeof(LHPool) == 0x8, "Data type is of wrong size");
#endif

struct HeapKey
{
	uint32_t UniqueId; /* 0x0 */
};

struct HeapTestBlock
{
	int16_t DataSize;     /* 0x0 */
	int16_t CheckSum;     /* 0x2 */
	int32_t NextCheckSum; /* 0x4 */
};

struct timcheck
{
	uint16_t       Size;  /* 0x0 */
	HeapTestBlock* Block; /* 0x4 */
};

template <class T> class LHListHead2
{
public:
	// BW1W120 inlined BW1M119 0113b9e0 (LHCombined Release)
	LHListHead2() { Clear(); }
	// BW1W120 inlined BW1M119 0113b740 (LHCombined Release)
	~LHListHead2() {}

	// BW1W120 inlined BW1M119 0113a900 (LHCombined Release)
	T* Get() const { return Head; }
	// BW1W120 inlined BW1M119 inlined
	T* GetNext(T* node) const { return node ? node->Next.Get() : Get(); }
	// BW1W120 inlined BW1M119 0113ba50 (LHCombined Release)
	void Set(T* node) { Head = node; }
	// BW1W120 inlined BW1M119 01138c10 (LHCombined Release)
	void Clear()
	{
		Set(NULL);
		Count = 0;
	}
	// BW1W120 inlined BW1M119 0113aa00 (LHCombined Release)
	uint32_t GetCount() const { return Count; }
	// BW1W120 inlined BW1M119 inlined
	void RemoveAll()
	{
		T* element = Get();
		while (element != NULL)
		{
			T* next = element->Next.Get();
			element->Next = NULL;
			element->Prev = NULL;
			element = next;
		}
		Clear();
	}

	T*       Head;  /* 0x0 */
	uint32_t Count; /* 0x4 */
};

template <class T> class LHListTail2 : public LHListHead2<T>
{
public:
	// BW1W120 inlined BW1M119 inlined
	LHListTail2() : Tail(NULL) {}
	// BW1W120 inlined BW1M119 inlined
	void AddToTail(T* node)
	{
		if (Tail)
		{
			Tail->Next = node;
			node->Prev = Tail;
			node->Next = NULL;
		}
		else
		{
			Head = node;
		}
		Tail = node;
		++Count;
	}
	// BW1W120 inlined BW1M119 inlined
	void Remove(T* node)
	{
		if (Head == node)
		{
			Head = node->Next.Get();
		}
		else
		{
			node->Prev.Get()->Next = node->Next.Get();
		}
		if (Tail == node)
		{
			Tail = node->Prev.Get();
		}
		else
		{
			node->Next.Get()->Prev = node->Prev.Get();
		}
		--Count;
		node->Next = NULL;
		node->Prev = NULL;
	}
	// BW1W120 inlined BW1M119 inlined
	void Clear()
	{
		LHListHead2<T>::Clear();
		Tail = NULL;
	}

	T* Tail; /* 0x8 */
};

class Heap
{
public:
	LHListTail2<FreeList> FreeNodes;       /* 0x4 */
	uint8_t*              MemoryPool;      /* 0x10 */
	uint32_t              Size;            /* 0x14 */
	int                   Allocates;       /* 0x18 */
	int                   Deallocates;     /* 0x1c */
	FreeList*             InitialFreeNode; /* 0x20 */
	uint32_t              KeyCount;        /* 0x24 */
	int                   field_0x28;      /* 0x28 */

	// Constructors

	// BW1W120 inlined BW1M119 013e82f0
	Heap() {}
	// BW1W120 007e0fa0 BW1M119 0113b8c0 (LHCombined Release)
	Heap(uint8_t* base, unsigned long size, unsigned long key_count);
	// BW1W120 007e10a0 BW1M119 0113b640 (LHCombined Release)
	~Heap();

	// Static methods

	// BW1W120 007e10e0 BW1M119 0113b580 (LHCombined Release)
	static Heap* Create(unsigned long size, unsigned long key_count);

	// Virtual methods

	// BW1W120 007e1020 BW1M119 0113b7c0 (LHCombined Release)
	virtual void SetToZero();
	// BW1W120 00643400 BW1M119 01376ba0
	virtual unsigned long GetActualMemoryRequired(unsigned long size) const { return size; }

	// Non-virtual methods

	// BW1W120 007e1160 BW1M119 0113b4b0 (LHCombined Release)
	void* New(unsigned long size);
	// BW1W120 007e11d0 BW1M119 0113b440 (LHCombined Release)
	void* NewArray(unsigned long size);
	// BW1W120 007e1200 BW1M119 0113b3e0 (LHCombined Release)
	void Delete(void* ptr, unsigned long size);
	// BW1W120 007e1220 BW1M119 0113b390 (LHCombined Release)
	void DeleteArray(void* ptr);
	// BW1W120 007e1240 BW1M119 0113b2c0 (LHCombined Release)
	FreeList* NewFreeList(const uint8_t* addr, unsigned long size);
	// BW1W120 007e12a0 BW1M119 0113b140 (LHCombined Release)
	void DeleteFreeList(FreeList* node);
	// BW1W120 007e12f0 BW1M119 0113b070 (LHCombined Release)
	FreeList* FindFreeInFreeList(unsigned long size) const;
	// BW1W120 007e1330 BW1M119 0113afa0 (LHCombined Release)
	bool32_t ExtendFreeList(uint8_t* addr, unsigned long size);
	// BW1W120 007e1380 BW1M119 01023bb0 (LHCombined Release)
	bool32_t IsAddressInMemoryPool(const void* addr) const;
	// BW1W120 007e13b0 BW1M119 010008c0 (LHCombined Release)
	int GetOffsetFromAddress(const void* addr) const;
	// BW1W120 007e13c0 BW1M119 0113ac50 (LHCombined Release)
	void Defragment();
	// BW1W120 007e1420 BW1M119 0113abb0 (LHCombined Release)
	unsigned long GetFreeMemory() const;
	// BW1W120 007e1440 BW1M119 0113ab50 (LHCombined Release)
	unsigned long GetMemoryUsed() const;
	// BW1W120 007e1450 BW1M119 01023c20 (LHCombined Release)
	void* GetAddressFromOffset(unsigned long offset) const;
	// BW1W120 007e1460 BW1M119 0113a980 (LHCombined Release)
	float GetDesireToDefragment() const;
	// BW1W120 007e1480 BW1M119 0113a850 (LHCombined Release)
	unsigned long GetLargestMemoryFragment() const;
	// BW1W120 007e14b0 BW1M119 0113a790 (LHCombined Release)
	char* GetDebugText(char* buf) const;
	// BW1W120 007e1500 BW1M119 null
	Heap& operator=(const Heap& other);
	// BW1W120 inlined BW1M119 inlined
	int GetNumberOfNews() const { return Allocates; }
	// BW1W120 inlined BW1M119 inlined
	int GetNumberOfDeletes() const { return Deallocates; }
};
static_assert(sizeof(Heap) == 0x2c, "Data type is of wrong size");

#define HEAP_POOL_COUNT        32
#define HEAP_POOL_SIZE_STEP    8
#define HEAP_POOL_MAX_SIZE     (HEAP_POOL_COUNT * HEAP_POOL_SIZE_STEP)
#define HEAP_POOL_MAP_MAX_SIZE HEAP_POOL_MAX_SIZE

class HeapWithPools : public Heap
{
public:
	std::map<int, LHPool*> PoolMap;                /* 0x2c */
	LHPool*                Pools[HEAP_POOL_COUNT]; /* 0x3c */

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	HeapWithPools() { memset(Pools, 0, sizeof(Pools)); }
	// BW1W120 inlined BW1M119 inlined
	HeapWithPools(uint8_t* base, unsigned long size, unsigned long key_count) : Heap(base, size, key_count)
	{
		memset(Pools, 0, sizeof(Pools));
	}

	// Non-virtual methods

	// BW1W120 007e20d0 BW1M119 0103fdd0 (LHCombined Release)
	void* New(unsigned long size);
	// BW1W120 007e2110 BW1M119 011380e0 (LHCombined Release)
	void Delete(void* ptr, unsigned long size);
};
static_assert(sizeof(HeapWithPools) == 0xbc, "Data type is of wrong size");

class UniqueKeyHeap : public HeapWithPools
{
public:
	uint32_t NextUniqueId; /* 0xbc */

	// Constructors

	// BW1W120 inlined BW1M119 013e8210
	UniqueKeyHeap() {}
	// BW1W120 007e1670 BW1M119 01139ed0 (LHCombined Release)
	UniqueKeyHeap(uint8_t* base, unsigned long size, unsigned long key_count);

	// Static methods

	// BW1W120 007e17a0 BW1M119 01139d90 (LHCombined Release)
	static UniqueKeyHeap* Create(unsigned long size, unsigned long key_count);

	// Virtual methods

	// BW1W120 007e1780 BW1M119 01139e60 (LHCombined Release)
	virtual void SetToZero();
	// BW1W120 00643410 BW1M119 01590030
	virtual unsigned long GetActualMemoryRequired(unsigned long size) const { return size + sizeof(HeapKey); }

	// Non-virtual methods

	// BW1W120 007e15f0 BW1M119 null
	UniqueKeyHeap& operator=(const UniqueKeyHeap& other);
	// BW1W120 007e1830 BW1M119 0103fea0 (LHCombined Release)
	void* New(unsigned long size);
	// BW1W120 007e1860 BW1M119 01139cc0 (LHCombined Release)
	void* NewArray(unsigned long size);
	// BW1W120 007e1890 BW1M119 01139c20 (LHCombined Release)
	void Delete(void* ptr, unsigned long size);
	// BW1W120 007e18d0 BW1M119 01139b90 (LHCombined Release)
	void DeleteArray(void* ptr);
	// BW1W120 007e1900 BW1M119 0103ff20 (LHCombined Release)
	void* UseUniqueId(void* block);
	// BW1W120 007e1920 BW1M119 01139920 (LHCombined Release)
	char* GetDebugText(char* buf) const;
	// BW1W120 007e1960 BW1M119 01023b00 (LHCombined Release)
	bool32_t CheckKeyIsValid(const HeapKey* key) const;
	// BW1W120 007e19a0 BW1M119 0101e970 (LHCombined Release)
	int GetUniqueIdFromAddress(void* addr) const;
	// BW1W120 007e19b0 BW1M119 01023a70 (LHCombined Release)
	int GetUniqueIdFromAddressNoCheck(void* addr) const;
	// BW1W120 007e19e0 BW1M119 01139200 (LHCombined Release)
	HeapKey* GetKeyFromAddress(void* addr) const;
	// BW1W120 007e19f0 BW1M119 010239f0 (LHCombined Release)
	bool32_t IsUniqueIdAtAddressTheSame(void* addr, unsigned long id) const;
	// BW1W120 007e1a10 BW1M119 01139090 (LHCombined Release)
	char* GetDebugTextAtAddress(void* addr, char* buf) const;
	// BW1W120 007e1a50 BW1M119 01138fa0 (LHCombined Release)
	void Check(timcheck* rec);
	// BW1W120 007e1a80 BW1M119 01138e10 (LHCombined Release)
	void Alloc(timcheck* rec);
	// BW1W120 007e1b20 BW1M119 01138c60 (LHCombined Release)
	void Test();
};
static_assert(sizeof(UniqueKeyHeap) == 0xc0, "Data type is of wrong size");

class HeapStore : public UniqueKeyHeap
{
public:
	UniqueKeyHeap* LiveHeap;          /* 0xc0 */
	uint32_t       FirstFreeNodeSize; /* 0xc4 */

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	HeapStore() { Init(NULL); }

	// Non-virtual methods

	// BW1W120 007e1bc0 BW1M119 01138b90 (LHCombined Release)
	void Init(UniqueKeyHeap* heap);
	// BW1W120 007e1be0 BW1M119 01138960 (LHCombined Release)
	void Store();
	// BW1W120 007e1df0 BW1M119 011386c0 (LHCombined Release)
	void Restore();
};
static_assert(sizeof(HeapStore) == 0xc8, "Data type is of wrong size");

#endif /* BW1_DECOMP_LH_HEAP2_INCLUDED_H */
