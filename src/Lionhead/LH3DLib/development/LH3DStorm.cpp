#include <Lionhead/LH3DLib/development/LH3DStorm.h>

#include <d3dtypes.h> /* For RGBA_MAKE */

#include "DynamicLightAndShadow.h" /* For DynamicLightAndShadow */
#include "LH3DAtmos.h"             /* For LH3DAtmos */
#include "LH3DColor.h"             /* For LH3DColor */
#include "LH3DIsland.h"            /* For LH3DIsland */
#include "LH3DLevelOfDetail.h"     /* For LH3DLevelOfDetail */
#include "LH3DLine.h"              /* For LH3DLine */
#include "LH3DMath.h"              /* For TWO_PI */
#include "LH3DMist.h"              /* For LH3DMist */
#include "LH3DSky.h"               /* For LH3DSky */
#include "LHRandom.h"              /* For Random */
#include "SnowCover.h"             /* For SnowCover */

LH3DStorm::LightningCallback LH3DStorm::g_sheetcallback;
LH3DStorm::LightningCallback LH3DStorm::g_forkcallback;
LH3DStorm::RandomCallback    LH3DStorm::g_randcallback;
LH3DStorm*                   LH3DStorm::first;
uint8_t                      LH3DStorm::shadowtex[LH3D_STORM_SHADOW_SIZE * LH3D_STORM_SHADOW_SIZE];

void StormInfo::InitDefault()
{
	Pos = LHPoint(0.0f, 0.0f, 0.0f);
	InnerRadius = 100.0f;
	OuterRadius = 300.0f;
	SnowRate = 1.2f;
	Fade = 10.0f;
	Time = 100.0f;
	Intensity = 1.0f;
	FallSpeed = 1.0f;
	SheetLightningMin = 0.0f;
	SheetLightningMax = 0.0f;
	ForkLightningMin = 0.0f;
	ForkLightningMax = 0.0f;
	Clouds = 8;
	Shade = 0.5f;
	Height = 160.0f;
	Weather.Time = 0;
	Weather.Cloud = 100;
	Weather.SnowDepth = 0;
	Weather.Snow = 0;
	Weather.Temperature = 10;
	Weather.Rain = 100;
	Weather.WindX = 10;
	Weather.WindZ = 0;
}

StormInfo::StormInfo()
{
	InitDefault();
}

StormInfo::StormInfo(const LHPoint& pos, float inner_radius, float outer_radius)
{
	InitDefault();
	Pos = pos;
	InnerRadius = inner_radius;
	OuterRadius = outer_radius;
}

LH3DStorm::LH3DStorm()
{
	Next = first;
	first = this;
	Info.InitDefault();
	Intensity = 0.0f;
	Lifetime = 0.0f;
	Pos = Info.Pos;
	NumClouds = 0;
	Killed = 0;
	ForkTimer = 0.0f;
	SheetTimer = 0.0f;
	Speed = 0.0f;
	Arrived = true;
	Destination = Pos;
}

LH3DStorm::LH3DStorm(StormInfo& info)
{
	Next = first;
	first = this;
	Intensity = 0.0f;
	Lifetime = 0.0f;
	Pos = info.Pos;
	NumClouds = 0;
	Info = info;
	Killed = 0;
	ForkTimer = 0.0f;
	SheetTimer = 0.0f;
	Destination = Pos;
	Speed = 1.0f;
	Arrived = true;
}

LH3DStorm::~LH3DStorm()
{
	for (int i = 0; i < NumClouds; i++)
	{
		Clouds[i].Mist->Release();
	}
	LH3DStorm* previous = first;
	if (previous == this)
	{
		first = Next;
	}
	else
	{
		while (previous->Next != NULL)
		{
			if (previous->Next == this)
			{
				previous->Next = Next;
				break;
			}
			previous = previous->Next;
		}
	}
}

LH3DStorm* LH3DStorm::CreateStorm(StormInfo& info)
{
	return new LH3DStorm(info);
}

