#include "JCMisc.h"

#include <io.h>      /* For _unlink */
#include <math.h>    /* For cos */
#include <stddef.h>  /* For offsetof */
#include <stdio.h>   /* For sprintf, fopen, fwrite, fclose */
#include <string.h>  /* For memset, strcat */
#include <windows.h> /* For BITMAPINFOHEADER, RGBQUAD, BitBlt, CreateDIBSection, LoadImageA, min */

#include <Lionhead/LH3DLib/development/CheveauxDeFeu.h>     /* For class CheveauxDeFeu */
#include <Lionhead/LH3DLib/development/ExtraBone.h>         /* For struct ExtraBone */
#include <Lionhead/LH3DLib/development/LH3DAnim.h>          /* For struct LH3DAnim */
#include <Lionhead/LH3DLib/development/LH3DColor.h>         /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LH3DDynamicShadow.h> /* For struct LH3DDynamicShadow */
#include <Lionhead/LH3DLib/development/LH3DIsland.h>        /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DMapCoords.h>     /* For struct LH3DMapCoords */
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>      /* For struct LH3DMaterial */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For PI_F, HALF_PI_F, QUARTER_PI_F, DEGREES_TO_RADIANS */
#include <Lionhead/LH3DLib/development/LH3DMem.h>           /* For LH3DMem::Alloc */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>          /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DObject.h>        /* For class LH3DObject */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For class LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DSprite.h>        /* For struct LH3DSprite */
#include <Lionhead/LH3DLib/development/LH3DTech.h>          /* For grosse_merde_pos */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>       /* For LH3DTexture::Create */
#include <Lionhead/LH3DLib/development/LH3DVRAMTex.h>       /* For struct LH3DVRAMTex */
#include <Lionhead/LH3DLib/development/LHMatrix.h>          /* For struct LHMatrix */
#include <Lionhead/LH3DLib/development/LHRandom.h>          /* For Random */
#include <Lionhead/LH3DLib/development/SmokyStuff.h>        /* For SmokyStuff::Create */
#include <Lionhead/LH3DLib/development/TShadowInfo.h>       /* For struct TShadowInfo */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>   /* For struct LH_SamplePlayOptions */
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>                /* For LHFileLength, LHLoadData, LHSaveData */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                 /* For LHSys */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For NEW */
#include <Lionhead/LHMultiplayer/ver4.0/LHSession.h>        /* For LHSession::GetUserData */
#include <chlasm/AllMeshes.h>                               /* For MSH_O_ARK */
#include <chlasm/ScriptEnumstwo.h>                          /* For enum SCRIPT_JC_SPECIAL */
#include <chlasm/ScriptSfxEnum.h>                           /* For LH_SCRIPT_SAMPLE_MISSIONARYBOATCREAK_01 */

#include "ColourConstants.h"   /* For White */
#include "GameTimeConstants.h" /* For SecondsPerYear */
#include "Audio.h"
#include "Creature.h"
#include "DeadTree.h"
#include "Game.h"
#include "Global.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Intro.h"
#include "MPFEStartGameData.h"
#include "Map.h"
#include "MapCoords.h"
#include "Player.h"
#include "PlayerProfile.h"
#include "PlayerSymbol.h"
#include "Tree.h"

#ifdef VERSION_BW1WCI
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) < 1000 ? 2 : (line) < 1199 ? 5 : 17))
#endif

struct SymbolBitmapInfo
{
	BITMAPINFOHEADER Header;
	RGBQUAD          Colours[256];
};

// BW1W120 005de460 BW1M119 inlined
static int GetSymbolX(int symbol);
// BW1W120 005de470 BW1M119 inlined
static int GetSymbolY(int symbol);
// BW1W120 005de980 BW1M119 inlined
static void CopyBlock(LH3DSurfDesc* dest, LH3DSurfDesc* source, long source_block, long dest_block);
// BW1W120 005df3a0 BW1M119 01379fa0
static void BuildMipMap(uint8_t* data);

// BW1W120 00d19b28 BW1M119 01b1dfb4
static GTattoo Tattoos[GTATTOO_PLAYERS];
FlyingObjects  FlyingObjects::g_list[FLYING_OBJECTS_LIST_SIZE];
bool32_t       IntroActive = false;
LH3DTexture*   PlayerSymbol::TattooTexture = NULL;
LH3DTexture*   PlayerSymbol::SymbolsTexture = NULL;
LH3DTexture*   PlayerSymbol::OriginalTattooTexture = NULL;
int            PlayerSymbol::NumUserSymbols = 0;
uint8_t*       PlayerSymbol::UserSymbols[PLAYER_SYMBOL_COUNT] = {NULL};
CheveauxDeFeu* Intro::FireBall = NULL;
LH3DMaterial*  Intro::FireBallMaterial = NULL;
bool32_t       Intro::CameraFollowFireBall = false;
bool32_t       Intro::HandAnimFinished = false;
LH3DObject*    Intro::Hand = NULL;
LH3DMesh*      Intro::HandMesh = NULL;
LH3DAnim*      Intro::HandAnim = NULL;
bool32_t       Intro::HandActivated = false;
float          Intro::HandAngle = 0.0f;
long           Intro::HandTime = 0;
long           Intro::HandDelay = 0;
PetitNavire*   PetitNavire::Current = NULL;
#ifdef VERSION_BW1WCI
AndyEye* AndyEye::Current;
#endif

uint32_t* CompressTattoo::Create(Creature* creature)
{
	uint32_t numBlocks = 0;
	uint32_t usedTypes = 0;
	for (int i = 0; i < GTATTOO_SLOTS; i++)
	{
		TattooInfo* info = &creature->Tattoos[i];
		if (info->Slot < GTATTOO_SLOTS)
		{
			int type = info->Type;
			if (PlayerSymbol::UserSymbols[type] != NULL)
			{
				if ((usedTypes & (1 << type)) == 0)
				{
					numBlocks++;
				}
				usedTypes |= 1 << type;
			}
		}
	}

	uint32_t        size = numBlocks * PLAYER_SYMBOL_COMPRESSED_SIZE + sizeof(CompressTattoo);
	CompressTattoo* tattoo = (CompressTattoo*)LH3DMem::Alloc(size);
	tattoo->Size = size;
	tattoo->NumBlocks = numBlocks;
	tattoo->UsedSlots = 0;
	uint8_t* block = (uint8_t*)(tattoo + 1);
	usedTypes = 0;
	uint32_t blockOffsets[PLAYER_SYMBOL_COUNT] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
	for (int slot = 0; slot < GTATTOO_SLOTS; slot++)
	{
		TattooInfo* info = &creature->Tattoos[slot];
		if (info->Slot < GTATTOO_SLOTS)
		{
			int type = info->Type;
			if (PlayerSymbol::UserSymbols[type] != NULL)
			{
				tattoo->UsedSlots |= 1 << slot;
				uint32_t bit = 1 << type;
				if ((usedTypes & bit) == 0)
				{
					blockOffsets[type] = tattoo->Offsets[slot] = block - (uint8_t*)tattoo;
					tattoo->CompressBlock(block, PlayerSymbol::UserSymbols[type]);
					block += PLAYER_SYMBOL_COMPRESSED_SIZE;
				}
				else
				{
					tattoo->Offsets[slot] = blockOffsets[type];
				}
				usedTypes |= bit;
			}
		}
	}
	return (uint32_t*)tattoo;
}

void CompressTattoo::CompressBlock(uint8_t* dest, uint8_t* source)
{
	if (dest != NULL && source != NULL)
	{
		for (int i = 0; i < PLAYER_SYMBOL_COMPRESSED_SIZE; i++)
		{
			*dest++ = (source[1] & 0xf0) | (source[0] >> 4);
			source += 2;
		}
	}
}

void SaveAsRaw(LH3DSurfDesc* surface, char* alpha_path, char* colour_path)
{
	if (colour_path == NULL)
	{
		return;
	}
	int      shift = LH3DTexture::g_b_use_low_res != 0;
	int      pitch = LH3DTexture::g_b_use_low_res ? PLAYER_SYMBOL_TEXTURE_SIZE / 2 : PLAYER_SYMBOL_TEXTURE_SIZE;
	uint8_t* alpha = (uint8_t*)LH3DMem::Alloc(PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE);
	uint8_t* colour = (uint8_t*)LH3DMem::Alloc(PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE * 3);
	for (int y = 0; y < PLAYER_SYMBOL_TEXTURE_SIZE; y++)
	{
		for (int x = 0; x < PLAYER_SYMBOL_TEXTURE_SIZE; x++)
		{
			uint32_t pixel = ((uint16_t*)surface->Surface)[(y >> shift) * pitch + (x >> shift)];
			int      index = y * PLAYER_SYMBOL_TEXTURE_SIZE + x;
			alpha[index] = (pixel >> 8) & 0xf0;
			colour[index * 3] = (pixel >> 4) & 0xf0;
			colour[index * 3 + 1] = pixel & 0xf0;
			colour[index * 3 + 2] = pixel << 4;
		}
	}
	LHSaveData(alpha_path, alpha, PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE, NULL);
	LHSaveData(colour_path, colour, PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE * 3, NULL);
	LH3DMem::Free(alpha);
	LH3DMem::Free(colour);
}

