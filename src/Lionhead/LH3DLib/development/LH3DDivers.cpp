#include "LH3DDivers.h"

#include <math.h>   /* For sqrt */
#include <stdio.h>  /* For sprintf */
#include <stdlib.h> /* For malloc */
#include <string.h> /* For memcpy, memset */
#include <time.h>   /* For localtime, time */

#include <LHALL/Released/Headers/LH3DDivers.h> /* For class Fish, class FishRush */
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>   /* For LHFileLength, LHLoadData */
#include <Lionhead/LHLib/ver5.0/LHCollide.h>   /* For class NewCollide */
#include <Lionhead/LHLib/ver5.0/LHScreen.h>    /* For struct LHScreen */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>    /* For LHSys */
#include <Lionhead/LHLog/ver4.0/LHRegistry.h>

#include "Bitmap16B.h"          /* For struct Bitmap16B */
#include "CheveauxDeFeu.h"      /* For class CheveauxDeFeu */
#include "DansLesNuages.h"      /* For class DansLesNuages */
#include "EclairagePublic.h"    /* For struct EclairagePublic */
#include "Eureka.h"             /* For class Eureka */
#include "EvilOrAngel.h"        /* For class EvilOrAngel */
#include "GlowVillager.h"       /* For class GlowVillager */
#include "ExtraBone.h"          /* For struct ExtraBone */
#include "FallingRoot.h"        /* For class FallingRoot */
#include "Water.h"              /* For class GWater */
#include "LH3DAnim.h"           /* For struct LH3DAnim */
#include "LH3DArena.h"          /* For class LH3DArena */
#include "LH3DCT.h"             /* For struct LH3DCT */
#include "LH3DCameraChecker.h"  /* For struct LH3DCameraChecker */
#include "LH3DDynamicShadow.h"  /* For struct LH3DDynamicShadow */
#include "LH3DEye.h"            /* For class LH3DEye */
#include "HowManyPeople.h"      /* For class HowManyPeople */
#include "InfluenceCircle.h"    /* For class InfluenceCircle */
#include "LH3DExtraDotLight.h"  /* For struct LH3DExtraDotLight */
#include "LH3DFeetShadow.h"     /* For class LH3DFeetShadow */
#include "LH3DInBuild.h"        /* For struct LH3DInBuild */
#include "LH3DIsland.h"         /* For LH3DIsland */
#include "LH3DJustFootPrint.h"  /* For struct LH3DJustFootPrint */
#include "LH3DLevelOfDetail.h"  /* For struct LH3DLevelOfDetail */
#include "LH3DLine.h"           /* For class LH3DLine */
#include "LH3DMapCoords.h"      /* For struct LH3DMapCoords */
#include "LH3DMaterial.h"       /* For struct LH3DMaterial */
#include "LH3DMath.h"           /* For LH3DMath */
#include "LH3DMem.h"            /* For LH3DMem */
#include "LH3DMesh.h"           /* For LH3DMesh */
#include "LH3DMeshFootprint.h"  /* For struct LH3DMeshFootprint */
#include "LH3DObject.h"         /* For class LH3DObject */
#include "LH3DPrimitive.h"      /* For LH3DPrimitive */
#include "LH3DRender.h"         /* For LH3DRender */
#include "LH3DSky.h"            /* For class LH3DSky */
#include "LH3DSprite.h"         /* For struct LH3DSprite */
#include "LH3DSubMesh.h"        /* For struct LH3DSubMesh */
#include "LH3DTech.h"           /* For LH3DTech */
#include "LH3DText.h"           /* For struct GatheringText */
#include "LH3DTexture.h"        /* For struct LH3DTexture */
#include "LH3DTools.h"          /* For class LH3DTools */
#include "LH3DVRAMTex.h"        /* For struct LH3DVRAMTex */
#include "LH3DZSorter.h"        /* For class LH3DZSorter */
#include "LH3DWetFeet.h"        /* For class LH3DWetFeet */
#include "LHIlib.h"             /* For class LHIlib */
#include "Leash.h"              /* For class Leash */
#include "LHMatrix.h"           /* For struct LHMatrix */
#include "LHRandom.h"           /* For Random */
#include "LHTGA.h"              /* For struct LHTGA */
#include "RootsPile.h"          /* For class RootsPile */
#include "ScriptedScreenShot.h" /* For class ScriptedScreenShot */
#include "SmokyStuff.h"         /* For struct SmokyStuff */
#include "SuperVillager.h"      /* For class SuperVillager */
#include "TouchMyEdge.h"        /* For class TouchMyEdge */
#include "TemporaryShadow.h"    /* For class TemporaryShadow */

#define LH3D_FEET_SHADOW_TEXTURE_SIZE         32
#define LH3D_FEET_SHADOW_SIDE_SIZE            0.2f
#define LH3D_FEET_SHADOW_LIGHT_SIZE           2.0f
#define LH3D_FEET_SHADOW_SOLID_CORNERS        2
#define LH3D_FEET_SHADOW_BACK_OFFSET          -0.02f
#define LH3D_FEET_SHADOW_TEXTURE_PATH         ".\\Data\\Textures\\human_shadow.raw"
#define LH3D_IN_BUILD_COLOR_SCALE             0xc0
#define LHTGA_IMAGE_TYPE_TRUE_COLOR           2
#define LHTGA_PIXEL_DEPTH                     32
#define LHTGA_DESCRIPTOR_TOP_LEFT             0x20
#define LHTGA_DESCRIPTOR                      (LHTGA_DESCRIPTOR_TOP_LEFT | 8)
#define LHTGA_HD_SIZE                         256
#define LHTGA_CHANNEL_MAX                     255
#define LH3D_TOOLS_TEXT_SIZE                  0x400
#define LH3D_TEXTURE_PACK_SIZE                256
#define LH3D_TEXTURE_PACK_NO_OFFSETS          0xffffffff
#define BITMAP_16B_LOW_RES_SIZE               128
#define BITMAP_16B_RAW_SIZE                   256
#define LH3D_TOOLS_SCREEN_SIZE                50
#define LH3D_TOOLS_SCREEN_DEPTH               16
#define LH3D_TOOLS_EXTENSION_LENGTH           4
#define ECLAIRAGE_PUBLIC_OFFSET               50.0f
#define ECLAIRAGE_PUBLIC_PERIOD               30.0f
#define ECLAIRAGE_PUBLIC_TYPE_LOW             1
#define ECLAIRAGE_PUBLIC_LOW_HEIGHT           1.0f
#define ECLAIRAGE_PUBLIC_HEIGHT               5.0f
#define ECLAIRAGE_PUBLIC_GLOW                 2
#define ECLAIRAGE_PUBLIC_SIZE_VARIATION       0.1f
#define ECLAIRAGE_PUBLIC_FLAME_SIZE           1.0f
#define ECLAIRAGE_PUBLIC_GLOW_SIZE            3.0f
#define ECLAIRAGE_PUBLIC_COLOUR               0xfff38421
#define ECLAIRAGE_PUBLIC_GLOW_FRAME           56
#define ECLAIRAGE_PUBLIC_FRAMES               32
#define ECLAIRAGE_PUBLIC_FRAME_STEP           10
#define ECLAIRAGE_PUBLIC_FRAME_PERIOD         700
#define ECLAIRAGE_PUBLIC_FLICKER              0.5f
#define ECLAIRAGE_PUBLIC_LIGHT_SIZE           14
#define ECLAIRAGE_PUBLIC_SPECULAR_SIZE        (ECLAIRAGE_PUBLIC_LIGHT_SIZE * ECLAIRAGE_PUBLIC_LIGHT_SIZE * 3)
#define ECLAIRAGE_PUBLIC_DARKNESS             48.0f
#define ECLAIRAGE_PUBLIC_SPECULAR_PATH        "Data\\Textures\\village_specular.raw"
#define ECLAIRAGE_PUBLIC_DIFFUSE_PATH         "Data\\Textures\\village_diffuse.raw"
#define SCRIPTED_SCREEN_SHOT_LOCK             (DDLOCK_WAIT | DDLOCK_READONLY | DDLOCK_NOSYSLOCK)
#define SCRIPTED_SCREEN_SHOT_565_GREEN        0x7e0
#define SCRIPTED_SCREEN_SHOT_FULL_WIDTH       400
#define SCRIPTED_SCREEN_SHOT_FULL_HEIGHT      300
#define SCRIPTED_SCREEN_SHOT_HALF_HEIGHT      128
#define SCRIPTED_SCREEN_SHOT_HALF_BLEND       0x80
#define SCRIPTED_SCREEN_SHOT_THUMBNAIL_WIDTH  128
#define SCRIPTED_SCREEN_SHOT_THUMBNAIL_HEIGHT 64
#define SCRIPTED_SCREEN_SHOT_THUMBNAILS       8
#define CITADEL_TEXTURE_SIZE                  256
#define CITADEL_TEXTURE_DESC_FLAGS          (DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT | DDSD_MIPMAPCOUNT)
#define CITADEL_TEXTURE_CAPS                (DDSCAPS_COMPLEX | DDSCAPS_SYSTEMMEMORY | DDSCAPS_TEXTURE | DDSCAPS_MIPMAP)
#define CITADEL_TEXTURE_LOCK                (DDLOCK_WAIT | DDLOCK_WRITEONLY | DDLOCK_NOSYSLOCK)
#define CITADEL_TEXTURE_PIXEL_FORMAT        1
#define CITADEL_TEXTURE_PITCH               (CITADEL_TEXTURE_SIZE * 3)
#define CITADEL_TEXTURE_BYTES               (CITADEL_TEXTURE_SIZE * CITADEL_TEXTURE_PITCH)
#define SMOKY_STUFF_FRAME                   16
#define SMOKY_STUFF_BURST_SPEED             1.5f
#define SMOKY_STUFF_MIN_SPEED               0.3f
#define SMOKY_STUFF_BURST_LIFE              1.5f
#define SMOKY_STUFF_LIFE                    3.0f
#define SMOKY_STUFF_FADE_LIFE               0.7f
#define SMOKY_STUFF_BURST_COLOUR            0x68503d
#define SMOKY_STUFF_ALPHA                   100.0f
#define SMOKY_STUFF_COLOUR                  0x808080
#define SMOKY_STUFF_DEFAULT_COLOUR          0xffffffff
#define SMOKY_STUFF_SPIN                    5.0f
#define SMOKY_STUFF_FRAMES                  15.0f
#define GLOW_VILLAGER_COLOUR                0x80c18119
#define GLOW_VILLAGER_HALO_FRAME            32
#define GLOW_VILLAGER_HALO_COLOUR           0xffffff00
#define GLOW_VILLAGER_HALO_SCALE            16.0f
#define GLOW_VILLAGER_HALO_HEIGHT           2.5f
#define GLOW_VILLAGER_FRAME_PERIOD          500
#define GLOW_VILLAGER_FRAMES                15.0f
#define LH3D_TOOLS_PAGE_SIZE                256
#define LH3D_TOOLS_TILE_SIZE                32
#define LH3D_TOOLS_PAGE_TILES               (LH3D_TOOLS_PAGE_SIZE / LH3D_TOOLS_TILE_SIZE)
#define LH3D_TOOLS_RAW_EXTENSION_LENGTH     5
#define LH3D_TOOLS_PACK_TEXTURE_PATH        "%s\\PAK%x.tga"
#define FISH_MIN_SIZE                       0.8f
#define FISH_MAX_SIZE                       1.2f
#define FISH_SPRITE_FRAMES                  15.5f
#define FISH_FRAMES                         15.0f
#define FISH_SPREAD                         5.0f
#define FISH_DEPTH                          1.0f
#define FISH_MIN_SPEED                      0.5f
#define FISH_MAX_SPEED                      1.5f
#define FISH_TURN_VARIATION                 0.1f
#define FISH_TURN_SPEED                     (TWO_PI / 10.0f)
#define FISH_FEAR_SPEED                     4.0f
#define FISH_MAX_STEP                       0.1f
#define FISH_ANIMATION_SPEED                25.0f
#define FISH_FRAME_MASK                     0xf
#define FISH_FIRST_FRAME                    8
#define FISH_RUSH_COLLIDE_RADIUS            2.0f
#define FISH_RUSH_FEAR_RADIUS               8.0f
#define FISH_RUSH_FEAR_TIME                 2.0f
#define FISH_RUSH_FADE_DIST                 200.0f
#define FISH_RUSH_FADE_RANGE                100.0f
#define FISH_RUSH_DRAW_DIST                 300.0f
#define FISH_RUSH_TARGET_TIME               0.5f
#define FISH_RUSH_ESCAPE_DIST               2.0f
#define FISH_RUSH_SPLASH_GROWTH             2.0f
#define FISH_RUSH_SPLASH_FRAME              48
#define FISH_RUSH_SPLASH_COLOUR             0xffffffff
#define FISH_RUSH_NET_BOB                   0.5f
#define FISH_RUSH_NET_SHRINK_SPEED          2.0f
#define FISH_RUSH_NET_RADIUS                10.0f
#define FISH_RUSH_NET_SPEED                 2.0f
#define FISH_RUSH_NET_MESH_PATH             "Data\\MISC\\Fishplot.l3d"
#define SMOKY_STUFF_TYPE_BURST              1
#define ROOTS_PILE_LIFE                     15000
#define ROOTS_PILE_FADE_TIME                1000
#define ROOTS_PILE_SIZE                     0.3f
#define FALLING_ROOT_SIZE                   0.15f
#define FALLING_ROOT_GRAVITY                20.0f
#define FALLING_ROOT_LIFE                   20.0f
#define FALLING_ROOT_FADE_START             18.0f
#define FALLING_ROOT_FADE_TIME              2.0f
#define FALLING_ROOT_ALPHA_REFERENCE        10
#define INFLUENCE_CIRCLE_HIDDEN_COLOUR      RGBA_MAKE(0xff, 0xff, 0xff, 0)
#define INFLUENCE_CIRCLE_SEGMENT_LENGTH     20.0f
#define INFLUENCE_CIRCLE_MIN_SEGMENTS       8
#define INFLUENCE_CIRCLE_MAX_SEGMENTS       250
#define INFLUENCE_CIRCLE_ROW_VERTICES       3
#define INFLUENCE_CIRCLE_SEGMENT_INDICES    24
#define INFLUENCE_CIRCLE_U_SCALE            -0.0090090083f
#define INFLUENCE_CIRCLE_V_RADIUS           60.0f
#define INFLUENCE_CIRCLE_MAX_V              6
#define INFLUENCE_CIRCLE_MIDDLE_HEIGHT      20.0f
#define INFLUENCE_CIRCLE_TOP_HEIGHT         40.0f
#define INFLUENCE_CIRCLE_MIDDLE_V           0.2f
#define INFLUENCE_CIRCLE_TOP_V              0.4f
#define INFLUENCE_CIRCLE_LOW_HEIGHT         100.0f
#define INFLUENCE_CIRCLE_HIGH_HEIGHT        200.0f
#define INFLUENCE_CIRCLE_HIGH_ALPHA         120
#define INFLUENCE_CIRCLE_CITADEL_ALPHA      255
#define INFLUENCE_CIRCLE_ANIM_PERIOD        10000
#define INFLUENCE_CIRCLE_U_SPEED            10000.0f
#define INFLUENCE_CIRCLE_V_SPEED            5000.0f
#define TOUCH_MY_EDGE_LIFE                  2000
#define TOUCH_MY_EDGE_FADE_TIME             1000
#define TOUCH_MY_EDGE_RING_SPACING          2.0f
#define TOUCH_MY_EDGE_RING_FRAME            63
#define TOUCH_MY_EDGE_GROWTH                10.0f
#define TOUCH_MY_EDGE_MAX_SIZE              14.0f
#define TOUCH_MY_EDGE_PRECISION             1.0f
#define EUREKA_FRAME                        32
#define EUREKA_LIFE                         6000.0f
#define EUREKA_FADE_START                   2500.0f
#define EUREKA_FADE_TIME                    3500.0f
#define EUREKA_RISE_SPEED                   0.003f
#define EUREKA_TEXT_HEIGHT                  1.5f
#define EUREKA_TEXT_OFFSET                  7.5f
#define EUREKA_TEXT_SIZE                    15.0f
#define EUREKA_TEXT_DEPTH                   4096.0f
#define EUREKA_BULB_HEIGHT                  2.6f
#define EUREKA_BULB_SCALE                   3.0f
#define EUREKA_BLINKS                       6.0f
#define CHEVEAUX_DE_FEU_RUN_UP              4000.0f
#define CHEVEAUX_DE_FEU_STOP_SHORT          10.0f
#define CHEVEAUX_DE_FEU_SPEED               450.0f
#define CHEVEAUX_DE_FEU_SPACING             6.0f
#define CHEVEAUX_DE_FEU_LAST_FLAME          5
#define CHEVEAUX_DE_FEU_FLAME_FRAME         48
#define CHEVEAUX_DE_FEU_STREAK_FRAME        49
#define CHEVEAUX_DE_FEU_SMOKE_FRAME         50
#define CHEVEAUX_DE_FEU_SIZE_RANGE          15
#define CHEVEAUX_DE_FEU_MIN_SIZE            3.0f
#define CHEVEAUX_DE_FEU_SMOKE_SCALE         2.0f
#define CHEVEAUX_DE_FEU_FLAME_JITTER        2.0f
#define CHEVEAUX_DE_FEU_GLOW                (CHEVEAUX_DE_FEU_SPRITES - 2)
#define CHEVEAUX_DE_FEU_GLOW_ALPHA          0x28
#define CHEVEAUX_DE_FEU_GLOW_SIZE           80.0f
#define CHEVEAUX_DE_FEU_STREAK              (CHEVEAUX_DE_FEU_SPRITES - 1)
#define CHEVEAUX_DE_FEU_STREAK_ALPHA        0x0e
#define CHEVEAUX_DE_FEU_STREAK_SIZE         350.0f
#define CHEVEAUX_DE_FEU_STREAK_ASPECT       0.05f
#define CHEVEAUX_DE_FEU_STREAK_SPIN_TIME    5000.0f
#define CHEVEAUX_DE_FEU_STREAK_SPIN         0.25f
#define CHEVEAUX_DE_FEU_NO_Z_TEST_TIME      8237
#define CHEVEAUX_DE_FEU_CAMERA_DISTANCE     150.0f
#define CHEVEAUX_DE_FEU_CAMERA_HEIGHT       30.0f
#define EVIL_OR_ANGEL_VISAGE                1
#define EVIL_OR_ANGEL_ANGEL_CHANCE          50.0f
#define EVIL_OR_ANGEL_END_MARGIN            110
#define EVIL_OR_ANGEL_FADE_TIME             500
#define EVIL_OR_ANGEL_ALPHA                 105
#define DANS_LES_NUAGES_MAX_TIME            500
#define DANS_LES_NUAGES_DISTANCE            1.0f
#define DANS_LES_NUAGES_SIZE                10.0f
#define DANS_LES_NUAGES_FRAMES              16
#define DANS_LES_NUAGES_FRAME_TIME          100.0f
#define LH3D_TOOLS_VIEWER_SIZE              400
#define LH3D_TOOLS_VIEWER_DEPTH             16
#define DRAW_AND_CLIP_EPSILON               0.00001f
#define SUPER_VILLAGER_LOD                  1
#define SUPER_VILLAGER_TURN_SPEED           (1.25f * PI_F)
#define SUPER_VILLAGER_BLEND_TIME           300
#define SUPER_VILLAGER_UNSET_HEADING        123456.0f
#define SUPER_VILLAGER_SWIM_ANIM            "M_P_Swim2"
#define NEW_COLLIDE_MIN_SIZE                1.0f
#define NEW_COLLIDE_MAX_RATIO               1.4f
#define HOW_MANY_PEOPLE_TIME                8000
#define HOW_MANY_PEOPLE_FADE_OUT            7000
#define HOW_MANY_PEOPLE_FADE_TIME           1000
#define HOW_MANY_PEOPLE_ALL                 -1
#define HOW_MANY_PEOPLE_FRAME               57
#define HOW_MANY_PEOPLE_ALPHA_REFERENCE     5
#define HOW_MANY_PEOPLE_SIZE                0.9f
#define HOW_MANY_PEOPLE_SPACING             1.3f
#define HOW_MANY_PEOPLE_COLOUR_IN           0xfff8d235
#define HOW_MANY_PEOPLE_COLOUR_OUT          0xff5c822f
#define HOW_MANY_PEOPLE_COLOUR_ALL          0xff4995a9
#define BACKGROUND_BOX_FINISH_PRIORITY      10000
#define BACKGROUND_BOX_UV                   0.125f
#define LH3D_DIVERS_WEATHER_TEXTURE_PATH    "Data\\Textures\\Weather.raw"
#define LH3D_DIVERS_SUN_TEXTURE_PATH        "Data\\Textures\\Sun.raw"
#define LH3D_WIDE_SCREEN_ASPECT             (9.0f / 16.0f)
#define LH3D_JUST_FOOT_PRINT_TO_BLOCK       (1.0f / 160.0f)
#define LH3D_WET_FEET_CORNER                0.3f
#define LH3D_WET_FEET_SPRITE_SIZE           0.125f
#define LH3D_WET_FEET_HEIGHT                0.15f
#define LH3D_WET_FEET_FADE_PERIOD           200
#define LH3D_WET_FEET_FADE_SPEED            25.0f
#define LH3D_WET_FEET_FADE_TIME             1000.0f
#define LH3D_WET_FEET_ALPHA                 0x80
#define LH3D_WET_FEET_APRIL_FOOL_TYPE       17
#define LH3D_WET_FEET_APRIL_FOOL_DAY        1
#define LH3D_WET_FEET_APRIL_FOOL_MONTH      3
#define LH3D_FEET_SHADOW_HUMAN_QUADS        2
#define LH3D_FEET_SHADOW_TRIANGLES_PER_QUAD 2
#define LH3D_FEET_SHADOW_INDICES_PER_QUAD   6
#define LH3D_IN_BUILD_LAST_EDGE_INDEX       1000
#define LH3D_LEVEL_OF_DETAIL_REGISTRY_DEFAULT   5000
#define LH3D_LEVEL_OF_DETAIL_REGISTRY_UNITS     10000.0f
#define LH3D_LEVEL_OF_DETAIL_WATER_TILING_UNITS 100.0f
#define LH3D_LEVEL_OF_DETAIL_SETUP_KEY          "Software\\Lionhead Studios Ltd\\Black & White\\BWSetup"
#define LH3D_MILLISECONDS_PER_SECOND            1000.0f

BackgroundBox BackgroundBox::g_list_boxes[BACKGROUND_BOX_MAX];

Vertex3D BackgroundBox::g_list_vertex[BACKGROUND_BOX_VERTICES] = {
	{0.0f, 0.0f, 0.0f, 1.0f, 0, 0, {0.0f, 0.0f}},
	{0.0f, 0.0f, 0.0f, 1.0f, 0, 0, {0.0f, 0.0f}},
	{0.0f, 0.0f, 0.0f, 1.0f, 0, 0, {0.0f, 0.0f}},
	{0.0f, 0.0f, 0.0f, 1.0f, 0, 0, {0.0f, 0.0f}},
};
uint16_t BackgroundBox::g_index[BACKGROUND_BOX_INDICES] = {0, 1, 3, 1, 2, 3};
float    DEFAULT_TRANS_TO_ADD = 0.2f;
float    TRANS_TO_ADD = DEFAULT_TRANS_TO_ADD;

long          g_bulb_index = 0;
int           BackgroundBox::g_count = 0;
float         LH3DWideScreen::g_fvalue = 0.0f;
LH3DTexture*  g_weather_texture = NULL;
LH3DTexture*  g_sun_texture = NULL;
LH3DMaterial* BackgroundBox::g_material = NULL;
bool32_t      g_b_end_sequence = false;
float         g_b_end_sequence_dark = 0.0f;

bool32_t BackgroundBox::AddBox(LHRegion* region, LH3DColor* color)
{
	if (g_count >= BACKGROUND_BOX_MAX)
	{
		return false;
	}
	g_list_boxes[g_count].Region = *region;
	g_list_boxes[g_count].Color = *color;
	g_count++;
	return true;
}

void BackgroundBox::DrawAll()
{
	if (g_count == 0)
	{
		return;
	}
	LH3DRender::SetMaterial(g_material, 0);
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, false);
	for (int boxIndex = 0; boxIndex < g_count; boxIndex++)
	{
		BackgroundBox* box = &g_list_boxes[boxIndex];
		g_list_vertex[0].x = (float)box->Region.start.X();
		g_list_vertex[0].y = (float)box->Region.start.Y();
		g_list_vertex[1].x = (float)box->Region.end.X();
		g_list_vertex[1].y = (float)box->Region.start.Y();
		g_list_vertex[2].x = (float)box->Region.end.X();
		g_list_vertex[2].y = (float)box->Region.end.Y();
		g_list_vertex[3].x = (float)box->Region.start.X();
		g_list_vertex[3].y = (float)box->Region.end.Y();
		g_list_vertex[0].color = g_list_vertex[1].color = g_list_vertex[2].color = g_list_vertex[3].color =
			box->Color.GetColor();
		DrawAndClip2D(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, g_list_vertex, BACKGROUND_BOX_VERTICES, g_index,
		              BACKGROUND_BOX_INDICES);
	}
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, true);
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
	g_count = 0;
}

void BackgroundBox::Draw(LHRegion* region, LH3DColor* color, bool32_t keep_z)
{
	LH3DColor drawColor = *color;
	LH3DRender::SetMaterial(g_material, 0);
	if (keep_z)
	{
		drawColor.a = 0;
	}
	else
	{
		LH3DRender::SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, false);
	}
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
	g_list_vertex[0].x = (float)region->start.X();
	g_list_vertex[0].y = (float)region->start.Y();
	g_list_vertex[1].x = (float)region->end.X();
	g_list_vertex[1].y = (float)region->start.Y();
	g_list_vertex[2].x = (float)region->end.X();
	g_list_vertex[2].y = (float)region->end.Y();
	g_list_vertex[3].x = (float)region->start.X();
	g_list_vertex[3].y = (float)region->end.Y();
	g_list_vertex[0].color = g_list_vertex[1].color = g_list_vertex[2].color = g_list_vertex[3].color =
		drawColor.GetColor();
	DrawAndClip2D(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, g_list_vertex, BACKGROUND_BOX_VERTICES, g_index,
	              BACKGROUND_BOX_INDICES);
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
	if (!keep_z)
	{
		LH3DRender::SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, true);
	}
}

bool32_t BackgroundBox::Open()
{
	if (g_material == NULL)
	{
		g_material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_SMOOTH_ALPHA, NULL);
	}
	g_list_vertex[0].uv.Set(0.0f, 0.0f);
	g_list_vertex[1].uv.Set(BACKGROUND_BOX_UV, 0.0f);
	g_list_vertex[2].uv.Set(BACKGROUND_BOX_UV, BACKGROUND_BOX_UV);
	g_list_vertex[3].uv.Set(0.0f, BACKGROUND_BOX_UV);
	LH3DRender::RegisterFinishFrameCallback(BACKGROUND_BOX_FINISH_PRIORITY, true, drawallcb, NULL);
	return true;
}

void __stdcall BackgroundBox::drawallcb(void* data)
{
	DrawAll();
}

bool32_t BackgroundBox::Close()
{
	LH3DRender::RemoveFinishFrameCallback(drawallcb, NULL);
	if (g_material != NULL)
	{
		delete g_material;
		g_material = NULL;
	}
	return true;
}

