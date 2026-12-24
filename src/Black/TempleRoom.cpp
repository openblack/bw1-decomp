#include "TempleRoom.h"

#include <math.h>   /* For fabs, sin */
#include <stdio.h>  /* For sprintf */
#include <stdlib.h> /* For abs */
#include <string.h> /* For memset, strcpy, strstr, wcscat, wcscmp, wcslen, wcsncpy */

#include <chlasm/HelpTextEnums.h>                           /* For HELP_TEXT_TOOLTIP_05 */
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h> /* For struct LH3DComplexObject */
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h> /* For struct LH3DLevelOfDetail */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For struct LH3DMesh, SubmeshName, SubmeshNameData */
#include <Lionhead/LH3DLib/development/LH3DTech.h>          /* For struct LH3DTech */
#include <Lionhead/LH3DLib/development/LH3DText.h>          /* For struct GatheringText, enum GAME_FONT */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>       /* For struct LH3DTexture, LH3DSRAMTex */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For TWO_PI */
#include <Lionhead/LH3DLib/development/LHMatrix.h>          /* For struct LHMatrix */
#include <Lionhead/LH3DLib/development/SubMeshDrawData.h>   /* For struct SubMeshDrawData */
#include <LHALL/Released/Headers/LHReleasedOSFile.h>        /* For class LHReleasedOSFile */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                 /* For struct LHSystem */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For NEW */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>                /* For UNICODE_sprintf */

#include "Citadel.h"           /* For class Citadel */
#include "CitadelPeople.h"     /* For class CPController */
#include "ColourConstants.h"   /* For White */
#include "ControlHand.h"       /* For class CHand */
#include "DialogBoxBase.h"     /* For class DialogBoxBase */
#include "FrontEnd.h"          /* For class FrontEnd */
#include "GJUtils.h"           /* For GJUtils::Max2, GJUtils::Min2 */
#include "Game.h"              /* For class GGame */
#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "HelpSystem.h"        /* For class HelpSystem */
#include "InnerCamera.h"       /* For struct InnerCamera, enum INNER_CAMERA_STATE */
#include "Interface.h"         /* For class GInterface */
#include "Player.h"            /* For class GPlayer */
#include "Script.h"            /* For class GScript */
#include "SubOptionEntry.h"    /* For class SubOptionEntry and its controls */
#include "Temple.h"            /* For class Temple */
#include "alexmfc.h"           /* For struct SetupBox */

#if defined(VERSION_BW1W130)
#include <P5/P5dll.h>    /* For CP5DLL */
#include <P5/P5Motion.h> /* For nXPos, nYPos */
#endif

#define TEMPLE_ROOM_SCROLL_TEXTURE_PATH  "Data\\Textures\\ChallengeScroll.raw"
#define TEMPLE_ROOM_SCROLL_VISIBLE_LINES 24
#define TEMPLE_ROOM_SCROLL_CENTRE        128.0f
#define TEMPLE_ROOM_SCROLL_TEXT_ASPECT   1.75
#define TEMPLE_ROOM_SCROLL_TEXT_Z        -0.7f
#define TEMPLE_ROOM_SCROLL_SHADOW_COLOUR 0xf000
#define TEMPLE_ROOM_SCROLL_TEXT_COLOUR   0xfff0
#ifdef VERSION_BW1WCI
#define TEMPLE_ROOM_SCROLL_TYKE_TEXT_COLOUR 0xffff
#endif
#define TEMPLE_ROOM_UPDATE_FRAMES 32
#define TEMPLE_ROOM_HAND_COLOUR   0xffe0e0e0

// BW1W120 005760c0 BW1M119 013323b0
bool ProcessGestureOrKey(wchar_t* text, float text_scale, float scale, float text_size, float shadow_offset, float left,
                         float top, float fade_top, float right, float box_bottom, float fade_bottom, float bottom,
                         float z, float& y, float& height, LH3DColor& colour, LH3DColor& shadow_colour);

// BW1W120 00e36114 BW1M119 01b83a40
static int ScrollOffset;
// BW1W120 00e36124 BW1M119 01b53a08
static bool32_t ScrollTextureLoaded;
// BW1W120 00e36128 BW1M119 01b53a04
static int field_0xe36128;
// BW1W120 00e3612c BW1M119 01b53980
static unsigned long ScrollLineCounter;
// BW1W120 00e36130 BW1M119 01b5397c
static uint8_t FrameCounter;
// BW1W120 00e3613c BW1M119 01b53964
static int field_0xe3613c;

float            TempleRoom::ScrollTextAreaWidth = 237.0f;
float            TempleRoom::ScrollTextAreaHeight = 255.0f;
unsigned long    TempleRoom::ScrollVisibleLines = TEMPLE_ROOM_SCROLL_VISIBLE_LINES;
BINDABLE_ACTIONS TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
unsigned long    TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_05;