void PlayerSymbol::OpenOnce()
{
	if (SymbolsTexture != NULL)
	{
		return;
	}

	void* data = LH3DMem::AllocClear(PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE * 3);
	LHSaveData(PLAYER_SYMBOL_PLAYERS_PATH, data, PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE * 3, NULL);
	LH3DMem::Free(data);

	data = LH3DMem::AllocClear(PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE);
	LHSaveData(PLAYER_SYMBOL_PLAYERS_ALPHA_PATH, data, PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE, NULL);
	LH3DMem::Free(data);

	data = LH3DMem::AllocClear(PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE * 3);
	LHLoadData(PLAYER_SYMBOL_ORIGINAL_PATH, data, PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE * 3, NULL);
	LHSaveData(PLAYER_SYMBOL_CHOOSE_PATH, data, PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE * 3, NULL);
	LH3DMem::Free(data);

	data = LH3DMem::AllocClear(PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE);
	LHLoadData(PLAYER_SYMBOL_ORIGINAL_ALPHA_PATH, data, PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE, NULL);
	LHSaveData(PLAYER_SYMBOL_CHOOSE_ALPHA_PATH, data, PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE, NULL);
	LH3DMem::Free(data);

	NumUserSymbols = 0;
	SymbolsTexture =
		LH3DTexture::Create(PLAYER_SYMBOL_PLAYERS_PATH, LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	TattooTexture =
		LH3DTexture::Create(PLAYER_SYMBOL_CHOOSE_PATH, LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	OriginalTattooTexture =
		LH3DTexture::Create(PLAYER_SYMBOL_ORIGINAL_PATH, LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	Open();
}

static int GetSymbolX(int symbol)
{
	return (symbol & (PLAYER_SYMBOLS_PER_ROW - 1)) * PLAYER_SYMBOL_SIZE;
}

static int GetSymbolY(int symbol)
{
	return symbol / PLAYER_SYMBOLS_PER_ROW * PLAYER_SYMBOL_SIZE;
}

void LoadBMPSymbol(HBITMAP bitmap, uint8_t* symbol)
{
	uint8_t*         bits = NULL;
	SymbolBitmapInfo info;
	for (int i = 0; i < 256; i++)
	{
		info.Colours[i].rgbBlue = i;
		info.Colours[i].rgbGreen = i;
		info.Colours[i].rgbRed = i;
		info.Colours[i].rgbReserved = 0;
	}
	memset(&info.Header, 0, sizeof(info.Header));
	info.Header.biWidth = PLAYER_SYMBOL_SIZE;
	info.Header.biHeight = PLAYER_SYMBOL_SIZE;
	info.Header.biBitCount = 8;
	info.Header.biPlanes = 1;
	info.Header.biCompression = BI_RGB;
	info.Header.biSize = sizeof(info.Header);

	HDC     screenDC = GetWindowDC(LHSys.screen.MsWindowHandle);
	HBITMAP section = CreateDIBSection(screenDC, (BITMAPINFO*)&info, DIB_RGB_COLORS, (void**)&bits, NULL, 0);
	HDC     destDC = CreateCompatibleDC(NULL);
	HDC     sourceDC = CreateCompatibleDC(NULL);
	if (section != NULL && destDC != NULL && sourceDC != NULL)
	{
		SelectObject(destDC, section);
		SelectObject(sourceDC, bitmap);
		BitBlt(destDC, 0, 0, PLAYER_SYMBOL_SIZE, PLAYER_SYMBOL_SIZE, sourceDC, 0, 0, SRCCOPY);
		for (int y = 0; y < PLAYER_SYMBOL_SIZE; y++)
		{
			for (int x = 0; x < PLAYER_SYMBOL_SIZE; x++)
			{
				symbol[y * PLAYER_SYMBOL_SIZE + x] = bits[(PLAYER_SYMBOL_SIZE - 1 - y) * PLAYER_SYMBOL_SIZE + x];
			}
		}
	}
	if (screenDC != NULL)
	{
		ReleaseDC(LHSys.screen.MsWindowHandle, screenDC);
	}
	if (destDC != NULL)
	{
		DeleteDC(destDC);
	}
	if (sourceDC != NULL)
	{
		DeleteDC(sourceDC);
	}
	if (section != NULL)
	{
		DeleteObject(section);
	}
}

void PlayerSymbol::Open()
{
	Close();
	NumUserSymbols = 0;
	for (int i = 0; i < PLAYER_SYMBOL_COUNT; i++)
	{
		char name[0x100];
		char path[0x200];
		GGame::g_game->path_creator.GetCurrentUserPath(path);
		sprintf(name, PLAYER_SYMBOL_USER_FILE_FORMAT, i + 1);
		strcat(path, name);
		uint32_t length;
		if (LHFileLength(path, &length) != LH_FILE_RESULT_OK || length < PLAYER_SYMBOL_SIZE * PLAYER_SYMBOL_SIZE)
		{
			continue;
		}
		HBITMAP bitmap = (HBITMAP)LoadImageA(NULL, path, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
		if (bitmap == NULL)
		{
			continue;
		}
		if (UserSymbols[i] == NULL)
		{
			UserSymbols[i] = (uint8_t*)LH3DMem::AllocClear(length);
		}
		LoadBMPSymbol(bitmap, UserSymbols[i]);
		DeleteObject(bitmap);

		int      x = GetSymbolX(i);
		int      y = GetSymbolY(i);
		int      row;
		int      column;
		uint8_t* symbol;

		uint8_t* alpha = (uint8_t*)LH3DMem::Alloc(PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE);
		LHLoadData(PLAYER_SYMBOL_CHOOSE_ALPHA_PATH, alpha, PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE,
		           NULL);
		symbol = UserSymbols[i];
		for (row = y; row < y + PLAYER_SYMBOL_SIZE; row++)
		{
			for (column = x; column < x + PLAYER_SYMBOL_SIZE; column++, symbol++)
			{
				alpha[row * PLAYER_SYMBOL_TEXTURE_SIZE + column] = *symbol;
			}
		}
		LHSaveData(PLAYER_SYMBOL_CHOOSE_ALPHA_PATH, alpha, PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE,
		           NULL);
		LH3DMem::Free(alpha);

		uint8_t* colour = (uint8_t*)LH3DMem::Alloc(PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE * 3);
		LHLoadData(PLAYER_SYMBOL_CHOOSE_PATH, colour, PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE * 3,
		           NULL);
		symbol = UserSymbols[i];
		for (row = y; row < y + PLAYER_SYMBOL_SIZE; row++)
		{
			for (column = x; column < x + PLAYER_SYMBOL_SIZE; column++, symbol++)
			{
				colour[(row * PLAYER_SYMBOL_TEXTURE_SIZE + column) * 3 + 0] = *symbol;
				colour[(row * PLAYER_SYMBOL_TEXTURE_SIZE + column) * 3 + 1] = *symbol;
				colour[(row * PLAYER_SYMBOL_TEXTURE_SIZE + column) * 3 + 2] = *symbol;
			}
		}
		LHSaveData(PLAYER_SYMBOL_CHOOSE_PATH, colour, PLAYER_SYMBOL_TEXTURE_SIZE * PLAYER_SYMBOL_TEXTURE_SIZE * 3,
		           NULL);
		LH3DMem::Free(colour);
		NumUserSymbols++;
	}
}

void PlayerSymbol::CloseOnce()
{
	if (SymbolsTexture != NULL)
	{
		SymbolsTexture->Release();
		SymbolsTexture = NULL;
	}
	if (TattooTexture != NULL)
	{
		TattooTexture->Release();
		TattooTexture = NULL;
	}
	if (OriginalTattooTexture != NULL)
	{
		OriginalTattooTexture->Release();
		OriginalTattooTexture = NULL;
	}
}

void PlayerSymbol::Close() {}

void PlayerSymbol::GetCompressData(unsigned char* data, long block)
{
	uint8_t* symbol = UserSymbols[block];
	if (symbol == NULL)
	{
		return;
	}
	for (int i = 0; i < PLAYER_SYMBOL_COMPRESSED_SIZE; i++)
	{
		*data++ = (symbol[1] & 0xf0) | (symbol[0] >> 4);
		symbol += 2;
	}
}

void PlayerSymbol::UncompressBlock(LH3DSurfDesc* surface, long block, unsigned char* data)
{
	int start = (block & ~(PLAYER_SYMBOLS_PER_ROW - 1)) * PLAYER_SYMBOL_SIZE * PLAYER_SYMBOL_SIZE +
	            (block & (PLAYER_SYMBOLS_PER_ROW - 1)) * PLAYER_SYMBOL_SIZE;
	for (int y = 0; y < PLAYER_SYMBOL_SIZE; y++)
	{
		for (int x = 0; x < PLAYER_SYMBOL_SIZE; x++)
		{
			uint16_t value;
			if (x & 1)
			{
				value = *data++ >> 4;
			}
			else
			{
				value = *data & 0xf;
			}
			((uint16_t*)surface->Surface)[start + y * PLAYER_SYMBOL_TEXTURE_SIZE + x] =
				(value << 12) | (value << 8) | (value << 4) | value;
		}
	}
}

void CopyBlock(LH3DSurfDesc* dest, LH3DSurfDesc* source, long source_block, long dest_block)
{
	int size = LH3DTexture::g_b_use_low_res ? PLAYER_SYMBOL_SIZE / 2 : PLAYER_SYMBOL_SIZE;
	int sourcePitch = source->Pitch / 2;
	int destPitch = dest->Pitch / 2;
	int sourceStart = ((source_block & ~(PLAYER_SYMBOLS_PER_ROW - 1)) * size / PLAYER_SYMBOLS_PER_ROW) * sourcePitch +
	                  (source_block & (PLAYER_SYMBOLS_PER_ROW - 1)) * size;
	int destStart = ((dest_block & ~(PLAYER_SYMBOLS_PER_ROW - 1)) * size / PLAYER_SYMBOLS_PER_ROW) * destPitch +
	                (dest_block & (PLAYER_SYMBOLS_PER_ROW - 1)) * size;
	for (int y = 0; y < size; y++)
	{
		for (int x = 0; x < size; x++)
		{
			((uint16_t*)dest->Surface)[destStart + y * destPitch + x] =
				((uint16_t*)source->Surface)[sourceStart + y * sourcePitch + x];
		}
	}
}

void PlayerSymbol::RebuildLocalTattoo(PlayerProfile* profile, Creature* creature, int player_number,
                                      bool32_t use_tattoo_texture, char* export_path)
{
	LH3DTexture* texture = use_tattoo_texture ? TattooTexture : OriginalTattooTexture;
	LH3DSurfDesc tattooSurface;
	texture->Lock(&tattooSurface);
	if (profile != NULL && tattooSurface.Surface != NULL)
	{
		LH3DSurfDesc symbolsSurface;
		SymbolsTexture->Lock(&symbolsSurface);
		if (symbolsSurface.Surface != NULL)
		{
			uint8_t* data = profile->GetPlayerSymbolData();
			if (data != NULL)
			{
				UncompressBlock(&symbolsSurface, player_number, data);
			}
			else
			{
				CopyBlock(&symbolsSurface, &tattooSurface, profile->PlayerSymbol, player_number);
			}
			GPlayer* player = GGame::g_game->GetPlayer(player_number);
			if (GGame::g_game->Initialised && GGame::g_game->IsMultiplayerGame() && player != NULL &&
			    player->StartGameData != NULL && player->StartGameData->ClanBitmapData != NULL &&
			    player->StartGameData->ClanBitmapLength != 0)
			{
				char path[0x400];
				GetTempPathA(sizeof(path) - 1, path);
				char file[0x400];
				GetTempFileNameA(path, "boo", 0, file);
				LHSaveData(file, player->StartGameData->ClanBitmapData, player->StartGameData->ClanBitmapLength, NULL);
				HBITMAP bitmap = (HBITMAP)LoadImageA(NULL, file, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
				if (bitmap != NULL)
				{
					uint8_t* symbol = NEW(482) uint8_t[PLAYER_SYMBOL_SIZE * PLAYER_SYMBOL_SIZE];
					LoadBMPSymbol(bitmap, symbol);
					int size = LH3DTexture::g_b_use_low_res ? PLAYER_SYMBOL_SIZE / 2 : PLAYER_SYMBOL_SIZE;
					int start = ((player_number & ~(PLAYER_SYMBOLS_PER_ROW - 1)) * size / PLAYER_SYMBOLS_PER_ROW) *
					                (symbolsSurface.Pitch / 2) +
					            (player_number & (PLAYER_SYMBOLS_PER_ROW - 1)) * size;
					for (int y = 0; y < size; y++)
					{
						for (int x = 0; x < size; x++)
						{
							((uint16_t*)symbolsSurface.Surface)[y * symbolsSurface.Pitch / 2 + x + start] =
								(symbol[(y * PLAYER_SYMBOL_SIZE / size) * PLAYER_SYMBOL_SIZE +
							            x * PLAYER_SYMBOL_SIZE / size]
							     << 8) |
								0xfff;
						}
					}
					DeleteObject(bitmap);
					delete symbol;
				}
				_unlink(file);
			}
			if (export_path != NULL)
			{
				FILE* file = fopen(export_path, "wb");
				if (file != NULL)
				{
					int size = LH3DTexture::g_b_use_low_res ? PLAYER_SYMBOL_SIZE / 2 : PLAYER_SYMBOL_SIZE;
					int start = ((player_number & ~(PLAYER_SYMBOLS_PER_ROW - 1)) * size / PLAYER_SYMBOLS_PER_ROW) *
					                (symbolsSurface.Pitch / 2) +
					            (player_number & (PLAYER_SYMBOLS_PER_ROW - 1)) * size;
					for (int y = 0; y < PLAYER_SYMBOL_SIZE; y++)
					{
						for (int x = 0; x < PLAYER_SYMBOL_SIZE; x++)
						{
							uint16_t pixel = ((uint16_t*)symbolsSurface
							                      .Surface)[(y * size / PLAYER_SYMBOL_SIZE) * symbolsSurface.Pitch / 2 +
							                                start + x * size / PLAYER_SYMBOL_SIZE];
							int      alpha = pixel >> 12;
							alpha = (alpha << 4) + alpha;
							fwrite(&alpha, 1, 1, file);
						}
					}
					fwrite(profile->CurrentProfile, 1, sizeof(profile->CurrentProfile), file);
					fclose(file);
				}
			}
			SaveAsRaw(&symbolsSurface, PLAYER_SYMBOL_PLAYERS_ALPHA_PATH, PLAYER_SYMBOL_PLAYERS_PATH);
			LH3DVRAMTex* vram = SymbolsTexture->VRAMTex;
			if (vram != NULL)
			{
				SymbolsTexture->YouLostYourVRAM();
				vram->Texture = NULL;
			}
		}
		SymbolsTexture->Unlock();
	}
	if (creature != NULL && tattooSurface.Surface != NULL && creature->TattooData != NULL)
	{
		CompressTattoo* tattoo = (CompressTattoo*)creature->TattooData;
		for (int i = 0; i < GTATTOO_SLOTS; i++)
		{
			if (creature->Tattoos[i].Slot < GTATTOO_SLOTS)
			{
				if (tattoo->UsedSlots & (1 << i))
				{
					GTattoo::AddCompressTattoo(player_number, i, (uint8_t*)tattoo + tattoo->Offsets[i]);
				}
				else
				{
					GTattoo::AddDefaultTattoo(player_number, creature->Tattoos[i].Type, i, &tattooSurface);
				}
			}
		}
	}
	texture->Unlock();
}

float Intro::HandScale = 0.008f;

void PlayerSymbol::CreateFinalTextureSymbols()
{
	char path[256];
	GetTempPath(239, path);
	strcat(path, PLAYER_SYMBOL_USER_LOGO_FILE);
	for (uint32_t i = 0; i < _PLAYER_NAME_COUNT; i++)
	{
		if (GGame::g_game->GetPlayer(i) != NULL && GGame::g_game->GetPlayer(i)->type == PLAYER_TYPE_COMPUTER)
		{
			long symbol = i - 1;
			if (GGame::g_game->LandNumber == 3 && i == 1)
			{
				symbol = i;
			}
			if (GGame::g_game->LandNumber == 5 && i == 1)
			{
				symbol = 2;
			}
			UpdateComputerSumbol(i, symbol);
		}
		else if (GGame::g_game->GetPlayer(i)->GetLeaderInterfaceStatus() != NULL)
		{
			LHPlayer*      player = GGame::g_game->GetPlayer(i)->GetLeaderInterfaceStatus()->GetInterface()->player;
			PlayerProfile* profile = (PlayerProfile*)GGame::g_game->network.session->GetUserData(player);
			PlayerProfile* local = NULL;
			if (i == GGame::g_game->MyPlayer()->GetPlayerNumber() &&
			    GGame::g_game->GetPlayer(i)->GetLeaderInterfaceStatus() == GGame::g_game->MyInterfaceStatus())
			{
				RebuildLocalTattoo(&PlayerProfile::Profile, NULL, GGame::g_game->MyPlayer()->GetPlayerNumber(), true,
				                   NULL);
				local = PlayerProfile::Profile.CreateUserData();
				profile = local;
			}
			if (profile != NULL)
			{
				LHPTR<Creature> creature = GGame::g_game->GetPlayer(i)->creature;
				RebuildLocalTattoo(profile, creature.Get(), i, false,
				                   GGame::g_game->GetPlayer(i)->GetLeaderInterfaceStatus() ==
				                           GGame::g_game->MyInterfaceStatus()
				                       ? path
				                       : NULL);
			}
			if (local != NULL)
			{
				delete local;
			}
		}
	}
	LH3DVRAMTex* vram = SymbolsTexture->VRAMTex;
	if (vram != NULL)
	{
		SymbolsTexture->YouLostYourVRAM();
		vram->Texture = NULL;
	}
}

void FlyingObjects::Add(LHPoint* pos, long index, float radius)
{
	static long next = FLYING_OBJECTS_INDEX_CREATURE + 1;
	if (index == -1)
	{
		index = next++;
		if (next >= FLYING_OBJECTS_LIST_SIZE)
		{
			next = FLYING_OBJECTS_INDEX_CREATURE + 1;
		}
	}
	FlyingObjects* object = &g_list[index];
	object->Pos = *pos;
	object->Radius = radius;
	long cellX = (long)(pos->x / FLYING_OBJECTS_CELL_SIZE);
	long cellZ = (long)(pos->z / FLYING_OBJECTS_CELL_SIZE);
	for (long x = cellX - 1; x <= cellX + 1; x++)
	{
		for (long z = cellZ - 1; z <= cellZ + 1; z++)
		{
			JustMapXZ xz(x, z);
			if (xz.InBounds())
			{
				MapCell* cell = xz.ToMap();
				for (Object* child = cell->FirstObjectFixed; child != NULL; child = child->GetMapChild(*cell))
				{
					switch (child->GetScriptObjectType())
					{
					case SCRIPT_OBJECT_TYPE_DEAD_TREE:
						((DeadTree*)child)->AngleIndex = index;
						break;
					case SCRIPT_OBJECT_TYPE_TREE:
						((Tree*)child)->DrawIndex = index;
						break;
					}
				}
			}
		}
	}
}

void GTattoo::Draw(long flip, long rotate, LH3DTexture* skin, float x, float y, float scale, long player,
                   TattooInfo* info, int index, unsigned char* data)
{
	if (info != NULL && index <= GTATTOO_SLOTS - 1 && index >= 0 && player <= GTATTOO_PLAYERS - 1 && player >= 0)
	{
		if (data == NULL)
		{
			data = Tattoos[player].Data[index];
		}
		g_flip_tattoo = flip;
		g_rotate_tattoo = rotate;
		LH3DColor color(info->Red, info->Green, info->Blue);
		skin->DrawPlayerSymbol(data, &color, x, y, scale);
	}
}

static void BuildMipMap(uint8_t* data)
{
	long size = GTATTOO_SIZE;
	long half = GTATTOO_SIZE / 2;
	while (half >= 4)
	{
		uint8_t* src = data;
		data += size * size;
		uint8_t* dest = data;
		for (long y = 0; y < half; y++)
		{
			for (long x = 0; x < half; x++)
			{
				long i = y * 2 * size + x * 2;
				dest[y * half + x] = (src[i] + src[i + size + 1] + src[i + 1] + src[i + size]) / 4;
			}
		}
		size /= 2;
		half /= 2;
	}
}

void GTattoo::AddDefaultTattoo(long player, long tattoo, long slot, LH3DSurfDesc* surface)
{
	GTattoo* entry = &Tattoos[player];
	uint8_t* dest = entry->Data[slot];
	if (dest == NULL)
	{
		dest = entry->Data[slot] = (uint8_t*)LH3DMem::Alloc(GTATTOO_DATA_SIZE);
	}
	long size = LH3DTexture::g_b_use_low_res ? GTATTOO_SIZE / 2 : GTATTOO_SIZE;
	long offset = (tattoo & 3) * size + ((size / 4) * (tattoo & ~3) * surface->Pitch) / 2;
	long step = (LH3DTexture::g_b_use_low_res != 0) + 1;
	for (long y = 0; y < GTATTOO_SIZE; y++)
	{
		for (long x = 0; x < GTATTOO_SIZE; x++)
		{
			*dest++ = ((uint16_t*)surface->Surface)[(surface->Pitch * y / 2 + x) / step + offset] & 0xf;
		}
	}
	BuildMipMap(entry->Data[slot]);
}

void GTattoo::AddCompressTattoo(long player, long slot, unsigned char* data)
{
	GTattoo* tattoo = &Tattoos[player];
	uint8_t* dest = tattoo->Data[slot];
	if (dest == NULL)
	{
		dest = tattoo->Data[slot] = (uint8_t*)LH3DMem::Alloc(GTATTOO_DATA_SIZE);
	}
	for (long y = 0; y < GTATTOO_SIZE; y++)
	{
		for (long x = 0; x < GTATTOO_SIZE; x++)
		{
			*dest++ = (x & 1) ? (uint16_t)(*data++ >> 4) : (uint16_t)(*data & 0xf);
		}
	}
	BuildMipMap(tattoo->Data[slot]);
}

LHPoint Intro::HandPos(1494.379f, -2.5f, 2091.4739f);
LHPoint Intro::FireBallPos(1416.337f, 0.0f, 2053.503f);
long    Intro::State = INTRO_STATE_NONE;

void Intro::Process()
{
#ifdef VERSION_BW1WCI
	if (AndyEye::Current != NULL)
	{
		AndyEye::Current->Draw();
	}
#endif
	if (State == INTRO_STATE_NONE)
	{
		return;
	}
	switch (State)
	{
	case SJC_CREATE_FIRE_BALL:
		if (FireBall != NULL)
		{
			if (FireBall->State == CHEVEAUX_DE_FEU_STATE_GONE)
			{
				delete FireBall;
				FireBall = NULL;
			}
			else
			{
				FireBall->AddDrawing();
				if (FireBall->State == CHEVEAUX_DE_FEU_STATE_STOPPED)
				{
					State = SJC_FADE_IN_HAND;
				}
				if (CameraFollowFireBall)
				{
					grosse_merde_foc = FireBallPos;
				}
			}
		}
		break;
	case SJC_CREATE_HAND_WITH_KID: {
		Hand->SetNeedClipping(true);
		Hand->Draw();
		if (HandActivated)
		{
			long      frame = Hand->GetCurrentCycleTime();
			LH3DAnim* anim = HandAnim;
			long      next = anim->IsCyclic() ? (LH3DTech::GetGameTimeInc() + frame) % anim->Duration
			                                  : min(anim->Duration - 1, LH3DTech::GetGameTimeInc() + frame);
			if (next < frame)
			{
				Hand->Release();
				Hand = NULL;
				HandAnim->Release();
				HandAnim = NULL;
				HandMesh->Release();
				HandMesh = NULL;
				HandActivated = false;
				State = INTRO_STATE_NONE;
			}
			else
			{
				Hand->SetCurrentCycleTime(next);
			}
		}
		break;
	}
	case SJC_FADE_IN_HAND: {
		if (Hand == NULL)
		{
			HandDelay = 0;
			HandTime = 0;
			Hand = LH3DObject::Create(LH3DObject::ANIMATED);
			Hand->SetDynamicLighting(true);
			HandMesh = LH3DMesh::CreateFromHD(INTRO_HAND_MESH_PATH, false);
			Hand->SetMesh(HandMesh, NULL, NULL);
			HandAnim = LH3DAnim::Load(INTRO_HAND_ANIM2_PATH);
			Hand->SetCurrentAnim(HandAnim);
			Hand->SetPosition(FireBallPos, HandAngle, HandScale);
		}
		if (FireBall != NULL)
		{
			if (FireBall->State == CHEVEAUX_DE_FEU_STATE_GONE)
			{
				delete FireBall;
				FireBall = NULL;
				HandDelay = INTRO_HAND_DELAY;
			}
			else
			{
				FireBall->AddDrawing();
			}
		}
		static LHPoint pos(1416.337f, -1.5f, 2053.503f);
		static float   angle = PI_F;
		static float   scale = HandScale;
		LHPoint        p = pos;
		if (HandDelay != 0)
		{
			long      frame = Hand->GetCurrentCycleTime();
			long      inc = LH3DTech::GetGameTimeInc();
			LH3DAnim* anim = Hand->GetCurrentAnim();
			long      next = anim->IsCyclic() ? (inc + frame) % anim->Duration : min(anim->Duration - 1, inc + frame);
			if (next < frame)
			{
				HandAnimFinished = true;
			}
			else
			{
				Hand->SetCurrentCycleTime(next);
			}
		}
		Hand->SetPosition(p, angle, scale);
		Hand->SetNeedClipping(true);
		Hand->Draw();
		break;
	}
	}
}

void Intro::Create(long type)
{
	static float handAngle = 15.0f;
	float        angle = -QUARTER_PI_F - handAngle * DEGREES_TO_RADIANS;

	switch (type)
	{
	case SJC_CREATE_FIRE_BALL:
		State = SJC_CREATE_FIRE_BALL;
		if (FireBallMaterial == NULL)
		{
			FireBallMaterial = LH3DRender::CreateMaterial(
				LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ, g_tex_misc0);
		}
		FireBall = NEW(1023) CheveauxDeFeu(&FireBallPos, &LHPoint(-1.0f, -0.24f, -1.0f), FireBallMaterial);
		IntroActive = false;
		break;
	case SJC_CAMERA_FOLLOW_FIRE_BALL:
		if (State == SJC_CREATE_FIRE_BALL)
		{
			CameraFollowFireBall = true;
			g_b_grosse_merde = GROSSE_MERDE_POSITION_AND_FOCUS;
			grosse_merde_foc = FireBallPos;
			FireBall->GetSittingPos(&grosse_merde_pos);
		}
		break;
	case SJC_CANCEL_CAMERA_FOLLOW_FIRE_BALL:
		if (State == SJC_CREATE_FIRE_BALL)
		{
			CameraFollowFireBall = false;
			g_b_grosse_merde = GROSSE_MERDE_OFF;
		}
		break;
	case SJC_CREATE_HAND_WITH_KID:
		if (Hand == NULL)
		{
			Hand = LH3DObject::Create(LH3DObject::ANIMATED);
			Hand->SetDynamicLighting(true);
			HandMesh = LH3DMesh::CreateFromHD(INTRO_HAND_MESH_PATH, false);
			Hand->SetMesh(HandMesh, NULL, NULL);
		}
		else
		{
			HandAnim->Release();
			HandAnim = NULL;
		}
		HandAnim = LH3DAnim::Load(INTRO_HAND_ANIM_PATH);
		Hand->SetCurrentAnim(HandAnim);
		Hand->SetCurrentCycleTime(0);
		Hand->SetPosition(HandPos, angle, HandScale);
		State = SJC_CREATE_HAND_WITH_KID;
		break;
	case SJC_ACTIVATED_HAND:
		if (State == SJC_CREATE_HAND_WITH_KID)
		{
			if (HandActivated)
			{
				Hand->SetCurrentCycleTime(INTRO_HAND_RELEASE_CYCLE_TIME);
				IntroActive = false;
			}
			else
			{
				HandActivated = true;
				IntroActive = true;
			}
		}
		break;
	case SJC_IL_ETAIT_UN_PETIT_NAVIRE:
		NEW(1099) PetitNavire(PETIT_NAVIRE_TYPE_LAUNCH);
		break;
#ifdef VERSION_BW1WCI
	case SJC_CI_BOAT_ARRIVAL:
		NEW(1103) PetitNavire(PETIT_NAVIRE_TYPE_BOAT_ARRIVAL);
		break;
#endif
	}
}

void Intro::ReleaseAll()
{
	if (FireBall != NULL)
	{
		delete FireBall;
		FireBall = NULL;
	}
	if (Hand != NULL)
	{
		Hand->Release();
		Hand = NULL;
	}
	if (HandMesh != NULL)
	{
		HandMesh->Release();
		HandMesh = NULL;
	}
	if (HandAnim != NULL)
	{
		HandAnim->Release();
		HandAnim = NULL;
	}
	if (FireBallMaterial != NULL)
	{
		delete FireBallMaterial;
		FireBallMaterial = NULL;
	}
	HandActivated = false;
	g_b_grosse_merde = GROSSE_MERDE_OFF;
	State = INTRO_STATE_NONE;
}

void Intro::SetPosKiddos(LHPoint* pos)
{
	if (Hand == NULL || !HandActivated)
	{
		return;
	}
	static float kiddosLastTime = 1817.0f;
	if (Hand->GetCurrentCycleTime() > kiddosLastTime)
	{
		return;
	}
	ExtraBone* bones = (ExtraBone*)Hand->GetMesh()->GetExtraBoneData();
	if (bones == NULL)
	{
		return;
	}
	Hand->GetCurrentAnim()->SetTransform(LH3DMesh::GetListMatrix(), Hand->GetMesh(), Hand->GetCurrentCycleTime(),
	                                     Hand->matrix);
	LHMatrix matrix = LH3DMesh::g_current_list_matrix[((ExtraBone*)Hand->GetMesh()->GetExtraBoneData())->BoneIndex[0]];
	matrix.PreMultiply(bones->Matrix[0]);
	static float kiddosHeight = 0.65f;
	LHPoint&     kiddosPos = matrix.GetPos();
	kiddosPos.y -= kiddosHeight;
	*pos = kiddosPos;
}

// BW1W120 00d19a08 BW1M119 01b1de18
static LHPoint StartPos(1881.0833f, 8.1316f, 3154.1094f);
// BW1W120 00d199f8 BW1M119 01b1de0c
static LHPoint EndPos(1456.54f, 0.0f, 3263.06f);
#ifdef VERSION_BW1WCI
// BW1WCI 00d97c80 BW1MCI119 01bb6c14
static LHPoint BoatLaunchPos(687.897f, 0.0f, 1089.821f);
// BW1WCI 00d97c70 BW1MCI119 01bb6c08
static LHPoint BoatCrashPos(308.0f, 0.0f, 1162.0f);
#endif

void PetitNavire::PreDraw()
{
#ifdef VERSION_BW1WCI
	if (Type == PETIT_NAVIRE_TYPE_LAUNCH || Type == PETIT_NAVIRE_TYPE_BOAT_LAUNCH ||
	    Type == PETIT_NAVIRE_TYPE_BOAT_CRASH || Type == PETIT_NAVIRE_TYPE_BOAT_CRASH2)
#else
	if (Type == PETIT_NAVIRE_TYPE_LAUNCH)
#endif
	{
		Timer += LH3DTech::GetGameTimeInc();
		LastFrame = Frame;
		if (!Pushing || Timer > PETIT_NAVIRE_PUSH_TIME)
		{
#ifdef VERSION_BW1WCI
			if (Type == PETIT_NAVIRE_TYPE_BOAT_CRASH2)
			{
				// BW1WCI 00c63668 BW1MCI119 017558b0
				static int CrashSlowdown = 2;
				Frame += LH3DTech::GetGameTimeInc() / CrashSlowdown;
			}
			else
#endif
			{
				Frame += LH3DTech::GetGameTimeInc();
			}
		}
#ifdef VERSION_BW1WCI
		if (Frame > LaunchAnim->Duration - PETIT_NAVIRE_LAUNCH_END_FRAMES && Type != PETIT_NAVIRE_TYPE_BOAT_LAUNCH)
#else
		if (Frame > LaunchAnim->Duration - PETIT_NAVIRE_LAUNCH_END_FRAMES)
#endif
		{
			delete this;
			NEW(1199) PetitNavire(PETIT_NAVIRE_TYPE_SAIL_AWAY);
			return;
		}

		LHMatrix transform;
		transform.Translation(StartPos);
#ifdef VERSION_BW1WCI
		switch (Type)
		{
		case PETIT_NAVIRE_TYPE_BOAT_LAUNCH:
			transform.Translation(BoatLaunchPos);
			transform.RotateY(-HALF_PI_F);
			SetTransformSpecial(BoatLaunchAnim, &Boat->matrix, Frame, transform);
			break;
		case PETIT_NAVIRE_TYPE_BOAT_CRASH:
		case PETIT_NAVIRE_TYPE_BOAT_CRASH2:
			transform.Translation(BoatCrashPos);
			transform.RotateY(HALF_PI_F);
			SetTransformSpecial(BoatCrashAnim, &Boat->matrix, Frame, transform);
			break;
		default:
			SetTransformSpecial(LaunchAnim, &Boat->matrix, Frame, transform);
			break;
		}
#else
		SetTransformSpecial(LaunchAnim, &Boat->matrix, Frame, transform);
#endif
		Boat->matrix.RotateY(HALF_PI_F);
		LHMatrix flip;
		flip.SetScale(1.0f);
		flip.GetVectorX().x = -1.0f;
		Boat->matrix.PreMultiply(flip);
		float boatAltitude = LH3DIsland::GetAltitude(Boat->matrix.GetPos());
		float startAltitude = LH3DIsland::GetAltitude(LH3DMapCoords(StartPos.x, StartPos.z));
		Boat->matrix.GetPos().y += boatAltitude - startAltitude;
		if (Shadow != NULL)
		{
			Shadow->Prepare(Boat);
		}
		Boat->color = PETIT_NAVIRE_BOAT_COLOR;
		Boat->DrawUnderWater();
		LH3DIsland::GetColorAndSpecular(&Boat->matrix.GetPos(), &Boat->color, &Boat->specular);
	}
#ifdef VERSION_BW1WCI
	if (Type == PETIT_NAVIRE_TYPE_SAIL_AWAY || Type == PETIT_NAVIRE_TYPE_BOAT_ARRIVAL)
#else
	if (Type == PETIT_NAVIRE_TYPE_SAIL_AWAY)
#endif
	{
		long inc = LH3DTech::GetGameTimeInc();
		Frame = SailAwayAnim->IsCyclic() ? (Frame + inc) % SailAwayAnim->Duration
		                                 : min(SailAwayAnim->Duration - 1, Frame + inc);
		Timer += LH3DTech::GetGameTimeInc();
		if (Timer > PETIT_NAVIRE_SAIL_AWAY_TIME)
		{
			delete this;
			return;
		}

		LHPoint pos = EndPos;
#ifdef VERSION_BW1WCI
		if (Type == PETIT_NAVIRE_TYPE_BOAT_ARRIVAL)
		{
			pos.Set(-67.0f, 0.0f, 897.0f);
		}
		if (Type == PETIT_NAVIRE_TYPE_BOAT_LAUNCH)
		{
			pos.Set(BoatLaunchPos);
		}
#endif
		LHPoint direction(-1.0f, 0.0f, -1.0f);
		direction *= InverseSquareRoot(2.0f);
		direction *= Timer * PETIT_NAVIRE_SAIL_SPEED / PETIT_NAVIRE_MILLISECONDS_PER_SECOND;
		pos += direction;
		LHMatrix transform;
		transform.Translation(pos);
		transform.RotateY(QUARTER_PI_F);
		SetTransformSpecial(SailAwayAnim, &Boat->matrix, Frame, transform);
		Boat->matrix.RotateY(HALF_PI_F);
		LHMatrix flip;
		flip.SetScale(1.0f);
		flip.GetVectorX().x = -1.0f;
		Boat->matrix.PreMultiply(flip);
		Boat->color = PETIT_NAVIRE_BOAT_COLOR;
		Boat->DrawUnderWater();
		LH3DIsland::GetColorAndSpecular(&Boat->matrix.GetPos(), &Boat->color, &Boat->specular);
	}
}

void PetitNavire::PostDraw()
{
	float timeInc = LH3DTech::GetGameTimeInc();
#ifdef VERSION_BW1WCI
	if (Type == PETIT_NAVIRE_TYPE_LAUNCH || Type == PETIT_NAVIRE_TYPE_BOAT_LAUNCH ||
	    Type == PETIT_NAVIRE_TYPE_BOAT_CRASH || Type == PETIT_NAVIRE_TYPE_BOAT_CRASH2)
#else
	if (Type == PETIT_NAVIRE_TYPE_LAUNCH)
#endif
	{
		static long CreakFrame = 100;
		static long SlideFrame = 1500;
		static long SplashFrame = 3900;
#ifdef VERSION_BW1WCI
		// BW1WCI 00c63678 BW1MCI119 01755890
		static long SmokeInterval = 200;
		// BW1WCI 00c6367c BW1MCI119 01755888
		static long SplashSmokeStart = 3900;
		// BW1WCI 00c63680 BW1MCI119 01755880
		static long SplashSmokeEnd = 6500;
		// BW1WCI 00c63684 BW1MCI119 01755878
		static long DustSmokeStart = 1130;
#else
		// BW1W120 inlined BW1M119 inlined
		static const long SmokeInterval = 200;
		// BW1W120 inlined BW1M119 inlined
		static const long SplashSmokeStart = 3900;
		// BW1W120 inlined BW1M119 inlined
		static const long SplashSmokeEnd = 6500;
		// BW1W120 inlined BW1M119 inlined
		static const long DustSmokeStart = 1130;
#endif
		// BW1W120 00bf2b1c BW1M119 01979334
		static float SailorXOffsets[PETIT_NAVIRE_SAILOR_COUNT] = {5.2f, 5.3f, 5.5f, 5.0f, 5.0f};
		// BW1W120 00bf2b30 BW1M119 01979348
		static long SailorFrameOffsets[PETIT_NAVIRE_SAILOR_COUNT] = {5, 500, 1500, 455, 2000};
		// BW1W120 00bf2b44 BW1M119 0197935c
		static float SailorZOffsets[PETIT_NAVIRE_SAILOR_COUNT] = {1.0f, -0.7f, 0.0f, 0.4f, -0.2f};

		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_SCRIPT_SFX);
		options.AttachedObject = NULL;
		options.PlayType = LH_SAMPLE_PLAY_TYPE_ONCE;
		options.Positional = false;
		if (LastFrame < CreakFrame && Frame > CreakFrame)
		{
			options.SampleNumber = LH_SCRIPT_SAMPLE_MISSIONARYBOATCREAK_01;
			GGlobal::Global.audio->PlaySoundEffect(&options);
		}
		if (LastFrame < SlideFrame && Frame > SlideFrame)
		{
			options.SampleNumber = LH_SCRIPT_SAMPLE_MISSIONARYBOATSLIDE_01;
			GGlobal::Global.audio->PlaySoundEffect(&options);
		}
		if (LastFrame < SplashFrame && Frame > SplashFrame)
		{
			options.SampleNumber = LH_SCRIPT_SAMPLE_MISSIONARYBOATSPLASH_01;
			GGlobal::Global.audio->PlaySoundEffect(&options);
		}

		SmokeTimer += (long)timeInc;
#ifdef VERSION_BW1WCI
		if (Type == PETIT_NAVIRE_TYPE_BOAT_LAUNCH)
		{
			SplashSmokeStart = 3300;
		}
		if (Type == PETIT_NAVIRE_TYPE_BOAT_CRASH || Type == PETIT_NAVIRE_TYPE_BOAT_CRASH2)
		{
			SplashSmokeStart = 30000;
			DustSmokeStart = 500;
		}
#endif
		if (SmokeTimer > SmokeInterval)
		{
			if (Frame > SplashSmokeStart)
			{
				if (Frame < SplashSmokeEnd)
				{
					for (int i = 0; i < PETIT_NAVIRE_SMOKE_PUFF_COUNT; i++)
					{
						LHPoint pos = Boat->matrix.GetPos();
						float   z = Random(-20.0f, 20.0f);
						pos.x += Random(-2.0f, 2.0f);
						pos.z += z;
						pos.x -= 10.0f;
						pos.y += 7.0f;
						SmokyStuff::Create(&pos, PETIT_NAVIRE_SMOKY_STUFF_TYPE, 7.0f,
						                   LH3DColor(0xff, 0xff, 0xff, 0xfe));
					}
				}
			}
			else if (Frame > DustSmokeStart)
			{
				for (int i = 0; i < PETIT_NAVIRE_SMOKE_PUFF_COUNT; i++)
				{
					LHPoint pos = Boat->matrix.GetPos();
#ifdef VERSION_BW1WCI
					if (Type == PETIT_NAVIRE_TYPE_BOAT_CRASH || Type == PETIT_NAVIRE_TYPE_BOAT_CRASH2)
					{
						float z = Random(-4.0f, 4.0f);
						pos.x += Random(-20.0f, 20.0f);
						pos.z += z;
						if (Frame < 2080)
						{
							SmokyStuff::Create(&pos, PETIT_NAVIRE_SMOKY_STUFF_TYPE, 5.0f,
							                   LH3DColor(0xb8, 0x8c, 0x38, 0xff));
						}
					}
					else
#endif
					{
						float z = Random(-20.0f, 20.0f);
						pos.x += Random(-2.0f, 2.0f);
						pos.z += z;
						SmokyStuff::Create(&pos, PETIT_NAVIRE_SMOKY_STUFF_TYPE, 5.0f,
						                   LH3DColor(0xb8, 0x8c, 0x38, 0xff));
					}
				}
			}
			SmokeTimer = 0;
		}
#ifdef VERSION_BW1WCI
		if (Type == PETIT_NAVIRE_TYPE_BOAT_LAUNCH)
		{
			Boat->DrawCutByPlane();
		}
		else
#endif
		{
			Boat->AddDrawing();
		}

#ifdef VERSION_BW1WCI
		if (Type == PETIT_NAVIRE_TYPE_BOAT_LAUNCH)
		{
			LHMatrix matrix;
			matrix.SetIdentity();
			matrix.GetPos().Set(4.566f, 10.818f, 5.144f);
			matrix.PostMultiply(Boat->matrix);
			Sailor->SetPosition(matrix.GetPos(), 0.0f, 1.0f);
			Sailor->matrix = matrix;
			Sailor->SetCurrentAnim(SailorAnims[2]);
			Sailor->SetCurrentCycleTime(Timer % SailorAnims[2]->Duration);
			Sailor->AddDrawing();
		}
		if (Type == PETIT_NAVIRE_TYPE_LAUNCH)
#endif
		{
			for (int i = 0; i < PETIT_NAVIRE_SAILOR_COUNT; i++)
			{
				if (Frame > PETIT_NAVIRE_SAILOR_RELEASE_FRAME)
				{
					if (Pushing)
					{
						Timer = 0;
					}
					Sailor->SetCurrentAnim(SailorAnims[i % PETIT_NAVIRE_SAILOR_ANIM_COUNT]);
					Pushing = false;
				}
				LHPoint pos = StartPos;
				pos.x += SailorXOffsets[i];
				pos.z += (i - 2.5f) * 3.0f + 10.0f + SailorZOffsets[i];
				pos.y = LH3DIsland::GetAltitude(LH3DMapCoords(pos.x, pos.z));
				Sailor->SetPosition(pos, -HALF_PI_F, 1.0f);
				long time = (Timer + SailorFrameOffsets[i]) % Sailor->GetCurrentAnim()->Duration;
				Sailor->SetCurrentCycleTime(time);
				LH3DIsland::GetColorAndSpecular(&Sailor->matrix.GetPos(), &Sailor->color, &Sailor->color);
				Sailor->AddDrawing();
			}
		}
	}
#ifdef VERSION_BW1WCI
	if (Type == PETIT_NAVIRE_TYPE_SAIL_AWAY || Type == PETIT_NAVIRE_TYPE_BOAT_ARRIVAL)
#else
	if (Type == PETIT_NAVIRE_TYPE_SAIL_AWAY)
#endif
	{
		static float SmokeRise = 100.0f;
		static float SmokeBaseSize = 10.0f;
		static float FadeStart = 0.0f;

		Boat->AddDrawing();
		LHMatrix matrix;
		for (int i = 0; i < PETIT_NAVIRE_SMOKE_COUNT; i++)
		{
			SmokeTimes[i] += LH3DTech::GetGameTimeInc();
			SmokeTimes[i] %= PETIT_NAVIRE_SMOKE_PERIOD;
			float t = SmokeTimes[i] / (float)PETIT_NAVIRE_SMOKE_PERIOD;
			matrix.SetIdentity();
			matrix.GetPos().Set(0.0f, 0.0f, SmokeRise * t - 15.0f);
			matrix.PostMultiply(Boat->matrix);
			Smoke[i].pos = matrix.GetPos();
			Smoke[i].pos.y = 0.2f;
			Smoke[i].SetShapeOnly(t * 30.0f + SmokeBaseSize, 0.5f);
			float fade = t < FadeStart ? FadeStart : (t - FadeStart) / (1.0f - FadeStart);
			*(uint32_t*)&Smoke[i].colour = (long)((1.0f - fade) * 255.0f) << 24 | 0xffffff;
			if (fade > 0.2)
			{
				Smoke[i].AddDrawing();
			}
		}

#ifdef VERSION_BW1WCI
		if (Type != PETIT_NAVIRE_TYPE_SAIL_AWAY)
		{
			return;
		}
#endif
		matrix.SetRotationY(-1.0f);
		matrix.SetTranslateOnly(LHPoint(-1.778f, 10.78f, 1.83f));
		matrix.PostMultiply(Boat->matrix);
		Cow->SetPosition(matrix.GetPos(), 0.0f, 1.0f);
		Cow->matrix = matrix;
		Cow->SetCurrentCycleTime(Timer % Cow->GetCurrentAnim()->Duration);
		Cow->color = Boat->color;
		Cow->AddDrawing();

		matrix.SetRotationY(-0.7f);
		matrix.SetTranslateOnly(LHPoint(-1.778f, 10.78f, 3.83f));
		matrix.PostMultiply(Boat->matrix);
		Cow->SetPosition(matrix.GetPos(), 0.0f, 1.0f);
		Cow->matrix = matrix;
		Cow->SetCurrentCycleTime((Timer + 1255) % Cow->GetCurrentAnim()->Duration);
		Cow->color = Boat->color;
		Cow->AddDrawing();

		matrix.SetScale(0.26f);
		matrix.SetTranslateOnly(LHPoint(-5.708f, 10.854f, 3.199f));
		matrix.PostMultiply(Boat->matrix);
		GrainPile->SetPosition(matrix.GetPos(), 0.0f, 1.0f);
		GrainPile->matrix = matrix;
		GrainPile->color = Boat->color;
		GrainPile->AddDrawing();

		matrix.SetIdentity();
		matrix.GetPos().Set(-0.14f, 13.213f, -19.657f);
		matrix.PostMultiply(Boat->matrix);
		Sailor->SetMesh(LH3DMesh::GetPackedMesh(MSH_P_NORS_F_A_1), NULL, NULL);
		Sailor->SetPosition(matrix.GetPos(), 0.0f, 1.0f);
		Sailor->matrix = matrix;
		Sailor->SetCurrentAnim(TitanicAnim);
		Sailor->SetCurrentCycleTime(Timer % TitanicAnim->Duration);
		Sailor->color = Boat->color;
		Sailor->AddDrawing();

		Sailor->SetMesh(LH3DMesh::GetPackedMesh(MSH_P_NORS_SAILOR), NULL, NULL);
		Sailor->SetNeedSorting(false);
		matrix.SetIdentity();
		matrix.GetPos().Set(-0.14f, 13.213f, -18.9f);
		matrix.PostMultiply(Boat->matrix);
		Sailor->SetPosition(matrix.GetPos(), 0.0f, 1.0f);
		Sailor->matrix = matrix;
		Sailor->SetCurrentCycleTime((Timer + 500) % TitanicAnim->Duration);
		Sailor->AddDrawing();

		matrix.SetIdentity();
		matrix.GetPos().Set(-6.25f, 11.424f, -7.227f);
		matrix.RotateY(PI_F);
		matrix.PostMultiply(Boat->matrix);
		Sailor->SetPosition(matrix.GetPos(), 0.0f, 1.0f);
		Sailor->matrix = matrix;
		Sailor->SetCurrentAnim(SittingAnim);
		Sailor->SetCurrentCycleTime(Timer % SittingAnim->Duration);
		Sailor->AddDrawing();

		matrix.SetIdentity();
		matrix.GetPos().Set(-5.25f, 11.424f, -7.227f);
		matrix.RotateY(PI_F);
		matrix.PostMultiply(Boat->matrix);
		Sailor->SetPosition(matrix.GetPos(), 0.0f, 1.0f);
		Sailor->matrix = matrix;
		Sailor->SetCurrentAnim(SittingAnim);
		Sailor->SetCurrentCycleTime((Timer + 2345) % SittingAnim->Duration);
		Sailor->AddDrawing();

		matrix.SetIdentity();
		matrix.GetPos().Set(5.881f, 10.741f, 0.174f);
		matrix.RotateY(PI_F);
		matrix.PostMultiply(Boat->matrix);
		Sailor->SetPosition(matrix.GetPos(), 0.0f, 1.0f);
		Sailor->matrix = matrix;
		Sailor->SetCurrentAnim(ScrubbingAnim);
		Sailor->SetCurrentCycleTime(Timer % ScrubbingAnim->Duration);
		Sailor->AddDrawing();
	}
}

PetitNavire::PetitNavire(long type)
{
	if (Current != NULL)
	{
		delete Current;
	}
	Type = type;
	LaunchAnim = LH3DAnim::Load(PETIT_NAVIRE_LAUNCH_ANIM_PATH);
	SailAwayAnim = LH3DAnim::Load(PETIT_NAVIRE_SAIL_AWAY_ANIM_PATH);
	PushAnim = LH3DAnim::GetPackedAnim(ANM_P_PUSH_OBJECT);
	SailorAnims[0] = LH3DAnim::GetPackedAnim(ANM_P_OVERWORKED1);
	SailorAnims[1] = LH3DAnim::GetPackedAnim(ANM_P_CROWD_WON_2);
	SailorAnims[2] = LH3DAnim::GetPackedAnim(ANM_P_OVERWORKED2);
	TitanicAnim = LH3DAnim::GetPackedAnim(ANM_P_TITANIC);
	SittingAnim = LH3DAnim::GetPackedAnim(ANM_P_SITTING_SWINGING_LEGS);
	ScrubbingAnim = LH3DAnim::GetPackedAnim(ANM_P_SCRUBBS);
#ifdef VERSION_BW1WCI
	BoatLaunchAnim = LH3DAnim::Load(PETIT_NAVIRE_BOAT_LAUNCH_ANIM_PATH);
	if (Type == PETIT_NAVIRE_TYPE_BOAT_CRASH)
	{
		BoatCrashAnim = LH3DAnim::Load(PETIT_NAVIRE_BOAT_CRASH_ANIM_PATH);
	}
	else
	{
		BoatCrashAnim = LH3DAnim::Load(PETIT_NAVIRE_BOAT_CRASH2_ANIM_PATH);
	}
	BoatCrashAnim->Flags &= ~LH3D_ANIM_FLAG_CYCLIC;
	BoatLaunchAnim->Flags &= ~LH3D_ANIM_FLAG_CYCLIC;
#endif
	Frame = 0;
#ifdef VERSION_BW1WCI
	if (Type == PETIT_NAVIRE_TYPE_BOAT_CRASH2)
	{
		Frame = 1260;
	}
#endif

	Boat = LH3DObject::Create(LH3DObject::STATIC);
	LHPoint pos = StartPos;
#ifdef VERSION_BW1WCI
	if (type == PETIT_NAVIRE_TYPE_BOAT_ARRIVAL)
	{
		pos.Set(-67.0f, 0.0f, 897.0f);
	}
#endif
	Boat->SetPosition(pos, 0.0f, 1.0f);
	Boat->SetMesh(LH3DMesh::GetPackedMesh(MSH_O_ARK), NULL, NULL);
	Boat->SetDynamicLighting(true);
	Boat->SetDisappear(false);
	Smoke = NULL;
	Shadow = NULL;
	if (Type == PETIT_NAVIRE_TYPE_LAUNCH)
	{
		Shadow = LH3DDynamicShadow::Create();
		Shadow->UseDefaultSun = true;
		Shadow->ShadowInfo->DynamicShadow = false;
	}
	SmokeTimer = 0;
	Timer = 0;

	Sailor = LH3DObject::Create(LH3DObject::ANIMATED);
	Sailor->SetMesh(LH3DMesh::GetPackedMesh(MSH_P_NORS_SAILOR), NULL, NULL);
	Sailor->SetNeedSorting(false);
	Sailor->SetCurrentAnim(PushAnim);
	Sailor->SetDynamicLighting(true);
	Sailor->SetDisappear(false);
	Sailor->SetHuman();
	Sailor->SetCastDynamicShadow(true);
	Pushing = true;
#ifdef VERSION_BW1WCI
	if (Type == PETIT_NAVIRE_TYPE_BOAT_CRASH || Type == PETIT_NAVIRE_TYPE_BOAT_CRASH2)
	{
		Pushing = false;
	}
#endif
	Current = this;

	if (Type == PETIT_NAVIRE_TYPE_SAIL_AWAY)
	{
		Cow = LH3DObject::Create(LH3DObject::ANIMATED);
		Cow->SetMesh(LH3DMesh::GetPackedMesh(MSH_A_COW_1), NULL, NULL);
		Cow->SetNeedSorting(false);
		Cow->SetCurrentAnim(LH3DAnim::GetPackedAnim(ANM_A_COW_EAT_2));
		Cow->SetDynamicLighting(true);
		Cow->SetDisappear(false);

		GrainPile = LH3DObject::Create(LH3DObject::STATIC);
		GrainPile->SetMesh(LH3DMesh::GetPackedMesh(MSH_S_GRAIN_PILE), NULL, NULL);
		GrainPile->SetNeedSorting(false);
		GrainPile->SetDynamicLighting(true);
		GrainPile->SetDisappear(false);
#ifndef VERSION_BW1WCI
		Smoke = LH3DSprite::Create(PETIT_NAVIRE_SMOKE_COUNT, true);
		for (int i = 0; i < PETIT_NAVIRE_SMOKE_COUNT; i++)
		{
			Smoke[i].SetMaterial(g_smoke_mat);
			Smoke[i].SetRotation(PI_F + QUARTER_PI_F);
			Smoke[i].SetHorizontal();
			Smoke[i].SetOffset(PETIT_NAVIRE_SMOKE_FRAME);
			SmokeTimes[i] = (i * PETIT_NAVIRE_SMOKE_PERIOD) / PETIT_NAVIRE_SMOKE_COUNT;
		}
#endif
	}
	else
	{
		Cow = NULL;
		GrainPile = NULL;
		Sailor->SetHumanShadowed(true);
	}
#ifdef VERSION_BW1WCI
	Smoke = LH3DSprite::Create(PETIT_NAVIRE_SMOKE_COUNT, true);
	if (Type == PETIT_NAVIRE_TYPE_SAIL_AWAY || Type == PETIT_NAVIRE_TYPE_BOAT_ARRIVAL)
	{
		for (int i = 0; i < PETIT_NAVIRE_SMOKE_COUNT; i++)
		{
			Smoke[i].SetMaterial(g_smoke_mat);
			Smoke[i].SetRotation(PI_F + QUARTER_PI_F);
			Smoke[i].SetHorizontal();
			Smoke[i].SetOffset(PETIT_NAVIRE_SMOKE_FRAME);
			SmokeTimes[i] = (i * PETIT_NAVIRE_SMOKE_PERIOD) / PETIT_NAVIRE_SMOKE_COUNT;
		}
	}
#endif
	LastFrame = 0;
}

PetitNavire::~PetitNavire()
{
	if (Current != NULL)
	{
		LaunchAnim->Release();
		SailAwayAnim->Release();
#ifdef VERSION_BW1WCI
		BoatLaunchAnim->Release();
		BoatCrashAnim->Release();
#endif
		memset(&LaunchAnim, 0, offsetof(PetitNavire, Frame));
		if (Shadow != NULL)
		{
			Shadow->Release();
		}
		Shadow = NULL;
		if (Sailor != NULL)
		{
			Sailor->Release();
			Sailor = NULL;
		}
		if (Cow != NULL)
		{
			Cow->Release();
			Cow = NULL;
		}
		if (GrainPile != NULL)
		{
			GrainPile->Release();
			GrainPile = NULL;
		}
		if (Smoke != NULL)
		{
			Smoke->Release();
			Smoke = NULL;
		}
		Current = NULL;
	}
}

void CopyBlockComputerSymbol(LH3DSurfDesc* surface, long symbol, long block)
{
	static char symbolFiles[PLAYER_SYMBOL_COMPUTER_COUNT][256] = {
		PLAYER_SYMBOL_LETHIS_PATH,
		PLAYER_SYMBOL_KAZARR_PATH,
		PLAYER_SYMBOL_NEMESIS_PATH,
	};
	static char lowResSymbolFiles[PLAYER_SYMBOL_COMPUTER_COUNT][256] = {
		PLAYER_SYMBOL_LETHIS_LOW_RES_PATH,
		PLAYER_SYMBOL_KAZARR_LOW_RES_PATH,
		PLAYER_SYMBOL_NEMESIS_LOW_RES_PATH,
	};

	CLAMP(symbol, 0, PLAYER_SYMBOL_COMPUTER_COUNT - 1);
	char* name;
	if (LH3DTexture::g_b_use_low_res)
	{
		name = lowResSymbolFiles[symbol];
	}
	else
	{
		name = symbolFiles[symbol];
	}
	uint32_t size;
	if (LHFileLength(name, &size) != LH_FILE_RESULT_OK)
	{
		char text[1024];
		sprintf(text, "Can't load %s", name);
		return;
	}
	uint8_t* data = (uint8_t*)LH3DMem::AllocClear(size);
	LHLoadData(name, data, size, NULL);
	uint8_t* source = data;
	long     blockSize = LH3DTexture::g_b_use_low_res ? PLAYER_SYMBOL_SIZE / 2 : PLAYER_SYMBOL_SIZE;
	long     pitch = surface->Pitch / 2;
	long     offset = (block & ~(PLAYER_SYMBOLS_PER_ROW - 1)) * blockSize / PLAYER_SYMBOLS_PER_ROW * pitch +
	                  (block & (PLAYER_SYMBOLS_PER_ROW - 1)) * blockSize;
	for (long y = 0; y < blockSize; y++)
	{
		for (long x = 0; x < blockSize; x++)
		{
			uint16_t grey = *source >> 4;
			((uint16_t*)surface->Surface)[offset + y * pitch + x] = ((grey << 4 | grey) << 4 | grey) << 4 | grey;
			source++;
		}
	}
	if (data != NULL)
	{
		LH3DMem::Free(data);
	}
}

void PlayerSymbol::UpdateComputerSumbol(int player_number, int symbol)
{
	LH3DSurfDesc desc;
	SymbolsTexture->Lock(&desc);
	if (desc.Surface != NULL)
	{
		CopyBlockComputerSymbol(&desc, symbol, player_number);
		SaveAsRaw(&desc, PLAYER_SYMBOL_PLAYERS_ALPHA_PATH, PLAYER_SYMBOL_PLAYERS_PATH);
		LH3DVRAMTex* vram = SymbolsTexture->VRAMTex;
		if (vram != NULL)
		{
			SymbolsTexture->YouLostYourVRAM();
			vram->Texture = NULL;
		}
	}
	SymbolsTexture->Unlock();
}

#ifdef VERSION_BW1WCI
AndyEye::AndyEye()
{
	if (Material == NULL)
	{
		Material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ,
		                                      LH3DTexture::Create(ANDY_EYE_TEXTURE_PATH,
		                                                          LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA,
		                                                          LH3D_TEXTURE_ID_NONE, NULL));
		Material->Flags |= LH3DMaterial::FLAG_DOUBLE_SIDED;
	}
	Timer = 0;
	Active = true;
	Sprites = LH3DSprite::Create(ANDY_EYE_SPRITE_COUNT, true);
	for (int i = 0; i < ANDY_EYE_SPRITE_COUNT; i++)
	{
		Sprites[i].SetMaterial(Material);
		Sprites[i].FramesPerRow = 2;
		Sprites[i].SetOffset(i);
	}
	ZoomAmount = 0.0f;
	Zoom = false;
}

void AndyEye::Release()
{
	if (Sprites != NULL)
	{
		Sprites->Release();
		Sprites = NULL;
	}
	delete this;
}

void AndyEye::Draw()
{
	if (!Active)
	{
		return;
	}
	float nearClipping = LH3DTech::GetNearClipping();
	LH3DTech::SetNearClipping(ANDY_EYE_NEAR_CLIPPING);
	LH3DTech::UpdateCamera(LHPoint(100.0f, 100.0f, 100.0f), LHPoint(110.0f, 100.0f, 100.0f));
	if (Zoom)
	{
		ZoomAmount += LH3DTech::GetGameTimeInc() / ANDY_EYE_ZOOM_TIME;
		if (ZoomAmount > 1.0f)
		{
			ZoomAmount = 1.0f;
		}
	}
	LHPoint pos = LHPoint(LH3DTech::GetCameraTarget());
	pos -= LHPoint(LH3DTech::GetCameraPosition());
	pos.SetLength(LH3DTech::GetNearClipping() + 0.1f);
	pos += LHPoint(LH3DTech::GetCameraPosition());
	Timer += LH3DTech::GetGameTimeInc();
	float size = (ZoomAmount * 44.0f + 16.0f) * 0.005f;
	if (Timer > ANDY_EYE_PERIOD)
	{
		Timer &= ANDY_EYE_PERIOD;
	}
	float angle = (float)cos((Timer / (float)ANDY_EYE_PERIOD) * TWO_PI) * (size * 0.01f);
	for (int i = 0; i < ANDY_EYE_SPRITE_COUNT; i++)
	{
		Sprites[i].SetSize(size);
		Sprites[i].pos.Set(pos);
		if (i == 1)
		{
			LHPoint* eyePos = &Sprites[1].pos;
			eyePos->z += angle * 180.0f;
			Sprites[1].SetSize(size * 2.3f);
			Sprites[1].SetRotation(angle);
		}
		Sprites[i].Draw();
	}
	Timer += LH3DTech::GetGameTimeInc();
	LH3DTech::SetNearClipping(nearClipping);
	LH3DTech::UpdateCamera(*LH3DTech::GetCameraPosition(), *LH3DTech::GetCameraTarget());
}

BlurryAndy::BlurryAndy()
{
	Sprites = LH3DSprite::Create(BLURRY_ANDY_SPRITE_COUNT, true);
	CreateTimer = 0;
	// BW1WCI 00d97f58 BW1MCI119 01755858
	static LH3DMaterial* material = NULL;
	if (material == NULL)
	{
		material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ,
		                                      LH3DTexture::Create(BLURRY_ANDY_TEXTURE_PATH,
		                                                          LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA,
		                                                          LH3D_TEXTURE_ID_NONE, NULL));
	}
	for (int i = 0; i < BLURRY_ANDY_SPRITE_COUNT; i++)
	{
		Active[i] = false;
		Times[i] = 0;
		Angles[i] = 0.0f;
		Sprites[i].SetMaterial(material);
		Sprites[i].SetOffset(58);
		Angles[i] = Random(0.0f, TWO_PI);
	}
}

BlurryAndy::~BlurryAndy()
{
	if (Sprites != NULL)
	{
		Sprites->Release();
	}
	Sprites = NULL;
}

void BlurryAndy::Init(long index, LHPoint* pos, float size)
{
	float spread = Size * 0.1f;
	if (index < BLURRY_ANDY_FIXED_SPRITE_COUNT)
	{
		Times[index] = BLURRY_ANDY_LIFETIME / 2;
		spread = 0.0f;
	}
	else
	{
		Times[index] = 0;
	}
	Active[index] = true;
	Sprites[index].pos.Set(*pos);
	Sprites[index].pos += LHPoint(Random(-spread, spread), Random(-spread, spread), Random(-spread, spread));
}

void BlurryAndy::Draw(long index)
{
	if (index > BLURRY_ANDY_FIXED_SPRITE_COUNT - 1)
	{
		Times[index] += LH3DTech::GetGameTimeInc();
	}
	long time = Times[index];
	if (time > BLURRY_ANDY_LIFETIME)
	{
		Active[index] = false;
		return;
	}
	float t = time / (float)BLURRY_ANDY_LIFETIME;
	float fade;
	if (time > BLURRY_ANDY_LIFETIME / 2)
	{
		fade = (BLURRY_ANDY_LIFETIME - time) / (BLURRY_ANDY_LIFETIME / 2.0f);
	}
	else
	{
		fade = 1.0f - (BLURRY_ANDY_LIFETIME / 2 - time) / (BLURRY_ANDY_LIFETIME / 2.0f);
	}
	// BW1WCI 00c63ccc BW1MCI119 01755850
	static int maxAlpha = 50;
	int        alpha = (int)(fade * maxAlpha);
	if (index < BLURRY_ANDY_FIXED_SPRITE_COUNT)
	{
		alpha = 100;
	}
	*(uint32_t*)&Sprites[index].colour = alpha << 24 | 0xffffff;
	Sprites[index].SetSize((t * 0.1f + 0.3f) * Size);
	Sprites[index].SetRotation(Angles[index] + t);
	Sprites[index].AddDrawing();
}

void BlurryAndy::CreateOne(LHPoint* pos, float size)
{
	Size = size;
	long     i = BLURRY_ANDY_FIXED_SPRITE_COUNT;
	long     best = -1;
	bool32_t searching = true;
	for (; searching && i < BLURRY_ANDY_SPRITE_COUNT; i++)
	{
		if (!Active[i])
		{
			searching = false;
			best = i;
		}
		else if (best == -1)
		{
			best = i;
		}
		else if (Times[best] < Times[i])
		{
			best = i;
		}
	}
	if (best != -1)
	{
		Init(best, pos, size);
	}
}

void BlurryAndy::DrawAll()
{
	for (int i = 0; i < BLURRY_ANDY_SPRITE_COUNT; i++)
	{
		if (Active[i])
		{
			Draw(i);
		}
	}
}
#endif
