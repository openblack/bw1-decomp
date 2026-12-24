#include "PSysGeom.h"
#include <math.h>
#include <string> /* For std::string */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include "GJPrimitive.h"
#ifndef VERSION_BW1WCI
#include "ParticleConstants.h"
#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#endif
#include "PSysAtomCore.h"
#include "PSysRules.h"

void TestDisk::Eval(float value, float* x, float* y) const
{
	*x = value;
	*y = 0.0f;
}

void ScaleUVs(GJVector<UVCoord>* uvs, float scale_u, float scale_v)
{
	for (long i = 0; i < uvs->Size; i++)
	{
		uvs->Data[i].U = scale_u * uvs->Data[i].U;
		uvs->Data[i].V = scale_v * uvs->Data[i].V;
	}
}

void ZR_SurfRevol::OffsetUVs(const GJVector<UVCoord>& base_uvs, long num_u, long num_v, GJVector<UVCoord>* uvs,
                             float phase) const
{
	long row;
	long column;
	long index = 0;
	for (row = 0; row < num_v; row++)
	{
		float remaining = 1.0f - (float)row / ((float)num_v - 1.0f);
		float shift = remaining * remaining;
		for (column = 0; column < num_u; column++)
		{
			uvs->Data[index].U = shift * MaxUVChange * phase + base_uvs.Data[index].U;
			index++;
		}
	}
}

ZR_SurfRevol::CollectionData::~CollectionData()
{
	if (Material != NULL)
	{
		Material->Release();
	}
}

ZR_SurfRevol::~ZR_SurfRevol() {}

UR_RingSpin::CollectionData::CollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier)
{
	FirstUpdate = true;
}
