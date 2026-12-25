#include "CAnim.h"

#include <math.h>   /* For fabs */
#include <string.h> /* For memcpy */

#include <Lionhead/LHFile/ver3.0/LHFile.h> /* For LHFile */

#include "LH3DAnim.h"        /* For LH3DAnim */
#include "LH3DMath.h"        /* For HALF_PI_F, LH3D_BLEND, PI_F, FloatToInt */
#include "LH3DMem.h"         /* For LH3DMem */
#include "LH3DMesh.h"        /* For LH3DMesh */
#include "LH3DSubMesh.h"     /* For LH3DSubMesh, LH3DBone, LH3D_BONE_NONE */
#include "LHMatrix.h"        /* For LHMatrix */
#include "LHMatrixHelpers.h" /* For the LHMATRIX_BLEND and LHPOINT_BLEND macros */

#define CANIM_ANGLE_TOLERANCE    (PI_F / 180.0)
#define CANIM_POSITION_TOLERANCE 0.005f

#define CANIM_TURN_DURATION    1000
#define CANIM_TURN_FRAME_COUNT 4

// BW1W120 0085ff80 BW1M119 0113e750 (LHCombined Release)
void SortCopy(long* dst, long* src, long count);

// BW1W120 00f05220 BW1M119 011e3758 (LHCombined Release)
long temp_pos[CANIM_MAX_BONES] = {0};
// BW1W120 00f05420 BW1M119 011e3958 (LHCombined Release)
long temp_ang[CANIM_MAX_BONES] = {0};
// BW1W120 00f05620 BW1M119 011e3b58 (LHCombined Release)
bool32_t canim_bodge_for_bear = false;

CAnim::CAnim() {}

CAnim::~CAnim()
{
	Release();
}

void CAnim::Release()
{
	if (AngleCount != 0 || PositionCount != 0)
	{
		LH3DMem::Free(AngleBones);
	}
}

CAnim::CAnim(CAnim* anim)
{
	Duration = anim->Duration;
	Cyclic = anim->Cyclic;
	UnusedSavedValue = anim->UnusedSavedValue;
	Distance = anim->Distance;
	Movement = anim->Movement;
	FrameCount = anim->FrameCount;
	NumBones = anim->NumBones;
	AngleCount = anim->AngleCount;
	PositionCount = anim->PositionCount;

	long  frameSize = sizeof(CFrame) + (AngleCount + PositionCount) * sizeof(LHPoint);
	long  size = (AngleCount + PositionCount + FrameCount) * sizeof(long) + FrameCount * frameSize;
	char* buffer = (char*)LH3DMem::Alloc(size);
	AngleBones = (long*)buffer;
	long offset = AngleCount * sizeof(long);
	PositionBones = (long*)(buffer + offset);
	offset += PositionCount * sizeof(long);
	int i;
	for (i = 0; i < AngleCount; i++)
	{
		AngleBones[i] = anim->AngleBones[i];
	}
	for (i = 0; i < PositionCount; i++)
	{
		PositionBones[i] = anim->PositionBones[i];
	}
	frames = (CFrame**)(buffer + offset);
	offset += FrameCount * sizeof(CFrame*);
	for (i = 0; i < FrameCount; i++)
	{
		frames[i] = (CFrame*)(buffer + offset);
		offset += frameSize;
		frames[i]->Angles = (LHPoint*)((char*)frames[i] + sizeof(CFrame));
		frames[i]->Positions = (LHPoint*)((char*)frames[i] + sizeof(CFrame) + AngleCount * sizeof(LHPoint));
		memcpy(frames[i]->Angles, anim->frames[i]->Angles, AngleCount * sizeof(LHPoint));
		memcpy(frames[i]->Positions, anim->frames[i]->Positions, PositionCount * sizeof(LHPoint));
	}
}

CAnim::CAnim(CAnim* anim, long frame, bool32_t insert)
{
	bool32_t remove = !insert;
	Duration = anim->Duration;
	Cyclic = anim->Cyclic;
	UnusedSavedValue = anim->UnusedSavedValue;
	Distance = anim->Distance;
	Movement = anim->Movement;
	FrameCount = anim->FrameCount + (insert ? 1 : -1);
	NumBones = anim->NumBones;
	AngleCount = anim->AngleCount;
	PositionCount = anim->PositionCount;

	long  frameSize = sizeof(CFrame) + (AngleCount + PositionCount) * sizeof(LHPoint);
	long  size = (AngleCount + PositionCount + FrameCount) * sizeof(long) + FrameCount * frameSize;
	char* buffer = (char*)LH3DMem::Alloc(size);
	AngleBones = (long*)buffer;
	long offset = AngleCount * sizeof(long);
	PositionBones = (long*)(buffer + offset);
	offset += PositionCount * sizeof(long);
	int i;
	for (i = 0; i < AngleCount; i++)
	{
		AngleBones[i] = anim->AngleBones[i];
	}
	for (i = 0; i < PositionCount; i++)
	{
		PositionBones[i] = anim->PositionBones[i];
	}
	frames = (CFrame**)(buffer + offset);
	offset += FrameCount * sizeof(CFrame*);
	int source = 0;
	for (i = 0; i < FrameCount; i++)
	{
		if (remove && source == frame)
		{
			source++;
		}
		frames[i] = (CFrame*)(buffer + offset);
		offset += frameSize;
		frames[i]->Angles = (LHPoint*)((char*)frames[i] + sizeof(CFrame));
		frames[i]->Positions = (LHPoint*)((char*)frames[i] + sizeof(CFrame) + AngleCount * sizeof(LHPoint));
		memcpy(frames[i]->Angles, anim->frames[source]->Angles, AngleCount * sizeof(LHPoint));
		memcpy(frames[i]->Positions, anim->frames[source]->Positions, PositionCount * sizeof(LHPoint));
		if (!insert || i != frame)
		{
			source++;
		}
	}
}

