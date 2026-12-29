#include "LH3DEye.h"

#include "ExtraBone.h"          /* For struct ExtraBone */
#include "LH3DAnimatedObject.h" /* For class LH3DAnimatedObject */
#include "LH3DMath.h"           /* For FloatToInt, InverseSquareRoot */
#include "LH3DMesh.h"           /* For LH3DMesh */
#include "LH3DObject.h"         /* For class LH3DObject */
#include "LH3DPrimitive.h"      /* For LH3DPrimitive, GetLightLevel, ScaleColor */
#include "LH3DSubMesh.h"        /* For struct LH3DSubMesh */
#include "LH3DTech.h"           /* For LH3DTech */
#include "LHMatrix.h"           /* For struct LHMatrix */
#include "LHRandom.h"           /* For Random */

#define EYE_MESH_PATH              "Data\\MISC\\Eyes"
#define R_PAUP_UP                  EYE_MESH_PATH "\\r_paupe_up.l3d"
#define R_PAUP_DOWN                EYE_MESH_PATH "\\r_paupe_down.l3d"
#define L_PAUP_UP                  EYE_MESH_PATH "\\l_paupe_up.l3d"
#define L_PAUP_DOWN                EYE_MESH_PATH "\\l_paupe_down.l3d"
#define EYE_BALL                   EYE_MESH_PATH "\\eye_ball.l3d"
#define R_PAUP_UP2                 EYE_MESH_PATH "\\r_paupe_up2.l3d"
#define R_PAUP_DOWN2               EYE_MESH_PATH "\\r_paupe_down2.l3d"
#define L_PAUP_UP2                 EYE_MESH_PATH "\\l_paupe_up2.l3d"
#define L_PAUP_DOWN2               EYE_MESH_PATH "\\l_paupe_down2.l3d"
#define EYE_BALL2                  EYE_MESH_PATH "\\eye_ball2.l3d"
#define LH3D_EYE_BLINK_FADE_TIME   50
#define LH3D_EYE_BLINK_FADE_SCALE  0.02f
#define LH3D_EYE_PAUPE_UPPER_SCALE 0.47f
#define LH3D_EYE_PAUPE_LOWER_SCALE -0.35f
#define LH3D_EYE_IRIS_FRAME_U      0.125f
#define LH3D_EYE_IRIS_V            0.75f
#define LH3D_EYE_LIGHT_SCALE       255.0f

// BW1W120 00c3a1d8 BW1M119 011ceab0 (LHCombined Release)
float g_angle_light[LH3D_EYE_TYPE_COUNT][4] = {
	{0.0f, 0.0f, 0.195f, 0.262f}, {-0.15625f, -0.045f, 0.34f, -0.253333f}, {-0.28125f, -0.165f, 0.705f, -0.333333f}};
// BW1W120 00c3a208 BW1M119 011ceae0 (LHCombined Release)
int g_index_eye_color[LH3D_EYE_TYPE_COUNT] = {4, 3, 5};

