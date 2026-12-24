#ifndef BW1_DECOMP_CHALLENGE_ROOM_INCLUDED_H
#define BW1_DECOMP_CHALLENGE_ROOM_INCLUDED_H

#include <assert.h>    /* For static_assert */
#include <stdint.h>    /* For uint8_t */
#include <re_common.h> /* For bool32_t */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>   /* For class LHLinkedList */

#include "chlasm/ScriptChallengeEnums.h" /* For enum ScriptChallengeEnums */
#include "PictureRoom.h"                 /* For struct PictureRoomBase */
#include "ScriptDLL.h"                   /* For enum VMType */

// Forward Declares

class GameOSFile;

struct SnapShotData
{
	ScriptChallengeEnums Challenge;
	char*                ScriptName;
	uint32_t             HelpText;
	float                Alignment;
	float                Success;
	LHPoint              Position;
	LHPoint              Focus;
	uint32_t             Type; // SNAPSHOT's quest/challenge keyword
};

#define CHALLENGE_ROOM_CONTROL_COUNT         106
#define CHALLENGE_ROOM_SCROLL_TEXTURE_PATH   "Data\\Textures\\ChallengeScroll.raw"
#define CHALLENGE_ROOM_SCRIPT_NAME_LENGTH    0x40
#define CHALLENGE_ROOM_MAX_SCRIPT_VALUES     0xc
#define CHALLENGE_ROOM_SCROLL_TEXT_LENGTH    0x2000
#define CHALLENGE_ROOM_PICTURE_ALPHA_REF     0xfa
#define CHALLENGE_ROOM_HI_RES_PICTURE_COUNT  11
#define CHALLENGE_ROOM_TEXT_LENGTH           0x40
#define CHALLENGE_ROOM_TEXT_TOP              10
#define CHALLENGE_ROOM_TEXT_SHADOW_OFFSET    2
#define CHALLENGE_ROOM_TEXT_Z                10.0f
#define CHALLENGE_ROOM_TEXT_CLIP_BOTTOM      4096.0f
#define CHALLENGE_ROOM_SCROLL_ZOOM_THRESHOLD 0.5

struct LH3DMaterial;
struct LH3DTexture;
struct SubmeshName;

struct TempleChallenge
{
	uint16_t Id;
	char     ScriptName[CHALLENGE_ROOM_SCRIPT_NAME_LENGTH];
	uint32_t HelpText;
	float    Success;
	float    Alignment;
	LHPoint  Position;
	LHPoint  Focus;
	uint32_t StartTurn;
	uint32_t CompletedTurn;
	int      NumValues;
	void*    Values[CHALLENGE_ROOM_MAX_SCRIPT_VALUES];
	VMType   Types[CHALLENGE_ROOM_MAX_SCRIPT_VALUES];
	bool32_t Quest;

	// Constructors

	// BW1W120 00781210 BW1M119 011be570
	TempleChallenge(GameOSFile& file);

	// BW1W120 00781230 BW1M119 011be4a0
	TempleChallenge(uint16_t id, char* script_name, unsigned long help_text, float alignment, float success,
	                const LHPoint& position, const LHPoint& focus, unsigned long num_values, void** values,
	                VMType* types);
	// BW1W120 00781290 BW1M119 011be430
	~TempleChallenge();
	// BW1W120 00781370 BW1M119 inlined
	void UpdateValues(char* script_name, unsigned long help_text, float alignment, float success,
	                  const LHPoint& position, const LHPoint& focus, unsigned long num_values, void** values,
	                  VMType* types);
	// BW1W120 007812a0 BW1M119 011be1e0
	void SetupValues(char* script_name, unsigned long help_text, float alignment, float success,
	                 const LHPoint& position, const LHPoint& focus, unsigned long num_values, void** values,
	                 VMType* types);

	// Non-virtual methods

	// BW1W120 00781410 BW1M119 inlined
	uint32_t GetHelpText() const;
	// BW1W120 007813d0 BW1M119 011be140
	LHPoint GetFocus() const;
	// BW1W120 00781460 BW1M119 011be010
	void StartScript(bool32_t set_camera);
	// BW1W120 007817a0 BW1M119 011bd0c0
	void LoadChallenge(GameOSFile& file);
	// BW1W120 007814e0 BW1M119 011bd880
	void SaveChallenge(GameOSFile& file);
	// BW1W120 007813b0 BW1M119 011be190
	LHPoint GetPosition() const;
	// BW1W120 007813f0 BW1M119 011be100
	float GetSuccess() const;
	// BW1W120 00781440 BW1M119 inlined
	bool32_t IsCompleted() const;
	// BW1W120 00781420 BW1M119 inlined
	uint32_t GetStartTurn() const;
	// BW1W120 00781430 BW1M119 inlined
	uint32_t GetCompletedTurn() const;
};

