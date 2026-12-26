#include "CellSize.h"
#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#ifdef VERSION_BW1W130
#include <math.h> /* For log */
#endif
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string> /* For the std::ctype<unsigned short>::id guard */
#endif

#include "SpinningSprite.h"

#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DMath.h>     /* For TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DRender.h>   /* For struct LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DSprite.h>   /* For struct LH3DSprite */
#include <Lionhead/LH3DLib/development/LH3DTech.h>     /* For struct LH3DTech */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>  /* For struct LH3DTexture */

#ifdef VERSION_BW1W130
#include <Lionhead/LHLib/ver5.0/LHSystem.h> /* For struct LHSystem */
#include <P5/P5dll.h>                       /* For P5_THUMB */
#include <P5/P5Bend.h>                      /* For bP5ClickLevel */

#include "Game.h"   /* For class GGame */
#include "Player.h" /* For class GPlayer */

// BW1W120 null BW1M119 null
static float ReciprocalLogHalf = 1.0f / (float)log(0.5);
#endif

// BW1W120 00da0820 BW1M119 null
static uint32_t UnusedStatic[2] = {0};

#ifdef VERSION_BW1W130
SpinningSprite::SpinningSprite()
{
	StartTime = 0.0f;
	SecondsPerTurn = 1.0f;
	Texture = NULL;
	Fingers[P5_THUMB] = NULL;
	Fingers[P5_INDEX] = NULL;
	Fingers[P5_MIDDLE] = NULL;
	Fingers[P5_RING] = NULL;
	Fingers[P5_PINKY] = NULL;
	Material = NULL;
	Angle = 0.0f;
	Initialised = false;
}

SpinningSprite::~SpinningSprite()
{
	Release();
	if (Texture)
		Texture->Release();
	Fingers[P5_THUMB] = NULL;
	Fingers[P5_INDEX] = NULL;
	Fingers[P5_MIDDLE] = NULL;
	Fingers[P5_RING] = NULL;
	Fingers[P5_PINKY] = NULL;
	Material = NULL;
}

void SpinningSprite::Draw()
{
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, false);
	LH3DRender::SetMaterial(Material, 0);
	if (bP5ClickLevel[P5_THUMB])
		Fingers[P5_THUMB]->SetFrame(SPINNING_SPRITE_FINGER_FRAME_CLICKED);
	if (!bP5ClickLevel[P5_THUMB])
		Fingers[P5_THUMB]->SetFrame(SPINNING_SPRITE_FINGER_FRAME_RELEASED);
	if (bP5ClickLevel[P5_INDEX])
		Fingers[P5_INDEX]->SetFrame(SPINNING_SPRITE_FINGER_FRAME_CLICKED);
	if (!bP5ClickLevel[P5_INDEX])
		Fingers[P5_INDEX]->SetFrame(SPINNING_SPRITE_FINGER_FRAME_RELEASED);
	if (bP5ClickLevel[P5_MIDDLE])
		Fingers[P5_MIDDLE]->SetFrame(SPINNING_SPRITE_FINGER_FRAME_CLICKED);
	if (!bP5ClickLevel[P5_MIDDLE])
		Fingers[P5_MIDDLE]->SetFrame(SPINNING_SPRITE_FINGER_FRAME_RELEASED);
	if (bP5ClickLevel[P5_RING])
		Fingers[P5_RING]->SetFrame(SPINNING_SPRITE_FINGER_FRAME_CLICKED);
	if (!bP5ClickLevel[P5_RING])
		Fingers[P5_RING]->SetFrame(SPINNING_SPRITE_FINGER_FRAME_RELEASED);
	if (bP5ClickLevel[P5_PINKY])
		Fingers[P5_PINKY]->SetFrame(SPINNING_SPRITE_FINGER_FRAME_CLICKED);
	if (!bP5ClickLevel[P5_PINKY])
		Fingers[P5_PINKY]->SetFrame(SPINNING_SPRITE_FINGER_FRAME_RELEASED);
	CameraPosition.x = LH3DTech::g_camera.pos.x;
	CameraPosition.y = LH3DTech::g_camera.pos.y;
	CameraPosition.z = LH3DTech::g_camera.pos.z;
	CameraTarget.x = LH3DTech::g_camera.foc.x;
	CameraTarget.y = LH3DTech::g_camera.foc.y;
	CameraTarget.z = LH3DTech::g_camera.foc.z;
	float y = LHSystem::GetScreen().Height() - SPINNING_SPRITE_FINGER_BOTTOM_MARGIN;
	LH3DTech::Get3DPointFromScreen(LHCoord(5, y), Fingers[P5_THUMB]->pos, SPINNING_SPRITE_FINGER_DISTANCE);
	Fingers[P5_THUMB]->Size = SPINNING_SPRITE_FINGER_SIZE;
	Fingers[P5_THUMB]->Draw();
	LH3DTech::Get3DPointFromScreen(LHCoord(10, y), Fingers[P5_INDEX]->pos, SPINNING_SPRITE_FINGER_DISTANCE);
	Fingers[P5_INDEX]->Size = SPINNING_SPRITE_FINGER_SIZE;
	Fingers[P5_INDEX]->Draw();
	LH3DTech::Get3DPointFromScreen(LHCoord(15, y), Fingers[P5_MIDDLE]->pos, SPINNING_SPRITE_FINGER_DISTANCE);
	Fingers[P5_MIDDLE]->Size = SPINNING_SPRITE_FINGER_SIZE;
	Fingers[P5_MIDDLE]->Draw();
	LH3DTech::Get3DPointFromScreen(LHCoord(20, y), Fingers[P5_RING]->pos, SPINNING_SPRITE_FINGER_DISTANCE);
	Fingers[P5_RING]->Size = SPINNING_SPRITE_FINGER_SIZE;
	Fingers[P5_RING]->Draw();
	LH3DTech::Get3DPointFromScreen(LHCoord(25, y), Fingers[P5_PINKY]->pos, SPINNING_SPRITE_FINGER_DISTANCE);
	Fingers[P5_PINKY]->Size = SPINNING_SPRITE_FINGER_SIZE;
	Fingers[P5_PINKY]->Draw();
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, true);
}

