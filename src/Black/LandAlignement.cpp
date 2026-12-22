#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "GameTimeConstants.h"

#include <math.h>      /* For cos, sin, fabs */
#include <re_common.h> /* For CLAMP */

#include <Lionhead/LH3DLib/development/DynamicLightAndShadow.h> /* For DynamicLightAndShadow::AddLight */
#include <Lionhead/LH3DLib/development/LH3DAtmos.h>             /* For LH3DAtmos::alignment */
#include <Lionhead/LH3DLib/development/LH3DColor.h>             /* For LH3DColor, LH3D_BLEND_COLOR */
#include <Lionhead/LH3DLib/development/LH3DIsland.h>            /* For LandCell::g_darkness_to_color */
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>     /* For LH3DLevelOfDetail::g_b_draw_clouds */
#include <Lionhead/LH3DLib/development/LH3DMath.h>              /* For FloatToInt */
#include <Lionhead/LH3DLib/development/LH3DMem.h>               /* For LH3DMem */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>              /* For LH3DMesh::g_window_state */
#include <Lionhead/LH3DLib/development/LH3DMist.h>              /* For LH3DMist */
#include <Lionhead/LH3DLib/development/LH3DSky.h>               /* For LH3DSky */
#include <Lionhead/LH3DLib/development/LH3DStorm.h>             /* For LH3DStorm::g_randcallback */
#include <Lionhead/LH3DLib/development/LH3DTech.h>              /* For LH3DTech::GetGameTimeInc */
#include <Lionhead/LH3DLib/development/LHRandom.h>              /* For Random */
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>                    /* For LHFileLength, LHLoadData */

#include "Audio.h"    /* For GAudio::Alignment */
#include "GameInfo.h" /* For GGameInfo::Info */
#include "GameThingWithPos.h"
#include "Global.h" /* For GGlobal::Global */
#ifdef VERSION_BW1WCI
#include "Intro.h"
#endif
#include "LandAlignement.h"
#include "Rand.h" /* For GAME_FLOAT_RAND */

#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string> /* For the std::ctype<unsigned short>::id guard */
#endif

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 1)
#endif

float    GLandAlignement::Alignement = 1.0f;
float    GLandAlignement::TargetAlignement = 1.0f;
float    GLandAlignement::VisualTime = 12.0f;
float    GLandAlignement::TargetTime = 12.0f;
float    GLandAlignement::TimeRate = 2.5f;
float    GLandAlignement::DaySpeed = 0.02f;
float    GLandAlignement::NightSpeed = 0.05f;
float    GLandAlignement::AlignementSpeed = 0.1f;
uint32_t GLandAlignement::LightColour = LH3D_COLOR_WHITE;
uint32_t GLandAlignement::Colours[LAND_ALIGNEMENT_COLOUR_COUNT] = {0x00ffffff, 0xc8ffffff, 0xffaaa066};
uint32_t CloudInSky::NumClouds = 70;
float    CloudInSky::CosWindAngle = 1.0f;

// BW1W120 00d1a260 BW1M119 null
static uint32_t UnusedStatic = 0;
bool32_t        GLandAlignement::Opened = false;
float           GLandAlignement::TimeSpeed = 0.0f;
float           GLandAlignement::Overcast = 0.0f;
CloudInSky*     CloudInSky::Clouds = NULL;
uint32_t        CloudInSky::NumCloudsAllocated = 0;
uint32_t        CloudInSky::NumCloudsToDraw = 0;
float           CloudInSky::SinWindAngle = 0.0f;
uint8_t*        CloudInSky::ShadowMap;

// BW1W120 005e1ce0 BW1M119 0137f6b0
float __stdcall AlexRandom(float min, float max)
{
	return GAME_FLOAT_RAND(50, max - min) + min;
}

bool32_t GLandAlignement::Open(unsigned long seed)
{
	CloudInSky::Open();
	if (Opened)
	{
		return false;
	}
	Opened = true;
	LH3DSky::Init(VisualTime, Alignement * 0.5f);
	LH3DStorm::g_randcallback = AlexRandom;
	GGameInfo::Info.Reset();
	GGameInfo::Info.SetVisualTimeScale(1.0f);
	GGameInfo::Info.SetVisualTimeCycle(GGameInfo::DefaultVisualTimeCycle[0], GGameInfo::DefaultVisualTimeCycle[1],
	                                   GGameInfo::DefaultVisualTimeCycle[2]);
	GGameInfo::Info.ForceVisualTime(LH3DSky::OldSkoolTime2Time(12.0f));
	ComputeLight();
	return true;
}

bool32_t GLandAlignement::Close()
{
	CloudInSky::Close();
	if (!Opened)
	{
		return false;
	}
	Opened = false;
	LH3DSky::Close();
	return true;
}

