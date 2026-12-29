#include <Lionhead/LHLib/ver5.0/LHHeap2.h>

#include <stdio.h>   /* For sprintf */
#include <stdlib.h>  /* For rand */
#include <string.h>  /* For memset, memcpy, strlen */
#include <windows.h> /* For HeapAlloc, HeapCreate, HeapFree */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#define HEAP_FREE_MEMORY_FILL           0xff
#define HEAP_DEFRAGMENT_FREE_LIST_COUNT 10.0f
#define HEAP_TEST_RECORD_COUNT          1000
#define HEAP_TEST_HEADER_SIZE           (2 * sizeof(int16_t) + sizeof(int32_t))
#define HEAP_TEST_MAX_DATA_SIZE         1000
#define HEAP_TEST_FAILED_RESET_COUNT    10000
#define LH_POOL_MEMORY_SIZE             0x2000

#ifdef VERSION_BW1WCI
#define LH_POOL_MIN_MEMORY_SIZE 0x1000
#define LH_POOL_MEMORY_SIZE_16  0x50000
#define LH_POOL_MEMORY_SIZE_112 0x24000
#define LH_POOL_MEMORY_SIZE_128 0x14000

#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 5)
#endif

// BW1W120 00c34098 BW1M119 011da730 (LHCombined Release)
bool DoNotUsePools = true;

Heap::Heap(uint8_t* base, unsigned long size, unsigned long key_count)
{
	MemoryPool = base;
	Size = size;
	KeyCount = key_count;
	SetToZero();
}

void Heap::SetToZero()
{
	memset(MemoryPool, 0, Size);
	FreeNodes.Clear();
	Deallocates = 0;
	InitialFreeNode = (FreeList*)MemoryPool;
	InitialFreeNode->Init(Size);
	FreeNodes.AddToTail(InitialFreeNode);
	Allocates = 1;
}

Heap::~Heap()
{
	FreeNodes.RemoveAll();
	if (MemoryPool)
	{
		delete MemoryPool;
	}
}

Heap* Heap::Create(unsigned long size, unsigned long key_count)
{
	uint8_t* pool = NEW(62) uint8_t[size];
	if (!pool)
	{
		return NULL;
	}
	Heap* heap = NEW(66) Heap(pool, size, key_count);
	if (!heap)
	{
		delete pool;
		return NULL;
	}
	return heap;
}

void* Heap::New(unsigned long size)
{
	FreeList* node = FindFreeInFreeList(size);
	if (!node)
	{
		Defragment();
		node = FindFreeInFreeList(size);
	}
	if (node)
	{
		void* result;
		if (node->Size == size)
		{
			DeleteFreeList(node);
			result = node;
		}
		else
		{
			result = node->UseMemory(size);
		}
		++Allocates;
		return result;
	}
	return NULL;
}

void* Heap::NewArray(unsigned long size)
{
	uint32_t* block = (uint32_t*)New(size + sizeof(uint32_t));
	if (block)
	{
		*block = size + sizeof(uint32_t);
		return block + 1;
	}
	return NULL;
}

void Heap::Delete(void* ptr, unsigned long size)
{
	++Deallocates;
	NewFreeList((uint8_t*)ptr, size);
}

void Heap::DeleteArray(void* ptr)
{
	uint32_t* block = (uint32_t*)ptr - 1;
	Delete(block, *block);
}

FreeList* Heap::NewFreeList(const uint8_t* addr, unsigned long size)
{
	++Allocates;
	FreeList* node = (FreeList*)addr;
	node->Init(size);
	FreeNodes.AddToTail(node);
	return node;
}

void Heap::DeleteFreeList(FreeList* node)
{
	FreeNodes.Remove(node);
	--Deallocates;
}

FreeList* Heap::FindFreeInFreeList(unsigned long size) const
{
	FreeList* node = NULL;
	while ((node = FreeNodes.GetNext(node)) != NULL)
	{
		if (node->Size >= size + sizeof(FreeList) || node->Size == size)
		{
			return node;
		}
	}
	return NULL;
}