CAnim::CAnim(CAnim* anim, float angle)
{
	Duration = CANIM_TURN_DURATION;
	Cyclic = true;
	UnusedSavedValue = 0.0f;
	Distance = angle;
	Movement.Set(0.0f, -angle, 0.0f);
	FrameCount = CANIM_TURN_FRAME_COUNT;
	NumBones = anim->NumBones;
	AngleCount = anim->AngleCount;
	PositionCount = anim->PositionCount;

	long  frameSize = sizeof(CFrame) + (AngleCount + PositionCount) * sizeof(LHPoint);
	long  size = (AngleCount + PositionCount + FrameCount) * sizeof(long) + FrameCount * frameSize;
	char* buffer = (char*)LH3DMem::Alloc(size);
	AngleBones = (long*)buffer;
	long offset = AngleCount * sizeof(long);
	PositionBones = (long*)(buffer + offset);
	offset += PositionCount * sizeof(long);
	int i;
	for (i = 0; i < AngleCount; i++)
	{
		AngleBones[i] = anim->AngleBones[i];
	}
	for (i = 0; i < PositionCount; i++)
	{
		PositionBones[i] = anim->PositionBones[i];
	}
	frames = (CFrame**)(buffer + offset);
	offset += FrameCount * sizeof(CFrame*);
	float turn = 0.0f;
	for (i = 0; i < FrameCount; i++)
	{
		frames[i] = (CFrame*)(buffer + offset);
		offset += frameSize;
		frames[i]->Angles = (LHPoint*)((char*)frames[i] + sizeof(CFrame));
		frames[i]->Positions = (LHPoint*)((char*)frames[i] + sizeof(CFrame) + AngleCount * sizeof(LHPoint));
		memcpy(frames[i]->Angles, anim->frames[0]->Angles, AngleCount * sizeof(LHPoint));
		memcpy(frames[i]->Positions, anim->frames[0]->Positions, PositionCount * sizeof(LHPoint));
		frames[i]->Angles[0].z += turn;
		turn += HALF_PI_F;
	}
}

CAnim::CAnim(CAnim* anim1, CFrame* stand1, CAnim* anim2, CFrame* stand2, float blend)
{
	Duration = FloatToInt(LH3D_BLEND(anim1->Duration, anim2->Duration, blend));
	Cyclic = anim1->Cyclic;
	UnusedSavedValue = LH3D_BLEND(anim1->UnusedSavedValue, anim2->UnusedSavedValue, blend);
	Distance = LH3D_BLEND(anim1->Distance, anim2->Distance, blend);
	LHPOINT_BLEND(Movement, anim1->Movement, anim2->Movement, blend);
	Movement.SetLength(Distance);
	FrameCount = anim1->FrameCount;
	NumBones = anim1->NumBones;
	AngleCount = 0;
	PositionCount = 0;

	int angleIndex1 = 0;
	int angleIndex2 = 0;
	int positionIndex1 = 0;
	int positionIndex2 = 0;
	int i;
	int j;
	for (j = 0; j < NumBones; j++)
	{
		bool32_t found = false;
		if (angleIndex1 < anim1->AngleCount && j == anim1->AngleBones[angleIndex1])
		{
			angleIndex1++;
			found = true;
		}
		if (angleIndex2 < anim2->AngleCount && j == anim2->AngleBones[angleIndex2])
		{
			angleIndex2++;
			found = true;
		}
		if (found)
		{
			temp_ang[AngleCount++] = j;
		}
		found = false;
		if (positionIndex1 < anim1->PositionCount && j == anim1->PositionBones[positionIndex1])
		{
			positionIndex1++;
			found = true;
		}
		if (positionIndex2 < anim2->PositionCount && j == anim2->PositionBones[positionIndex2])
		{
			positionIndex2++;
			found = true;
		}
		if (found)
		{
			temp_pos[PositionCount++] = j;
		}
	}

	long  frameSize = sizeof(CFrame) + (AngleCount + PositionCount) * sizeof(LHPoint);
	long  size = (AngleCount + PositionCount + FrameCount) * sizeof(long) + FrameCount * frameSize;
	char* buffer = (char*)LH3DMem::Alloc(size);
	AngleBones = (long*)buffer;
	long offset = AngleCount * sizeof(long);
	PositionBones = (long*)(buffer + offset);
	offset += PositionCount * sizeof(long);
	memcpy(AngleBones, temp_ang, AngleCount * sizeof(long));
	memcpy(PositionBones, temp_pos, PositionCount * sizeof(long));
	frames = (CFrame**)(buffer + offset);
	offset += FrameCount * sizeof(CFrame*);
	for (i = 0; i < FrameCount; i++)
	{
		frames[i] = (CFrame*)(buffer + offset);
		offset += frameSize;
		frames[i]->Angles = (LHPoint*)((char*)frames[i] + sizeof(CFrame));
		frames[i]->Positions = (LHPoint*)((char*)frames[i] + sizeof(CFrame) + AngleCount * sizeof(LHPoint));
		CFrame* frame = frames[i];
		CFrame* frame1;
		CFrame* frame2;

		angleIndex1 = angleIndex2 = positionIndex1 = positionIndex2 = 0;
		for (j = 0; j < AngleCount; j++)
		{
			LHPoint* angle1;
			LHPoint* angle2;
			if (angleIndex1 < anim1->AngleCount && AngleBones[j] == anim1->AngleBones[angleIndex1])
			{
				frame1 = anim1->frames[i];
				angle1 = &frame1->Angles[angleIndex1];
				angleIndex1++;
			}
			else
			{
				angle1 = &stand1->Angles[AngleBones[j]];
			}
			if (angleIndex2 < anim2->AngleCount && AngleBones[j] == anim2->AngleBones[angleIndex2])
			{
				frame2 = anim2->frames[i];
				angle2 = &frame2->Angles[angleIndex2];
				angleIndex2++;
			}
			else
			{
				angle2 = &stand2->Angles[AngleBones[j]];
			}
			LHMatrix m1;
			LHMatrix m2;
			LHMatrix m;
			m1.SetYXZMatrixOnly(angle1->y, angle1->x, angle1->z);
			m2.SetYXZMatrixOnly(angle2->y, angle2->x, angle2->z);
			LHMATRIX_BLEND_MATRIX_ONLY(m, m1, m2, blend);
			m.GetYXZ(&frame->Angles[j].y, &frame->Angles[j].x, &frame->Angles[j].z);
		}

		for (j = 0; j < PositionCount; j++)
		{
			LHPoint* position1;
			LHPoint* position2;
			if (positionIndex1 < anim1->PositionCount && PositionBones[j] == anim1->PositionBones[positionIndex1])
			{
				frame1 = anim1->frames[i];
				position1 = &frame1->Positions[positionIndex1];
				positionIndex1++;
			}
			else
			{
				position1 = &stand1->Positions[PositionBones[j]];
			}
			if (positionIndex2 < anim2->PositionCount && PositionBones[j] == anim2->PositionBones[positionIndex2])
			{
				frame2 = anim2->frames[i];
				position2 = &frame2->Positions[positionIndex2];
				positionIndex2++;
			}
			else
			{
				position2 = &stand2->Positions[PositionBones[j]];
			}
			LHPOINT_BLEND(frame->Positions[j], *position1, *position2, blend);
		}
	}
}