void GLandAlignement::ComputeLight()
{
	int      index = (int)Alignement;
	int      amount = (int)((Alignement - index) * LAND_ALIGNEMENT_BLEND_SCALE);
	int      next = min(LAND_ALIGNEMENT_COLOUR_COUNT - 1, index + 1);
	uint32_t alpha = LH3D_BLEND_COLOR_AND_ALPHA(Colours[index], Colours[next], amount);
	LightColour = (LH3D_BLEND_COLOR(Colours[index], Colours[next], amount) & LH3D_COLOR_RGB_MASK) |
	              (alpha & LH3D_COLOR_ALPHA_MASK);
	LH3DColor darkness = LandCell::g_darkness_to_color[LAND_CELL_MAX_DARKNESS];
	LH3DColor colour = LightColour;
	colour.r = colour.r * darkness.r >> 8;
	colour.g = colour.g * darkness.g >> 8;
	colour.b = colour.b * darkness.b >> 8;
	LightColour =
		LH3D_BLEND_COLOR(colour.GetColor(), LAND_ALIGNEMENT_GREY_COLOUR, LAND_ALIGNEMENT_GREY_BLEND) | (colour.a << 24);
}

void GLandAlignement::UpdateTime(float time_increment, float delta_time)
{
	float time = VisualTime;
	if (TimeSpeed != 0.0f)
	{
		if (VisualTime == TargetTime)
		{
			TimeSpeed = 0.0f;
		}
	}
	else
	{
		TimeRate = 2.5f;
		float speed = (NightSpeed - DaySpeed) * LH3DSky::Time2SkyType(time) * 0.5f + DaySpeed;
		SetTime(time + time_increment * speed, 0.0f);
	}
	float target = TargetTime;
	if (VisualTime - target > 12.0f)
	{
		target += 24.0f;
	}
	if (VisualTime - target < -12.0f)
	{
		target -= 24.0f;
	}
	if (target < VisualTime)
	{
		VisualTime -= TimeRate * delta_time;
		if (VisualTime < target)
		{
			VisualTime = target;
		}
	}
	else if (target > VisualTime)
	{
		VisualTime += TimeRate * delta_time;
		if (VisualTime > target)
		{
			VisualTime = target;
		}
	}
	while (VisualTime >= 24.0f)
	{
		VisualTime -= 24.0f;
	}
	while (VisualTime < 0.0f)
	{
		VisualTime += 24.0f;
	}
}

void GLandAlignement::DrawSky()
{
	float amount = LH3DTech::GetGameTimeInc() * 0.01f;
	if (TargetAlignement < Alignement)
	{
		Alignement -= amount * AlignementSpeed;
		if (Alignement < TargetAlignement)
		{
			Alignement = TargetAlignement;
		}
	}
	else if (TargetAlignement > Alignement)
	{
		Alignement += amount * AlignementSpeed;
		if (Alignement > TargetAlignement)
		{
			Alignement = TargetAlignement;
		}
	}
	ComputeLight();
	LH3DSky::overcast = Overcast;
	LH3DSky::evil = Alignement;
	LH3DAtmos::alignment = 1.0f - Alignement * 0.5f;
	LH3DSky::SetTime(VisualTime);
	LH3DSky::Update();
	LH3DSky::Draw();
}

void __stdcall GLandAlignement::SetAlignement(float alignment)
{
	CLAMP(alignment, 0.0f, 1.0f);
	float target = (1.0f - alignment) * 2.0f;
	TargetAlignement = target;
	GGlobal::Global.audio->Alignment = 2.0f - target - 1.0f;
}

void __stdcall GLandAlignement::ForceTime(float time)
{
	TimeSpeed = 0.0f;
	SetTime(time, 0.0f);
	VisualTime = time = TargetTime;
	LH3DSky::ForceTime(time);
	ComputeLight();
}

void __stdcall GLandAlignement::SetTime(float time, float speed)
{
	if (time < -1000.0f)
	{
		time = 0.0f;
	}
	else if (time > 1000.0f)
	{
		time = 0.0f;
	}
	else
	{
		while (time < 0.0f)
		{
			time += 24.0f;
		}
		while (time >= 24.0f)
		{
			time -= 24.0f;
		}
	}
	TargetTime = time;
	if (speed != 0.0f)
	{
		TimeSpeed = speed;
		float diff = (float)fabs(VisualTime - time);
		if (diff > 12.0f)
		{
			diff -= 24.0f;
		}
		TimeRate = (float)fabs(diff) / speed;
	}
	LH3DMesh::g_window_state = LH3DSky::Time2OldSkoolTime(time) > 18.5 || time < 3.0f;
}

