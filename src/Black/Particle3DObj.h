#ifndef BW1_DECOMP_PARTICLE_3D_OBJ_INCLUDED_H
#define BW1_DECOMP_PARTICLE_3D_OBJ_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "DrawingObject.h"
#include "PSysRenderParticle.h" /* For struct RenderParticle */

// Forward Declares

class Base;
class GameOSFile;
class GameThing;
class LH3DObject;
class ParticleCreator;
class PSysShadow;

#define PARTICLE_3D_OBJ_HIGHEST_POINT        1000000.0f
#define PARTICLE_3D_OBJ_LOWEST_POINT_CORNERS 6

class Particle3DObj : public RenderParticle, public DrawingObject
{
public:
	ParticleCreator* Creator;
	PSysShadow*      Shadow;
	LH3DObject*      Object3D;
	union {
		struct
		{
			uint8_t UseGlobalAlpha : 1;
			uint8_t DrawWithLandscapeColor : 1;
			uint8_t DrawCutByPlane : 1;
		};
		uint8_t Flags;
	};

	// Override methods

	// BW1W120 006c7a80 BW1M119 01485a60
	virtual ~Particle3DObj();
	// BW1W120 006c7a40 BW1M119 0142c4e0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_PARTICLE_3D_OBJ; }
	// BW1W120 006c7a50 BW1M119 0142c520
	virtual char* GetDebugText() { return PSYS_DEBUG_TEXT; }
	// BW1W120 00695340 BW1M119 01425800
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 006cbe80 BW1M119 0148c560
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00699d20 BW1M119 014208d0
	virtual void ResolveLoad();
	// BW1W120 00679fd0 BW1M119 013f8770
	virtual void DrawAt(const DrawData& data);
	// BW1W120 006c7ae0 BW1M119 01485820
	virtual float GetLowestPoint(const LHMatrix& matrix);
	// BW1W120 006c7c10 BW1M119 01485580
	virtual void GetRandomSurfacePos(const LHMatrix& matrix, LHPoint* pos);

	// BW1W120 006c7a10 BW1M119 01485b90
	Particle3DObj();

	// Non-virtual methods

	// BW1W120 006c7ad0 BW1M119 inlined
	LH3DObject* GetObject3D();
	// BW1W120 00679f20 BW1M119 013f9210
	void DrawNow();
	// BW1W120 00679f60 BW1M119 013f90e0
	void AddDrawing();
};

#endif /* BW1_DECOMP_PARTICLE_3D_OBJ_INCLUDED_H */
