#include <Lionhead/LH3DLib/development/LH3DHair.h>

#include <windows.h> /* For min */

#include <string.h> /* For memcpy */

#include "Black/HairGroup.h"               /* For struct HairGroup */
#include "LH3DMath.h"                      /* For HALF_PI_F */
#include "LH3DObjectHair.h"                /* For struct LH3DObjectHair */
#include <Lionhead/LHFile/ver3.0/LHFile.h> /* For class LHFile */

enum LH3D_HAIR_FLAGS
{
	LH3D_HAIR_FLAGS_SWEEP = 0x1,
	LH3D_HAIR_FLAGS_SELECTED = 0x2,
};

LH3DHair::LH3DHair()
{
	Points = NULL;
	for (int i = 0; i < 3; i++)
	{
		Sweep[0][i] = Sweep[1][i] = Sweep[2][i] = 0.0f;
	}
	Flags = 0;
}

int LH3DHair::UsingSweep()
{
	return Flags & LH3D_HAIR_FLAGS_SWEEP;
}

void LH3DHair::ToggleSweep()
{
	Flags ^= LH3D_HAIR_FLAGS_SWEEP;
}

void LH3DHair::SelectOn()
{
	Flags |= LH3D_HAIR_FLAGS_SELECTED;
}

void LH3DHair::SelectOff()
{
	Flags &= (uint16_t)~LH3D_HAIR_FLAGS_SELECTED;
}

float LH3DHair::FloatInterp(float* values)
{
	if (hair_group->Alignment < 0.0f)
	{
		float negativeAlignment = -hair_group->Alignment;
		return (1.0f - negativeAlignment) * values[0] + negativeAlignment * values[1];
	}
	return (1.0f - hair_group->Alignment) * values[0] + (1.0f - (1.0f - hair_group->Alignment)) * values[2];
}

float HairGroup::FloatInterp(float* values)
{
	if (Alignment < 0.0f)
	{
		float negativeAlignment = -Alignment;
		return (1.0f - negativeAlignment) * values[0] + negativeAlignment * values[1];
	}
	return (1.0f - Alignment) * values[0] + (1.0f - (1.0f - Alignment)) * values[2];
}

long HairGroup::FloatInterp(long* values)
{
	if (Alignment < 0.0f)
	{
		float negativeAlignment = -Alignment;
		return (long)((1.0f - negativeAlignment) * values[0] + negativeAlignment * values[1]);
	}
	return (long)((1.0f - Alignment) * values[0] + (1.0f - (1.0f - Alignment)) * values[2]);
}

void LH3DHair::SetSweepX(float value)
{
	Sweep[0][hair_group->AlignmentType] = CLAMPED(value, -HALF_PI_F, HALF_PI_F);
}

void LH3DHair::SetSweepY(float value)
{
	Sweep[1][hair_group->AlignmentType] = CLAMPED(value, -HALF_PI_F, HALF_PI_F);
}

void LH3DHair::SetSweepZ(float value)
{
	Sweep[2][hair_group->AlignmentType] = CLAMPED(value, -HALF_PI_F, HALF_PI_F);
}

void LH3DHair::ReadBinary(LHFile* file, long reserved, long num_segments, HairGroup* group)
{
	Flags = (uint32_t)file->ReadLong();
	intersect.ReadBinary(file);
	for (int i = 0; i < 3; i++)
	{
		Sweep[0][i] = file->ReadFloat();
		Sweep[1][i] = file->ReadFloat();
		Sweep[2][i] = file->ReadFloat();
	}
	Points = new LHPoint[num_segments * 3];
	hair_group = group;
}

void LH3DHair::WriteBinary(LHFile* file)
{
	file->WriteLong((long)Flags);
	intersect.WriteBinary(file);
	for (int i = 0; i < 3; i++)
	{
		file->WriteFloat(Sweep[0][i]);
		file->WriteFloat(Sweep[1][i]);
		file->WriteFloat(Sweep[2][i]);
	}
}

void HairGroup::Init(long hair_count)
{
	hairs = NULL;
	HairCount = 0;
	Visible = true;
	NumSegments = 6;
	MappingIndex = 1;
	for (int i = 0; i < 3; i++)
	{
		Red[i] = Green[i] = Blue[i] = 0x80;
		Stiffness[i] = Length[i] = 0.5f;
		Damping[i] = 0.125f;
		Thickness[i] = 0.05f;
	}
	AlignmentType = HAIR_GROUP_ALIGNMENT_NEUTRAL;
	Alignment = 0.0f;
}

void HairGroup::AddHair(MeshIntersect* intersect)
{
	LH3DHair* new_hairs = new LH3DHair[HairCount + 1];
	if (HairCount != 0)
	{
		memcpy(new_hairs, hairs, HairCount * sizeof(LH3DHair));
		for (int i = 0; i < HairCount; i++)
		{
			hairs[i].Points = NULL;
		}
		delete[] hairs;
	}
	hairs = new_hairs;
	hairs[HairCount].Init(intersect, this);
	HairCount++;
}

