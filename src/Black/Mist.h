#ifndef BW1_DECOMP_MIST_INCLUDED_H
#define BW1_DECOMP_MIST_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/ScriptEnums.h>               /* For enum SCRIPT_OBJECT_TYPE */
#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include "GameThingWithPos.h" /* For struct GameThingWithPos */
#include "LHPTR.h"            /* For class LHPTR */

// Forward Declares

class LH3DMist;
class Base;
class GPlayer;
class GameOSFile;
class GameThing;
class LHOSFile;
class Object;
struct MapCoords;

#define MIST_OPACITY_RANGE 255.0f

class Mist : public GameThingWithPos
{
public:
	LHPTR<LH3DMist>  MistObject;
	float            Scale;
	uint32_t         Colour;
	float            HeightScale;
	float            ScalePerTurn;
	float            AlphaPerTurn;
	float            FadeDuration;
	float            FadeElapsed;
	float            Alpha;
	bool             Fading : 1;
	LHListNode<Mist> next;

	// Override methods

	// BW1W120 00606300 BW1M119 0110ef00
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0055eb70 BW1M119 0110e0f0
	virtual GPlayer* GetPlayer() { return NULL; }
	// BW1W120 0055ebc0 BW1M119 0110e1f0
	virtual char* GetDebugText() { return "Mist:"; }
	// BW1W120 00606a10 BW1M119 0110e290
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00606920 BW1M119 0110e3f0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 0055ebb0 BW1M119 0110e1c0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_MIST; }
	// BW1W120 00606af0 BW1M119 0110e230
	virtual void ResolveLoad();
	// BW1W120 0055eba0 BW1M119 0110e180
	virtual uint32_t GetCreatureBeliefType() { return CREATURE_BELIEF_TYPE_MIST; }
	// BW1W120 006067d0 BW1M119 0110e710
	virtual float GetDistanceFromObject(const MapCoords& target);
	// BW1W120 0055eb90 BW1M119 0110e150
	virtual bool32_t IsMist() { return true; }
	// BW1W120 0055eb80 BW1M119 0110e120
	virtual const char* GetText() { return "Mist"; }
	// BW1W120 00606910 BW1M119 0110e560
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
	// BW1W120 00606420 BW1M119 0110eb40
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	Mist() {}
	// BW1W120 00606270 BW1M119 0110f140
	Mist(const MapCoords& coords, float scale, unsigned long colour, float height_scale);

	// Non-virtual methods

	// BW1W120 00606880 BW1M119 01065070
	void Process();

	// BW1W120 006063d0 BW1M119 0110ed70
	static Mist* Create(const MapCoords& coords, float scale, unsigned long colour, float height_scale);
	// BW1W120 00606380 BW1M119 0110ee80
	static Mist* Create(const MapCoords& coords, float scale, uint8_t red, uint8_t blue, uint8_t green, uint8_t alpha,
	                    float height_scale);

	// BW1W120 00606800 BW1M119 0110e630
	void SetFade(float start_scale, float end_scale, float start_alpha, float end_alpha, float duration);
	// BW1W120 00606870 BW1M119 0110e5f0
	float GetFadePercentage();
	// BW1W120 00606660 BW1M119 0110e7a0
	float Get2DRadius() const;
	// BW1W120 006065d0 BW1M119 0110e8f0
	static void SaveAllMists(LHOSFile& file, const MapCoords& coords);
	// BW1W120 006064f0 BW1M119 0110e9d0
	uint32_t SaveObject(LHOSFile& file, const MapCoords& origin);

#ifndef VERSION_BW1W100
	// BW1W120 00606610 BW1M119 null
	static void DeleteMistsNear(const MapCoords& coords);
	// BW1W120 006066b0 BW1M119 null
	float GetMistHeight();
	// BW1W120 006066d0 BW1M119 null
	bool32_t IsWithinDistance(Object* object, float distance);
	// BW1W120 00606700 BW1M119 null
	bool32_t IsWithinMistRadius(const MapCoords& coords);
	// BW1W120 00606730 BW1M119 null
	float GetDistanceFromObject(Object* object);
#endif
};

#endif /* BW1_DECOMP_MIST_INCLUDED_H */
