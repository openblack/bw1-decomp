#include "GameTimeConstants.h"
#include "ColourConstants.h" /* For White */
#include "Morphable.h"

#include <math.h>    /* For fabsf */
#include <stdio.h>   /* For sprintf */
#include <string.h>  /* For strcat, strcpy */
#include <windows.h> /* For min */

#include <Lionhead/LH3DLib/development/CAnim.h>             /* For struct CAnim */
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h> /* For LH3DComplexObject */
#include <Lionhead/LH3DLib/development/LH3DHair.h>          /* For struct LH3DHair */
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMapCoords.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For LH3D_BLEND3, SquareRoot */
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>
#include <Lionhead/LH3DLib/development/LHMatrixHelpers.h> /* For SetBlend */
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>       /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DObjectHair.h> /* For LH3DObjectHair */
#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h> /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>    /* For NEW */

#include "Creature3D.h"       /* For LH3DCreature */
#include "CreatureAnimInfo.h" /* For AnimInfo */
#include "CreaturePhysical.h" /* For CreaturePhysical::CreatingFemale */
#include "FrontEnd.h"         /* For FrontEnd::SetCursorOn */

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) < 787 ? 0 : (line) < 965 ? 8 : 16))
#endif

inline uint32_t LHFile::GetSegmentPosition()
{
	if (!SegmentOpenFlag)
	{
		return LH_ERROR;
	}
	return CurrentFileOffset - SegmentOffset;
}

inline void LHFile::SeekSegment(int offset)
{
	if (FileMode == LH_FILE_READ_ONLY && SegmentOpenFlag && offset < SegmentSize)
	{
		SetLHFilePointer(SegmentName, offset);
	}
}

static char MorphableErrorText[256];

LH3DAnimSet::LH3DAnimSet()
{
	for (int i = 0; i < LH3D_ANIM_SET_ANIM_COUNT; i++)
	{
		loaded[i] = LH3D_ANIM_LOAD_STATE_NONE;
		offset[i] = 0;
		anims[i] = NULL;
	}
}

LH3DAnimSet::~LH3DAnimSet()
{
	for (int i = 0; i < LH3D_ANIM_SET_ANIM_COUNT; i++)
	{
		if (anims[i] != NULL)
		{
			delete anims[i];
		}
	}
}

void morphable_error(char* message, char* detail)
{
	strcpy(MorphableErrorText, message);
	strcat(MorphableErrorText, detail);
}

Morphable::~Morphable()
{
	DynamicShadow->Release();
	delete L3dHairGroup;
	for (int i = 0; i < MORPHABLE_MESH_COUNT; i++)
	{
		if (meshes[i] != NULL)
		{
			meshes[i]->Release();
			meshes[i] = NULL;
		}
	}
	if (TransformedMatrices != NULL)
	{
		delete[] TransformedMatrices;
	}
	if (BaseMatrices != NULL)
	{
		delete[] BaseMatrices;
	}
	if (InverseBaseMatrices != NULL)
	{
		delete[] InverseBaseMatrices;
	}
	for (int anim = 0; anim < LH3D_ANIM_SET_ANIM_COUNT; anim++)
	{
		LH3DAnimSound* sound = Sounds[anim];
		while (sound != NULL)
		{
			LH3DAnimSound* old = sound;
			sound = sound->Next;
			delete old;
		}
	}
	for (int group = 0; group < HairGroupCount; group++)
	{
		HairGroup* hairGroup = HairGroups[group];
		if (hairGroup != NULL)
		{
			if (hairGroup->Hairs != NULL)
			{
				delete[] hairGroup->Hairs;
			}
			delete hairGroup;
		}
		HairGroups[group] = NULL;
	}
}

void Morphable::MorphInit(LHPoint& point, long type, void* owner)
{
	DynamicShadow = (LH3DComplexObject*)LH3DObject::Create(LH3DObject::COMPLEX);
	DynamicShadow->SetDynamicLighting(true);
	Owner = owner;
	L3dHairGroup = NEW(110) LH3DObjectHair;
	L3dHairGroup->Init(0, NULL);
	DynamicShadow->hair = L3dHairGroup;
	NumBoneMatrices = 0;
	position.Set(point);
	Type = (MORPHABLE_TYPE)type;
	Inactive = true;
	Heading = 0.0f;
	MorphedEvilGood = 0.0f;
	EvilGood = 0.0f;
	MorphedThinFat = 0.0f;
	ThinFat = 0.0f;
	MorphedWeakStrong = 0.0f;
	WeakStrong = 0.0f;
	MeshSize = 0.0f;
	HairVisible = true;
	HairGroupCount = 0;
	Size1 = 1.0f;
	CurrentMesh = -1;
	frame = NULL;
	BaseMatrices = NULL;
	InverseBaseMatrices = NULL;
	TransformedMatrices = NULL;
	for (int i = 0; i < MORPHABLE_MESH_COUNT; i++)
	{
		meshes[i] = NULL;
		names[i].string[0] = '\0';
	}
	for (int cycle = 0; cycle < MORPHABLE_CYCLE_COUNT; cycle++)
	{
		CycleAnim[cycle] = NULL;
		CycleTime[cycle] = 0;
		CycleWeight[cycle] = 0.0f;
	}
	for (int anim = 0; anim < LH3D_ANIM_SET_ANIM_COUNT; anim++)
	{
		Sounds[anim] = NULL;
	}
	NumSoundEffects = 0;
	CycleWeight[0] = 1.0f;
	SoundHitter = 0;
}

uint32_t Morphable::AddHairGroup()
{
	if (HairGroupCount < MORPHABLE_HAIR_GROUP_COUNT)
	{
		HairGroups[HairGroupCount] = NEW(155) HairGroup;
		HairGroups[HairGroupCount]->Init(20);
		HairGroupCount++;
		L3dHairGroup->Init(HairGroupCount, HairGroups);
		DynamicShadow->hair = L3dHairGroup;
		return true;
	}
	return false;
}

#ifndef VERSION_BW1W100
void Morphable::RemoveHairGroup(int group)
{
	HairGroup* hairGroup = HairGroups[group];
	if (hairGroup != NULL)
	{
		if (hairGroup->Hairs != NULL)
		{
			delete[] hairGroup->Hairs;
		}
		delete hairGroup;
	}
	HairGroups[group] = NULL;
	HairGroupCount--;
	if (HairGroupCount != 0)
	{
		HairGroups[group] = HairGroups[HairGroupCount];
	}
	L3dHairGroup->Init(HairGroupCount, HairGroups);
	if (HairGroupCount == 0)
	{
		DynamicShadow->hair = NULL;
	}
}