class ChallengeRoom : public PictureRoomBase
{
public:
	// BW1W120 00dd0bd8 BW1M119 01a7dbe8
	static LHLinkedList<TempleChallenge*> Challenges;
	// BW1W120 00dd0bec BW1M119 01a7dbe4
	static bool32_t StartPending;
	// BW1W120 00dd0bf0 BW1M119 01a7dbe0
	static TempleChallenge* PendingChallenge;
	// BW1W120 00dd0bf4 BW1M119 01a7dbdc
	static LH3DTexture* ScrollTexture;
	// BW1W120 00dd0bf8 BW1M119 01a7dbd8
	static LH3DMaterial* ScrollMaterial;
	// BW1W120 00dccbd8 BW1M119 01a79bd8
	static wchar_t ScrollText[CHALLENGE_ROOM_SCROLL_TEXT_LENGTH];
	// BW1W120 00dd0bfc BW1M119 01a79bd4
	static int ScrollOffset;
	// BW1W120 00dccbd4 BW1M119 01a79bd0
	static int ScrollLineCount;
	// BW1W120 00dd0c00 BW1M119 01a79bcc
	static bool32_t ButtonHighlighted;
	// BW1W120 00dd0c08 BW1M119 01a79bc4
	static bool32_t ScrollSubMeshShown;
	// BW1W120 00dd0c04 BW1M119 01a79bc8
	static SubmeshName* ScrollSubMesh;

	// BW1W120 00784ea0 BW1M119 011b4220
	void Clear();
	// BW1W120 00784070 BW1M119 011b5e60
	static void InitPictureTextures();
	// BW1W120 007840c0 BW1M119 011b5d90
	static void DestroyPictureTextures();
	// BW1W120 00784450 BW1M119 011b5810
	static void FindTextureFilenameHiResWithPath(char* path, unsigned long index);
	// BW1W120 007844b0 BW1M119 inlined
	static void FindTextureFilenameHiResAlphaWithPath(char* path, unsigned long index);
	// BW1W120 00784510 BW1M119 011b5740
	static void FindTextureFilenameLoResWithPath(char* path, unsigned long index);
	// BW1W120 00784720 BW1M119 011b54f0
	static void AddThingReferences(TempleChallenge* challenge);
	// BW1W120 00784750 BW1M119 011b5420
	static void ReleaseThingReferences(TempleChallenge* challenge);

	// BW1W120 00784de0 BW1M119 011b4630
	static void ChallengeClear();
	// BW1W120 00784f30 BW1M119 011b4150
	static unsigned long GetNumOfChallenges();
	// BW1W120 00784f40 BW1M119 011b3fd0
	static TempleChallenge* GetChallengeAtPosition(unsigned long position);
	// Static methods

