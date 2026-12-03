#ifndef BW1_DECOMP_FIRE_GRAPHIC_INCLUDED_H
#define BW1_DECOMP_FIRE_GRAPHIC_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "PSysBase.h" /* For struct PSysBase */

// Forward Declares

class Base;
class FireEffect;
class GameOSFile;
class GameThing;

class FireGraphic : public PSysBase
{
public:
	// Override methods

	// BW1W120 00731390 BW1M119 01153890
	virtual ~FireGraphic();

	// Non-virtual methods

	// BW1W120 00731560 BW1M119 01153390
	void Update(FireEffect* fire, float dt);
	// BW1W120 007325d0 BW1M119 01151ad0
	void AddDrawing();
};

class FireGraphic__SpritePos : public PSysBase
{
public:
	// Override methods

	// BW1W120 00731a90 BW1M119 inlined
	virtual ~FireGraphic__SpritePos();
	// BW1W120 006cb040 BW1M119 inlined
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 004664e0 BW1M119 inlined
	virtual uint32_t GetSaveType();
};

#endif /* BW1_DECOMP_FIRE_GRAPHIC_INCLUDED_H */
