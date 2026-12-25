#ifndef BW1_DECOMP_LH3D_ANIM_INCLUDED_H
#define BW1_DECOMP_LH3D_ANIM_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For offsetof */
#include <stdint.h> /* For uint16_t, uint32_t, uint8_t */
#include <stdio.h>  /* For FILE */

#include <chlasm/AllMeshes.h> /* For MAX_COUNT_3D_ANIMS */

#include "CAnim.h"   /* For struct CAnim */
#include "LHPoint.h" /* For struct LHPoint */

// Forward Declares

struct AnimInfo;
struct CAnim;
struct CFrame;
struct LH3DAnim;
struct LH3DMesh;
class LHFile;
struct LHMatrix;

#define LH3D_ANIM_SET_ANIM_COUNT 0xe8

typedef char ANM_Name[0x20];

enum LH3D_ANIM_LOAD_STATE
{
	LH3D_ANIM_LOAD_STATE_NONE = 0,
	LH3D_ANIM_LOAD_STATE_IN_FILE = 1,
	LH3D_ANIM_LOAD_STATE_LOADED = 2,
};

struct LH3DAnimSet
{
	CAnim*               anims[LH3D_ANIM_SET_ANIM_COUNT];  /* 0x0 */
	LH3D_ANIM_LOAD_STATE loaded[LH3D_ANIM_SET_ANIM_COUNT]; /* 0x3a0 */
	int                  offset[LH3D_ANIM_SET_ANIM_COUNT]; /* 0x740 */

	// Constructors

	// BW1W120 006170e0 BW1M119 01112980
	LH3DAnimSet();
	// BW1W120 00617110 BW1M119 011128c0
	~LH3DAnimSet();

	// Non-virtual methods

	// BW1W120 00619b80 BW1M119 0110f440
	uint32_t ReadBinaryNew(LHFile* file, AnimInfo* info, AnimInfo* other_info);
	// BW1W120 006199f0 BW1M119 0110f640
	uint32_t ReadBinaryOld(LHFile* file, AnimInfo* info, AnimInfo* other_info);
	// BW1W120 00619c90 BW1M119 0110f2a0
	void WriteBinary(LHFile* file, long count, CAnim* anim);
	// BW1W120 00619da0 BW1M119 null
	uint32_t LoadAnim(char* filename, long anim, AnimInfo* info, long category, long index, bool32_t check,
	                  CFrame* stand, LH3DMesh* mesh, LHMatrix* base, LHMatrix* inverse_base, LH3DAnimSet* sets,
	                  long set, long bone_count);
};

struct LH3DAnim;

enum LH3D_ANIM_SOUND_TYPE
{
	LH3D_ANIM_SOUND_TYPE_SOUND = 0,
	LH3D_ANIM_SOUND_TYPE_HAIR = 1,
	LH3D_ANIM_SOUND_TYPE_GENERIC_SOUND = 2,
};

struct LH3DAnimSound
{
	LH3D_ANIM_SOUND_TYPE Type;
	long                 Frame;
	long                 Sound;
	int                  Variation;
	LH3DAnimSound*       Next;

	// BW1W120 inlined BW1M119 inlined
	LH3DAnimSound(long frame, long sound, int variation, LH3DAnimSound* next,
	              LH3D_ANIM_SOUND_TYPE type = LH3D_ANIM_SOUND_TYPE_SOUND)
		: Type(type), Frame(frame), Sound(sound), Variation(variation), Next(next)
	{
	}
};

struct LH3DAnimSubMeshFrame
{
	long      NumMatrices;
	LHMatrix* Matrices;
};

struct LH3DAnimFrame
{
	LH3DAnimSubMeshFrame** SubMeshes;
};

struct LH3DAnimPack
{
	int       AnimCount; /* 0x0 */
	LH3DAnim* Anims[MAX_COUNT_3D_ANIMS];
};

enum LH3D_ANIM_FLAGS
{
	LH3D_ANIM_FLAG_CYCLIC = 0x100,
	LH3D_ANIM_FLAG_TIME_BASED = 0x200,
	LH3D_ANIM_FLAG_CACHED = 0x800,
};

#define LH3D_ANIM_MIN_DISTANCE        0.05f
#define LH3D_ANIM_MAX_CACHED_MEMORIES 0x100000
#define LH3D_ANIM_CACHE_TIMEOUT       10000

struct LH3DAnim
{
	struct PackHeader;

