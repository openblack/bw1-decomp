#include "ChallengeRoom.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For memset, wcscpy, wcslen */

#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>  /* For struct LH3DLevelOfDetail */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>       /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>           /* For struct SubmeshNameData */
#include <Lionhead/LH3DLib/development/LH3DRender.h>         /* For struct LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DText.h>           /* For struct GatheringText */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>        /* For struct LH3DTexture */
#include <Lionhead/LH3DLib/development/ScriptedScreenShot.h> /* For class ScriptedScreenShot */
#include <Lionhead/LH3DLib/development/SubMeshDrawData.h>    /* For enum SUB_MESH_DRAW_TYPE */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                  /* For struct LHSystem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                     /* For NEW */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>                 /* For UNICODE_sprintf */
#include <Lionhead/LHMultiplayer/ver4.0/LHSession.h>         /* For class LHSession */

#include "ColourConstants.h" /* For White */
#include "Game.h"            /* For class GGame */
#include "Alignment.h"       /* For class GAlignment */
#include "Player.h"          /* For class GPlayer */
#include "GameOSFile.h"      /* For class GameOSFile */
#include "Camera.h"          /* For class GCamera */
#include "Audio.h"           /* For class GAudio */
#include "ControlMap.h"      /* For struct ControlMap */
#include "Global.h"          /* For struct GGlobal */
#include "InnerCamera.h"     /* For struct InnerCamera */
#include "PathCreator.h"     /* For class PathCreator */
#include "HelpText.h"        /* For HELP_TEXT_TOOLTIP_45 */
#include "Temple.h"          /* For struct Temple */
#include "Script.h"          /* For class GScript */
#include "GameInfo.h"        /* For class GGameInfo */
#include "GameTimeConstants.h"
#include "HelpTextDataBase.h" /* For struct HelpTextDataBase */
#include "WorldRoom.h"        /* For class WorldRoom */
#include "WorldRoomCamera.h"  /* For enum WORLD_ROOM_DOOR */

#define CHALLENGE_ROOM_HI_RES_PICTURE_FORMAT       "screenshots_hires_%i_map_0.raw"
#define CHALLENGE_ROOM_HI_RES_ALPHA_PICTURE_FORMAT "screenshots_hires_%i_map_0a.raw"
#define CHALLENGE_ROOM_LO_RES_PICTURE_FORMAT       "screenshots_lores_%i_map_0.raw"

LHLinkedList<TempleChallenge*> ChallengeRoom::Challenges;
bool32_t                       ChallengeRoom::StartPending;
TempleChallenge*               ChallengeRoom::PendingChallenge;
LH3DTexture*                   ChallengeRoom::ScrollTexture;
LH3DMaterial*                  ChallengeRoom::ScrollMaterial;
wchar_t                        ChallengeRoom::ScrollText[CHALLENGE_ROOM_SCROLL_TEXT_LENGTH];
int                            ChallengeRoom::ScrollOffset;
int                            ChallengeRoom::ScrollLineCount;
bool32_t                       ChallengeRoom::ButtonHighlighted;
bool32_t                       ChallengeRoom::ScrollSubMeshShown;
SubmeshName*                   ChallengeRoom::ScrollSubMesh;

// BW1W120 007843f0 BW1M119 inlined
static void FindTextureFilenameHiRes(char* path, unsigned long index);
// BW1W120 00784410 BW1M119 inlined
static void FindTextureFilenameHiResAlpha(char* path, unsigned long index);
// BW1W120 00784430 BW1M119 inlined
static void FindTextureFilenameLoRes(char* path, unsigned long index);

ChallengeRoom::ChallengeRoom() : PictureRoomBase("Challenge Room")
{
	Clear();
	LoadOptionData(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? "Data\\Citadel\\engine\\challengelo.l3d"
	                                                          : "Data\\Citadel\\engine\\challenge.l3d",
	               CHALLENGE_ROOM_CONTROL_COUNT, ControlSetCallbacks, ControlGetCallbacks, Controls);
	RoomPosition = LHPoint(87.0f, 0.0f, -87.0f);
	MeshName = !LH3DLevelOfDetail::g_citadellod.Lightmaps ? "data\\citadel\\engine\\challengelo.l3d"
	                                                      : "data\\citadel\\engine\\challenge.l3d";
	LightsName = "data\\citadel\\engine\\challenge.glw";
	CameraName = "data\\citadel\\engine\\challenge.cam";
	DomeMeshName = "data\\citadel\\engine\\challengedome.l3d";
	FloorMeshName = !LH3DLevelOfDetail::g_citadellod.Lightmaps ? "data\\citadel\\engine\\challengefloorlo.l3d"
	                                                           : "data\\citadel\\engine\\challengefloor.l3d";
	ExtraMeshName = NULL;
	RoomType = WORLD_ROOM_DOOR_CHALLENGE;
	strcpy(HelpScriptName, "CitadelChallengeRoomHelp");
}

TempleChallenge::TempleChallenge(GameOSFile& file)
{
	LoadChallenge(file);
}