wchar_t        TempleRoom::ScrollLine[TEMPLE_ROOM_SCROLL_LINE_LENGTH];
uint8_t        TempleRoom::ScrollTexturePixels[TEMPLE_ROOM_SCROLL_TEXTURE_PIXELS][3];
LHPoint        TempleRoom::HandUp(0.0f, 1.0f, 0.0f);
LHPoint        TempleRoom::HandPos;
LHPoint        TempleRoom::HandPosition;
unsigned long  TempleRoom::ScrollLineHeight = TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH / ScrollVisibleLines;
LHPoint        TempleRoom::HitUV;
bool32_t       TempleRoom::MouseHeld;
int            TempleRoom::ScrollState;
int            TempleRoom::PressedControl;
bool           TempleRoom::DrawHandPending;
bool32_t       TempleRoom::RotateNameScrolls;
float          TempleRoom::HighlightTime;
GatheringText* TempleRoom::ScrollFont;
KEYALIGN       TempleRoom::ToolTipAlign;

void TempleRoom::InitNameScrolls(char** names, int count)
{
	SubmeshNameData* subMeshNames = reinterpret_cast<SubmeshNameData*>(inner_room->Mesh->GetNameData());
	for (int i = 0; i < count; i++)
	{
		NameScrollSubMeshes[i] = -1;
		if (subMeshNames != NULL)
		{
			for (int index = 0; index < (int)subMeshNames->Count; index++)
			{
				if (_stricmp(names[i], subMeshNames->Names[index].Name) == 0)
				{
					NameScrollSubMeshes[i] = index;
					break;
				}
			}
		}
	}
}

void TempleRoom::DrawNameScrolls(int count, int fade, int highlighted, wchar_t** names, unsigned long (*colours)[3],
                                 float size_scale, float width_scale)
{
	GatheringText*   font = GatheringText::gamefont[GAME_FONT_DEFAULT];
	SubmeshNameData* subMeshNames = reinterpret_cast<SubmeshNameData*>(inner_room->Mesh->GetNameData());
	LH3DMaterial::g_list_render_func = LH3DMaterial::g_list_render_func_global_alpha;
	int pulse = sin((float)(GetTickCount() & 0x3ff) * (TWO_PI / 1024.0f)) * 24.0 + 230.0;
	if (fade != 0)
	{
		int alpha = fade / 4;
		for (int i = 0; i < count; i++)
		{
			bool isHighlighted = highlighted == i;
			if (NameScrollSubMeshes[i] >= 0)
			{
				SubmeshName& subMesh = subMeshNames->Names[NameScrollSubMeshes[i]];
				wchar_t*     name = names[i];
				LHMatrix     matrix = subMesh.Transform;
				LHPoint      centre = (subMesh.BoxMax + subMesh.BoxMin) * 0.5f;
				matrix.TransformPoint(centre);
				matrix.NormaliseMatrixOnly();
				LHPoint& rowY = matrix.GetVectorY();
				rowY.x = -rowY.x;
				rowY.y = -rowY.y;
				rowY.z = -rowY.z;
				matrix.GetPos() = centre;
				int   length = wcslen(name);
				float size = size_scale * 2.1f;
				float width = font->GetStringWidth(name, length, size, width_scale) * 0.8f;
				int   axisX = 1;
				if (RotateNameScrolls)
				{
					axisX = 0;
				}
				float     scale = width_scale * 0.8f;
				float     y = size * -0.5f;
				float     x = width * -0.5f;
				LH3DColor shadow(0, 0, 0, alpha);
				font->DrawTextRawOriented(matrix, axisX, 2, name, wcslen(name), x, y - size_scale * 0.21f, -0.4f, size,
				                          scale, &shadow, true, NULL);
				font->DrawTextRawOriented(matrix, axisX, 2, name, wcslen(name), x, y, -0.6f, size, scale,
				                          isHighlighted ? &LH3DColor(pulse, pulse, pulse, alpha)
				                          : colours     ? &LH3DColor(colours[i][0], colours[i][1], colours[i][2], alpha)
				                                        : &LH3DColor(200, 200, 50, alpha),
				                          true, NULL);
			}
		}
	}
	LH3DMaterial::g_list_render_func = LH3DMaterial::g_list_render_func_normal;
}

