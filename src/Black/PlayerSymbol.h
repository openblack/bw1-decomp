#ifndef BW1_DECOMP_PLAYER_SYMBOL_INCLUDED_H
#define BW1_DECOMP_PLAYER_SYMBOL_INCLUDED_H

#include <stdint.h> /* For uint8_t */

#include <re_common.h> /* For bool32_t */

#define PLAYER_SYMBOL_SIZE                 64
#define PLAYER_SYMBOL_TEXTURE_SIZE         256
#define PLAYER_SYMBOLS_PER_ROW             4
#define PLAYER_SYMBOL_COMPRESSED_SIZE      (PLAYER_SYMBOL_SIZE * PLAYER_SYMBOL_SIZE / 2)
#define PLAYER_SYMBOL_COMPUTER_COUNT       3
#define PLAYER_SYMBOL_TEXTURES_PATH        "Data\\Textures\\"
#define PLAYER_SYMBOL_PLAYERS_PATH         PLAYER_SYMBOL_TEXTURES_PATH "PlayersSymbols.raw"
#define PLAYER_SYMBOL_PLAYERS_ALPHA_PATH   PLAYER_SYMBOL_TEXTURES_PATH "PlayersSymbolsa.raw"
#define PLAYER_SYMBOL_CHOOSE_PATH          PLAYER_SYMBOL_TEXTURES_PATH "ChooseSymbol.raw"
#define PLAYER_SYMBOL_CHOOSE_ALPHA_PATH    PLAYER_SYMBOL_TEXTURES_PATH "ChooseSymbola.raw"
#define PLAYER_SYMBOL_ORIGINAL_PATH        PLAYER_SYMBOL_TEXTURES_PATH "OriginalChooseSymbol.raw"
#define PLAYER_SYMBOL_ORIGINAL_ALPHA_PATH  PLAYER_SYMBOL_TEXTURES_PATH "OriginalChooseSymbola.raw"
#define PLAYER_SYMBOL_LETHIS_PATH          PLAYER_SYMBOL_TEXTURES_PATH "Lethis.cps"
#define PLAYER_SYMBOL_KAZARR_PATH          PLAYER_SYMBOL_TEXTURES_PATH "Kazarr.cps"
#define PLAYER_SYMBOL_NEMESIS_PATH         PLAYER_SYMBOL_TEXTURES_PATH "nemesis.cps"
#define PLAYER_SYMBOL_LETHIS_LOW_RES_PATH  PLAYER_SYMBOL_TEXTURES_PATH "LethisL.cps"
#define PLAYER_SYMBOL_KAZARR_LOW_RES_PATH  PLAYER_SYMBOL_TEXTURES_PATH "KazarrL.cps"
#define PLAYER_SYMBOL_NEMESIS_LOW_RES_PATH PLAYER_SYMBOL_TEXTURES_PATH "nemesisL.cps"
#define PLAYER_SYMBOL_USER_FILE_FORMAT     "\\Symbol%d.bmp"
#define PLAYER_SYMBOL_USER_LOGO_FILE       "userlogo.raw"

class Creature;
struct PlayerProfile;

class LH3DSurfDesc;
struct LH3DTexture;

class PlayerSymbol
{
public:
	// BW1W120 00d19c38 BW1M119 01b1df58
	static LH3DTexture* TattooTexture;
	// BW1W120 00d19c3c BW1M119 01b1df54
	static LH3DTexture* SymbolsTexture;
	// BW1W120 00d19c40 BW1M119 01b1df50
	static LH3DTexture* OriginalTattooTexture;
	// BW1W120 00d19c44 BW1M119 01b1df4c
	static int NumUserSymbols;
	// BW1W120 00d19c48 BW1M119 01b1df5c
	static uint8_t* UserSymbols[];

	// BW1W120 005de5e0 BW1M119 0137b600
	static void Open();
	// BW1W120 005de860 BW1M119 0137b530
	static void CloseOnce();
	// BW1W120 005de8b0 BW1M119 0137b500
	static void Close();
	// BW1W120 005de8c0 BW1M119 0137b3f0
	static void GetCompressData(unsigned char* data, long block);
	// BW1W120 005de900 BW1M119 0137b2a0
	static void UncompressBlock(LH3DSurfDesc* surface, long block, unsigned char* data);
	// BW1W120 005def00 BW1M119 0137a500
	static void CreateFinalTextureSymbols();
	// BW1W120 005de2f0 BW1M119 0137c120
	static void OpenOnce();
	// BW1W120 005e15b0 BW1M119 013772e0
	static void UpdateComputerSumbol(int player_number, int symbol);
	// BW1W120 005dea60 BW1M119 0137a7f0
	static void RebuildLocalTattoo(PlayerProfile* profile, Creature* creature, int player_number,
	                               bool32_t use_tattoo_texture, char* export_path);
};

// BW1W120 005e1440 BW1M119 01377440
void CopyBlockComputerSymbol(LH3DSurfDesc* surface, long symbol, long block);

#endif