bool32_t Heap::ExtendFreeList(uint8_t* addr, unsigned long size)
{
	FreeList* node = NULL;
	while ((node = FreeNodes.GetNext(node)) != NULL)
	{
		if (node->ExtendSizeIfAddressNextTo(addr, size))
		{
			return true;
		}
	}
	return false;
}

bool32_t Heap::IsAddressInMemoryPool(const void* addr) const
{
	return addr >= MemoryPool && addr < &MemoryPool[Size - sizeof(uint32_t)];
}

int Heap::GetOffsetFromAddress(const void* addr) const
{
	return (uint8_t*)addr - MemoryPool;
}

void Heap::Defragment()
{
	for (FreeList* node = FreeNodes.Get(); node != NULL;)
	{
		FreeList* next = node->Next.Get();
		uint32_t  size = node->Size;
		for (FreeList* other = FreeNodes.Get(); other != NULL; other = other->Next.Get())
		{
			if (other != node && other->ExtendSizeIfAddressNextTo((const uint8_t*)node, size))
			{
				DeleteFreeList(node);
				break;
			}
		}
		node = next;
	}
}

unsigned long Heap::GetFreeMemory() const
{
	uint32_t  total = 0;
	FreeList* node = NULL;
	while ((node = FreeNodes.GetNext(node)) != NULL)
	{
		total += node->Size;
	}
	return total;
}

unsigned long Heap::GetMemoryUsed() const
{
	uint32_t size = Size;
	return size - GetFreeMemory();
}

void* Heap::GetAddressFromOffset(unsigned long offset) const
{
	return &MemoryPool[offset];
}

float Heap::GetDesireToDefragment() const
{
	return FreeNodes.GetCount() / HEAP_DEFRAGMENT_FREE_LIST_COUNT;
}

unsigned long Heap::GetLargestMemoryFragment() const
{
	FreeList* node = NULL;
	uint32_t  largest = 0;
	while ((node = FreeNodes.GetNext(node)) != NULL)
	{
		largest = max(node->Size, largest);
	}
	return largest;
}

char* Heap::GetDebugText(char* buf) const
{
	sprintf(buf,
	        "\nMemoryPool: %p, Size: %d FreeMemory: %d MemoryUsed: %d FreeListCount: %d\n"
	        "Allocates: %d Dealocates: %d Largest: %d\n",
	        MemoryPool, Size, GetFreeMemory(), GetMemoryUsed(), FreeNodes.GetCount(), GetNumberOfNews(),
	        GetNumberOfDeletes(), GetLargestMemoryFragment());
	return buf;
}

Heap& Heap::operator=(const Heap& other)
{
	FreeList* lowest = other.FreeNodes.Get();
	uint32_t  size = lowest->Size;
	for (FreeList* node = other.FreeNodes.Get(); node != NULL; node = node->Next.Get())
	{
		if (lowest > node)
		{
			size = node->Size;
			lowest = node;
		}
	}
	if (lowest == (FreeList*)other.MemoryPool)
	{
		*(FreeList*)MemoryPool = *(FreeList*)other.MemoryPool;
		memset(MemoryPool + sizeof(FreeList), size - sizeof(FreeList), HEAP_FREE_MEMORY_FILL);
		memcpy(MemoryPool + size, other.MemoryPool + size, Size - size);
	}
	else
	{
		memcpy(MemoryPool, other.MemoryPool, Size);
	}
	Size = other.Size;
	Allocates = other.Allocates;
	Deallocates = other.Deallocates;
	InitialFreeNode = other.InitialFreeNode;
	KeyCount = other.KeyCount;
	field_0x28 = other.field_0x28;
	FreeNodes = other.FreeNodes;
	return *this;
}