void Morphable::ToggleHair()
{
	HairVisible ^= true;
	for (int group = 0; group < HairGroupCount; group++)
	{
		if (HairVisible)
		{
			HairGroups[group]->Visible = HairGroups[group]->NumSegments != 0;
		}
		else
		{
			HairGroups[group]->Visible = false;
		}
	}
}

#endif

void Morphable::SelectMesh(long mesh)
{
	if (meshes[mesh] != NULL)
	{
		CurrentMesh = mesh;
	}
	if (CurrentMesh == MORPHABLE_MESH_MORPHED)
	{
		MorphAnims();
		if (DynamicShadow != NULL)
		{
			LHMatrix matrix;
			matrix.Translation(position);
			DynamicShadow->SetMesh(GetMesh(), NULL, NULL);
			DynamicShadow->matrix = matrix;
			DynamicShadow->BoneMatrices = TransformedMatrices;
		}
	}
	else
	{
		LHMatrix matrix;
		matrix.SetIdentity();
		LH3DAnim::SetTransform(BaseMatrices, GetMesh(), matrix);
		for (int bone = 0; bone < NumBoneMatrices; bone++)
		{
			InverseBaseMatrices[bone].SetInverse(BaseMatrices[bone]);
		}
		CAnim* anim = GetAnim(0, 0);
		if (anim != NULL)
		{
			frame = anim->frames[0];
		}
	}
}

void Morphable::SetActive()
{
	Inactive = false;
	if (Type == MORPHABLE_TYPE_HAND)
	{
		LHSystem::GetMouse().SetCursor(NULL, LH_MOUSE_IMAGE_TYPE_HIDDEN, false);
	}
}

#ifndef VERSION_BW1W100
void Morphable::SetInactive()
{
	Inactive = true;
	CycleTime[0] = 0;
	CycleWeight[0] = 1.0f;
	for (int cycle = 1; cycle < MORPHABLE_CYCLE_COUNT; cycle++)
	{
		CycleAnim[cycle] = NULL;
		CycleWeight[cycle] = 0.0f;
	}
	if (Type == MORPHABLE_TYPE_HAND)
	{
		FrontEnd::SetCursorOn();
	}
}

void Morphable::SetCycleAnim(long anim_index)
{
	if (anim_index == -1)
	{
		CycleAnim[0] = NULL;
		return;
	}
	CycleAnim[0] = GetAnim(anim_index, 0);
	CycleWeight[0] = 1.0f;
}

CAnim* Morphable::GetCycleAnim(long anim_index)
{
	if (anim_index == -1)
	{
		return NULL;
	}
	return GetAnim(anim_index, 0);
}

#endif

void Morphable::AddSoundEvent(float fraction, long sound, int param, bool flag)
{
	if (NumSoundEffects == MORPHABLE_SOUND_EFFECT_COUNT)
	{
		return;
	}
	int      index = 0;
	bool32_t found = false;
	while (index < NumSoundEffects && found == false)
	{
		if (fraction > SoundEffects[index].Fraction)
		{
			index++;
		}
		else
		{
			found = true;
		}
	}
	for (int move = NumSoundEffects; move > index; move--)
	{
		SoundEffects[move] = SoundEffects[move - 1];
	}
	MorphableSoundEffect* effect = &SoundEffects[index];
	effect->Fraction = fraction;
	effect->Sound = sound;
	effect->Param = param;
	effect->Flag = flag;
	NumSoundEffects++;
}

void Morphable::CheckSounds(long anim, long old_time, long new_time)
{
	if (old_time == new_time)
	{
		return;
	}
	for (LH3DAnimSound* sound = Sounds[anim]; sound != NULL; sound = sound->Next)
	{
		if (sound->Frame >= old_time && sound->Frame < new_time)
		{
			switch (sound->Type)
			{
			case LH3D_ANIM_SOUND_TYPE_SOUND:
			case LH3D_ANIM_SOUND_TYPE_GENERIC_SOUND:
				AddSoundEvent((float)(sound->Frame - old_time) / (new_time - old_time), sound->Sound, sound->Variation,
				              sound->Type == LH3D_ANIM_SOUND_TYPE_GENERIC_SOUND);
				break;
			case LH3D_ANIM_SOUND_TYPE_HAIR:
				HairGroups[sound->Sound]->Visible = sound->Variation == 0;
				break;
			}
		}
	}
}

long Morphable::AdvanceCyclic(long anim, long time, long delta)
{
	CAnim* cAnim = GetAnim(anim, 0);
	long   newTime = time + delta;
	if (delta == 0)
	{
		return time;
	}
	CheckSounds(anim, time, newTime);
	if (newTime >= cAnim->Duration)
	{
		newTime -= cAnim->Duration;
		if (newTime > 0)
		{
			CheckSounds(anim, time - cAnim->Duration, newTime);
		}
	}
	if (newTime >= cAnim->Duration)
	{
		newTime = cAnim->Duration - 1;
	}
	return newTime;
}

long Morphable::AdvanceSimple(long anim, long time, long delta)
{
	CAnim* cAnim = GetAnim(anim, 0);
	long   newTime = min(cAnim->Duration, time + delta);
	CheckSounds(anim, time, newTime);
	return newTime;
}

#ifndef VERSION_BW1W100
long Morphable::AdvanceNone(long anim, long time, long delta)
{
	return 0;
}

long Morphable::AdvanceReset(long anim, long time, long delta)
{
	return 0;
}
#endif

