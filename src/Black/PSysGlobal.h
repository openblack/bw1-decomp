#ifndef BW1_DECOMP_P_SYS_GLOBAL_INCLUDED_H
#define BW1_DECOMP_P_SYS_GLOBAL_INCLUDED_H

#include <chlasm/Enum.h>        /* For enum GESTURE_TYPE */
#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_AVI_SEQUENCE */

#include <re_common.h> /* For bool32_t */

#define PSYS_PRELOAD_INTERVAL   20
#define PSYS_PRELOAD_TYPE_COUNT 7

#define PSYS_3D_SOURCE_FILE SOURCE_DIRECTORY "PSys3d.h"
#define PSYS_FILE_DATA_PATH ".\\Data\\Spells\\ZSpellFiles\\"

// Forward Declares

class GInterfaceStatus;
class GameThingWithPos;
struct LH3DColor;
struct LH3DTexture;
struct LHPoint;
struct MapCoords;
class Object;

#define PSYS_GLOBAL_EXPLODE_OBJECT_MESH_FORCE  15.0f
#define PSYS_GLOBAL_EXPLODE_OBJECT_MESH_UNUSED 3.0f

class PSysGlobal
{
public:
	enum PICKUP_TYPE
	{
		PICKUP_TYPE_FOOD = 0,
		PICKUP_TYPE_POISONED_FOOD = 1,
		PICKUP_TYPE_WOOD = 2,
		PICKUP_TYPE_FOOD_FISH = 3
	};

	// Static data

	// BW1W120 00c02978
	static long CitadelHeartBeamMesh;
	// BW1W120 00c0297c BW1M119 0198a8bc
	static long TownCentreBeamMesh;
	// BW1W120 00c0299c
	static bool32_t DrawParticles;
	// BW1W120 00c029a0
	static bool32_t DrawSprites;
	// BW1W120 00c029a4
	static bool32_t DrawObjects;
	// BW1W120 00c029a8
	static bool32_t RotateSprites;
	// BW1W120 00c029ac
	static bool32_t DrawManagers;
	// BW1W120 00c029b0
	static bool32_t DrawChainTriangles;
	// BW1W120 00c029b4
	static bool32_t DrawChains;
	// BW1W120 00c029b8
	static bool32_t AnimateUVs;
	// BW1W120 00c029bc
	static bool32_t ZSortObjects;
	// BW1W120 00c029c0
	static bool32_t LightMeshesWithSun;
	// BW1W120 00c029c4
	static bool32_t FaceCameraVolBlendMeshes;
	// BW1W120 00c029c8
	static bool32_t DrawAtoms;
	// BW1W120 00c029cc
	static bool32_t InterpolateAtoms;
	// BW1W120 00c02980 BW1M119 0198a8c0
	static PARTICLE_TYPE PreloadTypes[PSYS_PRELOAD_TYPE_COUNT];
	// BW1W120 00c029d0 BW1M119 0198a910
	static bool32_t ApplyLightningEffect;
	// BW1W120 00c029d4 BW1M119 0198a914
	static bool32_t ApplyManaPathNoise;
	// BW1W120 00c029d8 BW1M119 0198a918
	static bool32_t UpdateParticles;
	// BW1W120 00c029dc BW1M119 0198a91c
	static bool32_t AnimateAtoms;
	// BW1W120 00c029e0 BW1M119 0198a920
	static bool32_t CameraPathsEnabled;
	// BW1W120 00c029e4 BW1M119 0198a924
	static bool32_t ProcessLightningStrikes;
	// BW1W120 00c029e8 BW1M119 0198a928
	static bool32_t ProcessObjectArcs;
	// BW1W120 00c029ec BW1M119 0198a92c
	static bool32_t ExplosionsDestroyObjects;
	// BW1W120 00c029f0 BW1M119 0198a930
	static bool32_t RunGameLoop;
	// BW1W120 00c029f4 BW1M119 0198a934
	static bool32_t RunDrawLoop;
	// BW1W120 00c029f8 BW1M119 null
	static bool32_t ProcessUtilityPSys;
	// BW1W120 00c029fc BW1M119 0198a938
	static bool32_t ProcessFire;
	// BW1W120 00c02a00 BW1M119 0198a93c
	static bool32_t ProcessManaPath;
	// BW1W120 00c02a04 BW1M119 0198a940
	static bool32_t ProcessGesture;
	// BW1W120 00c02a08 BW1M119 0198a944
	static bool32_t ProcessBeliefSprites;
	// BW1W120 00d4ec00
	static bool32_t WireframeMeshes;
	// BW1W120 00d4ec08
	static bool32_t FadeMeshEdges;
	// BW1W120 00d4ec0c BW1M119 01b42904
	static long SpellEventMode;
	// BW1W120 00d4ec14
	static bool32_t ChainSharpJoints;
	// BW1W120 00d4ec1c
	static bool32_t ChainUseUpVector;