CAnim::CAnim(CAnim* anim1, CFrame* stand1, CAnim* anim2, CFrame* stand2, float blend2, CAnim* anim3, CFrame* stand3,
             float blend3)
{
	Duration = anim1->Duration;
	Cyclic = anim1->Cyclic;
	UnusedSavedValue = anim1->UnusedSavedValue;
	Distance = anim1->Distance;
	Movement = anim1->Movement;
	FrameCount = anim1->FrameCount;
	NumBones = anim1->NumBones;
	AngleCount = 0;
	PositionCount = 0;

	int angleIndex1 = 0;
	int angleIndex2 = 0;
	int angleIndex3 = 0;
	int positionIndex1 = 0;
	int positionIndex2 = 0;
	int positionIndex3 = 0;
	int i;
	int j;
	for (j = 0; j < NumBones; j++)
	{
		bool32_t found = false;
		if (angleIndex1 < anim1->AngleCount && j == anim1->AngleBones[angleIndex1])
		{
			angleIndex1++;
			found = true;
		}
		if (angleIndex2 < anim2->AngleCount && j == anim2->AngleBones[angleIndex2])
		{
			angleIndex2++;
			found = true;
		}
		if (angleIndex3 < anim3->AngleCount && j == anim3->AngleBones[angleIndex3])
		{
			angleIndex3++;
			found = true;
		}
		if (found)
		{
			temp_ang[AngleCount++] = j;
		}
		found = false;
		if (positionIndex1 < anim1->PositionCount && j == anim1->PositionBones[positionIndex1])
		{
			positionIndex1++;
			found = true;
		}
		if (positionIndex2 < anim2->PositionCount && j == anim2->PositionBones[positionIndex2])
		{
			positionIndex2++;
			found = true;
		}
		if (positionIndex3 < anim3->PositionCount && j == anim3->PositionBones[positionIndex3])
		{
			positionIndex3++;
			found = true;
		}
		if (found)
		{
			temp_pos[PositionCount++] = j;
		}
	}

	long  frameSize = sizeof(CFrame) + (AngleCount + PositionCount) * sizeof(LHPoint);
	long  size = (AngleCount + PositionCount + FrameCount) * sizeof(long) + FrameCount * frameSize;
	char* buffer = (char*)LH3DMem::Alloc(size);
	AngleBones = (long*)buffer;
	long offset = AngleCount * sizeof(long);
	PositionBones = (long*)(buffer + offset);
	offset += PositionCount * sizeof(long);
	memcpy(AngleBones, temp_ang, AngleCount * sizeof(long));
	memcpy(PositionBones, temp_pos, PositionCount * sizeof(long));
	frames = (CFrame**)(buffer + offset);
	offset += FrameCount * sizeof(CFrame*);
	for (i = 0; i < FrameCount; i++)
	{
		frames[i] = (CFrame*)(buffer + offset);
		offset += frameSize;
		frames[i]->Angles = (LHPoint*)((char*)frames[i] + sizeof(CFrame));
		frames[i]->Positions = (LHPoint*)((char*)frames[i] + sizeof(CFrame) + AngleCount * sizeof(LHPoint));
		CFrame* frame = frames[i];
		CFrame* frame1;
		CFrame* frame2;
		CFrame* frame3;

		angleIndex1 = angleIndex2 = angleIndex3 = positionIndex1 = positionIndex2 = positionIndex3 = 0;
		for (j = 0; j < AngleCount; j++)
		{
			LHPoint* angle1;
			LHPoint* angle2;
			LHPoint* angle3;
			if (angleIndex1 < anim1->AngleCount && AngleBones[j] == anim1->AngleBones[angleIndex1])
			{
				frame1 = anim1->frames[i];
				angle1 = &frame1->Angles[angleIndex1];
				angleIndex1++;
			}
			else
			{
				angle1 = &stand1->Angles[AngleBones[j]];
			}
			if (angleIndex2 < anim2->AngleCount && AngleBones[j] == anim2->AngleBones[angleIndex2])
			{
				frame2 = anim2->frames[i];
				angle2 = &frame2->Angles[angleIndex2];
				angleIndex2++;
			}
			else
			{
				angle2 = &stand2->Angles[AngleBones[j]];
			}
			if (angleIndex3 < anim3->AngleCount && AngleBones[j] == anim3->AngleBones[angleIndex3])
			{
				frame3 = anim3->frames[i];
				angle3 = &frame3->Angles[angleIndex3];
				angleIndex3++;
			}
			else
			{
				angle3 = &stand3->Angles[AngleBones[j]];
			}
			LHMatrix m1;
			LHMatrix m2;
			LHMatrix m3;
			LHMatrix m;
			m1.SetYXZMatrixOnly(angle1->y, angle1->x, angle1->z);
			m2.SetYXZMatrixOnly(angle2->y, angle2->x, angle2->z);
			m3.SetYXZMatrixOnly(angle3->y, angle3->x, angle3->z);
			LHMATRIX_BLEND2_MATRIX_ONLY(m, m1, m2, m3, blend2, blend3);
			m.GetYXZ(&frame->Angles[j].y, &frame->Angles[j].x, &frame->Angles[j].z);
		}

		for (j = 0; j < PositionCount; j++)
		{
			LHPoint* position1;
			LHPoint* position2;
			LHPoint* position3;
			if (positionIndex1 < anim1->PositionCount && PositionBones[j] == anim1->PositionBones[positionIndex1])
			{
				frame1 = anim1->frames[i];
				position1 = &frame1->Positions[positionIndex1];
				positionIndex1++;
			}
			else
			{
				position1 = &stand1->Positions[PositionBones[j]];
			}
			if (positionIndex2 < anim2->PositionCount && PositionBones[j] == anim2->PositionBones[positionIndex2])
			{
				frame2 = anim2->frames[i];
				position2 = &frame2->Positions[positionIndex2];
				positionIndex2++;
			}
			else
			{
				position2 = &stand2->Positions[PositionBones[j]];
			}
			if (positionIndex3 < anim3->PositionCount && PositionBones[j] == anim3->PositionBones[positionIndex3])
			{
				frame3 = anim3->frames[i];
				position3 = &frame3->Positions[positionIndex3];
				positionIndex3++;
			}
			else
			{
				position3 = &stand3->Positions[PositionBones[j]];
			}
			LHPOINT_BLEND2(frame->Positions[j], *position1, *position2, *position3, blend2, blend3);
		}
	}
}

