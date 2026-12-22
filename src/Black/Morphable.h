#ifndef BW1_DECOMP_MORPHABLE_INCLUDED_H
#define BW1_DECOMP_MORPHABLE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For int32_t, uint32_t, uint8_t, uintptr_t */

#include <Lionhead/LH3DLib/development/LH3DAnim.h> /* For struct LH3DAnimSet */
#include <Lionhead/LH3DLib/development/LHPoint.h>  /* For struct LHPoint */
#include <Lionhead/LHFile/ver3.0/LHReleasedFile.h> /* For struct LHReleasedFile */
#include <re_common.h>                             /* For bool32_t */

#include "DrawingObject.h" /* For struct DrawingObject */
#include "GJUtils.h"       /* For boundf */
#include "Name.h"          /* For struct Name */

// Forward Declares

struct AnimInfo;
struct CAnim;
struct CFrame;
struct HairGroup;
class LH3DComplexObject;
struct LH3DMesh;
struct LH3DObjectHair;
class LHFile;
struct LHMatrix;
struct LH3DMaterial;

#define MORPHABLE_ANIM_SET_COUNT       6
#define MORPHABLE_CYCLE_COUNT          4
#define MORPHABLE_HAIR_GROUP_COUNT     8
#define MORPHABLE_SOUND_EFFECT_COUNT   16
#define MORPHABLE_FILE_VERSION         6
#define MORPHABLE_HAIR_ALPHA_REFERENCE 50

#define MORPHABLE_MESH_PATH         "data\\creaturemesh\\"
#define MORPHABLE_FEMALE_MESH_PATH  "data\\misc\\bunny.l3d"
#define MORPHABLE_MESH_EXTENSION    ".L3D"
#define MORPHABLE_HAIR_TEXTURE_PATH "data\\c_ape_hair.raw"
#define MORPHABLE_ANIM_DIRECTORY    "\\creatureanim\\"
#define MORPHABLE_ANIM_EXTENSION    ".ANM"

enum MORPHABLE_MESH
{
	MORPHABLE_MESH_MORPHED = 0,
	MORPHABLE_MESH_BASE = 1,
	MORPHABLE_MESH_EVIL = 2,
	MORPHABLE_MESH_GOOD = 3,
	MORPHABLE_MESH_THIN = 4,
	MORPHABLE_MESH_FAT = 5,
	MORPHABLE_MESH_WEAK = 6,
	MORPHABLE_MESH_STRONG = 7,
	MORPHABLE_MESH_COUNT = 8,
};

#define MORPHABLE_MORPH_THRESHOLD     0.03f
#define MORPHABLE_TEXTURE_BLEND_SCALE 256.0f

enum MORPHABLE_TYPE
{
	MORPHABLE_TYPE_CREATURE = 0,
	MORPHABLE_TYPE_HAND = 1,
};

struct MorphableSoundEffect
{
	float Fraction;
	long  Sound;
	long  Param;
	bool  Flag;
};

// BW1W120 00d3f008
extern LH3DMaterial* HairMaterial;

class Morphable : public DrawingObject
{
public:
	void*                Owner;
	uint8_t              field_0x8;
	uint8_t              field_0x9;
	uint8_t              field_0xa;
	uint8_t              field_0xb;
	LHReleasedFile       file;
	LHPoint              position;
	float                Heading;
	MORPHABLE_TYPE       Type;
	float                MeshSize;
	float                Size1;
	float                Size2;
	int                  CurrentMesh;
	float                EvilGood;
	float                MorphedEvilGood;
	float                ThinFat;
	float                MorphedThinFat;
	float                WeakStrong;
	float                MorphedWeakStrong;
	LH3DMesh*            meshes[MORPHABLE_MESH_COUNT];
	Name                 names[MORPHABLE_MESH_COUNT];
	LH3DAnimSet          AnimSets[MORPHABLE_ANIM_SET_COUNT];
	LH3DAnimSound*       Sounds[LH3D_ANIM_SET_ANIM_COUNT];
	MorphableSoundEffect SoundEffects[MORPHABLE_SOUND_EFFECT_COUNT];
	int                  NumSoundEffects;
	int                  NumBoneMatrices;
	bool32_t             Inactive;
	CAnim*               CycleAnim[MORPHABLE_CYCLE_COUNT];
	long                 CycleTime[MORPHABLE_CYCLE_COUNT];
	float                CycleWeight[MORPHABLE_CYCLE_COUNT];
	LHMatrix*            TransformedMatrices;
	LHMatrix*            BaseMatrices;
	LHMatrix*            InverseBaseMatrices;
	CFrame*              frame;
	int32_t              HairGroupCount;
	HairGroup*           HairGroups[MORPHABLE_HAIR_GROUP_COUNT];
	bool32_t             HairVisible;
	LH3DObjectHair*      L3dHairGroup;
	LH3DComplexObject*   DynamicShadow;
	uint32_t             SoundHitter;

	// Override methods

	// BW1W120 00617eb0 BW1M119 01111500
	virtual void SetAnimTime(long anim, long time);
	// BW1W120 00618360 BW1M119 01110b70
	virtual uint32_t LoadBase(char* filename);
	virtual void     SetSize(float size) = 0;
	// BW1W120 00619100 BW1M119 0110fba0
	virtual void MorphAnims();
	// BW1W120 00619500 BW1M119 0110f960
	virtual void     MorphTexture();
	virtual void     UpdateTime(int time) = 0;
	virtual void     PrepareForDrawing() = 0;
	virtual uint32_t AddForDrawing() = 0;
	virtual uint32_t LoadBinary(char* filename, bool32_t start_creation) = 0;
	virtual uint32_t SaveBinary(char* filename) = 0;