uint32_t Morphable::ReadBinary(LHFile* file, AnimInfo* info_1, AnimInfo* info_2)
{
	char name[32];
	char unused[32];

	long version = file->ReadLong();
	if (version < 4)
	{
		file->GetSegmentData(name, sizeof(name), -1);
		if (!LoadBase(name))
		{
			return false;
		}
		if (!AnimSets[1].ReadBinaryOld(file, info_1, info_2))
		{
			return false;
		}
		for (int mesh = 2; mesh < MORPHABLE_ANIM_SET_COUNT; mesh++)
		{
			file->GetSegmentData(name, sizeof(name), -1);
			if (name[0] != '\0')
			{
				if (!LoadMesh(name, mesh))
				{
					return false;
				}
				if (!AnimSets[mesh].ReadBinaryOld(file, info_1, info_2))
				{
					return false;
				}
			}
		}
		if (version > 1)
		{
			for (int mesh = MORPHABLE_ANIM_SET_COUNT; mesh < MORPHABLE_MESH_COUNT; mesh++)
			{
				file->GetSegmentData(name, sizeof(name), -1);
				if (name[0] != '\0' && !LoadMesh(name, mesh))
				{
					return false;
				}
			}
		}
		if (version > 0)
		{
			long count = file->ReadLong();
			for (int group = 0; group < count; group++)
			{
				AddHairGroup();
				HairGroups[group]->ReadBinary(file);
			}
		}
		ReadExtraDataBinary(file, info_1, info_2, version);
		if (version > 2)
		{
			file->GetSegmentData(unused, sizeof(unused), -1);
		}
	}
	else
	{
		file->GetSegmentData(name, sizeof(name), -1);
		if (!LoadBase(name))
		{
			return false;
		}
		for (int mesh = 2; mesh < MORPHABLE_MESH_COUNT; mesh++)
		{
			file->GetSegmentData(name, sizeof(name), -1);
			if (name[0] != '\0' && !LoadMesh(name, mesh))
			{
				return false;
			}
		}
		if (!AnimSets[1].ReadBinaryNew(file, info_1, info_2))
		{
			return false;
		}
		for (int set = 2; set < MORPHABLE_ANIM_SET_COUNT; set++)
		{
			if (meshes[set] != NULL && !AnimSets[set].ReadBinaryNew(file, info_1, info_2))
			{
				return false;
			}
		}
		if (version > 4)
		{
			SoundHitter = file->ReadLong();
		}
		long count = file->ReadLong();
		for (int group = 0; group < count; group++)
		{
			AddHairGroup();
			HairGroups[group]->ReadBinary(file);
		}
		ReadExtraDataBinary(file, info_1, info_2, version);
		if (version < 6)
		{
			file->GetSegmentData(unused, sizeof(unused), -1);
		}
	}
	LoadExtraTexture();
	return true;
}

void Morphable::LoadAllAndClose()
{
	for (int set = 1; set < MORPHABLE_ANIM_SET_COUNT; set++)
	{
		for (int anim = 0; anim < LH3D_ANIM_SET_ANIM_COUNT; anim++)
		{
			if (AnimSets[set].loaded[anim] == LH3D_ANIM_LOAD_STATE_IN_FILE)
			{
				file.SeekSegment(AnimSets[set].offset[anim]);
				AnimSets[set].anims[anim] = NEW(541) CAnim;
				AnimSets[set].anims[anim]->ReadBinary(&file);
				AnimSets[set].loaded[anim] = LH3D_ANIM_LOAD_STATE_LOADED;
			}
		}
	}
	file.CloseSegment();
	file.Close();
}

void Morphable::SetAnimTime(long anim, long time)
{
	for (int set = 0; set < MORPHABLE_ANIM_SET_COUNT; set++)
	{
		CAnim* cAnim = GetSetAnim(anim, set, 0);
		if (cAnim != NULL)
		{
			cAnim->Duration = time;
		}
	}
}

void Morphable::ReadExtraDataBinary(LHFile* file, AnimInfo* info_1, AnimInfo* info_2, long version)
{
	int           index = 0;
	LH3DCreature* creature = dynamic_cast<LH3DCreature*>(this);
	for (int category = 0; category < info_2->CategoryCount; category++)
	{
		for (int anim = 0; anim < info_2->Categories[category].AnimationCount; anim++)
		{
			if (category < info_1->CategoryCount && anim < info_1->Categories[category].AnimationCount &&
			    AnimSets[1].loaded[index] != LH3D_ANIM_LOAD_STATE_NONE)
			{
				long more = file->ReadLong();
				while (more != 0)
				{
					LH3D_ANIM_SOUND_TYPE type;
					if (version == 0)
					{
						type = LH3D_ANIM_SOUND_TYPE_SOUND;
					}
					else
					{
						type = (LH3D_ANIM_SOUND_TYPE)file->ReadLong();
					}
					long frame = file->ReadLong();
					long sound = file->ReadLong();
					int  variation = file->ReadLong();
					more = file->ReadLong();
					if (version > 4)
					{
						Sounds[index] = NEW(634) LH3DAnimSound(frame, sound, variation, Sounds[index], type);
					}
				}
				if (info_2->Categories[category].AnimationType[anim] & AnimInfoType_D)
				{
					for (int set = 1; set < MORPHABLE_ANIM_SET_COUNT; set++)
					{
						if (AnimSets[set].loaded[index] == LH3D_ANIM_LOAD_STATE_IN_FILE)
						{
							AnimSets[set].loaded[index] = LH3D_ANIM_LOAD_STATE_NONE;
						}
						else if (AnimSets[set].loaded[index] == LH3D_ANIM_LOAD_STATE_LOADED)
						{
							AnimSets[set].loaded[index] = LH3D_ANIM_LOAD_STATE_NONE;
							if (AnimSets[set].anims[index] != NULL)
							{
								delete AnimSets[set].anims[index];
							}
							AnimSets[set].anims[index] = NULL;
						}
					}
					LH3DAnimSound* sound = Sounds[index];
					while (sound != NULL)
					{
						LH3DAnimSound* old = sound;
						sound = sound->Next;
						delete old;
					}
					Sounds[index] = NULL;
				}
			}
			index++;
		}
	}
}

void Morphable::WriteBinary(LHFile* file, long anim_count)
{
	file->WriteLong(MORPHABLE_FILE_VERSION);
	for (int mesh = 1; mesh < MORPHABLE_MESH_COUNT; mesh++)
	{
		file->WriteSegmentData(names[mesh].string, sizeof(names[mesh].string));
	}
	for (int set = 1; set < MORPHABLE_ANIM_SET_COUNT; set++)
	{
		if (names[set].string[0] != '\0')
		{
			AnimSets[set].WriteBinary(file, anim_count, GetSetAnim(0, set, 0));
		}
	}
	file->WriteLong(SoundHitter);
	file->WriteLong(HairGroupCount);
	for (int group = 0; group < HairGroupCount; group++)
	{
		HairGroups[group]->WriteBinary(file);
	}
	for (int anim = 0; anim < LH3D_ANIM_SET_ANIM_COUNT; anim++)
	{
		if (AnimSets[1].anims[anim] != NULL)
		{
			LH3DAnimSound* sound = Sounds[anim];
			file->WriteLong(sound != NULL);
			while (sound != NULL)
			{
				file->WriteLong(sound->Type);
				file->WriteLong(sound->Frame);
				file->WriteLong(sound->Sound);
				file->WriteLong(sound->Variation);
				file->WriteLong(sound->Next != NULL);
				sound = sound->Next;
			}
		}
	}
}

void Morphable::SetPos(const LHPoint& pos)
{
	position.x = pos.x;
	position.y = pos.y;
	position.z = pos.z;
	position.y = LH3DIsland::GetAltitude(position);
}