CAnim::CAnim(CAnim* anim, CFrame* stand)
{
	Duration = anim->Duration;
	Cyclic = anim->Cyclic;
	UnusedSavedValue = anim->UnusedSavedValue;
	Distance = anim->Distance;
	Movement = anim->Movement;
	FrameCount = anim->FrameCount;
	NumBones = anim->NumBones;
	AngleCount = 0;
	PositionCount = 0;

	int i;
	int j;
	for (j = 0; j < anim->AngleCount; j++)
	{
		bool32_t moves = false;
		for (i = 0; i < FrameCount && !moves; i++)
		{
			LHPoint* angle = &anim->frames[i]->Angles[j];
			LHPoint* standAngle = &stand->Angles[anim->AngleBones[j]];
			if (fabs(angle->x - standAngle->x) > CANIM_ANGLE_TOLERANCE)
			{
				moves = true;
			}
			if (fabs(angle->y - standAngle->y) > CANIM_ANGLE_TOLERANCE)
			{
				moves = true;
			}
			if (fabs(angle->z - standAngle->z) > CANIM_ANGLE_TOLERANCE)
			{
				moves = true;
			}
		}
		if (moves)
		{
			temp_ang[AngleCount++] = anim->AngleBones[j];
		}
	}
	for (j = 0; j < anim->PositionCount; j++)
	{
		bool32_t moves = false;
		for (i = 0; i < FrameCount && !moves; i++)
		{
			LHPoint* position = &anim->frames[i]->Positions[j];
			LHPoint* standPosition = &stand->Positions[anim->PositionBones[j]];
			if (fabs(position->x - standPosition->x) > CANIM_POSITION_TOLERANCE)
			{
				moves = true;
			}
			if (fabs(position->y - standPosition->y) > CANIM_POSITION_TOLERANCE)
			{
				moves = true;
			}
			if (fabs(position->z - standPosition->z) > CANIM_POSITION_TOLERANCE)
			{
				moves = true;
			}
		}
		if (moves)
		{
			temp_pos[PositionCount++] = anim->PositionBones[j];
		}
	}

	long  frameSize = sizeof(CFrame) + (AngleCount + PositionCount) * sizeof(LHPoint);
	long  size = (AngleCount + PositionCount + FrameCount) * sizeof(long) + FrameCount * frameSize;
	char* buffer = (char*)LH3DMem::Alloc(size);
	AngleBones = (long*)buffer;
	long offset = AngleCount * sizeof(long);
	PositionBones = (long*)(buffer + offset);
	offset += PositionCount * sizeof(long);
	memcpy(AngleBones, temp_ang, AngleCount * sizeof(long));
	memcpy(PositionBones, temp_pos, PositionCount * sizeof(long));
	frames = (CFrame**)(buffer + offset);
	offset += FrameCount * sizeof(CFrame*);
	for (i = 0; i < FrameCount; i++)
	{
		int angle = 0;
		int position = 0;
		frames[i] = (CFrame*)(buffer + offset);
		offset += frameSize;
		frames[i]->Angles = (LHPoint*)((char*)frames[i] + sizeof(CFrame));
		frames[i]->Positions = (LHPoint*)((char*)frames[i] + sizeof(CFrame) + AngleCount * sizeof(LHPoint));
		for (j = 0; j < anim->AngleCount; j++)
		{
			if (angle < AngleCount && anim->AngleBones[j] == AngleBones[angle])
			{
				frames[i]->Angles[angle] = anim->frames[i]->Angles[j];
				angle++;
			}
		}
		for (j = 0; j < anim->PositionCount; j++)
		{
			if (position < PositionCount && anim->PositionBones[j] == PositionBones[position])
			{
				frames[i]->Positions[position] = anim->frames[i]->Positions[j];
				position++;
			}
		}
	}
}