void LH3DStorm::KillAllStormsInArea(LHPoint pos, float radius)
{
	LH3DStorm* storm = first;
	while (storm != NULL)
	{
		LH3DStorm* next = storm->Next;
		if (storm->Pos.GetDistance2D(pos) < storm->Info.OuterRadius + radius)
		{
			KillStorm(storm);
		}
		storm = next;
	}
}

void LH3DStorm::KillStorm(LH3DStorm* storm)
{
	if (storm != NULL && storm->Killed == 0)
	{
		storm->Killed = 1;
	}
}

void LH3DStorm::ReallyKillStorm(LH3DStorm* storm)
{
	delete storm;
}

void LH3DStorm::KillAll()
{
	LH3DStorm* storm = first;
	while (storm != NULL)
	{
		LH3DStorm* next = storm->Next;
		KillStorm(storm);
		storm = next;
	}
}

void LH3DStorm::ReallyKillAll()
{
	LH3DStorm* storm = first;
	while (storm != NULL)
	{
		LH3DStorm* next = storm->Next;
		ReallyKillStorm(storm);
		storm = next;
	}
}

void LH3DStorm::UpdateAll(float time)
{
	LH3DStorm* storm = first;
	while (storm != NULL)
	{
		LH3DStorm* next = storm->Next;
		storm->Update(time);
		if (storm->Killed != 0)
		{
			storm->Killed++;
			if (storm->Killed > LH3D_STORM_KILL_FRAMES)
			{
				delete storm;
			}
		}
		storm = next;
	}
}

void LH3DStorm::DebugDrawAll()
{
	for (LH3DStorm* storm = first; storm != NULL; storm = storm->Next)
	{
		storm->DebugDraw();
	}
}

void LH3DStorm::DrawCloudsAll()
{
	for (LH3DStorm* storm = first; storm != NULL; storm = storm->Next)
	{
		storm->DrawClouds();
	}
}

LH3DStorm* LH3DStorm::ValidateStormPointer(LH3DStorm* storm)
{
	for (LH3DStorm* current = first; current != NULL; current = current->Next)
	{
		if (storm == current && storm->Killed == 0)
		{
			return current;
		}
	}
	return NULL;
}

LH3DStorm* LH3DStorm::Update(float time)
{
	Lifetime += time;
	if (Lifetime >= Info.Time)
	{
		KillStorm(this);
		return NULL;
	}

	if (Lifetime < Info.Fade)
	{
		Intensity = Lifetime * Info.Intensity / Info.Fade;
		InnerRadius = Lifetime * Info.InnerRadius / Info.Fade;
	}
	else if (Lifetime > Info.Time - Info.Fade)
	{
		Intensity = (Info.Time - Lifetime) * Info.Intensity / Info.Fade;
		InnerRadius = (Info.Time - Lifetime) * Info.InnerRadius / Info.Fade;
	}
	else
	{
		Intensity = Info.Intensity;
		InnerRadius = Info.InnerRadius;
	}

	Pos = Info.Pos;
	if (Speed != 0.0f)
	{
		float step = time * Speed;
		float distance = Pos.GetDistance2D(Destination);
		if (distance > 0.001f)
		{
			float   t = step >= distance ? 1.0f : step / distance;
			LHPoint direction = Destination - Pos;
			direction.y = 0.0f;
			Pos += direction * t;
			Info.Pos = Pos;
			Arrived = false;
		}
		else
		{
			Pos = Destination;
			Arrived = true;
			Info.Pos = Destination;
		}
	}

	OuterRadius = Info.OuterRadius;
	int snow = (int)(Info.Weather.Snow * Info.SnowRate * Intensity);
	if (snow != 0 && LH3DAtmos::scv != NULL)
	{
		LH3DAtmos::scv->AddSnow(Pos.x, Pos.z, InnerRadius, OuterRadius, snow * time * LH3D_STORM_SNOW_PERCENT / 100);
	}

	if (Lifetime > Info.Fade && g_randcallback != NULL)
	{
		LHPoint pos = Info.Pos;
		pos.y = LH3DIsland::GetAltitude(pos) + Info.Height;
		if (Info.ForkLightningMax != 0.0f)
		{
			ForkTimer -= time;
			if (ForkTimer <= 0.0f)
			{
				ForkTimer = g_randcallback(Info.ForkLightningMin, Info.ForkLightningMax);
				Sheet.Trigger(Info.Pos, Info.OuterRadius, 0.5f);
				if (g_forkcallback != NULL)
				{
					g_forkcallback(this, pos, Info.OuterRadius);
				}
			}
		}
		if (Info.SheetLightningMax != 0.0f)
		{
			SheetTimer -= time;
			if (SheetTimer <= 0.0f)
			{
				SheetTimer = g_randcallback(Info.SheetLightningMin, Info.SheetLightningMax);
				Sheet.Trigger(Info.Pos, Info.OuterRadius, 1.0f);
				if (g_sheetcallback != NULL)
				{
					g_sheetcallback(this, pos, Info.OuterRadius);
				}
			}
		}
	}

	Sheet.UpdateGame(time);
	return this;
}

