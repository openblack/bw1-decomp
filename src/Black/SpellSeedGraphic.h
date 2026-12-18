#ifndef BW1_DECOMP_SPELL_SEED_GRAPHIC_INCLUDED_H
#define BW1_DECOMP_SPELL_SEED_GRAPHIC_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For size_t */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For enum PARTICLE_TYPE, enum POWER_UP_TYPE, enum SPELL_SEED_TYPE */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHListHead.h>     /* For struct LHListHead */
#include <Lionhead/LHLib/ver5.0/LHListNode.h>     /* For struct LHListNode */

#include "LHPTR.h"
#include "GameThingWithPos.h" /* For struct GameThingWithPos */

// Forward Declares

class Base;
class GPlayer;
class Game3DObject;
class GameOSFile;
class GameThing;
class GSpellSeedInfo;
struct LHMatrix;
struct LHPoint;
struct MapCoords;
class Object;
class PSysInterface;

#define SPELL_SEED_GRAPHIC_CHANGE_MESH_INTERVAL 30

#define SPELL_SEED_GRAPHIC_POWER_UP_BAND_MESH_PATH ".\\data\\spells\\meshes\\Power_Up_Band.L3d"

class SpellSeedGraphic : public GameThingWithPos
{
public:
	LHListNode<SpellSeedGraphic> next;
	Game3DObject*                Game3dObject;
	Game3DObject*                PUBand;
	float                        UVFrame;
	float                        PulsePhase;
	float                        YAngle;
	float                        BandSpinAngle;
	float                        BandAngle;
	SPELL_SEED_TYPE              SeedType;
	LHPTR<GPlayer>               Player;
	PSysInterface*               PSys;
	float                        Size;
	float                        BandScale;
	bool                         InterpolateParticles;
	POWER_UP_TYPE                power_up_type;
	LHPoint                      BandPos;
	uint8_t                      BandAlpha;

	// Override methods

	// BW1W120 00726e20 BW1M119 01528c80
	virtual const char* GetText() { return "Seed Graphics"; }
	// BW1W120 00726e30 BW1M119 01528cc0
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_SPELL_SEED_GRAPHIC; }
	// BW1W120 00726e40 BW1M119 01528d00
	virtual char* GetDebugText() { return "SpellSeedGraphic:"; }

	// BW1W120 00726fe0 BW1M119 0152a830
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 007276a0 BW1M119 01529ba0
	virtual GPlayer* GetPlayer();
	// BW1W120 007276b0 BW1M119 01529af0
	virtual void SetPlayer(GPlayer* player);
	// BW1W120 00727ac0 BW1M119 01529070
	virtual bool32_t Load(GameOSFile& file);
	// BW1W120 00727c70 BW1M119 01528db0
	virtual bool32_t Save(GameOSFile& file);
	// BW1W120 00727e30 BW1M119 01528d50
	virtual void ResolveLoad();
	// BW1W120 00727340 BW1M119 0152a280
	virtual float GetScale();
	// BW1W120 007277b0 BW1M119 01529770
	virtual int ForDrawFXGetNumVertices();
	// BW1W120 00727800 BW1M119 01529580
	virtual bool ForDrawFXGetVertexPos(int index, LHPoint* pos);

	// BW1W120 00727720 BW1M119 01529850
	virtual int MoveMapObject(const MapCoords& coords);

	// BW1W120 00726dc0 BW1M119 0152af50
	SpellSeedGraphic();
	// BW1W120 00726e70 BW1M119 0152ade0
	SpellSeedGraphic(const MapCoords& coords, SPELL_SEED_TYPE type, GPlayer* player, float size, POWER_UP_TYPE effect);

	// Static methods

	// BW1W120 00725ea0 BW1M119 null
	static void* operator new(size_t size, const char* file_name, uint32_t line);
	// BW1W120 00725eb0 BW1M119 null
	static void* operator new[](size_t size, const char* file_name, uint32_t line);
	// BW1W120 00725ec0 BW1M119 null
	static void operator delete(void* ptr, size_t size, const char* file_name, uint32_t line);
	// BW1W120 00725ee0 BW1M119 null
	static void operator delete[](void* ptr, size_t size, const char* file_name, uint32_t line);
	// BW1W120 005f8850 BW1M119 0110bb30
	static void* operator new(size_t size);
	// BW1W120 005f8870 BW1M119 0110bac0
	static void operator delete(void* ptr, size_t size);
	// BW1W120 00726f60 BW1M119 0152ac10
	static SpellSeedGraphic* Create(const MapCoords& coords, SPELL_SEED_TYPE type, GPlayer* player, float size,
	                                POWER_UP_TYPE effect);
	// BW1W120 00727350 BW1M119 01084060
	static void ProcessSpellSeedGraphics();

	// Non-virtual methods

	// BW1W120 00726f00 BW1M119 inlined
	void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 00726f10 BW1M119 0152ad40
	void SetToZero();
	// BW1W120 00727190 BW1M119 0152a2c0
	void CreateGraphic();
	// BW1W120 007273a0 BW1M119 0152a120
	void ProcessSpellSeedGraphic();
	// BW1W120 00727440 BW1M119 01529fd0
	void ChangeMeshIfNeeded();
	// BW1W120 007276f0 BW1M119 null
	Game3DObject* GetGame3DObject();

	// BW1W120 00727060 BW1M119 0152a7b0
	void SetPowerUpType(POWER_UP_TYPE type);
	// BW1W120 00727080 BW1M119 0152a6d0
	void CreatePUBand();
	// BW1W120 00727680 BW1M119 01529c60
	void SetAutoUpdate(bool auto_update);
	// BW1W120 00727690 BW1M119 01529be0
	bool32_t IsSpellG3DObjectDrawn();
	// BW1W120 00727700 BW1M119 015299f0
	GSpellSeedInfo* GetSpellSeedInfo() const;
	// BW1W120 007276e0 BW1M119 01529a70
	PARTICLE_TYPE GetParticleType();
	// BW1W120 007270e0 BW1M119 0152a530
	void ConvertFromCentrePos(const MapCoords& centre, MapCoords* coords, LHPoint* point);
	// BW1W120 007274d0 BW1M119 01529e80
	void Update(const LHPoint& point, float scale, long elapsed_milliseconds);
	// BW1W120 00727630 BW1M119 01529cb0
	void DrawUpdateAtPos(const LHMatrix& matrix, float scale);
	// BW1W120 00519ad0 BW1M119 010c9140
	void DrawSpellGraphic(Object* object, bool draw_now, bool selectable, unsigned char alpha);
	// BW1W120 00727590 BW1M119 01529d70
	void UpdateOnly(long elapsed_milliseconds);

	// BW1W120 00d9d3d0
	static LHListHead<SpellSeedGraphic> SpellSeedGraphics;
};

#endif /* BW1_DECOMP_SPELL_SEED_GRAPHIC_INCLUDED_H */