CAnim::CAnim(CFrame* stand, CAnim* anim)
{
	Duration = anim->Duration;
	Cyclic = anim->Cyclic;
	UnusedSavedValue = anim->UnusedSavedValue;
	Distance = anim->Distance;
	Movement = anim->Movement;
	FrameCount = anim->FrameCount;
	NumBones = anim->NumBones;
	AngleCount = anim->NumBones;
	PositionCount = anim->NumBones;

	long  frameSize = sizeof(CFrame) + (AngleCount + PositionCount) * sizeof(LHPoint);
	long  size = (AngleCount + PositionCount + FrameCount) * sizeof(long) + FrameCount * frameSize;
	char* buffer = (char*)LH3DMem::Alloc(size);
	AngleBones = (long*)buffer;
	long offset = AngleCount * sizeof(long);
	PositionBones = (long*)(buffer + offset);
	offset += PositionCount * sizeof(long);
	int i;
	for (i = 0; i < NumBones; i++)
	{
		PositionBones[i] = i;
		AngleBones[i] = i;
	}
	frames = (CFrame**)(buffer + offset);
	offset += FrameCount * sizeof(CFrame*);
	for (i = 0; i < FrameCount; i++)
	{
		int angle = 0;
		int position = 0;
		int j;
		frames[i] = (CFrame*)(buffer + offset);
		offset += frameSize;
		frames[i]->Angles = (LHPoint*)((char*)frames[i] + sizeof(CFrame));
		frames[i]->Positions = (LHPoint*)((char*)frames[i] + sizeof(CFrame) + AngleCount * sizeof(LHPoint));
		for (j = 0; j < AngleCount; j++)
		{
			if (angle < anim->AngleCount && AngleBones[j] == anim->AngleBones[angle])
			{
				frames[i]->Angles[j] = anim->frames[i]->Angles[angle];
				angle++;
			}
			else
			{
				frames[i]->Angles[j] = stand->Angles[j];
			}
		}
		for (j = 0; j < PositionCount; j++)
		{
			if (position < anim->PositionCount && AngleBones[j] == anim->PositionBones[position])
			{
				frames[i]->Positions[j] = anim->frames[i]->Positions[position];
				position++;
			}
			else
			{
				frames[i]->Positions[j] = stand->Positions[j];
			}
		}
	}
}

CAnim::CAnim(LH3DMesh* mesh, LHMatrix* base, LHMatrix* inverse_base, LH3DAnim* anim)
{
	Duration = anim->Duration;
	Cyclic = anim->IsCyclic() != 0;
	UnusedSavedValue = anim->UnusedSavedValue;
	Distance = anim->Distance;
	Movement.Set(anim->Movement);
	FrameCount = anim->NumFrames;
	AngleCount = PositionCount = NumBones = mesh->GetListPtrSubmesh()[0]->NumBones;

	long  frameSize = sizeof(CFrame) + (AngleCount + PositionCount) * sizeof(LHPoint);
	long  size = (AngleCount + PositionCount + FrameCount) * sizeof(long) + FrameCount * frameSize;
	char* buffer = (char*)LH3DMem::Alloc(size);
	AngleBones = (long*)buffer;
	long offset = AngleCount * sizeof(long);
	PositionBones = (long*)(buffer + offset);
	offset += PositionCount * sizeof(long);
	int i;
	for (i = 0; i < AngleCount; i++)
	{
		PositionBones[i] = i;
		AngleBones[i] = i;
	}
	frames = (CFrame**)(buffer + offset);
	offset += FrameCount * sizeof(CFrame*);
	for (i = 0; i < FrameCount; i++)
	{
		frames[i] = (CFrame*)(buffer + offset);
		offset += frameSize;
		frames[i]->Angles = (LHPoint*)((char*)frames[i] + sizeof(CFrame));
		frames[i]->Positions = (LHPoint*)((char*)frames[i] + sizeof(CFrame) + AngleCount * sizeof(LHPoint));
		for (int j = 0; j < AngleCount; j++)
		{
			LHMatrix* matrices = anim->GetListPtrFrames()[i]->SubMeshes[0]->Matrices;
			long      bone = AngleBones[j];
			LH3DBone* boneInfo = &mesh->GetListPtrSubmesh()[0]->Bones[bone];
			LHPoint*  angle = &frames[i]->Angles[j];
			LHPoint*  position = &frames[i]->Positions[j];
			LHMatrix  m;
			m.Set(matrices[j]);
			if (bone != 0)
			{
				m.PostMultiply(base[boneInfo->Parent]);
			}
			m.PreMultiply(inverse_base[bone]);
			m.GetYXZ(&angle->y, &angle->x, &angle->z);
			position->Set(matrices[j].GetPos());
		}
	}
}

void SortCopy(long* dst, long* src, long count)
{
	for (long i = 0; i < count; i++)
	{
		long value = src[i];
		if (i == 0)
		{
			dst[0] = value;
		}
		else
		{
			long     j = 0;
			bool32_t done = false;
			long*    p = dst;
			while (!done)
			{
				if (value > *p)
				{
					j++;
					p++;
				}
				else
				{
					done = true;
				}
				if (j == i)
				{
					done = true;
				}
			}
			if (j == i)
			{
				dst[j] = value;
			}
			else
			{
				for (long k = i; k > j; k--)
				{
					dst[k] = dst[k - 1];
				}
				dst[j] = value;
			}
		}
	}
}