uint32_t Morphable::LoadBase(char* filename)
{
	char     path[64];
	uint32_t length;
	uint32_t read;

#ifdef VERSION_BW1WCI
	if (CreaturePhysical::CreatingFemale)
	{
		strcpy(path, MORPHABLE_FEMALE_MESH_PATH);
	}
	else
#endif
	{
		strcpy(path, MORPHABLE_MESH_PATH);
		strcat(path, filename);
		strcat(path, MORPHABLE_MESH_EXTENSION);
	}
	if (LHFileLength(path, &length) != LH_FILE_RESULT_OK)
	{
		morphable_error("Can't open town : ", path);
		return false;
	}
	void* data = LH3DMem::Alloc(length);
	LHLoadData(path, data, length, &read);
	for (int mesh = 0; mesh < 2; mesh++)
	{
		LH3DMesh* newMesh = LH3DMesh::Create(data, false);
		if (newMesh != NULL)
		{
			if (newMesh->GetSubmeshCount() != 1)
			{
				morphable_error("House count not 1 : ", path);
				LH3DMem::Free(data);
				newMesh->Release();
				return false;
			}
			if (meshes[mesh] != NULL)
			{
				meshes[mesh]->Release();
			}
			meshes[mesh] = newMesh;
			strcpy(names[MORPHABLE_MESH_BASE].string, filename);
		}
		else
		{
			morphable_error("Mesh file invalid : ", path);
			LH3DMem::Free(data);
			return false;
		}
	}
	LH3DMem::Free(data);
	NumBoneMatrices = meshes[MORPHABLE_MESH_BASE]->GetListPtrSubmesh()[0]->NumBones;
	if (TransformedMatrices != NULL)
	{
		delete[] TransformedMatrices;
	}
	if (BaseMatrices != NULL)
	{
		delete[] BaseMatrices;
	}
	if (InverseBaseMatrices != NULL)
	{
		delete[] InverseBaseMatrices;
	}
	TransformedMatrices = NEW(787) LHMatrix[NumBoneMatrices];
	BaseMatrices = NEW(788) LHMatrix[NumBoneMatrices];
	InverseBaseMatrices = NEW(789) LHMatrix[NumBoneMatrices];
	LHMatrix matrix;
	matrix.SetIdentity();
	MeshSize = LH3DAnim::SetTransform(BaseMatrices, meshes[MORPHABLE_MESH_BASE], matrix);
	for (int bone = 0; bone < NumBoneMatrices; bone++)
	{
		InverseBaseMatrices[bone].SetInverse(BaseMatrices[bone]);
	}
	return true;
}

uint32_t Morphable::LoadExtraTexture()
{
	static LH3DTexture* texture = NULL;

	if (texture != NULL)
	{
		return false;
	}
	texture =
		LH3DTexture::Create(MORPHABLE_HAIR_TEXTURE_PATH, LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, -1, NULL);
	if (texture == NULL)
	{
		return false;
	}
	if (HairMaterial != NULL)
	{
		delete HairMaterial;
	}
	HairMaterial = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_TEXTURED_CHROMA, texture);
	if (HairMaterial == NULL)
	{
		return false;
	}
	HairMaterial->AlphaReference = MORPHABLE_HAIR_ALPHA_REFERENCE;
	return true;
}

LH3DMaterial* HairMaterial = NULL;

uint32_t Morphable::LoadMesh(char* filename, long mesh)
{
	char     path[64];
	char     message[128];
	uint32_t length;
	uint32_t read;
	bool32_t dontCareAboutTexture = false;

#ifdef VERSION_BW1WCI
	if (CreaturePhysical::CreatingFemale)
	{
		strcpy(path, MORPHABLE_FEMALE_MESH_PATH);
	}
	else
#endif
	{
		strcpy(path, MORPHABLE_MESH_PATH);
		strcat(path, filename);
		strcat(path, MORPHABLE_MESH_EXTENSION);
	}
	if (LHFileLength(path, &length) != LH_FILE_RESULT_OK)
	{
		morphable_error("Can't open town : ", path);
		return false;
	}
	void* data = LH3DMem::Alloc(length);
	LHLoadData(path, data, length, &read);
	switch (mesh)
	{
	case MORPHABLE_MESH_THIN:
	case MORPHABLE_MESH_FAT:
	case MORPHABLE_MESH_WEAK:
	case MORPHABLE_MESH_STRONG:
		dontCareAboutTexture = true;
		break;
	}
	LH3DMesh* newMesh = LH3DMesh::Create(data, dontCareAboutTexture);
	if (newMesh != NULL)
	{
		if (newMesh->GetSubmeshCount() != 1)
		{
			morphable_error("House count not 1 : ", path);
			LH3DMem::Free(data);
			newMesh->Release();
			return false;
		}
		if (newMesh->GetListPtrSubmesh()[0]->NumBones != meshes[MORPHABLE_MESH_BASE]->GetListPtrSubmesh()[0]->NumBones)
		{
			morphable_error("Bone count does not match base bone count : ", path);
			LH3DMem::Free(data);
			newMesh->Release();
			return false;
		}
		if (newMesh->GetListPtrSubmesh()[0]->GetPrimitiveCount() !=
		    meshes[MORPHABLE_MESH_BASE]->GetListPtrSubmesh()[0]->GetPrimitiveCount())
		{
			morphable_error("Room count does not match base room count : ", path);
			LH3DMem::Free(data);
			newMesh->Release();
			return false;
		}
		for (int primitive = 0; primitive < newMesh->GetListPtrSubmesh()[0]->GetPrimitiveCount(); primitive++)
		{
			LH3DPrimitive* newPrimitive = newMesh->GetListPtrSubmesh()[0]->GetListPtrPrimitive()[primitive];
			LH3DPrimitive* basePrimitive =
				meshes[MORPHABLE_MESH_BASE]->GetListPtrSubmesh()[0]->GetListPtrPrimitive()[primitive];
			if (dontCareAboutTexture)
			{
				newPrimitive->GetMaterial()->texture = basePrimitive->GetMaterial()->texture;
			}
			if (newPrimitive->GetVerticesCount() != basePrimitive->GetVerticesCount())
			{
				sprintf(message,
				        "Vertex count is %d but base mesh has count of %d : ", newPrimitive->GetVerticesCount(),
				        basePrimitive->GetVerticesCount());
				morphable_error(message, path);
				LH3DMem::Free(data);
				newMesh->Release();
				return false;
			}
			if (newPrimitive->GetTriangleCount() != basePrimitive->GetTriangleCount())
			{
				morphable_error("Triangle count does not match base triangle count : ", path);
				LH3DMem::Free(data);
				newMesh->Release();
				return false;
			}
		}
		if (meshes[mesh] != NULL)
		{
			meshes[mesh]->Release();
		}
		meshes[mesh] = newMesh;
		strcpy(names[mesh].string, filename);
	}
	else
	{
		morphable_error("Mesh file invalid : ", path);
		LH3DMem::Free(data);
		return false;
	}
	LH3DMem::Free(data);
	LHMatrix matrix;
	matrix.SetIdentity();
	LH3DAnim::SetTransform(BaseMatrices, meshes[mesh], matrix);
	for (int bone = 0; bone < NumBoneMatrices; bone++)
	{
		InverseBaseMatrices[bone].SetInverse(BaseMatrices[bone]);
	}
	return true;
}