	// Destructor

	// BW1W120 006171a0 BW1M119 01112650
	~Morphable();

	// Non-virtual methods

	// BW1W120 00617310 BW1M119 01112440
	void MorphInit(LHPoint& point, long type, void* owner);
	// BW1W120 00617470 BW1M119 01112360
	uint32_t AddHairGroup();
#ifndef VERSION_BW1W100
	// BW1W120 006174f0 BW1M119 null
	void RemoveHairGroup(int group);
	// BW1W120 006175c0 BW1M119 null
	void ToggleHair();
#endif
	// BW1W120 00617620 BW1M119 01112090
	void SelectMesh(long mesh);
	// BW1W120 006177e0 BW1M119 01112010
	void SetActive();
#ifndef VERSION_BW1W100
	// BW1W120 00617810 BW1M119 null
	void SetInactive();
	// BW1W120 00617860 BW1M119 null
	void SetCycleAnim(long anim_index);
	// BW1W120 006178a0 BW1M119 null
	CAnim* GetCycleAnim(long anim_index);
#endif
	// BW1W120 006178c0 BW1M119 01111e80
	void AddSoundEvent(float fraction, long sound, int param, bool flag);
	// BW1W120 00617ae0 BW1M119 011116d0
	uint32_t ReadBinary(LHFile* file, AnimInfo* info_1, AnimInfo* info_2);
	// BW1W120 00617ee0 BW1M119 01111220
	void ReadExtraDataBinary(LHFile* file, AnimInfo* info_1, AnimInfo* info_2, long version);
	// BW1W120 00617dc0 BW1M119 011115b0
	void LoadAllAndClose();
	// BW1W120 00618150 BW1M119 01110fb0
	void WriteBinary(LHFile* file, long anim_count);
	// BW1W120 006186b0 BW1M119 011109f0
	uint32_t LoadExtraTexture();
	// BW1W120 00618720 BW1M119 01110510
	uint32_t LoadMesh(char* filename, long mesh);
	// BW1W120 00618ac0 BW1M119 null
	uint32_t LoadAnim(char* filename, long set, long anim, AnimInfo* info, long category, long index, bool32_t check);
	// BW1W120 00618b40 BW1M119 null
	void ResetAnimSets();
	// BW1W120 006182f0 BW1M119 01110f20
	void SetPos(const LHPoint& pos);
	// BW1W120 00617970 BW1M119 01111d40
	void CheckSounds(long anim, long old_time, long new_time);
	// BW1W120 00617a10 BW1M119 01111c30
	long AdvanceCyclic(long anim, long time, long delta);
	// BW1W120 00617a80 BW1M119 01111b50
	long AdvanceSimple(long anim, long time, long delta);
#ifndef VERSION_BW1W100
	// BW1W120 00617ac0 BW1M119 null
	long AdvanceNone(long anim, long time, long delta);
	// BW1W120 00617ad0 BW1M119 null
	long AdvanceReset(long anim, long time, long delta);
#endif
	// BW1W120 00618c40 BW1M119 0107bcd0
	void UpdateMorphing();
	// BW1W120 00618d10 BW1M119 01110080
	void MorphVertices();
	// BW1W120 00619650 BW1M119 01086c40
	CAnim* GetAnim(long anim, long option);
	// BW1W120 00619690 BW1M119 01086830
	CAnim* GetSetAnim(long anim, long set, long option);
	// BW1W120 inlined BW1M119 01095450
	LHPoint& GetPos() { return position; }
	// BW1W120 inlined BW1M119 010898e0
	LH3DComplexObject* Get3DObject() { return DynamicShadow; }
	// BW1W120 inlined BW1M119 010cddf0
	LHMatrix* GetMatrixBuffer() { return TransformedMatrices; }
	// BW1W120 inlined BW1M119 013e2420
	float GetHeading() { return Heading; }
	// BW1W120 inlined BW1M119 01231c70
	float GetSize() { return Size1; }
	// BW1W120 inlined BW1M119 012031e0
	float GetEvilGood() { return EvilGood; }
	// BW1W120 inlined BW1M119 01203220
	float GetWeakStrong() { return WeakStrong; }
	// BW1W120 inlined BW1M119 01203260
	float GetThinFat() { return ThinFat; }
	// BW1W120 inlined BW1M119 01296e80
	int GetNumBones() { return NumBoneMatrices; }
	// BW1W120 inlined BW1M119 011effa0
	LH3DMesh* GetMesh() { return meshes[CurrentMesh]; }
	// BW1W120 inlined BW1M119 inlined
	void SetEvilGood(float value) { EvilGood = boundf(-1.0f, value, 1.0f); }
	// BW1W120 inlined BW1M119 inlined
	void SetWeakStrong(float value) { WeakStrong = boundf(-1.0f, value, 1.0f); }
	// BW1W120 inlined BW1M119 inlined
	void SetThinFat(float value) { ThinFat = boundf(-1.0f, value, 1.0f); }
};

// Free functions

// BW1W120 00617140 BW1M119 01112840
void morphable_error(char* message, char* detail);

#endif /* BW1_DECOMP_MORPHABLE_INCLUDED_H */
