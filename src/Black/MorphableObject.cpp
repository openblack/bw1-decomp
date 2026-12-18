#include <string.h> /* For strcat, strcpy */

#include <Lionhead/LH3DLib/development/CAnim.h>        /* For struct CAnim */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DRender.h>   /* For LH3DRender::CreateMaterial */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>  /* For struct LH3DTexture */

#include "Morphable.h"

// BW1W120 00d3f008
LH3DMaterial* HairMaterial;
// BW1W120 00d3f004
static LH3DTexture* HairTexture;
// BW1W120 00d3eefc
static char MorphableError[0x100];

void morphable_error(char* message, char* detail)
{
	strcpy(MorphableError, message);
	strcat(MorphableError, detail);
}

#ifndef VERSION_BW1W100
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
#endif

void Morphable::SetAnimTime(int anim_index, int duration)
{
	for (int anim_set = 0; anim_set < MORPHABLE_ANIM_SET_COUNT; anim_set++)
	{
		CAnim* anim = GetSetAnim(anim_index, anim_set, 0);
		if (anim != NULL)
		{
			anim->Duration = duration;
		}
	}
}

uint32_t Morphable::LoadExtraTexture()
{
	if (HairTexture != NULL)
	{
		return 0;
	}
	HairTexture = LH3DTexture::Create((void*)CREATURE_HAIR_TEXTURE_PATH,
	                                  LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, LH3D_TEXTURE_ID_NONE, NULL);
	if (HairTexture == NULL)
	{
		return 0;
	}
	if (HairMaterial != NULL)
	{
		delete HairMaterial;
	}
	HairMaterial = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_TEXTURED_CHROMA, HairTexture);
	if (HairMaterial == NULL)
	{
		return 0;
	}
	HairMaterial->AlphaReference = HAIR_MATERIAL_ALPHA_REFERENCE;
	return 1;
}
