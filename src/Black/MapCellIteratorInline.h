#ifndef BW1_DECOMP_MAP_CELL_ITERATOR_INLINE_INCLUDED_H
#define BW1_DECOMP_MAP_CELL_ITERATOR_INLINE_INCLUDED_H

#include "Map.h"    /* For struct MapCellIterator */
#include "Object.h" /* For class Object */

// BW1W120 inlined BW1M119 inlined
inline MapCellIterator operator++(MapCellIterator& it, int)
{
	MapCellIterator previous = it;
	it.object = it->GetMapChild(*it.cell);
	it.MoveToMobileObsIfNeededAndPoss();
	return previous;
}

#endif /* BW1_DECOMP_MAP_CELL_ITERATOR_INLINE_INCLUDED_H */