CAnim::CAnim(CAnim* anim, RemapInfo* remap, CFrame* old_stand, CFrame* new_stand, float blend)
{
	Duration = anim->Duration;
	Cyclic = anim->Cyclic;
	UnusedSavedValue = anim->UnusedSavedValue;
	Distance = anim->Distance;
	Movement = anim->Movement;
	FrameCount = anim->FrameCount;
	NumBones = remap->NumBones;
	if (new_stand == NULL)
	{
		Movement.x = -Movement.x;
	}
	AngleCount = 0;
	PositionCount = 0;

	int  i;
	int  j;
	int  k;
	long newBone;
	long oldBone;
	for (j = 0; j < anim->AngleCount; j++)
	{
		newBone = remap->Remap[anim->AngleBones[j]];
		if (newBone != LH3D_BONE_NONE)
		{
			temp_ang[AngleCount++] = newBone;
		}
	}
	for (j = 0; j < anim->PositionCount; j++)
	{
		newBone = remap->Remap[anim->PositionBones[j]];
		if (newBone != LH3D_BONE_NONE)
		{
			temp_pos[PositionCount++] = newBone;
		}
	}
	if (PositionCount == 0 && AngleCount == 0)
	{
		FrameCount = 0;
		return;
	}

	long  frameSize = sizeof(CFrame) + (AngleCount + PositionCount) * sizeof(LHPoint);
	long  size = (AngleCount + PositionCount + FrameCount) * sizeof(long) + FrameCount * frameSize;
	char* buffer = (char*)LH3DMem::Alloc(size);
	AngleBones = (long*)buffer;
	long offset = AngleCount * sizeof(long);
	PositionBones = (long*)(buffer + offset);
	offset += PositionCount * sizeof(long);
	SortCopy(AngleBones, temp_ang, AngleCount);
	SortCopy(PositionBones, temp_pos, PositionCount);
	frames = (CFrame**)(buffer + offset);
	offset += FrameCount * sizeof(CFrame*);
	for (i = 0; i < FrameCount; i++)
	{
		frames[i] = (CFrame*)(buffer + offset);
		offset += frameSize;
		frames[i]->Angles = (LHPoint*)((char*)frames[i] + sizeof(CFrame));
		frames[i]->Positions = (LHPoint*)((char*)frames[i] + sizeof(CFrame) + AngleCount * sizeof(LHPoint));
		for (j = 0; j < anim->AngleCount; j++)
		{
			oldBone = anim->AngleBones[j];
			newBone = remap->Remap[oldBone];
			if (newBone != LH3D_BONE_NONE)
			{
				k = 0;
				while (AngleBones[k] != newBone)
				{
					k++;
				}
				if (new_stand != NULL)
				{
					LHMatrix standMatrix;
					LHMatrix inverseOldStand;
					LHMatrix m;
					standMatrix.SetYXZMatrixOnly(new_stand->Angles[newBone].y, new_stand->Angles[newBone].x,
					                             new_stand->Angles[newBone].z);
					inverseOldStand.SetZXYMatrixOnly(-old_stand->Angles[oldBone].z, -old_stand->Angles[oldBone].x,
					                                 -old_stand->Angles[oldBone].y);
					m.SetYXZMatrixOnly(anim->frames[i]->Angles[j].y, anim->frames[i]->Angles[j].x,
					                   anim->frames[i]->Angles[j].z);
					m.PostMultiplyMatrixOnly(inverseOldStand);
					m.PostMultiplyMatrixOnly(standMatrix);
					m.GetYXZ(&frames[i]->Angles[k].y, &frames[i]->Angles[k].x, &frames[i]->Angles[k].z);
				}
				else
				{
					frames[i]->Angles[k].x = anim->frames[i]->Angles[j].x;
					frames[i]->Angles[k].y = -anim->frames[i]->Angles[j].y;
					frames[i]->Angles[k].z = -anim->frames[i]->Angles[j].z;
				}
			}
		}
		for (j = 0; j < anim->PositionCount; j++)
		{
			oldBone = anim->PositionBones[j];
			newBone = remap->Remap[oldBone];
			if (newBone != LH3D_BONE_NONE)
			{
				k = 0;
				while (PositionBones[k] != newBone)
				{
					k++;
				}
				if (new_stand != NULL)
				{
					LHPoint standOffset = new_stand->Positions[newBone] - old_stand->Positions[oldBone] * blend;
					frames[i]->Positions[k] = anim->frames[i]->Positions[j] * blend + standOffset;
				}
				else
				{
					LHPoint position = anim->frames[i]->Positions[j] - old_stand->Positions[oldBone];
					position.x = -position.x;
					frames[i]->Positions[k] = position + old_stand->Positions[newBone];
				}
			}
		}
	}
}

void CAnim::ReadBinary(LHFile* file)
{
	Duration = file->ReadLong();
	Cyclic = file->ReadLong() & 1;
	UnusedSavedValue = file->ReadFloat();
	Distance = file->ReadFloat();
	Movement.x = file->ReadFloat();
	Movement.y = file->ReadFloat();
	Movement.z = file->ReadFloat();
	FrameCount = file->ReadLong();
	NumBones = file->ReadLong();
	AngleCount = file->ReadLong();
	PositionCount = file->ReadLong();

	long  frameSize = sizeof(CFrame) + (AngleCount + PositionCount) * sizeof(LHPoint);
	long  size = (AngleCount + PositionCount + FrameCount) * sizeof(long) + FrameCount * frameSize;
	char* buffer = (char*)LH3DMem::Alloc(size);
	AngleBones = (long*)buffer;
	long offset = AngleCount * sizeof(long);
	PositionBones = (long*)(buffer + offset);
	offset += PositionCount * sizeof(long);
	int i;
	for (i = 0; i < AngleCount; i++)
	{
		AngleBones[i] = file->ReadLong();
	}
	for (i = 0; i < PositionCount; i++)
	{
		PositionBones[i] = file->ReadLong();
	}
	frames = (CFrame**)(buffer + offset);
	offset += FrameCount * sizeof(CFrame*);
	for (i = 0; i < FrameCount; i++)
	{
		frames[i] = (CFrame*)(buffer + offset);
		offset += frameSize;
		frames[i]->Angles = (LHPoint*)((char*)frames[i] + sizeof(CFrame));
		frames[i]->Positions = (LHPoint*)((char*)frames[i] + sizeof(CFrame) + AngleCount * sizeof(LHPoint));
		frames[i]->ReadBinary(file, AngleCount, PositionCount);
	}
}