TempleChallenge::TempleChallenge(uint16_t id, char* script_name, unsigned long help_text, float alignment,
                                 float success, const LHPoint& position, const LHPoint& focus, unsigned long num_values,
                                 void** values, VMType* types)
{
	Id = id;
	SetupValues(script_name, help_text, alignment, success, position, focus, num_values, values, types);
	StartTurn = GGame::g_game->GetGameTurn();
	Quest = true;
}

TempleChallenge::~TempleChallenge() {}

void TempleChallenge::LoadChallenge(GameOSFile& file)
{
	file.ReadSafe(Id);
	file.ReadArray(ScriptName);
	file.ReadIt(HelpText);
	file.ReadIt(Success);
	file.ReadIt(Alignment);
	file.ReadIt(Position);
	file.ReadIt(Focus);
	file.ReadIt(StartTurn);
	file.ReadIt(StartTurn);
	file.ReadIt(CompletedTurn);
	file.ReadIt(NumValues);
	file.ReadArray(Values);
	file.ReadArray(Types);
	file.ReadIt(Quest);
}

void TempleChallenge::SaveChallenge(GameOSFile& file)
{
	file.WriteSafe(Id);
	file.WriteArray(ScriptName, CHALLENGE_ROOM_SCRIPT_NAME_LENGTH);
	file.WriteIt(HelpText);
	file.WriteIt(Success);
	file.WriteIt(Alignment);
	file.WriteIt(Position);
	file.WriteIt(Focus);
	file.WriteIt(StartTurn);
	file.WriteIt(StartTurn);
	file.WriteIt(CompletedTurn);
	file.WriteIt(NumValues);
	file.WriteArray(Values, NumValues);
	file.WriteArray(Types, NumValues);
	file.WriteIt(Quest);
}

void TempleChallenge::SetupValues(char* script_name, unsigned long help_text, float alignment, float success,
                                  const LHPoint& position, const LHPoint& focus, unsigned long num_values,
                                  void** values, VMType* types)
{
	if (script_name != NULL)
	{
		strcpy(ScriptName, script_name);
	}
	else
	{
		ScriptName[0] = '\0';
	}
	HelpText = help_text;
	Success = success;
	Alignment = alignment;
	Position = position;
	Focus = focus;
	NumValues = num_values;
	for (unsigned long i = 0; i < num_values; i++)
	{
		Values[i] = values[i];
		Types[i] = types[i];
	}
	ChallengeRoom::AddThingReferences(this);
	if (IsCompleted())
	{
		CompletedTurn = GGame::g_game->GetGameTurn();
	}
}

void TempleChallenge::UpdateValues(char* script_name, unsigned long help_text, float alignment, float success,
                                   const LHPoint& position, const LHPoint& focus, unsigned long num_values,
                                   void** values, VMType* types)
{
	SetupValues(script_name, help_text, alignment, success, position, focus, num_values, values, types);
}

LHPoint TempleChallenge::GetPosition() const
{
	return Position;
}

LHPoint TempleChallenge::GetFocus() const
{
	return Focus;
}

float TempleChallenge::GetSuccess() const
{
	return Success;
}

uint32_t TempleChallenge::GetHelpText() const
{
	return HelpText;
}

uint32_t TempleChallenge::GetStartTurn() const
{
	return StartTurn;
}

uint32_t TempleChallenge::GetCompletedTurn() const
{
	return CompletedTurn;
}

bool32_t TempleChallenge::IsCompleted() const
{
	return Success == 1.0;
}

void TempleChallenge::StartScript(bool32_t set_camera)
{
#ifdef VERSION_BW1WCI
	if (GGame::g_game->script->StayInFightCamera)
	{
		return;
	}
#endif
	for (int i = NumValues - 1; i >= 0; i--)
	{
		GScript::PUSH(Values[i], Types[i]);
	}
	if (GGame::g_game->control_map->CameraControlEnabled && set_camera && GGame::g_game->control_map->NormalInterface)
	{
		GGame::g_game->GetCamera()->SetPositionAndFocus(Position, Focus);
	}
	GGame::g_game->script->StartScript(ScriptName);
}

void ChallengeRoom::PreToolTipProcess()
{
	ToolTipAction = BINDABLE_ACTION_MOVE;
	ToolTipText = HELP_TEXT_TOOLTIP_MOVE;
	ToolTipAlign =
		static_cast<KEYALIGN>(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN | KEYALIGN_ARROW_LEFT | KEYALIGN_ARROW_RIGHT);
	ButtonHighlighted = false;
	if (camera->HighlightedDoor == WORLD_ROOM_DOOR_CHALLENGE && MouseState == TEMPLE_ROOM_MOUSE_IDLE)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_41;
		ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
	}
}

bool32_t ChallengeRoom::IsAvailable()
{
	if (GGame::g_game->SkirmishGame || GGame::g_game->IsMultiplayerGame())
	{
		return false;
	}
	if (GGame::g_game->network.session->Players.count == 1 && WorldRoom::RoomsAvailable)
	{
		return true;
	}
	return false;
}

bool32_t ChallengeRoom::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	PictureRoomBase::UpdateKeyboard(key, modifiers);
	return key == KB_TAB;
}