UniqueKeyHeap& UniqueKeyHeap::operator=(const UniqueKeyHeap& other)
{
	Heap::operator=(other);
	NextUniqueId = other.NextUniqueId;
	return *this;
}

void FreeList::Init(unsigned long size)
{
	Size = size;
}

bool32_t FreeList::ExtendSizeIfAddressNextTo(const uint8_t* addr, unsigned long size)
{
	if (addr == (uint8_t*)this + Size)
	{
		Size += size;
		return true;
	}
	return false;
}

void* FreeList::UseMemory(unsigned long size)
{
	void* result = (uint8_t*)this + Size - size;
	Size -= size;
	return result;
}

UniqueKeyHeap::UniqueKeyHeap(uint8_t* base, unsigned long size, unsigned long key_count)
	: HeapWithPools(base, size, key_count)
{
	NextUniqueId = 1;
}

void UniqueKeyHeap::SetToZero()
{
	Heap::SetToZero();
	NextUniqueId = 1;
}

UniqueKeyHeap* UniqueKeyHeap::Create(unsigned long size, unsigned long key_count)
{
	uint8_t* pool = NEW(437) uint8_t[size];
	if (!pool)
	{
		return NULL;
	}
	UniqueKeyHeap* heap = NEW(441) UniqueKeyHeap(pool, size, key_count);
	if (!heap)
	{
		delete pool;
		return NULL;
	}
	return heap;
}

void* UniqueKeyHeap::New(unsigned long size)
{
	void* block = HeapWithPools::New(size + sizeof(HeapKey));
	if (block)
	{
		return UseUniqueId(block);
	}
	return NULL;
}

void* UniqueKeyHeap::NewArray(unsigned long size)
{
	void* block = Heap::NewArray(size + sizeof(HeapKey));
	if (block)
	{
		return UseUniqueId(block);
	}
	return NULL;
}

void UniqueKeyHeap::Delete(void* ptr, unsigned long size)
{
	HeapKey* key = GetKeyFromAddress(ptr);
	if (CheckKeyIsValid(key))
	{
		key->UniqueId = 0;
		HeapWithPools::Delete(key, size + sizeof(HeapKey));
	}
}

void UniqueKeyHeap::DeleteArray(void* ptr)
{
	HeapKey* key = GetKeyFromAddress(ptr);
	if (CheckKeyIsValid(key))
	{
		key->UniqueId = 0;
		Heap::DeleteArray(key);
	}
}

void* UniqueKeyHeap::UseUniqueId(void* block)
{
	HeapKey* key = (HeapKey*)block;
	uint32_t id = NextUniqueId++;
	key->UniqueId = id;
	return key + 1;
}

char* UniqueKeyHeap::GetDebugText(char* buf) const
{
	Heap::GetDebugText(buf);
	sprintf(&buf[strlen(buf)], "UniqueKey: %d\n", NextUniqueId);
	return buf;
}

bool32_t UniqueKeyHeap::CheckKeyIsValid(const HeapKey* key) const
{
	if (!IsAddressInMemoryPool(key))
	{
		return false;
	}
	if (key->UniqueId == 0)
	{
		return false;
	}
	return key->UniqueId < NextUniqueId;
}

int UniqueKeyHeap::GetUniqueIdFromAddress(void* addr) const
{
	return GetUniqueIdFromAddressNoCheck(addr);
}

int UniqueKeyHeap::GetUniqueIdFromAddressNoCheck(void* addr) const
{
	HeapKey* key = GetKeyFromAddress(addr);
	if (CheckKeyIsValid(key))
	{
		return key->UniqueId;
	}
	return 0;
}

HeapKey* UniqueKeyHeap::GetKeyFromAddress(void* addr) const
{
	return (HeapKey*)addr - 1;
}

bool32_t UniqueKeyHeap::IsUniqueIdAtAddressTheSame(void* addr, unsigned long id) const
{
	return GetUniqueIdFromAddressNoCheck(addr) == id;
}