TempleRoom::TempleRoom(const char* name)
{
	OnClearMap();
	inner_room = NEW(118) InnerRoom;
	camera = NEW(119) InnerCamera;
	strcpy(this->name, name);
	SelectedControl = -1;
	HitSubMesh = -1;
	HitLocalPoint = LHPoint(0.0f, 0.0f, 0.0f);
	Controls = NULL;
	NumControls = 0;
	field_0x30 = 0;
	EngineInitialised = false;
	HandOverControl = false;
	ControlDrawData = NULL;
	field_0x38 = 1;
	camera->State = INNER_CAMERA_STATE_FLY;
	MouseState = TEMPLE_ROOM_MOUSE_IDLE;
	FogMin = 60.0f;
	FogMax = 200.0f;
}

void TempleRoom::InitEngine() {}

TempleRoom::~TempleRoom()
{
	delete inner_room;
	delete camera;
	DeleteOptionData();
}

void TempleRoom::InitEngine(char* mesh_name, char* floor_mesh_name, char* lights_name, char* camera_name)
{
	LHReleasedOSFile file;
	if (!EngineInitialised)
	{
		EngineInitialised = true;
		inner_room->InitMesh(LHPoint(0.0f, 0.0f, 0.0f), mesh_name, floor_mesh_name);
		inner_room->InitLights(lights_name);
		camera->Init(camera_name);
		if (!ScrollTextureLoaded)
		{
			file.Open(TEMPLE_ROOM_SCROLL_TEXTURE_PATH, LH_FILE_READ_ONLY);
			file.Read(ScrollTexturePixels, sizeof(ScrollTexturePixels), NULL);
			file.Close();
			ScrollTextureLoaded = true;
		}
		MouseHeld = false;
		ScrollState = 0;
		ScrollOffset = 0;
	}
}

void TempleRoom::CloseEngine()
{
	if (EngineInitialised)
	{
		EngineInitialised = false;
		inner_room->CloseLights();
		inner_room->CloseMesh();
		camera->Close();
	}
}

bool32_t TempleRoom::LoadOptionData(char* file_name, unsigned long count, int (**set_callbacks)(CallbackData&),
                                    int (**get_callbacks)(CallbackData&), ControlDescriptionData* controls)
{
	LH3DMesh*        mesh = LH3DMesh::CreateFromHD(file_name, 0);
	SubmeshNameData* subMeshNames = reinterpret_cast<SubmeshNameData*>(mesh->GetNameData());
	Controls = NEW(222) SubOptionEntry* [count];
	unsigned long i = 0;
	for (unsigned long control = 0; control < count; control++)
	{
		char* controlName = controls[i].Name;
		if (strstr(controlName, "LH_Button") || strstr(controlName, "LH_Buttom") || strstr(controlName, "LH_BUTTON"))
		{
			int subMesh = FindSubMeshByName(subMeshNames, controlName);
			Controls[i] = NEW(232) SubOptionEntryButton(set_callbacks[i], get_callbacks[i], subMesh);
			i++;
		}
		else if (strstr(controlName, "LH_CheckBox"))
		{
			int subMesh = FindSubMeshByName(subMeshNames, controlName);
			if (strstr(controlName, "_Unchecked"))
			{
				Controls[i] = NEW(244) SubOptionEntryCheckBoxUnChecked(set_callbacks[i], get_callbacks[i], subMesh);
			}
			else if (strstr(controlName, "_Checked"))
			{
				Controls[i] = NEW(248) SubOptionEntryCheckBoxChecked(set_callbacks[i], get_callbacks[i], subMesh);
			}
			i++;
		}
		else if (strstr(controlName, "LH_Slider"))
		{
			char partName[0x40];
			sprintf(partName, "%s%s", controlName, "Track");
			int track = FindSubMeshByName(subMeshNames, partName);
			sprintf(partName, "%s%s", controlName, "Thumb");
			int thumb = FindSubMeshByName(subMeshNames, partName);
			Controls[i] = NEW(268) SubOptionEntrySlider(set_callbacks[i], get_callbacks[i], track, thumb);
			i++;
		}
		else if (strstr(controlName, "LH_Picture") || strstr(controlName, "LH_PICTURE"))
		{
			int subMesh = FindSubMeshByName(subMeshNames, controlName);
			Controls[i] = NEW(276) SubOptionEntryPicture(set_callbacks[i], get_callbacks[i], subMesh);
			i++;
		}
		else if (strstr(controlName, "LH_Scroll") || strstr(controlName, "LH_SCROLL"))
		{
			int subMesh = FindSubMeshByName(subMeshNames, controlName);
			Controls[i] = NEW(284) SubOptionEntryScroll(set_callbacks[i], get_callbacks[i], subMesh);
			i++;
		}
		else if (strstr(controlName, "LH_Text"))
		{
			int subMesh = FindSubMeshByName(subMeshNames, controlName);
			Controls[i] = NEW(292) SubOptionEntryText(set_callbacks[i], get_callbacks[i], subMesh);
			i++;
		}
		else if (strstr(controlName, "LH_ListBox"))
		{
			int subMesh = FindSubMeshByName(subMeshNames, controlName);
			Controls[i] = NEW(300) SubOptionEntryListBox(set_callbacks[i], get_callbacks[i], subMesh);
			i++;
		}
		else if (strstr(controlName, "LH_FRAME"))
		{
			int subMesh = FindSubMeshByName(subMeshNames, controlName);
			Controls[i] = NEW(308) SubOptionEntryFrame(set_callbacks[i], get_callbacks[i], subMesh);
			i++;
		}
	}
	NumControls = count;
	ControlDrawData = NEW(326) SubMeshDrawData[count];
	bool32_t sorted = false;
	while (!sorted)
	{
		sorted = true;
		for (unsigned long j = 0; j < NumControls - 1; j++)
		{
			if (Controls[j]->SubMesh > Controls[j + 1]->SubMesh)
			{
				SubOptionEntry* entry = Controls[j];
				Controls[j] = Controls[j + 1];
				Controls[j + 1] = entry;
				sorted = false;
			}
		}
	}
	mesh->Release();
	return true;
}