void ChallengeRoom::Draw()
{
	PictureRoomBase::Draw();
	if (camera->ZoomProgress != 0.0f && HiResPictureShown)
	{
		LH3DColor yellow;
		LH3DColor black;
		yellow.Set(camera->ZoomProgress * LH3D_COLOR_CHANNEL_MAX, 0xff, 0xff, 0x00);
		black.Set(camera->ZoomProgress * LH3D_COLOR_CHANNEL_MAX, 0x00, 0x00, 0x00);
		wchar_t text[CHALLENGE_ROOM_TEXT_LENGTH];
		memset(text, 0, sizeof(text));
		TempleChallenge* challenge = Challenges.GetAtPosition(HiResPictureIndex);
		wcscpy(text, HelpTextDataBase::HelpTextDatabase.GetHelpText(challenge->GetHelpText()));
		uint32_t textWidth = ScrollFont->GetStringWidth(text, wcslen(text), GetScrollTextSize());
		uint32_t x = (LHSystem::GetScreen().Width() - textWidth) / 2;
		ScrollFont->DrawTextRaw(text, wcslen(text), x, CHALLENGE_ROOM_TEXT_TOP, CHALLENGE_ROOM_TEXT_Z,
		                        GetScrollTextSize(), &black, false, NULL, 0.0f, CHALLENGE_ROOM_TEXT_CLIP_BOTTOM);
		ScrollFont->DrawTextRaw(text, wcslen(text), x + CHALLENGE_ROOM_TEXT_SHADOW_OFFSET,
		                        CHALLENGE_ROOM_TEXT_TOP + CHALLENGE_ROOM_TEXT_SHADOW_OFFSET, CHALLENGE_ROOM_TEXT_Z,
		                        GetScrollTextSize(), &yellow, false, NULL, 0.0f, CHALLENGE_ROOM_TEXT_CLIP_BOTTOM);
		int      percent = challenge->GetSuccess() * 100.0;
		uint32_t turns;
		if (challenge->IsCompleted())
		{
			uint32_t startTurn = challenge->GetStartTurn();
			turns = challenge->GetCompletedTurn() - startTurn;
		}
		else
		{
			turns = GGame::g_game->GetGameTurn() - challenge->GetStartTurn();
		}
		uint32_t seconds = turns / GGameInfo::Info.NumGameTicksPerSecond();
		uint32_t hours = seconds / 3600;
		uint32_t minutes = seconds / 60 % 60;
		seconds %= 60;
		UNICODE_sprintf(
			text, L"%s %.2d:%.2d:%.2d  %s %i%%",
			HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_CITADEL_CHALLENGE_ROOM_TIME), hours, minutes,
			seconds,
			HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_ROOM_CITADEL_CHALLENGE_ROOM_PERCENTCOMPLETE),
			percent);
		textWidth = ScrollFont->GetStringWidth(text, wcslen(text), GetScrollTextSize());
		x = (LHSystem::GetScreen().Width() - textWidth) / 2;
		uint32_t y = GetScrollTextSize() + CHALLENGE_ROOM_TEXT_TOP;
		ScrollFont->DrawTextRaw(text, wcslen(text), x, y, CHALLENGE_ROOM_TEXT_Z, GetScrollTextSize(), &black, false,
		                        NULL, 0.0f, CHALLENGE_ROOM_TEXT_CLIP_BOTTOM);
		ScrollFont->DrawTextRaw(text, wcslen(text), x + CHALLENGE_ROOM_TEXT_SHADOW_OFFSET,
		                        y + CHALLENGE_ROOM_TEXT_SHADOW_OFFSET, CHALLENGE_ROOM_TEXT_Z, GetScrollTextSize(),
		                        &yellow, false, NULL, 0.0f, CHALLENGE_ROOM_TEXT_CLIP_BOTTOM);
	}
	TempleRoom* room = GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CHALLENGE);
	if (!ScrollSubMeshShown)
	{
		if (room->camera->ZoomProgress > CHALLENGE_ROOM_SCROLL_ZOOM_THRESHOLD)
		{
			ScrollSubMeshShown = true;
		}
	}
	else
	{
		MakeScrollText(true);
		if (room->camera->ZoomProgress <= CHALLENGE_ROOM_SCROLL_ZOOM_THRESHOLD)
		{
			ScrollSubMeshShown = false;
			MakeScrollText(false);
		}
	}
}

void ChallengeRoom::PreDraw()
{
	PictureRoomBase::PreDraw();
}

void ChallengeRoom::CloseEngine()
{
	if (EngineInitialised)
	{
		PictureRoomBase::CloseEngine();
		DestroyPictureTextures();
		ScrollTexture->Release();
		ScrollTexture = NULL;
		ScrollMaterial->texture = NULL;
		ScrollMaterial = NULL;
	}
}

void ChallengeRoom::InitEngine()
{
	if (EngineInitialised)
	{
		return;
	}
	PictureRoomBase::InitEngine();
	ScrollTexture = LH3DTexture::Create(CHALLENGE_ROOM_SCROLL_TEXTURE_PATH,
	                                    LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	ScrollMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, ScrollTexture);
	SubmeshNameData* submeshNames = reinterpret_cast<SubmeshNameData*>(inner_room->Mesh->GetNameData());
	for (int submeshIndex = 0; submeshIndex < static_cast<int>(submeshNames->Count); submeshIndex++)
	{
		if (!_stricmp("LH_Scroll_Challenge", submeshNames->Names[submeshIndex].Name))
		{
			ScrollSubMesh = &submeshNames->Names[submeshIndex];
			break;
		}
	}
	MakeScrollText(false);
}

