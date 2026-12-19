#ifndef BW1_DECOMP_PARTICLE_CONTAINER_INCLUDED_H
#define BW1_DECOMP_PARTICLE_CONTAINER_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h>                      /* For enum SPOT_VISUAL_TYPE */
#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For struct LHListNode */

#include "GameThingWithPos.h" /* For struct GameThingWithPos */
#include "LHPTR.h"            /* For LHPTR */

// Forward Declares

class GSpotVisualInfo;
class Base;
class GPlayer;
class GameOSFile;
class GameThing;
class PSysInterface;
struct LHPoint;
struct MapCoords;

class GParticleContainer : public GameThingWithPos
{
public:
	// BW1W120 0063e090 BW1M119 0106ac90
	static void ProcessParticleContainers();
	// BW1W120 0063e0d0 BW1M119 01029870
	static void DrawParticleContainers();

	LHPTR<GameThingWithPos>        thing;
	PSysInterface*                 ParticleSystem;
	int32_t                        TurnsRemaining;
	float                          ParticleStrength;
	bool                           DeferredDrawing;
	LHListNode<GParticleContainer> next;

	// Override methods

	// BW1W120 0063e1d0 BW1M119 0111a0d0
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 0063e3c0 BW1M119 01000fb0
	virtual void SetPlayer(GPlayer* player);
	// BW1W120 00560f70 BW1M119 01119690
	virtual char* GetDebugText() { return "ParticleContainer:"; }
	// BW1W120 0063e6d0 BW1M119 011196e0
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 0063e5d0 BW1M119 01119890
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00560f60 BW1M119 01119650
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_GPARTICLE_CONTAINER; }
	// BW1W120 0063e3f0 BW1M119 01119d70
	virtual void SetScale(float scale);
	// BW1W120 00560f40 BW1M119 011195c0
	virtual const char* GetText() { return "Particle Container"; }
	// BW1W120 00560f50 BW1M119 01119600
	virtual bool32_t IsParticleContainer() { return true; }
	// BW1W120 0063e540 BW1M119 01001ee0
	static GParticleContainer* CreateSpotVisual(const MapCoords& pos, SPOT_VISUAL_TYPE type, float scale,
	                                            GameThingWithPos* thing);
	// BW1W120 0063e580 BW1M119 01003070
	static GParticleContainer* CreateSpotVisualWithSpecifiedDuration(const MapCoords& pos, SPOT_VISUAL_TYPE type,
	                                                                 float scale, long duration,
	                                                                 GameThingWithPos* thing);

	// BW1W120 inlined BW1M119 inlined
	GParticleContainer() { SetToZero(); }
	// BW1W120 0063e0f0 BW1M119 0109aa00
	GParticleContainer(const MapCoords& coords, GameThingWithPos* thing, const GSpotVisualInfo* info, float scale);

	// BW1W120 0063e1b0 BW1M119 010a0640
	void SetToZero();
	// BW1W120 0063e3a0 BW1M119 01119ee0
	void AddTarget(GameThing* target);
	// BW1W120 0063e380 BW1M119 01119f60
	void AddTarget(const LHPoint& target);
	// BW1W120 0063e240 BW1M119 inlined
	void Draw();
	// BW1W120 0063e3e0 BW1M119 01119de0
	void SetParticleStrength(float strength);
	// BW1W120 inlined BW1M119 01509340
	float GetParticleStrength() { return ParticleStrength; }
	// BW1W120 0063e280 BW1M119 0105b480
	uint32_t Process();
	// BW1W120 0063e410 BW1M119 01011210
	bool32_t Init(const MapCoords& coords, PARTICLE_TYPE type, float scale, long duration);
	// BW1W120 0063e4b0 BW1M119 0109de20
	static GParticleContainer* Create(const MapCoords& coords, GameThingWithPos* thing, const GSpotVisualInfo* info,
	                                  float scale, long duration);
	// BW1W120 0063e370 BW1M119 01119fe0
	void CloseDown();
};

#endif /* BW1_DECOMP_PARTICLE_CONTAINER_INCLUDED_H */