void TempleRoom::DeleteOptionData()
{
	for (uint32_t i = 0; i < NumControls; i++)
	{
		delete Controls[i];
	}
	delete[] Controls;
	delete[] ControlDrawData;
}

uint32_t TempleRoom::FindSubMeshByName(SubmeshNameData* sub_mesh_names, char* name)
{
	for (uint32_t i = 0; i < sub_mesh_names->Count; i++)
	{
		SubmeshName& subMesh = sub_mesh_names->Names[i];
		if (_stricmp(subMesh.Name, name) == 0)
		{
			return i;
		}
	}
	char message[0x80];
	sprintf(message, "Paul - could not find option %s in temple room file.", name);
	return 0;
}

void TempleRoom::StartFadeToOutsideWorld()
{
	Temple::FadeColour = 0xffffff;
	Temple::FadeTarget = 1.0f;
	Temple::FadeLevel = 0.0f;
	Temple::FadeCount = 0;
}

unsigned long TempleRoom::FormatTextureForScroll(LH3DTexture* texture, GatheringText* font, wchar_t* text,
                                                 unsigned long offset, SubmeshName* sub_mesh)
{
	unsigned long firstLine = offset / ScrollLineHeight;
	float         left = 0.0f;
	float         row = 0.0f;
#ifdef VERSION_BW1WCI
	LH3DColor  creatureColour(0xff, 0xff, 0, 0xff);
	LH3DColor  tykeColour(0xff, 0xff, 0xff, 0xff);
	LH3DColor* textColour = &creatureColour;
#endif
	uint32_t textureColour = TEMPLE_ROOM_SCROLL_TEXT_COLOUR;
	ResetScrollTexture(texture, offset);
	uint16_t* pixels = texture->GetSRamTex()->Lock256x256(false);
	ScrollLineCounter = 0;
	LH3DTech::g_current_matrix = &LH3DTech::g_world_to_clipping;
	LHMatrix matrix;
	float    widthScale;
	float    heightScale;
	if (sub_mesh != NULL)
	{
		matrix = sub_mesh->Transform;
		LHPoint high, low;
		high = sub_mesh->BoxMax;
		low = sub_mesh->BoxMin;
		matrix.TransformPoint(high);
		matrix.TransformPoint(low);
		LHPoint centre = (high + low) * 0.5f;
		matrix.NormaliseMatrixOnly();
		LHMatrix inverse;
		inverse.SetInverse(matrix);
		LHPoint localHigh;
		LHPoint localLow;
		inverse.TransformPoint(localHigh, high);
		inverse.TransformPoint(localLow, low);
		LHPoint& rowZ = matrix.GetVectorZ();
		rowZ.x = -rowZ.x;
		rowZ.y = -rowZ.y;
		rowZ.z = -rowZ.z;
		LHPoint& rowY = matrix.GetVectorY();
		rowY.x = -rowY.x;
		rowY.y = -rowY.y;
		rowY.z = -rowY.z;
		matrix.GetPos() = centre;
		widthScale = (float)fabs(localHigh.z - localLow.z) / ((256.0f / ScrollTextAreaWidth) * 256.0f);
		heightScale = (float)fabs(localHigh.y - localLow.y) / ((256.0f / ScrollTextAreaHeight) * 256.0f);
	}
	wchar_t  token[16];
	bool32_t done = false;
	while (!done)
	{
		memset(ScrollLine, 0, sizeof(ScrollLine));
		text = GetNextScrollLine(text);
		if (text != NULL)
		{
			if (ScrollLine[0] == TEMPLE_ROOM_LINE_MARK_GESTURE || ScrollLine[0] == TEMPLE_ROOM_LINE_MARK_KEY)
			{
				bool32_t isKey;
				if (ScrollLine[0] == TEMPLE_ROOM_LINE_MARK_KEY)
				{
					swprintf(token, L"$m%d", ScrollLine[1] - TEMPLE_ROOM_NUMBER_CHAR_BASE);
					isKey = true;
				}
				else
				{
					swprintf(token, L"$g%d", ScrollLine[1] - TEMPLE_ROOM_NUMBER_CHAR_BASE);
					isKey = false;
				}
				if (ScrollLineCounter > firstLine)
				{
					if (sub_mesh != NULL)
					{
						float y = (float)ScrollLineHeight * row - offset % ScrollLineHeight;
						if (y >= -(int)ScrollLineHeight && y <= 256.0f)
						{
							float   xOffset = (left - TEMPLE_ROOM_SCROLL_CENTRE) * widthScale;
							float   yOffset = (y - TEMPLE_ROOM_SCROLL_CENTRE) * heightScale;
							LHPoint position =
								matrix.GetPos() + matrix.GetVectorZ() * xOffset + matrix.GetVectorY() * yOffset;
							LHPoint topLeft = matrix.GetPos() +
							                  matrix.GetVectorZ() * (-TEMPLE_ROOM_SCROLL_CENTRE * widthScale) +
							                  matrix.GetVectorY() * (-TEMPLE_ROOM_SCROLL_CENTRE * heightScale);
							LHPoint bottomRight = matrix.GetPos() +
							                      matrix.GetVectorZ() * (TEMPLE_ROOM_SCROLL_CENTRE * widthScale) +
							                      matrix.GetVectorY() * (TEMPLE_ROOM_SCROLL_CENTRE * heightScale);
							LHPoint nextPosition =
								position + matrix.GetVectorY() * (float)ScrollLineHeight * heightScale;
							float screenLeft;
							float screenTop;
							float screenRight;
							float screenBottom;
							float x;
							float lineTop;
							float nextX;
							float lineBottom;
							float depth;
							float otherDepth;
							if (LH3DTech::ProjectPoint(&topLeft, &screenLeft, &screenTop, &otherDepth) &&
							    LH3DTech::ProjectPoint(&bottomRight, &screenRight, &screenBottom, &otherDepth) &&
							    LH3DTech::ProjectPoint(&position, &x, &lineTop, &depth) == 2 &&
							    LH3DTech::ProjectPoint(&nextPosition, &nextX, &lineBottom, &otherDepth) == 2)
							{
								LH3DColor colour(0xff, 0xff, 0xff, 0xff);
								LH3DColor shadow(0, 0, 0, 0xff);
								float     size = abs(lineBottom - lineTop);
								float     height = 0.0f;
								float     tokenY = lineTop + 2.0f * size;
								if (isKey)
								{
									tokenY += size;
								}
								ProcessGestureOrKey(token, 1.0f, 1.0f, size, 2.0f, screenLeft, screenTop, screenTop,
								                    screenRight, screenBottom, screenBottom, screenBottom, depth - 0.7f,
								                    tokenY, height, colour, shadow);
							}
						}
					}
					row += 1.0f;
				}
			}
			else
			{
				float width = font->GetStringWidth(ScrollLine, wcslen(ScrollLine), ScrollLineHeight,
				                                   TEMPLE_ROOM_SCROLL_TEXT_ASPECT);
				left = (256.0f - width) * 0.5f;
#ifdef VERSION_BW1WCI
				if (wcscmp(ScrollLine, L"<TYKETEXTCOLOUR>") == 0)
				{
					textColour = &tykeColour;
					textureColour = TEMPLE_ROOM_SCROLL_TYKE_TEXT_COLOUR;
					continue;
				}
				if (wcscmp(ScrollLine, L"<CREATURETEXTCOLOUR>") == 0)
				{
					textColour = &creatureColour;
					textureColour = TEMPLE_ROOM_SCROLL_TEXT_COLOUR;
					continue;
				}
#endif
				if (ScrollLineCounter > firstLine)
				{
					float y = (float)ScrollLineHeight * row - offset % ScrollLineHeight;
					if (sub_mesh == NULL)
					{
						font->DrawText2Texture(pixels, TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH, ScrollLine, wcslen(ScrollLine),
						                       left + 1.0f, y + 1.0f, ScrollLineHeight, TEMPLE_ROOM_SCROLL_TEXT_ASPECT,
						                       TEMPLE_ROOM_SCROLL_SHADOW_COLOUR);
						font->DrawText2Texture(pixels, TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH, ScrollLine, wcslen(ScrollLine),
						                       left, y, ScrollLineHeight, TEMPLE_ROOM_SCROLL_TEXT_ASPECT,
						                       textureColour);
					}
					else
					{
						font->GetStringWidth(ScrollLine, wcslen(ScrollLine), ScrollLineHeight,
						                     TEMPLE_ROOM_SCROLL_TEXT_ASPECT);
						if (y >= -(int)ScrollLineHeight && y <= 256.0f)
						{
							float aspect = widthScale * TEMPLE_ROOM_SCROLL_TEXT_ASPECT / heightScale;
							float textY = (y - TEMPLE_ROOM_SCROLL_CENTRE) * heightScale;
							float textX = left - TEMPLE_ROOM_SCROLL_CENTRE;
							font->DrawTextRawOriented(matrix, 2, 1, ScrollLine, wcslen(ScrollLine),
							                          (textX + 1.0f) * widthScale, textY + heightScale,
							                          TEMPLE_ROOM_SCROLL_TEXT_Z, ScrollLineHeight * heightScale, aspect,
							                          &LH3DColor(0, 0, 0, 0xff), true, NULL);
							font->DrawTextRawOriented(matrix, 2, 1, ScrollLine, wcslen(ScrollLine), textX * widthScale,
							                          textY, TEMPLE_ROOM_SCROLL_TEXT_Z, ScrollLineHeight * heightScale,
							                          aspect,
#ifdef VERSION_BW1WCI
							                          textColour, true, NULL);
#else
							                          &LH3DColor(0xff, 0xff, 0, 0xff), true, NULL);
#endif
						}
					}
					row += 1.0f;
				}
			}
		}
		else
		{
			done = true;
		}
	}
	texture->GetSRamTex()->UnlockLock256x256();
	return ScrollLineCounter * ScrollLineHeight;
}