void ChallengeRoom::Update()
{
	PictureRoomBase::Update();
	if (StartPending && Temple::FadeCount)
	{
		GGame::g_game->LeaveInsideCitadel();
		StartPending = false;
		PendingChallenge->StartScript(true);
	}
}

bool32_t ChallengeRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	PictureRoomBase::UpdateMouse(coord, message);
	return true;
}

void ChallengeRoom::ChallengeButtonsSet(CallbackData& data, unsigned long index)
{
	PendingChallenge = Challenges.GetAtPosition(index);
	if (PendingChallenge->GetSuccess() != 1.0)
	{
		StartPending = true;
		StartFadeToOutsideWorld();
		GGlobal::Global.audio->PlaySoundEffect(
			NULL, LH_SAMPLE_G_WOOSH_01 + GetTickCount() % (LH_SAMPLE_G_WOOSH_04 - LH_SAMPLE_G_WOOSH_01 + 1),
			LH_SAMPLE_PLAY_TYPE_RESTART, 0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
	}
}

void ChallengeRoom::ChallengePicturesSet(CallbackData& data, unsigned long index)
{
	if (GGame::g_game->temple->ActiveRoom->camera->ZoomProgress == 1.0)
	{
		ChallengeButtonsSet(data, index);
		return;
	}
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, 0.0f, 0.0f, 25.0f);
	HiResPictureIndex = index;
	MakeHiResPicture(index);
	HiResPictureShown = true;
}

void ChallengeRoom::ChallengePicturesGet(CallbackData& data, unsigned long index)
{
	if (Challenges.count > index)
	{
		data.Visible = SUB_MESH_DRAW_TYPE_UV_REMAP;
		data.Material = FindPictureAndUV(index, data.U0, data.V0, data.U1, data.V1);
		if (data.Highlighted && GGame::g_game->temple->ActiveRoom->camera->ZoomProgress == 0.0)
		{
			ToolTipAction = BINDABLE_ACTION_MOVE;
			ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_IN;
			ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
		}
		else if (data.Highlighted && GGame::g_game->temple->ActiveRoom->camera->ZoomProgress == 1.0 &&
		         HiResPictureIndex == index && !ButtonHighlighted)
		{
			if (Challenges.GetAtPosition(index)->GetSuccess() != 1.0)
			{
				ToolTipAction = BINDABLE_ACTION_MOVE;
				ToolTipText = HELP_TEXT_TOOLTIP_45;
				ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
			}
			else
			{
				ToolTipAction = BINDABLE_ACTION_NONE;
				ToolTipText = 0;
				ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
			}
		}
		else if (GGame::g_game->temple->ActiveRoom->camera->ZoomProgress == 1.0 && HiResPictureIndex == index &&
		         !data.Highlighted && !ButtonHighlighted)
		{
			ToolTipAction = BINDABLE_ACTION_MOVE;
			ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_OUT;
			ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
		}
	}
	else
	{
		data.Visible = false;
		data.Material = NULL;
	}
}

void ChallengeRoom::ChallengeButtonsGet(CallbackData& data, unsigned long index)
{
	if (Challenges.count > index)
	{
		if (Challenges.GetAtPosition(index)->GetSuccess() != 1.0)
		{
			data.Visible = true;
			if (data.Highlighted)
			{
				ToolTipAction = BINDABLE_ACTION_MOVE;
				ToolTipText = HELP_TEXT_TOOLTIP_45;
				ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
				ButtonHighlighted = true;
			}
		}
		else
		{
			data.Visible = false;
		}
	}
	else
	{
		data.Visible = false;
	}
}

void ChallengeRoom::ChallengeFramesSet(CallbackData& data, unsigned long index) {}

void ChallengeRoom::ChallengeFramesGet(CallbackData& data, unsigned long index)
{
	data.Visible = Challenges.count <= index;
}

void ChallengeRoom::ChallengeFramesSilverSet(CallbackData& data, unsigned long index) {}

void ChallengeRoom::ChallengeFramesSilverGet(CallbackData& data, unsigned long index)
{
	if (Challenges.count > index)
	{
		data.Visible = Challenges.GetAtPosition(index)->Quest == false;
	}
	else
	{
		data.Visible = false;
	}
}

void ChallengeRoom::ChallengeFramesGoldSet(CallbackData& data, unsigned long index) {}

void ChallengeRoom::ChallengeFramesGoldGet(CallbackData& data, unsigned long index)
{
	if (Challenges.count > index)
	{
		data.Visible = Challenges.GetAtPosition(index)->Quest != false;
	}
	else
	{
		data.Visible = false;
	}
}