void HairGroup::DeleteHair(long index)
{
	if (HairCount == 0)
	{
		return;
	}
	if (HairCount == 1)
	{
		delete[] hairs;
		HairCount = 0;
		return;
	}
	LH3DHair* new_hairs = new LH3DHair[HairCount - 1];
	int       new_index = 0;
	for (int i = 0; i < HairCount; i++)
	{
		if (i != index)
		{
			new_hairs[new_index] = hairs[i];
			hairs[i].Points = NULL;
			new_index++;
		}
	}
	delete[] hairs;
	hairs = new_hairs;
	HairCount--;
}

void HairGroup::Update(LH3DMesh* mesh, float time_step, float height, LH3DMaterial* material)
{
	Mesh = mesh;
	Height = height;
	Material = material;
	if (Visible)
	{
		for (int i = 0; i < HairCount; i++)
		{
			hairs[i].Update(time_step);
		}
	}
}

void HairGroup::Draw()
{
	if (Visible && NumSegments != 0)
	{
		for (int i = 0; i < HairCount; i++)
		{
			hairs[i].Draw();
		}
	}
}

void HairGroup::Redo()
{
	for (int i = 0; i < HairCount; i++)
	{
		delete[] hairs[i].Points;
		hairs[i].Points = new LHPoint[NumSegments * 3];
	}
}

void HairGroup::SetMappingIndex(long mapping_index)
{
	if (mapping_index >= 0)
	{
		MappingIndex = mapping_index;
	}
}

void HairGroup::SetNumSegments(long num_segments)
{
	if (num_segments >= 2 && num_segments <= 11)
	{
		NumSegments = num_segments;
	}
	Redo();
}

void HairGroup::SetStiffness(float value)
{
	Stiffness[AlignmentType] = CLAMPED(value, 0.0f, 1.0f);
}

void HairGroup::SetThickness(float value)
{
	Thickness[AlignmentType] = CLAMPED(value, 0.0f, 1.0f);
}

void HairGroup::SetLength(float value)
{
	Length[AlignmentType] = CLAMPED(value, 0.0f, 1.0f);
}

void HairGroup::SetDamping(float value)
{
	Damping[AlignmentType] = CLAMPED(value, 0.0f, 0.25f);
}

void HairGroup::SetRed(float value)
{
	Red[AlignmentType] = (uint32_t)CLAMPED(value, 0.0f, 255.0f);
}

void HairGroup::SetGreen(float value)
{
	Green[AlignmentType] = (uint32_t)CLAMPED(value, 0.0f, 255.0f);
}

void HairGroup::SetBlue(float value)
{
	Blue[AlignmentType] = (uint32_t)CLAMPED(value, 0.0f, 255.0f);
}

void HairGroup::WriteBinary(LHFile* file)
{
	file->WriteLong(0);
	file->WriteLong(HairCount);
	file->WriteLong(NumSegments);
	file->WriteLong(MappingIndex);
	for (int i = 0; i < 3; i++)
	{
		file->WriteLong((long)Red[i]);
		file->WriteLong((long)Green[i]);
		file->WriteLong((long)Blue[i]);
		file->WriteFloat(Length[i]);
		file->WriteFloat(Damping[i]);
		file->WriteFloat(Stiffness[i]);
		file->WriteFloat(Thickness[i]);
	}
	for (int hair_index = 0; hair_index < HairCount; hair_index++)
	{
		hairs[hair_index].WriteBinary(file);
	}
}

void HairGroup::ReadBinary(LHFile* file)
{
	long reserved = file->ReadLong();
	HairCount = file->ReadLong();
	NumSegments = file->ReadLong();
	MappingIndex = file->ReadLong();
	for (int i = 0; i < 3; i++)
	{
		Red[i] = (uint32_t)file->ReadLong();
		Green[i] = (uint32_t)file->ReadLong();
		Blue[i] = (uint32_t)file->ReadLong();
		Length[i] = file->ReadFloat();
		Damping[i] = file->ReadFloat();
		Stiffness[i] = file->ReadFloat();
		Thickness[i] = file->ReadFloat();
	}
	hairs = new LH3DHair[HairCount];
	for (int hair_index = 0; hair_index < HairCount; hair_index++)
	{
		hairs[hair_index].ReadBinary(file, reserved, NumSegments, this);
	}
	Visible = NumSegments != 0;
}

void LH3DObjectHair::Init(long hair_count, HairGroup** hair_groups)
{
	HairCount = hair_count;
	hairs = hair_groups;
}

void LH3DObjectHair::Update(LH3DMesh* mesh, float time_step, float height, LH3DMaterial* material)
{
	for (long i = 0; i < HairCount; i++)
	{
		hairs[i]->Update(mesh, time_step, height, material);
	}
}

void LH3DObjectHair::Draw() const
{
	for (long i = 0; i < HairCount; i++)
	{
		hairs[i]->Draw();
	}
}