#ifndef VERSION_BW1W100
uint32_t Morphable::LoadAnim(char* filename, long set, long anim, AnimInfo* info, long category, long index,
                             bool32_t check)
{
	return AnimSets[set].LoadAnim(filename, anim, info, category, index, check, frame, GetMesh(), BaseMatrices,
	                              InverseBaseMatrices, AnimSets, set, NumBoneMatrices);
}

void Morphable::ResetAnimSets()
{
	for (int set = 0; set < MORPHABLE_ANIM_SET_COUNT; set++)
	{
		if (set == MORPHABLE_MESH_EVIL || set == MORPHABLE_MESH_GOOD || set == MORPHABLE_MESH_THIN ||
		    set == MORPHABLE_MESH_FAT)
		{
			for (int anim = 0; anim < LH3D_ANIM_SET_ANIM_COUNT; anim++)
			{
				CAnim* cAnim = AnimSets[set].anims[anim];
				if (AnimSets[MORPHABLE_MESH_BASE].loaded[anim] != LH3D_ANIM_LOAD_STATE_NONE &&
				    AnimSets[set].loaded[anim] == LH3D_ANIM_LOAD_STATE_NONE)
				{
					if (cAnim != NULL)
					{
						delete cAnim;
					}
					if (anim == 0)
					{
						AnimSets[set].anims[0] = NEW(965) CAnim(GetSetAnim(0, MORPHABLE_MESH_BASE, 0));
					}
					else
					{
						AnimSets[set].anims[anim] = NULL;
					}
				}
			}
		}
	}
}
#endif

void Morphable::UpdateMorphing()
{
	if (fabsf(EvilGood - MorphedEvilGood) >= MORPHABLE_MORPH_THRESHOLD)
	{
		MorphedEvilGood = EvilGood;
		MorphedThinFat = ThinFat;
		MorphedWeakStrong = WeakStrong;
		MorphTexture();
		MorphAnims();
		MorphVertices();
	}
	else if (fabsf(ThinFat - MorphedThinFat) >= MORPHABLE_MORPH_THRESHOLD)
	{
		MorphedThinFat = ThinFat;
		MorphedWeakStrong = WeakStrong;
		MorphAnims();
		MorphVertices();
	}
	else if (fabsf(WeakStrong - MorphedWeakStrong) >= MORPHABLE_MORPH_THRESHOLD)
	{
		MorphedWeakStrong = WeakStrong;
		MorphVertices();
	}
}

void Morphable::MorphVertices()
{
	float evilGood;
	long  evilGoodMesh;
	float thinFat;
	long  thinFatMesh;
	float weakStrong;
	long  weakStrongMesh;
	if (EvilGood < 0.0f)
	{
		evilGood = -EvilGood;
		evilGoodMesh = meshes[MORPHABLE_MESH_EVIL] != NULL ? MORPHABLE_MESH_EVIL : MORPHABLE_MESH_BASE;
	}
	else
	{
		evilGoodMesh = meshes[MORPHABLE_MESH_GOOD] != NULL ? MORPHABLE_MESH_GOOD : MORPHABLE_MESH_BASE;
		evilGood = EvilGood;
	}
	if (ThinFat < 0.0f)
	{
		thinFat = -ThinFat;
		thinFatMesh = meshes[MORPHABLE_MESH_THIN] != NULL ? MORPHABLE_MESH_THIN : MORPHABLE_MESH_BASE;
	}
	else
	{
		thinFatMesh = meshes[MORPHABLE_MESH_FAT] != NULL ? MORPHABLE_MESH_FAT : MORPHABLE_MESH_BASE;
		thinFat = ThinFat;
	}
	if (WeakStrong < 0.0f)
	{
		weakStrong = -WeakStrong;
		weakStrongMesh = meshes[MORPHABLE_MESH_WEAK] != NULL ? MORPHABLE_MESH_WEAK : MORPHABLE_MESH_BASE;
	}
	else
	{
		weakStrongMesh = meshes[MORPHABLE_MESH_STRONG] != NULL ? MORPHABLE_MESH_STRONG : MORPHABLE_MESH_BASE;
		weakStrong = WeakStrong;
	}
	for (int sub = 0; sub < meshes[MORPHABLE_MESH_MORPHED]->GetSubmeshCount(); sub++)
	{
		LH3DSubMesh* baseSub = meshes[MORPHABLE_MESH_BASE]->GetListPtrSubmesh()[sub];
		LH3DSubMesh* evilGoodSub = meshes[evilGoodMesh]->GetListPtrSubmesh()[sub];
		LH3DSubMesh* thinFatSub = meshes[thinFatMesh]->GetListPtrSubmesh()[sub];
		LH3DSubMesh* weakStrongSub = meshes[weakStrongMesh]->GetListPtrSubmesh()[sub];
		LH3DSubMesh* morphedSub = meshes[MORPHABLE_MESH_MORPHED]->GetListPtrSubmesh()[sub];
		for (int primitive = 0; primitive < morphedSub->GetPrimitiveCount(); primitive++)
		{
			LH3DPrimitive* base = baseSub->GetListPtrPrimitive()[primitive];
			LH3DPrimitive* evilGoodPrimitive = evilGoodSub->GetListPtrPrimitive()[primitive];
			LH3DPrimitive* thinFatPrimitive = thinFatSub->GetListPtrPrimitive()[primitive];
			LH3DPrimitive* weakStrongPrimitive = weakStrongSub->GetListPtrPrimitive()[primitive];
			LH3DPrimitive* morphed = morphedSub->GetListPtrPrimitive()[primitive];
			for (int vertex = 0; vertex < morphed->GetVerticesCount(); vertex++)
			{
				morphed->GetListVertex()[vertex].position.x = LH3D_BLEND3(
					base->GetListVertex()[vertex].position.x, evilGoodPrimitive->GetListVertex()[vertex].position.x,
					thinFatPrimitive->GetListVertex()[vertex].position.x,
					weakStrongPrimitive->GetListVertex()[vertex].position.x, evilGood, thinFat, weakStrong);
				morphed->GetListVertex()[vertex].position.y = LH3D_BLEND3(
					base->GetListVertex()[vertex].position.y, evilGoodPrimitive->GetListVertex()[vertex].position.y,
					thinFatPrimitive->GetListVertex()[vertex].position.y,
					weakStrongPrimitive->GetListVertex()[vertex].position.y, evilGood, thinFat, weakStrong);
				morphed->GetListVertex()[vertex].position.z = LH3D_BLEND3(
					base->GetListVertex()[vertex].position.z, evilGoodPrimitive->GetListVertex()[vertex].position.z,
					thinFatPrimitive->GetListVertex()[vertex].position.z,
					weakStrongPrimitive->GetListVertex()[vertex].position.z, evilGood, thinFat, weakStrong);
				morphed->GetListVertex()[vertex].normal.x = LH3D_BLEND3(
					base->GetListVertex()[vertex].normal.x, evilGoodPrimitive->GetListVertex()[vertex].normal.x,
					thinFatPrimitive->GetListVertex()[vertex].normal.x,
					weakStrongPrimitive->GetListVertex()[vertex].normal.x, evilGood, thinFat, weakStrong);
				morphed->GetListVertex()[vertex].normal.y = LH3D_BLEND3(
					base->GetListVertex()[vertex].normal.y, evilGoodPrimitive->GetListVertex()[vertex].normal.y,
					thinFatPrimitive->GetListVertex()[vertex].normal.y,
					weakStrongPrimitive->GetListVertex()[vertex].normal.y, evilGood, thinFat, weakStrong);
				morphed->GetListVertex()[vertex].normal.z = LH3D_BLEND3(
					base->GetListVertex()[vertex].normal.z, evilGoodPrimitive->GetListVertex()[vertex].normal.z,
					thinFatPrimitive->GetListVertex()[vertex].normal.z,
					weakStrongPrimitive->GetListVertex()[vertex].normal.z, evilGood, thinFat, weakStrong);
				float scale =
					1.0f /
					SquareRoot(morphed->GetListVertex()[vertex].normal.x * morphed->GetListVertex()[vertex].normal.x +
				               morphed->GetListVertex()[vertex].normal.y * morphed->GetListVertex()[vertex].normal.y +
				               morphed->GetListVertex()[vertex].normal.z * morphed->GetListVertex()[vertex].normal.z);
				morphed->GetListVertex()[vertex].normal.x *= scale;
				morphed->GetListVertex()[vertex].normal.y *= scale;
				morphed->GetListVertex()[vertex].normal.z *= scale;
			}
		}
	}
}

