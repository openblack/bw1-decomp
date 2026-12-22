#include "LoadingScreen.h"

#include <ctype.h> /* For iswspace */
#include <stdio.h> /* For swprintf */
#include <wchar.h> /* For wcscpy, wcslen */
#include <windows.h>
#include <mmsystem.h> /* For timeGetTime */

#include <re_common.h> /* For CLAMPED */

#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>

#include <Lionhead/LH3DLib/development/LH3DColor.h>     /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LH3DRender.h>    /* For LH3DRender, RenderLoadingFrame */
#include <Lionhead/LH3DLib/development/LH3DTech.h>      /* For LH3DTech::g_info_transform */
#include <Lionhead/LH3DLib/development/LH3DText.h>      /* For GatheringText */
#include <Lionhead/LH3DLib/development/LHVideoPlayer.h> /* For LHVideoPlayer */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>             /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                /* For NEW */
#include <Lionhead/LHLog/ver4.0/LHRegistry.h>           /* For RegistryRetrieveULong */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>            /* For LHSPrintfW */

#include "alexmfc.h"       /* For SetupThing, GetBigTextSize */
#include "Game.h"          /* For GGame */
#include "HelpText.h"      /* For HelpTextDataBase */
#include "PlayerProfile.h" /* For PlayerProfile */
#include "Setup.h"         /* For SCRIPT_TEXT_NON_BREAKING_SPACE */

// Loading screen palette, as 0xAARRGGBB.
#define TIP_PANEL_COLOUR          0xA0808080 // Translucent grey band behind the tip text
#define VIDEO_SHADE_COLOUR        0xFF000000 // Darkens the lower half of the blurred backdrop
#define LOADING_BAR_SWEEP_COLOUR  0xCDFFFFFF // Bright sweep along the loading bar
#define LOADING_BAR_SHADOW_COLOUR 0xFF000000 // Dark sweep and inner shadow of the loading bar
#define VIDEO_OUTLINE_COLOUR      0xFFFFFFFF // Outline around the tip video
#define PLEASE_WAIT_SHADE_COLOUR  0x9F000000 // Shadows above and below the "please wait" banner
#define PLEASE_WAIT_EDGE_COLOUR   0xFF202020 // Darker ends of the banner
#define PLEASE_WAIT_BODY_COLOUR   0xFF404040 // Banner fill
#define PLEASE_WAIT_LINE_COLOUR   0xF0F0F0F0 // Lines along the top and bottom of the banner

// Red, green and blue of the LH3DColors whose alpha follows the fade.
#define BACKDROP_RGB    200, 200, 200 // Blurred backdrop and version number
#define TEXT_RGB        255, 255, 255 // Tip text, video and "please wait" text
#define TEXT_SHADOW_RGB 0, 0, 0

#ifdef VERSION_BW1WCI
#define FIRST_TIP_TEXT HELP_TEXT_CREATURE_ISLE_TOTD_01
#define NUM_TIPS       (HELP_TEXT_CREATURE_ISLE_TOTD_19 - HELP_TEXT_CREATURE_ISLE_TOTD_01 + 1)
#else
#define FIRST_TIP_TEXT HELP_TEXT_TOTD_01
#define NUM_TIPS       34
#endif
#define TIP_NUMBER(text) ((text) - FIRST_TIP_TEXT)

#ifdef VERSION_BW1WCI
#define ALL_TIPS_PLAY_COUNT 5
#endif

#define LOADING_BAR_SWEEP_WIDTH     120
#define LOADING_FRAME_MIN_INTERVAL  150
#define LOADING_FRAME_MAX_TIME_STEP 350

#ifdef VERSION_BW1W100
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - 2)
#endif

static int LoadingBarDuration = 15000;
bool       LoadingScreen::Active = true;