bool32_t LH3DDivers::Open()
{
	BackgroundBox::Open();
	g_weather_texture = LH3DTexture::Create(LH3D_DIVERS_WEATHER_TEXTURE_PATH,
	                                        LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	TextureFormat format(LH3D_TEXTURE_FORMAT_555);
	g_sun_texture = LH3DTexture::Create(LH3D_DIVERS_SUN_TEXTURE_PATH, LH3D_TEXTURE_TYPE_FILE, 0, &format);
	return true;
}

bool32_t LH3DDivers::Close()
{
	BackgroundBox::Close();
	return true;
}

void LH3DWideScreen::GetBottomRegion(LHRegion* region)
{
	int height = GetHeight();
	int width = LH3DTech::g_info_transform.resolution.x + 1;
	int top = LH3DTech::g_info_transform.resolution.y - height;
	region->start.Set(0, top);
	region->end.Set(width - 1, top + height);
}

int LH3DWideScreen::GetHeight()
{
	return (int)(((float)LH3DTech::g_info_transform.resolution.y -
	              (float)LH3DTech::g_info_transform.resolution.x * LH3D_WIDE_SCREEN_ASPECT) *
	             g_fvalue) /
	       2;
}

void LH3DWideScreen::GetPercentage(LHCoord& coord, float* x, float* y)
{
	float height = GetHeight();
	*x = (float)coord.x / LH3DTech::g_info_transform.resolution.x;
	*y = (coord.y - height) / (LH3DTech::g_info_transform.resolution.y - height * 2);
}

void LH3DWideScreen::GetScreenPos(float x, float y, LHCoord* coord)
{
	float height = GetHeight();
	coord->Set((int)(LH3DTech::g_info_transform.resolution.x * x + 0.5f),
	           (int)((LH3DTech::g_info_transform.resolution.y - height * 2) * y + height + 0.5f));
}

void LH3DJustFootPrint::SetOpacity(float opacity)
{
	CLAMP(opacity, 0.0f, 1.0f);
	Opacity = (int)(opacity * LH3D_JUST_FOOT_PRINT_OPAQUE);
}

LH3DJustFootPrint* LH3DJustFootPrint::g_first = NULL;

LH3DCitadelLevelOfDetail LH3DLevelOfDetail::g_citadellod = {false, true, true, true, true, {0, 0, 0}};
long                     LH3DLevelOfDetail::g_max_detail_idx = LH3D_DETAIL_CUSTOM;
long                     LH3DLevelOfDetail::g_detail_idx = LH3D_DETAIL_DEFAULT;
bool32_t                 LH3DLevelOfDetail::g_b_draw_clouds = true;
bool32_t                 LH3DLevelOfDetail::g_b_draw_clouds_shadow = true;
bool32_t                 LH3DLevelOfDetail::g_b_use_small_bump = true;
bool32_t                 LH3DLevelOfDetail::g_b_use_weather_system = true;
bool32_t                 LH3DLevelOfDetail::g_b_use_day_and_night = true;
bool32_t                 LH3DLevelOfDetail::g_b_use_creature_foot_print = true;
bool32_t                 LH3DLevelOfDetail::g_b_use_repulse_by_hand = true;
bool32_t                 LH3DLevelOfDetail::g_b_draw_dynamic_shadow = true;
bool32_t                 LH3DLevelOfDetail::g_b_draw_reflection = true;
bool32_t                 LH3DLevelOfDetail::g_b_use_liquid_particle = true;
bool32_t                 LH3DLevelOfDetail::g_b_use_hair = true;
bool32_t                 LH3DLevelOfDetail::g_b_poo = true;
bool32_t                 LH3DLevelOfDetail::g_b_objects_cast_shadow = true;
bool32_t                 LH3DLevelOfDetail::g_b_dynamic_lighting_on_objects = true;
float                    LH3DLevelOfDetail::g_water_tilling = 1.0f;
long                     LH3DLevelOfDetail::g_num_rainsplash = 0;
float                    LH3DLevelOfDetail::g_colour_boost = 0.0f;

static inline bool operator==(const LHMatrix& a, const LHMatrix& b)
{
	return a.GetVectorX().x == b.GetVectorX().x && a.GetVectorX().y == b.GetVectorX().y &&
	       a.GetVectorX().z == b.GetVectorX().z && a.GetVectorY().x == b.GetVectorY().x &&
	       a.GetVectorY().y == b.GetVectorY().y && a.GetVectorY().z == b.GetVectorY().z &&
	       a.GetVectorZ().x == b.GetVectorZ().x && a.GetVectorZ().y == b.GetVectorZ().y &&
	       a.GetVectorZ().z == b.GetVectorZ().z && a.GetPos().x == b.GetPos().x && a.GetPos().y == b.GetPos().y &&
	       a.GetPos().z == b.GetPos().z;
}

static LandBlock* GetLandBlock(long block_x, long block_z)
{
	int index = LH3DIsland::GetIndex(block_x, block_z);
	return index != 0 ? LH3DIsland::g_ptr_blocks[index] : NULL;
}

LH3DJustFootPrint* LH3DJustFootPrint::Create(LH3DObject* object)
{
	for (LH3DJustFootPrint* print = g_first; print != NULL; print = print->Next)
	{
		if (print->Mesh == object->GetMesh() && print->Matrix == object->matrix)
		{
			return NULL;
		}
	}
	LH3DJustFootPrint* footprintInstance = (LH3DJustFootPrint*)LH3DMem::AllocClear(sizeof(LH3DJustFootPrint));
	footprintInstance->Mesh = object->GetMesh();
	footprintInstance->Next = g_first;
	footprintInstance->Matrix = object->matrix;
	footprintInstance->UseAlpha = false;
	footprintInstance->Opacity = LH3D_JUST_FOOT_PRINT_OPAQUE;
	const LH3DMeshFootprintData* footprintData =
		reinterpret_cast<const LH3DMeshFootprintData*>(footprintInstance->Mesh->GetFootprintData());
	if (footprintData != NULL && footprintData->Count != 0)
	{
		const LH3DMeshFootprint*         meshFootprint = footprintData->First;
		const LH3DMeshFootprintTriangle* triangles =
			reinterpret_cast<const LH3DMeshFootprintTriangle*>(meshFootprint + 1);
		bool32_t needsBoundsInitialization = true;
		for (int triangleIndex = 0; triangleIndex < meshFootprint->NumTriangles; triangleIndex++)
		{
			LHPoint worldPoint(triangles[triangleIndex].Points[0].x, 0.0f, triangles[triangleIndex].Points[0].y);
			object->matrix.TransformPoint(worldPoint);
			if (needsBoundsInitialization)
			{
				needsBoundsInitialization = false;
				footprintInstance->Min.Set(worldPoint.x, worldPoint.z);
				footprintInstance->Max.Set(worldPoint.x, worldPoint.z);
			}
			else
			{
				if (footprintInstance->Min.x > worldPoint.x)
				{
					footprintInstance->Min.x = worldPoint.x;
				}
				if (footprintInstance->Max.x < worldPoint.x)
				{
					footprintInstance->Max.x = worldPoint.x;
				}
				if (footprintInstance->Min.y > worldPoint.z)
				{
					footprintInstance->Min.y = worldPoint.z;
				}
				if (footprintInstance->Max.y < worldPoint.z)
				{
					footprintInstance->Max.y = worldPoint.z;
				}
			}
			worldPoint.Set(triangles[triangleIndex].Points[1].x, 0.0f, triangles[triangleIndex].Points[1].y);
			object->matrix.TransformPoint(worldPoint);
			if (footprintInstance->Min.x > worldPoint.x)
			{
				footprintInstance->Min.x = worldPoint.x;
			}
			if (footprintInstance->Max.x < worldPoint.x)
			{
				footprintInstance->Max.x = worldPoint.x;
			}
			if (footprintInstance->Min.y > worldPoint.z)
			{
				footprintInstance->Min.y = worldPoint.z;
			}
			if (footprintInstance->Max.y < worldPoint.z)
			{
				footprintInstance->Max.y = worldPoint.z;
			}
			worldPoint.Set(triangles[triangleIndex].Points[2].x, 0.0f, triangles[triangleIndex].Points[2].y);
			object->matrix.TransformPoint(worldPoint);
			if (footprintInstance->Min.x > worldPoint.x)
			{
				footprintInstance->Min.x = worldPoint.x;
			}
			if (footprintInstance->Max.x < worldPoint.x)
			{
				footprintInstance->Max.x = worldPoint.x;
			}
			if (footprintInstance->Min.y > worldPoint.z)
			{
				footprintInstance->Min.y = worldPoint.z;
			}
			if (footprintInstance->Max.y < worldPoint.z)
			{
				footprintInstance->Max.y = worldPoint.z;
			}
		}
	}
	g_first = footprintInstance;
	int maxBlockX = (int)(footprintInstance->Max.x * LH3D_JUST_FOOT_PRINT_TO_BLOCK);
	int minBlockZ = (int)(footprintInstance->Min.y * LH3D_JUST_FOOT_PRINT_TO_BLOCK);
	int maxBlockZ = (int)(footprintInstance->Max.y * LH3D_JUST_FOOT_PRINT_TO_BLOCK);
	for (int blockX = (int)(footprintInstance->Min.x * LH3D_JUST_FOOT_PRINT_TO_BLOCK); blockX <= maxBlockX; blockX++)
	{
		for (int blockZ = minBlockZ; blockZ <= maxBlockZ; blockZ++)
		{
			LandBlock* block = GetLandBlock(blockX, blockZ);
			if (block != NULL)
			{
				block->SetNeedUpdate();
			}
		}
	}
	return footprintInstance;
}

void LH3DJustFootPrint::ReleaseAll()
{
	while (g_first != NULL)
	{
		g_first->Release();
	}
}

void LH3DJustFootPrint::Release()
{
	LH3DJustFootPrint* previous = NULL;
	for (LH3DJustFootPrint* print = g_first; print != NULL; print = print->Next)
	{
		if (print == this)
		{
			if (previous != NULL)
			{
				previous->Next = Next;
			}
			else
			{
				g_first = Next;
			}
			LH3DMem::Free(this);
			return;
		}
		previous = print;
	}
}

void LH3DJustFootPrint::DrawDebug()
{
	LH3DColor red(0xff, 0, 0, 0xff);
	LH3DColor green(0, 0xff, 0, 0xff);
	LHPoint   from(Min.x, 0.0f, Min.y);
	LHPoint   to(Max.x, 0.0f, Min.y);
	from.y = LH3DIsland::GetAltitude(from);
	to.y = LH3DIsland::GetAltitude(to);
	LH3DLine::AddLine(from, to, &red, NULL);
	from.Set(Max.x, 0.0f, Min.y);
	to.Set(Max.x, 0.0f, Max.y);
	from.y = LH3DIsland::GetAltitude(from);
	to.y = LH3DIsland::GetAltitude(to);
	LH3DLine::AddLine(from, to, &red, NULL);
	from.Set(Max.x, 0.0f, Max.y);
	to.Set(Min.x, 0.0f, Max.y);
	from.y = LH3DIsland::GetAltitude(from);
	to.y = LH3DIsland::GetAltitude(to);
	LH3DLine::AddLine(from, to, &red, NULL);
	from.Set(Min.x, 0.0f, Max.y);
	to.Set(Min.x, 0.0f, Min.y);
	from.y = LH3DIsland::GetAltitude(from);
	to.y = LH3DIsland::GetAltitude(to);
	LH3DLine::AddLine(from, to, &red, NULL);
	LH3DMeshFootprintData* footprintData = (LH3DMeshFootprintData*)Mesh->GetFootprintData();
	if (footprintData == NULL || footprintData->Count == 0)
	{
		return;
	}
	LH3DMeshFootprint*         footprint = footprintData->First;
	LH3DMeshFootprintTriangle* triangles = (LH3DMeshFootprintTriangle*)(footprint + 1);
	for (int triangleIndex = 0; triangleIndex < footprint->NumTriangles; triangleIndex++)
	{
		LH3DMeshFootprintTriangle* triangle = &triangles[triangleIndex];
		LHPoint                    a(triangle->Points[0].x, 0.0f, triangle->Points[0].y);
		Matrix.TransformPoint(a);
		LHPoint b(triangle->Points[1].x, 0.0f, triangle->Points[1].y);
		Matrix.TransformPoint(b);
		LHPoint c(triangle->Points[2].x, 0.0f, triangle->Points[2].y);
		Matrix.TransformPoint(c);
		LH3DLine::AddLine(a, b, &green, NULL);
		LH3DLine::AddLine(b, c, &green, NULL);
		LH3DLine::AddLine(c, a, &green, NULL);
	}
}

void LH3DJustFootPrint::DrawDebugAll()
{
	for (LH3DJustFootPrint* print = g_first; print != NULL; print = print->Next)
	{
		print->DrawDebug();
	}
}

bool32_t IsObjectOnScreen(LH3DObject* object)
{
	if (object->GetMesh() != NULL)
	{
		return object->GetMesh()->GetBoundingBox().CheckRegionOnScreen(object);
	}
	return false;
}

bool32_t IsPointOnScreen(LHPoint* point)
{
	float clipW = LH3DTech::g_world_to_clipping.m[2] * point->x + LH3DTech::g_world_to_clipping.m[5] * point->y +
	              LH3DTech::g_world_to_clipping.m[8] * point->z + LH3DTech::g_world_to_clipping.m[11];
	if (clipW < LH3DTech::g_info_transform.NearClip)
	{
		return false;
	}
	float inverseClipW = 1.0f / clipW;
	int   screenX =
		(int)(((LH3DTech::g_world_to_clipping.m[0] * point->x + LH3DTech::g_world_to_clipping.m[3] * point->y +
	            LH3DTech::g_world_to_clipping.m[6] * point->z + LH3DTech::g_world_to_clipping.m[9]) *
	               inverseClipW +
	           1.0f) *
	          LH3DTech::g_info_transform.HalfRes.x);
	int screenY =
		(int)((1.0f - (LH3DTech::g_world_to_clipping.m[1] * point->x + LH3DTech::g_world_to_clipping.m[4] * point->y +
	                   LH3DTech::g_world_to_clipping.m[7] * point->z + LH3DTech::g_world_to_clipping.m[10]) *
	                      inverseClipW) *
	          LH3DTech::g_info_transform.HalfRes.y);
	if (screenX < 0 || screenY < 0 || screenX >= LH3DTech::g_info_transform.resolution.x ||
	    screenY >= LH3DTech::g_info_transform.resolution.y)
	{
		return false;
	}
	return true;
}

LHPoint*   LH3DWetFeet::g_vertex_list = NULL;
long       LH3DWetFeet::g_feet_count = 0;
LH3DColor* LH3DWetFeet::g_list_color = NULL;
float*     LH3DWetFeet::g_list_uv = NULL;
long*      LH3DWetFeet::g_list_index = NULL;
// BW1W120 00eb9988 BW1M119 011c27e0 (LHCombined Release)
int g_wet_feet_time = 0;

// BW1W120 00c38230 BW1M119 011ce89c (LHCombined Release)
static LH3DWetFeetSprite g_wet_feet_sprites[] = {
	{0, 0.0f, 0.0f, 2.0f},   //
	{2, 0.25f, 0.0f, 1.0f},  //
	{4, 0.5f, 0.0f, 1.0f},   //
	{4, 0.5f, 0.0f, 1.0f},   //
	{4, 0.5f, 0.0f, 1.0f},   //
	{4, 0.5f, 0.0f, 1.0f},   //
	{3, 0.375f, 0.0f, 1.0f}, //
	{5, 0.625f, 0.0f, 1.0f}, //
	{6, 0.75f, 0.0f, 1.0f},  //
	{1, 0.125f, 0.0f, 1.0f}, //
	{1, 0.125f, 0.0f, 1.0f}, //
	{2, 0.25f, 0.0f, 1.0f},  //
	{0, 0.0f, 0.0f, 1.0f},   //
	{0, 0.0f, 0.0f, 1.0f},   //
	{0, 0.0f, 0.0f, 1.0f},   //
	{2, 0.25f, 0.0f, 1.0f},  //
	{0, 0.0f, 0.0f, 1.0f},   //
	{7, 0.875f, 0.0f, 1.0f}, //
#if defined(VERSION_BW1WCI)
	{4, 0.5f, 0.0f, 1.0f},   {0, 0.875f, 0.0f, 1.0f},
#endif
};
// BW1W120 00c38350 BW1M119 011ce9bc (LHCombined Release)
static float g_wet_feet_uv[2][LH3D_WET_FEET_VERTICES_PER_FOOT][2] = {
	{{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}},
	{{0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f}},
};

void LH3DWetFeet::Open()
{
	g_feet_count = 0;
}

void LH3DWetFeet::Close()
{
	if (g_vertex_list != NULL)
	{
		LH3DMem::Free(g_vertex_list);
		g_vertex_list = NULL;
	}
	if (g_list_index != NULL)
	{
		LH3DMem::Free(g_list_index);
		g_list_index = NULL;
	}
	if (g_list_color != NULL)
	{
		LH3DMem::Free(g_list_color);
		g_list_color = NULL;
	}
	if (g_list_uv != NULL)
	{
		LH3DMem::Free(g_list_uv);
		g_list_uv = NULL;
	}
	g_feet_count = 0;
}

long LH3DWetFeet::GetSpriteOffsetFromCreatureType(unsigned long creature_type)
{
	if (creature_type >= ARRAY_SIZE(g_wet_feet_sprites))
	{
		creature_type = 0;
	}
	return g_wet_feet_sprites[creature_type].Offset;
}

void LH3DWetFeet::Add(LHPoint* pos, float heading, float size, long creature_type, int left)
{
	if (!LH3DLevelOfDetail::g_b_use_creature_foot_print)
	{
		return;
	}
	// BW1W120 00eaa390 BW1M119 011f2450 (LHCombined Release)
	static LHPoint corners[LH3D_WET_FEET_VERTICES_PER_FOOT] = {
		LHPoint(-LH3D_WET_FEET_CORNER, 0.0f, LH3D_WET_FEET_CORNER),
		LHPoint(LH3D_WET_FEET_CORNER, 0.0f, LH3D_WET_FEET_CORNER),
		LHPoint(LH3D_WET_FEET_CORNER, 0.0f, -LH3D_WET_FEET_CORNER),
		LHPoint(-LH3D_WET_FEET_CORNER, 0.0f, -LH3D_WET_FEET_CORNER),
	};
	bool32_t aprilFool = false;
#if !defined(VERSION_BW1WCI)
	// BW1W120 00c38390 BW1M119 011c27e8 (LHCombined Release)
	static bool32_t s_first = true;
	s_first = false;
	{
		time_t now;
		time(&now);
		tm* date = localtime(&now);
		if (date->tm_mday == LH3D_WET_FEET_APRIL_FOOL_DAY && date->tm_mon == LH3D_WET_FEET_APRIL_FOOL_MONTH)
		{
			aprilFool = true;
		}
	}
#endif
	size = size * g_wet_feet_sprites[creature_type].Scale;
	long spriteType = creature_type;
	if (aprilFool)
	{
		spriteType = LH3D_WET_FEET_APRIL_FOOL_TYPE;
	}
	else if (spriteType > static_cast<long>(ARRAY_SIZE(g_wet_feet_sprites)))
	{
		spriteType = 0;
	}
	if (g_feet_count == LH3D_WET_FEET_MAX)
	{
		return;
	}
	if (g_vertex_list == NULL)
	{
		g_vertex_list =
			(LHPoint*)LH3DMem::AllocClear(LH3D_WET_FEET_MAX * LH3D_WET_FEET_VERTICES_PER_FOOT * sizeof(LHPoint));
		g_list_color =
			(LH3DColor*)LH3DMem::AllocClear(LH3D_WET_FEET_MAX * LH3D_WET_FEET_VERTICES_PER_FOOT * sizeof(LH3DColor));
		g_list_uv =
			(float*)LH3DMem::AllocClear(LH3D_WET_FEET_MAX * LH3D_WET_FEET_VERTICES_PER_FOOT * 2 * sizeof(float));
		g_list_index = (long*)LH3DMem::AllocClear(LH3D_WET_FEET_MAX * LH3D_WET_FEET_INDICES_PER_FOOT * sizeof(long));
		for (long index = 0, baseVertex = 0; index < LH3D_WET_FEET_MAX * LH3D_WET_FEET_INDICES_PER_FOOT;
		     index += LH3D_WET_FEET_INDICES_PER_FOOT, baseVertex += LH3D_WET_FEET_VERTICES_PER_FOOT)
		{
			g_list_index[index] = baseVertex;
			g_list_index[index + 1] = baseVertex + 1;
			g_list_index[index + 2] = baseVertex + 3;
			g_list_index[index + 3] = baseVertex + 1;
			g_list_index[index + 4] = baseVertex + 2;
			g_list_index[index + 5] = baseVertex + 3;
		}
	}
	LHMatrix matrix;
	LHPoint& translation = matrix.GetPos();
	matrix.SetRotationY(heading);
	translation.z = -pos->z;
	translation.y = -pos->y;
	translation.x = -pos->x;
	matrix.TransformVector(translation);
	translation += *pos;
	long vertex = g_feet_count * LH3D_WET_FEET_VERTICES_PER_FOOT;
	for (int corner = 0; corner < LH3D_WET_FEET_VERTICES_PER_FOOT; corner++, vertex++)
	{
		g_vertex_list[vertex] = LHPoint(pos);
		g_vertex_list[vertex] += corners[corner] * size;
		matrix.TransformPoint(g_vertex_list[vertex]);
		g_vertex_list[vertex].y = LH3DIsland::GetAltitude(g_vertex_list[vertex]) + LH3D_WET_FEET_HEIGHT;
		g_list_color[vertex] = LH3DColor(0, 0, 0, LH3D_WET_FEET_ALPHA);
		g_list_uv[vertex * 2] =
			g_wet_feet_uv[left][corner][0] * LH3D_WET_FEET_SPRITE_SIZE + g_wet_feet_sprites[spriteType].U;
		g_list_uv[vertex * 2 + 1] =
			g_wet_feet_uv[left][corner][1] * LH3D_WET_FEET_SPRITE_SIZE + g_wet_feet_sprites[spriteType].V;
	}
	g_feet_count++;
}

static inline void ShiftWetFeetSlots(int footIndex)
{
	for (int copyFoot = footIndex; copyFoot < LH3DWetFeet::g_feet_count - 1; copyFoot++)
	{
		for (int corner = 0; corner < LH3D_WET_FEET_VERTICES_PER_FOOT; corner++)
		{
			int destinationVertex = copyFoot * LH3D_WET_FEET_VERTICES_PER_FOOT + corner;
			int sourceVertex = destinationVertex + LH3D_WET_FEET_VERTICES_PER_FOOT;
			LH3DWetFeet::g_vertex_list[destinationVertex] = LH3DWetFeet::g_vertex_list[sourceVertex];
			LH3DWetFeet::g_list_color[destinationVertex] = LH3DWetFeet::g_list_color[sourceVertex];
			LH3DWetFeet::g_list_uv[destinationVertex * 2] = LH3DWetFeet::g_list_uv[sourceVertex * 2];
			LH3DWetFeet::g_list_uv[destinationVertex * 2 + 1] = LH3DWetFeet::g_list_uv[sourceVertex * 2 + 1];
		}
	}
}

void LH3DWetFeet::Draw()
{
	if (g_feet_count == 0)
	{
		return;
	}
	LH3DTech::Draw3DWorldTriangle(g_feet_count * LH3D_WET_FEET_VERTICES_PER_FOOT, g_vertex_list, g_list_color,
	                              g_list_uv, g_feet_count * 2, g_list_index, g_mat_misc0, false);
	g_wet_feet_time += LH3DTech::g_game_time_inc;
	if (g_wet_feet_time < LH3D_WET_FEET_FADE_PERIOD)
	{
		return;
	}
	float fade = g_wet_feet_time * LH3D_WET_FEET_FADE_SPEED / LH3D_WET_FEET_FADE_TIME;
	g_wet_feet_time = 0;
	int        expiredFeet = 0;
	LH3DColor* color = g_list_color;
	for (int fadeFoot = 0; fadeFoot < g_feet_count; fadeFoot++, color += LH3D_WET_FEET_VERTICES_PER_FOOT)
	{
		float alpha = color[0].a - fade;
		if (alpha <= 0.0f)
		{
			expiredFeet++;
			alpha = 0.0f;
		}
		color[0].a = color[1].a = color[2].a = color[3].a = (uint8_t)alpha;
	}
	int footIndex = 0;
	while (expiredFeet != 0)
	{
		if (g_list_color[footIndex].a == 0)
		{
			if (footIndex != g_feet_count - 1)
			{
				ShiftWetFeetSlots(footIndex);
			}
			g_feet_count--;
			expiredFeet--;
		}
		else
		{
			footIndex++;
		}
	}
}

LHPoint   LH3DFeetShadow::g_vertex_list[LH3D_FEET_SHADOW_VERTICES];
LH3DColor LH3DFeetShadow::g_list_color[LH3D_FEET_SHADOW_VERTICES];
float     LH3DFeetShadow::g_list_uv[LH3D_FEET_SHADOW_VERTICES * 2];
long      LH3DFeetShadow::g_list_index[LH3D_FEET_SHADOW_INDICES];
// BW1W120 00eaa1a0 BW1M119 011f225c (LHCombined Release)
LHPoint       g_feet_shadow_light;
LHPoint       g_left(-1.0f, 0.0f, 1.0f);
LHPoint       g_right(1.0f, 0.0f, -1.0f);
LH3DMaterial* LH3DFeetShadow::g_material_shadow_feet = NULL;
LH3DTexture*  LH3DFeetShadow::g_texture_shadow_feet = NULL;

static inline void InitialiseFeetShadowQuads(const float (*uv)[2])
{
	for (int quad = 0; quad < LH3D_FEET_SHADOW_QUADS; quad++)
	{
		int first = quad * 4;
		for (int corner = 0; corner < 4; corner++)
		{
			int vertex = first + corner;
			LH3DFeetShadow::g_vertex_list[vertex].SetNull();
			if (corner > LH3D_FEET_SHADOW_SOLID_CORNERS - 1)
			{
				LH3DFeetShadow::g_list_color[vertex] = LH3DColor(0);
			}
			else
			{
				LH3DFeetShadow::g_list_color[vertex] = LH3DColor(LH3D_COLOR_WHITE);
			}
			LH3DFeetShadow::g_list_uv[vertex * 2] = uv[corner][0];
			LH3DFeetShadow::g_list_uv[vertex * 2 + 1] = uv[corner][1];
		}
		LH3DFeetShadow::g_list_index[quad * LH3D_FEET_SHADOW_INDICES_PER_QUAD + 0] = quad * 4 + 0;
		LH3DFeetShadow::g_list_index[quad * LH3D_FEET_SHADOW_INDICES_PER_QUAD + 1] = quad * 4 + 1;
		LH3DFeetShadow::g_list_index[quad * LH3D_FEET_SHADOW_INDICES_PER_QUAD + 2] = quad * 4 + 2;
		LH3DFeetShadow::g_list_index[quad * LH3D_FEET_SHADOW_INDICES_PER_QUAD + 3] = quad * 4 + 0;
		LH3DFeetShadow::g_list_index[quad * LH3D_FEET_SHADOW_INDICES_PER_QUAD + 4] = quad * 4 + 2;
		LH3DFeetShadow::g_list_index[quad * LH3D_FEET_SHADOW_INDICES_PER_QUAD + 5] = quad * 4 + 3;
	}
}

void LH3DFeetShadow::Open()
{
	// BW1W120 00c38394 BW1M119 011c27d8 (LHCombined Release)
	static bool32_t s_first = true;
	// BW1W120 00c38398 BW1M119 011ce9fc (LHCombined Release)
	static float s_uv[4][2] = {
		{0.0f, 0.0f},
		{1.0f, 0.0f},
		{1.0f, 1.0f},
		{0.0f, 1.0f},
	};

	if (!s_first)
	{
		return;
	}

	g_left.SetLength(LH3D_FEET_SHADOW_SIDE_SIZE);
	g_right.SetLength(LH3D_FEET_SHADOW_SIDE_SIZE);
	s_first = false;

	InitialiseFeetShadowQuads(s_uv);

	TextureFormat format(LH3D_TEXTURE_FORMAT_32X32_4444);
	g_texture_shadow_feet =
		LH3DTexture::Create(NULL, LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0xffffffff, &format);
	uint8_t* heights = (uint8_t*)LH3DMem::AllocClear(LH3D_FEET_SHADOW_TEXTURE_SIZE * LH3D_FEET_SHADOW_TEXTURE_SIZE);
	LHLoadData(LH3D_FEET_SHADOW_TEXTURE_PATH, heights, LH3D_FEET_SHADOW_TEXTURE_SIZE * LH3D_FEET_SHADOW_TEXTURE_SIZE,
	           NULL);
	LH3DSurfDesc desc;
	g_texture_shadow_feet->Lock(&desc);
	if (desc.Surface != NULL)
	{
		long pitch = desc.Pitch / (long)sizeof(uint16_t);
		for (long y = 0; y < desc.Height; y++)
		{
			for (long x = 0; x < desc.Width; x++)
			{
				((uint16_t*)desc.Surface)[y * pitch + x] = (heights[y * LH3D_FEET_SHADOW_TEXTURE_SIZE + x] & 0xf0) << 8;
			}
		}
	}
	g_texture_shadow_feet->Unlock();
	if (g_texture_shadow_feet->GetType() == LH3D_TEXTURE_TYPE_NAMED ||
	    g_texture_shadow_feet->GetType() == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		g_texture_shadow_feet->ReloadPending = true;
	}
	g_material_shadow_feet = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ,
	                                                    g_texture_shadow_feet);
	g_material_shadow_feet->Flags |= LH3DMaterial::FLAG_DOUBLE_SIDED;
	g_feet_shadow_light.Set(1.0f, 0.0f, 1.0f);
	g_feet_shadow_light.Normalize();
	g_feet_shadow_light.SetLength(LH3D_FEET_SHADOW_LIGHT_SIZE);
	LH3DMem::Free(heights);
}

void LH3DFeetShadow::Close()
{
	if (g_material_shadow_feet != NULL)
	{
		delete g_material_shadow_feet;
	}
	g_material_shadow_feet = NULL;
	g_texture_shadow_feet->Release();
	g_texture_shadow_feet = NULL;
}

void SetVertices(LHPoint* vertices, LHPoint* direction, LHPoint* center)
{
	vertices[0] = *center;
	vertices[1] = *center;
	vertices[2] = *center;
	vertices[3] = *center;
	LHPoint offset = *direction;
	vertices[2] += offset + g_left;
	vertices[3] += offset + g_right;
	offset *= LH3D_FEET_SHADOW_BACK_OFFSET;
	vertices[0] += offset + g_right;
	vertices[1] += offset + g_left;
}

void LH3DFeetShadow::Draw(LH3DObject* object, LHPoint* normal, ExtraBone* bone)
{
	enum HumanFootBone
	{
		HUMAN_BONE_LEFT_FOOT = 18,
		HUMAN_BONE_RIGHT_FOOT = 21,
	};

	LHPoint up = *normal;
	LHPoint light = g_feet_shadow_light;
	light *= object->scale;
	up *= -up.DotProductInline(light);
	LHPoint direction = up;
	direction += light;
	if (bone != NULL)
	{
		long     quads = LH3D_FEET_SHADOW_HUMAN_QUADS;
		LHMatrix matrix = LH3DMesh::g_current_list_matrix[bone->BoneIndex[0]];
		matrix.PostMultiply(LH3DTech::g_clipping_to_world);
		matrix.PreMultiply(bone->Matrix[0]);
		LHPoint firstFoot = matrix.GetPos();
		firstFoot.y = LH3DIsland::GetAltitude(matrix.GetPos()) + TRANS_TO_ADD;
		matrix = LH3DMesh::g_current_list_matrix[bone->BoneIndex[1]];
		matrix.PostMultiply(LH3DTech::g_clipping_to_world);
		matrix.PreMultiply(bone->Matrix[1]);
		LHPoint secondFoot = matrix.GetPos();
		secondFoot.y = LH3DIsland::GetAltitude(matrix.GetPos()) + TRANS_TO_ADD;
		LHPoint offset = (secondFoot - firstFoot) * 0.5f + direction;
		SetVertices(&g_vertex_list[0], &direction, &firstFoot);
		offset = (firstFoot - secondFoot) * 0.5f + direction;
		SetVertices(&g_vertex_list[4], &offset, &secondFoot);
		if (bone->BoneIndex[2] != -1)
		{
			quads = LH3D_FEET_SHADOW_QUADS;
			matrix = LH3DMesh::g_current_list_matrix[bone->BoneIndex[2]];
			matrix.PostMultiply(LH3DTech::g_clipping_to_world);
			matrix.PreMultiply(bone->Matrix[2]);
			firstFoot = matrix.GetPos();
			firstFoot.y = LH3DIsland::GetAltitude(matrix.GetPos()) + TRANS_TO_ADD;
			matrix = LH3DMesh::g_current_list_matrix[bone->BoneIndex[3]];
			matrix.PostMultiply(LH3DTech::g_clipping_to_world);
			matrix.PreMultiply(bone->Matrix[3]);
			secondFoot = matrix.GetPos();
			secondFoot.y = LH3DIsland::GetAltitude(matrix.GetPos()) + TRANS_TO_ADD;
			offset = (secondFoot - firstFoot) * 0.5f + direction;
			SetVertices(&g_vertex_list[2 * 4], &direction, &firstFoot);
			offset = (firstFoot - secondFoot) * 0.5f + direction;
			SetVertices(&g_vertex_list[3 * 4], &offset, &secondFoot);
		}
		LH3DTech::Draw3DWorldTriangle(quads * 4, g_vertex_list, g_list_color, g_list_uv,
		                              quads * LH3D_FEET_SHADOW_TRIANGLES_PER_QUAD, g_list_index, g_material_shadow_feet,
		                              false);
	}
	else
	{
		LHMatrix matrix = LH3DMesh::g_current_list_matrix[HUMAN_BONE_RIGHT_FOOT];
		matrix.PostMultiply(LH3DTech::g_clipping_to_world);
		LHPoint firstFoot = matrix.GetPos();
		firstFoot.y = LH3DIsland::GetAltitude(matrix.GetPos()) + TRANS_TO_ADD;
		matrix = LH3DMesh::g_current_list_matrix[HUMAN_BONE_LEFT_FOOT];
		matrix.PostMultiply(LH3DTech::g_clipping_to_world);
		LHPoint secondFoot = matrix.GetPos();
		secondFoot.y = LH3DIsland::GetAltitude(matrix.GetPos()) + TRANS_TO_ADD;
		LHPoint offset = direction + (secondFoot - firstFoot) * 0.5f;
		SetVertices(&g_vertex_list[0], &offset, &firstFoot);
		offset = (firstFoot - secondFoot) * 0.5f + direction;
		SetVertices(&g_vertex_list[4], &offset, &secondFoot);
		LH3DTech::Draw3DWorldTriangle(LH3D_FEET_SHADOW_HUMAN_QUADS * 4, g_vertex_list, g_list_color, g_list_uv,
		                              LH3D_FEET_SHADOW_HUMAN_QUADS * LH3D_FEET_SHADOW_TRIANGLES_PER_QUAD, g_list_index,
		                              g_material_shadow_feet, false);
	}
}