	// Static methods

	// BW1W120 0068f5e0 BW1M119 01020a90
	static void DrawLoop();
	// BW1W120 0068f660 BW1M119 inlined
	static void ResetTimer();
	// BW1W120 0068f680 BW1M119 inlined
	static void UpdateTimer();
	// BW1W120 0069b550 BW1M119 0142ff90
	static void CreateBeliefSprite(GameThingWithPos* thing, const LHPoint& point, long value, unsigned long color);
	// BW1W120 0068f750 BW1M119 01418710
	static void InitializeOneTimeOnly();
	// BW1W120 0068f870 BW1M119 inlined
	static void ResetUtilityPSys();
	// BW1W120 0068f7e0 BW1M119 01418680
	static void CloseOneTimeOnly();
	// BW1W120 0068f530 BW1M119 null
	static LH3DTexture* CreateSharedTexture(const char* path);
	// BW1W120 0068f700 BW1M119 null
	static long GetTimerCount();
	// BW1W120 0068f880 BW1M119 null
	static void RotatePlayerColours();
	// BW1W120 0068f540 BW1M119 inlined
	static void LoadNextFileData();
	// BW1W120 0068f590 BW1M119 01091210
	static void GameLoopStart();
	// BW1W120 0068f5b0 BW1M119 01085520
	static void GameLoopEnd();
	// BW1W120 0068f820 BW1M119 014185d0
	static void OnClearMap();
	// BW1W120 00681230 BW1M119 013fe990
	static void ExplodeObjectMesh(Object* object, bool unused);
	// BW1W120 00681260 BW1M119 013fe770
	static void ExplodeObjectMesh(Object* object, const LHPoint& point, float force, float unused,
	                              bool use_second_rule);
	// BW1W120 0068f400 BW1M119 01418cd0
	static void StartCameraShake(LHPoint pos, float radius, float amplitude, float duration);
	// BW1W120 0068f450 BW1M119 01418b70
	static void StartAVISequence(SCRIPT_AVI_SEQUENCE sequence);
	// BW1W120 0068f4f0 BW1M119 01418af0
	static void StopAVISequence(SCRIPT_AVI_SEQUENCE sequence);
	// BW1W120 00693a80 BW1M119 014199f0
	static void AddLightningStrike(const LHPoint& pos, float radius);
	// BW1W120 00692fa0 BW1M119 inlined
	static void AddObjectArcer(Object* target);
	// BW1W120 0068f510 BW1M119 01418a60
	static void FakeGestureOnLandscape(GESTURE_TYPE gesture, const LHPoint& pos, float scale, GInterfaceStatus* status);
	// BW1W120 0068f8c0 BW1M119 014184d0
	static void StartMultiPickup(GInterfaceStatus* status, const MapCoords& pos, PICKUP_TYPE type);
	// BW1W120 0068f930 BW1M119 01418330
	static void SetMultiPickUpFraction(GInterfaceStatus* status, PICKUP_TYPE type, float fraction);
	// BW1W120 0068fa50 BW1M119 01418240
	static void StopMultiPickup(GInterfaceStatus* status);
	// BW1W120 0068fae0 BW1M119 01418160
	static void StartMultiPutdown(GInterfaceStatus* status, RESOURCE_TYPE type, bool poisoned, float scale);
	// BW1W120 0068fb20 BW1M119 01417f60
	static void AddManaPathSprite(const MapCoords& from, const MapCoords& to, LH3DColor color, float strength);
};

#endif /* BW1_DECOMP_P_SYS_GLOBAL_INCLUDED_H */