void LH3DEye::Draw()
{
	LidClosure = 0.0f;
	if (Blinking)
	{
		if (BlinkTime > BlinkLength + 2 * LH3D_EYE_BLINK_FADE_TIME)
		{
			Blinking = false;
			BlinkLength = (long)Random(100.0f, 200.0f);
			BlinkTime = 0;
			field_0x28 = 0;
		}
		else
		{
			if (BlinkTime < LH3D_EYE_BLINK_FADE_TIME)
			{
				LidClosure = BlinkTime * LH3D_EYE_BLINK_FADE_SCALE;
			}
			else if (BlinkTime < BlinkLength + LH3D_EYE_BLINK_FADE_TIME)
			{
				LidClosure = 1.0f;
			}
			else
			{
				LidClosure = 1.0f - (BlinkTime - (BlinkLength + LH3D_EYE_BLINK_FADE_TIME)) * LH3D_EYE_BLINK_FADE_SCALE;
			}
			BlinkTime += LH3DTech::GetGameTimeInc();
		}
	}
	else
	{
		BlinkDelay -= LH3DTech::GetGameTimeInc();
		if (BlinkDelay < 0)
		{
			Blinking = true;
			BlinkDelay = (long)Random(1000.0f, 5000.0f);
		}
		else
		{
			Blinking = false;
		}
	}

	// BW1W120 00faa7e8 BW1M119 011c2818 (LHCombined Release)
	static float targetAngle = 0.0f;
	// BW1W120 00c3a214 BW1M119 011c2810 (LHCombined Release)
	static float turnSpeed = 0.7f;
	float        step = turnSpeed * LH3DTech::GetGameTimeInc() / 1000.0f;
	if (targetAngle != Angle)
	{
		if (Angle > targetAngle)
		{
			Angle -= step;
			if (Angle < targetAngle)
			{
				Angle = targetAngle;
			}
		}
		else
		{
			Angle += step;
			if (Angle > targetAngle)
			{
				Angle = targetAngle;
			}
		}
	}
	else
	{
		targetAngle = Random(-0.25f, 0.25f);
	}

	// BW1W120 00faa7ec BW1M119 011c2808 (LHCombined Release)
	static float minLidClosure = 0.0f;
	// BW1W120 00faa7f0 BW1M119 011c2800 (LHCombined Release)
	static uint32_t targetTime = 0;
	// BW1W120 00c3a218 BW1M119 011c27f8 (LHCombined Release)
	static uint32_t targetInterval = 300;
	targetTime += LH3DTech::GetGameTimeInc();
	if (targetTime > targetInterval)
	{
		targetTime = 0;
		minLidClosure = Random(0.0f, 0.3f);
	}
	if (LidClosure < minLidClosure)
	{
		LidClosure = minLidClosure;
	}

	LHPoint         direction(0.0f, 0.0f, -1.0f);
	LHPoint         normal;
	LHMatrix        look;
	const LHMatrix& transform = look;
	LHMatrix        matrix = LH3DMesh::g_current_list_matrix[Bones->BoneIndex[0]];
	matrix.PostMultiply(LH3DTech::g_clipping_to_world);
	matrix.PreMultiply(Bones->Matrix[0]);
	LHMatrix turn;
	turn.SetIdentity();
	turn._11 = -1.0f;
	turn.PostRotateY(PI_F);
	matrix.PreMultiply(turn);
	LHPoint sun(DEFAULT_SUN);
	sun *= InverseSquareRoot(sun.GetSquareNorm());
	look.SetRotationY(g_angle_light[Type][0]);
	look.RotateX(g_angle_light[Type][1]);
	normal.Set(
		transform.m[0] * direction.x + transform.m[3] * direction.y + transform.m[6] * direction.z + transform.m[9],
		transform.m[1] * direction.x + transform.m[4] * direction.y + transform.m[7] * direction.z + transform.m[10],
		transform.m[2] * direction.x + transform.m[5] * direction.y + transform.m[8] * direction.z + transform.m[11]);
	matrix.TransformVector(normal);
	normal *= InverseSquareRoot(normal.GetSquareNorm());
	unsigned long color = ScaleColor(Object->color, GetLightLevel(FloatToInt((sun * normal) * LH3D_EYE_LIGHT_SCALE)));
	Parts[0]->specular = Parts[1]->specular = Parts[2]->specular = Parts[3]->specular = Parts[4]->specular =
		Object->specular;
	Parts[0]->color = color;
	Parts[1]->color = color;
	Parts[4]->color = color;
	Parts[4]->matrix = matrix;
	if (Angle != 0.0f)
	{
		Parts[4]->matrix.RotateY(Angle);
	}
	Parts[4]->AddDrawing();
	DrawPaupe(0, &matrix, &matrix);
	turn.SetIdentity();
	turn._11 = -1.0f;
	turn.PostRotateY(PI_F);
	LHMatrix* secondMatrix = &LH3DMesh::g_current_list_matrix[Bones->BoneIndex[1]];
	secondMatrix->PostMultiply(LH3DTech::g_clipping_to_world);
	secondMatrix->PreMultiply(Bones->Matrix[1]);
	secondMatrix->PreMultiply(turn);
	look.SetRotationY(g_angle_light[Type][2]);
	look.RotateX(g_angle_light[Type][3]);
	normal.Set(
		transform.m[0] * direction.x + transform.m[3] * direction.y + transform.m[6] * direction.z + transform.m[9],
		transform.m[1] * direction.x + transform.m[4] * direction.y + transform.m[7] * direction.z + transform.m[10],
		transform.m[2] * direction.x + transform.m[5] * direction.y + transform.m[8] * direction.z + transform.m[11]);
	secondMatrix->TransformVector(normal);
	normal *= InverseSquareRoot(normal.GetSquareNorm());
	color = ScaleColor(Object->color, GetLightLevel(FloatToInt((sun * normal) * LH3D_EYE_LIGHT_SCALE)));
	Parts[4]->matrix = *secondMatrix;
	if (Angle != 0.0f)
	{
		Parts[4]->matrix.RotateY(Angle);
	}
	Parts[4]->color = color;
	Parts[4]->AddDrawing();
	Parts[2]->color = color;
	Parts[3]->color = color;
	DrawPaupe(1, secondMatrix, secondMatrix);
}

void LH3DEye::DrawPaupe(long index, LHMatrix* upper, LHMatrix* lower)
{
	long      part = index * 2;
	LHMatrix* matrix = &Parts[part]->matrix;
	*matrix = *upper;
	matrix->RotateX(LidClosure * LH3D_EYE_PAUPE_UPPER_SCALE);
	Parts[part]->AddDrawing();
	matrix = &Parts[part + 1]->matrix;
	*matrix = *upper;
	matrix->RotateX(LidClosure * LH3D_EYE_PAUPE_LOWER_SCALE);
	Parts[part + 1]->AddDrawing();
}

