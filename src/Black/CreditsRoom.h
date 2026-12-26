#ifndef BW1_DECOMP_CREDITS_ROOM_INCLUDED_H
#define BW1_DECOMP_CREDITS_ROOM_INCLUDED_H

#include "PictureRoom.h"

#define CREDITS_ROOM_ENGINE_PATH "Data\\Citadel\\engine\\"
#define CREDITS_ROOM_INIT_PATH   "data\\citadel\\engine\\"

#define CREDITS_ROOM_CONTROL_COUNT              7
#define CREDITS_ROOM_DYK_MAX                    48
#define CREDITS_ROOM_SCROLL_PITCH               -30.0f
#define CREDITS_ROOM_TEXT_SIZE                  0x2000
#define CREDITS_ROOM_HISTORY_LINES              5
#define CREDITS_ROOM_NAME_SCROLL_FADE           0x3fc
#define CREDITS_ROOM_SCROLL_TEXT_ZOOM_THRESHOLD 0.5
#define CREDITS_ROOM_SCROLL_TEXTURE_PATH        "Data\\Textures\\ChallengeScroll.raw"

enum CREDITS_ROOM_SCROLL
{
	CREDITS_ROOM_SCROLL_NONE = 0,
	CREDITS_ROOM_SCROLL_CREDITS = 1,
	CREDITS_ROOM_SCROLL_NAVIGATION = 2,
	CREDITS_ROOM_SCROLL_CREATURE = 3,
	CREDITS_ROOM_SCROLL_VILLAGE_LIFE = 4,
	CREDITS_ROOM_SCROLL_MIRACLES = 5,
	CREDITS_ROOM_SCROLL_MISC = 6,
	CREDITS_ROOM_SCROLL_TEXT_HISTORY = 7,
};

struct CallbackData;
class GameOSFile;