void Morphable::MorphAnims()
{
	float evilGood;
	long  evilGoodMesh;
	float thinFat;
	long  thinFatMesh;
	if (MorphedEvilGood < 0.0f)
	{
		evilGood = -MorphedEvilGood;
		evilGoodMesh = meshes[MORPHABLE_MESH_EVIL] != NULL ? MORPHABLE_MESH_EVIL : MORPHABLE_MESH_BASE;
	}
	else
	{
		evilGoodMesh = meshes[MORPHABLE_MESH_GOOD] != NULL ? MORPHABLE_MESH_GOOD : MORPHABLE_MESH_BASE;
		evilGood = MorphedEvilGood;
	}
	if (MorphedThinFat < 0.0f)
	{
		thinFat = -MorphedThinFat;
		thinFatMesh = meshes[MORPHABLE_MESH_THIN] != NULL ? MORPHABLE_MESH_THIN : MORPHABLE_MESH_BASE;
	}
	else
	{
		thinFatMesh = meshes[MORPHABLE_MESH_FAT] != NULL ? MORPHABLE_MESH_FAT : MORPHABLE_MESH_BASE;
		thinFat = MorphedThinFat;
	}
	LHMatrix identity;
	identity.SetIdentity();
	LH3DAnim::SetTransform(TransformedMatrices, meshes[MORPHABLE_MESH_BASE], identity);
	LH3DAnim::SetTransform(BaseMatrices, meshes[evilGoodMesh], identity);
	LH3DAnim::SetTransform(InverseBaseMatrices, meshes[thinFatMesh], identity);
	for (int bone = 0; bone < NumBoneMatrices; bone++)
	{
		SetBlend(TransformedMatrices[bone], TransformedMatrices[bone], BaseMatrices[bone], InverseBaseMatrices[bone],
		         evilGood, thinFat);
	}
	LH3DAnim::UnFinishTransform(TransformedMatrices, meshes[MORPHABLE_MESH_MORPHED], identity);
	for (int sub = 0; sub < meshes[MORPHABLE_MESH_MORPHED]->GetSubmeshCount(); sub++)
	{
		LH3DBone* bones = meshes[MORPHABLE_MESH_MORPHED]->GetListPtrSubmesh()[sub]->Bones;
		for (int bone = 0; bone < NumBoneMatrices; bone++)
		{
			bones->Matrix = TransformedMatrices[bone];
			bones++;
		}
	}
	if (CurrentMesh == MORPHABLE_MESH_MORPHED)
	{
		LH3DAnim::SetTransform(BaseMatrices, meshes[MORPHABLE_MESH_MORPHED], identity);
		for (int bone = 0; bone < NumBoneMatrices; bone++)
		{
			InverseBaseMatrices[bone].SetInverse(BaseMatrices[bone]);
		}
	}
	for (int anim = 0; anim < LH3D_ANIM_SET_ANIM_COUNT; anim++)
	{
		if (AnimSets[MORPHABLE_MESH_MORPHED].anims[anim] != NULL)
		{
			delete AnimSets[MORPHABLE_MESH_MORPHED].anims[anim];
			AnimSets[MORPHABLE_MESH_MORPHED].anims[anim] = NULL;
		}
	}
	CAnim* stand = GetAnim(0, 0);
	if (stand != NULL)
	{
		frame = stand->frames[0];
	}
}

