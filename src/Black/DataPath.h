#ifndef BW1_DECOMP_DATA_PATH_INCLUDED_H
#define BW1_DECOMP_DATA_PATH_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For int32_t, uint32_t */

#include "GameThing.h" /* For struct GameThing */

#define DATA_PATH_FRAMES_PER_TURN 100.0f

// Forward Declares

class Base;
class GameOSFile;
struct MapCoords;
struct ScriptedCamera;

class DataPath : public GameThing
{
public:
	ScriptedCamera* scripted_camera; /* 0x14 */
	int32_t         TrackNo;
	float           EndPercentage;
	bool32_t        Reverse;
	float           Frame;
	float           FramesPerTurn;
	float           LastSpeed;

	// Override methods

	// BW1W120 005ef0b0 BW1M119 01385280
	virtual ~DataPath();
	// BW1W120 005ef070 BW1M119 0138ba20
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_DATA_PATH; }
	// BW1W120 005ef080 BW1M119 0138ba60
	virtual char* GetDebugText() { return "DataPath:"; }
	// BW1W120 005eeec0 BW1M119 013853b0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 005eed30 BW1M119 013855f0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 005ef0e0 BW1M119 01385200
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 005ef100 BW1M119 01385180
	virtual void ResolveLoad();

	// Constructors

	// BW1W120 005ef040 BW1M119 01385320
	DataPath();
};

#endif /* BW1_DECOMP_DATA_PATH_INCLUDED_H */