void SpinningSprite::Init()
{
	if (Initialised)
		Release();
	Texture =
		LH3DTexture::Create(SPINNING_SPRITE_TEXTURE_PATH, LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	Material =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ, Texture);
	Material->texture = Texture;
	Fingers[P5_THUMB] = LH3DSprite::Create(1, true);
	Fingers[P5_THUMB]->FramesPerRow = SPINNING_SPRITE_FRAMES_PER_ROW;
	Fingers[P5_THUMB]->SetMaterial(Material);
	Fingers[P5_THUMB]->SetFrame(SPINNING_SPRITE_FRAME);
	Fingers[P5_INDEX] = LH3DSprite::Create(1, true);
	Fingers[P5_INDEX]->FramesPerRow = SPINNING_SPRITE_FRAMES_PER_ROW;
	Fingers[P5_INDEX]->SetMaterial(Material);
	Fingers[P5_INDEX]->SetFrame(SPINNING_SPRITE_FRAME);
	Fingers[P5_MIDDLE] = LH3DSprite::Create(1, true);
	Fingers[P5_MIDDLE]->FramesPerRow = SPINNING_SPRITE_FRAMES_PER_ROW;
	Fingers[P5_MIDDLE]->SetMaterial(Material);
	Fingers[P5_MIDDLE]->SetFrame(SPINNING_SPRITE_FRAME);
	Fingers[P5_RING] = LH3DSprite::Create(1, true);
	Fingers[P5_RING]->FramesPerRow = SPINNING_SPRITE_FRAMES_PER_ROW;
	Fingers[P5_RING]->SetMaterial(Material);
	Fingers[P5_RING]->SetFrame(SPINNING_SPRITE_FRAME);
	Fingers[P5_PINKY] = LH3DSprite::Create(1, true);
	Fingers[P5_PINKY]->FramesPerRow = SPINNING_SPRITE_FRAMES_PER_ROW;
	Fingers[P5_PINKY]->SetMaterial(Material);
	Fingers[P5_PINKY]->SetFrame(SPINNING_SPRITE_FRAME);
	unsigned long colour = GGame::g_game->MyPlayer()->GetPlayerColour();
	Fingers[P5_THUMB]->colour = colour;
	Fingers[P5_INDEX]->colour = colour;
	Fingers[P5_MIDDLE]->colour = colour;
	Fingers[P5_RING]->colour = colour;
	Fingers[P5_PINKY]->colour = colour;
	Fingers[P5_THUMB]->pos.x = -2.0f;
	Fingers[P5_THUMB]->pos.y = 0.0f;
	Fingers[P5_THUMB]->pos.z = -11.0f;
	Fingers[P5_INDEX]->pos.x = -12.7f;
	Fingers[P5_INDEX]->pos.y = -9.0f;
	Fingers[P5_INDEX]->pos.z = 10.0f;
	Fingers[P5_MIDDLE]->pos.x = -12.4f;
	Fingers[P5_MIDDLE]->pos.y = -9.0f;
	Fingers[P5_MIDDLE]->pos.z = 10.0f;
	Fingers[P5_RING]->pos.x = -12.1f;
	Fingers[P5_RING]->pos.y = -9.0f;
	Fingers[P5_RING]->pos.z = 10.0f;
	Fingers[P5_PINKY]->pos.x = -11.8f;
	Fingers[P5_PINKY]->pos.y = -9.0f;
	Fingers[P5_PINKY]->pos.z = 10.0f;
}