LHTGA* LHTGA::CreateFromHD(char* name)
{
	char     error[0x400];
	uint32_t length;
	if (LHFileLength(name, &length) != LH_FILE_RESULT_OK)
	{
		sprintf(error, "Can't create %s", name);
		return NULL;
	}
	LHTGA* tga = (LHTGA*)malloc(length);
	LHLoadData(name, tga, length, NULL);
#if !defined(VERSION_BW1W100)
	if (!(tga->ImageDescriptor & LHTGA_DESCRIPTOR_TOP_LEFT))
	{
		uint32_t* last_line = (uint32_t*)(tga + 1) + (LHTGA_HD_SIZE - 1) * LHTGA_HD_SIZE;
		for (int x = 0; x < LHTGA_HD_SIZE; x++)
		{
			uint32_t* top = last_line - (LHTGA_HD_SIZE - 1) * LHTGA_HD_SIZE;
			uint32_t* bottom = last_line;
			for (int y = 0; y < LHTGA_HD_SIZE / 2; y++)
			{
				uint32_t pixel = *top;
				*top = *bottom;
				*bottom = pixel;
				top += LHTGA_HD_SIZE;
				bottom -= LHTGA_HD_SIZE;
			}
			last_line++;
		}
		tga->ImageDescriptor |= LHTGA_DESCRIPTOR_TOP_LEFT;
	}
#endif
	return tga;
}

void LHTGA::GetARGB(unsigned long* alpha_out, unsigned long* red_out, unsigned long* green_out, unsigned long* blue_out,
                    void* source_pixels, long pixel_index, long format)
{
	if (format == LHTGA_FORMAT_ARGB4444)
	{
		const uint16_t* pixels = static_cast<const uint16_t*>(source_pixels);
		unsigned long   alpha = (pixels[pixel_index] >> 8) & 0xf0;
		unsigned long   green = pixels[pixel_index] & 0xf0;
		unsigned long   red = (pixels[pixel_index] >> 4) & 0xf0;
		unsigned long   blue = (pixels[pixel_index] & 0xf) << 4;
		*alpha_out = (uint8_t)alpha;
		*red_out = (uint8_t)red;
		*green_out = (uint8_t)green;
		*blue_out = (uint8_t)blue;
	}
}

LHTGA* LHTGA::GetTGA(void* data, long width, long height, long format, bool32_t premultiply)
{
	char   footer[LHTGA_FOOTER_SIZE] = {0,   0,   0,   0,   0,   0,   0,   0,   'T', 'R', 'U', 'E', 'V',
	                                    'I', 'S', 'I', 'O', 'N', '-', 'X', 'F', 'I', 'L', 'E', '.', '\0'};
	long   size = GetSize(width, height);
	LHTGA* tga = (LHTGA*)malloc(size);
	memset(tga, 0, size);
	tga->ImageType = LHTGA_IMAGE_TYPE_TRUE_COLOR;
	tga->Width = width;
	tga->Height = height;
	tga->PixelDepth = LHTGA_PIXEL_DEPTH;
	tga->ImageDescriptor = LHTGA_DESCRIPTOR;
	for (long y = 0; y < height; y++)
	{
		for (long x = 0; x < width; x++)
		{
			unsigned long alpha;
			unsigned long red;
			unsigned long green;
			unsigned long blue;
			long          index = y * width + x;
			GetARGB(&alpha, &red, &green, &blue, data, index, format);
			if (premultiply)
			{
				red = red * alpha / LHTGA_CHANNEL_MAX;
				green = green * alpha / LHTGA_CHANNEL_MAX;
				blue = blue * alpha / LHTGA_CHANNEL_MAX;
			}
			((uint8_t*)tga)[sizeof(LHTGA) + index * sizeof(uint32_t) + 3] = alpha;
			((uint8_t*)tga)[sizeof(LHTGA) + index * sizeof(uint32_t) + 0] = blue;
			((uint8_t*)tga)[sizeof(LHTGA) + index * sizeof(uint32_t) + 1] = green;
			((uint8_t*)tga)[sizeof(LHTGA) + index * sizeof(uint32_t) + 2] = red;
		}
	}
	memcpy((char*)tga + size - LHTGA_FOOTER_SIZE, footer, LHTGA_FOOTER_SIZE);
	return tga;
}

Vertex3D* LH3DInBuild::GetListVertex()
{
	return &LH3DTech::g_cache_t_points[LH3D_MAX_POINTS / 2];
}

uint16_t LH3DInBuild::g_edge_count = 0;
int      LH3DInBuild::ec1 = 0;
int      LH3DInBuild::ec2 = 0;
bool32_t LH3DInBuild::g_b_fuck = false;

static inline void ClassifyInBuildVertex(const Vertex3D* clipVertex, unsigned long* clipFlags)
{
	if (clipVertex->rhw < LH3DTech::g_info_transform.NearClip)
	{
		*clipFlags = LH3DTech::CLIP_CODE_NEAR;
	}
	else
	{
		*clipFlags = LH3DTech::CLIP_CODE_NONE;
	}
	if (clipVertex->x > clipVertex->rhw)
	{
		*clipFlags |= LH3DTech::CLIP_CODE_RIGHT;
	}
	else if (-clipVertex->rhw > clipVertex->x)
	{
		*clipFlags |= LH3DTech::CLIP_CODE_LEFT;
	}
	if (clipVertex->y > clipVertex->rhw)
	{
		*clipFlags |= LH3DTech::CLIP_CODE_TOP;
	}
	else if (-clipVertex->rhw > clipVertex->y)
	{
		*clipFlags |= LH3DTech::CLIP_CODE_BOTTOM;
	}
}

static inline void ProjectInBuildVertex(const Vertex3D* clipVertex, Vertex3D* screenVertex,
                                        const unsigned long* clipFlags)
{
	if (*clipFlags == LH3DTech::CLIP_CODE_NONE)
	{
		screenVertex->rhw = 1.0f / clipVertex->rhw;
		screenVertex->x = (screenVertex->rhw * clipVertex->x + 1.0f) * LH3DTech::g_info_transform.HalfRes.x;
		CLAMP(screenVertex->x, 0.0f, LH3DTech::g_max_screen[0]);
		screenVertex->y = (1.0f - screenVertex->rhw * clipVertex->y) * LH3DTech::g_info_transform.HalfRes.y;
		CLAMP(screenVertex->y, 0.0f, LH3DTech::g_max_screen[1]);
		screenVertex->rhw = LH3DTech::g_info_transform.NearClip * screenVertex->rhw;
		screenVertex->z = 1.0f - screenVertex->rhw;
	}
	else
	{
		screenVertex->x = clipVertex->x;
		screenVertex->y = clipVertex->y;
		screenVertex->rhw = clipVertex->rhw;
	}
}