void Morphable::MorphTexture()
{
	float evilGood;
	long  evilGoodMesh;
	if (EvilGood < 0.0f)
	{
		evilGood = -EvilGood;
		evilGoodMesh = meshes[MORPHABLE_MESH_EVIL] != NULL ? MORPHABLE_MESH_EVIL : MORPHABLE_MESH_BASE;
	}
	else
	{
		evilGoodMesh = meshes[MORPHABLE_MESH_GOOD] != NULL ? MORPHABLE_MESH_GOOD : MORPHABLE_MESH_BASE;
		evilGood = EvilGood;
	}
	for (int skin = 0; skin < meshes[MORPHABLE_MESH_MORPHED]->SkinCount; skin++)
	{
		LH3DTexture*  texture = meshes[MORPHABLE_MESH_MORPHED]->skins[skin];
		LH3DSRAMTex*  morphed = texture->GetSRamTex();
		LH3DTexture** baseSkins = meshes[MORPHABLE_MESH_BASE]->skins;
		LH3DSRAMTex*  base = baseSkins[skin]->GetSRamTex();
		LH3DTexture** evilGoodSkins = meshes[evilGoodMesh]->skins;
		LH3DSRAMTex*  evilGoodSRamTex = evilGoodSkins[skin]->GetSRamTex();
		morphed->Blend(evilGood * MORPHABLE_TEXTURE_BLEND_SCALE, base, evilGoodSRamTex);
		if (texture->GetType() == LH3D_TEXTURE_TYPE_NAMED || texture->IsStatic())
		{
			texture->ReloadPending = true;
		}
	}
	for (int group = 0; group < HairGroupCount; group++)
	{
		HairGroup* hair = HairGroups[group];
		float      alignment = EvilGood;
		hair->Alignment = alignment;
		if (alignment < -HAIR_GROUP_ALIGNMENT_THRESHOLD)
		{
			hair->AlignmentType = HAIR_GROUP_ALIGNMENT_EVIL;
		}
		else if (alignment > HAIR_GROUP_ALIGNMENT_THRESHOLD)
		{
			hair->AlignmentType = HAIR_GROUP_ALIGNMENT_GOOD;
		}
		else
		{
			hair->AlignmentType = HAIR_GROUP_ALIGNMENT_NEUTRAL;
		}
	}
}

CAnim* Morphable::GetAnim(long anim, long option)
{
	if (CurrentMesh == MORPHABLE_MESH_WEAK || CurrentMesh == MORPHABLE_MESH_STRONG)
	{
		return GetSetAnim(anim, MORPHABLE_MESH_BASE, option);
	}
	return GetSetAnim(anim, CurrentMesh, option);
}

CAnim* Morphable::GetSetAnim(long anim, long set, long option)
{
	if (AnimSets[set].anims[anim] != NULL)
	{
		return AnimSets[set].anims[anim];
	}
	{
		LHResetFPU();
		switch (set)
		{
		case MORPHABLE_MESH_MORPHED: {
			float evilGood;
			long  evilGoodSet;
			float thinFat;
			long  thinFatSet;
			if (MorphedEvilGood < 0.0f)
			{
				evilGood = -MorphedEvilGood;
				evilGoodSet = meshes[MORPHABLE_MESH_EVIL] != NULL ? MORPHABLE_MESH_EVIL : MORPHABLE_MESH_BASE;
			}
			else
			{
				evilGoodSet = meshes[MORPHABLE_MESH_GOOD] != NULL ? MORPHABLE_MESH_GOOD : MORPHABLE_MESH_BASE;
				evilGood = MorphedEvilGood;
			}
			if (MorphedThinFat < 0.0f)
			{
				thinFat = -MorphedThinFat;
				thinFatSet = meshes[MORPHABLE_MESH_THIN] != NULL ? MORPHABLE_MESH_THIN : MORPHABLE_MESH_BASE;
			}
			else
			{
				thinFatSet = meshes[MORPHABLE_MESH_FAT] != NULL ? MORPHABLE_MESH_FAT : MORPHABLE_MESH_BASE;
				thinFat = MorphedThinFat;
			}
			CAnim* baseAnim = GetSetAnim(anim, MORPHABLE_MESH_BASE, option);
			CAnim* evilGoodAnim = GetSetAnim(anim, evilGoodSet, 0);
			CAnim* thinFatAnim = GetSetAnim(anim, thinFatSet, 0);
			if (baseAnim != NULL && evilGoodAnim != NULL && thinFatAnim != NULL)
			{
				CAnim*  baseStandAnim = GetSetAnim(0, MORPHABLE_MESH_BASE, option);
				CAnim*  evilGoodStandAnim = GetSetAnim(0, evilGoodSet, 0);
				CAnim*  thinFatStandAnim = GetSetAnim(0, thinFatSet, 0);
				CFrame* baseStand = baseStandAnim->frames[0];
				CFrame* evilGoodStand = evilGoodStandAnim->frames[0];
				CFrame* thinFatStand = thinFatStandAnim->frames[0];
				return AnimSets[set].anims[anim] = NEW(1337) CAnim(baseAnim, baseStand, evilGoodAnim, evilGoodStand,
				                                                   evilGood, thinFatAnim, thinFatStand, thinFat);
			}
			break;
		}
		case MORPHABLE_MESH_BASE:
			if (AnimSets[set].loaded[anim] == LH3D_ANIM_LOAD_STATE_IN_FILE)
			{
				if (!file.OpenFlag)
				{
					return NULL;
				}
				file.SeekSegment(AnimSets[set].offset[anim]);
				AnimSets[set].anims[anim] = NEW(1355) CAnim;
				AnimSets[set].anims[anim]->ReadBinary(&file);
				AnimSets[set].loaded[anim] = LH3D_ANIM_LOAD_STATE_LOADED;
				return AnimSets[set].anims[anim];
			}
			return NULL;
		case MORPHABLE_MESH_EVIL:
		case MORPHABLE_MESH_GOOD:
		case MORPHABLE_MESH_THIN:
		case MORPHABLE_MESH_FAT:
			if (AnimSets[set].loaded[anim] == LH3D_ANIM_LOAD_STATE_IN_FILE)
			{
				if (!file.OpenFlag)
				{
					return NULL;
				}
				file.SeekSegment(AnimSets[set].offset[anim]);
				AnimSets[set].anims[anim] = NEW(1425) CAnim;
				AnimSets[set].anims[anim]->ReadBinary(&file);
				AnimSets[set].loaded[anim] = LH3D_ANIM_LOAD_STATE_LOADED;
			}
			else
			{
				CAnim* baseAnim = GetSetAnim(anim, MORPHABLE_MESH_BASE, option);
				if (baseAnim == NULL)
				{
					return NULL;
				}
				AnimSets[set].anims[anim] = NEW(1437) CAnim(baseAnim);
				if (anim != 0)
				{
					AnimSets[set].anims[anim]->AdjustForNewBasedOnStand(AnimSets[MORPHABLE_MESH_BASE].anims[0],
					                                                    AnimSets[set].anims[0]);
				}
			}
			return AnimSets[set].anims[anim];
		}
	}
	return NULL;
}