char* UniqueKeyHeap::GetDebugTextAtAddress(void* addr, char* buf) const
{
	int offset = GetOffsetFromAddress(addr);
	sprintf(buf, "%p: [key=%d, offset=%d, off->addr=%d]\n", addr, GetKeyFromAddress(addr), offset,
	        GetAddressFromOffset(offset));
	return buf;
}

// BW1W120 00e905fc BW1M119 0136916c (LHCombined Release)
int failed = 0;
// BW1W120 00e90600 BW1M119 01369170 (LHCombined Release)
HANDLE mmm_heap = NULL;

void UniqueKeyHeap::Check(timcheck* rec)
{
	uint8_t* buffer = rec->Buffer;
	int16_t  dataSize;
	int16_t  checkSum;
	int32_t  nextCheckSum;
	memcpy(&dataSize, buffer, sizeof(dataSize));
	memcpy(&checkSum, buffer + sizeof(dataSize), sizeof(checkSum));
	memcpy(&nextCheckSum, buffer + sizeof(dataSize) + sizeof(checkSum), sizeof(nextCheckSum));
	uint8_t* data = buffer + HEAP_TEST_HEADER_SIZE;
	int16_t  sum = 0;
	for (int16_t i = 0; i < dataSize; ++i)
	{
		sum += data[i];
	}
}

void UniqueKeyHeap::Alloc(timcheck* rec)
{
	int16_t dataSize = rand() % HEAP_TEST_MAX_DATA_SIZE;
	rec->Size = dataSize + HEAP_TEST_HEADER_SIZE;
	rec->Buffer = (uint8_t*)HeapAlloc(mmm_heap, 0, dataSize + HEAP_TEST_HEADER_SIZE);
	if (!rec->Buffer)
	{
		failed++;
		return;
	}
	rec->Size = dataSize + HEAP_TEST_HEADER_SIZE;
	memcpy(rec->Buffer, &dataSize, sizeof(dataSize));
	uint8_t* data = rec->Buffer + HEAP_TEST_HEADER_SIZE;
	int      i;
	int16_t  checkSum;
	for (i = 0, checkSum = 0; i < dataSize; ++i)
	{
		data[i] = rand();
		checkSum += data[i];
	}
	memcpy(rec->Buffer + sizeof(dataSize), &checkSum, sizeof(checkSum));
	int32_t nextCheckSum = checkSum + 1;
	memcpy(rec->Buffer + sizeof(dataSize) + sizeof(checkSum), &nextCheckSum, sizeof(nextCheckSum));
}

void UniqueKeyHeap::Test()
{
	timcheck records[HEAP_TEST_RECORD_COUNT];

	int iteration = 0;
	failed = 0;
	mmm_heap = HeapCreate(0, Size, Size);
	memset(records, 0, sizeof(records));
	while (true)
	{
		++iteration;
		int index = rand() % HEAP_TEST_RECORD_COUNT;
		if (records[index].Buffer)
		{
			Check(&records[index]);
			HeapFree(mmm_heap, 0, records[index].Buffer);
			records[index].Buffer = NULL;
			records[index].Size = 0;
		}
		else
		{
			Alloc(&records[index]);
		}
		if (iteration % HEAP_TEST_FAILED_RESET_COUNT == 0)
		{
			failed = 0;
		}
	}
}

void HeapStore::Init(UniqueKeyHeap* heap)
{
	FreeNodes.Clear();
	LiveHeap = heap;
}

