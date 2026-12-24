#ifndef BW1_DECOMP_GAME_OS_FILE_INLINE_INCLUDED_H
#define BW1_DECOMP_GAME_OS_FILE_INLINE_INCLUDED_H

#include "GameOSFile.h"

#ifdef VERSION_BW1WCI
inline void GameOSFile::WriteSafe(std::set<long>& values)
{
	if (WriteEnabled)
	{
		long count = values.size();
		WriteIt(count);
		int written = 0;
		for (std::set<long>::iterator it = values.begin(); it != values.end(); it++)
		{
			if (++written > count)
			{
				WriteEnabled = false;
			}
			if (!WriteEnabled)
			{
				break;
			}
			WriteSafe(const_cast<long&>(*it));
		}
	}
}

inline void GameOSFile::ReadSafe(std::set<long>& values)
{
	if (ReadEnabled)
	{
		long count;
		ReadIt(count);
		while (count > 0)
		{
			long value;
			ReadSafe(value);
			values.insert(value);
			count--;
		}
	}
}
#endif

#endif