uint32_t LH3DAnimSet::ReadBinaryOld(LHFile* file, AnimInfo* info_1, AnimInfo* info_2)
{
	int index = 0;
	for (int category = 0; category < info_2->CategoryCount; category++)
	{
		for (int anim = 0; anim < info_2->Categories[category].AnimationCount; anim++)
		{
			if (category < info_1->CategoryCount && anim < info_1->Categories[category].AnimationCount)
			{
				if (file->ReadLong() == 0)
				{
					anims[index] = NULL;
					loaded[index] = LH3D_ANIM_LOAD_STATE_NONE;
					offset[index] = 0;
				}
				else
				{
					loaded[index] = LH3D_ANIM_LOAD_STATE_LOADED;
					offset[index] = 0;
					anims[index] = NEW(1480) CAnim;
					anims[index]->ReadBinary(file);
					if (info_2->Categories[category].AnimationType[anim] & AnimInfoType_C)
					{
						anims[index]->Cyclic = true;
					}
					if (info_2->Categories[category].AnimationType[anim] & AnimInfoType_N)
					{
						anims[index]->Cyclic = false;
					}
				}
			}
			else
			{
				anims[index] = NULL;
				loaded[index] = LH3D_ANIM_LOAD_STATE_NONE;
				offset[index] = 0;
			}
			index++;
		}
	}
	return true;
}

uint32_t LH3DAnimSet::ReadBinaryNew(LHFile* file, AnimInfo* info_1, AnimInfo* info_2)
{
	int index = 0;
	for (int category = 0; category < info_2->CategoryCount; category++)
	{
		for (int anim = 0; anim < info_2->Categories[category].AnimationCount; anim++)
		{
			if (category < info_1->CategoryCount && anim < info_1->Categories[category].AnimationCount)
			{
				long animOffset = file->ReadLong();
				if (animOffset == 0)
				{
					anims[index] = NULL;
					loaded[index] = LH3D_ANIM_LOAD_STATE_NONE;
					offset[index] = 0;
				}
				else
				{
					anims[index] = NULL;
					loaded[index] = LH3D_ANIM_LOAD_STATE_IN_FILE;
					offset[index] = animOffset;
				}
			}
			else
			{
				anims[index] = NULL;
				loaded[index] = LH3D_ANIM_LOAD_STATE_NONE;
				offset[index] = 0;
			}
			index++;
		}
	}
	file->SeekSegment(file->ReadLong());
	return true;
}

void LH3DAnimSet::WriteBinary(LHFile* file, long count, CAnim* stand)
{
	long animOffset = file->GetSegmentPosition() + sizeof(long) + count * sizeof(long);
	for (int anim = 0; anim < count; anim++)
	{
		if (loaded[anim] != LH3D_ANIM_LOAD_STATE_NONE)
		{
			file->WriteLong(animOffset);
			if (anim != 0)
			{
				CAnim* cAnim = NEW(1564) CAnim(anims[anim], stand->frames[0]);
				anims[anim]->Release();
				anims[anim] = cAnim;
			}
			animOffset += anims[anim]->GetWriteSize();
		}
		else
		{
			file->WriteLong(0);
		}
	}
	file->WriteLong(animOffset);
	for (int written = 0; written < count; written++)
	{
		if (loaded[written] != LH3D_ANIM_LOAD_STATE_NONE)
		{
			anims[written]->WriteBinary(file);
		}
	}
}

#ifndef VERSION_BW1W100
uint32_t LH3DAnimSet::LoadAnim(char* filename, long anim, AnimInfo* info, long category, long index, bool32_t check,
                               CFrame* stand, LH3DMesh* mesh, LHMatrix* base, LHMatrix* inverse_base, LH3DAnimSet* sets,
                               long set, long bone_count)
{
	char path[64];
	char message[128];

	strcpy(path, MORPHABLE_ANIM_DIRECTORY);
	strcat(path, filename);
	strcat(path, MORPHABLE_ANIM_EXTENSION);
	LH3DAnim* lhAnim = LH3DAnim::Load(path);
	if (lhAnim == NULL)
	{
		morphable_error("Can't load animation : ", path);
		return false;
	}
	if (check)
	{
		if (lhAnim->IsCyclic() && (info->Categories[category].AnimationType[index] & AnimInfoType_N))
		{
			morphable_error("Animation must be non-cyclic : ", path);
			lhAnim->Release();
			return false;
		}
		if (!lhAnim->IsCyclic() && (info->Categories[category].AnimationType[index] & AnimInfoType_C))
		{
			morphable_error("Animation must be cyclic : ", path);
			lhAnim->Release();
			return false;
		}
		if (lhAnim->NumFrames % 2 == 0 && (info->Categories[category].AnimationType[index] & AnimInfoType_Odd))
		{
			morphable_error("Animation must have an odd number of frames : ", path);
			lhAnim->Release();
			return false;
		}
		if (lhAnim->NumFrames % 2 == 1 && (info->Categories[category].AnimationType[index] & AnimInfoType_Even))
		{
			morphable_error("Animation must have an even number of frames : ", path);
			lhAnim->Release();
			return false;
		}
		if (lhAnim->GetListPtrFrames()[0]->SubMeshes[0]->NumMatrices != bone_count)
		{
			morphable_error("Animation contains the wrong number of bones : ", path);
			lhAnim->Release();
			return false;
		}
		int frameCount = lhAnim->NumFrames;
		for (int other = 0; other < MORPHABLE_ANIM_SET_COUNT; other++)
		{
			LH3DAnimSet* animSet = &sets[other];
			if (other != set && animSet->loaded[anim] != LH3D_ANIM_LOAD_STATE_NONE &&
			    frameCount != animSet->anims[anim]->FrameCount)
			{
				sprintf(message, "Frame count is %d but existing anims have count of %d : ", lhAnim->NumFrames,
				        animSet->anims[anim]->FrameCount);
				morphable_error(message, path);
				lhAnim->Release();
				return false;
			}
		}
	}
	if (anims[anim] != NULL)
	{
		delete anims[anim];
	}
	CAnim* cAnim = NEW(1661) CAnim(mesh, base, inverse_base, lhAnim);
	lhAnim->Release();
	if (stand != NULL && anim != 0)
	{
		anims[anim] = NEW(1667) CAnim(cAnim, stand);
		delete cAnim;
	}
	else
	{
		anims[anim] = cAnim;
	}
	loaded[anim] = LH3D_ANIM_LOAD_STATE_LOADED;
	return true;
}
#endif
