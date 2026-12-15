#ifndef BW1_DECOMP_STREET_LIGHT_INCLUDED_H
#define BW1_DECOMP_STREET_LIGHT_INCLUDED_H

#include <stdint.h>                           /* For uint32_t */
#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include "GameThingWithPos.h" /* For struct GameThingWithPos */

// Forward Declares

class Base;
class GPlayer;
class GameOSFile;
class GameThing;
class Object;
struct MapCoords;

#define STREET_LIGHT_RADIUS_METRES 20.0f

class GStreetLight : public GameThingWithPos
{
public:
	LHListNode<GStreetLight> next;

	// Override methods

	// BW1W120 00734e00 BW1M119 0153ea20
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 005613d0 BW1M119 0153e3b0
	virtual GPlayer* GetPlayer() { return NULL; }
	// BW1W120 00561410 BW1M119 0153e4b0
	virtual char* GetDebugText() { return "StreetLight:"; }
	// BW1W120 00735160 BW1M119 0153e550
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00735140 BW1M119 0153e5c0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00561400 BW1M119 0153e470
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_GSTREET_LIGHT; }
	// BW1W120 00735180 BW1M119 0153e4f0
	virtual void ResolveLoad();
	// BW1W120 00735110 BW1M119 0153e630
	virtual float GetDistanceFromObject(const MapCoords& target);
	// BW1W120 005613f0 BW1M119 0153e430
	virtual bool32_t IsStreetLight() { return true; }
	// BW1W120 005613e0 BW1M119 0153e3f0
	virtual const char* GetText() { return "StreetLight"; }
	// BW1W120 00734ea0 BW1M119 0153e8e0
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);

	// BW1W120 inlined BW1M119 inlined
	GStreetLight() {}
	// BW1W120 00734d90 BW1M119 0153eb60
	GStreetLight(const MapCoords& coords);

	// BW1W120 00734e60 BW1M119 0153e940
	static GStreetLight* Create(const MapCoords& coords);
	// BW1W120 00734eb0 BW1M119 0153e7a0
	uint32_t SaveObject(LHOSFile& file, const MapCoords& origin);
	// BW1W120 00734f70 BW1M119 0153e6b0
	static void SaveAllStreetLights(LHOSFile& file, const MapCoords& origin);

#ifndef VERSION_BW1W100
	// BW1W120 00734fb0 BW1M119 null
	static void DeleteStreetLightsNear(const MapCoords& coords);

	// BW1W120 00735030 BW1M119 null
	bool32_t IsWithinLightRadius(const MapCoords& coords);
	// BW1W120 00735000 BW1M119 null
	bool32_t IsWithinDistance(Object* object, float distance);
	// BW1W120 00735070 BW1M119 null
	float GetDistanceFromObject(Object* object);
#endif

	// BW1W120 00735060 BW1M119 inlined
	float Get2DRadius() const;
};

#endif /* BW1_DECOMP_STREET_LIGHT_INCLUDED_H */