void CAnim::WriteBinary(LHFile* file)
{
	file->WriteLong(Duration);
	file->WriteLong(Cyclic);
	file->WriteFloat(UnusedSavedValue);
	file->WriteFloat(Distance);
	file->WriteFloat(Movement.x);
	file->WriteFloat(Movement.y);
	file->WriteFloat(Movement.z);
	file->WriteLong(FrameCount);
	file->WriteLong(NumBones);
	file->WriteLong(AngleCount);
	file->WriteLong(PositionCount);
	int i;
	for (i = 0; i < AngleCount; i++)
	{
		file->WriteLong(AngleBones[i]);
	}
	for (i = 0; i < PositionCount; i++)
	{
		file->WriteLong(PositionBones[i]);
	}
	for (i = 0; i < FrameCount; i++)
	{
		frames[i]->WriteBinary(file, AngleCount, PositionCount);
	}
}

int CAnim::GetWriteSize()
{
	int size = sizeof(Duration) + sizeof(Cyclic) + sizeof(UnusedSavedValue) + sizeof(Distance) + sizeof(Movement) +
	           sizeof(FrameCount) + sizeof(NumBones) + sizeof(AngleCount) + sizeof(PositionCount);
	int i;
	for (i = 0; i < AngleCount; i++)
	{
		size += sizeof(long);
	}
	for (i = 0; i < PositionCount; i++)
	{
		size += sizeof(long);
	}
	for (i = 0; i < FrameCount; i++)
	{
		size += frames[i]->GetWriteSize(AngleCount, PositionCount);
	}
	return size;
}

void CFrame::ReadBinary(LHFile* file, long angle_count, long position_count)
{
	int i;
	for (i = 0; i < angle_count; i++)
	{
		Angles[i].x = file->ReadFloat();
		Angles[i].y = file->ReadFloat();
		Angles[i].z = file->ReadFloat();
	}
	for (i = 0; i < position_count; i++)
	{
		Positions[i].x = file->ReadFloat();
		Positions[i].y = file->ReadFloat();
		Positions[i].z = file->ReadFloat();
	}
}

void CFrame::WriteBinary(LHFile* file, long angle_count, long position_count)
{
	int i;
	for (i = 0; i < angle_count; i++)
	{
		file->WriteFloat(Angles[i].x);
		file->WriteFloat(Angles[i].y);
		file->WriteFloat(Angles[i].z);
	}
	for (i = 0; i < position_count; i++)
	{
		file->WriteFloat(Positions[i].x);
		file->WriteFloat(Positions[i].y);
		file->WriteFloat(Positions[i].z);
	}
}

int CFrame::GetWriteSize(long angle_count, long position_count)
{
	int size = 0;
	int i;
	for (i = 0; i < angle_count; i++)
	{
		size += sizeof(LHPoint);
	}
	for (i = 0; i < position_count; i++)
	{
		size += sizeof(LHPoint);
	}
	return size;
}

void CAnim::FillBuffer(LHMatrix* buffer, LH3DMesh* mesh, LHMatrix* base, LHMatrix* inverse_base, long time,
                       CFrame* stand, long* mirror_bones, bool32_t fill_all)
{
	int duration;
	if (Cyclic)
	{
		duration = Duration;
	}
	else
	{
		duration = Duration * FrameCount / (FrameCount - 1);
	}
	int frame = FrameCount * time / duration;
	if (frame < 0)
	{
		frame = 0;
	}
	if (frame >= FrameCount)
	{
		frame = FrameCount - 1;
	}
	int next = frame + 1;
	if (next == FrameCount)
	{
		next = 0;
	}
	float blend = ((float)FrameCount / duration) * time - frame;

	int angle = 0;
	int position = 0;
	for (int i = 0; i < NumBones; i++)
	{
		long bone;
		if (mirror_bones != NULL)
		{
			bone = mirror_bones[i];
		}
		else
		{
			bone = i;
		}
		LHMatrix*    matrix = &buffer[bone];
		LH3DSubMesh* submesh = mesh->GetListPtrSubmesh()[0];
		LH3DBone*    boneInfo = &submesh->Bones[bone];
		if (angle < AngleCount && i == AngleBones[angle])
		{
			LHPoint* angle0 = &frames[frame]->Angles[angle];
			LHPoint* angle1 = &frames[next]->Angles[angle];
			LHMatrix m0;
			LHMatrix m1;
			if (mirror_bones != NULL)
			{
				m0.SetYXZMatrixOnly(-angle0->y, angle0->x, -angle0->z);
				m1.SetYXZMatrixOnly(-angle1->y, angle1->x, -angle1->z);
			}
			else
			{
				m0.SetYXZMatrixOnly(angle0->y, angle0->x, angle0->z);
				m1.SetYXZMatrixOnly(angle1->y, angle1->x, angle1->z);
			}
			LHMatrix m;
			LHMATRIX_BLEND_MATRIX_ONLY(m, m0, m1, blend);
			m.NormaliseMatrixOnly();
			matrix->SetMatrixOnly(base[bone]);
			matrix->PostMultiplyMatrixOnly(m);
			if (i != 0)
			{
				matrix->PostMultiplyMatrixOnly(inverse_base[boneInfo->Parent]);
			}
			angle++;
		}
		else if (fill_all)
		{
			LHPoint* standAngle = &stand->Angles[bone];
			LHMatrix m;
			m.SetYXZMatrixOnly(standAngle->y, standAngle->x, standAngle->z);
			matrix->SetMatrixOnly(base[bone]);
			matrix->PostMultiplyMatrixOnly(m);
			if (i != 0)
			{
				matrix->PostMultiplyMatrixOnly(inverse_base[boneInfo->Parent]);
			}
		}
		if (position < PositionCount && i == PositionBones[position])
		{
			LHPoint* position0 = &frames[frame]->Positions[position];
			LHPoint* position1 = &frames[next]->Positions[position];
			if (mirror_bones != NULL)
			{
				LHPoint pos;
				LHPOINT_BLEND(pos, *position0, *position1, blend);
				if (i != 0)
				{
					pos -= stand->Positions[i];
					if (canim_bodge_for_bear && i == 1)
					{
						pos.y = -pos.y;
					}
					else
					{
						pos.z = -pos.z;
					}
					pos += stand->Positions[bone];
				}
				else
				{
					pos -= stand->Positions[i];
					pos.x = -pos.x;
					pos += stand->Positions[bone];
				}
				matrix->SetTranslateOnly(pos);
			}
			else
			{
				LHPOINT_BLEND_SET(matrix->GetPos(), *position0, *position1, blend);
			}
			position++;
		}
		else if (fill_all)
		{
			matrix->SetTranslateOnly(stand->Positions[bone]);
		}
	}
}