	// BW1W120 00784a30 BW1M119 011b4e70
	static bool32_t CopyChallengeFiles(char* source_path, char* destination_path);
	// BW1W120 00784b30 BW1M119 011b4de0
	static bool32_t CreateChallengeFiles(char* path);
	// BW1W120 007821f0 BW1M119 011bc4a0
	static void ChallengePicturesSet(CallbackData& data, unsigned long index);
	// BW1W120 00782260 BW1M119 011bc1a0
	static void ChallengePicturesGet(CallbackData& data, unsigned long index);
	// BW1W120 00782520 BW1M119 inlined
	static void ChallengeFramesSet(CallbackData& data, unsigned long index);
	// BW1W120 00782530 BW1M119 inlined
	static void ChallengeFramesGet(CallbackData& data, unsigned long index);
	// BW1W120 00782550 BW1M119 inlined
	static void ChallengeFramesSilverSet(CallbackData& data, unsigned long index);
	// BW1W120 00782560 BW1M119 011bbed0
	static void ChallengeFramesSilverGet(CallbackData& data, unsigned long index);
	// BW1W120 007825c0 BW1M119 inlined
	static void ChallengeFramesGoldSet(CallbackData& data, unsigned long index);
	// BW1W120 007825d0 BW1M119 011bbe00
	static void ChallengeFramesGoldGet(CallbackData& data, unsigned long index);
	// BW1W120 00782410 BW1M119 011bc0b0
	static void ChallengeButtonsSet(CallbackData& data, unsigned long index);
	// BW1W120 00782490 BW1M119 011bbfa0
	static void ChallengeButtonsGet(CallbackData& data, unsigned long index);
	// BW1W120 00782630 BW1M119 011bbd90
	static bool32_t ChallengePicture1Set(CallbackData& data);
	// BW1W120 00782650 BW1M119 011bbd20
	static bool32_t ChallengePicture2Set(CallbackData& data);
	// BW1W120 00782670 BW1M119 011bbcb0
	static bool32_t ChallengePicture3Set(CallbackData& data);
	// BW1W120 00782690 BW1M119 011bbc40
	static bool32_t ChallengePicture4Set(CallbackData& data);
	// BW1W120 007826b0 BW1M119 011bbbd0
	static bool32_t ChallengePicture5Set(CallbackData& data);
	// BW1W120 007826d0 BW1M119 011bbb60
	static bool32_t ChallengePicture6Set(CallbackData& data);
	// BW1W120 007826f0 BW1M119 011bbaf0
	static bool32_t ChallengePicture7Set(CallbackData& data);
	// BW1W120 00782710 BW1M119 011bba80
	static bool32_t ChallengePicture8Set(CallbackData& data);
	// BW1W120 00782730 BW1M119 011bba10
	static bool32_t ChallengePicture9Set(CallbackData& data);
	// BW1W120 00782750 BW1M119 011bb990
	static bool32_t ChallengePicture10Set(CallbackData& data);
	// BW1W120 00782770 BW1M119 011bb910
	static bool32_t ChallengePicture11Set(CallbackData& data);
	// BW1W120 00782790 BW1M119 011bb890
	static bool32_t ChallengePicture12Set(CallbackData& data);
	// BW1W120 007827b0 BW1M119 011bb810
	static bool32_t ChallengePicture13Set(CallbackData& data);
	// BW1W120 007827d0 BW1M119 011bb790
	static bool32_t ChallengePicture14Set(CallbackData& data);
	// BW1W120 007827f0 BW1M119 011bb710
	static bool32_t ChallengePicture15Set(CallbackData& data);
	// BW1W120 00782810 BW1M119 011bb690
	static bool32_t ChallengePicture16Set(CallbackData& data);
	// BW1W120 00782830 BW1M119 011bb610
	static bool32_t ChallengePicture17Set(CallbackData& data);
	// BW1W120 00782850 BW1M119 011bb590
	static bool32_t ChallengePicture18Set(CallbackData& data);
	// BW1W120 00782870 BW1M119 011bb510
	static bool32_t ChallengePicture19Set(CallbackData& data);
	// BW1W120 00782890 BW1M119 011bb490
	static bool32_t ChallengePicture20Set(CallbackData& data);
	// BW1W120 007828b0 BW1M119 011bb410
	static bool32_t ChallengePicture21Set(CallbackData& data);
	// BW1W120 007828d0 BW1M119 011bb3a0
	static bool32_t ChallengePicture1Get(CallbackData& data);
	// BW1W120 007828f0 BW1M119 011bb330
	static bool32_t ChallengePicture2Get(CallbackData& data);
	// BW1W120 00782910 BW1M119 011bb2c0
	static bool32_t ChallengePicture3Get(CallbackData& data);
	// BW1W120 00782930 BW1M119 011bb250
	static bool32_t ChallengePicture4Get(CallbackData& data);
	// BW1W120 00782950 BW1M119 011bb1e0
	static bool32_t ChallengePicture5Get(CallbackData& data);
	// BW1W120 00782970 BW1M119 011bb170
	static bool32_t ChallengePicture6Get(CallbackData& data);
	// BW1W120 00782990 BW1M119 011bb100
	static bool32_t ChallengePicture7Get(CallbackData& data);
	// BW1W120 007829b0 BW1M119 011bb090
	static bool32_t ChallengePicture8Get(CallbackData& data);
	// BW1W120 007829d0 BW1M119 011bb020
	static bool32_t ChallengePicture9Get(CallbackData& data);
	// BW1W120 007829f0 BW1M119 011bafa0
	static bool32_t ChallengePicture10Get(CallbackData& data);
	// BW1W120 00782a10 BW1M119 011baf20
	static bool32_t ChallengePicture11Get(CallbackData& data);
	// BW1W120 00782a30 BW1M119 011baea0
	static bool32_t ChallengePicture12Get(CallbackData& data);
	// BW1W120 00782a50 BW1M119 011bae20
	static bool32_t ChallengePicture13Get(CallbackData& data);
	// BW1W120 00782a70 BW1M119 011bada0
	static bool32_t ChallengePicture14Get(CallbackData& data);
	// BW1W120 00782a90 BW1M119 011bad20
	static bool32_t ChallengePicture15Get(CallbackData& data);
	// BW1W120 00782ab0 BW1M119 011baca0
	static bool32_t ChallengePicture16Get(CallbackData& data);
	// BW1W120 00782ad0 BW1M119 011bac20
	static bool32_t ChallengePicture17Get(CallbackData& data);
	// BW1W120 00782af0 BW1M119 011baba0
	static bool32_t ChallengePicture18Get(CallbackData& data);
	// BW1W120 00782b10 BW1M119 011bab20
	static bool32_t ChallengePicture19Get(CallbackData& data);
	// BW1W120 00782b30 BW1M119 011baaa0
	static bool32_t ChallengePicture20Get(CallbackData& data);
	// BW1W120 00782b50 BW1M119 011baa20
	static bool32_t ChallengePicture21Get(CallbackData& data);
	// BW1W120 00782b70 BW1M119 011ba9d0
	static bool32_t ChallengeFrame1Set(CallbackData& data);
	// BW1W120 00782b90 BW1M119 011ba980
	static bool32_t ChallengeFrame2Set(CallbackData& data);
	// BW1W120 00782bb0 BW1M119 011ba930
	static bool32_t ChallengeFrame3Set(CallbackData& data);
	// BW1W120 00782bd0 BW1M119 011ba8e0
	static bool32_t ChallengeFrame4Set(CallbackData& data);
	// BW1W120 00782bf0 BW1M119 011ba890
	static bool32_t ChallengeFrame5Set(CallbackData& data);
	// BW1W120 00782c10 BW1M119 011ba840
	static bool32_t ChallengeFrame6Set(CallbackData& data);
	// BW1W120 00782c30 BW1M119 011ba7f0
	static bool32_t ChallengeFrame7Set(CallbackData& data);
	// BW1W120 00782c50 BW1M119 011ba7a0
	static bool32_t ChallengeFrame8Set(CallbackData& data);
	// BW1W120 00782c70 BW1M119 011ba750
	static bool32_t ChallengeFrame9Set(CallbackData& data);
	// BW1W120 00782c90 BW1M119 011ba700
	static bool32_t ChallengeFrame10Set(CallbackData& data);
	// BW1W120 00782cb0 BW1M119 011ba6b0
	static bool32_t ChallengeFrame11Set(CallbackData& data);
	// BW1W120 00782cd0 BW1M119 011ba660
	static bool32_t ChallengeFrame12Set(CallbackData& data);
	// BW1W120 00782cf0 BW1M119 011ba610
	static bool32_t ChallengeFrame13Set(CallbackData& data);
	// BW1W120 00782d10 BW1M119 011ba5c0
	static bool32_t ChallengeFrame14Set(CallbackData& data);
	// BW1W120 00782d30 BW1M119 011ba570
	static bool32_t ChallengeFrame15Set(CallbackData& data);
	// BW1W120 00782d50 BW1M119 011ba520
	static bool32_t ChallengeFrame16Set(CallbackData& data);
	// BW1W120 00782d70 BW1M119 011ba4d0
	static bool32_t ChallengeFrame17Set(CallbackData& data);
	// BW1W120 00782d90 BW1M119 011ba480
	static bool32_t ChallengeFrame18Set(CallbackData& data);
	// BW1W120 00782db0 BW1M119 011ba430
	static bool32_t ChallengeFrame19Set(CallbackData& data);
	// BW1W120 00782dd0 BW1M119 011ba3e0
	static bool32_t ChallengeFrame20Set(CallbackData& data);
	// BW1W120 00782df0 BW1M119 011ba390
	static bool32_t ChallengeFrame21Set(CallbackData& data);
	// BW1W120 00782e10 BW1M119 011ba310
	static bool32_t ChallengeFrame1Get(CallbackData& data);
	// BW1W120 00782e30 BW1M119 011ba290
	static bool32_t ChallengeFrame2Get(CallbackData& data);
	// BW1W120 00782e50 BW1M119 011ba210
	static bool32_t ChallengeFrame3Get(CallbackData& data);
	// BW1W120 00782e70 BW1M119 011ba190
	static bool32_t ChallengeFrame4Get(CallbackData& data);
	// BW1W120 00782e90 BW1M119 011ba110
	static bool32_t ChallengeFrame5Get(CallbackData& data);
	// BW1W120 00782eb0 BW1M119 011ba090
	static bool32_t ChallengeFrame6Get(CallbackData& data);
	// BW1W120 00782ed0 BW1M119 011ba010
	static bool32_t ChallengeFrame7Get(CallbackData& data);
	// BW1W120 00782ef0 BW1M119 011b9f90
	static bool32_t ChallengeFrame8Get(CallbackData& data);
	// BW1W120 00782f10 BW1M119 011b9f10
	static bool32_t ChallengeFrame9Get(CallbackData& data);
	// BW1W120 00782f30 BW1M119 011b9e90
	static bool32_t ChallengeFrame10Get(CallbackData& data);
	// BW1W120 00782f50 BW1M119 011b9e10
	static bool32_t ChallengeFrame11Get(CallbackData& data);
	// BW1W120 00782f70 BW1M119 011b9d90
	static bool32_t ChallengeFrame12Get(CallbackData& data);
	// BW1W120 00782f90 BW1M119 011b9d10
	static bool32_t ChallengeFrame13Get(CallbackData& data);
	// BW1W120 00782fb0 BW1M119 011b9c90
	static bool32_t ChallengeFrame14Get(CallbackData& data);
	// BW1W120 00782fd0 BW1M119 011b9c10
	static bool32_t ChallengeFrame15Get(CallbackData& data);
	// BW1W120 00782ff0 BW1M119 011b9b90
	static bool32_t ChallengeFrame16Get(CallbackData& data);
	// BW1W120 00783010 BW1M119 011b9b10
	static bool32_t ChallengeFrame17Get(CallbackData& data);
	// BW1W120 00783030 BW1M119 011b9a90
	static bool32_t ChallengeFrame18Get(CallbackData& data);
	// BW1W120 00783050 BW1M119 011b9a10
	static bool32_t ChallengeFrame19Get(CallbackData& data);
	// BW1W120 00783070 BW1M119 011b9990
	static bool32_t ChallengeFrame20Get(CallbackData& data);
	// BW1W120 00783090 BW1M119 011b9910
	static bool32_t ChallengeFrame21Get(CallbackData& data);
	// BW1W120 007830b0 BW1M119 011b98b0
	static bool32_t ChallengeFrameSilver1Set(CallbackData& data);
	// BW1W120 007830d0 BW1M119 011b9850
	static bool32_t ChallengeFrameSilver2Set(CallbackData& data);
	// BW1W120 007830f0 BW1M119 011b97f0
	static bool32_t ChallengeFrameSilver3Set(CallbackData& data);
	// BW1W120 00783110 BW1M119 011b9790
	static bool32_t ChallengeFrameSilver4Set(CallbackData& data);
	// BW1W120 00783130 BW1M119 011b9730
	static bool32_t ChallengeFrameSilver5Set(CallbackData& data);
	// BW1W120 00783150 BW1M119 011b96d0
	static bool32_t ChallengeFrameSilver6Set(CallbackData& data);
	// BW1W120 00783170 BW1M119 011b9670
	static bool32_t ChallengeFrameSilver7Set(CallbackData& data);
	// BW1W120 00783190 BW1M119 011b9610
	static bool32_t ChallengeFrameSilver8Set(CallbackData& data);
	// BW1W120 007831b0 BW1M119 011b95b0
	static bool32_t ChallengeFrameSilver9Set(CallbackData& data);
	// BW1W120 007831d0 BW1M119 011b9550
	static bool32_t ChallengeFrameSilver10Set(CallbackData& data);
	// BW1W120 007831f0 BW1M119 011b94f0
	static bool32_t ChallengeFrameSilver11Set(CallbackData& data);
	// BW1W120 00783210 BW1M119 011b9490
	static bool32_t ChallengeFrameSilver12Set(CallbackData& data);
	// BW1W120 00783230 BW1M119 011b9430
	static bool32_t ChallengeFrameSilver13Set(CallbackData& data);
	// BW1W120 00783250 BW1M119 011b93d0
	static bool32_t ChallengeFrameSilver14Set(CallbackData& data);
	// BW1W120 00783270 BW1M119 011b9370
	static bool32_t ChallengeFrameSilver15Set(CallbackData& data);
	// BW1W120 00783290 BW1M119 011b9310
	static bool32_t ChallengeFrameSilver16Set(CallbackData& data);
	// BW1W120 007832b0 BW1M119 011b92b0
	static bool32_t ChallengeFrameSilver17Set(CallbackData& data);
	// BW1W120 007832d0 BW1M119 011b9250
	static bool32_t ChallengeFrameSilver18Set(CallbackData& data);
	// BW1W120 007832f0 BW1M119 011b91f0
	static bool32_t ChallengeFrameSilver19Set(CallbackData& data);
	// BW1W120 00783310 BW1M119 011b9190
	static bool32_t ChallengeFrameSilver20Set(CallbackData& data);
	// BW1W120 00783330 BW1M119 011b9130
	static bool32_t ChallengeFrameSilver21Set(CallbackData& data);
	// BW1W120 00783350 BW1M119 011b90b0
	static bool32_t ChallengeFrameSilver1Get(CallbackData& data);
	// BW1W120 00783370 BW1M119 011b9030
	static bool32_t ChallengeFrameSilver2Get(CallbackData& data);
	// BW1W120 00783390 BW1M119 011b8fb0
	static bool32_t ChallengeFrameSilver3Get(CallbackData& data);
	// BW1W120 007833b0 BW1M119 011b8f30
	static bool32_t ChallengeFrameSilver4Get(CallbackData& data);
	// BW1W120 007833d0 BW1M119 011b8eb0
	static bool32_t ChallengeFrameSilver5Get(CallbackData& data);
	// BW1W120 007833f0 BW1M119 011b8e30
	static bool32_t ChallengeFrameSilver6Get(CallbackData& data);
	// BW1W120 00783410 BW1M119 011b8db0
	static bool32_t ChallengeFrameSilver7Get(CallbackData& data);
	// BW1W120 00783430 BW1M119 011b8d30
	static bool32_t ChallengeFrameSilver8Get(CallbackData& data);
	// BW1W120 00783450 BW1M119 011b8cb0
	static bool32_t ChallengeFrameSilver9Get(CallbackData& data);
	// BW1W120 00783470 BW1M119 011b8c30
	static bool32_t ChallengeFrameSilver10Get(CallbackData& data);
	// BW1W120 00783490 BW1M119 011b8bb0
	static bool32_t ChallengeFrameSilver11Get(CallbackData& data);
	// BW1W120 007834b0 BW1M119 011b8b30
	static bool32_t ChallengeFrameSilver12Get(CallbackData& data);
	// BW1W120 007834d0 BW1M119 011b8ab0
	static bool32_t ChallengeFrameSilver13Get(CallbackData& data);
	// BW1W120 007834f0 BW1M119 011b8a30
	static bool32_t ChallengeFrameSilver14Get(CallbackData& data);
	// BW1W120 00783510 BW1M119 011b89b0
	static bool32_t ChallengeFrameSilver15Get(CallbackData& data);
	// BW1W120 00783530 BW1M119 011b8930
	static bool32_t ChallengeFrameSilver16Get(CallbackData& data);
	// BW1W120 00783550 BW1M119 011b88b0
	static bool32_t ChallengeFrameSilver17Get(CallbackData& data);
	// BW1W120 00783570 BW1M119 011b8830
	static bool32_t ChallengeFrameSilver18Get(CallbackData& data);
	// BW1W120 00783590 BW1M119 011b87b0
	static bool32_t ChallengeFrameSilver19Get(CallbackData& data);
	// BW1W120 007835b0 BW1M119 011b8730
	static bool32_t ChallengeFrameSilver20Get(CallbackData& data);
	// BW1W120 007835d0 BW1M119 011b86b0
	static bool32_t ChallengeFrameSilver21Get(CallbackData& data);
	// BW1W120 007835f0 BW1M119 011b8650
	static bool32_t ChallengeFrameGold1Set(CallbackData& data);
	// BW1W120 00783610 BW1M119 011b85f0
	static bool32_t ChallengeFrameGold2Set(CallbackData& data);
	// BW1W120 00783630 BW1M119 011b8590
	static bool32_t ChallengeFrameGold3Set(CallbackData& data);
	// BW1W120 00783650 BW1M119 011b8530
	static bool32_t ChallengeFrameGold4Set(CallbackData& data);
	// BW1W120 00783670 BW1M119 011b84d0
	static bool32_t ChallengeFrameGold5Set(CallbackData& data);
	// BW1W120 00783690 BW1M119 011b8470
	static bool32_t ChallengeFrameGold6Set(CallbackData& data);
	// BW1W120 007836b0 BW1M119 011b8410
	static bool32_t ChallengeFrameGold7Set(CallbackData& data);
	// BW1W120 007836d0 BW1M119 011b83b0
	static bool32_t ChallengeFrameGold8Set(CallbackData& data);
	// BW1W120 007836f0 BW1M119 011b8350
	static bool32_t ChallengeFrameGold9Set(CallbackData& data);
	// BW1W120 00783710 BW1M119 011b82f0
	static bool32_t ChallengeFrameGold10Set(CallbackData& data);
	// BW1W120 00783730 BW1M119 011b8290
	static bool32_t ChallengeFrameGold11Set(CallbackData& data);
	// BW1W120 00783750 BW1M119 011b8230
	static bool32_t ChallengeFrameGold12Set(CallbackData& data);
	// BW1W120 00783770 BW1M119 011b81d0
	static bool32_t ChallengeFrameGold13Set(CallbackData& data);
	// BW1W120 00783790 BW1M119 011b8170
	static bool32_t ChallengeFrameGold14Set(CallbackData& data);
	// BW1W120 007837b0 BW1M119 011b8110
	static bool32_t ChallengeFrameGold15Set(CallbackData& data);
	// BW1W120 007837d0 BW1M119 011b80b0
	static bool32_t ChallengeFrameGold16Set(CallbackData& data);
	// BW1W120 007837f0 BW1M119 011b8050
	static bool32_t ChallengeFrameGold17Set(CallbackData& data);
	// BW1W120 00783810 BW1M119 011b7ff0
	static bool32_t ChallengeFrameGold18Set(CallbackData& data);
	// BW1W120 00783830 BW1M119 011b7f90
	static bool32_t ChallengeFrameGold19Set(CallbackData& data);
	// BW1W120 00783850 BW1M119 011b7f30
	static bool32_t ChallengeFrameGold20Set(CallbackData& data);
	// BW1W120 00783870 BW1M119 011b7ed0
	static bool32_t ChallengeFrameGold21Set(CallbackData& data);
	// BW1W120 00783890 BW1M119 011b7e50
	static bool32_t ChallengeFrameGold1Get(CallbackData& data);
	// BW1W120 007838b0 BW1M119 011b7dd0
	static bool32_t ChallengeFrameGold2Get(CallbackData& data);
	// BW1W120 007838d0 BW1M119 011b7d50
	static bool32_t ChallengeFrameGold3Get(CallbackData& data);
	// BW1W120 007838f0 BW1M119 011b7cd0
	static bool32_t ChallengeFrameGold4Get(CallbackData& data);
	// BW1W120 00783910 BW1M119 011b7c50
	static bool32_t ChallengeFrameGold5Get(CallbackData& data);
	// BW1W120 00783930 BW1M119 011b7bd0
	static bool32_t ChallengeFrameGold6Get(CallbackData& data);
	// BW1W120 00783950 BW1M119 011b7b50
	static bool32_t ChallengeFrameGold7Get(CallbackData& data);
	// BW1W120 00783970 BW1M119 011b7ad0
	static bool32_t ChallengeFrameGold8Get(CallbackData& data);
	// BW1W120 00783990 BW1M119 011b7a50
	static bool32_t ChallengeFrameGold9Get(CallbackData& data);
	// BW1W120 007839b0 BW1M119 011b79d0
	static bool32_t ChallengeFrameGold10Get(CallbackData& data);
	// BW1W120 007839d0 BW1M119 011b7950
	static bool32_t ChallengeFrameGold11Get(CallbackData& data);
	// BW1W120 007839f0 BW1M119 011b78d0
	static bool32_t ChallengeFrameGold12Get(CallbackData& data);
	// BW1W120 00783a10 BW1M119 011b7850
	static bool32_t ChallengeFrameGold13Get(CallbackData& data);
	// BW1W120 00783a30 BW1M119 011b77d0
	static bool32_t ChallengeFrameGold14Get(CallbackData& data);
	// BW1W120 00783a50 BW1M119 011b7750
	static bool32_t ChallengeFrameGold15Get(CallbackData& data);
	// BW1W120 00783a70 BW1M119 011b76d0
	static bool32_t ChallengeFrameGold16Get(CallbackData& data);
	// BW1W120 00783a90 BW1M119 011b7650
	static bool32_t ChallengeFrameGold17Get(CallbackData& data);
	// BW1W120 00783ab0 BW1M119 011b75d0
	static bool32_t ChallengeFrameGold18Get(CallbackData& data);
	// BW1W120 00783ad0 BW1M119 011b7550
	static bool32_t ChallengeFrameGold19Get(CallbackData& data);
	// BW1W120 00783af0 BW1M119 011b74d0
	static bool32_t ChallengeFrameGold20Get(CallbackData& data);
	// BW1W120 00783b10 BW1M119 011b7450
	static bool32_t ChallengeFrameGold21Get(CallbackData& data);
	// BW1W120 00783b30 BW1M119 011b73d0
	static bool32_t ChallengePictureButton1Set(CallbackData& data);
	// BW1W120 00783b50 BW1M119 011b7350
	static bool32_t ChallengePictureButton2Set(CallbackData& data);
	// BW1W120 00783b70 BW1M119 011b72d0
	static bool32_t ChallengePictureButton3Set(CallbackData& data);
	// BW1W120 00783b90 BW1M119 011b7250
	static bool32_t ChallengePictureButton4Set(CallbackData& data);
	// BW1W120 00783bb0 BW1M119 011b71d0
	static bool32_t ChallengePictureButton5Set(CallbackData& data);
	// BW1W120 00783bd0 BW1M119 011b7150
	static bool32_t ChallengePictureButton6Set(CallbackData& data);
	// BW1W120 00783bf0 BW1M119 011b70d0
	static bool32_t ChallengePictureButton7Set(CallbackData& data);
	// BW1W120 00783c10 BW1M119 011b7050
	static bool32_t ChallengePictureButton8Set(CallbackData& data);
	// BW1W120 00783c30 BW1M119 011b6fd0
	static bool32_t ChallengePictureButton9Set(CallbackData& data);
	// BW1W120 00783c50 BW1M119 011b6f50
	static bool32_t ChallengePictureButton10Set(CallbackData& data);
	// BW1W120 00783c70 BW1M119 011b6ed0
	static bool32_t ChallengePictureButton11Set(CallbackData& data);
	// BW1W120 00783c90 BW1M119 011b6e50
	static bool32_t ChallengePictureButton12Set(CallbackData& data);
	// BW1W120 00783cb0 BW1M119 011b6dd0
	static bool32_t ChallengePictureButton13Set(CallbackData& data);
	// BW1W120 00783cd0 BW1M119 011b6d50
	static bool32_t ChallengePictureButton14Set(CallbackData& data);
	// BW1W120 00783cf0 BW1M119 011b6cd0
	static bool32_t ChallengePictureButton15Set(CallbackData& data);
	// BW1W120 00783d10 BW1M119 011b6c50
	static bool32_t ChallengePictureButton16Set(CallbackData& data);
	// BW1W120 00783d30 BW1M119 011b6bd0
	static bool32_t ChallengePictureButton17Set(CallbackData& data);
	// BW1W120 00783d50 BW1M119 011b6b50
	static bool32_t ChallengePictureButton18Set(CallbackData& data);
	// BW1W120 00783d70 BW1M119 011b6ad0
	static bool32_t ChallengePictureButton19Set(CallbackData& data);
	// BW1W120 00783d90 BW1M119 011b6a50
	static bool32_t ChallengePictureButton20Set(CallbackData& data);
	// BW1W120 00783db0 BW1M119 011b69d0
	static bool32_t ChallengePictureButton21Set(CallbackData& data);
	// BW1W120 00783dd0 BW1M119 011b6950
	static bool32_t ChallengePictureButton1Get(CallbackData& data);
	// BW1W120 00783df0 BW1M119 011b68d0
	static bool32_t ChallengePictureButton2Get(CallbackData& data);
	// BW1W120 00783e10 BW1M119 011b6850
	static bool32_t ChallengePictureButton3Get(CallbackData& data);
	// BW1W120 00783e30 BW1M119 011b67d0
	static bool32_t ChallengePictureButton4Get(CallbackData& data);
	// BW1W120 00783e50 BW1M119 011b6750
	static bool32_t ChallengePictureButton5Get(CallbackData& data);
	// BW1W120 00783e70 BW1M119 011b66d0
	static bool32_t ChallengePictureButton6Get(CallbackData& data);
	// BW1W120 00783e90 BW1M119 011b6650
	static bool32_t ChallengePictureButton7Get(CallbackData& data);
	// BW1W120 00783eb0 BW1M119 011b65d0
	static bool32_t ChallengePictureButton8Get(CallbackData& data);
	// BW1W120 00783ed0 BW1M119 011b6550
	static bool32_t ChallengePictureButton9Get(CallbackData& data);
	// BW1W120 00783ef0 BW1M119 011b64d0
	static bool32_t ChallengePictureButton10Get(CallbackData& data);
	// BW1W120 00783f10 BW1M119 011b6450
	static bool32_t ChallengePictureButton11Get(CallbackData& data);
	// BW1W120 00783f30 BW1M119 011b63d0
	static bool32_t ChallengePictureButton12Get(CallbackData& data);
	// BW1W120 00783f50 BW1M119 011b6350
	static bool32_t ChallengePictureButton13Get(CallbackData& data);
	// BW1W120 00783f70 BW1M119 011b62d0
	static bool32_t ChallengePictureButton14Get(CallbackData& data);
	// BW1W120 00783f90 BW1M119 011b6250
	static bool32_t ChallengePictureButton15Get(CallbackData& data);
	// BW1W120 00783fb0 BW1M119 011b61d0
	static bool32_t ChallengePictureButton16Get(CallbackData& data);
	// BW1W120 00783fd0 BW1M119 011b6150
	static bool32_t ChallengePictureButton17Get(CallbackData& data);
	// BW1W120 00783ff0 BW1M119 011b60d0
	static bool32_t ChallengePictureButton18Get(CallbackData& data);
	// BW1W120 00784010 BW1M119 011b6050
	static bool32_t ChallengePictureButton19Get(CallbackData& data);
	// BW1W120 00784030 BW1M119 011b5fd0
	static bool32_t ChallengePictureButton20Get(CallbackData& data);
	// BW1W120 00784050 BW1M119 011b5f50
	static bool32_t ChallengePictureButton21Get(CallbackData& data);