static wchar_t       TipText[0x800];
static float         unused;
int                  LoadingScreen::Time = 0;
static int           unused2 = 0;
static unsigned long TipHelpTextIndex = 0;
LHVideoPlayer*       GGame::TipVideo = NULL;
static bool          TipShowing = false;
static int           TipNumber = 0;

void ReinitLoadingScreen()
{
	RenderLoadingFrame(true);
	LoadingScreen::Time = 0;
}

void MakeTipVideo()
{
	if (GGame::TipVideo != NULL)
	{
		delete GGame::TipVideo;
		GGame::TipVideo = NULL;
	}
	GGame::TipVideo = NEW(68) LHVideoPlayer;
	GGame::TipVideo->Init(LOADING_SCREEN_TIP_VIDEO_PATH, true, true);
	GGame::TipVideo->CurrentFrame = -1;
#ifdef VERSION_BW1WCI
	GGame::TipVideo->CurrentFrame = TipNumber + 1;
#else
	if (GGame::TipVideo->Bink != NULL)
	{
		BinkGoto(GGame::TipVideo->Bink, TipNumber + 1, 0);
	}
#endif
	GGame::TipVideo->UnpackNextFrame();
	LH3DRender::StartFrame();
	GGame::TipVideo->CopyToTextures();
	LH3DRender::FinishFrame();
	LH3DRender::StartFrame();
	LH3DRender::FinishFrame();
}

void ClearTipVideo()
{
	if (GGame::TipVideo != NULL)
	{
		delete GGame::TipVideo;
		GGame::TipVideo = NULL;
	}
}