	ANM_Name        name;
	int             Duration;
	float           UnusedSavedValue;
	float           Distance;
	LHPoint         Movement;
	int             NumFrames;
	int             SubMeshCount;
	uint8_t         field_0x40;
	uint8_t         field_0x41;
	uint8_t         field_0x42;
	uint8_t         field_0x43;
	int             SoundType;
	LH3DAnimSound*  Sounds;
	LH3DAnimFrame** ListPtrFrames;
	uint32_t        Flags;
	long            LastUsedTime; /* 0x54 */
	long            CachedSize;
	int             IndexInCache;

	// Static data

	// BW1W120 00edd508 BW1M119 011e36d4 (LHCombined Release)
	static LH3DAnimPack* g_pack;
	// BW1W120 00edd504 BW1M119 011e36d8 (LHCombined Release)
	static long g_total_cached_memories;

	// Static methods

	// BW1W120 inlined BW1M119 inlined
	static LH3DAnim* GetPackedAnim(int index)
	{
		if (index < g_pack->AnimCount && index >= 0)
		{
			return g_pack->Anims[index];
		}
		return g_pack->Anims[0];
	}
	// BW1W120 0083a0e0 BW1M119 0113e8f0 (LHCombined Release)
	static void GetGraspPoint(LHMatrix* matrices, LH3DMesh* mesh, LHPoint& point, long bone);
	// BW1W120 0083a1d0 BW1M119 01129510 (LHCombined Release)
	static float SetTransform(LHMatrix* bones, LH3DMesh* mesh, LHMatrix& transform);
	// BW1W120 00839f10 BW1M119 0101e440 (LHCombined Release)
	static void FinishTransform(LHMatrix* bones, LH3DMesh* mesh, LHMatrix& transform);
	// The world transform of one bone, as FinishTransform would leave it.
	// BW1W120 00839fa0 BW1M119 0113e250 (LHCombined Release)
	static LHMatrix FinishTransformForBone(LHMatrix* bones, LH3DMesh* mesh, LHMatrix& transform, int bone);
	// BW1W120 00839900 BW1M119 01126380 (LHCombined Release)
	static LH3DAnim* Load(char* filename);
	// BW1W120 0083a020 BW1M119 011437f0 (LHCombined Release)
	static void UnFinishTransform(LHMatrix* bones, LH3DMesh* mesh, LHMatrix& transform);
	// BW1W120 0083aa30 BW1M119 01128810 (LHCombined Release)
	static void CreatePack();
	// BW1W120 0083a6d0 BW1M119 010bf7b0 (LHCombined Release)
	static void CreateCachedFile(void* data, char* filename);
	// BW1W120 0083ab70 BW1M119 0112cb90 (LHCombined Release)
	static void ProcessCache();

	// Non-virtual methods

	// BW1W120 00839970 BW1M119 011281e0 (LHCombined Release)
	void Release();
	// BW1W120 00839980 BW1M119 010281a0 (LHCombined Release)
	float SetTransform(LHMatrix* bones, LH3DMesh* mesh, long time, LHMatrix& transform);
	// BW1W120 0083a6a0 BW1M119 0101f950 (LHCombined Release)
	LH3DAnimFrame** GetListPtrFrames();
	// BW1W120 0083add0 BW1M119 01033790 (LHCombined Release)
	int GetIndexInCache();
	// BW1W120 00839bc0 BW1M119 0100ba50 (LHCombined Release)
	void CombineTransform(LHMatrix* bones, long time, float weight, bool32_t first);
	// BW1W120 0083a300 BW1M119 011603e0 (LHCombined Release)
	void UnScale(LH3DMesh* mesh);
	// BW1W120 0083a490 BW1M119 01061f90 (LHCombined Release)
	void UnScale(long* parents, long count);
	// BW1W120 0083a610 BW1M119 010c13a0 (LHCombined Release)
	void SetPtrs();
	// BW1W120 0083a950 BW1M119 0111c870 (LHCombined Release)
	void LoadFromCache();
	// BW1W120 0083abf0 BW1M119 010c09f0 (LHCombined Release)
	void SetListPtrFrame(LH3DAnimFrame** frames);
	// BW1W120 0083ac00 BW1M119 010c0f90 (LHCombined Release)
	void UpdatePartialPtr();
	// BW1W120 inlined BW1M119 01018c60
	uint32_t IsCyclic() const { return Flags & LH3D_ANIM_FLAG_CYCLIC; }
};

#define LH3D_ANIM_CACHED_HEADER_SIZE offsetof(LH3DAnim, LastUsedTime)

// BW1W120 0083ac70 BW1M119 010c0230 (LHCombined Release)
void SetTransformSpecial(LH3DAnim* anim, LHMatrix* bones, long time, LHMatrix& transform);

#endif /* BW1_DECOMP_LH3D_ANIM_INCLUDED_H */