void LH3DInBuild::Draw()
{
	if (g_b_fuck)
	{
		g_edge_count = 0;
		g_b_fuck = false;
		return;
	}

	unsigned long  color = LH3D_SCALE_COLOR(LH3DMesh::g_color, LH3D_IN_BUILD_COLOR_SCALE);
	Vertex3D*      clipVertex = GetListVertex();
	Vertex3D*      screenVertex = LH3DTech::g_cache_t_points;
	unsigned long* clipFlags = LH3DTech::g_cache_flags;
	uint16_t       edgeCount = g_edge_count;
	uint16_t       vertexCount = edgeCount * 2;
	for (int vertexIndex = 0; vertexIndex < vertexCount; vertexIndex++)
	{
		ClassifyInBuildVertex(clipVertex, clipFlags);
		ProjectInBuildVertex(clipVertex, screenVertex, clipFlags);
		screenVertex->uv = clipVertex->uv;
		screenVertex->color = color;
		screenVertex->specular = clipVertex->specular;
		clipFlags++;
		screenVertex++;
		clipVertex++;
	}

	LH3DTech::g_index_count = 0;
	LH3DTech::g_points_count = vertexCount;
	LH3DTech::g_clip_with_double_sided = true;
	for (int stripIndex = 0; stripIndex < edgeCount / 2; stripIndex++)
	{
		uint16_t firstRowVertex = stripIndex * 2;
		uint16_t nextFirstRowVertex = firstRowVertex + 1;
		uint16_t secondRowVertex = firstRowVertex + edgeCount;
		{
			unsigned long flagsThird = LH3DTech::g_cache_flags[secondRowVertex];
			unsigned long flagsSecond = LH3DTech::g_cache_flags[nextFirstRowVertex];
			unsigned long flagsFirst = LH3DTech::g_cache_flags[firstRowVertex];
			if (flagsFirst | flagsSecond | flagsThird)
			{
				if (!(flagsFirst & flagsSecond & flagsThird))
				{
					LH3DTech::ClipTriangle(firstRowVertex, nextFirstRowVertex, secondRowVertex,
					                       LH3DTech::CLIP_CODE_NEAR);
				}
			}
			else
			{
				LH3DTech::g_list_indices[LH3DTech::g_index_count++] = firstRowVertex;
				LH3DTech::g_list_indices[LH3DTech::g_index_count++] = nextFirstRowVertex;
				LH3DTech::g_list_indices[LH3DTech::g_index_count++] = secondRowVertex;
			}
		}
		{
			uint16_t      nextSecondRowVertex = secondRowVertex + 1;
			unsigned long flagsThird = LH3DTech::g_cache_flags[secondRowVertex];
			unsigned long flagsSecond = LH3DTech::g_cache_flags[nextFirstRowVertex];
			unsigned long flagsFirst = LH3DTech::g_cache_flags[nextSecondRowVertex];
			if (flagsFirst | flagsSecond | flagsThird)
			{
				if (!(flagsFirst & flagsSecond & flagsThird))
				{
					LH3DTech::ClipTriangle(nextSecondRowVertex, nextFirstRowVertex, secondRowVertex,
					                       LH3DTech::CLIP_CODE_NEAR);
				}
			}
			else
			{
				LH3DTech::g_list_indices[LH3DTech::g_index_count++] = nextSecondRowVertex;
				LH3DTech::g_list_indices[LH3DTech::g_index_count++] = nextFirstRowVertex;
				LH3DTech::g_list_indices[LH3DTech::g_index_count++] = secondRowVertex;
			}
		}
	}

	if (LH3DTech::g_index_count != 0)
	{
		LH3DRender::SetRenderState(D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
		LH3DRender::DrawTriangle(LH3DTech::g_cache_t_points, LH3DTech::g_points_count, LH3DTech::g_list_indices,
		                         LH3DTech::g_index_count);
	}
}

void LH3DInBuild::AddEdge(Vertex3D* a, Vertex3D* b)
{
	if (g_edge_count > LH3D_IN_BUILD_LAST_EDGE_INDEX)
	{
		g_b_fuck = true;
		return;
	}
	long index = g_edge_count * 2;
	GetListVertex()[index] = *a;
	GetListVertex()[index + 1] = *b;
	g_edge_count++;
}

LH3DExtraDotLight LH3DExtraDotLight::g_list[LH3D_EXTRA_DOT_LIGHT_MAX];
long              LH3DExtraDotLight::g_count = 0;

void LH3DExtraDotLight::Draw()
{
	for (int lightIndex = 0; lightIndex < g_count; lightIndex++)
	{
		LH3DExtraDotLight* light = &g_list[lightIndex];
		LandCell*          cell = LH3DIsland::GetCell(light->X, light->Z);
		if (cell != NULL)
		{
			*(unsigned long*)cell = (*(unsigned long*)cell & 0xff000000) | light->Color;
		}
	}
}

void LH3DExtraDotLight::Clear()
{
	for (int lightIndex = 0; lightIndex < g_count; lightIndex++)
	{
		LandCell* cell = LH3DIsland::GetCell(g_list[lightIndex].X, g_list[lightIndex].Z);
		if (cell != NULL)
		{
			*(unsigned long*)cell = cell->SaveColor << 24;
		}
	}
}

bool32_t           LH3DCameraChecker::g_activated = true;
LH3DCameraChecker* LH3DCameraChecker::g_first = NULL;

void LH3DCameraChecker::Create(float max_distance, LHPoint point, float amplitude, long duration, bool y_only)
{
	LH3DCameraChecker* checker = (LH3DCameraChecker*)LH3DMem::AllocClear(sizeof(LH3DCameraChecker));
	checker->Next = g_first;
	g_first = checker;
	checker->MaxDistance = max_distance;
	checker->Point = point;
	checker->Amplitude = amplitude;
	checker->Duration = duration;
	checker->TimeLeft = duration;
	checker->YOnly = y_only;
}

void LH3DCameraChecker::AdjustCameraPosTarget(LHPoint* pos, LHPoint* target)
{
	LH3DCameraChecker* closest = g_first;
	if (closest == NULL || !g_activated)
	{
		return;
	}

	LH3DCameraChecker* checker = closest->Next;
	float              closestDistance = LH3DMath::GetDistance(&closest->Point, LH3DTech::GetCameraPosition());
	for (; checker != NULL; checker = checker->Next)
	{
		float distance = LH3DMath::GetDistance(&checker->Point, LH3DTech::GetCameraPosition());
		if (distance < closestDistance)
		{
			closestDistance = distance;
			closest = checker;
		}
	}

	if (!(closestDistance < closest->MaxDistance))
	{
		return;
	}
	float amplitude = (float)closest->TimeLeft / closest->Duration * closest->Amplitude;
	if (closest->YOnly)
	{
		float shake = Random(-amplitude, amplitude);
		pos->y += shake;
		shake = Random(-amplitude, amplitude);
		target->y += shake;
	}
	else
	{
		*pos += LHPoint(Random(-amplitude, amplitude), Random(-amplitude, amplitude), Random(-amplitude, amplitude));
		*target += LHPoint(Random(-amplitude, amplitude), Random(-amplitude, amplitude), Random(-amplitude, amplitude));
	}
}

void LH3DCameraChecker::Process()
{
	if (!g_activated)
	{
		return;
	}
	LH3DCameraChecker* previous = NULL;
	LH3DCameraChecker* checker = g_first;
	while (checker != NULL)
	{
		checker->TimeLeft -= LH3DTech::g_delta_time;
		if (checker->TimeLeft <= 0)
		{
			if (previous != NULL)
			{
				previous->Next = checker->Next;
			}
			else
			{
				g_first = checker->Next;
			}
			LH3DCameraChecker* dead = checker;
			checker = checker->Next;
			LH3DMem::Free(dead);
		}
		else
		{
			previous = checker;
			checker = checker->Next;
		}
	}
}

ScriptedScreenShot::Shot ScriptedScreenShot::g_info;
LHPoint                  ScriptedScreenShot::g_pos(0.0f, 0.0f, 0.0f);
LHPoint                  ScriptedScreenShot::g_foc(0.0f, 0.0f, 0.0f);
bool32_t                 ScriptedScreenShot::g_b_fullscreen_ready = false;
bool32_t                 ScriptedScreenShot::g_b_fullscreen = false;
bool32_t                 ScriptedScreenShot::g_b_do_it = false;

static inline void ReadScreen565(uint32_t pixel, uint32_t& red, uint32_t& green, uint32_t& blue)
{
	red = (pixel >> 12) & 0xf;
	green = (pixel >> 7) & 0xf;
	blue = (pixel >> 1) & 0xf;
}

static inline void ReadScreen555(uint32_t pixel, uint32_t& red, uint32_t& green, uint32_t& blue)
{
	red = (pixel >> 11) & 0xf;
	green = (pixel >> 6) & 0xf;
	blue = (pixel >> 1) & 0xf;
}

void ScriptedScreenShot::TakeFullScreen()
{
	if (g_info.FullScreen == NULL)
	{
		return;
	}
	Report3D("Request Snapshot.\n");
	DDSURFACEDESC2 surfaceDesc;
	memset(&surfaceDesc, 0, sizeof(surfaceDesc));
	surfaceDesc.dwSize = sizeof(surfaceDesc);
	LHSys.screen.PPrimarySurface->Lock(NULL, &surfaceDesc, SCRIPTED_SCREEN_SHOT_LOCK, NULL);
	const uint8_t* surfacePixels = static_cast<const uint8_t*>(surfaceDesc.lpSurface);
	if (surfacePixels != NULL)
	{
		uint8_t*      outputPixels = g_info.FullScreen;
		unsigned long x;
		unsigned long y;
		float         scaleY = LHSys.screen.Height() / (float)SCRIPTED_SCREEN_SHOT_FULL_HEIGHT;
		float         scaleX = LHSys.screen.Width() / (float)SCRIPTED_SCREEN_SHOT_FULL_WIDTH;
		uint32_t      previousRed;
		uint32_t      previousGreen;
		uint32_t      previousBlue;
		if (surfaceDesc.ddpfPixelFormat.dwRGBBitCount == 16)
		{
			const uint16_t* pixels = reinterpret_cast<const uint16_t*>(surfacePixels);
			long            pitchPixels = surfaceDesc.lPitch / (long)sizeof(*pixels);
			if (surfaceDesc.ddpfPixelFormat.dwGBitMask == SCRIPTED_SCREEN_SHOT_565_GREEN)
			{
				for (y = 0; y < SCRIPTED_SCREEN_SHOT_FULL_HEIGHT; y++)
				{
					long     rowOffset = (long)(y * scaleY) * pitchPixels;
					uint32_t pixel = pixels[rowOffset];
					ReadScreen565(pixel, previousRed, previousGreen, previousBlue);
					for (x = 0; x < SCRIPTED_SCREEN_SHOT_FULL_WIDTH; x++)
					{
						pixel = pixels[rowOffset + (long)(x * scaleX)];
						uint32_t nextRed;
						uint32_t nextGreen;
						uint32_t nextBlue;
						ReadScreen565(pixel, nextRed, nextGreen, nextBlue);
						*outputPixels++ = (previousRed + nextRed) << 3;
						previousRed = nextRed;
						*outputPixels++ = (previousGreen + nextGreen) << 3;
						previousGreen = nextGreen;
						*outputPixels++ = (previousBlue + nextBlue) << 3;
						previousBlue = nextBlue;
					}
				}
			}
			else
			{
				for (y = 0; y < SCRIPTED_SCREEN_SHOT_FULL_HEIGHT; y++)
				{
					long     rowOffset = (long)(y * scaleY) * pitchPixels;
					uint32_t pixel = pixels[rowOffset];
					ReadScreen555(pixel, previousRed, previousGreen, previousBlue);
					for (x = 0; x < SCRIPTED_SCREEN_SHOT_FULL_WIDTH; x++)
					{
						pixel = pixels[rowOffset + (long)(x * scaleX)];
						uint32_t nextRed;
						uint32_t nextGreen;
						uint32_t nextBlue;
						ReadScreen555(pixel, nextRed, nextGreen, nextBlue);
						*outputPixels++ = (nextRed + previousRed) << 3;
						previousRed = nextRed;
						*outputPixels++ = (nextGreen + previousGreen) << 3;
						previousGreen = nextGreen;
						*outputPixels++ = (nextBlue + previousBlue) << 3;
						previousBlue = nextBlue;
					}
				}
			}
		}
		else if (surfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
		{
			const uint32_t* pixels = static_cast<const uint32_t*>(surfaceDesc.lpSurface);
			long            pitchPixels = surfaceDesc.lPitch / (long)sizeof(*pixels);
			Report3D("%d PITCH\n", pitchPixels);
			for (y = 0; y < SCRIPTED_SCREEN_SHOT_FULL_HEIGHT; y++)
			{
				long     rowOffset = (long)(y * scaleY) * pitchPixels;
				uint32_t pixel = pixels[rowOffset];
				previousRed = RGBA_GETRED(pixel);
				previousGreen = RGBA_GETGREEN(pixel);
				previousBlue = RGBA_GETBLUE(pixel);
				for (x = 0; x < SCRIPTED_SCREEN_SHOT_FULL_WIDTH; x++)
				{
					pixel = pixels[rowOffset + (long)(x * scaleX)];
					uint32_t nextRed = RGBA_GETRED(pixel);
					uint32_t nextGreen = RGBA_GETGREEN(pixel);
					uint32_t nextBlue = RGBA_GETBLUE(pixel);
					*outputPixels++ = (previousRed + nextRed) >> 1;
					previousRed = nextRed;
					*outputPixels++ = (previousGreen + nextGreen) >> 1;
					previousGreen = nextGreen;
					*outputPixels++ = (previousBlue + nextBlue) >> 1;
					previousBlue = nextBlue;
				}
			}
		}
	}
	LHSys.screen.PPrimarySurface->Unlock(NULL);
	g_b_fullscreen_ready = true;
	g_b_fullscreen = false;
}

static inline void BlendScreenshotQuad(uint8_t*& blendPixel)
{
	LH3DColor color(blendPixel[0], blendPixel[1], blendPixel[2], LH3D_COLOR_OPAQUE);
	LH3DColor right(blendPixel[3], blendPixel[4], blendPixel[5], LH3D_COLOR_OPAQUE);
	LH3DColor below(blendPixel[CITADEL_TEXTURE_PITCH], blendPixel[CITADEL_TEXTURE_PITCH + 1],
	                blendPixel[CITADEL_TEXTURE_PITCH + 2], LH3D_COLOR_OPAQUE);
	LH3DColor belowRight(blendPixel[CITADEL_TEXTURE_PITCH + 3], blendPixel[CITADEL_TEXTURE_PITCH + 4],
	                     blendPixel[CITADEL_TEXTURE_PITCH + 5], LH3D_COLOR_OPAQUE);
	color.Blend(right, SCRIPTED_SCREEN_SHOT_HALF_BLEND);
	below.Blend(belowRight, SCRIPTED_SCREEN_SHOT_HALF_BLEND);
	color.Blend(below, SCRIPTED_SCREEN_SHOT_HALF_BLEND);
	blendPixel[0] = color.r;
	blendPixel[1] = color.g;
	blendPixel[2] = color.b;
	blendPixel += 3;
}

static inline void AverageThumbnailPair(uint8_t*& thumbnailPixel, uint8_t*& thumbnailSource)
{
	int red = (thumbnailSource[0] + thumbnailSource[3]) >> 1;
	thumbnailSource++;
	int green = (thumbnailSource[0] + thumbnailSource[3]) >> 1;
	thumbnailSource++;
	int blue = (thumbnailSource[0] + thumbnailSource[3]) >> 1;
	thumbnailSource += 4;
	*thumbnailPixel++ = red;
	*thumbnailPixel++ = green;
	*thumbnailPixel++ = blue;
}

static inline void BuildScreenshotThumbnail(uint8_t* thumbnailPixel, uint8_t* thumbnailSource)
{
	for (unsigned long y = 0; y < SCRIPTED_SCREEN_SHOT_THUMBNAIL_HEIGHT; y++)
	{
		for (unsigned long x = 0; x < SCRIPTED_SCREEN_SHOT_THUMBNAIL_WIDTH; x++)
		{
			AverageThumbnailPair(thumbnailPixel, thumbnailSource);
		}
		thumbnailPixel += SCRIPTED_SCREEN_SHOT_THUMBNAIL_WIDTH * 3;
		thumbnailSource += CITADEL_TEXTURE_PITCH;
	}
}

void ScriptedScreenShot::Process()
{
	if (!g_b_do_it)
	{
		return;
	}
	g_b_do_it = false;
	if (g_b_fullscreen)
	{
		TakeFullScreen();
		return;
	}
	Report3D("Request Snapshot.\n");
	DDSURFACEDESC2 surfaceDesc;
	memset(&surfaceDesc, 0, sizeof(surfaceDesc));
	surfaceDesc.dwSize = sizeof(surfaceDesc);
	LHSys.screen.PPrimarySurface->Lock(NULL, &surfaceDesc, SCRIPTED_SCREEN_SHOT_LOCK, NULL);
	if (surfaceDesc.lpSurface == NULL)
	{
		LHSys.screen.PPrimarySurface->Unlock(NULL);
		return;
	}
	uint8_t* picturePixels = (uint8_t*)malloc(CITADEL_TEXTURE_BYTES);
	LoadTextureCitadel(g_info.PictureTexture, picturePixels);
	uint8_t*      capturePixel = picturePixels;
	unsigned long x;
	unsigned long y;
	float         scaleY = LHSys.screen.Height() / (float)SCRIPTED_SCREEN_SHOT_HALF_HEIGHT;
	float         scaleX = LHSys.screen.Width() / (float)CITADEL_TEXTURE_SIZE;
	uint32_t      previousRed;
	uint32_t      previousGreen;
	uint32_t      previousBlue;
	if (surfaceDesc.ddpfPixelFormat.dwRGBBitCount == 16)
	{
		const uint16_t* surfacePixels = static_cast<const uint16_t*>(surfaceDesc.lpSurface);
		if (g_info.Half != 0)
		{
			capturePixel = picturePixels + CITADEL_TEXTURE_BYTES / 2;
		}
		long pitchPixels = surfaceDesc.lPitch / (long)sizeof(uint16_t);
		if (surfaceDesc.ddpfPixelFormat.dwGBitMask == SCRIPTED_SCREEN_SHOT_565_GREEN)
		{
			for (y = 0; y < SCRIPTED_SCREEN_SHOT_HALF_HEIGHT; y++)
			{
				long     rowOffset = (long)(y * scaleY) * pitchPixels;
				uint32_t pixel = surfacePixels[rowOffset];
				ReadScreen565(pixel, previousRed, previousGreen, previousBlue);
				for (x = 0; x < CITADEL_TEXTURE_SIZE; x++)
				{
					pixel = surfacePixels[rowOffset + (long)(x * scaleX)];
					uint32_t nextRed;
					uint32_t nextGreen;
					uint32_t nextBlue;
					ReadScreen565(pixel, nextRed, nextGreen, nextBlue);
					*capturePixel++ = (previousRed + nextRed) << 3;
					previousRed = nextRed;
					*capturePixel++ = (previousGreen + nextGreen) << 3;
					previousGreen = nextGreen;
					*capturePixel++ = (previousBlue + nextBlue) << 3;
					previousBlue = nextBlue;
				}
			}
		}
		else
		{
			for (y = 0; y < SCRIPTED_SCREEN_SHOT_HALF_HEIGHT; y++)
			{
				long     rowOffset = (long)(y * scaleY) * pitchPixels;
				uint32_t pixel = surfacePixels[rowOffset];
				ReadScreen555(pixel, previousRed, previousGreen, previousBlue);
				for (x = 0; x < CITADEL_TEXTURE_SIZE; x++)
				{
					pixel = surfacePixels[rowOffset + (long)(x * scaleX)];
					uint32_t nextRed;
					uint32_t nextGreen;
					uint32_t nextBlue;
					ReadScreen555(pixel, nextRed, nextGreen, nextBlue);
					*capturePixel++ = (nextRed + previousRed) << 3;
					previousRed = nextRed;
					*capturePixel++ = (nextGreen + previousGreen) << 3;
					previousGreen = nextGreen;
					*capturePixel++ = (nextBlue + previousBlue) << 3;
					previousBlue = nextBlue;
				}
			}
		}
	}
	else if (surfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
	{
		const uint32_t* surfacePixels = static_cast<const uint32_t*>(surfaceDesc.lpSurface);
		if (g_info.Half != 0)
		{
			capturePixel = picturePixels + CITADEL_TEXTURE_BYTES / 2;
		}
		long pitchPixels = surfaceDesc.lPitch / (long)sizeof(uint32_t);
		for (y = 0; y < SCRIPTED_SCREEN_SHOT_HALF_HEIGHT; y++)
		{
			long     rowOffset = (long)(y * scaleY) * pitchPixels;
			uint32_t pixel = surfacePixels[rowOffset];
			previousRed = RGBA_GETRED(pixel);
			previousGreen = RGBA_GETGREEN(pixel);
			previousBlue = RGBA_GETBLUE(pixel);
			for (x = 0; x < CITADEL_TEXTURE_SIZE; x++)
			{
				pixel = surfacePixels[rowOffset + (long)(x * scaleX)];
				uint32_t nextRed = RGBA_GETRED(pixel);
				uint32_t nextGreen = RGBA_GETGREEN(pixel);
				uint32_t nextBlue = RGBA_GETBLUE(pixel);
				*capturePixel++ = (previousRed + nextRed) >> 1;
				previousRed = nextRed;
				*capturePixel++ = (previousGreen + nextGreen) >> 1;
				previousGreen = nextGreen;
				*capturePixel++ = (previousBlue + nextBlue) >> 1;
				previousBlue = nextBlue;
			}
		}
	}
	LHSys.screen.PPrimarySurface->Unlock(NULL);
	uint8_t* blendPixel = picturePixels;
	if (ScriptedScreenShot::g_info.Half != 0)
	{
		blendPixel = picturePixels + CITADEL_TEXTURE_BYTES / 2;
	}
	for (uint32_t blendRow = 0; blendRow < SCRIPTED_SCREEN_SHOT_HALF_HEIGHT - 1; blendRow++)
	{
		for (uint32_t blendColumn = 0; blendColumn < CITADEL_TEXTURE_SIZE - 1; blendColumn++)
		{
			BlendScreenshotQuad(blendPixel);
		}
		blendPixel += 3;
	}
	SaveTextureCitadel(ScriptedScreenShot::g_info.PictureTexture, picturePixels);
	uint8_t* thumbnails = (uint8_t*)malloc(CITADEL_TEXTURE_BYTES);
	LoadTextureCitadel(ScriptedScreenShot::g_info.ThumbnailTexture, thumbnails);
	long thumbnailRowOffset =
		ScriptedScreenShot::g_info.Thumbnail / 2 * SCRIPTED_SCREEN_SHOT_THUMBNAIL_HEIGHT * CITADEL_TEXTURE_PITCH;
	long thumbnailColumnOffset = (ScriptedScreenShot::g_info.Thumbnail & 1) * SCRIPTED_SCREEN_SHOT_THUMBNAIL_WIDTH * 3;
	uint8_t* thumbnailPixel = thumbnails + thumbnailRowOffset + thumbnailColumnOffset;
	uint8_t* thumbnailSource = picturePixels;
	if (ScriptedScreenShot::g_info.Half != 0)
	{
		thumbnailSource = picturePixels + CITADEL_TEXTURE_BYTES / 2;
	}
	BuildScreenshotThumbnail(thumbnailPixel, thumbnailSource);
	SaveTextureCitadel(ScriptedScreenShot::g_info.ThumbnailTexture, thumbnails);
	free(picturePixels);
	free(thumbnails);
}

void __fastcall LH3DColor::Blend(LH3DColor& other, long amount)
{
	long inverse = LH3D_COLOR_CHANNEL_MAX - amount;
	int  red = (r * amount + other.r * inverse) / LH3D_COLOR_CHANNEL_MAX;
	int  green = (g * amount + other.g * inverse) / LH3D_COLOR_CHANNEL_MAX;
	int  blue = (b * amount + other.b * inverse) / LH3D_COLOR_CHANNEL_MAX;
	int  alpha = (a * amount + other.a * inverse) / LH3D_COLOR_CHANNEL_MAX;
	Set(alpha, red, green, blue);
}

void LH3DTools::ConvertTgaTo16B(int argc, char** argv)
{
	Bitmap16B* bitmap = Bitmap16B::CreateFromTGAOnHD(argv[1]);
	int        length = strlen(argv[1]);
	argv[1][length - 3] = '1';
	argv[1][length - 2] = '6';
	argv[1][length - 1] = 'B';
	bitmap->SaveOnHD(argv[1]);
}

void LH3DTools::DeteleTexture(int argc, char** argv)
{
	char error[LH3D_TOOLS_TEXT_SIZE];
	for (int argumentIndex = 1; argumentIndex < argc; argumentIndex++)
	{
		char*    name = argv[argumentIndex];
		uint32_t size;
		if (LHFileLength(name, &size) != LH_FILE_RESULT_OK)
		{
			sprintf(error, "Can't find %s", error);
			return;
		}
		LH3DTexturePackFile* pack = (LH3DTexturePackFile*)malloc(size);
		LHLoadData(name, pack, size, NULL);
		uint32_t packSize = pack->Offsets;
		pack->Offsets = LH3D_TEXTURE_PACK_NO_OFFSETS;
		pack->Count = 0;
		LHSaveData(name, pack, packSize, NULL);
		free(pack);
	}
}

static inline long* GetTexturePackEntry(LH3DTexturePackFile* pack, long offset)
{
	long textureOffset = *(long*)((uint8_t*)pack + offset + pack->Offsets);
	return (long*)((uint8_t*)pack + textureOffset);
}

void LH3DTools::ExportTGA(int argc, char** argv)
{
	char file[0x100];
	char path[LH3D_TOOLS_TEXT_SIZE];
	char error[LH3D_TOOLS_TEXT_SIZE];
	strcpy(path, argv[0]);
	char* exe = path;
	while (strcmp(exe, "exportTGA.exe") != 0)
	{
		exe++;
	}
	*exe = '\0';
	for (int argumentIndex = 1; argumentIndex < argc; argumentIndex++)
	{
		char*    name = argv[argumentIndex];
		uint32_t size;
		if (LHFileLength(name, &size) != LH_FILE_RESULT_OK)
		{
			sprintf(error, "Can't find %s", error);
			return;
		}
		LH3DTexturePackFile* pack = (LH3DTexturePackFile*)malloc(size);
		LHLoadData(name, pack, size, NULL);
		long offset = 0;
		for (int textureIndex = 0; textureIndex < pack->Count; textureIndex++, offset += sizeof(long))
		{
			long* texture = GetTexturePackEntry(pack, offset);
			long  textureId = texture[0];
			sprintf(file, LH3D_TOOLS_PACK_TEXTURE_PATH, path, textureId);
			LHTGA* tga = LHTGA::GetTGA(texture + 1, LH3D_TEXTURE_PACK_SIZE, LH3D_TEXTURE_PACK_SIZE,
			                           LHTGA_FORMAT_ARGB4444, false);
			LHSaveData(file, tga, LHTGA::GetSize(tga->Width, tga->Height), NULL);
			free(tga);
		}
		free(pack);
	}
}

Bitmap16B* Bitmap16B::Create(long width, long height, long type)
{
	long       size = width * height * sizeof(uint16_t) + sizeof(Bitmap16B);
	Bitmap16B* bitmap = (Bitmap16B*)malloc(size);
	memset(bitmap, 0, size);
	bitmap->Type = type;
	bitmap->Width = width;
	bitmap->Height = height;
	bitmap->Data = (uint16_t*)(bitmap + 1);
	return bitmap;
}

void Bitmap16B::Release()
{
	free(this);
}

Bitmap16B* Bitmap16B::CreateFromHD(char* name, bool32_t keep_format)
{
	uint32_t size;
	if (LHFileLength(name, &size) != LH_FILE_RESULT_OK)
	{
		char error[LH3D_TOOLS_TEXT_SIZE];
		sprintf(error, "Can't create %s", name);
		return NULL;
	}
	Bitmap16B* bitmap = (Bitmap16B*)malloc(size);
	LHLoadData(name, bitmap, size, NULL);
	bitmap->Data = (uint16_t*)(bitmap + 1);
	if (LH3DTexture::g_b_use_low_res)
	{
		Bitmap16B* lowRes = Create(BITMAP_16B_LOW_RES_SIZE, BITMAP_16B_LOW_RES_SIZE, 0);
		if (LH3DTexture::g_b_use_565 && !keep_format)
		{
			for (int y = 0; y < lowRes->Height; y++)
			{
				for (int x = 0; x < lowRes->Width; x++)
				{
					lowRes->Data[lowRes->Width * y + x] = ((bitmap->Data[(bitmap->Width * y + x) * 2] & 0xffe0) << 1) |
					                                      (bitmap->Data[(bitmap->Width * y + x) * 2] & 0x1f);
				}
			}
		}
		else
		{
			for (int y = 0; y < lowRes->Height; y++)
			{
				for (int x = 0; x < lowRes->Width; x++)
				{
					lowRes->Data[lowRes->Width * y + x] = bitmap->Data[(bitmap->Width * y + x) * 2];
				}
			}
		}
		bitmap->Release();
		bitmap = lowRes;
	}
	else if (LH3DTexture::g_b_use_565 && !keep_format)
	{
		for (int y = 0; y < bitmap->Height; y++)
		{
			for (int x = 0; x < bitmap->Width; x++)
			{
				uint16_t* pixel = &bitmap->Data[bitmap->Width * y + x];
				*pixel = ((*pixel & 0xffe0) << 1) | (*pixel & 0x1f);
			}
		}
	}
	return bitmap;
}

static inline uint16_t PackARGB4444(uint8_t alpha, uint8_t red, uint8_t green, uint8_t blue)
{
	return ((alpha >> 4) << 12) | ((red >> 4) << 8) | ((green >> 4) << 4) | (blue >> 4);
}

Bitmap16B* Bitmap16B::CreateFromRawOnHD(char* name, bool32_t check_size, long format)
{
	uint32_t size;
	if (LHFileLength(name, &size) != LH_FILE_RESULT_OK)
	{
		char error[LH3D_TOOLS_TEXT_SIZE];
		sprintf(error, "Can't create %s", name);
		return NULL;
	}
	if (check_size && size != BITMAP_16B_RAW_SIZE * BITMAP_16B_RAW_SIZE * sizeof(uint32_t))
	{
		return NULL;
	}
	uint8_t* fileData = (uint8_t*)malloc(size);
	LHLoadData(name, fileData, size, NULL);
	Bitmap16B* bitmap = Create(BITMAP_16B_RAW_SIZE, BITMAP_16B_RAW_SIZE, 0);
	if (format == BITMAP_16B_RAW_FORMAT_RGBA)
	{
		int offset = 0;
		for (int pixelIndex = 0; pixelIndex < BITMAP_16B_RAW_SIZE * BITMAP_16B_RAW_SIZE; pixelIndex++, offset += 4)
		{
			bitmap->Data[pixelIndex] =
				PackARGB4444(fileData[offset + 3], fileData[offset], fileData[offset + 1], fileData[offset + 2]);
		}
	}
	else
	{
		int offset = 0;
		for (int pixelIndex = 0; pixelIndex < BITMAP_16B_RAW_SIZE * BITMAP_16B_RAW_SIZE; pixelIndex++, offset += 3)
		{
			bitmap->Data[pixelIndex] =
				((fileData[offset] >> 3) << 10) | ((fileData[offset + 1] >> 3) << 5) | (fileData[offset + 2] >> 3);
		}
	}
	free(fileData);
	return bitmap;
}

Bitmap16B* Bitmap16B::CreateFromTGAOnHD(char* name)
{
	LHTGA*         tga = LHTGA::CreateFromHD(name);
	Bitmap16B*     bitmap = Create(BITMAP_16B_RAW_SIZE, BITMAP_16B_RAW_SIZE, 0);
	const uint8_t* sourcePixel = reinterpret_cast<const uint8_t*>(tga + 1);
	for (int pixelIndex = 0; pixelIndex < BITMAP_16B_RAW_SIZE * BITMAP_16B_RAW_SIZE; pixelIndex++, sourcePixel += 4)
	{
		bitmap->Data[pixelIndex] = PackARGB4444(sourcePixel[0], sourcePixel[1], sourcePixel[2], sourcePixel[3]);
	}
	free(tga);
	return bitmap;
}

void Bitmap16B::SaveOnHD(char* name)
{
	LHSaveData(name, this, Width * Height * sizeof(uint16_t) + sizeof(Bitmap16B), NULL);
}

void UpdateClippingPlane(LHPlane* plane)
{
	float distance = plane->Distance;
	LH3DPrimitive::g_clipping_plane_world.Normal.Set(plane->Normal.x, plane->Normal.y, plane->Normal.z);
	LH3DPrimitive::g_clipping_plane_world.Distance = distance;
	LHPoint normal(LH3DPrimitive::g_clipping_plane_world.Normal.X(), LH3DPrimitive::g_clipping_plane_world.Normal.Y(),
	               LH3DPrimitive::g_clipping_plane_world.Normal.Z());
	float   factor =
		-LH3DPrimitive::g_clipping_plane_world.Distance / LH3DPrimitive::g_clipping_plane_world.Normal.GetSquareNorm();
	LHPoint point(LH3DPrimitive::g_clipping_plane_world.Normal.X() * factor,
	              LH3DPrimitive::g_clipping_plane_world.Normal.Y() * factor,
	              LH3DPrimitive::g_clipping_plane_world.Normal.Z() * factor);
	LH3DTech::g_world_to_camera.TransformVector(normal);
	LH3DPrimitive::g_clipping_plane_camera.Normal = normal;
	LH3DTech::g_world_to_camera.TransformPoint(point);
	LH3DPrimitive::g_clipping_plane_camera.Distance = -normal.DotProduct(&point);
}

void LH3DTools::ConvertLandscape(int argc, char** argv)
{
	if (argc != 2)
	{
		return;
	}
	LH3DIsland::SetFileToLoad(argv[1]);
	LH3DIsland::Create();
	int length = strlen(argv[1]);
	argv[1][length - 3] = 'l';
	argv[1][length - 2] = 'n';
	argv[1][length - 1] = 'd';
	LH3DRender::StartFrame();
	LH3DIsland::Draw();
	LH3DRender::FinishFrame();
	LH3DIsland::SaveOnDisk(argv[1]);
	LH3DIsland::Release();
}

void LH3DTools::ConvertLoadOnDiscIntoCT(int argc, char** argv)
{
	if (argc != 2)
	{
		return;
	}
	LHSys.screen.SetDriver(0);
	LHIlib::LH3DRenderSetNeedInit(true);
	LHSys.screen.Open(LH3D_TOOLS_SCREEN_SIZE, LH3D_TOOLS_SCREEN_SIZE, LH3D_TOOLS_SCREEN_DEPTH);
	char name[LH3D_TOOLS_TEXT_SIZE];
	strcpy(name, argv[1]);
	int length = strlen(name);
	name[length - LH3D_TOOLS_EXTENSION_LENGTH] = '\0';
	strcat(name, "a.raw");
	uint32_t size;
	uint32_t alphaFlags = 0;
	if (LHFileLength(name, &size) == LH_FILE_RESULT_OK)
	{
		alphaFlags = LH3D_TEXTURE_FLAGS_ALPHA;
	}
	char*        path = argv[1];
	LH3DTexture* texture = LH3DTexture::Create(path, alphaFlags | LH3D_TEXTURE_TYPE_FILE, 0, NULL);
	texture->Activate(0);
	LH3DCT* ct = LH3DCT::Create(NULL, (bool)alphaFlags);
	if (texture->VRAMTex != NULL)
	{
		ct->Surface->Blt(NULL, texture->VRAMTex->Surface, NULL, DDBLT_WAIT, NULL);
	}
	name[length - LH3D_TOOLS_EXTENSION_LENGTH] = '\0';
	strcat(name, ".cmp");
	ct->SaveOnDisk(name);
	ct->Release();
}

void LH3DTools::ProcessLED(int argc, char** argv)
{
	if (argc != 2)
	{
		return;
	}
	LHSys.screen.SetDriver(0);
	LHIlib::LH3DRenderSetNeedInit(true);
	LHSys.screen.Open(LH3D_TOOLS_SCREEN_SIZE, LH3D_TOOLS_SCREEN_SIZE, LH3D_TOOLS_SCREEN_DEPTH);
	LH3DIsland::SetFileToLoad(argv[1]);
	argv[1][strlen(argv[1]) - 3] = '\0';
	strcat(argv[1], "tga");
	LH3DIsland::Create();
	LH3DIsland::Draw();
	LH3DRender::FinishFrame();
	LH3DIsland::BuildSoundTGA(argv[1]);
}

static inline void LightCell(LandCell* cell, uint8_t darkness)
{
	if (cell->darkness >= LAND_CELL_MIN_DARKNESS || cell->darkness < darkness)
	{
		cell->darkness = darkness;
	}
}

void __fastcall DrawLightLikeHand(float x, float z, uint8_t* light, long size, float intensity)
{
	if (intensity <= 0.0f)
	{
		return;
	}
	long  clippedWidth = size;
	long  clippedDepth = size;
	float gridX = x * (1.0f / MAP_COORDS_METRES_PER_CELL);
	float gridZ = z * (1.0f / MAP_COORDS_METRES_PER_CELL);
	long  cellX = (long)gridX;
	long  cellZ = (long)gridZ;
	long  weightZResult;
	if (gridZ >= 0.0f)
	{
		weightZResult = (long)(LH3D_COLOR_CHANNEL_MAX - (gridZ - cellZ) * LH3D_COLOR_CHANNEL_MAX);
	}
	else
	{
		weightZResult = (long)((cellZ - gridZ) * LH3D_COLOR_CHANNEL_MAX);
		cellZ--;
	}
	long weightXResult;
	if (gridX >= 0.0f)
	{
		weightXResult = (long)(LH3D_COLOR_CHANNEL_MAX - (gridX - cellX) * LH3D_COLOR_CHANNEL_MAX);
	}
	else
	{
		weightXResult = (long)((cellX - gridX) * LH3D_COLOR_CHANNEL_MAX);
		cellX--;
	}
	const uint32_t weightX = static_cast<uint8_t>(weightXResult);
	const uint32_t weightZ = static_cast<uint8_t>(weightZResult);
	if (cellX > LAND_MAP_SIZE - size)
	{
		if (cellX >= LAND_MAP_SIZE)
		{
			return;
		}
		clippedWidth = LAND_MAP_SIZE - cellX;
	}
	else if (cellX < 0)
	{
		clippedWidth = cellX + size;
		light -= cellX * size;
		cellX = 0;
	}
	if (cellZ > LAND_MAP_SIZE - size)
	{
		if (cellZ >= LAND_MAP_SIZE)
		{
			return;
		}
		clippedDepth = LAND_MAP_SIZE - cellZ;
	}
	else if (cellZ < 0)
	{
		clippedDepth = cellZ + size;
		light -= cellZ;
		cellZ = 0;
	}
	int maxDarkness =
		(int)RGBA_GETGREEN(LandCell::g_darkness_to_color[LAND_CELL_MAX_DARKNESS]) * LAND_CELL_MIN_DARKNESS >> 8;
	long intensityWeight = (long)(intensity * LH3D_COLOR_CHANNEL_MAX);
	for (int brushColumn = 0; brushColumn < clippedWidth - 1; brushColumn++)
	{
		for (int brushRow = 0; brushRow < clippedDepth - 1; brushRow++)
		{
			LandCell* cell = LH3DIsland::GetCell(cellX, cellZ);
			if (cell != NULL)
			{
				uint8_t* nextColumn = light + size;
				uint32_t columnDarkness = LH3D_BLEND_COLOR(light[0], light[1], weightZ);
				uint32_t nextColumnDarkness = LH3D_BLEND_COLOR(nextColumn[0], nextColumn[1], weightZ);
				uint32_t darkness = LH3D_BLEND_COLOR(columnDarkness, nextColumnDarkness, weightX) * intensityWeight /
				                    LH3D_COLOR_CHANNEL_MAX;
				if (darkness <= (cell->darkness * maxDarkness >> 8))
				{
					darkness = cell->darkness;
				}
				LightCell(cell, darkness);
				if (((cellZ)&LAND_BLOCK_MASK) == 0)
				{
					LandCell* boundaryCopy = LH3DIsland::GetCell(cellX, cellZ - 1);
					if (boundaryCopy != NULL)
					{
						boundaryCopy += 1;
						LightCell(boundaryCopy, darkness);
						if (((cellX)&LAND_BLOCK_MASK) == 0)
						{
							boundaryCopy = LH3DIsland::GetCell(cellX - 1, cellZ - 1);
							if (boundaryCopy != NULL)
							{
								boundaryCopy += LAND_BLOCK_SIDE_POINTS + 1;
								LightCell(boundaryCopy, darkness);
							}
						}
					}
				}
				if (((cellX)&LAND_BLOCK_MASK) == 0)
				{
					LandCell* boundaryCopy = LH3DIsland::GetCell(cellX - 1, cellZ);
					if (boundaryCopy != NULL)
					{
						boundaryCopy += LAND_BLOCK_SIDE_POINTS;
						LightCell(boundaryCopy, darkness);
					}
				}
			}
			light++;
			cellZ++;
		}
		light += size - (clippedDepth - 1);
		cellZ -= clippedDepth - 1;
		cellX++;
	}
}

static inline void ClearCell(LandCell* cell)
{
	*(unsigned long*)cell = 0;
	cell->darkness = cell->SaveColor;
}

void __fastcall ClearLightLikeHand(float x, float z, long size)
{
	long clippedWidth = size;
	long clippedDepth = size;
	long cellX = (long)(x / MAP_COORDS_METRES_PER_CELL);
	long cellZ = (long)(z / MAP_COORDS_METRES_PER_CELL);
	if (cellX > LAND_MAP_SIZE - size)
	{
		if (cellX >= LAND_MAP_SIZE)
		{
			return;
		}
		clippedWidth = LAND_MAP_SIZE - cellX;
	}
	else if (cellX < 0)
	{
		clippedWidth = cellX + size;
		cellX = 0;
	}
	if (cellZ > LAND_MAP_SIZE - size)
	{
		if (cellZ >= LAND_MAP_SIZE)
		{
			return;
		}
		clippedDepth = LAND_MAP_SIZE - cellZ;
	}
	else if (cellZ < 0)
	{
		clippedDepth = cellZ + size;
		cellZ = 0;
	}
	for (int column = 0; column < clippedWidth - 1; column++)
	{
		for (int row = 0; row < clippedDepth - 1; row++)
		{
			LandCell* cell = LH3DIsland::GetCell(cellX, cellZ);
			if (cell != NULL)
			{
				ClearCell(cell);
				if ((cellZ & LAND_BLOCK_MASK) == 0)
				{
					LandCell* boundaryCopy = LH3DIsland::GetCell(cellX, cellZ - 1);
					if (boundaryCopy != NULL)
					{
						boundaryCopy += 1;
						ClearCell(boundaryCopy);
						if ((cellX & LAND_BLOCK_MASK) == 0)
						{
							boundaryCopy = LH3DIsland::GetCell(cellX - 1, cellZ - 1);
							if (boundaryCopy != NULL)
							{
								boundaryCopy += LAND_BLOCK_SIDE_POINTS + 1;
								ClearCell(boundaryCopy);
							}
						}
					}
				}
				if ((cellX & LAND_BLOCK_MASK) == 0)
				{
					LandCell* boundaryCopy = LH3DIsland::GetCell(cellX - 1, cellZ);
					if (boundaryCopy != NULL)
					{
						boundaryCopy += LAND_BLOCK_SIDE_POINTS;
						ClearCell(boundaryCopy);
					}
				}
			}
			cellZ++;
		}
		cellZ -= clippedDepth - 1;
		cellX++;
	}
}

static inline float Wrap(float value, float min, float max)
{
	float range = max - min;
	float offset = value - min;
	return min + (offset - (int)(offset / range) * range);
}

static inline void WrapRef(float& value, float min, float max)
{
	value = Wrap(value, min, max);
}

long             EclairagePublic::g_off[ECLAIRAGE_PUBLIC_SPRITES] = {0, 13, 0};
EclairagePublic* EclairagePublic::g_first = NULL;
float            EclairagePublic::g_alpha = 0.0f;

EclairagePublic* EclairagePublic::Create(LHPoint* pos, long type)
{
	EclairagePublic* light = (EclairagePublic*)LH3DMem::AllocClear(sizeof(EclairagePublic));
	light->Pos.Set(pos);
	light->Pos.x -= ECLAIRAGE_PUBLIC_OFFSET;
	light->Pos.y -= 0.0f;
	light->Pos.z -= ECLAIRAGE_PUBLIC_OFFSET;
	light->Pos.y = LH3DIsland::GetAltitude(light->Pos);
	light->Next = g_first;
	g_first = light;
	light->Sprites = LH3DSprite::Create(ECLAIRAGE_PUBLIC_SPRITES, true);
	light->Time = Random(0.0f, ECLAIRAGE_PUBLIC_PERIOD);
	light->OffsetZ = 0.0f;
	light->OffsetX = 0.0f;
	light->Type = type;
#if defined(VERSION_BW1WCI)
	light->AlwaysDrawFlames = true;
#endif
	for (int spriteIndex = 0; spriteIndex < ECLAIRAGE_PUBLIC_SPRITES; spriteIndex++)
	{
		LH3DSprite* sprite = &light->Sprites[spriteIndex];
		sprite->pos = *pos;
		if (type == ECLAIRAGE_PUBLIC_TYPE_LOW)
		{
			sprite->pos.y += ECLAIRAGE_PUBLIC_LOW_HEIGHT;
		}
		else
		{
			sprite->pos.y += ECLAIRAGE_PUBLIC_HEIGHT;
		}
		if (spriteIndex < ECLAIRAGE_PUBLIC_GLOW)
		{
			sprite->material = g_fire_mat;
			sprite->SetSize(Random(-ECLAIRAGE_PUBLIC_SIZE_VARIATION, ECLAIRAGE_PUBLIC_SIZE_VARIATION) +
			                ECLAIRAGE_PUBLIC_FLAME_SIZE);
			sprite->colour = ECLAIRAGE_PUBLIC_COLOUR;
			sprite->Frame = 0;
		}
		else
		{
			sprite->material = g_smoke_additif_mat;
			sprite->SetSize(ECLAIRAGE_PUBLIC_GLOW_SIZE);
			sprite->colour = ECLAIRAGE_PUBLIC_COLOUR;
			sprite->Frame = ECLAIRAGE_PUBLIC_GLOW_FRAME;
		}
		g_off[spriteIndex] = (long)Random(0.0f, ECLAIRAGE_PUBLIC_FRAMES - 1);
	}
	return light;
}

template <class Effect> static inline void UnlinkEffect(Effect*& first, Effect* effect)
{
	if (first == effect)
	{
		first = effect->Next;
	}
	else
	{
		Effect* previous = first;
		Effect* current = previous->Next;
		while (current != effect)
		{
			previous = current;
			current = current->Next;
		}
		previous->Next = effect->Next;
	}
}

void EclairagePublic::Release()
{
	UnlinkEffect(g_first, this);
	LH3DMem::Free(this);
}

void EclairagePublic::DrawAllPre()
{
	if (g_first == NULL)
	{
		return;
	}
	EclairagePublic* light = g_first;
	g_alpha = LH3DSky::ComputeAlphaEclairagePublique() * 0.5f;
	// BW1W120 00eb99c0 BW1M119 011c27d0 (LHCombined Release)
	static uint8_t* specular = NULL;
	if (specular == NULL)
	{
		specular = (uint8_t*)malloc(ECLAIRAGE_PUBLIC_SPECULAR_SIZE);
		LHLoadData(ECLAIRAGE_PUBLIC_SPECULAR_PATH, specular, ECLAIRAGE_PUBLIC_SPECULAR_SIZE, NULL);
	}
	for (; light != NULL; light = light->Next)
	{
		light->Time += LH3DTech::GetGameTimeInc();
		if (light->Time > ECLAIRAGE_PUBLIC_PERIOD)
		{
			light->Time = Wrap(light->Time, 0.0f, ECLAIRAGE_PUBLIC_PERIOD);
			light->OffsetX = Random(-ECLAIRAGE_PUBLIC_FLICKER, ECLAIRAGE_PUBLIC_FLICKER);
			light->OffsetZ = Random(-ECLAIRAGE_PUBLIC_FLICKER, ECLAIRAGE_PUBLIC_FLICKER);
			light->Sprites[ECLAIRAGE_PUBLIC_GLOW].SetSize(
				Random(-ECLAIRAGE_PUBLIC_SIZE_VARIATION, ECLAIRAGE_PUBLIC_SIZE_VARIATION) + ECLAIRAGE_PUBLIC_GLOW_SIZE);
		}
	}
}

void EclairagePublic::DrawAllFinal()
{
#if defined(VERSION_BW1WCI)
	if (g_first == NULL)
#else
	if (g_first == NULL || g_alpha == 0.0f)
#endif
	{
		return;
	}
	// BW1W120 00eb99c4 BW1M119 011c27c8 (LHCombined Release)
	static int time = 0;
	time += LH3DTech::g_game_time_inc;
	// BW1W120 00c383c8 BW1M119 011c27c0 (LHCombined Release)
	static int period = ECLAIRAGE_PUBLIC_FRAME_PERIOD;
	if (time > period)
	{
		time %= period;
	}
	int frame = time * (ECLAIRAGE_PUBLIC_FRAMES - 1) / period;
	for (EclairagePublic* light = g_first; light != NULL; light = light->Next)
	{
#if defined(VERSION_BW1WCI)
		if (g_alpha == 0.0f && !light->AlwaysDrawFlames)
		{
			continue;
		}
#endif
		for (int spriteIndex = 0; spriteIndex < ECLAIRAGE_PUBLIC_SPRITES; spriteIndex++)
		{
			int flame = ECLAIRAGE_PUBLIC_FRAMES - 1 - ((frame + g_off[spriteIndex]) & (ECLAIRAGE_PUBLIC_FRAMES - 1));
			LH3DSprite* sprite = &light->Sprites[spriteIndex];
#if defined(VERSION_BW1WCI)
			const long forcedFlameAlpha = 128;
			const long flameAlpha = light->AlwaysDrawFlames ? forcedFlameAlpha : static_cast<long>(g_alpha);
#endif
			if (spriteIndex < ECLAIRAGE_PUBLIC_GLOW)
			{
#if defined(VERSION_BW1WCI)
				sprite->colour = RGBA_SETALPHA(ECLAIRAGE_PUBLIC_COLOUR, flameAlpha);
#else
				sprite->colour = RGBA_SETALPHA(ECLAIRAGE_PUBLIC_COLOUR, (long)g_alpha);
#endif
				sprite->Frame = (flame + spriteIndex * ECLAIRAGE_PUBLIC_FRAME_STEP) & (ECLAIRAGE_PUBLIC_FRAMES - 1);
			}
			else
			{
				sprite->colour = RGBA_SETALPHA(ECLAIRAGE_PUBLIC_COLOUR, (long)g_alpha);
			}
			sprite->AddDrawing();
		}
	}
}

static inline void LoadPublicLightDiffuse(uint8_t*& diffuse)
{
	uint32_t size;
	LHFileLength(ECLAIRAGE_PUBLIC_DIFFUSE_PATH, &size);
	diffuse = (uint8_t*)LH3DMem::Alloc(size);
	LHLoadData(ECLAIRAGE_PUBLIC_DIFFUSE_PATH, diffuse, size, NULL);
	for (uint32_t texelIndex = 0; texelIndex < ECLAIRAGE_PUBLIC_LIGHT_SIZE * ECLAIRAGE_PUBLIC_LIGHT_SIZE; texelIndex++)
	{
		float darkness = diffuse[texelIndex] * ECLAIRAGE_PUBLIC_DARKNESS / 255.0f + 0.5f;
		if (darkness >= ECLAIRAGE_PUBLIC_DARKNESS)
		{
			darkness = ECLAIRAGE_PUBLIC_DARKNESS - 1.0f;
		}
		diffuse[texelIndex] = (uint8_t)darkness;
	}
}

void EclairagePublic::DrawAllPost()
{
	if (g_first == NULL)
	{
		return;
	}
	// BW1W120 00eb99c8 BW1M119 011c27b8 (LHCombined Release)
	static uint8_t* diffuse = NULL;
	if (diffuse == NULL)
	{
		LoadPublicLightDiffuse(diffuse);
	}
	for (EclairagePublic* light = g_first; light != NULL; light = light->Next)
	{
#if defined(VERSION_BW1WCI)
		if (g_alpha == 0.0f && !light->AlwaysDrawFlames)
		{
			continue;
		}
#endif
		float x = light->Pos.x + light->OffsetX;
		float z = light->Pos.z + light->OffsetZ;
		DrawLightLikeHand(x, z, diffuse, ECLAIRAGE_PUBLIC_LIGHT_SIZE,
		                  LH3DSky::ComputeAlphaEclairagePublique() * (1.0f / 255.0f));
	}
}

void EclairagePublic::ClearAll()
{
	for (EclairagePublic* light = g_first; light != NULL; light = light->Next)
	{
		ClearLightLikeHand(light->Pos.x, light->Pos.z, ECLAIRAGE_PUBLIC_LIGHT_SIZE);
	}
}

struct LH3DDetailSettings
{
	unsigned long LevelOfDetail[LH3D_DETAIL_COUNT];
	bool32_t      UseSmallBump[LH3D_DETAIL_COUNT];
	bool32_t      DrawClouds[LH3D_DETAIL_COUNT];
	bool32_t      DrawCloudShadows[LH3D_DETAIL_COUNT];
	unsigned long WaterTiling[LH3D_DETAIL_COUNT];
	bool32_t      LandReflections[LH3D_DETAIL_COUNT];
	bool32_t      CitadelReflections[LH3D_DETAIL_COUNT];
	bool32_t      CitadelLightmaps[LH3D_DETAIL_COUNT];
	bool32_t      CitadelGlows[LH3D_DETAIL_COUNT];
	bool32_t      CitadelVolumeLight[LH3D_DETAIL_COUNT];
	bool32_t      CitadelPeople[LH3D_DETAIL_COUNT];
	unsigned long RainSplashCount[LH3D_DETAIL_COUNT];
	bool32_t      UseFog[LH3D_DETAIL_COUNT];
	bool32_t      UseWeather[LH3D_DETAIL_COUNT];
	bool32_t      DynamicLighting[LH3D_DETAIL_COUNT];
	bool32_t      AlwaysUseLowTexture[LH3D_DETAIL_COUNT];
	bool32_t      ObjectsCastShadows[LH3D_DETAIL_COUNT];
	bool32_t      UseLowResolution[LH3D_DETAIL_COUNT];
	bool32_t      UseLowLandscapeResolution[LH3D_DETAIL_COUNT];
};

// BW1W120 009a3704 BW1M119 011aaf48 (LHCombined Release)
static const LH3DDetailSettings s_detail_settings = {
	{2000, 3000, 4000, 5000, 5000, 5000, 5000},
	{true, true, true, true, true, true, true},
	{false, false, false, true, true, true, true},
	{false, false, false, true, true, true, true},
	{0, 20, 40, 60, 80, 50, 100},
	{false, false, false, true, true, true, true},
	{false, false, false, false, true, true, true},
	{false, true, true, true, true, true, true},
	{false, false, true, true, true, true, true},
	{false, false, false, true, true, true, true},
	{false, false, true, true, true, true, true},
	{0, 0, 3, 5, 8, 8, 8},
	{false, false, false, true, true, true, true},
	{false, false, false, true, true, true, true},
	{false, false, true, true, true, true, true},
	{false, false, false, false, false, false, false},
	{false, false, false, true, true, true, true},
	{true, true, false, false, false, false, false},
	{true, false, false, false, false, false, false},
};

void LH3DLevelOfDetail::UpdateFromCustomRegistry(char* key, bool in_game)
{
	unsigned long value;
	double        waterTiling = 0.0;
	if (RegistryRetrieveULong(key, "LevelOfDetail", &value) != LH_OK)
	{
		value = LH3D_LEVEL_OF_DETAIL_REGISTRY_DEFAULT;
	}
	LH3DTech::g_level_of_detail = value / LH3D_LEVEL_OF_DETAIL_REGISTRY_UNITS;
	if (RegistryRetrieveULong(key, "UseSmallBump", &value) == LH_OK)
	{
		LH3DIsland::g_b_use_small_bump = value;
		if (LH3DRender::b_open)
		{
			if (LH3DIsland::g_b_use_small_bump)
			{
				LH3DIsland::CreateSmallBump();
			}
			else
			{
				LH3DIsland::ReleaseSmallBump();
			}
		}
	}
	if (RegistryRetrieveULong(key, "Clouds", &value) == LH_OK)
	{
		g_b_draw_clouds = value;
	}
	if (RegistryRetrieveULong(key, "CloudShadows", &value) == LH_OK)
	{
		g_b_draw_clouds_shadow = value;
	}
	if (RegistryRetrieveDouble(key, "WaterTiling", &waterTiling) == LH_OK)
	{
		g_water_tilling = waterTiling;
	}
	if (RegistryRetrieveULong(key, "LandRef", &value) == LH_OK)
	{
		LH3DIsland::g_b_draw_reflection = value;
	}
	RegistryRetrieveULong(key, "MaxObjectDistance", &value);
	if (RegistryRetrieveULong(key, "CitadelReflections", &value) == LH_OK)
	{
		g_citadellod.Reflections = value != 0;
	}
	if (RegistryRetrieveULong(key, "CitadelLightmaps", &value) == LH_OK)
	{
		g_citadellod.Lightmaps = value != 0;
	}
	if (RegistryRetrieveULong(key, "CitadelGlows", &value) == LH_OK)
	{
		g_citadellod.Glows = value != 0;
	}
	if (RegistryRetrieveULong(key, "CitadelVolumeLight", &value) == LH_OK)
	{
		g_citadellod.VolumeLight = value != 0;
	}
	if (RegistryRetrieveULong(key, "CitadelPeople", &value) == LH_OK)
	{
		g_citadellod.People = value != 0;
	}
	if (RegistryRetrieveULong(key, "RainSplash", &value) == LH_OK)
	{
		g_num_rainsplash = value;
	}
	double colourBoost = 0.0;
	if (RegistryRetrieveDouble(key, "LightBoost", &colourBoost) == LH_OK)
	{
		g_colour_boost = colourBoost;
	}
	if (RegistryRetrieveULong(LH3D_LEVEL_OF_DETAIL_SETUP_KEY, "Fog", &value) == LH_OK)
	{
		LH3DIsland::g_b_use_fog = value;
	}
	if (!in_game)
	{
		if (RegistryRetrieveULong(key, "Weather", &value) == LH_OK)
		{
			g_b_use_weather_system = value;
		}
		if (RegistryRetrieveULong(key, "Light", &value) == LH_OK)
		{
			g_b_dynamic_lighting_on_objects = value;
		}
		if (RegistryRetrieveULong(key, "FixeLand", &value) == LH_OK)
		{
			LH3DIsland::g_b_use_always_low_texture = !value;
		}
		if (RegistryRetrieveULong(key, "ShadowsOnObjects", &value) == LH_OK)
		{
			g_b_objects_cast_shadow = value;
		}
		if (RegistryRetrieveULong(LH3D_LEVEL_OF_DETAIL_SETUP_KEY, "UseHighTexture", &value) == LH_OK)
		{
			LH3DTexture::g_b_use_low_res = !value;
		}
		if (RegistryRetrieveULong(LH3D_LEVEL_OF_DETAIL_SETUP_KEY, "UseMultiLayerOnLandscape", &value) == LH_OK)
		{
			LH3DIsland::UseLowResTexture(!value);
		}
	}
}

void LH3DLevelOfDetail::UpdateFromRegistry(char* key, bool in_game, int detail_idx)
{
	unsigned long value;
	if (RegistryRetrieveULong(key, "maxdetailidx", &value) == LH_OK)
	{
		g_max_detail_idx = value;
	}
	else
	{
		g_max_detail_idx = LH3D_DETAIL_CUSTOM;
	}
	g_detail_idx = detail_idx;
	LH3DTech::g_level_of_detail = s_detail_settings.LevelOfDetail[detail_idx] / LH3D_LEVEL_OF_DETAIL_REGISTRY_UNITS;
	LH3DIsland::g_b_use_small_bump = s_detail_settings.UseSmallBump[detail_idx];
	if (LH3DRender::b_open)
	{
		if (LH3DIsland::g_b_use_small_bump)
		{
			LH3DIsland::CreateSmallBump();
		}
		else
		{
			LH3DIsland::ReleaseSmallBump();
		}
	}
	g_b_draw_clouds = s_detail_settings.DrawClouds[detail_idx];
	g_b_draw_clouds_shadow = s_detail_settings.DrawCloudShadows[detail_idx];
	g_water_tilling = s_detail_settings.WaterTiling[detail_idx] / LH3D_LEVEL_OF_DETAIL_WATER_TILING_UNITS;
	LH3DIsland::g_b_draw_reflection = s_detail_settings.LandReflections[detail_idx];
	g_citadellod.Reflections = s_detail_settings.CitadelReflections[detail_idx] != false;
	g_citadellod.Lightmaps = s_detail_settings.CitadelLightmaps[detail_idx] != false;
	g_citadellod.Glows = s_detail_settings.CitadelGlows[detail_idx] != false;
	g_citadellod.VolumeLight = s_detail_settings.CitadelVolumeLight[detail_idx] != false;
	g_citadellod.People = s_detail_settings.CitadelPeople[detail_idx] != false;
	g_num_rainsplash = s_detail_settings.RainSplashCount[detail_idx];
	g_colour_boost = 0.0f;
	LH3DIsland::g_b_use_fog = s_detail_settings.UseFog[detail_idx];
	if (!in_game)
	{
		g_b_use_weather_system = s_detail_settings.UseWeather[detail_idx];
		g_b_dynamic_lighting_on_objects = s_detail_settings.DynamicLighting[detail_idx];
		LH3DIsland::g_b_use_always_low_texture = s_detail_settings.AlwaysUseLowTexture[detail_idx];
		g_b_objects_cast_shadow = s_detail_settings.ObjectsCastShadows[detail_idx];
		LH3DTexture::g_b_use_low_res = s_detail_settings.UseLowResolution[detail_idx];
		LH3DIsland::UseLowResTexture(s_detail_settings.UseLowLandscapeResolution[detail_idx]);
	}
	if (g_detail_idx == LH3D_DETAIL_CUSTOM)
	{
		UpdateFromCustomRegistry(key, in_game);
	}
}

SmokyStuff* SmokyStuff::g_first = NULL;
float       SmokyStuff::g_dt = 1.0f;

SmokyStuff* SmokyStuff::Create(const LHPoint* pos, long type, float size, LH3DColor color)
{
	SmokyStuff* smoke = (SmokyStuff*)LH3DMem::AllocClear(sizeof(SmokyStuff));
	smoke->Sprites = LH3DSprite::Create(SMOKY_STUFF_PUFFS, true);
	smoke->Life = 1.0f;
	smoke->Type = type;
	smoke->Size = size;
	smoke->Color = color;
	for (int puffIndex = 0; puffIndex < SMOKY_STUFF_PUFFS; puffIndex++)
	{
		LH3DSprite* sprite = &smoke->Sprites[puffIndex];
		sprite->material = g_smoke_mat;
		sprite->Frame = SMOKY_STUFF_FRAME;
		sprite->pos.Set(Random(-size, size), Random(-size, size), Random(-size, size));
		sprite->SetRotation(Random(0.0f, TWO_PI));
		smoke->Directions[puffIndex].Set(Random(-size, size), size, Random(-size, size));
		if (smoke->Type != 0)
		{
			smoke->Directions[puffIndex].SetSize(size * SMOKY_STUFF_BURST_SPEED);
		}
		else
		{
			smoke->Directions[puffIndex].SetSize(Random(SMOKY_STUFF_MIN_SPEED, 1.0f) * size);
		}
		sprite->pos += LHPoint(pos);
	}
	smoke->Next = g_first;
	g_first = smoke;
	return smoke;
}

void SmokyStuff::Release()
{
	SmokyStuff* previous = NULL;
	SmokyStuff* smoke = g_first;
	while (smoke != this)
	{
		previous = smoke;
		smoke = smoke->Next;
	}
	if (previous != NULL)
	{
		previous->Next = Next;
	}
	else
	{
		g_first = Next;
	}
	LH3DMem::Free(this);
}

void SmokyStuff::Process()
{
	const bool32_t burst = Type != 0;
	if (burst)
	{
		Life -= g_dt / SMOKY_STUFF_BURST_LIFE;
	}
	else
	{
		Life -= g_dt * (1.0f / SMOKY_STUFF_LIFE);
	}
	if (Life <= 0.0f)
	{
		return;
	}
	float alpha;
	if (Life < SMOKY_STUFF_FADE_LIFE)
	{
		alpha = (Life / SMOKY_STUFF_FADE_LIFE) * 255.0f;
	}
	else
	{
		alpha = 255.0f;
	}
	unsigned long  colour;
	const bool32_t useBurstColour = Type != 0;
	if (useBurstColour)
	{
		colour = RGBA_SETALPHA(SMOKY_STUFF_BURST_COLOUR, (long)alpha);
	}
	else
	{
		colour = RGBA_SETALPHA(SMOKY_STUFF_COLOUR, (long)(Life * SMOKY_STUFF_ALPHA));
	}
	if (Color.GetColor() != SMOKY_STUFF_DEFAULT_COLOUR)
	{
		colour = RGBA_SETALPHA(Color.GetColor(), RGBA_GETALPHA(colour));
	}
	for (int puffIndex = 0; puffIndex < SMOKY_STUFF_PUFFS; puffIndex++)
	{
		LH3DSprite* sprite = &Sprites[puffIndex];
		sprite->colour = colour;
		sprite->angle = (Directions[puffIndex].x > Directions[puffIndex].z ? -1 : 1) * Life * SMOKY_STUFF_SPIN +
		                Directions[puffIndex].x;
		sprite->SetSize(((1.0f - Life) * 2.0f + 1.0f) * Size * 0.5f);
		sprite->pos += Directions[puffIndex] * g_dt;
		sprite->SetOffset(static_cast<long>(Life * SMOKY_STUFF_FRAMES));
		sprite->AddDrawing();
	}
}

void SmokyStuff::ProcessAll()
{
	g_dt = LH3DTech::GetGameTimeInc() / LH3D_MILLISECONDS_PER_SECOND;
	SmokyStuff* smoke;
	for (smoke = g_first; smoke != NULL; smoke = smoke->Next)
	{
		smoke->Process();
	}
	smoke = g_first;
	while (smoke != NULL)
	{
		SmokyStuff* dead = NULL;
		if (smoke->Life < 0.0f)
		{
			dead = smoke;
		}
		smoke = smoke->Next;
		if (dead != NULL)
		{
			dead->Release();
		}
	}
}

long          GlowVillager::g_count = 0;
LH3DSprite*   GlowVillager::g_sprite = NULL;
LH3DSprite*   GlowVillager::g_sp_type = NULL;
LH3DMaterial* GlowVillager::g_material = NULL;
long          GlowVillager::g_offset = 0;
LH3DObject*   GlowVillager::g_the_one = NULL;
int           GlowVillager::g_index = 0;
float         GlowVillager::g_scale = 1.0f;

void GlowVillager::AddGlow(LHPoint* pos, float size)
{
	if (g_sprite == NULL)
	{
		g_sprite = LH3DSprite::Create(GLOW_VILLAGER_MAX_GLOWS, true);
		for (int spriteIndex = 0; spriteIndex < GLOW_VILLAGER_MAX_GLOWS; spriteIndex++)
		{
			g_sprite[spriteIndex].SetOffset(g_offset);
			g_sprite[spriteIndex].material = g_smoke_additif_mat;
			g_sprite[spriteIndex].colour = GLOW_VILLAGER_COLOUR;
		}
		g_material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ,
		                                        Leash::GetTexture());
		g_material->Flags |= LH3DMaterial::FLAG_DOUBLE_SIDED;
		g_sp_type = LH3DSprite::Create(1, true);
		g_sp_type->Frame = GLOW_VILLAGER_HALO_FRAME;
		g_sp_type->material = g_material;
		g_sp_type->colour = GLOW_VILLAGER_HALO_COLOUR;
	}
	if (g_count >= GLOW_VILLAGER_MAX_GLOWS)
	{
		return;
	}
	LH3DSprite* sprite = &g_sprite[g_count];
	sprite->pos = *pos;
	sprite->SetSize(g_scale * size);
	sprite->AddDrawing();
	if (g_the_one == LH3DObject::g_current_object_in_draw)
	{
		float   scale = GLOW_VILLAGER_HALO_SCALE / LH3DTech::g_info_transform.HalfRes.x;
		LHPoint direction(&LH3DTech::g_camera.pos);
		direction.Sub(LHPoint(pos));
		g_sp_type->SetOffset(g_index + GLOW_VILLAGER_HALO_FRAME);
		g_sp_type->pos = *pos;
		g_sp_type->pos.y += size * GLOW_VILLAGER_HALO_HEIGHT;
		g_sp_type->SetSize(scale * direction.GetNorme() * 0.5f);
		g_sp_type->AddDrawing();
	}
	g_count++;
}

void GlowVillager::SetNewFrame()
{
	// BW1W120 00c383d4 BW1M119 011c27b0 (LHCombined Release)
	static long period = GLOW_VILLAGER_FRAME_PERIOD;
	g_count = 0;
	// BW1W120 00eb99ec BW1M119 011c27a8 (LHCombined Release)
	static long time = 0;
	time += LH3DTech::g_game_time_inc;
	if (time > period)
	{
		time %= period;
	}
	g_offset = (long)(time * (GLOW_VILLAGER_FRAMES / period));
}

static inline void SplitTileRow(uint8_t*& pageAlpha, uint8_t*& pageRgb, const uint8_t*& sourcePixel)
{
	for (int x = 0; x < LH3D_TOOLS_TILE_SIZE; x++)
	{
		*pageAlpha++ = sourcePixel[3];
		pageRgb[0] = sourcePixel[0];
		pageRgb[1] = sourcePixel[1];
		pageRgb[2] = sourcePixel[2];
		pageRgb += 3;
		sourcePixel += 4;
	}
}

void LH3DTools::BuildPaginationFromRawFile(int argc, char** argv)
{
	uint8_t* alphaPage = (uint8_t*)LH3DMem::AllocClear(LH3D_TOOLS_PAGE_SIZE * LH3D_TOOLS_PAGE_SIZE);
	uint8_t* rgbPage = (uint8_t*)LH3DMem::AllocClear(LH3D_TOOLS_PAGE_SIZE * LH3D_TOOLS_PAGE_SIZE * 3);
	uint8_t* tilePixels = (uint8_t*)LH3DMem::AllocClear(LH3D_TOOLS_TILE_SIZE * LH3D_TOOLS_TILE_SIZE * 4);
	char*    inputName = argv[1];
	uint32_t size;
	char     baseName[LH3D_TOOLS_TEXT_SIZE];
	char     tilePath[LH3D_TOOLS_TEXT_SIZE];
	LHFileLength(inputName, &size);
	if (size != LH3D_TOOLS_TILE_SIZE * LH3D_TOOLS_TILE_SIZE * 4)
	{
		return;
	}
	int baseNameLength = strlen(inputName) - LH3D_TOOLS_RAW_EXTENSION_LENGTH;
	int tileIndex = 0;
	while (true)
	{
		int            tileColumn = tileIndex & (LH3D_TOOLS_PAGE_TILES - 1);
		int            tileRow = (tileIndex / LH3D_TOOLS_PAGE_TILES) & (LH3D_TOOLS_PAGE_TILES - 1);
		uint8_t*       pageAlpha = alphaPage + (tileRow * LH3D_TOOLS_PAGE_SIZE + tileColumn) * LH3D_TOOLS_TILE_SIZE;
		uint8_t*       pageRgb = rgbPage + (tileRow * LH3D_TOOLS_PAGE_SIZE + tileColumn) * LH3D_TOOLS_TILE_SIZE * 3;
		const uint8_t* sourcePixel = tilePixels;
		strcpy(baseName, inputName);
		baseName[baseNameLength] = '\0';
		sprintf(tilePath, "%s%d.raw", baseName, tileIndex);
		LHFileLength(tilePath, &size);
		if (size == 0)
		{
			break;
		}
		LHLoadData(tilePath, tilePixels, LH3D_TOOLS_TILE_SIZE * LH3D_TOOLS_TILE_SIZE * 4, NULL);
		for (int y = 0; y < LH3D_TOOLS_TILE_SIZE; y++)
		{
			SplitTileRow(pageAlpha, pageRgb, sourcePixel);
			pageAlpha += LH3D_TOOLS_PAGE_SIZE - LH3D_TOOLS_TILE_SIZE;
			pageRgb += (LH3D_TOOLS_PAGE_SIZE - LH3D_TOOLS_TILE_SIZE) * 3;
		}
		tileIndex++;
	}
	strcpy(baseName, inputName);
	baseName[baseNameLength] = '\0';
	sprintf(tilePath, "%sa.raw", baseName);
	LHSaveData(tilePath, alphaPage, LH3D_TOOLS_PAGE_SIZE * LH3D_TOOLS_PAGE_SIZE, NULL);
	baseName[baseNameLength] = '\0';
	sprintf(tilePath, "%s.raw", baseName);
	LHSaveData(tilePath, rgbPage, LH3D_TOOLS_PAGE_SIZE * LH3D_TOOLS_PAGE_SIZE * 3, NULL);
	LH3DMem::Free(tilePixels);
	LH3DMem::Free(alphaPage);
	LH3DMem::Free(rgbPage);
}

LHPoint              FishRush::g_emergency(0.0f, 0.0f, 0.0f);
bool32_t             FishRush::g_b_er_valid = false;
FishRush*            FishRush::g_first = NULL;
FishRush::Challenge* FishRush::g_challenge = NULL;

Fish::~Fish()
{
	if (Sprite != NULL)
	{
		Sprite->Release();
	}
	Sprite = NULL;
}

bool32_t Fish::Draw(LHPoint* target)
{
	bool32_t inChallenge = ComputePos(target);
	Sprite->Draw();
	return inChallenge;
}

Fish::Fish(LHPoint* pos)
{
	Sprite = LH3DSprite::Create(1, true);
	Sprite->SetSize(Random(FISH_MIN_SIZE, FISH_MAX_SIZE));
	Sprite->SetOffset((long)Random(0.0f, FISH_SPRITE_FRAMES));
	Sprite->pos.SetNull();
	Sprite->material = g_mat_misc0;
	Sprite->angle = Random(0.0f, PI_F);
	Sprite->Horizontal = true;
	Frame = Random(0.0f, FISH_FRAMES);
	Pos.Set(Random(-FISH_SPREAD, FISH_SPREAD), Random(-FISH_DEPTH, 0.0f), Random(-FISH_SPREAD, FISH_SPREAD));
	Pos += LHPoint(pos);
	Sprite->pos = Pos;
	Angle = Random(-PI_F, PI_F);
	Speed = Random(FISH_MIN_SPEED, FISH_MAX_SPEED);
	TurnSpeed = (Random(-FISH_TURN_VARIATION, FISH_TURN_VARIATION) + 1.0f) * Speed * FISH_TURN_SPEED;
	Fear = 0.0f;
}

static inline void AdvanceFishAnimation(Fish* fish, float stepSeconds)
{
	fish->Frame += stepSeconds * fish->Speed * FISH_ANIMATION_SPEED;
	fish->Sprite->SetOffset((static_cast<long>(fish->Frame) & FISH_FRAME_MASK) + FISH_FIRST_FRAME);
	float unwrappedFrame = fish->Frame;
	fish->Frame = unwrappedFrame - (long)(unwrappedFrame * (1.0f / FISH_FRAMES)) * FISH_FRAMES;
}

bool32_t Fish::ComputePos(LHPoint* target)
{
	float movementScale = 1.0f;
	float stepSeconds = LH3DTech::GetGameTimeInc() / LH3D_MILLISECONDS_PER_SECOND;
	if (Fear != 0.0f)
	{
		Fear -= stepSeconds;
		if (Fear < 0.0f)
		{
			Fear = 0.0f;
		}
		movementScale = FISH_FEAR_SPEED;
		if (Fear < 1.0f)
		{
			float fearWeight = 1.0f - (1.0f - Fear);
			movementScale = LH3D_BLEND(1.0f, FISH_FEAR_SPEED, fearWeight);
		}
	}
	stepSeconds = min(stepSeconds, FISH_MAX_STEP);
	AdvanceFishAnimation(this, stepSeconds);
	Pos += LHPoint((float)cos(Angle) * Speed * stepSeconds * movementScale, 0.0f,
	               (float)sin(Angle) * Speed * stepSeconds * movementScale);
	LHPoint direction(cos(Angle), 0.0f, sin(Angle));
	LHPoint cross = direction ^ (LHPoint(target) - Pos);
	Angle += (cross.y < 0.0f ? 1.0f : -1.0f) * TurnSpeed * stepSeconds;
	WrapRef(Angle, 0.0f, TWO_PI);
	if (Angle > PI_F)
	{
		Angle -= TWO_PI;
	}
	Sprite->SetRotation(Angle);
	Sprite->pos = Pos;
	return FishRush::g_challenge != NULL && Pos.GetDistance2DSq(FishRush::g_challenge->Pos) <
	                                            FishRush::g_challenge->Radius * FishRush::g_challenge->Radius;
}

FishRush* FishRush::CollideWithFish(LHPoint* pos)
{
	for (FishRush* rush = g_first; rush != NULL; rush = rush->Next)
	{
		if (rush->Goal == NULL)
		{
			long activeFishCount = (long)(rush->Density * FISH_RUSH_MAX_FISH);
			for (long fishIndex = 0; fishIndex < activeFishCount; fishIndex++)
			{
				if (rush->Fishes[fishIndex]->Sprite->pos.GetDistance2DSq(*pos) <
				    FISH_RUSH_COLLIDE_RADIUS * FISH_RUSH_COLLIDE_RADIUS)
				{
					return rush;
				}
			}
		}
	}
	return NULL;
}

static inline void InitialiseCatchSplash(uint32_t circleIndex, const LHPoint* splash)
{
	GWater::g_circle[circleIndex].SetValid(true);
	GWater::g_circle[circleIndex].Pos.Set(*splash);
	GWater::g_circle[circleIndex].Growth = FISH_RUSH_SPLASH_GROWTH;
	GWater::g_circle[circleIndex].Age = 0;
	GWater::g_circle[circleIndex].Size = 1.0f;
	GWater::g_circle[circleIndex].Aspect = 1.0f;
	GWater::g_circle[circleIndex].Frame = FISH_RUSH_SPLASH_FRAME;
	GWater::g_circle[circleIndex].Angle = 0.0f;
	GWater::g_circle[circleIndex].Colour = FISH_RUSH_SPLASH_COLOUR;
	GWater::g_circle[circleIndex].AgeSpeed = 1.0f;
	GWater::g_count_activated_circle++;
}

void FishRush::DrawPreAll()
{
	FishRush* rush;
	for (rush = g_first; rush != NULL; rush = rush->Next)
	{
		if (rush->Goal != NULL)
		{
			rush->Goal->Count = 0;
		}
	}
	for (rush = g_first; rush != NULL; rush = rush->Next)
	{
		long       fishInChallenge = rush->Draw();
		Challenge* goal = rush->Goal;
		if (goal == NULL)
		{
			continue;
		}
		goal->Net->PreDraw();
		goal->Count += fishInChallenge;
		if (goal->Count < goal->Target || goal->Done)
		{
			continue;
		}
		goal->Time += LH3DTech::g_game_time_inc;
		if (goal->Time < goal->Duration)
		{
			continue;
		}
		goal->Done = true;
		goal->Net->Caught = true;
		for (FishRush* other = g_first; other != NULL; other = other->Next)
		{
			if (other->Goal == NULL || other->Goal != goal)
			{
				continue;
			}
			for (long fishIndex = 0; fishIndex < FISH_RUSH_MAX_FISH; fishIndex++)
			{
				LHPoint* splash = &other->Fishes[fishIndex]->Pos;
				for (uint32_t circleIndex = 0; circleIndex < GWATER_MAX_CIRCLES; circleIndex++)
				{
					if (GWater::g_circle[circleIndex].IsValid())
					{
						continue;
					}
					InitialiseCatchSplash(circleIndex, splash);
					break;
				}
			}
		}
	}
	for (rush = g_first; rush != NULL; rush = rush->Next)
	{
		if (rush->Goal != NULL && rush->Goal->Count < rush->Goal->Target)
		{
			rush->Goal->Time = 0;
		}
	}
	g_b_er_valid = false;
}

void FishRush::DrawPostAll()
{
	for (FishRush* rush = g_first; rush != NULL; rush = rush->Next)
	{
		if (rush->Goal != NULL)
		{
			rush->Goal->Net->Draw();
		}
	}
}

void FishRush::Challenge::Draw()
{
	if (LastFrame != LH3DRender::g_frame)
	{
		LastFrame = LH3DRender::g_frame;
	}
}

long FishRush::Draw()
{
	g_challenge = Goal;
	if (Goal != NULL)
	{
		Goal->Draw();
		if (Goal->Done)
		{
			return 0;
		}
	}
	LHPoint center = Center;
	float   distanceSquared = LH3DTech::g_camera.pos.GetDistanceSq(center);
	if (distanceSquared > FISH_RUSH_DRAW_DIST * FISH_RUSH_DRAW_DIST)
	{
		return 0;
	}
	LH3DColor colour(LH3D_COLOR_OPAQUE, LH3D_COLOR_OPAQUE, LH3D_COLOR_OPAQUE, LH3D_COLOR_OPAQUE);
	if (distanceSquared > FISH_RUSH_FADE_DIST * FISH_RUSH_FADE_DIST)
	{
		colour.a = (uint8_t)((1.0f - (distanceSquared - FISH_RUSH_FADE_DIST * FISH_RUSH_FADE_DIST) /
		                                 (FISH_RUSH_FADE_RANGE * FISH_RUSH_FADE_RANGE)) *
		                     255.0f);
	}
	TargetTime -= LH3DTech::GetGameTimeInc() / LH3D_MILLISECONDS_PER_SECOND;
	if (TargetTime < 0.0f)
	{
		LHPoint target(Random(-Radius, Radius), 0.0f, Random(-Radius, Radius));
		target += Center;
		TargetTime = LH3DMath::GetDistance(&Target, &target) * FISH_RUSH_TARGET_TIME;
		Target = target;
	}
	if (g_b_er_valid)
	{
		LHMatrix rotation;
		rotation.SetRotationY(Random(0.0f, TWO_PI));
		Target.Set(FISH_RUSH_ESCAPE_DIST, 0.0f, 0.0f);
		rotation.TransformPoint(Target);
		Target += Center;
	}
	long fishInChallenge = 0;
	long activeFishCount = (long)(Density * FISH_RUSH_MAX_FISH);
	for (long fishIndex = 0; fishIndex < activeFishCount; fishIndex++)
	{
		if (g_b_er_valid &&
		    g_emergency.GetDistanceSq(Fishes[fishIndex]->Pos) < FISH_RUSH_FEAR_RADIUS * FISH_RUSH_FEAR_RADIUS)
		{
			Fishes[fishIndex]->Fear = FISH_RUSH_FEAR_TIME;
			TargetTime = FISH_RUSH_FEAR_TIME;
			Fishes[fishIndex]->Angle =
				atan2(Fishes[fishIndex]->Pos.z - g_emergency.z, Fishes[fishIndex]->Pos.x - g_emergency.x);
		}
		Fishes[fishIndex]->Sprite->colour = colour.GetColor();
		fishInChallenge += Fishes[fishIndex]->Draw(&Target);
	}
	return fishInChallenge;
}

TemporaryShadow* TemporaryShadow::g_first = NULL;
RootsPile*       RootsPile::g_first = NULL;

TemporaryShadow::TemporaryShadow(LH3DObject* object)
{
	Next = g_first;
	g_first = this;
	Shadow = LH3DDynamicShadow::Create();
	Object = object;
	HumanShadowed = Object->IsHumanShadowed();
	Object->SetHumanShadowed(false);
	Disappear = Object->IsDisappear();
	Object->SetDisappear(false);
	Active = true;
}

TemporaryShadow::~TemporaryShadow()
{
	Shadow->Release();
	Shadow = NULL;
	Object->SetHumanShadowed(HumanShadowed);
	Object->SetDisappear(Disappear);
	Object = NULL;
}

void TemporaryShadow::DeleteThisOne(LH3DObject* object)
{
	if (g_first->Object == object)
	{
		TemporaryShadow* shadow = g_first;
		g_first = g_first->Next;
		delete shadow;
		return;
	}
	TemporaryShadow* previous = g_first;
	TemporaryShadow* shadow = g_first->Next;
	while (shadow != NULL && shadow->Object != object)
	{
		previous = shadow;
		shadow = shadow->Next;
	}
	if (shadow != NULL)
	{
		previous->Next = shadow->Next;
		delete shadow;
	}
}

void TemporaryShadow::UpdateAll()
{
	for (TemporaryShadow* shadow = g_first; shadow != NULL; shadow = shadow->Next)
	{
		if (shadow->Active)
		{
			shadow->Shadow->Prepare(shadow->Object);
		}
	}
}

RootsPile::RootsPile(const LHPoint& pos, float angle, float scale, long mesh)
{
	Init(pos, angle, scale, mesh);
}

RootsPile::RootsPile(LH3DObject* object, long mesh)
{
	LHPoint& size = object->GetMesh()->GetBoundingBox().size;
	float    scale = (size.Z() + size.X()) * object->scale * ROOTS_PILE_SIZE;
	Init(object->matrix.GetPos(), object->GetHeading(), scale, mesh);
}

void RootsPile::Init(const LHPoint& pos, float angle, float scale, long mesh)
{
	// BW1W120 00eb9a04 BW1M119 011c27a0 (LHCombined Release)
	static LH3DMesh* pileMesh = NULL;
	if (pileMesh == NULL)
	{
		pileMesh = LH3DMesh::GetPackedMesh(mesh);
	}
	Next = g_first;
	g_first = this;
	Object = LH3DObject::Create(LH3DObject::MORPHABLE);
	Object->SetMesh(pileMesh, NULL, NULL);
	Object->SetPosition(pos, angle, scale);
	Object->SetDynamicLighting(true);
	Object->UpdateMelting();
	Object->SetNeedSorting(false);
	TimeLeft = ROOTS_PILE_LIFE;
	SmokyStuff::Create(&pos, SMOKY_STUFF_TYPE_BURST, 1.0f, SMOKY_STUFF_DEFAULT_COLOUR);
}

RootsPile::~RootsPile()
{
	if (this == g_first)
	{
		g_first = Next;
	}
	else
	{
		RootsPile* previous = g_first;
		RootsPile* pile = previous->Next;
		while (pile != this)
		{
			previous = pile;
			pile = pile->Next;
		}
		previous->Next = Next;
	}
	Object->Release();
	Object = NULL;
}

void RootsPile::DrawAll()
{
	RootsPile* pile = g_first;
	while (pile != NULL)
	{
		LH3DObject* object = pile->Object;
		LH3DIsland::GetColorAndSpecular(&object->matrix.GetPos(), &object->color, &object->specular);
		long remainingMilliseconds = pile->TimeLeft;
		if (remainingMilliseconds <= ROOTS_PILE_FADE_TIME)
		{
			object->color = RGBA_SETALPHA(object->color, (long)(remainingMilliseconds * 255.0f / ROOTS_PILE_FADE_TIME));
			object->SetDrawWithGlobalAlpha(true);
		}
		pile->TimeLeft -= LH3DTech::g_game_time_inc;
		if (pile->TimeLeft <= 0)
		{
			RootsPile* dead = pile;
			pile = pile->Next;
			delete dead;
		}
		else
		{
			object->AddDrawing();
			pile = pile->Next;
		}
	}
}

SuperVillager* SuperVillager::g_first = NULL;

void SuperVillager::AddDrawing()
{
	LH3DObject::g_current_object_in_draw = Object;
	if (Object->GetMesh()->GetBoundingBox().CheckRegionOnScreen(Object))
	{
		Object->SetLod(SUPER_VILLAGER_LOD);
		Draw();
	}
}

void SuperVillager::ReleaseThisOne(LH3DAnimatedObject* object)
{
	SuperVillager* villager = g_first;
	while (villager != NULL && villager->Object != object)
	{
		villager = villager->Next;
	}
	if (villager != NULL)
	{
		villager->Release();
	}
}

// BW1W120 00ea9f30 BW1M119 011f1e24 (LHCombined Release)
LHPoint g_caca_intro(0.0f, 0.0f, 0.0f);
// BW1W120 00eb9a0c BW1M119 011f1e20 (LHCombined Release)
bool32_t g_b_caca_intro = false;

void SuperVillager::DrawAll()
{
	LHPoint        savedSun = LH3DTech::GetSun();
	SuperVillager* villager = g_first;
	LH3DTech::SetSun(DEFAULT_SUN);
	while (villager != NULL)
	{
		if (villager->AtIntro && g_b_caca_intro)
		{
			float scale = villager->Object->scale;
			villager->Object->SetPosition(g_caca_intro, villager->Object->GetHeading(), scale);
		}
		villager->AddDrawing();
		villager = villager->Next;
	}
	LH3DTech::SetSun(savedSun);
}

static inline void DrawSwimmingVillagerMesh(LH3DMesh* mesh)
{
	LH3DMesh::InitMatrixDrawing();
	for (int submeshIndex = 0; submeshIndex < mesh->SubmeshCount; submeshIndex++)
	{
		LH3DSubMesh* submesh = mesh->submeshes[submeshIndex];
		if ((submesh->GetLod() & LH3DMesh::g_current_lod) == 0)
		{
			continue;
		}
		submesh->DrawCutByPlane();
		LH3DMesh::UpdateMatrixDrawing(submesh->NumBones);
	}
}

void SuperVillager::Draw()
{
	if (Object == NULL)
	{
		return;
	}
	LH3DMesh::g_current_lod = SUPER_VILLAGER_LOD;
	LH3DIsland::GetColorAndSpecular(&Object->matrix.GetPos(), &Object->color, &Object->specular);
	float objectYaw = Object->y_angle;
	float objectHeading = angle_correct(objectYaw);
#if defined(VERSION_BW1WCI)
	if (Heading == SUPER_VILLAGER_UNSET_HEADING)
	{
		Heading = objectYaw;
	}
#endif
	Heading = angle_correct(Heading);
	LHMatrix worldMatrix = Object->matrix;
	if (Heading == objectHeading || NoSmoothing)
	{
		Heading = objectHeading;
	}
	else
	{
		float headingDelta = angle_correct(objectHeading - Heading);
		float elapsedSeconds = LH3DTech::GetGameTimeInc() / LH3D_MILLISECONDS_PER_SECOND;
		float turnStep = SUPER_VILLAGER_TURN_SPEED * elapsedSeconds;
		if (turnStep >= fabs(headingDelta))
		{
			Heading = objectHeading;
		}
		else
		{
			if (headingDelta > 0.0f)
			{
				Heading += turnStep;
			}
			else
			{
				Heading -= turnStep;
			}
			worldMatrix.RotateY(Heading - objectHeading);
		}
	}
	// BW1W120 00c383d8 BW1M119 011c2798 (LHCombined Release)
	static long blend_time = SUPER_VILLAGER_BLEND_TIME;
	if (LastAnim == NULL)
	{
		LastAnim = Object->CurrentAnim;
	}
	else if (LastAnim != Object->CurrentAnim)
	{
		Object->LastAnim = LastAnim;
		Object->LastCycleTime = LastCycleTime;
		Object->BlendTime = blend_time;
		LastAnim = Object->CurrentAnim;
		Object->BlendFactor = 1.0f;
	}
	else if ((Object->BlendTime -= LH3DTech::g_game_time_inc) < 0)
	{
		Object->BlendTime = 0;
	}
	else
	{
		Object->BlendFactor = (float)Object->BlendTime / blend_time;
	}
	LH3DObject::g_current_object_in_draw = Object;
	LH3DSubMesh::g_current_status = 0;
	LH3DPrimitive::g_current_index_primitive = 0;
	LH3DTech::g_current_matrix = &LH3DTech::g_local_to_clipping;
	bool32_t swimming = strcmp(Object->GetCurrentAnim()->name, SUPER_VILLAGER_SWIM_ANIM) == 0;
	LHMatrix localToClip;
	if (Object->BlendTime != 0 && !NoSmoothing)
	{
		LHMATRIX_MULTIPLY(localToClip, worldMatrix, LH3DTech::g_world_to_clipping);
		Object->CurrentAnim->CombineTransform(LH3DMesh::g_current_list_matrix, Object->CurrentCycleTime,
		                                      1.0f - Object->BlendFactor, true);
		Object->LastAnim->CombineTransform(LH3DMesh::g_current_list_matrix, Object->LastCycleTime, Object->BlendFactor,
		                                   false);
		LH3DAnim::FinishTransform(LH3DMesh::g_current_list_matrix, Object->mesh, localToClip);
	}
	else if (swimming)
	{
		Object->CurrentAnim->SetTransform(LH3DMesh::g_current_list_matrix, Object->mesh, Object->CurrentCycleTime,
		                                  Object->matrix);
	}
	else
	{
		LHMATRIX_MULTIPLY(localToClip, worldMatrix, LH3DTech::g_world_to_clipping);
		if (Object->CurrentAnim != NULL)
		{
			Object->CurrentAnim->SetTransform(LH3DMesh::g_current_list_matrix, Object->mesh, Object->CurrentCycleTime,
			                                  localToClip);
		}
		else
		{
			LH3DAnim::SetTransform(LH3DMesh::g_current_list_matrix, Object->mesh, localToClip);
		}
	}
	uint32_t specular = Object->specular;
	LH3DMesh::g_color = Object->color;
	LH3DMesh::g_specular = specular;
	LH3DTech::g_world_to_local.SetInverse(worldMatrix);
	if (swimming)
	{
		DrawSwimmingVillagerMesh(Object->Meshes[0]);
	}
	else
	{
		Object->Meshes[0]->Draw(true);
	}
	LH3DRender::g_b_need_tilling = false;
	LH3DRender::g_b_need_anim_uv = false;
	if (Eyes != NULL)
	{
		Eyes->Draw();
	}
	LastCycleTime = Object->CurrentCycleTime;
}

SuperVillager::SuperVillager()
{
	LastAnim = NULL;
	Next = g_first;
	g_first = this;
#if defined(VERSION_BW1WCI)
	Heading = SUPER_VILLAGER_UNSET_HEADING;
#else
	Heading = 0.0f;
#endif
	LastCycleTime = 0;
	Flags = 0;
	SavedMeshes[2] = NULL;
	SavedMeshes[1] = NULL;
	SavedMeshes[0] = NULL;
	Mesh = NULL;
}

SuperVillager::~SuperVillager()
{
	TemporaryShadow::DeleteThisOne(Object);
	Object->SetDontDraw(false);
	Object->BlendFactor = 0.0f;
	Object->BlendTime = 0;
	Object->LastCycleTime = 0;
	Object->LastAnim = NULL;
	Object = NULL;
	UnlinkEffect(g_first, this);
	if (Eyes != NULL)
	{
		delete Eyes;
		Eyes = NULL;
	}
	LastAnim = NULL;
	Next = NULL;
	Heading = 0.0f;
	LastCycleTime = 0;
	Flags = 0;
	SavedMeshes[2] = NULL;
	SavedMeshes[1] = NULL;
	SavedMeshes[0] = NULL;
	Mesh = NULL;
}

SuperVillager* SuperVillager::Create(LH3DAnimatedObject* object, long eyes, LH3DMesh* mesh)
{
	for (SuperVillager* villager = g_first; villager != NULL; villager = villager->Next)
	{
		if (villager->Object == object)
		{
			return NULL;
		}
	}
	SuperVillager* created = new SuperVillager;
	created->Object = object;
	created->Shadow = new TemporaryShadow(object);
	created->Shadow->Shadow->UseDefaultSun = true;
#if !defined(VERSION_BW1WCI)
	created->Heading = object->y_angle;
#endif
	created->UserData = NULL;
	created->SavedMeshes[0] = object->Meshes[0];
	created->SavedMeshes[1] = object->Meshes[1];
	created->SavedMeshes[2] = object->Meshes[2];
	if (mesh != NULL)
	{
		object->SetMesh(mesh, NULL, NULL);
	}
	created->Mesh = mesh;
	ExtraBone* bones = (ExtraBone*)object->Meshes[0]->GetExtraBoneData();
	if (bones != NULL && eyes != -1)
	{
		created->Eyes = new LH3DEye(bones, object, eyes);
	}
	else
	{
		created->Eyes = NULL;
	}
	return created;
}

void SuperVillager::Release()
{
	Object->Meshes[0] = SavedMeshes[0];
	Object->Meshes[1] = SavedMeshes[1];
	Object->Meshes[2] = SavedMeshes[2];
	if (Mesh != NULL)
	{
		Mesh->Release();
	}
	Mesh = NULL;
	delete this;
}

FallingRoot* FallingRoot::g_first = NULL;

void FallingRoot::Update()
{
	Time += LH3DTech::GetGameTimeInc() / LH3D_MILLISECONDS_PER_SECOND;
	if (Object->matrix.GetPos().y > GroundHeight)
	{
		Object->matrix.GetPos().y = StartHeight - Time * Time * FALLING_ROOT_GRAVITY;
		return;
	}
	Object->matrix.GetPos().y = GroundHeight;
	if (Time > FALLING_ROOT_LIFE)
	{
		delete this;
		return;
	}
	if (Time > FALLING_ROOT_FADE_START)
	{
		((LH3DColor&)Object->color).a =
			(uint8_t)((1.0f - (Time - FALLING_ROOT_FADE_START) / FALLING_ROOT_FADE_TIME) * 255.0f);
		Object->SetDrawWithGlobalAlpha(true);
	}
}

FallingRoot::FallingRoot(LH3DObject* object, int mesh)
{
	Next = g_first;
	g_first = this;
	Object = LH3DObject::Create(LH3DObject::STATIC);
	Object->SetMesh(LH3DMesh::GetPackedMesh(mesh), NULL, NULL);
	LH3DBoundingBox& box = object->GetMesh()->BoundingBox;
	float            scale = object->scale;
	scale = scale * box.size.X() * FALLING_ROOT_SIZE;
	Object->SetPosition(object->matrix.GetPos(), object->GetHeading(), scale);
	Object->matrix = object->matrix;
	Object->matrix.ScaleMatrixOnly(box.size.x * FALLING_ROOT_SIZE);
	Reset();
}

FallingRoot::~FallingRoot()
{
	UnlinkEffect(g_first, this);
	Object->Release();
	Object = NULL;
}

void FallingRoot::Reset()
{
	StartHeight = Object->matrix.GetPos().y;
	LH3DBoundingBox& box = Object->GetMesh()->BoundingBox;
	float            width = max(box.size.x, box.size.z);
	LHPoint          pos = Object->matrix.GetPos();
	float            size = width;
	float            scale = Object->scale;
	size *= scale;
	GroundHeight = LH3DIsland::GetAltitude(LH3DMapCoords(pos.X(), pos.Z())) + size / 10.0f;
	Time = 0.0f;
}

void FallingRoot::Draw()
{
	if (Object->IsDrawWithGlobalAlpha())
	{
		LH3DRender::g_b_active_g_alpha_ref = true;
		LH3DRender::g_alpha_ref = FALLING_ROOT_ALPHA_REFERENCE;
		Object->AddDrawing();
		LH3DRender::g_b_active_g_alpha_ref = false;
	}
	else
	{
		Object->AddDrawing();
	}
	LH3DIsland::GetColorAndSpecular(&Object->matrix.GetPos(), &Object->color, &Object->specular);
	Update();
}

InfluenceCircle* InfluenceCircle::g_first = NULL;
LH3DMaterial*    InfluenceCircle::g_material = NULL;
bool32_t         InfluenceCircle::g_b_valid[INFLUENCE_CIRCLE_PLAYER_COUNT] = {false};
LHPoint          InfluenceCircle::g_pos_inside_citadel(0.0f, 0.0f, 0.0f);
float            InfluenceCircle::g_yangle_inside_citadel = 0.0f;
float            InfluenceCircle::g_scale_inside_citadel = 1.0f;
LH3DColor        InfluenceCircle::g_players_color[INFLUENCE_CIRCLE_PLAYER_COUNT] = {
	LH3DColor(0xff, 0x46, 0x46, 0x00), //
	LH3DColor(0x47, 0xff, 0x54, 0x00), //
	LH3DColor(0xe3, 0x47, 0xff, 0x00), //
	LH3DColor(0x47, 0xf9, 0xff, 0x00), //
	LH3DColor(0xff, 0xfd, 0x47, 0x00), //
	LH3DColor(0x46, 0x64, 0xff, 0x00), //
	LH3DColor(0xff, 0xa2, 0x47, 0x00), //
	LH3DColor(0xff, 0xff, 0xff, 0x00), //
};

static inline void WriteInfluenceStripIndices(long*& index, long vertex)
{
	*index++ = vertex;
	*index++ = vertex + 3;
	*index++ = vertex + 4;
	*index++ = vertex;
	*index++ = vertex + 4;
	*index++ = vertex + 1;
	*index++ = vertex + 1;
	*index++ = vertex + 4;
	*index++ = vertex + 5;
	*index++ = vertex + 1;
	*index++ = vertex + 5;
	*index++ = vertex + 2;
}

InfluenceCircle::InfluenceCircle(long player, const LHPoint& pos, float radius)
{
	player &= INFLUENCE_CIRCLE_PLAYER_COUNT - 1;
	Next = g_first;
	g_first = this;
	Pos = pos;
	Radius = radius;
	Player = player;
	Dead = false;
	Alpha = 0xffffffff;
	float circumference = TWO_PI * Radius;
	Segments = (long)(circumference / INFLUENCE_CIRCLE_SEGMENT_LENGTH);
	Segments = max(INFLUENCE_CIRCLE_MIN_SEGMENTS, Segments);
	Segments = min(Segments, INFLUENCE_CIRCLE_MAX_SEGMENTS);
	long vertices = (Segments + 1) * INFLUENCE_CIRCLE_ROW_VERTICES;
	Report3D("InfluenceCircle: seg=%d vert=%d\n", Segments, vertices);
	Points = (LHPoint*)LH3DMem::AllocClear(vertices * sizeof(LHPoint));
	UVs = (float*)LH3DMem::AllocClear(vertices * 2 * sizeof(float));
	Colours = (unsigned long*)LH3DMem::AllocClear(vertices * sizeof(unsigned long));
	Indices = (long*)LH3DMem::AllocClear(Segments * INFLUENCE_CIRCLE_SEGMENT_INDICES * sizeof(long));
	Hidden = (bool32_t*)LH3DMem::AllocClear(vertices * sizeof(bool32_t));
	LHPoint*       point = Points;
	unsigned long* colour = Colours;
	long*          index = Indices;
	float*         uv = UVs;
	float          u = 0.0f;
	long           uRepeats = 1 - static_cast<long>(circumference * INFLUENCE_CIRCLE_U_SCALE);
	float          uStep = static_cast<float>(uRepeats) / Segments;
	float          v = 0.0f;
	float          altitude = LH3DIsland::GetAltitude(LH3DMapCoords(Pos.x, Pos.z));
	float          middle = altitude + INFLUENCE_CIRCLE_MIDDLE_HEIGHT;
	float          top = altitude + INFLUENCE_CIRCLE_TOP_HEIGHT;
	float          vStep = (float)min(INFLUENCE_CIRCLE_MAX_V, (long)(radius / INFLUENCE_CIRCLE_V_RADIUS)) / Segments;
	long           vertex = 0;
	for (long i = 0; i < Segments; i++)
	{
		float angle = i * TWO_PI / Segments;
		float x = (float)cos(angle) * Radius + pos.x;
		float z = (float)sin(angle) * Radius + pos.z;
		float height = LH3DIsland::GetAltitude(LH3DMapCoords(x, z)) - altitude;
		*point++ = LHPoint(x, height + altitude, z);
		*point++ = LHPoint(x, height + middle, z);
		*point++ = LHPoint(x, height + top, z);
		*colour++ = g_players_color[player].GetColor();
		*colour++ = g_players_color[player].GetColor();
		*colour++ = g_players_color[player].GetColor();
		*uv++ = u;
		*uv++ = v;
		*uv++ = u;
		*uv++ = v + INFLUENCE_CIRCLE_MIDDLE_V;
		*uv++ = u;
		*uv++ = v + INFLUENCE_CIRCLE_TOP_V;
		u += uStep;
		v += vStep;
		WriteInfluenceStripIndices(index, vertex);
		vertex += INFLUENCE_CIRCLE_ROW_VERTICES;
	}
	float x = Radius + pos.x;
	float z = pos.z;
	float height = LH3DIsland::GetAltitude(LH3DMapCoords(x, z)) - altitude;
	*point++ = LHPoint(x, height + altitude, z);
	*point++ = LHPoint(x, height + middle, z);
	*point = LHPoint(x, height + top, z);
	*colour++ = g_players_color[player].GetColor();
	*colour++ = g_players_color[player].GetColor();
	*colour = g_players_color[player].GetColor();
	*uv++ = u;
	*uv++ = v;
	*uv++ = u;
	*uv++ = v + INFLUENCE_CIRCLE_MIDDLE_V;
	*uv++ = u;
	*uv = v + INFLUENCE_CIRCLE_TOP_V;
	for (InfluenceCircle* other = Next; other != NULL; other = other->Next)
	{
		DeleteContact(this, other);
	}
}

InfluenceCircle::~InfluenceCircle()
{
	if (Points != NULL)
	{
		LH3DMem::Free(Points);
	}
	Points = NULL;
	if (Colours != NULL)
	{
		LH3DMem::Free(Colours);
	}
	Colours = NULL;
	if (Indices != NULL)
	{
		LH3DMem::Free(Indices);
	}
	Indices = NULL;
	if (UVs != NULL)
	{
		LH3DMem::Free(UVs);
	}
	UVs = NULL;
	if (Hidden != NULL)
	{
		LH3DMem::Free(Hidden);
	}
	Hidden = NULL;
	if (this == g_first)
	{
		g_first = Next;
		return;
	}
	InfluenceCircle* previous = g_first;
	InfluenceCircle* circle = previous->Next;
	while (circle != this)
	{
		previous = circle;
		circle = circle->Next;
	}
	previous->Next = circle->Next;
}

void InfluenceCircle::Reset()
{
	InfluenceCircle* circle = g_first;
	while (circle != NULL)
	{
		InfluenceCircle* dead = circle;
		circle = circle->Next;
		delete dead;
	}
	g_first = NULL;
}

static inline void UpdateInfluenceRowAlpha(InfluenceCircle* circle, uint32_t alpha)
{
	if (circle->Alpha != alpha && InfluenceCircle::g_b_valid[circle->Player])
	{
		circle->Alpha = alpha;
		for (long rowIndex = 0; rowIndex < circle->Segments + 1; rowIndex++)
		{
			if (!circle->Hidden[rowIndex])
			{
				circle->Colours[rowIndex * INFLUENCE_CIRCLE_ROW_VERTICES + 1] =
					RGBA_SETALPHA(circle->Colours[rowIndex * INFLUENCE_CIRCLE_ROW_VERTICES + 1], 0) | alpha;
			}
		}
	}
}

void InfluenceCircle::Draw(bool32_t world_space)
{
	InfluenceCircle* circle = g_first;
	uint32_t         alpha = INFLUENCE_CIRCLE_HIGH_ALPHA;
	if (world_space)
	{
		float height = LH3DTech::g_camera.pos.y;
		if (height <= INFLUENCE_CIRCLE_LOW_HEIGHT)
		{
			return;
		}
		if (height < INFLUENCE_CIRCLE_HIGH_HEIGHT)
		{
			alpha = (long)(((height - INFLUENCE_CIRCLE_LOW_HEIGHT) / INFLUENCE_CIRCLE_LOW_HEIGHT) *
			               INFLUENCE_CIRCLE_HIGH_ALPHA);
		}
	}
	else
	{
		alpha = INFLUENCE_CIRCLE_CITADEL_ALPHA;
	}
	if (g_material == NULL)
	{
		g_material =
			LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ, g_burn_texture);
		g_material->Flags |= LH3DMaterial::FLAG_DOUBLE_SIDED;
		g_material->Flags |= LH3DMaterial::FLAG_NEED_TILLING;
	}
	// BW1W120 00eb9a40 BW1M119 011c2790 (LHCombined Release)
	static long time = 0;
	time = (time + LH3DTech::GetGameTimeInc()) % INFLUENCE_CIRCLE_ANIM_PERIOD;
	alpha = RGBA_MAKE(0, 0, 0, alpha);
	LH3DRender::g_b_need_anim_uv = true;
	LH3DTech::g_current_matrix = &LH3DTech::g_local_to_clipping;
	LH3DRender::g_adu = time / INFLUENCE_CIRCLE_U_SPEED;
	LH3DRender::g_adv = -time / INFLUENCE_CIRCLE_V_SPEED;
	if (world_space)
	{
		LH3DTech::g_local_to_clipping.Set(LH3DTech::g_world_to_clipping);
	}
	else
	{
		LH3DTech::g_local_to_clipping.SetScale(g_scale_inside_citadel);
		LH3DTech::g_local_to_clipping.PostRotateY(g_yangle_inside_citadel);
		LH3DTech::g_local_to_clipping.PostTranslation(g_pos_inside_citadel);
		LH3DTech::g_local_to_clipping.PostMultiply(LH3DTech::g_world_to_clipping);
	}
	for (; circle != NULL; circle = circle->Next)
	{
		UpdateInfluenceRowAlpha(circle, alpha);
		LH3DTech::Draw3DWorldTriangle((circle->Segments + 1) * INFLUENCE_CIRCLE_ROW_VERTICES, circle->Points,
		                              (LH3DColor*)circle->Colours, circle->UVs, circle->Segments * 4, circle->Indices,
		                              g_material, true);
	}
	LH3DRender::g_b_need_anim_uv = false;
}

void InfluenceCircle::Add(long player, const LHPoint& position, float influence)
{
	new InfluenceCircle(player, position, influence);
	InfluenceCircle* circle = g_first;
	while (circle != NULL)
	{
		if (circle->Dead)
		{
			InfluenceCircle* dead = circle;
			circle = circle->Next;
			delete dead;
		}
		else
		{
			circle = circle->Next;
		}
	}
}

void InfluenceCircle::DeleteContact(InfluenceCircle* circle, InfluenceCircle* other)
{
	if (circle->Dead || other->Dead || circle->Player != other->Player)
	{
		return;
	}
	float distance = LH3DMath::GetDistance(&other->Pos, &circle->Pos);
	if (distance + circle->Radius < other->Radius)
	{
		circle->Dead = true;
		return;
	}
	if (distance + other->Radius < circle->Radius)
	{
		other->Dead = true;
		return;
	}
	circle->HideContact(other);
	other->HideContact(circle);
}

static inline void HideInfluenceRow(unsigned long*& colour, bool32_t* hidden)
{
	*colour = RGBA_SETALPHA(*colour, 0);
	colour++;
	*colour = RGBA_SETALPHA(*colour, 0);
	colour++;
	*colour = RGBA_SETALPHA(*colour, 0);
	colour++;
	*hidden = true;
}

void InfluenceCircle::HideContact(InfluenceCircle* other)
{
	unsigned long* colour = Colours;
	bool32_t*      hidden = Hidden;
	for (long segmentIndex = 0; segmentIndex < Segments; segmentIndex++)
	{
		float angle = segmentIndex * TWO_PI / Segments;
		float x = (float)cos(angle) * Radius + Pos.x;
		float z = (float)sin(angle) * Radius + Pos.z;
		if (other->Contains(x, z))
		{
			HideInfluenceRow(colour, hidden);
		}
		else
		{
			colour += 3;
		}
		hidden++;
	}
	float x = Radius + Pos.x;
	float z = Pos.z;
	if (other->Contains(x, z))
	{
		*colour++ = INFLUENCE_CIRCLE_HIDDEN_COLOUR;
		*colour++ = INFLUENCE_CIRCLE_HIDDEN_COLOUR;
		*colour = INFLUENCE_CIRCLE_HIDDEN_COLOUR;
		*hidden = true;
	}
}

bool32_t InfluenceCircle::Contains(float x, float z)
{
	return LHPoint(x, 0.0f, z).GetDistance2DSq(Pos) < Radius * Radius;
}

TouchMyEdge* TouchMyEdge::g_first = NULL;
bool32_t     TouchMyEdge::g_player_inside[INFLUENCE_CIRCLE_PLAYER_COUNT] = {false};
bool32_t     TouchMyEdge::g_b_init = false;
LHPoint      TouchMyEdge::g_last_pos(0.0f, 0.0f, 0.0f);
bool32_t     TouchMyEdge::g_b_collide = false;

TouchMyEdge::TouchMyEdge(LHPoint* pos, LH3DColor colour, float angle)
{
	LHPoint position = *pos;
	Colour = colour;
	Life = TOUCH_MY_EDGE_LIFE;
	Next = g_first;
	g_first = this;
	Sprites = LH3DSprite::Create(TOUCH_MY_EDGE_RINGS, true);
	for (long ringIndex = 0; ringIndex < TOUCH_MY_EDGE_RINGS; ringIndex++)
	{
		FirstGrowth[ringIndex] = true;
		Sprites[ringIndex].pos = position;
		Sprites[ringIndex].material = g_smoke_mat;
		Sprites[ringIndex].SetFrame(TOUCH_MY_EDGE_RING_FRAME);
		Sprites[ringIndex].SetSize(ringIndex * TOUCH_MY_EDGE_RING_SPACING);
		Sprites[ringIndex].angle = Random(0.0f, TWO_PI);
	}
	Matrix.SetRotationX(HALF_PI_F);
	Matrix.PostRotateY(angle);
	Matrix.PostTranslation(position);
}

TouchMyEdge::~TouchMyEdge()
{
	UnlinkEffect(g_first, this);
	if (Sprites != NULL)
	{
		Sprites->Release();
	}
	Sprites = NULL;
}

bool32_t TouchMyEdge::PreDraw()
{
	if ((Life -= LH3DTech::g_game_time_inc) < 0)
	{
		return true;
	}
	LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&TouchMyEdge::PostDraw,
	                                  LH3DTech::GetValueForZSorter(Pos), 0);
	return false;
}