void SpinningSprite::Release()
{
	if (Fingers[P5_THUMB])
	{
		Fingers[P5_THUMB]->Release();
		Fingers[P5_THUMB] = NULL;
	}
	if (Fingers[P5_INDEX])
	{
		Fingers[P5_INDEX]->Release();
		Fingers[P5_INDEX] = NULL;
	}
	if (Fingers[P5_MIDDLE])
	{
		Fingers[P5_MIDDLE]->Release();
		Fingers[P5_MIDDLE] = NULL;
	}
	if (Fingers[P5_RING])
	{
		Fingers[P5_RING]->Release();
		Fingers[P5_RING] = NULL;
	}
	if (Fingers[P5_PINKY])
	{
		Fingers[P5_PINKY]->Release();
		Fingers[P5_PINKY] = NULL;
	}
	if (Material)
	{
		Material->texture = NULL;
		Material = NULL;
	}
	if (Texture)
	{
		Texture->Release();
		Texture = NULL;
	}
}
#elif !defined(VERSION_BW1W100)
SpinningSprite::SpinningSprite()
{
	StartTime = 0.0f;
	SecondsPerTurn = 1.0f;
	Texture = NULL;
	Sprite = NULL;
	Material = NULL;
	Angle = 0.0f;
	Initialised = false;
}

SpinningSprite::~SpinningSprite()
{
	Release();
	if (Texture)
		Texture->Release();
	Sprite = NULL;
	Material = NULL;
}

void SpinningSprite::Draw()
{
	Angle = max(SPINNING_SPRITE_MIN_TURN, GetTurn()) * TWO_PI;
	LH3DRender::SetMaterial(Material, 0);
	LH3DTech::UpdateCamera(LHPoint(0.0f, 0.0f, -10.0f), LHPoint(0.0f, 0.0f, 10.0f));
	Sprite->SetRotation(Angle);
	Sprite->Draw();
}

void SpinningSprite::Init()
{
	if (Initialised)
		Release();
	Texture =
		LH3DTexture::Create(SPINNING_SPRITE_TEXTURE_PATH, LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	Material =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ, Texture);
	Material->texture = Texture;
	Sprite = LH3DSprite::Create(1, true);
	Sprite->FramesPerRow = SPINNING_SPRITE_FRAMES_PER_ROW;
	Sprite->SetMaterial(Material);
	Sprite->SetFrame(SPINNING_SPRITE_FRAME);
	StartTime = timeGetTime() / 1000.0f;
	Sprite->pos.x = -10.0f;
	Sprite->pos.y = -9.0f;
	Sprite->pos.z = 10.0f;
}

void SpinningSprite::Release()
{
	if (Sprite)
	{
		Sprite->Release();
		Sprite = NULL;
	}
	if (Material)
	{
		Material->texture = NULL;
		Material = NULL;
	}
	if (Texture)
	{
		Texture->Release();
		Texture = NULL;
	}
}
#endif