void DrawLoading(float fade, float progress)
{
	int left;
	int top;
	int right;
	int bottom;

	if (fade > 0.0f)
	{
		if (GGame::TipVideo == NULL)
		{
			MakeTipVideo();
		}
		if (GGame::TipVideo != NULL)
		{
			float videoFade = CLAMPED((fade - 0.5f) * 2.0f, 0.0f, 1.0f);
			float alpha = fade * 2.0f > 1.0f ? 1.0f : fade * 2.0f;

			int screenWidth = LHSys::TheSystem.screen.Width();
			int screenHeight = LHSys::TheSystem.screen.Height();
			int textLeft = screenWidth * 0.125f;
			int textRight = screenWidth * 0.875f;
			int textTop = screenWidth * 0.6f;
			int textBottom = screenHeight * 0.95f;
			int videoX = screenWidth * 0.18f;
			int videoY = screenHeight * 0.05f;
			int videoWidth = screenWidth * 0.64f;
			int videoHeight = screenHeight * 0.64f;
			int alphaByte = alpha * 255.0f;

			LH3DRender::g_mode_cleaning = LH3D_CLEANING_MODE_SCREEN;
			LHSys::TheSystem.mouse.SetCursor(NULL, LH_MOUSE_IMAGE_TYPE_HIDDEN, 0);
			GatheringText* font = GatheringText::GetGameFont(GAME_FONT_DEFAULT);
			LH3DRender::StartFrame();
			SetupThing::DrawAlpha = alphaByte;

			if (GGame::TipVideo->BlurMaterial != NULL)
			{
				SetupThing::DrawBox(0, 0, screenWidth, screenHeight, 1.0f / 64.0f, 1.0f / 64.0f,
				                    GGame::TipVideo->BlurWidth / 256.0f - 1.0f / 64.0f,
				                    GGame::TipVideo->BlurHeight / 256.0f - 1.0f / 64.0f, GGame::TipVideo->BlurMaterial,
				                    &LH3DColor(BACKDROP_RGB, alphaByte), 0, -SETUP_NO_CLIP, SETUP_NO_CLIP, false,
				                    100.0f);
				SetupThing::DrawBox(0, screenHeight / 2, screenWidth, screenHeight, 0, 0, VIDEO_SHADE_COLOUR,
				                    VIDEO_SHADE_COLOUR, 0, 0);
				if (videoFade < 1.0f)
				{
					SetupThing::DrawBox(videoX, videoY, videoX + videoWidth, videoY + videoHeight, 1.0f / 64.0f,
					                    1.0f / 64.0f, GGame::TipVideo->BlurWidth / 256.0f - 1.0f / 64.0f,
					                    GGame::TipVideo->BlurHeight / 256.0f - 1.0f / 64.0f,
					                    GGame::TipVideo->BlurMaterial, &LH3DColor(TEXT_RGB, alphaByte), 0,
					                    -SETUP_NO_CLIP, SETUP_NO_CLIP, false, 100.0f);
				}
				if (videoFade > 0.0f)
				{
					GGame::TipVideo->DoDrawToScreen(LH3DColor(TEXT_RGB, videoFade * 255.0f), videoX, videoY, videoWidth,
					                                videoHeight, false, false);
				}
			}
			else
			{
				GGame::TipVideo->DoDrawToScreen(LH3DColor(TEXT_RGB, alphaByte), videoX, videoY, videoWidth, videoHeight,
				                                false, false);
			}

			SetupThing::DrawBox(0, textTop, screenWidth / 5, textBottom, 0, TIP_PANEL_COLOUR, TIP_PANEL_COLOUR, 0, 0,
			                    0);
			SetupThing::DrawBox(screenWidth / 5, textTop, 4 * screenWidth / 5, textBottom, TIP_PANEL_COLOUR,
			                    TIP_PANEL_COLOUR, TIP_PANEL_COLOUR, TIP_PANEL_COLOUR, 0, 0);
			SetupThing::DrawBox(4 * screenWidth / 5, textTop, screenWidth, textBottom, TIP_PANEL_COLOUR, 0, 0,
			                    TIP_PANEL_COLOUR, 0, 0);

			int   fontSize = screenWidth / 20 - 2;
			float textHeight;
			for (;;)
			{
				textHeight = font->DrawTextA(TipText, textLeft, textTop, textTop, textRight, textBottom, textBottom,
				                             textTop, LH3DTech::g_info_transform.NearClip * 1.5f, fontSize,
				                             &LH3DColor(TEXT_RGB, alphaByte), 1, 0, 1);
				if (textHeight < textBottom - textTop || fontSize <= 8)
				{
					break;
				}
				fontSize -= 2;
			}

			float textOffset = ((textBottom - textTop) - textHeight) * 0.5f;
			font->DrawTextA(TipText, textLeft + 2, textTop + 2, textTop + 2, textRight + 2, textBottom + 2,
			                textBottom + 2, textTop + 2 + textOffset, LH3DTech::g_info_transform.NearClip * 1.5f,
			                fontSize, &LH3DColor(TEXT_SHADOW_RGB, alphaByte / 2), 1, 1, 1);
			font->DrawTextA(TipText, textLeft, textTop, textTop, textRight, textBottom, textBottom,
			                textTop + textOffset, LH3DTech::g_info_transform.NearClip * 1.5f, fontSize,
			                &LH3DColor(TEXT_RGB, alphaByte), 1, 1, 1);

#ifndef VERSION_BW1W100
			float                versionSize = LHSys::TheSystem.screen.Width() * 0.02f;
			static wchar_t       versionText[0x100] = {0};
			static unsigned long gameVersion = 0;
			static unsigned long developerPatch = 0;
			if (versionText[0] == 0)
			{
				LHRegistrySetCurrentKey(LH_REG_KEY_TYPE_CURRENT_USER);
				if (RegistryRetrieveULong(LOADING_SCREEN_REGISTRY_KEY, LOADING_SCREEN_GAME_VERSION_VALUE,
				                          &gameVersion) != LH_OK)
				{
					gameVersion = 100;
				}
				if (RegistryRetrieveULong(LOADING_SCREEN_REGISTRY_KEY, LOADING_SCREEN_DEVELOPER_PATCH_VALUE,
				                          &developerPatch) != LH_OK)
				{
					developerPatch = 0;
				}
				swprintf(versionText, L"V%01d.%02d%s", gameVersion / 100, gameVersion % 100,
				         developerPatch ? LHSPrintfW(L" Beta %d", developerPatch).Text : L"");
			}
			font->DrawTextRaw(versionText, wcslen(versionText),
			                  LHSys::TheSystem.screen.Width() -
			                      font->GetStringWidth(versionText, wcslen(versionText), versionSize, 1.0f) - 2.0f,
			                  LHSys::TheSystem.screen.Height() - versionSize - 2.0f,
			                  LH3DTech::g_info_transform.NearClip * 1.5f, versionSize,
			                  &LH3DColor(BACKDROP_RGB, alphaByte), 0, NULL, 0.0f, 4096.0f);
#endif

			left = videoX - 1;
			top = videoY - 1;
			right = videoWidth + videoX + 1;
			bottom = videoHeight + videoY + 1;
			int border = LHSys::TheSystem.screen.Width() / 50;
			SetupThing::unadjust(left, top);
			SetupThing::unadjust(right, bottom);
			SetupThing::unadjustsize(border);
			SetupThing::DrawBevBox(left, bottom + border * 1.5f, right, bottom + border * 2.5f, 1, 16, -1, -1);

			float phase = progress - (int)progress;
			float phaseA = phase * 2.0f;
			float phaseB = (phase - 0.5f) * 2.0f;

			int sweepStart = phaseA * (right - left + LOADING_BAR_SWEEP_WIDTH) + left - 60.0f;
			int sweepEnd = sweepStart + LOADING_BAR_SWEEP_WIDTH;
			sweepStart = CLAMPED(sweepStart, left + 3, right - 3);
			sweepEnd = CLAMPED(sweepEnd, left + 3, right - 3);
			SetupThing::DrawBox(left + 3, bottom + border * 1.5f + 3.0f, sweepStart, bottom + border * 2.5f - 4.0f,
			                    LOADING_BAR_SWEEP_COLOUR, LOADING_BAR_SWEEP_COLOUR, LOADING_BAR_SWEEP_COLOUR,
			                    LOADING_BAR_SWEEP_COLOUR, 0, 1);
			SetupThing::DrawBox(sweepStart, bottom + border * 1.5f + 3.0f, sweepEnd, bottom + border * 2.5f - 4.0f,
			                    LOADING_BAR_SWEEP_COLOUR, 0, 0, LOADING_BAR_SWEEP_COLOUR, 0, 1);

			sweepStart = phaseB * (right - left + LOADING_BAR_SWEEP_WIDTH) + left - 60.0f;
			sweepEnd = sweepStart + LOADING_BAR_SWEEP_WIDTH;
			sweepStart = CLAMPED(sweepStart, left + 3, right - 3);
			sweepEnd = CLAMPED(sweepEnd, left + 3, right - 3);
			SetupThing::DrawBox(left + 3, bottom + border * 1.5f + 3.0f, sweepStart, bottom + border * 2.5f - 3.0f,
			                    LOADING_BAR_SHADOW_COLOUR, LOADING_BAR_SHADOW_COLOUR, LOADING_BAR_SHADOW_COLOUR,
			                    LOADING_BAR_SHADOW_COLOUR, 0, 1);
			SetupThing::DrawBox(sweepStart, bottom + border * 1.5f + 3.0f, sweepEnd, bottom + border * 2.5f - 3.0f,
			                    LOADING_BAR_SHADOW_COLOUR, 0, 0, LOADING_BAR_SHADOW_COLOUR, 0, 1);
			SetupThing::DrawBox(left + 3, bottom + border * 1.5f + 3.0f, right - 4, bottom + border * 1.8f + 3.0f,
			                    LOADING_BAR_SHADOW_COLOUR, LOADING_BAR_SHADOW_COLOUR, 0, 0, 0, 1);
			SetupThing::DrawBox(left + 3, bottom + border * 1.5f + 3.0f, border * 0.3f + (left + 3),
			                    bottom + border * 2.5f - 4.0f, LOADING_BAR_SHADOW_COLOUR, 0, 0,
			                    LOADING_BAR_SHADOW_COLOUR, 0, 1);

			left -= border;
			right += border;
			top -= border;
			bottom += border;
			SetupThing::DrawAlpha = alphaByte / 2;
			SetupThing::DrawBox(left, top, left + border, top + border, 48 / 256.0f, 0 / 256.0f, 54 / 256.0f,
			                    6 / 256.0f, SetupThing::ButtonMaterial, NULL, 1, -SETUP_NO_CLIP, SETUP_NO_CLIP, false,
			                    100.0f);
			SetupThing::DrawBox(right - border, top, right, top + border, 74 / 256.0f, 0 / 256.0f, 80 / 256.0f,
			                    6 / 256.0f, SetupThing::ButtonMaterial, NULL, 1, -SETUP_NO_CLIP, SETUP_NO_CLIP, false,
			                    100.0f);
			SetupThing::DrawBox(left, bottom - border, left + border, bottom, 48 / 256.0f, 26 / 256.0f, 54 / 256.0f,
			                    32 / 256.0f, SetupThing::ButtonMaterial, NULL, 1, -SETUP_NO_CLIP, SETUP_NO_CLIP, false,
			                    100.0f);
			SetupThing::DrawBox(right - border, bottom - border, right, bottom, 74 / 256.0f, 26 / 256.0f, 80 / 256.0f,
			                    32 / 256.0f, SetupThing::ButtonMaterial, NULL, 1, -SETUP_NO_CLIP, SETUP_NO_CLIP, false,
			                    100.0f);
			SetupThing::DrawBox(left + border, top, right - border, top + border, 54 / 256.0f, 0 / 256.0f, 74 / 256.0f,
			                    6 / 256.0f, SetupThing::ButtonMaterial, NULL, 1, -SETUP_NO_CLIP, SETUP_NO_CLIP, false,
			                    100.0f);
			SetupThing::DrawBox(left + border, bottom - border, right - border, bottom, 54 / 256.0f, 26 / 256.0f,
			                    74 / 256.0f, 32 / 256.0f, SetupThing::ButtonMaterial, NULL, 1, -SETUP_NO_CLIP,
			                    SETUP_NO_CLIP, false, 100.0f);
			SetupThing::DrawBox(left, top + border, left + border, bottom - border, 48 / 256.0f, 6 / 256.0f,
			                    54 / 256.0f, 26 / 256.0f, SetupThing::ButtonMaterial, NULL, 1, -SETUP_NO_CLIP,
			                    SETUP_NO_CLIP, false, 100.0f);
			SetupThing::DrawBox(right - border, top + border, right, bottom - border, 74 / 256.0f, 6 / 256.0f,
			                    80 / 256.0f, 26 / 256.0f, SetupThing::ButtonMaterial, NULL, 1, -SETUP_NO_CLIP,
			                    SETUP_NO_CLIP, false, 100.0f);
			left += border;
			right -= border;
			top += border;
			bottom -= border;
			SetupThing::DrawAlpha = alphaByte;
			SetupThing::DrawLine(left, top, right, top, VIDEO_OUTLINE_COLOUR, 1, 0.0f, 100.0f);
			SetupThing::DrawLine(left, top, left, bottom, VIDEO_OUTLINE_COLOUR, 1, 0.0f, 100.0f);
			SetupThing::DrawLine(right, top, right, bottom, VIDEO_OUTLINE_COLOUR, 1, 0.0f, 100.0f);
			SetupThing::DrawLine(left, bottom, right, bottom, VIDEO_OUTLINE_COLOUR, 1, 0.0f, 100.0f);

			g_enable_callbacks = false;
			LH3DRender::FinishFrame();
			LHResetFPU();
		}
	}
}