void CloudInSky::Open()
{
	NumClouds = min(CLOUD_IN_SKY_MAX_CLOUDS, NumClouds);
	NumCloudsToDraw = NumCloudsAllocated = NumClouds;
	const long cloudBytes = NumClouds * sizeof(CloudInSky);
	Clouds = (CloudInSky*)LH3DMem::Alloc(cloudBytes);
	for (uint32_t i = 0; i < NumClouds; i++)
	{
		Clouds[i].Pos.x = Random(-CLOUD_IN_SKY_RANGE, CLOUD_IN_SKY_RANGE);
		Clouds[i].Pos.y = Random(CLOUD_IN_SKY_MIN_HEIGHT, CLOUD_IN_SKY_MAX_HEIGHT);
		Clouds[i].Pos.z = Random(-CLOUD_IN_SKY_DEPTH_RANGE, CLOUD_IN_SKY_DEPTH_RANGE);
		Clouds[i].Mist = (LH3DMist*)LH3DObject::Create(LH3DObject::MIST);
		LH3DMist* mist = Clouds[i].Mist;
		mist->Scale = Random(13.0f, 50.0f);
		mist->SetColorSpecular(LH3D_COLOR_WHITE, 0);
		mist->Ratio = Random(2.5f, 5.0f);
		mist->Flags |= LH3D_MIST_FLAG_ANIMATED;
		mist->SetDynamicLighting(true);
	}
	CosWindAngle = (float)cos(CLOUD_IN_SKY_WIND_ANGLE_DEGREES * DEGREES_TO_RADIANS);
	SinWindAngle = (float)sin(CLOUD_IN_SKY_WIND_ANGLE_DEGREES * DEGREES_TO_RADIANS);
	uint32_t length;
	LHFileLength(CLOUD_IN_SKY_SHADOW_MAP_PATH, &length);
	ShadowMap = (uint8_t*)LH3DMem::Alloc(length);
	LHLoadData(CLOUD_IN_SKY_SHADOW_MAP_PATH, ShadowMap, length, NULL);
}

void CloudInSky::Close()
{
	if (Clouds)
	{
		for (uint32_t i = 0; i < NumClouds; i++)
		{
			Clouds[i].Mist->Release();
		}
		LH3DMem::Free(Clouds);
		Clouds = NULL;
	}
	if (ShadowMap)
	{
		LH3DMem::Free(ShadowMap);
		ShadowMap = NULL;
	}
}

void CloudInSky::Draw()
{
#ifdef VERSION_BW1WCI
	if (AndyEye::Current)
	{
		return;
	}
#endif
	if (!LH3DLevelOfDetail::g_b_draw_clouds)
	{
		return;
	}
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
	if (!Clouds)
	{
		return;
	}
#endif
	for (uint32_t i = 0; i < NumCloudsToDraw; i++)
	{
		uint32_t alpha = LH3D_COLOR_OPAQUE;
		Clouds[i].Pos.x += (LH3DTech::GetGameTimeInc() * CLOUD_IN_SKY_WIND_SPEED) / 1000.0f;
		float x = Clouds[i].Pos.x;
		if (x > CLOUD_IN_SKY_RANGE)
		{
			x = x - -CLOUD_IN_SKY_RANGE;
			x = x - (int)(x * (1.0f / (2 * CLOUD_IN_SKY_RANGE))) * (2 * CLOUD_IN_SKY_RANGE) - CLOUD_IN_SKY_RANGE;
		}
		if (x < -CLOUD_IN_SKY_FADE_START)
		{
			alpha = FloatToInt((x + CLOUD_IN_SKY_RANGE) * CLOUD_IN_SKY_FADE_RATE);
		}
		else if (x > CLOUD_IN_SKY_FADE_START)
		{
			alpha = FloatToInt((CLOUD_IN_SKY_RANGE - x) * CLOUD_IN_SKY_FADE_RATE);
		}
		if (i == 0 || i == 1)
		{
			alpha = CLOUD_IN_SKY_HORIZON_ALPHA;
			x = i != 0 ? -CLOUD_IN_SKY_RANGE : CLOUD_IN_SKY_RANGE;
			LH3DMist* mist = Clouds[i].Mist;
			mist->Scale = CLOUD_IN_SKY_HORIZON_SCALE;
			mist->Ratio = CLOUD_IN_SKY_HORIZON_RATIO;
			Clouds[i].Pos.y = CLOUD_IN_SKY_MAX_HEIGHT;
			Clouds[i].Pos.z = 0.0f;
		}
		alpha = alpha * (GLandAlignement::LightColour >> 24) / LH3D_COLOR_OPAQUE;
		Clouds[i].Pos.x = x;
		Clouds[i].Mist->SetColorSpecular((GLandAlignement::LightColour & LH3D_COLOR_RGB_MASK) | (alpha << 24), 0);
		float px = Clouds[i].Pos.x;
		px *= CosWindAngle;
		px += CLOUD_IN_SKY_CENTRE;
		float xFromZ = Clouds[i].Pos.z;
		xFromZ *= SinWindAngle;
		px -= xFromZ;
		float pz = Clouds[i].Pos.x;
		pz *= SinWindAngle;
		const float cloudZ = Clouds[i].Pos.z;
		pz += cloudZ * CosWindAngle;
		pz += CLOUD_IN_SKY_CENTRE;
		LHPoint pos(px, 0.0f, pz);
		Clouds[i].Mist->SetPosition(px, Clouds[i].Pos.y, pz);
		if (alpha)
		{
			if (LH3DLevelOfDetail::g_b_draw_clouds_shadow)
			{
				DynamicLightAndShadow::AddLight(&pos, ShadowMap, CLOUD_IN_SKY_SHADOW_MAP_SIZE, false,
				                                alpha * (1.0f / LH3D_COLOR_OPAQUE),
				                                DynamicLightAndShadow::LIGHT_TYPE_SHADOW, false);
			}
			Clouds[i].Mist->AddDrawing();
		}
	}
}