wchar_t* TempleRoom::GetNextScrollLine(wchar_t* text)
{
	for (uint32_t i = 0; i < TEMPLE_ROOM_SCROLL_LINE_LENGTH; i++)
	{
		if (text[i] == L'<')
		{
			switch (text[i + 1])
			{
			case L'E':
				wcsncpy(ScrollLine, text, i);
				return NULL;
			case L'N':
				wcsncpy(ScrollLine, text, i);
				ScrollLineCounter++;
				return text + i + 3;
			}
		}
	}
	return NULL;
}

void TempleRoom::Update()
{
	if (!EngineInitialised)
	{
		InitEngine();
	}
	FrameCounter++;
	if (FrameCounter > TEMPLE_ROOM_UPDATE_FRAMES)
	{
		FrameCounter = 0;
	}
	if (HighlightTime > 0.0f)
	{
		HighlightTime -= LH3DTech::g_delta_time;
		if (HighlightTime < 0.0f)
		{
			HighlightTime = 0.0f;
		}
	}
}

void TempleRoom::DrawHand()
{
	if (DrawHandPending && !Temple::MultiplayerCitadel)
	{
		CHand* hand = GGame::g_game->MyInterface()->GetRenderHand();
		if (hand != NULL && !FrontEnd::CursorOn && !(LHSystem::GetMouse().ImageMode & LH_MOUSE_IMAGE_TYPE_ARROW))
		{
			hand->PrepareForDrawing();
			hand->DynamicShadow->SetColorSpecular(TEMPLE_ROOM_HAND_COLOUR, 0);
			hand->Draw();
		}
		DrawHandPending = false;
	}
}