	// BW1W120 00784390 BW1M119 011b58e0
	static bool32_t ChallengeScrollSet(CallbackData& data);

	// BW1W120 00784570 BW1M119 inlined
	static LH3DMaterial* FindPictureAndUV(unsigned long index, float& u0, float& v0, float& u1, float& v1);
	// BW1W120 00784640 BW1M119 011b5690
	static void MakeHiResPicture(unsigned long index);
	// BW1W120 00784690 BW1M119 011b55c0
	static void FindScreenShot(unsigned long index);

	// BW1W120 00784100 BW1M119 011b5c00
	static void MakeScrollText(bool32_t use_scroll_sub_mesh);
	// BW1W120 00784210 BW1M119 011b59a0
	static bool32_t ChallengeScrollGet(CallbackData& data);

	// BW1W120 00c25168 BW1M119 01750d30
	static bool32_t (*ControlSetCallbacks[CHALLENGE_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c25310 BW1M119 01750ed8
	static bool32_t (*ControlGetCallbacks[CHALLENGE_ROOM_CONTROL_COUNT])(CallbackData& data);
	// BW1W120 00c254b8 BW1M119 01751080
	static ControlDescriptionData Controls[CHALLENGE_ROOM_CONTROL_COUNT];

	// Override methods

	// BW1W120 00784b60 BW1M119 011b4d20
	virtual bool32_t IsAvailable();
	// BW1W120 00781d30 BW1M119 011bc720
	virtual void Draw();
	// BW1W120 007821d0 BW1M119 011bc580
	virtual bool32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
	// BW1W120 00781b80 BW1M119 011bcec0
	virtual void CloseEngine();
	// BW1W120 00781bc0 BW1M119 011bcd60
	virtual void InitEngine();
	// BW1W120 00781d20 BW1M119 011bcc70
	virtual void PreDraw();
	// BW1W120 00782170 BW1M119 011bc680
	virtual void Update();
	// BW1W120 00781cc0 BW1M119 011bccc0
	virtual void PreToolTipProcess();
	// BW1W120 00784f00 BW1M119 011b41a0
	virtual void OnEnterRoom();

	// Constructors

	// BW1W120 00781a60 BW1M119 011bcf60
	ChallengeRoom();

	// Virtual methods

	// BW1W120 007821b0 BW1M119 011bc600
	virtual bool32_t UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message);

	// Non-virtual methods

	// BW1W120 00784990 BW1M119 011b5130
	unsigned long GetNumberOfChallenges();
	// BW1W120 007849a0 BW1M119 011b5080
	unsigned long GetNumberOfCompletedChallenges();
	// BW1W120 007849d0 BW1M119 null
	LHPoint GetChallengePosition(unsigned long index);
	// BW1W120 00784c10 BW1M119 011b4b90
	bool32_t StartScript(unsigned long challenge_id);
	// BW1W120 00784d10 BW1M119 011b4810
	void ChallengeLoad(GameOSFile& file);
	// BW1W120 00784780 BW1M119 011b5180
	void UpdateChallenge(SnapShotData& data, unsigned long count, void** values, VMType* types, int take_picture);
	// BW1W120 00784c70 BW1M119 011b4a70
	void ChallengeSave(GameOSFile& file);
};

#endif /* BW1_DECOMP_CHALLENGE_ROOM_INCLUDED_H */