void TouchMyEdge::PostDraw()
{
	float fade;
	if (Life < TOUCH_MY_EDGE_FADE_TIME)
	{
		fade = Life / 1000.0f;
	}
	else
	{
		fade = 1.0f;
	}
	float    dt = LH3DTech::GetGameTimeInc() / LH3D_MILLISECONDS_PER_SECOND;
	LHMatrix matrix = Matrix;
	matrix.PostMultiply(LH3DTech::g_world_to_clipping);
	float growth = dt * TOUCH_MY_EDGE_GROWTH;
	for (long ringIndex = 0; ringIndex < TOUCH_MY_EDGE_RINGS; ringIndex++)
	{
		LH3DSprite* sprite = &Sprites[ringIndex];
		float       size = sprite->Size;
		size += growth;
		if (size > TOUCH_MY_EDGE_MAX_SIZE)
		{
			FirstGrowth[ringIndex] = false;
			size -= (long)(size / TOUCH_MY_EDGE_MAX_SIZE) * TOUCH_MY_EDGE_MAX_SIZE;
		}
		Colour.a = (uint8_t)((1.0f - size / TOUCH_MY_EDGE_MAX_SIZE) * fade * 255.0f);
		Sprites[ringIndex].SetSize(size);
		Sprites[ringIndex].colour = Colour;
		Sprites[ringIndex].DrawSpecial1(&matrix);
	}
}