void StartTipOfTheDayText()
{
	static bool firstTip = true;
	float       fade = 0.0f;
#ifdef VERSION_BW1WCI
	LHRegistrySetCurrentKey(LH_REG_KEY_TYPE_CURRENT_USER);
	unsigned long playCount = 0;
	if (RegistryRetrieveULong(LOADING_SCREEN_REGISTRY_KEY, LOADING_SCREEN_PLAY_COUNT_VALUE, &playCount) != LH_OK)
	{
		playCount = 0;
	}
	playCount++;
	RegistrySetULong(LOADING_SCREEN_REGISTRY_KEY, LOADING_SCREEN_PLAY_COUNT_VALUE, playCount);
	TipNumber = -1;
	while (TipNumber < 0)
	{
		TipNumber = (timeGetTime() >> 4) % NUM_TIPS;
		if (playCount < ALL_TIPS_PLAY_COUNT && (TipNumber == TIP_NUMBER(HELP_TEXT_CREATURE_ISLE_TOTD_02) ||
		                                        TipNumber == TIP_NUMBER(HELP_TEXT_CREATURE_ISLE_TOTD_12) ||
		                                        TipNumber == TIP_NUMBER(HELP_TEXT_CREATURE_ISLE_TOTD_13) ||
		                                        TipNumber == TIP_NUMBER(HELP_TEXT_CREATURE_ISLE_TOTD_19)))
		{
			TipNumber = -1;
		}
	}
#else
	int tip = (timeGetTime() >> 4) % NUM_TIPS;
	if (PlayerProfile::GetNumberOfProfiles() == 0)
	{
		TipNumber = 0;
	}
	else
	{
		for (TipNumber = tip + 1;
		     TipNumber == TIP_NUMBER(HELP_TEXT_TOTD_30) || TipNumber == TIP_NUMBER(HELP_TEXT_TOTD_33);
		     TipNumber = TipNumber % NUM_TIPS + 1)
		{
		}
	}
#endif
	if (GGame::TipVideo == NULL)
	{
		MakeTipVideo();
	}
	TipShowing = true;
	TipHelpTextIndex = TipNumber + FIRST_TIP_TEXT;
	wcscpy(TipText, HelpTextDataBase::HelpTextDatabase.GetHelpText(TipHelpTextIndex));
	for (int i = 0; i < (int)wcslen(TipText); i++)
	{
		if (TipText[i] == L'$' || TipText[i] == L'\\')
		{
			for (; TipText[i] != 0; i++)
			{
				if (iswspace(TipText[i]) || TipText[i] == SCRIPT_TEXT_NON_BREAKING_SPACE)
				{
					break;
				}
				TipText[i] = L' ';
			}
		}
	}
	LHResetFPU();
	if (firstTip)
	{
		while (fade < 1.0)
		{
#ifndef VERSION_BW1WCI
			LHVideoPlayer* video = GGame::TipVideo;
			if (video->Bink != NULL)
			{
				BinkService(video->Bink);
			}
#endif
			if (fade > 1.0f)
			{
				fade = 1.0f;
			}
			DrawLoading(fade, 0.0f);
			fade += LH3DTech::g_delta_time * 0.001f;
			LHSys::TheSystem.screen.Flip(true);
		}
		firstTip = false;
		LH3DRender::g_mode_cleaning = LH3D_CLEANING_MODE_NONE;
		LHResetFPU();
	}
}