bool32_t ChallengeRoom::ChallengePicture1Set(CallbackData& data)
{
	ChallengePicturesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture2Set(CallbackData& data)
{
	ChallengePicturesSet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture3Set(CallbackData& data)
{
	ChallengePicturesSet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture4Set(CallbackData& data)
{
	ChallengePicturesSet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture5Set(CallbackData& data)
{
	ChallengePicturesSet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture6Set(CallbackData& data)
{
	ChallengePicturesSet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture7Set(CallbackData& data)
{
	ChallengePicturesSet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture8Set(CallbackData& data)
{
	ChallengePicturesSet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture9Set(CallbackData& data)
{
	ChallengePicturesSet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture10Set(CallbackData& data)
{
	ChallengePicturesSet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture11Set(CallbackData& data)
{
	ChallengePicturesSet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture12Set(CallbackData& data)
{
	ChallengePicturesSet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture13Set(CallbackData& data)
{
	ChallengePicturesSet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture14Set(CallbackData& data)
{
	ChallengePicturesSet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture15Set(CallbackData& data)
{
	ChallengePicturesSet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture16Set(CallbackData& data)
{
	ChallengePicturesSet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture17Set(CallbackData& data)
{
	ChallengePicturesSet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture18Set(CallbackData& data)
{
	ChallengePicturesSet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture19Set(CallbackData& data)
{
	ChallengePicturesSet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture20Set(CallbackData& data)
{
	ChallengePicturesSet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture21Set(CallbackData& data)
{
	ChallengePicturesSet(data, 20);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture1Get(CallbackData& data)
{
	ChallengePicturesGet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture2Get(CallbackData& data)
{
	ChallengePicturesGet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture3Get(CallbackData& data)
{
	ChallengePicturesGet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture4Get(CallbackData& data)
{
	ChallengePicturesGet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture5Get(CallbackData& data)
{
	ChallengePicturesGet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture6Get(CallbackData& data)
{
	ChallengePicturesGet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture7Get(CallbackData& data)
{
	ChallengePicturesGet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture8Get(CallbackData& data)
{
	ChallengePicturesGet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture9Get(CallbackData& data)
{
	ChallengePicturesGet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture10Get(CallbackData& data)
{
	ChallengePicturesGet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture11Get(CallbackData& data)
{
	ChallengePicturesGet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture12Get(CallbackData& data)
{
	ChallengePicturesGet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture13Get(CallbackData& data)
{
	ChallengePicturesGet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture14Get(CallbackData& data)
{
	ChallengePicturesGet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture15Get(CallbackData& data)
{
	ChallengePicturesGet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture16Get(CallbackData& data)
{
	ChallengePicturesGet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture17Get(CallbackData& data)
{
	ChallengePicturesGet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture18Get(CallbackData& data)
{
	ChallengePicturesGet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture19Get(CallbackData& data)
{
	ChallengePicturesGet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture20Get(CallbackData& data)
{
	ChallengePicturesGet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture21Get(CallbackData& data)
{
	ChallengePicturesGet(data, 20);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame1Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame2Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame3Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame4Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame5Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame6Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame7Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame8Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame9Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame10Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame11Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame12Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame13Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame14Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame15Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame16Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame17Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame18Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame19Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame20Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame21Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame1Get(CallbackData& data)
{
	ChallengeFramesGet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame2Get(CallbackData& data)
{
	ChallengeFramesGet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame3Get(CallbackData& data)
{
	ChallengeFramesGet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame4Get(CallbackData& data)
{
	ChallengeFramesGet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame5Get(CallbackData& data)
{
	ChallengeFramesGet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame6Get(CallbackData& data)
{
	ChallengeFramesGet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame7Get(CallbackData& data)
{
	ChallengeFramesGet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame8Get(CallbackData& data)
{
	ChallengeFramesGet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame9Get(CallbackData& data)
{
	ChallengeFramesGet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame10Get(CallbackData& data)
{
	ChallengeFramesGet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame11Get(CallbackData& data)
{
	ChallengeFramesGet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame12Get(CallbackData& data)
{
	ChallengeFramesGet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame13Get(CallbackData& data)
{
	ChallengeFramesGet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame14Get(CallbackData& data)
{
	ChallengeFramesGet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame15Get(CallbackData& data)
{
	ChallengeFramesGet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame16Get(CallbackData& data)
{
	ChallengeFramesGet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame17Get(CallbackData& data)
{
	ChallengeFramesGet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame18Get(CallbackData& data)
{
	ChallengeFramesGet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame19Get(CallbackData& data)
{
	ChallengeFramesGet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame20Get(CallbackData& data)
{
	ChallengeFramesGet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame21Get(CallbackData& data)
{
	ChallengeFramesGet(data, 20);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver1Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver2Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver3Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver4Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver5Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver6Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver7Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver8Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver9Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver10Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver11Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver12Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver13Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver14Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver15Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver16Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver17Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver18Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver19Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver20Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver21Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 20);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver1Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver2Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver3Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver4Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver5Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver6Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver7Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver8Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver9Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver10Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver11Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver12Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver13Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver14Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver15Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver16Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver17Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver18Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver19Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver20Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver21Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 20);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold1Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold2Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold3Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold4Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold5Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold6Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold7Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold8Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold9Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold10Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold11Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold12Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold13Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold14Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold15Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold16Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold17Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold18Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold19Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold20Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold21Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 20);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold1Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold2Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold3Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold4Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold5Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold6Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold7Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold8Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold9Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold10Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold11Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold12Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold13Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold14Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold15Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold16Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold17Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold18Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold19Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold20Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold21Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 20);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton1Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton2Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton3Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton4Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton5Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton6Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton7Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton8Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton9Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton10Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton11Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton12Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton13Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton14Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton15Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton16Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton17Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton18Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton19Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton20Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton21Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 20);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton1Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton2Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton3Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton4Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton5Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton6Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton7Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton8Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton9Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton10Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton11Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton12Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton13Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton14Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton15Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton16Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton17Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton18Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton19Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton20Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton21Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 20);
	return true;
}

void ChallengeRoom::InitPictureTextures()
{
	for (uint32_t i = 0; i < PICTURE_ROOM_LO_RES_PICTURE_COUNT; i++)
	{
		char path[MAX_PATH];
		FindTextureFilenameLoResWithPath(path, i);
		LoResPictureTextures[i] = LH3DTexture::Create(path, LH3D_TEXTURE_TYPE_FILE, 0, NULL);
		LoResPictureMaterials[i] =
			LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_TEXTURED_ALPHA, LoResPictureTextures[i]);
		LoResPictureMaterials[i]->AlphaReference = CHALLENGE_ROOM_PICTURE_ALPHA_REF;
	}
}

void ChallengeRoom::DestroyPictureTextures()
{
	for (uint32_t i = 0; i < PICTURE_ROOM_LO_RES_PICTURE_COUNT; i++)
	{
		if (LoResPictureTextures[i] != NULL)
		{
			LoResPictureTextures[i]->Release();
			LoResPictureTextures[i] = NULL;
		}
		if (LoResPictureMaterials[i] != NULL)
		{
			LoResPictureMaterials[i]->Release();
			LoResPictureMaterials[i] = NULL;
		}
	}
}

void ChallengeRoom::MakeScrollText(bool32_t use_scroll_sub_mesh)
{
	ClearText(ScrollText);
	AddText(ScrollText, HELP_TEXT_ROOM_CHALLENGE_TITLE, 0);
	AddNewLine(ScrollText);
	AddText(ScrollText, HELP_TEXT_ROOM_CHALLENGE_LIST_NUMBER_OF_DISCOVERED_CHALLENGES, 0);
	AddText(ScrollText, HELP_TEXT_ROOM_CHALLENGE_LIST_NUMBER_OF_COMPLETED_CHALLENGES, 0);
	AddNewLine(ScrollText);
	TempleChallenge* challenge = NULL;
	while ((challenge = Challenges.FindNext(challenge)) != NULL)
	{
		AddText(ScrollText, challenge->GetHelpText(), 0);
	}
	EndText(ScrollText);
	if (use_scroll_sub_mesh)
	{
		ScrollLineCount = FormatTextureForScroll(ScrollTexture, ScrollFont, ScrollText, ScrollOffset, ScrollSubMesh);
	}
	else
	{
		ScrollLineCount = FormatTextureForScroll(ScrollTexture, ScrollFont, ScrollText, ScrollOffset, NULL);
	}
	LH3DTexture* texture = ScrollMaterial->texture;
	if (texture->GetType() == LH3D_TEXTURE_TYPE_NAMED || texture->GetType() == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

bool32_t ChallengeRoom::ChallengeScrollGet(CallbackData& data)
{
	static bool32_t scrollSoundPlayed = false;

	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	if (data.ScrollAmount != 0)
	{
		int previousOffset = ScrollOffset;
		ScrollOffset -= data.ScrollAmount;
		ScrollOffset = FindProperTextOffset(ScrollLineCount, ScrollOffset);
		if (!ScrollSubMeshShown)
		{
			MakeScrollText(false);
		}
		if (ScrollOffset != previousOffset)
		{
			if (!scrollSoundPlayed)
			{
				GGlobal::Global.audio->PlaySoundEffect(
					NULL,
					LH_SAMPLE_G_SCROLLSQUEAK_01 +
						GetTickCount() % (LH_SAMPLE_G_SCROLLSQUEAK_06 - LH_SAMPLE_G_SCROLLSQUEAK_01 + 1),
					LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
				scrollSoundPlayed = true;
			}
		}
		else
		{
			scrollSoundPlayed = false;
		}
	}
	else
	{
		scrollSoundPlayed = false;
	}
	data.Material = ScrollMaterial;
	TempleRoom* room = GGame::g_game->temple->rooms[TEMPLE_ROOM_CHALLENGE];
	if (data.Highlighted)
	{
		if (room->camera->ZoomProgress == 1.0 && !HiResPictureShown)
		{
			ToolTipAction = BINDABLE_ACTION_MOVE;
			ToolTipText = HELP_TEXT_TOOLTIP_SCROLL;
			ToolTipAlign = static_cast<KEYALIGN>(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN);
		}
		else if (room->camera->ZoomProgress == 0.0)
		{
			ToolTipAction = BINDABLE_ACTION_MOVE;
			ToolTipText = HELP_TEXT_TOOLTIP_115;
			ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
		}
	}
	else if (room->camera->State == INNER_CAMERA_STATE_FOCUSED && room->camera->ZoomProgress == 1.0 &&
	         !HiResPictureShown)
	{
		ToolTipAction = BINDABLE_ACTION_MOVE;
		ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_OUT;
		ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
	}
	return true;
}

bool32_t ChallengeRoom::ChallengeScrollSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, -30.0f, 0.0f, 0.0f);
	if (!GGame::g_game->temple->HelpSuppressed)
	{
		Temple::StartTempleScript("CitadelChallengeRoomScrollHelp");
	}
	HiResPictureShown = false;
	return true;
}

static void FindTextureFilenameHiRes(char* path, unsigned long index)
{
	sprintf(path, CHALLENGE_ROOM_HI_RES_PICTURE_FORMAT, index);
}

static void FindTextureFilenameHiResAlpha(char* path, unsigned long index)
{
	sprintf(path, CHALLENGE_ROOM_HI_RES_ALPHA_PICTURE_FORMAT, index);
}

static void FindTextureFilenameLoRes(char* path, unsigned long index)
{
	sprintf(path, CHALLENGE_ROOM_LO_RES_PICTURE_FORMAT, index);
}

void ChallengeRoom::FindTextureFilenameHiResWithPath(char* path, unsigned long index)
{
	char gamePath[MAX_PATH];
	char fileName[0x40];
	GGame::g_game->path_creator.GetCurrentGamePath(gamePath);
	FindTextureFilenameHiRes(fileName, index);
	sprintf(path, "%s\\%s", gamePath, fileName);
}

void ChallengeRoom::FindTextureFilenameHiResAlphaWithPath(char* path, unsigned long index)
{
	char gamePath[MAX_PATH];
	char fileName[0x40];
	GGame::g_game->path_creator.GetCurrentGamePath(gamePath);
	FindTextureFilenameHiResAlpha(fileName, index);
	sprintf(path, "%s\\%s", gamePath, fileName);
}

void ChallengeRoom::FindTextureFilenameLoResWithPath(char* path, unsigned long index)
{
	char gamePath[MAX_PATH];
	char fileName[0x40];
	GGame::g_game->path_creator.GetCurrentGamePath(gamePath);
	FindTextureFilenameLoRes(fileName, index);
	sprintf(path, "%s\\%s", gamePath, fileName);
}

LH3DMaterial* ChallengeRoom::FindPictureAndUV(unsigned long index, float& u0, float& v0, float& u1, float& v1)
{
	if (index == HiResPictureIndex)
	{
		u0 = 0.0f;
		v0 = (index & 1) * 0.5;
		u1 = u0 + 1.0;
		v1 = v0 + 0.5;
		return HiResPictureMaterial;
	}
	uint32_t picture = index % 8;
	u0 = (picture % 2) * 0.5;
	v0 = (picture / 2) * 0.25;
	u1 = u0 + 0.5;
	v1 = v0 + 0.25;
	return LoResPictureMaterials[index / 8];
}

void ChallengeRoom::MakeHiResPicture(unsigned long index)
{
	DestroyHiResPicture();
	char path[MAX_PATH];
	FindTextureFilenameHiResWithPath(path, index / 2);
	HiResPictureTexture = LH3DTexture::Create(path, LH3D_TEXTURE_TYPE_FILE, 0, NULL);
	HiResPictureMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_TEXTURED_ALPHA, HiResPictureTexture);
}

void ChallengeRoom::FindScreenShot(unsigned long index)
{
	ScriptedScreenShot::Shot shot;
	shot.Thumbnail = index % 8;
	shot.FullScreen = NULL;
	shot.Half = index % 2;
	FindTextureFilenameHiResWithPath(shot.PictureTexture, index / 2);
	FindTextureFilenameLoResWithPath(shot.ThumbnailTexture, index / 8);
	if (index == HiResPictureIndex)
	{
		MakeHiResPicture(index);
	}
	ScriptedScreenShot::Request(&shot, false, NULL, NULL);
}

void ChallengeRoom::AddThingReferences(TempleChallenge* challenge)
{
	int count = challenge->NumValues;
	for (int i = 0; i < count; i++)
	{
		if (challenge->Types[i] == VMType_OBJECT)
		{
			GScript::IncrementScriptReference(reinterpret_cast<unsigned long>(challenge->Values[i]));
		}
	}
}

void ChallengeRoom::ReleaseThingReferences(TempleChallenge* challenge)
{
	int count = challenge->NumValues;
	for (int i = 0; i < count; i++)
	{
		if (challenge->Types[i] == VMType_OBJECT)
		{
			GScript::DecrementScriptReference(reinterpret_cast<unsigned long>(challenge->Values[i]));
		}
	}
}

void ChallengeRoom::UpdateChallenge(SnapShotData& data, unsigned long count, void** values, VMType* types,
                                    int take_picture)
{
	uint32_t i;
	for (i = 0; i < Challenges.count; i++)
	{
		TempleChallenge* challenge = Challenges.GetAtPosition(i);
		if (static_cast<uint16_t>(data.Challenge) == challenge->Id)
		{
			ReleaseThingReferences(challenge);
			float alignment = data.Alignment;
			CLAMP(alignment, -1.0f, 1.0f);
			GGame::g_game->MyPlayer()->GetAlignment()->ScriptUpdate(alignment, GGame::g_game->MyPlayer(),
			                                                        data.Challenge);
			if (challenge->GetSuccess() >= 1.0f)
			{
				data.Success = 1.0f;
			}
			if (take_picture)
			{
				FindScreenShot(i);
				challenge->UpdateValues(data.ScriptName, data.HelpText, data.Alignment, data.Success, data.Position,
				                        data.Focus, count, values, types);
			}
			else
			{
				challenge->UpdateValues(data.ScriptName, data.HelpText, data.Alignment, data.Success,
				                        challenge->GetPosition(), challenge->GetFocus(), count, values, types);
			}
			return;
		}
	}
	FindScreenShot(i);
	TempleChallenge* challenge =
		NEW(2853) TempleChallenge(data.Challenge, data.ScriptName, data.HelpText, data.Alignment, data.Success,
	                              data.Position, data.Focus, count, values, types);
	challenge->Quest = data.Type;
	Challenges.AddToLast(challenge);
}

unsigned long ChallengeRoom::GetNumberOfChallenges()
{
	return Challenges.count;
}

unsigned long ChallengeRoom::GetNumberOfCompletedChallenges()
{
	unsigned long completed = 0;
	for (LHLinkedNode<TempleChallenge*>* node = Challenges.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->IsCompleted())
		{
			completed++;
		}
	}
	return completed;
}

bool32_t ChallengeRoom::CopyChallengeFiles(char* source_path, char* destination_path)
{
	bool32_t success = true;
	char     fileName[0x40];
	char     source[MAX_PATH];
	char     destination[MAX_PATH];
	for (unsigned long i = 0; i < CHALLENGE_ROOM_HI_RES_PICTURE_COUNT; i++)
	{
		FindTextureFilenameHiRes(fileName, i);
		sprintf(source, "%s\\%s", source_path, fileName);
		sprintf(destination, "%s\\%s", destination_path, fileName);
		if (!CopyFileA(source, destination, false))
		{
			success = false;
		}
	}
	for (unsigned long j = 0; j < PICTURE_ROOM_LO_RES_PICTURE_COUNT; j++)
	{
		FindTextureFilenameLoRes(fileName, j);
		sprintf(source, "%s\\%s", source_path, fileName);
		sprintf(destination, "%s\\%s", destination_path, fileName);
		if (!CopyFileA(source, destination, false))
		{
			success = false;
		}
	}
	return success;
}

bool32_t ChallengeRoom::CreateChallengeFiles(char* path)
{
	if (!GGame::g_game->path_creator.CheckSaveGamePaths())
	{
		GGame::g_game->path_creator.CheckAndRecreateSaveGamePaths();
	}
	return true;
}

bool32_t ChallengeRoom::StartScript(unsigned long challenge_id)
{
	TempleChallenge* challenge = NULL;
	while ((challenge = Challenges.FindNext(challenge)) != NULL)
	{
		if (static_cast<uint16_t>(challenge_id) == challenge->Id)
		{
			challenge->StartScript(false);
			return true;
		}
	}
	return false;
}

void ChallengeRoom::ChallengeSave(GameOSFile& file)
{
	file.WriteIt(Challenges.count);
	for (uint32_t i = 0; i < Challenges.count; i++)
	{
		Challenges.GetAtPosition(i)->SaveChallenge(file);
	}
}

void ChallengeRoom::ChallengeLoad(GameOSFile& file)
{
	uint32_t count;
	file.ReadIt(count);
	for (uint32_t i = 0; i < count; i++)
	{
		Challenges.AddToLast(NEW(3049) TempleChallenge(file));
	}
}

void ChallengeRoom::ChallengeClear()
{
	for (int i = 0; i < static_cast<int>(Challenges.count); i++)
	{
		ReleaseThingReferences(Challenges.GetAtPosition(i));
	}
	Challenges.DeleteAll();
}

void ChallengeRoom::Clear()
{
	Challenges = LHLinkedList<TempleChallenge*>(NULL);
	StartPending = false;
	PendingChallenge = NULL;
	ScrollTexture = NULL;
	ScrollMaterial = NULL;
	memset(ScrollText, 0, sizeof(ScrollText));
	ScrollOffset = 0;
	ScrollLineCount = 0;
	ButtonHighlighted = false;
	ScrollSubMeshShown = false;
	ScrollSubMesh = NULL;
}

void ChallengeRoom::OnEnterRoom()
{
	TempleRoom::OnEnterRoom();
	DestroyPictureTextures();
	InitPictureTextures();
	DestroyHiResPicture();
	HiResPictureIndex = PICTURE_ROOM_NO_HI_RES_PICTURE;
	HiResPictureShown = false;
}

unsigned long ChallengeRoom::GetNumOfChallenges()
{
	return Challenges.count;
}

TempleChallenge* ChallengeRoom::GetChallengeAtPosition(unsigned long position)
{
	return Challenges.GetAtPosition(position);
}