void CAnim::AdjustForNewBasedOnStand(CAnim* old_stand, CAnim* new_stand)
{
	for (int i = 0; i < FrameCount; i++)
	{
		CFrame* frame = frames[i];
		CFrame* oldFrame = old_stand->frames[0];
		CFrame* newFrame = new_stand->frames[0];
		int     j;
		for (j = 0; j < AngleCount; j++)
		{
			long     bone = AngleBones[j];
			LHMatrix newMatrix;
			LHMatrix inverseOld;
			LHMatrix m;
			newMatrix.SetYXZMatrixOnly(newFrame->Angles[bone].y, newFrame->Angles[bone].x, newFrame->Angles[bone].z);
			inverseOld.SetZXYMatrixOnly(-oldFrame->Angles[bone].z, -oldFrame->Angles[bone].x,
			                            -oldFrame->Angles[bone].y);
			m.SetYXZMatrixOnly(frame->Angles[j].y, frame->Angles[j].x, frame->Angles[j].z);
			m.PostMultiplyMatrixOnly(inverseOld);
			m.PostMultiplyMatrixOnly(newMatrix);
			m.GetYXZ(&frame->Angles[j].y, &frame->Angles[j].x, &frame->Angles[j].z);
		}
		for (j = 0; j < PositionCount; j++)
		{
			long bone = PositionBones[j];
			frame->Positions[j].x += newFrame->Positions[bone].x - oldFrame->Positions[bone].x;
			frame->Positions[j].y += newFrame->Positions[bone].y - oldFrame->Positions[bone].y;
			frame->Positions[j].z += newFrame->Positions[bone].z - oldFrame->Positions[bone].z;
		}
	}
}

void CAnim::ModifyBufferByDifferenceFromFrame(LHMatrix* buffer, CFrame* base_frame, LH3DMesh* mesh, LHMatrix* base,
                                              LHMatrix* inverse_base, long time, CFrame* stand, long* mirror_bones)
{
	int duration;
	if (Cyclic)
	{
		duration = Duration;
	}
	else
	{
		duration = Duration * FrameCount / (FrameCount - 1);
	}
	int frame = FrameCount * time / duration;
	if (frame >= FrameCount)
	{
		frame = FrameCount - 1;
	}
	int next = frame + 1;
	if (next == FrameCount)
	{
		next = 0;
	}
	float blend = ((float)FrameCount / duration) * time - frame;

	int angle = 0;
	int position = 0;
	for (int i = 0; i < NumBones; i++)
	{
		long bone;
		if (mirror_bones != NULL)
		{
			bone = mirror_bones[i];
		}
		else
		{
			bone = i;
		}
		LHMatrix*    matrix = &buffer[bone];
		LH3DSubMesh* submesh = mesh->GetListPtrSubmesh()[0];
		LH3DBone*    boneInfo = &submesh->Bones[bone];
		if (angle < AngleCount && i == AngleBones[angle])
		{
			LHPoint* angle0 = &frames[frame]->Angles[angle];
			LHPoint* angle1 = &frames[next]->Angles[angle];
			LHPoint* baseAngle = &base_frame->Angles[angle];
			LHMatrix m0;
			LHMatrix m1;
			LHMatrix inverseBaseAngle;
			if (mirror_bones != NULL)
			{
				m0.SetYXZMatrixOnly(-angle0->y, angle0->x, -angle0->z);
				m1.SetYXZMatrixOnly(-angle1->y, angle1->x, -angle1->z);
				inverseBaseAngle.SetZXYMatrixOnly(baseAngle->z, -baseAngle->x, baseAngle->y);
			}
			else
			{
				m0.SetYXZMatrixOnly(angle0->y, angle0->x, angle0->z);
				m1.SetYXZMatrixOnly(angle1->y, angle1->x, angle1->z);
				inverseBaseAngle.SetZXYMatrixOnly(-baseAngle->z, -baseAngle->x, -baseAngle->y);
			}
			LHMatrix m;
			LHMATRIX_BLEND_MATRIX_ONLY(m, m0, m1, blend);
			m.NormaliseMatrixOnly();
			if (i != 0)
			{
				matrix->PostMultiplyMatrixOnly(base[boneInfo->Parent]);
			}
			matrix->PostMultiplyMatrixOnly(inverseBaseAngle);
			matrix->PostMultiplyMatrixOnly(m);
			if (i != 0)
			{
				matrix->PostMultiplyMatrixOnly(inverse_base[boneInfo->Parent]);
			}
			angle++;
		}
		if (position < PositionCount && i == PositionBones[position])
		{
			LHPoint* position0 = &frames[frame]->Positions[position];
			LHPoint* position1 = &frames[next]->Positions[position];
			LHPoint* basePosition = &base_frame->Positions[position];
			LHPoint  pos;
			LHPOINT_BLEND_SUB(pos, *position0, *position1, blend, *basePosition);
			if (mirror_bones != NULL)
			{
				if (i != 0)
				{
					if (canim_bodge_for_bear && i == 1)
					{
						pos.y = -pos.y;
					}
					else
					{
						pos.z = -pos.z;
					}
				}
				else
				{
					pos.x = -pos.x;
				}
				matrix->PostTranslation(pos);
			}
			else
			{
				matrix->PostTranslation(pos);
			}
			position++;
		}
	}
}
