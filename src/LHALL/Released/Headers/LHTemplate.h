#ifndef BW1_DECOMP_LH_TEMPLATE_INCLUDED_H
#define BW1_DECOMP_LH_TEMPLATE_INCLUDED_H

#include <stddef.h> /* For NULL */

#include <re_common.h> /* For bool32_t */

#include <Lionhead/LHLog/ver4.0/LHLogMacros.h> /* For LH_ASSERT, LH_ASSERT_CORRECTIVE */

#if defined(TARGET_LHDLL)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - 67)
#elif defined(TARGET_LHFILE) && !defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - 18)
#elif defined(TARGET_LHLOG) && (defined(VERSION_BW1W110) || defined(VERSION_BW1WCI))
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - 1)
#elif defined(TARGET_LHLOG) && defined(VERSION_BW1W100)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - 18)
#endif

typedef long SLONG;

template <class T> class LHFastPointer
{
public:
	// BW1W120 inlined BW1M119 0113e890 (LHCombined Release)
	LHFastPointer() : Pointer(NULL) {}

	// BW1W120 inlined BW1M119 0116ee70 (LHCombined Release)
	T* Get() const { return Pointer; }
	// BW1W120 inlined BW1M119 0116fe10 (LHCombined Release)
	void Set(T* pointer) { Pointer = pointer; }
	// BW1W120 inlined BW1M119 010c0f30 (LHCombined Release)
	void Clear() { Pointer = NULL; }

private:
	T* Pointer;
};

template <class T> class LHLinkedNode
{
public:
	// BW1W120 inlined BW1M119 0116fe80 (LHCombined Release)
	LHLinkedNode(T data, LHLinkedNode<T>* next)
	{
		Data = data;
		Next.Set(next);
	}

	LHFastPointer<LHLinkedNode<T> > Next;
	T                               Data; /* 0x4 */
};

template <class T> class LHLinkedList
{
public:
	// BW1W120 100074f0 BW1M119 0116fef0 (LHCombined Release)
	LHLinkedList()
	{
		Count = 0;
		Head.Set(NULL);
	}
	// BW1W120 10007500 BW1M119 0116f010 (LHCombined Release)
	~LHLinkedList() { LH_ASSERT(563, !Count, "Must Clear List before destructing"); }

	// BW1W120 inlined BW1M119 0116eec0 (LHCombined Release)
	LHLinkedNode<T>* GetStart() const { return Head.Get(); }

	// BW1W120 100075f0 BW1M119 null
	bool32_t Add(T data)
	{
		if (data)
		{
			LHLinkedNode<T>* node = new LHLinkedNode<T>(data, Head.Get());
			if (node)
			{
				Head.Set(node);
				Count++;
			}
			return true;
		}
		return false;
	}

	// BW1W120 inlined BW1M119 inlined
	T GetNext(T data)
	{
		if (data == NULL)
		{
			if (GetStart() != NULL)
			{
				return GetStart()->Data;
			}
		}
		else
		{
			for (LHLinkedNode<T>* node = Head.Get(); node != NULL; node = node->Next.Get())
			{
				if (node->Data == data)
				{
					node = node->Next.Get();
					if (node != NULL)
					{
						return node->Data;
					}
					return NULL;
				}
			}
		}
		return NULL;
	}

	// BW1W120 10007630 BW1M119 null
	LHLinkedNode<T>* GetNodeAtPosition(long position)
	{
		LH_ASSERT_CORRECTIVE(679, Count > 0, "Paul: Linked List Count Error", return 0;);
		LH_ASSERT_CORRECTIVE(680, Head.Get(), "Paul: Linked List Has No Head", return 0;);
		LH_ASSERT_CORRECTIVE(681, position < (SLONG)Count, "Paul: Linked List Position Wanted Less than Count",
		                     return 0;);

		LHLinkedNode<T>* t_node = Head.Get();
		for (long i = 0; i < position; i++)
		{
			t_node = t_node->Next.Get();
		}

		LH_ASSERT(691, t_node, "Paul: Linked List Value Returning Is Null");
		return t_node;
	}

	// BW1W120 10008230 BW1M119 null
	T GetAtPosition(long position)
	{
		LHLinkedNode<T>* t_node = GetNodeAtPosition(position);
		LH_ASSERT_CORRECTIVE(700, t_node, "No node at position", return 0;);
		return t_node->Data;
	}

	// BW1W120 10007a20 BW1M119 0116f090 (LHCombined Release)
	void Remove(T data, bool only_first = false)
	{
		bool deleted_one = false;
		LH_ASSERT(795, Count > 0, "Peter: Linked List Count Error");
		LH_ASSERT(796, Head.Get(), "Peter: Linked List No Head Error");

		LHLinkedNode<T>* last_node = NULL;
		LHLinkedNode<T>* next;
		for (LHLinkedNode<T>* node = Head.Get(); node != NULL; node = next)
		{
			next = node->Next.Get();
			if (node->Data == data)
			{
				if (node == Head.Get())
				{
					Head.Set(next);
				}
				else
				{
					LH_ASSERT(810, last_node, "Peter: Damn Richard won the bet");
					last_node->Next.Set(node->Next.Get());
				}
				LH_ASSERT(813, Count, "Peter: Count in linked list wrong");
				Count--;
				deleted_one = true;
				delete node;
				if (only_first)
				{
					return;
				}
			}
			else
			{
				last_node = node;
			}
		}
		LH_ASSERT(827, deleted_one == true, "Peter: Not Found in linked list");
	}

	// BW1W120 inlined BW1M119 inlined
	void RemoveAll()
	{
		LHLinkedNode<T>* node;
		while ((node = Head.Get()) != NULL)
		{
			Remove(node->Data);
		}
	}

	LHFastPointer<LHLinkedNode<T> > Head;
	unsigned long                   Count; /* 0x4 */
};

template <class T> class LHLinkedListIterator
{
public:
	// BW1W120 inlined BW1M119 inlined
	LHLinkedListIterator(LHLinkedNode<T>* node) { Node = node; }
	// BW1W120 inlined BW1M119 inlined
	LHLinkedListIterator(LHLinkedList<T>& list) { Node = list.GetStart(); }
	// BW1W120 inlined BW1M119 inlined
	bool MoreToDo() { return Node != NULL; }
	// BW1W120 inlined BW1M119 inlined
	T Get() { return Node->Data; }
	// BW1W120 inlined BW1M119 inlined
	LHLinkedListIterator operator++(int)
	{
		Node = Node->Next.Get();
		return *this;
	}

	LHLinkedNode<T>* Node;
};

#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) (line)

#endif /* BW1_DECOMP_LH_TEMPLATE_INCLUDED_H */