void TempleRoom::PreToolTipProcess() {}

void TempleRoom::PostToolTipProcess()
{
	uint32_t state = camera->State;
	if (state == INNER_CAMERA_STATE_INTRO || state == INNER_CAMERA_STATE_THROUGH_DOOR)
	{
		ToolTipAction = BINDABLE_ACTION_NONE;
		ToolTipText = 0;
		ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
	}
}

void TempleRoom::PreDraw()
{
	if (!EngineInitialised)
	{
		InitEngine();
	}
	for (uint32_t i = 0; i < NumControls; i++)
	{
		bool32_t highlighted = HitSubMesh == Controls[i]->SubMesh;
		Controls[i]->GetSubMeshData(ControlDrawData[i], SelectedControl == i, highlighted);
	}
}

void TempleRoom::Draw()
{
	CurrentHitSubMesh = inner_room->Draw(false, ControlDrawData, NumControls);
	SubmeshNameData* subMeshNames = reinterpret_cast<SubmeshNameData*>(inner_room->Mesh->GetNameData());
	SubmeshName&     subMesh = subMeshNames->Names[CurrentHitSubMesh];
	LHPoint          boxMin = subMesh.BoxMin;
	LHPoint          boxMax = subMesh.BoxMax;
	HitUV = LH3DMesh::g_local_point;
	HitUV.x = (HitUV.x - boxMin.x) / (boxMax.x - boxMin.x);
	HitUV.y = (HitUV.y - boxMin.y) / (boxMax.y - boxMin.y);
	HitUV.z = (HitUV.z - boxMin.z) / (boxMax.z - boxMin.z);
	if (MouseState == TEMPLE_ROOM_MOUSE_IDLE)
	{
		if (HitSubMesh != CurrentHitSubMesh)
		{
			HighlightTime = TEMPLE_ROOM_HIGHLIGHT_DURATION;
		}
		HitSubMesh = CurrentHitSubMesh;
	}
	HitLocalPoint = LH3DMesh::g_local_point;
	HandPos = LH3DMesh::g_world_point;
	int mouseX;
	int mouseY;
#if defined(VERSION_BW1W130)
	if (LHSystem::GloveActive)
	{
		mouseX = nXPos;
		mouseY = nYPos;
	}
	else
#endif
	{
		mouseX = LHSystem::GetMouse().Pos().X();
		mouseY = LHSystem::GetMouse().Pos().Y();
	}
	float   distance;
	float   angle;
	float   height;
	bool    onFloor;
	LHPoint point;
	if (camera->RayCast(mouseX, mouseY, inner_room, &distance, &angle, &height, &onFloor, &point) && onFloor)
	{
		HandPos = point;
		HandUp = camera->HitNormal;
	}
	HandPosition = HandPos;
	DrawAdditional(false);
	inner_room->DrawGlow(false);
}