void LH3DStorm::DrawClouds()
{
	if (Info.Clouds <= 0)
	{
		return;
	}
	if (Info.Clouds > LH3D_STORM_MAX_CLOUDS)
	{
		Info.Clouds = LH3D_STORM_MAX_CLOUDS;
	}

	if (NumClouds < Info.Clouds)
	{
		Clouds[NumClouds].Mist = (LH3DMist*)LH3DObject::Create(LH3DObject::MIST);
		LH3DMist* mist = Clouds[NumClouds].Mist;
		mist->SetColorSpecular(LH3D_COLOR_WHITE, 0);
		mist->Ratio = Random(2.5f, 5.0f);
		mist->Flags |= LH3D_MIST_FLAG_ANIMATED;
		mist->SetDynamicLighting(true);
		Clouds[NumClouds].Scale = Random(0.01f, 0.015f) * 2.0f;
		Clouds[NumClouds].Pos.x = Random(-1.0f, 1.0f);
		Clouds[NumClouds].Pos.y = Random(-10.0f, 10.0f) + Info.Height;
		Clouds[NumClouds].Pos.z = Random(-1.0f, 1.0f);
		Clouds[NumClouds].StepsLeft = 0;
		NumClouds++;
	}

	float shade = 1.0f - Info.Shade * 0.5f;
	for (int i = 0; i < NumClouds; i++)
	{
		LH3DMist* mist = Clouds[i].Mist;
		if (Clouds[i].StepsLeft != 0)
		{
			Clouds[i].StepsLeft--;
			const LHPoint& step = Clouds[i].Step;
			Clouds[i].Pos += step;
		}
		else
		{
			Clouds[i].Target.x = Random(-1.0f, 1.0f);
			Clouds[i].Target.y = Random(0.0f, 20.0f) + Info.Height;
			Clouds[i].Target.z = Random(-1.0f, 1.0f);
			Clouds[i].Step = (Clouds[i].Target - Clouds[i].Pos) * (1.0f / LH3D_STORM_CLOUD_STEPS);
			Clouds[i].StepsLeft = LH3D_STORM_CLOUD_STEPS;
		}

		LHPoint& pos = mist->matrix.GetPos();
		mist->matrix.GetPos().x = (OuterRadius + InnerRadius) * Clouds[i].Pos.x * 0.5f + Pos.x;
		mist->matrix.GetPos().z = (OuterRadius + InnerRadius) * Clouds[i].Pos.z * 0.5f + Pos.z;
		mist->Scale = (OuterRadius + InnerRadius) * Clouds[i].Scale;
		pos.y = LH3DIsland::GetAltitude(pos);
		mist->matrix.GetPos().y += Clouds[i].Pos.y;

		LH3DColor color = LH3DSky::topcol;
		if (Info.Shade > 0.0f)
		{
			color.r = (uint8_t)(color.r * shade);
			color.g = (uint8_t)(color.g * shade);
			color.b = (uint8_t)(color.b * shade);
		}
		color.a = (uint8_t)(color.a * (Intensity * 0.75f));
		unsigned long flash = (unsigned long)(Sheet.Brightness * 127.0f);
		flash = min(LH3D_COLOR_CHANNEL_MAX, flash);
		unsigned long specular =
			LH3DIsland::GetFogValue(&pos, RGBA_MAKE(flash, flash, flash, flash), (unsigned long*)&color);
		mist->SetColorSpecular(color.GetColor(), specular);
		if (color.a > LH3D_STORM_CLOUD_MIN_ALPHA)
		{
			mist->AddDrawing();
		}
	}

	float shadow = (Info.Shade + 0.7f) * Intensity;
	if (shadow > 1.0f)
	{
		shadow = 1.0f;
	}
	else if (shadow <= 0.01f)
	{
		return;
	}
	if (LH3DLevelOfDetail::g_b_draw_clouds_shadow)
	{
		DynamicLightAndShadow::AddLight(&Pos, shadowtex, LH3D_STORM_SHADOW_SIZE, true, shadow,
		                                DynamicLightAndShadow::LIGHT_TYPE_SHADOW, false);
	}
}