void TouchMyEdge::GetIntersect(InfluenceCircle* circle, LHPoint* intersect, LHPoint* inside, LHPoint* outside)
{
	if (inside->GetDistance2DSq(*outside) <= TOUCH_MY_EDGE_PRECISION)
	{
		*intersect = *inside;
		*intersect += LHPoint(outside);
		*intersect *= 0.5f;
		return;
	}
	LHPoint middle(inside);
	middle += LHPoint(outside);
	middle *= 0.5f;
	if (circle->Contains(middle.x, middle.z))
	{
		GetIntersect(circle, intersect, &middle, outside);
	}
	else
	{
		GetIntersect(circle, intersect, inside, &middle);
	}
}

InfluenceCircle* TouchMyEdge::GetCircle(LHPoint* from, LHPoint* to, long player)
{
	for (InfluenceCircle* circle = InfluenceCircle::g_first; circle != NULL; circle = circle->Next)
	{
		if (circle->Player != player)
		{
			continue;
		}
		if (circle->Contains(from->x, from->z))
		{
			if (!circle->Contains(to->x, to->z))
			{
				return circle;
			}
		}
		else if (circle->Contains(to->x, to->z))
		{
			return circle;
		}
	}
	return NULL;
}

static inline void FindInfluenceContainingPosition(const LHPoint& position, bool32_t* playerInside)
{
	for (InfluenceCircle* circle = InfluenceCircle::g_first; circle != NULL; circle = circle->Next)
	{
		if (circle->Contains(position.x, position.z))
		{
			playerInside[circle->Player] = true;
		}
	}
}

