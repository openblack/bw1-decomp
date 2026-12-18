#include "GameTimeConstants.h"
#include "PSysHandFX.h"

#include <Lionhead/LH3DLib/development/LH3DGJAnimVolFX.h> /* For LH3DGJAnimVolFX::Release */
#include <Lionhead/LH3DLib/development/LH3DObject.h>      /* For LH3DObject::Release */

#include "ColourConstants.h" /* For White */

HandFX* PSysHandFX::CreateHandFX()
{
	PHandFX* fx = NEW(147) PHandFX();
	fx->LoadBandMesh();
	return (HandFX*)fx;
}

PHandFX::~PHandFX()
{
	if (BandMesh != NULL)
	{
		BandMesh = NULL;
	}
	while (PermBands.First != NULL)
	{
		PermBands.DeleteFromList(PermBands.First);
	}
	while (Bands.First != NULL)
	{
		Bands.DeleteFromList(Bands.First);
	}
}

HandGlow::~HandGlow()
{
	if (Object != NULL)
	{
		Object->Release();
		Object = NULL;
	}
	if (VolFX != NULL)
	{
		VolFX->Release();
		VolFX = NULL;
	}
}

void HandGlow::SetScale(float scale)
{
	Scale = scale;
}

void HandGlows::Release()
{
	if (this != NULL)
	{
		DeleteAll();
		operator delete(this);
	}
}

void HandGlows::DeleteAll()
{
	for (int type = 0; type < HAND_GLOW_TYPE_LAST; type++)
	{
		if (Glows[type] != NULL)
		{
			delete Glows[type];
			Glows[type] = NULL;
		}
	}
}

void HandGlows::Start(HAND_GLOW_TYPE type)
{
	if (Glows[type] == NULL)
	{
		Glows[type] = HandGlow::Create();
	}
}