void LH3DStorm::CalcAtmos(LHPoint& point, WeatherInfo& info)
{
	if (point.x >= Pos.x - OuterRadius && point.x <= Pos.x + OuterRadius && point.z >= Pos.z - OuterRadius &&
	    point.z <= Pos.z + OuterRadius)
	{
		float distanceSq = point.GetDistance2DSq(Pos);
		if (distanceSq <= OuterRadius * OuterRadius)
		{
			float strength = distanceSq <= InnerRadius * InnerRadius
			                     ? 1.0f
			                     : 1.0f - ((float)sqrt(distanceSq) - InnerRadius) / (OuterRadius - InnerRadius);
			int   amount = (int)(strength * Intensity * 256.0f);
			if (amount != 0)
			{
				info.Temperature += (amount * (Info.Weather.Temperature - info.Temperature)) >> 8;
				info.Rain = WeatherInfo::Clip(info.Rain + ((amount * Info.Weather.Rain) >> 8));
				info.Snow = WeatherInfo::Clip(info.Snow + ((amount * Info.Weather.Snow) >> 8));
				info.Cloud = WeatherInfo::Clip(info.Cloud + ((amount * Info.Weather.Cloud) >> 8));
				info.WindX = WeatherInfo::Clip(info.WindX + ((amount * Info.Weather.WindX) >> 8));
				info.WindZ = WeatherInfo::Clip(info.WindZ + ((amount * Info.Weather.WindZ) >> 8));
			}
		}
	}
}

void LH3DStorm::DebugDraw()
{
	LH3DColor color(0xff, 0xff, 0xff, (uint8_t)(Intensity * 255.0f));
	if (this == LH3DAtmos::neareststorm)
	{
		color.g = 0;
		color.b = 0;
	}
	LHPoint start(0.0f, 0.0f, Info.OuterRadius);
	LHPoint from(start.x + Pos.x, Pos.y, start.z + Pos.z);
	from.y = LH3DIsland::GetAltitude(from);
	from.y += 1.0f;
	for (int i = 1; i <= LH3D_STORM_DEBUG_SEGMENTS; i++)
	{
		float   radius = (i & 1) ? Info.InnerRadius : Info.OuterRadius;
		float   angle = i * (TWO_PI / LH3D_STORM_DEBUG_SEGMENTS);
		LHPoint offset(sin(angle) * radius, 0.0f, cos(angle) * radius);
		LHPoint to(offset.x + Pos.x, Pos.y, offset.z + Pos.z);
		to.y = LH3DIsland::GetAltitude(to);
		to.y += 1.0f;
		unsigned long specular;
		LH3DIsland::GetColorAndSpecularWithFog(&to, (unsigned long*)&color, &specular);
		LH3DLine::AddLine(from, to, &color, NULL);
		from = to;
	}
}