void TouchMyEdge::Check(LHPoint& pos)
{
	g_b_collide = false;
	LHPoint position = pos;
	position.y = 0.0f;
	bool32_t inside[INFLUENCE_CIRCLE_PLAYER_COUNT];
	memset(inside, 0, sizeof(inside));
	FindInfluenceContainingPosition(position, inside);
	if (g_b_init)
	{
		for (long playerIndex = 0; playerIndex < INFLUENCE_CIRCLE_PLAYER_COUNT; playerIndex++)
		{
			if (inside[playerIndex] == g_player_inside[playerIndex])
			{
				continue;
			}
			g_player_inside[playerIndex] = inside[playerIndex];
			InfluenceCircle* circle = GetCircle(&g_last_pos, &position, playerIndex);
			if (circle == NULL || !InfluenceCircle::g_b_valid[circle->Player])
			{
				continue;
			}
			LHPoint edge;
			if (circle->Contains(g_last_pos.x, g_last_pos.z))
			{
				GetIntersect(circle, &edge, &g_last_pos, &position);
			}
			else
			{
				GetIntersect(circle, &edge, &position, &g_last_pos);
			}
			float angle = LH3DMath::GetYAngle(&circle->Pos, &edge) + HALF_PI_F;
			float altitude = LH3DIsland::GetAltitude(LH3DMapCoords(edge.x, edge.z));
			edge.y = max(pos.y, altitude);
			new TouchMyEdge(&edge, InfluenceCircle::g_players_color[playerIndex], angle);
			g_b_collide = true;
		}
	}
	else
	{
		g_b_init = true;
		memcpy(g_player_inside, inside, sizeof(inside));
	}
	g_last_pos = position;
}

Eureka::Eureka(LHPoint* pos, wchar_t* text, float size, float opacity, LH3DColor* colour)
{
	memset(Text, 0, sizeof(Text));
	if (text != NULL)
	{
		wcsncpy(Text, text, EUREKA_TEXT_LENGTH - 1);
	}
	Colour = colour != NULL ? *colour : LH3DColor(0xff, 0xff, 0x00, 0xff);
	Size = size;
	Next = g_first;
	g_first = this;
	Sprite = LH3DSprite::Create(1, true);
	Sprite->pos = LHPoint(pos);
	Sprite->material = g_smoke_mat;
	Sprite->Frame = EUREKA_FRAME;
	Sprite->SetSize(Size);
	Opacity = opacity;
	Age = 0;
}

Eureka::~Eureka()
{
	Sprite->Release();
	Sprite = NULL;
	if (g_first == this)
	{
		g_first = Next;
		return;
	}
	Eureka* previous = g_first;
	Eureka* eureka = previous->Next;
	while (eureka != this)
	{
		previous = eureka;
		eureka = eureka->Next;
	}
	previous->Next = eureka->Next;
}

void Eureka::DrawAll()
{
	Eureka* eureka = g_first;
	while (eureka != NULL)
	{
		if (eureka->Draw())
		{
			Eureka* dead = eureka;
			eureka = eureka->Next;
			delete dead;
		}
		else
		{
			eureka = eureka->Next;
		}
	}
}

bool32_t Eureka::Draw()
{
	uint32_t elapsedMilliseconds = LH3DTech::g_game_time_inc;
	float    ageMilliseconds = (float)(Age += elapsedMilliseconds);
	if (ageMilliseconds >= EUREKA_LIFE)
	{
		return true;
	}
	float    spriteScale = (ageMilliseconds / EUREKA_LIFE + 1.0f) * Size;
	long     alpha = LH3D_COLOR_OPAQUE;
	uint32_t colour = LH3D_COLOR_WHITE;
	if (ageMilliseconds >= EUREKA_FADE_START)
	{
		alpha = (long)(((1.0f - (ageMilliseconds - EUREKA_FADE_START) / EUREKA_FADE_TIME) * 255.0f) * Opacity);
		colour = RGBA_MAKE(0xff, 0xff, 0xff, alpha);
	}
	Sprite->colour = colour;
	Sprite->Frame = 0;
	Sprite->pos.y += (elapsedMilliseconds * EUREKA_RISE_SPEED) * Size;
	Sprite->SetSize(spriteScale);
	if (Text[0] != L'\0')
	{
		LHPoint textPosition = Sprite->pos;
		textPosition.y += spriteScale * EUREKA_TEXT_HEIGHT;
		float screenX;
		float screenY;
		float screenDepth;
		if (LH3DTech::ProjectPoint(&textPosition, &screenX, &screenY, &screenDepth))
		{
			Colour.a = alpha > 0 ? (min(alpha, 0xff)) : 0;
			screenY -= EUREKA_TEXT_OFFSET;
			screenX -=
				GatheringText::GetGameFont(GAME_FONT_DEFAULT)->GetStringWidth(Text, wcslen(Text), EUREKA_TEXT_SIZE) *
				0.5f;
			LH3DColor shadow(0, 0, 0, alpha);
			GatheringText::GetGameFont(GAME_FONT_DEFAULT)
				->DrawTextRaw(Text, wcslen(Text), screenX + 1.0f, screenY + 1.0f, screenDepth, EUREKA_TEXT_SIZE,
			                  &shadow, true, NULL, 0.0f, EUREKA_TEXT_DEPTH);
			GatheringText::GetGameFont(GAME_FONT_DEFAULT)
				->DrawTextRaw(Text, wcslen(Text), screenX, screenY, screenDepth, EUREKA_TEXT_SIZE, &Colour, true, NULL,
			                  0.0f, EUREKA_TEXT_DEPTH);
		}
	}
	// BW1W120 00eb9a70 BW1M119 011c2788 (LHCombined Release)
	static LH3DObject* bulb = NULL;
	if (bulb == NULL)
	{
		bulb = LH3DObject::Create(LH3DObject::STATIC);
		bulb->SetMesh(LH3DMesh::GetPackedMesh(g_bulb_index), NULL, NULL);
		bulb->SetDynamicLighting(true);
	}
	{
		LHPoint pos = Sprite->pos;
		pos.y -= spriteScale * EUREKA_BULB_HEIGHT / EUREKA_BULB_SCALE;
		bulb->SetPosition(pos, 0.0f, spriteScale * (1.0f / EUREKA_BULB_SCALE));
	}
	long glow = (long)((float)fabs(cos(TWO_PI * EUREKA_BLINKS * Age / EUREKA_LIFE)) * 255.0f);
	bulb->SetColorSpecular(glow | 0xffffff00, 0);
	bulb->DrawWithClipping();
	Sprite->colour = RGBA_MAKE(0xff, 0xff, 0, (0xff - glow) / 2);
	Sprite->AddDrawing();
	return false;
}

Eureka* Eureka::g_first = NULL;

CheveauxDeFeu::CheveauxDeFeu(LHPoint* pos, LHPoint* dir, LH3DMaterial* material)
{
	Dir = *dir;
	Dir *= InverseSquareRoot(Dir.GetSquareNorm());
	Start = Dir;
	Start *= -CHEVEAUX_DE_FEU_RUN_UP;
	Start += LHPoint(pos);
	Pos = Start;
	Sprites = LH3DSprite::Create(CHEVEAUX_DE_FEU_SPRITES, true);
	for (long spriteIndex = 0; spriteIndex < CHEVEAUX_DE_FEU_SPRITES; spriteIndex++)
	{
		Sprites[spriteIndex].material = material;
		Sprites[spriteIndex].pos = Pos;
		LHPoint offset(Dir);
		offset *= -spriteIndex * CHEVEAUX_DE_FEU_SPACING;
		Sprites[spriteIndex].pos += offset;
		if (spriteIndex > CHEVEAUX_DE_FEU_LAST_FLAME)
		{
			Sprites[spriteIndex].SetFrame(CHEVEAUX_DE_FEU_SMOKE_FRAME);
			Sprites[spriteIndex].SetSize(
				((CHEVEAUX_DE_FEU_STREAK - spriteIndex) * CHEVEAUX_DE_FEU_SIZE_RANGE / (float)CHEVEAUX_DE_FEU_SPRITES +
			     CHEVEAUX_DE_FEU_MIN_SIZE) *
				CHEVEAUX_DE_FEU_SMOKE_SCALE);
		}
		else
		{
			Sprites[spriteIndex].SetFrame(CHEVEAUX_DE_FEU_FLAME_FRAME);
			Sprites[spriteIndex].SetSize((CHEVEAUX_DE_FEU_STREAK - spriteIndex) * CHEVEAUX_DE_FEU_SIZE_RANGE /
			                                 (float)CHEVEAUX_DE_FEU_SPRITES +
			                             CHEVEAUX_DE_FEU_MIN_SIZE);
		}
		Sprites[spriteIndex].angle = Random(0.0f, TWO_PI);
		Sprites[spriteIndex].colour =
			RGBA_MAKE(0xff, 0xff, 0xff, (CHEVEAUX_DE_FEU_STREAK - spriteIndex) * 0xff / CHEVEAUX_DE_FEU_SPRITES);
		if (spriteIndex == CHEVEAUX_DE_FEU_GLOW)
		{
			Sprites[spriteIndex].colour = RGBA_MAKE(0xff, 0xff, 0xff, CHEVEAUX_DE_FEU_GLOW_ALPHA);
			Sprites[spriteIndex].SetSize(CHEVEAUX_DE_FEU_GLOW_SIZE);
			Sprites[spriteIndex].pos = Pos;
		}
	}
	Sprites[CHEVEAUX_DE_FEU_STREAK].pos = Pos;
	LHPoint offset(Dir);
	offset *= -CHEVEAUX_DE_FEU_SPACING;
	Sprites[CHEVEAUX_DE_FEU_STREAK].pos += offset;
	Sprites[CHEVEAUX_DE_FEU_STREAK].angle = -EIGHTH_PI_F;
	Sprites[CHEVEAUX_DE_FEU_STREAK].colour = RGBA_MAKE(0xff, 0xff, 0xff, CHEVEAUX_DE_FEU_STREAK_ALPHA);
	Sprites[CHEVEAUX_DE_FEU_STREAK].SetFrame(CHEVEAUX_DE_FEU_STREAK_FRAME);
	Sprites[CHEVEAUX_DE_FEU_STREAK].SetShape(CHEVEAUX_DE_FEU_STREAK_SIZE, CHEVEAUX_DE_FEU_STREAK_ASPECT);
	State = CHEVEAUX_DE_FEU_STATE_RIDING;
	Time = 0;
	Arrived = false;
}

CheveauxDeFeu::~CheveauxDeFeu()
{
	Sprites->Release();
	Sprites = NULL;
}

void CheveauxDeFeu::AddDrawing()
{
	LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&CheveauxDeFeu::Draw,
	                                  LH3DTech::GetValueForZSorter(Pos), 0);
}

void CheveauxDeFeu::ComputePos(LHPoint* pos)
{
	float distance = CHEVEAUX_DE_FEU_SPEED * Time / LH3D_MILLISECONDS_PER_SECOND;
	if (distance > CHEVEAUX_DE_FEU_RUN_UP - CHEVEAUX_DE_FEU_STOP_SHORT)
	{
		Arrived = true;
		distance = CHEVEAUX_DE_FEU_RUN_UP - CHEVEAUX_DE_FEU_STOP_SHORT;
	}
	*pos = Start;
	const float offsetZ = Dir.z * distance;
	const float offsetY = Dir.y * distance;
	pos->x += Dir.x * distance;
	pos->y += offsetY;
	pos->z += offsetZ;
}

void CheveauxDeFeu::Draw()
{
	// BW1W120 00eb9a78 BW1M119 011c2780 (LHCombined Release)
	static long timer = 0;
	// BW1W120 00c383e0 BW1M119 011c2778 (LHCombined Release)
	static long stopTime = 500;
	// BW1W120 00c383e4 BW1M119 011c2770 (LHCombined Release)
	static long fadeTime = 1000;
	if (State == CHEVEAUX_DE_FEU_STATE_GONE)
	{
		return;
	}
	if (State != CHEVEAUX_DE_FEU_STATE_RIDING)
	{
		if (State == CHEVEAUX_DE_FEU_STATE_STOPPED)
		{
			if ((timer -= LH3DTech::g_game_time_inc) < 0)
			{
				State = CHEVEAUX_DE_FEU_STATE_FADING;
				timer = fadeTime;
			}
		}
		if (State == CHEVEAUX_DE_FEU_STATE_FADING)
		{
			// BW1W120 00c383e8 BW1M119 011c2768 (LHCombined Release)
			static long minAlpha = 50;
			Sprites->colour =
				RGBA_MAKE(0xff, 0xff, 0xff, (long)((float)timer / fadeTime * (0xff - minAlpha) + minAlpha));
			if ((timer -= LH3DTech::g_game_time_inc) < 0)
			{
				State = CHEVEAUX_DE_FEU_STATE_GONE;
			}
		}
		LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
		Sprites->Draw();
		Sprites->angle = Random(0.0f, TWO_PI);
		Sprites->Draw();
		Sprites->angle = Random(0.0f, TWO_PI);
		Sprites->Draw();
		LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
		return;
	}
	ComputePos(&Pos);
	if (Arrived)
	{
		State = CHEVEAUX_DE_FEU_STATE_STOPPED;
		timer = stopTime;
	}
	long spriteIndex;
	for (spriteIndex = 0; spriteIndex < CHEVEAUX_DE_FEU_SPRITES; spriteIndex++)
	{
		if (spriteIndex == CHEVEAUX_DE_FEU_STREAK)
		{
			Sprites[spriteIndex].angle +=
				LH3DTech::GetGameTimeInc() / CHEVEAUX_DE_FEU_STREAK_SPIN_TIME * PI_F * CHEVEAUX_DE_FEU_STREAK_SPIN;
		}
		Sprites[spriteIndex].pos = Pos;
		if (spriteIndex < CHEVEAUX_DE_FEU_GLOW)
		{
			LHPoint offset(Dir);
			offset *= -spriteIndex * CHEVEAUX_DE_FEU_SPACING;
			Sprites[spriteIndex].pos += offset;
			if (LH3DTech::g_game_time_inc != 0)
			{
				Sprites[spriteIndex].angle = Random(0.0f, TWO_PI);
				if (spriteIndex < CHEVEAUX_DE_FEU_LAST_FLAME)
				{
					Sprites[spriteIndex].SetSize(Random(-CHEVEAUX_DE_FEU_FLAME_JITTER, CHEVEAUX_DE_FEU_FLAME_JITTER) +
					                             (CHEVEAUX_DE_FEU_STREAK - spriteIndex) * CHEVEAUX_DE_FEU_SIZE_RANGE /
					                                 (float)CHEVEAUX_DE_FEU_SPRITES +
					                             CHEVEAUX_DE_FEU_MIN_SIZE);
				}
			}
		}
	}
	if (Time > CHEVEAUX_DE_FEU_NO_Z_TEST_TIME)
	{
		LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
	}
	for (spriteIndex = 0; spriteIndex < CHEVEAUX_DE_FEU_SPRITES; spriteIndex++)
	{
		Sprites[spriteIndex].Draw();
	}
	if (Time > CHEVEAUX_DE_FEU_NO_Z_TEST_TIME)
	{
		LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
	}
	Time += LH3DTech::g_game_time_inc;
	ComputePos(&grosse_merde_pos);
	LHPoint back(Dir);
	back *= CHEVEAUX_DE_FEU_CAMERA_DISTANCE;
	grosse_merde_pos -= back;
	grosse_merde_pos.y += CHEVEAUX_DE_FEU_CAMERA_HEIGHT;
}

void CheveauxDeFeu::GetSittingPos(LHPoint* pos)
{
	ComputePos(&Pos);
	*pos = Pos;
}

EvilOrAngel* EvilOrAngel::g_first = NULL;
LH3DAnim*    EvilOrAngel::g_list[EVIL_OR_ANGEL_ANIM_LAST] = {NULL};

EvilOrAngel::EvilOrAngel(LH3DObject* villager, long mesh, bool32_t child)
{
	villager->SetVisage(EVIL_OR_ANGEL_VISAGE);
	Next = g_first;
	g_first = this;
	Time = 0;
	Object = LH3DObject::Create(LH3DObject::ANIMATED);
	Object->SetNeedSorting(true);
	Object->SetPosition(villager->matrix.GetPos(), villager->y_angle, villager->scale);
	Object->SetMesh(LH3DMesh::GetPackedMesh(mesh), NULL, NULL);
	Object->SetDynamicLighting(true);
	LH3DAnim* anim = villager->GetCurrentAnim();
	if (strcmp(anim->name, "M_P_DEAD1") != 0)
	{
		if (Random(0.0f, 100.0f) < EVIL_OR_ANGEL_ANGEL_CHANCE)
		{
			Object->SetCurrentAnim(g_list[EVIL_OR_ANGEL_ANIM_ANGEL]);
		}
		else
		{
			Object->SetCurrentAnim(g_list[EVIL_OR_ANGEL_ANIM_EVIL]);
		}
		if (child)
		{
			Object->SetCurrentAnim(g_list[EVIL_OR_ANGEL_ANIM_ANGEL]);
		}
	}
	else
	{
		if (Random(0.0f, 100.0f) < EVIL_OR_ANGEL_ANGEL_CHANCE)
		{
			Object->SetCurrentAnim(g_list[EVIL_OR_ANGEL_ANIM_ANGEL_DEAD1]);
		}
		else
		{
			Object->SetCurrentAnim(g_list[EVIL_OR_ANGEL_ANIM_EVIL_DEAD1]);
		}
		if (child)
		{
			Object->SetCurrentAnim(g_list[EVIL_OR_ANGEL_ANIM_ANGEL_DEAD1]);
		}
	}
}

EvilOrAngel::~EvilOrAngel()
{
	if (Object != NULL)
	{
		Object->Release();
	}
	Object = NULL;
	if (g_first == this)
	{
		g_first = Next;
		return;
	}
	EvilOrAngel* previous = g_first;
	EvilOrAngel* evil = previous->Next;
	while (evil != NULL && evil != this)
	{
		previous = evil;
		evil = evil->Next;
	}
	previous->Next = Next;
}

void EvilOrAngel::DrawAll()
{
	EvilOrAngel* evil = g_first;
	while (evil != NULL)
	{
		if (evil->Draw())
		{
			EvilOrAngel* dead = evil;
			evil = evil->Next;
			delete dead;
		}
		else
		{
			evil = evil->Next;
		}
	}
}

bool32_t EvilOrAngel::Draw()
{
	Time += LH3DTech::g_game_time_inc;
	if (Time + EVIL_OR_ANGEL_END_MARGIN > Object->GetCurrentAnim()->Duration)
	{
		return true;
	}
	Object->SetCurrentCycleTime(Time);
	long alpha = EVIL_OR_ANGEL_ALPHA;
	long fadeStart = Object->GetCurrentAnim()->Duration - EVIL_OR_ANGEL_FADE_TIME;
	if (Time > fadeStart)
	{
		alpha = (long)((1.0f - (Time - fadeStart) / (float)EVIL_OR_ANGEL_FADE_TIME) * (float)EVIL_OR_ANGEL_ALPHA);
	}
	Object->SetDrawWithGlobalAlpha(true);
	Object->SetColorSpecular(RGBA_MAKE(0xff, 0xff, 0xff, alpha), 0);
	Object->AddDrawing();
	return false;
}

void ResetAllWhenLandscapeChange()
{
	memset(InfluenceCircle::g_b_valid, 0, sizeof(InfluenceCircle::g_b_valid));
}

DansLesNuages* DansLesNuages::g_first = NULL;
// BW1W120 00eb9a94 BW1M119 011f1dbc (LHCombined Release)
long MIN_TIME_DLN = 0;
// BW1W120 00c383ec BW1M119 011ceaa4 (LHCombined Release)
long MAX_TIME_DLN = DANS_LES_NUAGES_MAX_TIME;

bool32_t DansLesNuages::Draw()
{
	LHPoint pos;
	if (g_b_grosse_merde)
	{
		pos.Set(grosse_merde_foc);
		pos -= grosse_merde_pos;
		pos.SetLength(LH3DTech::GetNearClipping() + DANS_LES_NUAGES_DISTANCE);
		pos += grosse_merde_pos;
	}
	else
	{
		pos.Set(LH3DTech::GetCameraTarget());
		pos -= LHPoint(LH3DTech::GetCameraPosition());
		pos.SetLength(LH3DTech::GetNearClipping() + DANS_LES_NUAGES_DISTANCE);
		pos += LHPoint(LH3DTech::GetCameraPosition());
	}
	Time += LH3DTech::g_game_time_inc;
	if (Time > MAX_TIME_DLN)
	{
		return true;
	}
	long alpha = 0xff;
	if (Time > MIN_TIME_DLN)
	{
		alpha = (long)((1.0f - (float)(Time - MIN_TIME_DLN) / (MAX_TIME_DLN - MIN_TIME_DLN)) * 255.0f);
	}
	uint32_t    colour = RGBA_MAKE(0xff, 0xff, 0xff, alpha);
	float       step = LH3DTech::GetGameTimeInc() / DANS_LES_NUAGES_FRAME_TIME;
	LH3DSprite* sprite = Sprites;
	for (long spriteIndex = 0; spriteIndex < DANS_LES_NUAGES_SPRITES; spriteIndex++, sprite++)
	{
		Frames[spriteIndex] += step;
		if (Frames[spriteIndex] > DANS_LES_NUAGES_FRAMES - 1)
		{
			Frames[spriteIndex] = 0.0f;
		}
		sprite->SetSize((LH3DTech::GetNearClipping() + DANS_LES_NUAGES_DISTANCE) * DANS_LES_NUAGES_SIZE);
		sprite->pos = pos;
		sprite->pos += Offsets[spriteIndex];
		sprite->SetOffset((long)Frames[spriteIndex] & (DANS_LES_NUAGES_FRAMES - 1));
		sprite->colour = colour;
		sprite->AddDrawing();
	}
	return false;
}

DansLesNuages::DansLesNuages()
{
	Time = 0;
	Next = g_first;
	g_first = this;
	Sprites = LH3DSprite::Create(DANS_LES_NUAGES_SPRITES, true);
	for (long spriteIndex = 0; spriteIndex < DANS_LES_NUAGES_SPRITES; spriteIndex++)
	{
		Offsets[spriteIndex].SetNull();
		Frames[spriteIndex] = Random(0.0f, DANS_LES_NUAGES_FRAMES - 1);
		Sprites[spriteIndex].material = g_smoke_mat;
	}
}

DansLesNuages::~DansLesNuages()
{
	if (g_first == this)
	{
		g_first = Next;
		return;
	}
	DansLesNuages* previous = g_first;
	DansLesNuages* clouds = previous->Next;
	while (clouds != this)
	{
		previous = clouds;
		clouds = clouds->Next;
	}
	previous->Next = Next;
}

void DansLesNuages::DrawAll()
{
	DansLesNuages* clouds = g_first;
	while (clouds != NULL)
	{
		if (clouds->Draw())
		{
			DansLesNuages* dead = clouds;
			clouds = clouds->Next;
			delete dead;
		}
		else
		{
			clouds = clouds->Next;
		}
	}
}

void ScriptedScreenShot::Request(Shot* shot, bool32_t fullscreen, LHPoint* pos, LHPoint* foc)
{
	g_b_do_it = true;
	g_b_fullscreen = fullscreen;
	g_b_fullscreen_ready = false;
	if (shot->Half < 0 || shot->Half > 1)
	{
		shot->Half = 0;
	}
	if (shot->Thumbnail < 0 || shot->Thumbnail > SCRIPTED_SCREEN_SHOT_THUMBNAILS - 1)
	{
		shot->Thumbnail = 0;
	}
	g_info = *shot;
	Process();
}

void LH3DTools::AnimationViewer()
{
	LHSys.screen.Open(LH3D_TOOLS_VIEWER_SIZE, LH3D_TOOLS_VIEWER_SIZE, LH3D_TOOLS_VIEWER_DEPTH);
	LH3DMesh::CreatePack();
	LH3DAnim::CreatePack();
	if (LHSys.keyboard.CurrentKey == KB_ESC)
	{
		return;
	}
	while (!LHSys.Terminate)
	{
	}
}

void NewCollide::Obj::Draw(int) {}

NewCollide::DeleteCallback NewCollide::g_collide_del_callback = NULL;

void NewCollide::Obj::CreateList()
{
	int      segmentCount;
	float    majorLength;
	float    minorRadius;
	bool32_t alongX;
	if (BoundingBox.x > BoundingBox.z)
	{
		segmentCount = (int)(BoundingBox.x / BoundingBox.z);
		majorLength = BoundingBox.x * 2;
		minorRadius = BoundingBox.z;
		alongX = true;
	}
	else
	{
		segmentCount = (int)(BoundingBox.z / BoundingBox.x);
		majorLength = BoundingBox.z * 2;
		minorRadius = BoundingBox.x;
		alongX = false;
	}
	segmentCount++;
	IteratorList = new List(segmentCount);
	LHMatrix matrix;
	matrix.SetRotationY(angle);
	matrix.PostTranslation(position);
	float segmentSpacing = majorLength / segmentCount;
	for (int segmentIndex = 0; segmentIndex < segmentCount; segmentIndex++)
	{
		LHPoint segmentCenter;
		if (alongX)
		{
			segmentCenter.Set((segmentIndex + 0.5f) * segmentSpacing - majorLength * 0.5f, 0.0f, 0.0f);
		}
		else
		{
			segmentCenter.Set(0.0f, 0.0f, (segmentIndex + 0.5f) * segmentSpacing - majorLength * 0.5f);
		}
		matrix.TransformPoint(segmentCenter);
		IteratorList->Add(new Obj(minorRadius, &segmentCenter));
	}
}

static inline bool32_t CollidesWithChild(const NewCollide::List* children, NewCollide::Obj* probe)
{
	for (int objectIndex = 0; objectIndex < children->count; objectIndex++)
	{
		if (children->objs[objectIndex]->Collide(probe))
		{
			return true;
		}
	}
	return false;
}

bool32_t NewCollide::Obj::Collide(Obj* other)
{
	float dx = position.x - other->position.x;
	float dz = position.z - other->position.z;
	if (dx * dx + dz * dz > other->radius * radius * 2 + other->r2 + r2)
	{
		return false;
	}
	List* ownChildren = IteratorList;
	if (ownChildren == NULL)
	{
		List* otherChildren = other->IteratorList;
		if (otherChildren == NULL)
		{
			return true;
		}
		return CollidesWithChild(otherChildren, this);
	}
	if (other->IteratorList == NULL)
	{
		return CollidesWithChild(ownChildren, other);
	}
	for (int objectIndex = 0; objectIndex < IteratorList->count; objectIndex++)
	{
		Obj*  ownChild = IteratorList->objs[objectIndex];
		List* otherChildren = other->IteratorList;
		if (CollidesWithChild(otherChildren, ownChild))
		{
			return true;
		}
	}
	return false;
}

NewCollide::List::~List()
{
	if (objs != NULL)
	{
		for (int objectIndex = 0; objectIndex < count; objectIndex++)
		{
			delete objs[objectIndex];
		}
		LH3DMem::Free(objs);
		objs = NULL;
	}
	size = 0;
	count = 0;
}

NewCollide::List::List(long initial_size)
{
	size = initial_size;
	count = 0;
	objs = (Obj**)LH3DMem::AllocClear(initial_size * sizeof(Obj*));
}

void NewCollide::List::IncreaseSize()
{
	Obj** expandedObjects = (Obj**)LH3DMem::AllocClear(size * 2 * sizeof(Obj*));
	memcpy(expandedObjects, objs, size * sizeof(Obj*));
	size *= 2;
	LH3DMem::Free(objs);
	objs = expandedObjects;
}