void HeapStore::Store()
{
	NextUniqueId = LiveHeap->NextUniqueId;
	MemoryPool = LiveHeap->MemoryPool;
	Size = LiveHeap->Size;
	Allocates = LiveHeap->Allocates;
	Deallocates = LiveHeap->Deallocates;
	InitialFreeNode = LiveHeap->InitialFreeNode;
	KeyCount = LiveHeap->KeyCount;
	field_0x28 = LiveHeap->field_0x28;
	FirstFreeNodeSize = LiveHeap->FreeNodes.Head->Size;

	for (int i = 0; i < HEAP_POOL_COUNT; i++)
	{
		Pools[i] = LiveHeap->Pools[i];
	}
	PoolMap = LiveHeap->PoolMap;

	FreeNodes.Head = LiveHeap->FreeNodes.Head;
	FreeNodes.Tail = LiveHeap->FreeNodes.Tail;
	FreeNodes.Count = LiveHeap->FreeNodes.Count;
	DoNotUsePools = false;
}

void HeapStore::Restore()
{
	LiveHeap->NextUniqueId = NextUniqueId;
	LiveHeap->MemoryPool = MemoryPool;
	LiveHeap->Size = Size;
	LiveHeap->Allocates = Allocates;
	LiveHeap->Deallocates = Deallocates;
	LiveHeap->InitialFreeNode = InitialFreeNode;
	LiveHeap->KeyCount = KeyCount;
	LiveHeap->field_0x28 = field_0x28;
	LiveHeap->FreeNodes.Head = FreeNodes.Head;
	LiveHeap->FreeNodes.Tail = FreeNodes.Tail;
	LiveHeap->FreeNodes.Count = FreeNodes.Count;

	for (int i = 0; i < HEAP_POOL_COUNT; i++)
	{
		LiveHeap->Pools[i] = Pools[i];
	}
	LiveHeap->PoolMap = PoolMap;

	FreeList* tail = LiveHeap->FreeNodes.Tail;
	if (tail)
	{
		tail->Next = NULL;
	}
	FreeList* head = LiveHeap->FreeNodes.Head;
	if (head)
	{
		head->Size = FirstFreeNodeSize;
	}
}

// BW1W120 inlined BW1M119 inlined
static inline LHPool* CreatePool(int block_size, Heap* heap)
{
	int     capacity = LHPool::GetCapacity(block_size);
	LHPool* pool = (LHPool*)heap->New(block_size * capacity + sizeof(LHPool));
#ifdef VERSION_BW1WCI
	while (!pool)
	{
		if (capacity <= LH_POOL_MIN_MEMORY_SIZE / block_size)
		{
			return NULL;
		}
		capacity /= 2;
		pool = (LHPool*)heap->New(block_size * capacity + sizeof(LHPool));
	}
	pool->Size = block_size * capacity;
#else
	if (!pool)
	{
		return NULL;
	}
#endif
	pool->Next = NULL;
	LHPoolBlock* block = (LHPoolBlock*)(pool + 1);
	block->Next = NULL;
	while (--capacity)
	{
		block->UsedCount = capacity;
		block = (LHPoolBlock*)((char*)block + block_size);
		block->Next = (LHPoolBlock*)((char*)block - block_size);
	}
	block->UsedCount = capacity;
	pool->FreeHead = block;
	return pool;
}

void* LHPool::AllocateFromPool(LHPool*& slot, int block_size, Heap* heap)
{
	if (!slot)
	{
		slot = CreatePool(block_size, heap);
#ifdef VERSION_BW1WCI
		return slot ? slot->Pop() : NULL;
#else
		return slot ? slot->Pop() : heap->New(block_size);
#endif
	}
	if (slot->FreeHead)
	{
		return slot->Pop();
	}
	return AllocateFromPool(slot->Next, block_size, heap);
}

