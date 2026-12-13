#ifndef BW1_DECOMP_DANCE_PATH_INFO_INCLUDED_H
#define BW1_DECOMP_DANCE_PATH_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <list> /* For std::list */

#include "Base.h" /* For class Base */
#endif

#include "GameThing.h" /* For struct GameThing */

#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)

class DancePath : public Base
{
public:
	virtual ~DancePath();
};

class DancePathInfo : public GameThing
{
public:
	std::list<DancePath*> Paths;
};

#else

class Base;

class DancePathInfo : public GameThing
{
public:
	uint8_t field_0x14;
	uint8_t field_0x15[0x3];
	uint8_t (*field_0x18)[0xc];
	uint32_t field_0x1c;

	// Override methods

	// BW1W120 005961c0 BW1M119 011041d0
	virtual ~DancePathInfo();
};

#endif

static_assert(sizeof(DancePathInfo) == 0x20, "Data type is of wrong size");

#endif /* BW1_DECOMP_DANCE_PATH_INFO_INCLUDED_H */