NewCollide::NewCollide(LH3DObject* object) : obj(NULL)
{
	LH3DMesh* mesh = object->GetMesh();
	LHPoint   centre = mesh->BoundingBox.centre;
	object->matrix.TransformPoint(centre);
	centre.y = 0.0f;
	float width = object->scale * mesh->BoundingBox.size.X();
	float depth = object->scale * mesh->BoundingBox.size.Z();
	if (width < NEW_COLLIDE_MIN_SIZE)
	{
		width = NEW_COLLIDE_MIN_SIZE;
	}
	if (depth < NEW_COLLIDE_MIN_SIZE)
	{
		depth = NEW_COLLIDE_MIN_SIZE;
	}
	if (width > depth)
	{
		if (width / depth > NEW_COLLIDE_MAX_RATIO)
		{
			obj = new Obj(&centre, width, depth, object->GetHeading());
		}
		else
		{
			obj = new Obj(width, &centre);
		}
	}
	else
	{
		if (depth / width > NEW_COLLIDE_MAX_RATIO)
		{
			obj = new Obj(&centre, width, depth, object->GetHeading());
		}
		else
		{
			obj = new Obj(depth, &centre);
		}
	}
}

NewCollide::NewCollide(LHPoint* position, float radius)
{
	LHPoint centre = *position;
	centre.y = 0.0f;
	obj = new Obj(radius, &centre);
}

void LH3DArena::ComputeLight()
{
	if (g_b_end_sequence)
	{
		float light = (float)LHSys.mouse.DefaultPos.Y() / LH3DTech::g_info_transform.resolution.y;
		g_b_end_sequence_dark = 1.0f - light;
		long     level = (long)(light * 255.0f);
		uint32_t colour = RGBA_MAKE(level, level, level, LH3D_COLOR_OPAQUE);
		for (int darknessIndex = 0; darknessIndex < LAND_CELL_MAX_DARKNESS + 1; darknessIndex++)
		{
			LandCell::g_darkness_to_color[darknessIndex] = colour;
		}
	}
}

LH3DSprite*   HowManyPeople::g_sprites = NULL;
long          HowManyPeople::g_count = 0;
int           HowManyPeople::g_time = 0;
LH3DMaterial* HowManyPeople::g_material = NULL;
int           HowManyPeople::g_alpha = LH3D_COLOR_OPAQUE;
// BW1W120 00c383f4 BW1M119 011ceaac (LHCombined Release)
float   caca_scale = 1.0f;
LHPoint HowManyPeople::g_dir(1.0f, 0.0f, 0.0f);

void HowManyPeople::KnockKnock()
{
	if (g_time != 0)
	{
		if (g_time <= HOW_MANY_PEOPLE_FADE_OUT)
		{
			if (g_time < HOW_MANY_PEOPLE_FADE_TIME)
			{
				g_time = HOW_MANY_PEOPLE_TIME - g_time;
			}
			else
			{
				g_time = HOW_MANY_PEOPLE_FADE_OUT;
			}
		}
	}
	else
	{
		g_time = HOW_MANY_PEOPLE_TIME;
	}
}

void HowManyPeople::Process()
{
	if (g_time == 0)
	{
		return;
	}
	g_time -= LH3DTech::g_game_time_inc;
	if (g_time < 0)
	{
		g_time = 0;
	}
	if (g_time > HOW_MANY_PEOPLE_FADE_TIME)
	{
		if (g_time > HOW_MANY_PEOPLE_FADE_OUT)
		{
			g_alpha = (int)(255.0f - (g_time - HOW_MANY_PEOPLE_FADE_OUT) * 255.0f / HOW_MANY_PEOPLE_FADE_TIME);
		}
		else
		{
			g_alpha = LH3D_COLOR_OPAQUE;
		}
	}
	else
	{
		g_alpha = (int)(g_time * 255.0f / HOW_MANY_PEOPLE_FADE_TIME);
	}
	g_dir.Set(1.0f, 0.0f, 0.0f);
	LH3DTech::g_camera_to_world.TransformVector(g_dir);
	caca_scale = g_alpha * (1.0f / 255.0f);
}

void HowManyPeople::Draw(long max_people, long people, LHPoint* pos)
{
	if (g_time == 0 && people != HOW_MANY_PEOPLE_ALL)
	{
		return;
	}
	if (max_people > g_count)
	{
		if (g_material == NULL)
		{
			g_material =
				LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_TEXTURED_CHROMA_ALPHA, g_tex_misc0);
			g_material->Flags |= LH3DMaterial::FLAG_DOUBLE_SIDED;
			g_material->AlphaReference = HOW_MANY_PEOPLE_ALPHA_REFERENCE;
		}
		if (g_sprites != NULL)
		{
			g_sprites->Release();
			g_sprites = NULL;
		}
		g_sprites = LH3DSprite::Create(max_people, true);
		g_count = max_people;
		for (int spriteIndex = 0; spriteIndex < g_count; spriteIndex++)
		{
			g_sprites[spriteIndex].material = g_material;
			g_sprites[spriteIndex].SetFrame(HOW_MANY_PEOPLE_FRAME);
			g_sprites[spriteIndex].SetSize(HOW_MANY_PEOPLE_SIZE);
		}
	}
	// BW1W120 00c383f8 BW1M119 011c2760 (LHCombined Release)
	static float spacing = HOW_MANY_PEOPLE_SPACING;
	LHPoint      start = g_dir;
	start *= -max_people * 0.5f;
	start += LHPoint(pos);
	for (int spriteIndex = 0; spriteIndex < max_people; spriteIndex++)
	{
		LHPoint offset = g_dir;
		offset *= spriteIndex / spacing;
		LH3DSprite* sprite = &g_sprites[spriteIndex];
		if (people == HOW_MANY_PEOPLE_ALL)
		{
			sprite->colour = HOW_MANY_PEOPLE_COLOUR_IN;
		}
		else if (spriteIndex >= people)
		{
			sprite->colour = HOW_MANY_PEOPLE_COLOUR_OUT;
		}
		else
		{
			sprite->colour = HOW_MANY_PEOPLE_COLOUR_IN;
		}
		if (people == HOW_MANY_PEOPLE_ALL)
		{
			g_sprites[spriteIndex].colour = HOW_MANY_PEOPLE_COLOUR_ALL;
			g_sprites[spriteIndex].SetSize(1.0f / spacing);
		}
		else
		{
			g_sprites[spriteIndex].SetSize(caca_scale / spacing);
		}
		sprite->pos = start;
		sprite->pos += offset;
		sprite->Draw();
	}
}

FishRush::PaulNet::PaulNet(LHPoint* pos, float radius)
{
	Pos = *pos;
	Object = LH3DObject::Create(LH3DObject::STATIC);
	Mesh = LH3DMesh::CreateFromHD(FISH_RUSH_NET_MESH_PATH, 0);
	Object->SetDynamicLighting(true);
	Object->SetMesh(Mesh, NULL, NULL);
	Phase = 0.0f;
	for (long segmentIndex = 0; segmentIndex < FISH_RUSH_NET_SEGMENTS; segmentIndex++)
	{
		float angle = segmentIndex * TWO_PI / FISH_RUSH_NET_SEGMENTS;
		Points[segmentIndex].Set(radius * (float)cos(angle), 0.0f, radius * (float)sin(angle));
		Points[segmentIndex] += LHPoint(pos);
		Bob[segmentIndex] = 0.0f;
	}
	Caught = false;
	Size = 1.0f;
}

FishRush::PaulNet::~PaulNet()
{
	Object->Release();
	Object = NULL;
	Mesh->Release();
	Mesh = NULL;
}

static inline float GetNetSegmentBob(long segmentIndex, float phase)
{
	return (float)cos(segmentIndex * segmentIndex + phase) * FISH_RUSH_NET_BOB;
}

void FishRush::PaulNet::Draw()
{
	for (long segmentIndex = 0; segmentIndex < FISH_RUSH_NET_SEGMENTS; segmentIndex++)
	{
		LHPoint pos = Points[segmentIndex];
		pos.y += GetNetSegmentBob(segmentIndex, Phase);
		Object->SetPosition(pos, 0.0f, 1.0f);
		Object->DrawCutByPlane();
	}
}

void FishRush::PaulNet::PreDraw()
{
	float dt = LH3DTech::GetGameTimeInc() / LH3D_MILLISECONDS_PER_SECOND;
	if (Caught && Size != 0.0f)
	{
		Size -= dt * FISH_RUSH_NET_SHRINK_SPEED;
		if (Size < 0.0f)
		{
			Size = 0.0f;
		}
		float radius = Size * FISH_RUSH_NET_RADIUS + 1.0f;
		for (long segmentIndex = 0; segmentIndex < FISH_RUSH_NET_SEGMENTS; segmentIndex++)
		{
			float angle = segmentIndex * TWO_PI / FISH_RUSH_NET_SEGMENTS;
			Points[segmentIndex].Set(radius * cosf(angle), 0.0f, radius * sinf(angle));
			Points[segmentIndex] += Pos;
			Bob[segmentIndex] = 0.0f;
		}
	}
	Phase += dt * FISH_RUSH_NET_SPEED;
	LHPlane plane;
	plane.Normal.Set(0.0f, -1.0f, 0.0f);
	plane.Distance = 0.0f;
	UpdateClippingPlane(&plane);
	for (long drawSegmentIndex = 0; drawSegmentIndex < FISH_RUSH_NET_SEGMENTS; drawSegmentIndex++)
	{
		LHPoint pos = Points[drawSegmentIndex];
		float   bob = GetNetSegmentBob(drawSegmentIndex, Phase);
		pos.y += bob;
		Bob[drawSegmentIndex] = bob;
		Object->SetPosition(pos, 0.0f, 1.0f);
		Object->DrawCutByPlane();
	}
	plane.Normal.Set(0.0f, 1.0f, 0.0f);
	plane.Distance = 0.0f;
	UpdateClippingPlane(&plane);
}

GWater::Circle GWater::g_circle[GWATER_MAX_CIRCLES];
float          GWater::g_speed = 0.0f;
LH3DSprite*    GWater::g_sprite_circle = NULL;
long           GWater::g_count_activated_circle = 0;

#ifndef VERSION_BW1W100
void GWater::Process(LHPoint* pos)
{
	// BW1W120 00ea9ed0 BW1M119 011e3d80 (LHCombined Release)
	static LHPoint origin(0.0f, 0.0f, 0.0f);
	Time += LH3DTech::g_game_time_inc;
	if (pos->y < GWATER_TOUCH_HEIGHT && Time > GWATER_TOUCH_PERIOD)
	{
		AddPlouf(pos);
		Time = 0;
	}
	else if (Touching && pos->y > GWATER_TOUCH_HEIGHT)
	{
		Touching = false;
		State = GWATER_STATE_NONE;
	}
}

static inline float GetWakeTrailLength(float dx, float dz)
{
	float length = SquareRoot(dx * dx + dz * dz) * GWATER_PLOUF_TRAIL_WIDTH;
	if (length < GWATER_PLOUF_MIN_SIZE)
	{
		length = GWATER_PLOUF_MIN_SIZE;
	}
	return length;
}

void GWater::AddPlouf(LHPoint* pos)
{
	for (uint32_t slotIndex = 0; slotIndex < GWATER_MAX_PLOUFS; slotIndex++)
	{
		if (Actives[slotIndex])
		{
			continue;
		}
		Actives[slotIndex] = true;
		switch (State)
		{
		case GWATER_STATE_NONE:
			Types[slotIndex] = GWATER_PLOUF_TYPE_SPLASH;
			State = GWATER_STATE_SPLASH;
			Sprites[slotIndex].pos.Set(pos->x, 0.0f, pos->z);
			SetPlouf(pos);
			break;
		case GWATER_STATE_SPLASH:
			Actives[Last] = false;
			State = GWATER_STATE_TRAIL_STARTED;
			Types[slotIndex] = GWATER_PLOUF_TYPE_TRAIL_ALONE;
			Trails[slotIndex].Start.Set(LastPos);
			Trails[slotIndex].End.Set(pos->x, 0.0f, pos->z);
			{
				LHPoint middle(Trails[slotIndex].Start);
				middle.Add(Trails[slotIndex].End);
				middle.Mul(0.5f);
				Sprites[slotIndex].pos.Set(middle);
				float dz = Trails[slotIndex].Start.z - Trails[slotIndex].End.z;
				float dx = Trails[slotIndex].Start.x - Trails[slotIndex].End.x;
				float length = GetWakeTrailLength(dx, dz);
				Lengths[slotIndex] = length;
				Sprites[slotIndex].SetRotation(LH3DMath::GetYAngle(&Trails[slotIndex].Start, &Trails[slotIndex].End));
				Sprites[slotIndex].SetShapeOnly(1.0f, 1.0f / length);
			}
			break;
		case GWATER_STATE_TRAIL_STARTED:
			Types[Last] = GWATER_PLOUF_TYPE_TRAIL_START;
			Types[slotIndex] = GWATER_PLOUF_TYPE_TRAIL_END;
			State = GWATER_STATE_TRAIL;
			Trails[slotIndex].Start.Set(LastPos);
			Trails[slotIndex].End.Set(pos->x, 0.0f, pos->z);
			{
				LHPoint middle(Trails[slotIndex].Start);
				middle.Add(Trails[slotIndex].End);
				middle.Mul(0.5f);
				Sprites[slotIndex].pos.Set(middle);
				float dz = Trails[slotIndex].Start.z - Trails[slotIndex].End.z;
				float dx = Trails[slotIndex].Start.x - Trails[slotIndex].End.x;
				float length = GetWakeTrailLength(dx, dz);
				Lengths[slotIndex] = length;
				Sprites[slotIndex].SetRotation(LH3DMath::GetYAngle(&Trails[slotIndex].Start, &Trails[slotIndex].End));
				Sprites[slotIndex].SetShapeOnly(1.0f, 1.0f / length);
			}
			break;
		case GWATER_STATE_TRAIL:
			Types[Last] = GWATER_PLOUF_TYPE_TRAIL;
			Types[slotIndex] = GWATER_PLOUF_TYPE_TRAIL_END;
			Trails[slotIndex].Start.Set(LastPos);
			Trails[slotIndex].End.Set(pos->x, 0.0f, pos->z);
			{
				LHPoint middle(Trails[slotIndex].Start);
				middle.Add(Trails[slotIndex].End);
				middle.Mul(0.5f);
				Sprites[slotIndex].pos.Set(middle);
				float dz = Trails[slotIndex].Start.z - Trails[slotIndex].End.z;
				float dx = Trails[slotIndex].Start.x - Trails[slotIndex].End.x;
				float length = GetWakeTrailLength(dx, dz);
				Lengths[slotIndex] = length;
				Sprites[slotIndex].SetRotation(LH3DMath::GetYAngle(&Trails[slotIndex].Start, &Trails[slotIndex].End));
				Sprites[slotIndex].SetShapeOnly(1.0f, 1.0f / length);
			}
			break;
		}
		Last = slotIndex;
		LastPos.Set(pos->x, 0.0f, pos->z);
		Touching = true;
		return;
	}
}

void GWater::Draw()
{
	for (uint32_t slotIndex = 0; slotIndex < GWATER_MAX_PLOUFS; slotIndex++)
	{
		if (!Actives[slotIndex])
		{
			continue;
		}
		if (Wind)
		{
			Sprites[slotIndex].pos.x += g_speed * LH3DTech::g_ambient_wind_direction.x;
			Sprites[slotIndex].pos.z += g_speed * LH3DTech::g_ambient_wind_direction.z;
		}
		uint32_t age = Ages[slotIndex] + LH3DTech::g_game_time_inc;
		if (age > GWATER_PLOUF_LIFE)
		{
			age = 0;
			Actives[slotIndex] = false;
		}
		Ages[slotIndex] = age;
		switch (Types[slotIndex])
		{
		case GWATER_PLOUF_TYPE_SPLASH:
			Sprites[slotIndex].Size = GetSize(age);
			break;
		case GWATER_PLOUF_TYPE_TRAIL: {
			float size = GetSize(age);
			Sprites[slotIndex].SetShapeOnly(Lengths[slotIndex], size / Lengths[slotIndex]);
			break;
		}
		default:
			Sprites[slotIndex].SetShapeOnly(1.0f, 1.0f);
			Sprites[slotIndex].Size = GetSize(age);
			break;
		}
		Sprites[slotIndex].SetOffset(Types[slotIndex] + GWATER_PLOUF_FRAME);
		Sprites[slotIndex].colour = GetColor(age);
		Sprites[slotIndex].Draw();
	}
}

void __fastcall GWater::SetPlouf(LHPoint* pos) {}
#endif

template <class Vertex> static inline void ClampScreenVertices(Vertex* vertices, unsigned long vertex_count)
{
	float maxX = LH3DTech::g_max_screen[0];
	float maxY = LH3DTech::g_max_screen[1];
	for (uint32_t vertexIndex = 0; vertexIndex < vertex_count; vertexIndex++)
	{
		CLAMP(vertices[vertexIndex].x, 0.0f, maxX);
		CLAMP(vertices[vertexIndex].y, 0.0f, maxY);
	}
}

void __cdecl DrawAndClip(D3DPRIMITIVETYPE primitive_type, unsigned long fvf, Vertex3D* vertices,
                         unsigned long vertex_count, uint16_t* indices, unsigned long index_count)
{
	ClampScreenVertices(vertices, vertex_count);
	LH3DRender::D3DDevice->DrawIndexedPrimitive(primitive_type, fvf, vertices, vertex_count, indices, index_count, 0);
}

static inline void ClampAndProjectQuadUV(Vertex3D* vertex, float maxX, float maxY, const LHPoint& uPlaneNormal,
                                         const float& uPlaneDistance, const LHPoint& vPlaneNormal,
                                         const float& vPlaneDistance)
{
	CLAMP(vertex->x, 0.0f, maxX);
	CLAMP(vertex->y, 0.0f, maxY);
	if (fabs(uPlaneNormal.z) > DRAW_AND_CLIP_EPSILON)
	{
		vertex->uv.x = (uPlaneDistance - uPlaneNormal.x * vertex->x - uPlaneNormal.y * vertex->y) / uPlaneNormal.z;
	}
	if (fabs(vPlaneNormal.z) > DRAW_AND_CLIP_EPSILON)
	{
		vertex->uv.y = (vPlaneDistance - vPlaneNormal.x * vertex->x - vPlaneNormal.y * vertex->y) / vPlaneNormal.z;
	}
}

void __cdecl DrawAndClip2D(D3DPRIMITIVETYPE primitive_type, unsigned long fvf, Vertex3D* vertices,
                           unsigned long vertex_count, uint16_t* indices, unsigned long index_count)
{
	float   maxX = LH3DTech::g_max_screen[0];
	float   maxY = LH3DTech::g_max_screen[1];
	long    lastClippedQuad = -1;
	float   uPlaneDistance;
	LHPoint uPlaneNormal;
	LHPoint vPlaneNormal;
	float   vPlaneDistance;
	for (uint32_t vertexIndex = 0; vertexIndex < vertex_count; vertexIndex++)
	{
		Vertex3D* vertex = &vertices[vertexIndex];
		if (!(vertex->x < 0.0f || vertex->y < 0.0f || vertex->x > maxX || vertex->y > maxY))
		{
			continue;
		}
		long quadStart = vertexIndex & ~(4 - 1);
		if (lastClippedQuad != quadStart && quadStart < (long)vertex_count - 2)
		{
			lastClippedQuad = quadStart;
			Vertex3D* corner = &vertices[quadStart];
			LHPoint   uSide(corner[0].x - corner[1].x, corner[0].y - corner[1].y, corner[0].uv.x - corner[1].uv.x);
			LHPoint   uOther(corner[2].x - corner[1].x, corner[2].y - corner[1].y, corner[2].uv.x - corner[1].uv.x);
			uPlaneNormal.CrossProduct(uSide, uOther);
			uPlaneDistance =
				uPlaneNormal.x * corner[0].x + uPlaneNormal.y * corner[0].y + uPlaneNormal.z * corner[0].uv.x;
			LHPoint vSide(corner[0].x - corner[1].x, corner[0].y - corner[1].y, corner[0].uv.y - corner[1].uv.y);
			LHPoint vOther(corner[2].x - corner[1].x, corner[2].y - corner[1].y, corner[2].uv.y - corner[1].uv.y);
			vPlaneNormal.CrossProduct(vSide, vOther);
			vPlaneDistance =
				vPlaneNormal.z * corner[0].uv.y + (vPlaneNormal.y * corner[0].y + vPlaneNormal.x * corner[0].x);
		}
		ClampAndProjectQuadUV(vertex, maxX, maxY, uPlaneNormal, uPlaneDistance, vPlaneNormal, vPlaneDistance);
	}
	LH3DRender::D3DDevice->DrawIndexedPrimitive(primitive_type, fvf, vertices, vertex_count, indices, index_count, 0);
}

void __cdecl DrawAndClip(D3DPRIMITIVETYPE primitive_type, unsigned long fvf, Vertex3DMT* vertices,
                         unsigned long vertex_count, uint16_t* indices, unsigned long index_count)
{
	ClampScreenVertices(vertices, vertex_count);
	LH3DRender::D3DDevice->DrawIndexedPrimitive(primitive_type, fvf, vertices, vertex_count, indices, index_count, 0);
}

static inline void DescribeCitadelTextureSurface(DDSURFACEDESC2& surface_desc)
{
	memset(&surface_desc, 0, sizeof(surface_desc));
	surface_desc.dwSize = sizeof(surface_desc);
	surface_desc.dwFlags = CITADEL_TEXTURE_DESC_FLAGS;
	surface_desc.dwWidth = CITADEL_TEXTURE_SIZE;
	surface_desc.dwHeight = CITADEL_TEXTURE_SIZE;
	surface_desc.ddsCaps.dwCaps = CITADEL_TEXTURE_CAPS;
	surface_desc.dwMipMapCount = 1;
	surface_desc.ddpfPixelFormat = LH3DVRAMTex::g_pixel_format[CITADEL_TEXTURE_PIXEL_FORMAT].Format;
}

static inline uint16_t PackCitadelRGB555(const uint8_t*& sourceChannel)
{
	long red = *sourceChannel++ >> 3;
	long green = *sourceChannel++ >> 3;
	long blue = *sourceChannel++ >> 3;
	return 0x8000 | red << 10 | green << 5 | blue;
}

static inline uint16_t PackCitadelRGB565(const uint8_t*& sourceChannel)
{
	long red = *sourceChannel++ >> 3;
	long green = (*sourceChannel++ >> 3) << 1;
	long blue = *sourceChannel++ >> 3;
	return red << 11 | green << 5 | blue;
}

void SaveTextureCitadel(char* name, void* rgb_pixels)
{
	bool32_t savedLowRes = LH3DTexture::g_b_use_low_res;
	LH3DTexture::g_b_use_low_res = false;
	IDirectDrawSurface7* surface = NULL;
	LH3DCT*              textureContainer = LH3DCT::Create(NULL, false);
	if (textureContainer == NULL)
	{
		goto cleanup;
	}

	DDSURFACEDESC2 surfaceDesc;
	DescribeCitadelTextureSurface(surfaceDesc);
	LHSys.screen.PDirectDraw->CreateSurface(&surfaceDesc, &surface, NULL);
	if (surface == NULL)
	{
		goto cleanup;
	}
	{
		memset(&surfaceDesc, 0, sizeof(surfaceDesc));
		surfaceDesc.dwSize = sizeof(surfaceDesc);
		surface->Lock(NULL, &surfaceDesc, CITADEL_TEXTURE_LOCK, NULL);
		uint16_t* surfacePixels = (uint16_t*)surfaceDesc.lpSurface;
		if (surfacePixels != NULL)
		{
			long           pitchPixels = surfaceDesc.lPitch / (long)sizeof(uint16_t);
			const uint8_t* sourceChannel = static_cast<const uint8_t*>(rgb_pixels);
			long           x;
			long           y;
			if (!LH3DTexture::g_b_use_565)
			{
				for (y = 0; y < (long)surfaceDesc.dwHeight; y++)
				{
					for (x = 0; x < (long)surfaceDesc.dwWidth; x++)
					{
						surfacePixels[y * pitchPixels + x] = PackCitadelRGB555(sourceChannel);
					}
				}
			}
			else
			{
				for (y = 0; y < (long)surfaceDesc.dwHeight; y++)
				{
					for (x = 0; x < (long)surfaceDesc.dwWidth; x++)
					{
						surfacePixels[y * pitchPixels + x] = PackCitadelRGB565(sourceChannel);
					}
				}
			}
		}
		surface->Unlock(NULL);
		if (textureContainer->Surface->Blt(NULL, surface, NULL, DDBLT_WAIT, NULL) == DD_OK)
		{
			textureContainer->SaveOnDisk(name);
		}
	}

cleanup:
	if (surface != NULL)
	{
		surface->Release();
	}
	surface = NULL;
	if (textureContainer != NULL)
	{
		textureContainer->Release();
	}
	LH3DTexture::g_b_use_low_res = savedLowRes;
}

static inline void UnpackCitadelRGB555(uint16_t pixel, uint8_t*& rgb_pixels)
{
	*rgb_pixels++ = (pixel >> 10) << 3;
	*rgb_pixels++ = (pixel >> 5) << 3;
	*rgb_pixels++ = pixel << 3;
}

static inline void UnpackCitadelRGB565(uint16_t pixel, uint8_t*& rgb_pixels)
{
	*rgb_pixels++ = (pixel >> 11) << 3;
	*rgb_pixels++ = (pixel >> 6) << 3;
	*rgb_pixels++ = pixel << 3;
}

void LoadTextureCitadel(char* name, uint8_t* rgb_pixels)
{
	uint32_t size = 0;
	LHFileLength(name, &size);
	if (size == 0 || IsRawFile(name))
	{
		Report3D("LoadTextureCitadel %s not present\n", name);
		memset(rgb_pixels, 0, CITADEL_TEXTURE_BYTES);
		return;
	}
	Report3D("LoadTextureCitadel %s\n", name);
	IDirectDrawSurface7* surface = NULL;
	LH3DCT*              textureContainer = LH3DCT::CreateFromDisk(name);
	if (textureContainer == NULL)
	{
		goto cleanup;
	}

	DDSURFACEDESC2 surfaceDesc;
	DescribeCitadelTextureSurface(surfaceDesc);
	LHSys.screen.PDirectDraw->CreateSurface(&surfaceDesc, &surface, NULL);
	if (surface == NULL || surface->Blt(NULL, textureContainer->Surface, NULL, DDBLT_WAIT, NULL) != DD_OK)
	{
		goto cleanup;
	}
	{
		surface->Lock(NULL, &surfaceDesc, CITADEL_TEXTURE_LOCK, NULL);
		const uint16_t* surfacePixels = static_cast<const uint16_t*>(surfaceDesc.lpSurface);
		if (surfacePixels != NULL)
		{
			long pitchPixels = surfaceDesc.lPitch / (long)sizeof(uint16_t);
			if (!LH3DTexture::g_b_use_565)
			{
				for (long y = 0; y < (long)surfaceDesc.dwHeight; y++)
				{
					for (long x = 0; x < (long)surfaceDesc.dwWidth; x++)
					{
						uint16_t pixel = surfacePixels[y * pitchPixels + x];
						UnpackCitadelRGB555(pixel, rgb_pixels);
					}
				}
			}
			else
			{
				for (long y = 0; y < (long)surfaceDesc.dwHeight; y++)
				{
					for (long x = 0; x < (long)surfaceDesc.dwWidth; x++)
					{
						uint16_t pixel = surfacePixels[y * pitchPixels + x];
						UnpackCitadelRGB565(pixel, rgb_pixels);
					}
				}
			}
		}
		surface->Unlock(NULL);
	}

cleanup:
	if (surface != NULL)
	{
		surface->Release();
	}
	surface = NULL;
	if (textureContainer != NULL)
	{
		textureContainer->Release();
	}
}

NewCollide::Obj::Obj(float collision_radius, LHPoint* center)
{
	float radiusSq = collision_radius * collision_radius;
	position = *center;
	radius = collision_radius;
	r2 = radiusSq;
	angle = 0.0f;
	BoundingBox.Set(collision_radius, 0.0f, collision_radius);
	IteratorList = NULL;
}

NewCollide::Obj::Obj(LHPoint* center, float bb_x, float bb_z, float heading)
{
	if (bb_x < NEW_COLLIDE_MIN_SIZE)
	{
		bb_x = NEW_COLLIDE_MIN_SIZE;
	}
	if (bb_z < NEW_COLLIDE_MIN_SIZE)
	{
		bb_z = NEW_COLLIDE_MIN_SIZE;
	}
	position = *center;
	r2 = bb_x * bb_x + bb_z * bb_z;
	radius = sqrt(r2);
	angle = heading;
	BoundingBox.Set(bb_x, 0.0f, bb_z);
	IteratorList = NULL;
	CreateList();
}

NewCollide::Obj::~Obj()
{
	if (g_collide_del_callback != NULL)
	{
		g_collide_del_callback(this);
	}
	if (IteratorList != NULL)
	{
		delete IteratorList;
		IteratorList = NULL;
	}
}

NewCollide::~NewCollide()
{
	if (obj != NULL)
	{
		delete obj;
		obj = NULL;
	}
}

void ClearAllStuff()
{
	EclairagePublic* light = EclairagePublic::g_first;
	while (light != NULL)
	{
		EclairagePublic* dead = light;
		light = light->Next;
		dead->Release();
	}
	RootsPile* pile = RootsPile::g_first;
	while (pile != NULL)
	{
		RootsPile* dead = pile;
		pile = pile->Next;
		delete dead;
	}
}

#if defined(VERSION_BW1W110) || defined(VERSION_BW1W120) || defined(VERSION_BW1W130) || defined(VERSION_BW1WCI)
// BW1W120 0082af20 BW1M119 null
void fn_0082AF20() {}

void ExportTexturePackTGA(int argc, char** argv)
{
	char file[0x100];
	char path[LH3D_TOOLS_TEXT_SIZE];
	for (int argumentIndex = 1; argumentIndex < argc; argumentIndex++)
	{
		char*    name = argv[argumentIndex];
		uint32_t size;
		if (LHFileLength(name, &size) != LH_FILE_RESULT_OK)
		{
			sprintf(path, "Can't find %s", path);
			return;
		}
		LH3DTexturePackFile* pack = (LH3DTexturePackFile*)malloc(size);
		LHLoadData(name, pack, size, NULL);
		long offset = 0;
		for (int textureIndex = 0; textureIndex < pack->Count; textureIndex++, offset += sizeof(long))
		{
			long* texture = GetTexturePackEntry(pack, offset);
			long  textureId = texture[0];
			strcpy(path, name);
			path[strlen(name) - LH3D_TOOLS_EXTENSION_LENGTH] = '\0';
			sprintf(file, "%s%x.tga", path, textureId);
			LHTGA* tga = LHTGA::GetTGA(texture + 1, LH3D_TEXTURE_PACK_SIZE, LH3D_TEXTURE_PACK_SIZE,
			                           LHTGA_FORMAT_ARGB4444, false);
			LHSaveData(file, tga, LHTGA::GetSize(tga->Width, tga->Height), NULL);
			free(tga);
		}
		free(pack);
	}
}
#endif
