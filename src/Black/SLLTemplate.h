#ifndef BW1_DECOMP_SLLTEMPLATE_INCLUDED_H
#define BW1_DECOMP_SLLTEMPLATE_INCLUDED_H

#include <stddef.h> /* For NULL */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

template <class T> struct SLLNode
{
	SLLNode<T>* Next;
	SLLNode<T>* Prev;
	T*          Data;

	// BW1W120 00530ce0 BW1M119 010e83e0
	SLLNode(T* data) : Next(NULL), Prev(NULL), Data(data) {}
};

template <class T, bool32_t (*Order)(T*, T*)> class SLL
{
public:
	SLLNode<T>*   First;
	SLLNode<T>*   Last;
	SLLNode<T>*   Current;
	unsigned long Size;

	// BW1W120 inlined BW1M119 0130e380
	SLL()
	{
		First = Last = Current = NULL;
		Size = 0;
	}

	// BW1W120 inlined BW1M119 inlined
	SLLNode<T>* GetHead() { return First; }
	// BW1W120 inlined BW1M119 01002150
	T* GetFirst() { return First != NULL ? First->Data : NULL; }
	// BW1W120 inlined BW1M119 0104e650
	T* GetLast() { return Last != NULL ? Last->Data : NULL; }
	// BW1W120 inlined BW1M119 0104e6c0
	unsigned long GetSize() { return Size; }
	// BW1W120 inlined BW1M119 inlined
	T* GetCurrent() { return Current != NULL ? Current->Data : NULL; }
	// BW1W120 inlined BW1M119 inlined
	void MoveToFirst() { Current = First; }
	// BW1W120 00530cd0 BW1M119 0101fef0
	void MoveForward()
	{
		if (Current != NULL)
		{
			Current = Current->Next;
		}
	}
	// BW1W120 inlined BW1M119 010ea9b0
	void Add(T* data)
	{
		bool32_t    inserted = false;
		SLLNode<T>* node = NEW(79) SLLNode<T>(data);
		if (Size == 0)
		{
			First = node;
			Last = node;
			Current = node;
		}
		else
		{
			for (SLLNode<T>* next = First; next != NULL && !inserted; next = next->Next)
			{
				if ((inserted = Order(node->Data, next->Data)) != false)
				{
					node->Prev = next->Prev;
					node->Next = next;
					if (First == next)
					{
						First = node;
					}
					else
					{
						next->Prev->Next = node;
					}
					next->Prev = node;
					Current = node;
				}
			}
			if (Current != node)
			{
				Last->Next = node;
				node->Prev = Last;
				Last = node;
				Current = node;
			}
		}
		Size++;
	}
	// BW1W120 inlined BW1M119 010eab30
	bool32_t IsThisInList(T* data)
	{
		SLLNode<T>* node;
		for (node = First; node != NULL; node = node->Next)
		{
			if (node->Data == data)
			{
				break;
			}
		}
		return node != NULL;
	}
	// BW1W120 inlined BW1M119 inlined
	void Remove(T* data)
	{
		for (SLLNode<T>* node = First; node != NULL; node = node->Next)
		{
			if (node->Data == data)
			{
				if (node == First && node == Last)
				{
					First = NULL;
					Last = NULL;
					Current = NULL;
				}
				else if (node == First)
				{
					First = node->Next;
					if (First != NULL)
					{
						First->Prev = NULL;
					}
					Current = First;
				}
				else if (node == Last)
				{
					Last = node->Prev;
					if (Last != NULL)
					{
						Last->Next = NULL;
					}
					Current = Last;
				}
				else
				{
					node->Prev->Next = node->Next;
					node->Next->Prev = node->Prev;
					Current = node->Prev;
				}
				delete node;
				Size--;
				break;
			}
		}
	}
};

#endif /* BW1_DECOMP_SLLTEMPLATE_INCLUDED_H */