void TempleRoom::DrawAdditional(bool reflection)
{
	Citadel* citadel = GGame::g_game->MyPlayer()->GetCitadel();
	if (LH3DLevelOfDetail::g_citadellod.People && DrawHandPending && citadel != NULL && citadel->People != NULL)
	{
#if defined(VERSION_BW1WCI)
		if (GGame::g_game->temple->ActiveRoom == GGame::g_game->temple->GetRoom(TEMPLE_ROOM_CREDITS))
		{
			return;
		}
#endif
		citadel->People->Draw(reflection);
		InnerRoom::SetDoorMatrices();
	}
}

void TempleRoom::TriggerIntroCamera(bool snap, Zoomer3d* position, Zoomer3d* focus)
{
	if (!EngineInitialised)
	{
		InitEngine();
	}
	camera->TriggerIntro(snap, position, focus);
}

void TempleRoom::ResetScrollTexture(LH3DTexture* texture, unsigned long offset)
{
	int row = 0;
	offset %= TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH;
	uint16_t* pixels = texture->GetSRamTex()->Lock256x256(false);

	unsigned long i;
	for (i = offset * TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH; i < TEMPLE_ROOM_SCROLL_TEXTURE_PIXELS; i++)
	{
		pixels[row++] = 0xf000 | ((ScrollTexturePixels[i][0] >> 4) << 8) | ((ScrollTexturePixels[i][1] >> 4) << 4) |
		                (ScrollTexturePixels[i][2] >> 4);
	}
	for (i = 0; i < offset * TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH; i++)
	{
		pixels[row++] = 0xf000 | ((ScrollTexturePixels[i][0] >> 4) << 8) | ((ScrollTexturePixels[i][1] >> 4) << 4) |
		                (ScrollTexturePixels[i][2] >> 4);
	}
	texture->GetSRamTex()->UnlockLock256x256();
}