class CreditsRoom : public PictureRoomBase
{
public:
	// BW1W120 00e01e44 BW1M119 01afb39c
	static int HistoryPage;
	// BW1W120 00dfdddc BW1M119 01afb398
	static LH3DTexture* CreditsScrollTexture;
	// BW1W120 00df9d18 BW1M119 01afb394
	static LH3DTexture* NavigationScrollTexture;
	// BW1W120 00df5c54 BW1M119 01afb390
	static LH3DTexture* CreatureScrollTexture;
	// BW1W120 00de5a04 BW1M119 01afb38c
	static LH3DTexture* HistoryScrollTexture;
	// BW1W120 00df1b90 BW1M119 01afb388
	static LH3DTexture* VillageLifeScrollTexture;
	// BW1W120 00dedacc BW1M119 01afb384
	static LH3DTexture* MiraclesScrollTexture;
	// BW1W120 00de9a08 BW1M119 01afb380
	static LH3DTexture* MiscScrollTexture;
	// BW1W120 00e01df4 BW1M119 01afb37c
	static LH3DMaterial* NavigationScrollMaterial;
	// BW1W120 00e01df8 BW1M119 01afb378
	static LH3DMaterial* CreditsScrollMaterial;
	// BW1W120 00e01df0 BW1M119 01afb374
	static LH3DMaterial* CreatureScrollMaterial;
	// BW1W120 00e01dec BW1M119 01afb370
	static LH3DMaterial* VillageLifeScrollMaterial;
	// BW1W120 00e01de8 BW1M119 01afb36c
	static LH3DMaterial* MiraclesScrollMaterial;
	// BW1W120 00e01de4 BW1M119 01afb368
	static LH3DMaterial* MiscScrollMaterial;
	// BW1W120 00e01de0 BW1M119 01afb364
	static LH3DMaterial* HistoryScrollMaterial;
	// BW1W120 00e01e48 BW1M119 01afb360
	static SubmeshName* CreditsScrollSubMesh;
	// BW1W120 00e01e4c BW1M119 01afb35c
	static SubmeshName* NavigationScrollSubMesh;
	// BW1W120 00e01e50 BW1M119 01afb358
	static SubmeshName* CreatureScrollSubMesh;
	// BW1W120 00e01e54 BW1M119 01afb354
	static SubmeshName* VillageLifeScrollSubMesh;
	// BW1W120 00e01e58 BW1M119 01afb350
	static SubmeshName* MiraclesScrollSubMesh;
	// BW1W120 00e01e5c BW1M119 01afb34c
	static SubmeshName* MiscScrollSubMesh;
	// BW1W120 00e01e60 BW1M119 01afb348
	static SubmeshName* HistoryScrollSubMesh;
	// BW1W120 00de1a04 BW1M119 01af7348
	static wchar_t DidYouKnowScrollText[CREDITS_ROOM_TEXT_SIZE];
	// BW1W120 00e01e64 BW1M119 01af7344
	static long DidYouKnowScrollOffset;
	// BW1W120 00e01e68 BW1M119 01af7340
	static unsigned long DidYouKnowScrollNumLines;
	// BW1W120 00e01e6c BW1M119 01af733c
	static uint32_t NumNavigationSeen;
	// BW1W120 00df9d1c BW1M119 01af727c
	static uint32_t NavigationSeen[CREDITS_ROOM_DYK_MAX];
	// BW1W120 00e01e70 BW1M119 01af7278
	static uint32_t NumCreatureSeen;
	// BW1W120 00df5c58 BW1M119 01af71b8
	static uint32_t CreatureSeen[CREDITS_ROOM_DYK_MAX];
	// BW1W120 00e01e74 BW1M119 01af71b4
	static uint32_t NumVillageLifeSeen;
	// BW1W120 00df1b94 BW1M119 01af70f4
	static uint32_t VillageLifeSeen[CREDITS_ROOM_DYK_MAX];
	// BW1W120 00e01e78 BW1M119 01af70f0
	static uint32_t NumMiraclesSeen;
	// BW1W120 00dedad0 BW1M119 01af7030
	static uint32_t MiraclesSeen[CREDITS_ROOM_DYK_MAX];
	// BW1W120 00e01e7c BW1M119 01af702c
	static uint32_t NumMiscSeen;
	// BW1W120 00de9a0c BW1M119 01af6f6c
	static uint32_t MiscSeen[CREDITS_ROOM_DYK_MAX];
	// BW1W120 00dfdde0 BW1M119 01af2f6c
	static wchar_t CreditsScrollText[CREDITS_ROOM_TEXT_SIZE];
	// BW1W120 00e01e80 BW1M119 01af2f68
	static long CreditsScrollOffset;
	// BW1W120 00e01e84 BW1M119 01af2f64
	static unsigned long CreditsScrollNumLines;
	// BW1W120 00df9ddc BW1M119 01aeef64
	static wchar_t NavigationScrollText[CREDITS_ROOM_TEXT_SIZE];
	// BW1W120 00e01e88 BW1M119 01aeef60
	static long NavigationScrollOffset;
	// BW1W120 00e01e8c BW1M119 01aeef5c
	static unsigned long NavigationScrollNumLines;
	// BW1W120 00dedb90 BW1M119 01aeaf5c
	static wchar_t MiraclesScrollText[CREDITS_ROOM_TEXT_SIZE];
	// BW1W120 00e01e90 BW1M119 01aeaf58
	static long MiraclesScrollOffset;
	// BW1W120 00e01e94 BW1M119 01aeaf54
	static unsigned long MiraclesScrollNumLines;
	// BW1W120 00df5d18 BW1M119 01ae6f54
	static wchar_t CreatureScrollText[CREDITS_ROOM_TEXT_SIZE];
	// BW1W120 00e01e98 BW1M119 01ae6f50
	static long CreatureScrollOffset;
	// BW1W120 00e01e9c BW1M119 01ae6f4c
	static unsigned long CreatureScrollNumLines;
	// BW1W120 00df1c54 BW1M119 01ae2f4c
	static wchar_t VillageLifeScrollText[CREDITS_ROOM_TEXT_SIZE];
	// BW1W120 00e01ea0 BW1M119 01ae2f48
	static long VillageLifeScrollOffset;
	// BW1W120 00e01ea4 BW1M119 01ae2f44
	static unsigned long VillageLifeScrollNumLines;
	// BW1W120 00de9acc BW1M119 01adef44
	static wchar_t MiscScrollText[CREDITS_ROOM_TEXT_SIZE];
	// BW1W120 00e01ea8 BW1M119 01adef40
	static long MiscScrollOffset;
	// BW1W120 00e01eac BW1M119 01adef3c
	static unsigned long MiscScrollNumLines;
	// BW1W120 00de5a08 BW1M119 01adaf3c
	static wchar_t HistoryScrollText[CREDITS_ROOM_TEXT_SIZE];
	// BW1W120 00e01eb0 BW1M119 01adaf38
	static long HistoryScrollOffset;
	// BW1W120 00e01eb4 BW1M119 01adaf34
	static unsigned long HistoryScrollNumLines;
	// BW1W120 00e01eb8 BW1M119 01adaf30
	static CREDITS_ROOM_SCROLL SelectedScroll;
	// BW1W120 00c280c8
	static bool32_t (*ControlSetCallbacks[CREDITS_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c280e4
	static bool32_t (*ControlGetCallbacks[CREDITS_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c28100
	static ControlDescriptionData Controls[CREDITS_ROOM_CONTROL_COUNT];
	// Override methods

	// BW1W120 0078cbe0 BW1M119 012a80e0
	virtual bool32_t IsAvailable();
	// BW1W120 0078b240 BW1M119 012a71d0
	virtual void TriggerIntroCamera(bool snap, Zoomer3d* position, Zoomer3d* focus);
	// BW1W120 0078b280 BW1M119 012aa7a0
	virtual void PreToolTipProcess();
	// BW1W120 0078b2d0 BW1M119 012aa510
	virtual void Draw();
	// BW1W120 0078b520 BW1M119 012aa490
	virtual bool32_t UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message);
	// BW1W120 0078b540 BW1M119 012aa430
	virtual bool32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
	// BW1W120 0078c7d0 BW1M119 012a8360
	virtual void InitEngine();
	// BW1W120 0078cab0 BW1M119 012a8170
	virtual void CloseEngine();
	// BW1W120 0078b230 BW1M119 012a7180
	virtual void MakeScrollText(LH3DTexture* texture);

	// BW1W120 0078b0b0 BW1M119 012aa830
	CreditsRoom();
	// BW1W120 0078b270 BW1M119 null
	~CreditsRoom();

	// BW1W120 0078ce70 BW1M119 012a79e0
	static void DYKSave(GameOSFile& file);
	// BW1W120 0078d150 BW1M119 012a7540
	static void DYKLoad(GameOSFile& file);
	// BW1W120 0078cc10 BW1M119 010810f0
	static bool32_t HasDidYouKnowBeenSeen(unsigned long script_id, DYK_CATEGORY category);
	// BW1W120 0078cd20 BW1M119 012a7e30
	static void AddDidYouKnow(unsigned long script_id, DYK_CATEGORY category);
	// BW1W120 0078d420 BW1M119 012a7250
	void Clear();
	// BW1W120 0078b560 BW1M119 012aa390
	static bool32_t CreditsScrollCreditsSet(CallbackData& data);
	// BW1W120 0078b590 BW1M119 012aa1e0
	static bool32_t CreditsScrollCreditsGet(CallbackData& data);
	// BW1W120 0078b680 BW1M119 012aa140
	static bool32_t CreditsScrollNavigationSet(CallbackData& data);
	// BW1W120 0078b6c0 BW1M119 012a9f90
	static bool32_t CreditsScrollNavigationGet(CallbackData& data);
	// BW1W120 0078b7b0 BW1M119 012a9ef0
	static bool32_t CreditsScrollCreatureSet(CallbackData& data);
	// BW1W120 0078b7f0 BW1M119 012a9d40
	static bool32_t CreditsScrollCreatureGet(CallbackData& data);
	// BW1W120 0078b8e0 BW1M119 012a9ca0
	static bool32_t CreditsScrollVillageLifeSet(CallbackData& data);
	// BW1W120 0078b920 BW1M119 012a9af0
	static bool32_t CreditsScrollVillageLifeGet(CallbackData& data);
	// BW1W120 0078ba10 BW1M119 012a9a50
	static bool32_t CreditsScrollMiraclesSet(CallbackData& data);
	// BW1W120 0078ba50 BW1M119 012a98a0
	static bool32_t CreditsScrollMiraclesGet(CallbackData& data);
	// BW1W120 0078bb40 BW1M119 012a9800
	static bool32_t CreditsScrollMiscalaneusSet(CallbackData& data);
	// BW1W120 0078bb80 BW1M119 012a9650
	static bool32_t CreditsScrollMiscalaneusGet(CallbackData& data);
	// BW1W120 0078bc70 BW1M119 012a95b0
	static bool32_t CreditsScrollTextHistorySet(CallbackData& data);
	// BW1W120 0078bcb0 BW1M119 012a93f0
	static bool32_t CreditsScrollTextHistoryGet(CallbackData& data);
	// BW1W120 0078bda0 BW1M119 012a90f0
	static void MakeCreditsText(bool32_t use_sub_mesh);
	// BW1W120 0078c040 BW1M119 012a8fa0
	static void MakeNavigationText(bool32_t use_sub_mesh);
	// BW1W120 0078c110 BW1M119 012a8e50
	static void MakeCreatureText(bool32_t use_sub_mesh);
	// BW1W120 0078c1e0 BW1M119 012a8d00
	static void MakeVillageLifeText(bool32_t use_sub_mesh);
	// BW1W120 0078c2b0 BW1M119 012a8bb0
	static void MakeMiraclesText(bool32_t use_sub_mesh);
	// BW1W120 0078c380 BW1M119 012a8a60
	static void MakeMiscText(bool32_t use_sub_mesh);
	// BW1W120 0078c450 BW1M119 012a8740
	static void MakeHistoryText(bool32_t use_sub_mesh);
};

#endif /* BW1_DECOMP_CREDITS_ROOM_INCLUDED_H */
