#ifndef BW1_DECOMP_VORTEX_SAVE_INCLUDED_H
#define BW1_DECOMP_VORTEX_SAVE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "GameThing.h" /* For struct GameThing */

#define VORTEX_SAVE_COPY_PATH "%svor"

// Forward Declares

class Base;
class GameOSFile;
class LHReleasedOSFile;
struct MapCoords;
class Object;

class VortexSave : public GameThing
{
public:
	LHReleasedOSFile* File;         /* 0x14 */
	char*             FileName;     /* 0x18 */
	bool              Read;         /* 0x1c */
	uint32_t          NumLinesRead; /* 0x20 */

	// Override methods

	// BW1W120 0076f9c0 BW1M119 01167650
	virtual ~VortexSave();
	// BW1W120 0076fdc0 BW1M119 01166a80
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 0076fb40 BW1M119 01166ff0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0076f860 BW1M119 01166920
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_VORTEX_SAVE; }
	// BW1W120 0076ffe0 BW1M119 01166960
	virtual void ResolveLoad();

	// BW1W120 0076f840 BW1M119 011678d0
	VortexSave();
	// BW1W120 0076f890 BW1M119 01167720
	VortexSave(char* file_name, bool read);

	// Non-virtual methods

	// BW1W120 0076fa00 BW1M119 01167560
	bool Push(Object* object, const MapCoords& coords);
	// BW1W120 0076fa50 BW1M119 01167430
	bool Pop(const MapCoords& coords, GameThing** thing);
	// BW1W120 0076fb10 BW1M119 inlined
	bool OpenFile();
};

static_assert(sizeof(VortexSave) == 0x24, "Data type is of wrong size");

#endif /* BW1_DECOMP_VORTEX_SAVE_INCLUDED_H */