// BW1W120 00884000 BW1M119 0111a3d0 (LHCombined Release)
static void ComputeDuDv(float* u, float* v, LH3DMesh* mesh)
{
	float sumU = 0.0f;
	float sumV = 0.0f;
	long  count = 0;
	for (int i = 0; i < mesh->SubmeshCount; i++)
	{
		LH3DSubMesh* subMesh = mesh->submeshes[i];
		for (int j = 0; j < subMesh->NumPrimitives; j++)
		{
			LH3DPrimitive* primitive = subMesh->primitives_[j];
			for (int k = 0; k < primitive->NumVertices; k++)
			{
				sumU += primitive->Vertices[k].uv.x;
				sumV += primitive->Vertices[k].uv.y;
			}
			count += primitive->NumVertices;
		}
	}
	float averageU = sumU / (float)count;
	float averageV = sumV / (float)count;
	if (averageU > 0.5)
	{
		*u = 0.5f;
	}
	else
	{
		*u = 0.0f;
	}
	if (averageV > 0.5)
	{
		*v = 0.5f;
	}
	else
	{
		*v = 0.0f;
	}
}

// BW1W120 008840e0 BW1M119 inlined
static bool32_t IsKnownType(long type)
{
	if (type < 0)
	{
		return false;
	}
	return type < LH3D_EYE_TYPE_COUNT;
}

LH3DEye::LH3DEye(ExtraBone* bones, LH3DAnimatedObject* object, long index)
{
	Type = index;
	Bones = bones;
	Angle = 0.0f;
	LidClosure = 0.0f;
	Object = object;
	Offset = LHPoint(0.0f, 0.0f, 0.0f);
	field_0x1c = 0.0f;
	field_0x18 = 0.0f;
	field_0x14 = 0.0f;
	Blinking = false;
	BlinkDelay = 0;
	BlinkLength = 200;
	field_0x28 = 0;
	BlinkTime = 0;

	char names[LH3D_EYE_TYPE_COUNT][LH3D_EYE_PART_COUNT][255] = {
		{R_PAUP_UP, R_PAUP_DOWN, L_PAUP_UP, L_PAUP_DOWN, EYE_BALL},
		{R_PAUP_UP, R_PAUP_DOWN, L_PAUP_UP, L_PAUP_DOWN, EYE_BALL},
		{R_PAUP_UP2, R_PAUP_DOWN2, L_PAUP_UP2, L_PAUP_DOWN2, EYE_BALL2},
	};

	float u = 0.0f;
	float v = 0.0f;
	ComputeDuDv(&u, &v, object->GetMesh());
	if (IsKnownType(index))
	{
		v = 0.0f;
		u = 0.0f;
	}
	for (int i = 0; i < LH3D_EYE_PART_COUNT; i++)
	{
		Parts[i] = LH3DObject::Create(LH3DObject::STATIC);
		Parts[i]->SetDisappear(false);
		LH3DTexture* texture = object->GetMesh()->submeshes[0]->primitives_[0]->Material.texture;
		LH3DMesh*    mesh = LH3DMesh::CreateFromHD(names[Type][i], true);
		Parts[i]->SetMesh(mesh, NULL, NULL);
		if (i == 4)
		{
			mesh->GetListPtrSubmesh()[0]->GetListPtrPrimitive()[0]->GetMaterial()->texture = g_tex_misc0;
			Parts[i]->SetAnimatedUV(g_index_eye_color[Type] * LH3D_EYE_IRIS_FRAME_U, LH3D_EYE_IRIS_V);
		}
		else
		{
			mesh->GetListPtrSubmesh()[0]->GetListPtrPrimitive()[0]->GetMaterial()->texture = texture;
			Parts[i]->SetAnimatedUV(u, v);
			if (IsKnownType(index))
			{
				for (int j = 0; j < mesh->SubmeshCount; j++)
				{
					LH3DSubMesh* subMesh = mesh->submeshes[j];
					for (int k = 0; k < subMesh->NumPrimitives; k++)
					{
						LH3DPrimitive* primitive = subMesh->primitives_[k];
						for (int l = 0; l < primitive->NumVertices; l++)
						{
							LH3DVertex* vertex = &primitive->Vertices[l];
							vertex->uv.x *= 2.0f;
							vertex->uv.y *= 2.0f;
						}
					}
				}
			}
		}
		Parts[i]->SetDynamicLighting(false);
	}
}

LH3DEye::~LH3DEye()
{
	for (int i = 0; i < LH3D_EYE_PART_COUNT; i++)
	{
		Parts[i]->GetMesh()->Release();
		Parts[i]->SetMesh(NULL, NULL, NULL);
		Parts[i]->Release();
	}
}