bool32_t TempleRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	uint32_t hovered;
	HandOverControl = false;
	if (MouseState == TEMPLE_ROOM_MOUSE_IDLE)
	{
		for (uint32_t i = 0; i < NumControls; i++)
		{
			if (Controls[i]->SubMesh == HitSubMesh)
			{
				HandOverControl = true;
				hovered = i;
			}
		}
	}
	else if (MouseState == TEMPLE_ROOM_MOUSE_ON_CONTROL)
	{
		Controls[PressedControl]->UpdateMouse(coord, message, HitSubMesh == CurrentHitSubMesh);
	}
	bool showing = false;
	if (SetupBox::GetCurrentActiveBox() != NULL && DialogBoxBase::LastShown != NULL &&
	    DialogBoxBase::LastShown->setup_box == SetupBox::GetCurrentActiveBox())
	{
		showing = DialogBoxBase::LastShown->WantsMouseControl();
	}
	SetupBox::Showing = showing;
	bool32_t blocked = SetupBox::Showing && SetupBox::GetCurrentActiveBox() != NULL;
	bool32_t doubleClick = false;
	if (GGame::g_game->help_system != NULL)
	{
		if (GGame::g_game->help_system->WideScreen)
		{
			blocked = true;
		}
		if (!GGame::g_game->help_system->WideScreen && !blocked)
		{
			switch (message)
			{
			case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
			case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
				MouseHeld = true;
				if (HandOverControl)
				{
					if (Controls[hovered]->Enabled)
					{
						MouseState = TEMPLE_ROOM_MOUSE_ON_CONTROL;
						PressedControl = hovered;
						Controls[hovered]->UpdateMouse(coord, message, HandOverControl);
					}
					SelectedControl = hovered;
				}
				else
				{
					MouseState = TEMPLE_ROOM_MOUSE_OFF_CONTROL;
				}
				break;
			case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
			case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
				MouseHeld = false;
				MouseState = TEMPLE_ROOM_MOUSE_IDLE;
				break;
			case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_DOUBLE_CLICK:
				doubleClick = true;
				break;
			}
		}
		if (blocked)
		{
			MouseHeld = false;
			ScrollState = 0;
			MouseState = TEMPLE_ROOM_MOUSE_IDLE;
		}
	}
	camera->Update(inner_room, LH3DTech::g_delta_time * 0.001f,
	               blocked       ? 0
	               : doubleClick ? 2
	                             : MouseHeld,
	               blocked ? 0 : ScrollState, coord, MouseState == TEMPLE_ROOM_MOUSE_OFF_CONTROL);
	return true;
}

bool32_t TempleRoom::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	if (SelectedControl != -1)
	{
		return Controls[SelectedControl]->UpdateKeyboard(key, modifiers);
	}
	return false;
}

void TempleRoom::SetCameraToLookAtSubMesh(uint32_t sub_mesh, float pitch, float yaw, float roll)
{
	camera->FocusOnSubMesh(inner_room->Mesh, sub_mesh, pitch, yaw, roll);
}

void TempleRoom::ClearText(wchar_t* text)
{
	UNICODE_sprintf(text, L"%s", "");
}

void TempleRoom::EndText(wchar_t* text)
{
	if (text != NULL)
	{
		wcscat(text, L"<E>");
	}
}

void TempleRoom::AddNewLine(wchar_t* text)
{
	if (wcslen(text) + wcslen(L"<N>") < TEMPLE_ROOM_MAX_TEXT && text != NULL)
	{
		wcscat(text, L"<N>");
	}
}

void TempleRoom::InitCommon()
{
	ScrollFont = GatheringText::gamefont[GAME_FONT_DEFAULT];
}

void TempleRoom::DestroyCommon()
{
	ScrollFont = NULL;
}

long TempleRoom::FindProperTextOffset(unsigned long num_lines, long offset)
{
	offset = GJUtils::Max2(0L, offset);
	unsigned long visibleHeight = ScrollVisibleLines * ScrollLineHeight;
	long          maxOffset = visibleHeight > num_lines ? 0 : num_lines - visibleHeight;
	offset = GJUtils::Min2(offset, maxOffset);
	return offset;
}

void TempleRoom::OnClearMap()
{
	ScrollVisibleLines = TEMPLE_ROOM_SCROLL_VISIBLE_LINES;
	ScrollLineHeight = TEMPLE_ROOM_SCROLL_TEXTURE_WIDTH / TEMPLE_ROOM_SCROLL_VISIBLE_LINES;
	memset(ScrollTexturePixels, 0, sizeof(ScrollTexturePixels));
	ScrollTextureLoaded = false;
	field_0xe36128 = 0;
	memset(ScrollLine, 0, sizeof(ScrollLine));
	ScrollLineCounter = 0;
	FrameCounter = 0;
	HighlightTime = 0.0f;
	HitUV.x = 0.0f;
	HitUV.y = 0.0f;
	ScrollFont = NULL;
	field_0xe3613c = 0;
	ToolTipAction = BINDABLE_ACTION_MOVE;
	ToolTipText = HELP_TEXT_TOOLTIP_05;
	ToolTipAlign = KEYALIGN_ANCHOR_LEFT;
	MouseHeld = false;
	ScrollState = 0;
	ScrollOffset = 0;
	PressedControl = 0;
	HandPosition.Set(0.0f, 0.0f, 0.0f);
	HandPos.Set(0.0f, 0.0f, 0.0f);
	HandUp.Set(0.0f, 1.0f, 0.0f);
	DrawHandPending = false;
}

void TempleRoom::OnEnterRoom()
{
	GScript::StopHelpScripts();
	HelpSystem* help = GGame::g_game->help_system;
	if (help != NULL && GGame::g_game->temple->HelpSuppressed == 0 && help->HelpSystemOn && help->HelpLevel != 0 &&
	    HelpScriptName[0] != '\0')
	{
		Temple::StartTempleScript(HelpScriptName);
	}
}