static int PleaseWaitDelay = 5000;

void RenderLoadingFrame(bool flip)
{
	static DWORD lastTime = 0;
	if (GGame::LoadingFrameEnabled && TipShowing && LoadingScreen::Active)
	{
		DWORD now = timeGetTime();
		if (LoadingScreen::Time == 0)
		{
			lastTime = now;
			LoadingScreen::Time = 1;
		}
		if (now - lastTime >= LOADING_FRAME_MIN_INTERVAL)
		{
			if (GGame::LoadingFrameEnabled == LOADING_FRAME_ANIMATED)
			{
				LoadingScreen::Time = now - lastTime > LOADING_FRAME_MAX_TIME_STEP
				                          ? LoadingScreen::Time + LOADING_FRAME_MAX_TIME_STEP
				                          : LoadingScreen::Time + (now - lastTime);
			}
			else
			{
				LoadingScreen::Time += now - lastTime;
			}
			lastTime = now;
			if (!LHSys::TheSystem.screen.IsAppMinimized())
			{
				if (GGame::LoadingFrameEnabled == LOADING_FRAME_ANIMATED)
				{
					DrawLoading(1.0f, (float)LoadingScreen::Time / LoadingBarDuration);
				}
				else if (LoadingScreen::Time > PleaseWaitDelay)
				{
					LH3DRender::StartFrame();
					int alpha = (LoadingScreen::Time - PleaseWaitDelay) / 2;
					SetupThing::DrawAlpha = CLAMPED(alpha, 0, 255);
					int screenWidth = LHSys::TheSystem.screen.Width();
					int middle = LHSys::TheSystem.screen.Height() >> 1;
					int top = middle - 30;
					int bottom = middle + 30;
					int edge = screenWidth * 0.4f;
					SetupThing::DrawBox(-1, top, screenWidth, top - 15, PLEASE_WAIT_SHADE_COLOUR,
					                    PLEASE_WAIT_SHADE_COLOUR, 0, 0, 0, 0);
					SetupThing::DrawBox(-1, bottom, screenWidth, bottom + 15, PLEASE_WAIT_SHADE_COLOUR,
					                    PLEASE_WAIT_SHADE_COLOUR, 0, 0, 0, 0);
					SetupThing::DrawBox(-1, top, edge, bottom, PLEASE_WAIT_EDGE_COLOUR, PLEASE_WAIT_BODY_COLOUR,
					                    PLEASE_WAIT_BODY_COLOUR, PLEASE_WAIT_EDGE_COLOUR, 0, 0);
					SetupThing::DrawBox(edge, top, screenWidth - edge, bottom, PLEASE_WAIT_BODY_COLOUR,
					                    PLEASE_WAIT_BODY_COLOUR, PLEASE_WAIT_BODY_COLOUR, PLEASE_WAIT_BODY_COLOUR, 0,
					                    0);
					SetupThing::DrawBox(screenWidth - edge, top, screenWidth, bottom, PLEASE_WAIT_BODY_COLOUR,
					                    PLEASE_WAIT_EDGE_COLOUR, PLEASE_WAIT_EDGE_COLOUR, PLEASE_WAIT_BODY_COLOUR, 0,
					                    0);
					SetupThing::DrawLine(-1, top, screenWidth, top, PLEASE_WAIT_LINE_COLOUR, 0, 0.0f, 100.0f);
					SetupThing::DrawLine(-1, bottom, screenWidth, bottom, PLEASE_WAIT_LINE_COLOUR, 0, 0.0f, 100.0f);
					wchar_t* text = HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_ADDITION_85);
					SetupThing::DrawTextWrap(101, 201, 701, 401, 401, true, text, GetBigTextSize(),
					                         &LH3DColor(TEXT_SHADOW_RGB, 255), true, false);
					SetupThing::DrawTextWrap(100, 200, 700, 400, 400, true, text, GetBigTextSize(),
					                         &LH3DColor(TEXT_RGB, 255), true, false);
					LH3DRender::FinishFrame();
				}
			}
			if (flip)
			{
				LHSys::TheSystem.screen.Flip(true);
			}
			LH3DRender::D3DDevice->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
			LH3DRender::g_mode_cleaning = LH3D_CLEANING_MODE_NONE;
			LHResetFPU();
		}
	}
}