#if defined(VERSION_BW1W100)
void LHPool::ReleaseFromPool(LHPool*& slot, void* ptr, int block_size, Heap* heap)
{
	if (slot)
	{
		switch (slot->Release(ptr, block_size))
		{
		case LH_POOL_RELEASE_NOT_IN_POOL:
			ReleaseFromPool(slot->Next, ptr, block_size, heap);
			break;
		case LH_POOL_RELEASE_POOL_EMPTY:
			LHPool* pool = slot;
			LHPool* next = pool->Next;
			heap->Delete(pool, pool->GetSize(block_size) + sizeof(LHPool));
			slot = next;
			break;
		}
	}
}
#elif defined(VERSION_BW1WCI)
void LHPool::ReleaseFromPool(LHPool*& slot, void* ptr, int block_size, Heap* heap)
{
	LHPool** link = &slot;
	bool32_t done = false;
	while (!done)
	{
		LHPool* pool = *link;
		if (!pool)
		{
			done = true;
		}
		else
		{
			switch (pool->Release(ptr, block_size))
			{
			case LH_POOL_RELEASE_NOT_IN_POOL:
				link = &(*link)->Next;
				break;
			case LH_POOL_RELEASE_DONE:
				done = true;
				break;
			case LH_POOL_RELEASE_POOL_EMPTY:
				LHPool* next = (*link)->Next;
				heap->Delete(*link, (*link)->Size + sizeof(LHPool));
				*link = next;
				done = true;
				break;
			}
		}
	}
}
#else
void LHPool::ReleaseFromPool(LHPool*& slot, void* ptr, int block_size, Heap* heap)
{
	LHPool*  pool = slot;
	bool32_t done = false;
	while (!done)
	{
		if (!pool)
		{
			done = true;
		}
		else
		{
			switch (pool->Release(ptr, block_size))
			{
			case LH_POOL_RELEASE_NOT_IN_POOL:
				pool = pool->Next;
				break;
			case LH_POOL_RELEASE_DONE:
				done = true;
				break;
			case LH_POOL_RELEASE_POOL_EMPTY:
				LHPool* next = pool->Next;
				heap->Delete(pool, pool->GetSize(block_size) + sizeof(LHPool));
				slot = next;
				done = true;
				break;
			}
		}
	}
}
#endif

void* HeapWithPools::New(unsigned long size)
{
	int blockSize = (size + HEAP_POOL_SIZE_STEP - 1) / HEAP_POOL_SIZE_STEP * HEAP_POOL_SIZE_STEP;
	if (DoNotUsePools)
	{
		return Heap::New(size);
	}
	else if (size < HEAP_POOL_MAX_SIZE)
	{
		return LHPool::AllocateFromPool(Pools[(size - 1) / HEAP_POOL_SIZE_STEP], blockSize, this);
	}
	else if (size < HEAP_POOL_MAP_MAX_SIZE)
	{
		return LHPool::AllocateFromPool(PoolMap[blockSize], blockSize, this);
	}
	else
	{
		return Heap::New(size);
	}
}

void HeapWithPools::Delete(void* ptr, unsigned long size)
{
	int blockSize = (size + HEAP_POOL_SIZE_STEP - 1) / HEAP_POOL_SIZE_STEP * HEAP_POOL_SIZE_STEP;
	if (DoNotUsePools)
	{
		Heap::Delete(ptr, size);
	}
	else if (size < HEAP_POOL_MAX_SIZE)
	{
		LHPool::ReleaseFromPool(Pools[(size - 1) / HEAP_POOL_SIZE_STEP], ptr, blockSize, this);
	}
	else if (size < HEAP_POOL_MAP_MAX_SIZE)
	{
		LHPool::ReleaseFromPool(PoolMap[blockSize], ptr, blockSize, this);
	}
	else
	{
		Heap::Delete(ptr, size);
	}
}

int LHPool::GetCapacity(int block_size)
{
#ifdef VERSION_BW1WCI
	switch (block_size)
	{
	case 16:
		return LH_POOL_MEMORY_SIZE_16 / block_size;
	case 128:
		return LH_POOL_MEMORY_SIZE_128 / block_size;
	case 80:
	case 48:
	case 72:
		return LH_POOL_MEMORY_SIZE / block_size;
	case 112:
		return LH_POOL_MEMORY_SIZE_112 / block_size;
	}
#endif
	return LH_POOL_MEMORY_SIZE / block_size;
}
