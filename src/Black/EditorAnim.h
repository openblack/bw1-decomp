#ifndef BW1_DECOMP_EDITOR_ANIM_INCLUDED_H
#define BW1_DECOMP_EDITOR_ANIM_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint16_t */
#include <string.h> /* For memset */

#include <chlasm/LHKeyBoard.h>                    /* For enum LH_KEY */
#include <Lionhead/LH3DLib/development/CAnim.h>   /* For struct CAnim, CANIM_MAX_BONES */
#include <Lionhead/LH3DLib/development/LH3DMem.h> /* For LH3DMem */
#include <Lionhead/LH3DLib/development/LHCoord.h> /* For struct LHCoord */
#include <Lionhead/LH3DLib/development/Prss.h>    /* For struct Prss */
#include <re_common.h>                            /* For bool32_t */

#include "Morphable.h" /* For struct Morphable */

#define ANIM_EDIT_UNDO_DEPTH         40
#define ANIM_EDIT_FRAME_RATE_SAMPLES 10
#define ANIM_EDIT_FRAME_FILE_PATH    "\\creatureanim\\frame.frm"
#define ANIM_EDIT_DRAG_PIXELS        200.0f
#define ANIM_EDIT_DRAG_ANGLE_SCALE   (PI_F / ANIM_EDIT_DRAG_PIXELS)
#define ANIM_EDIT_CAMERA_TOP_PITCH   1.5393804f
#define ANIM_EDIT_AXIS_LENGTH        3.0f
#define ANIM_EDIT_BUTTON_WIDTH       10
#define ANIM_EDIT_MODE_BUTTON_WIDTH  5
#define ANIM_EDIT_AXIS_LABEL_WIDTH   1
#define ANIM_EDIT_FRAME_BUTTON_WIDTH 2
#define ANIM_EDIT_SLIDER_WIDTH       40
#define ANIM_EDIT_SLIDER_SCALE       100.0f
#define ANIM_EDIT_SLIDER_RANGE       628
#define ANIM_EDIT_FOCUS_HEIGHT       7.5f
#define ANIM_EDIT_NO_GENERATE_MESH   1

enum ANIM_EDIT_BUTTON
{
	ANIM_EDIT_BUTTON_LABEL = 0,
	ANIM_EDIT_BUTTON_COMMAND = 1,
	ANIM_EDIT_BUTTON_BONE = 2,
	ANIM_EDIT_BUTTON_FRAME = 4,
	ANIM_EDIT_BUTTON_ALIGN = 5,
	ANIM_EDIT_BUTTON_UNDO = 6,
	ANIM_EDIT_BUTTON_SLIDER = 7
};

enum ANIM_EDIT_COMMAND
{
	ANIM_EDIT_COMMAND_DRAW_AXES,
	ANIM_EDIT_COMMAND_DELETE_FRAME,
	ANIM_EDIT_COMMAND_DRAW_BOX,
	ANIM_EDIT_COMMAND_DRAW_NORMAL,
	ANIM_EDIT_COMMAND_MODE_ANGLE,
	ANIM_EDIT_COMMAND_MODE_POSITION,
	ANIM_EDIT_COMMAND_DUPLICATE_FRAME,
	ANIM_EDIT_COMMAND_ZERO_HEIGHT,
	ANIM_EDIT_COMMAND_DRAW_BONES,
	ANIM_EDIT_COMMAND_GENERATE,
	ANIM_EDIT_COMMAND_FLIP,
	ANIM_EDIT_COMMAND_CYCLIC,
	ANIM_EDIT_COMMAND_SAVE_FRAME,
	ANIM_EDIT_COMMAND_LOAD_FRAME
};

enum ANIM_EDIT_MODE
{
	ANIM_EDIT_MODE_ANGLE,
	ANIM_EDIT_MODE_POSITION
};

enum ANIM_EDIT_DRAG_AXIS
{
	ANIM_EDIT_DRAG_AXIS_NONE,
	ANIM_EDIT_DRAG_AXIS_X,
	ANIM_EDIT_DRAG_AXIS_Y,
	ANIM_EDIT_DRAG_AXIS_Z
};

class AnimEdit : public Prss
{
public:
	Morphable* Creature;
	int        DragAxis;
	LHCoord    PrevMouse;
	float      FrameRate;
	int        FrameCount;
	int        FrameTime;
	bool32_t   ShowFrameFileButtons;
	int        BoneSelected[CANIM_MAX_BONES];
	long       AnimIndex;
	int        KeyIndex;
	int        ComponentIndex;
	bool32_t   DrawAxes;
	int        Mode;
	CAnim*     UndoStack[ANIM_EDIT_UNDO_DEPTH];
	uint8_t    field_0x2e4[0x400];
	CAnim*     Anim;
	void*      Buffer;
	int        field_0x6ec;

	// Constructors

	// BW1W120 inlined BW1M119 null
	AnimEdit(Morphable* creature, long anim_index)
	{
		Creature = creature;
		DragAxis = ANIM_EDIT_DRAG_AXIS_NONE;
		FrameRate = 0.0f;
		FrameCount = 0;
		FrameTime = 0;
		AnimIndex = anim_index;
		KeyIndex = 0;
		ComponentIndex = 0;
		DrawAxes = true;
		Mode = ANIM_EDIT_MODE_ANGLE;
		Anim = Creature->GetAnim(AnimIndex, 0);
		Buffer = LH3DMem::Alloc(3 * Creature->NumBoneMatrices);
		memset(BoneSelected, 0, sizeof(BoneSelected));
		for (int i = 0; i < ANIM_EDIT_UNDO_DEPTH; i++)
			UndoStack[i] = NULL;
		field_0x6ec = 1;
		ShowFrameFileButtons = anim_index == 0;
	}

	// Destructor

	// BW1W120 inlined BW1M119 null
	~AnimEdit()
	{
		Creature->ResetAnimSets();
		Creature->SelectMesh(Creature->CurrentMesh);
		LH3DMem::Free(Buffer);
		ClearUndo();
	}

	// Override methods

	// BW1W120 0051cde0 BW1M119 null
	virtual Prss* ProcessTurn();
	// BW1W120 0051d460 BW1M119 null
	virtual void Display();
	// BW1W120 0051de20 BW1M119 null
	virtual void PrssKey(LH_KEY key, uint16_t modifier);
	// BW1W120 0051e370 BW1M119 null
	virtual void ClickFunction(int id, int button, int data);

	// Static methods

	// BW1W120 0051cd00 BW1M119 null
	static AnimEdit* Create(Prss* parent, Morphable* creature, long anim_index);

	// Non-virtual methods

	// BW1W120 0051dce0 BW1M119 null
	void PushUndo();
	// BW1W120 0051dd60 BW1M119 null
	void PopUndo();
	// BW1W120 0051e430 BW1M119 null
	void AlignToStand();
	// BW1W120 0051e500 BW1M119 null
	void ExecuteCommand(int button, int command);
	// BW1W120 0051ea10 BW1M119 null
	int FindBone(int bone, int mode);
	// BW1W120 0051ea70 BW1M119 null
	void MirrorAnim();
	// BW1W120 0051eb90 BW1M119 null
	void Generate();
	// BW1W120 0051ebf0 BW1M119 null
	void GroundAdjust();
	// BW1W120 0051ed60 BW1M119 null
	void ClearUndo();
};
static_assert(sizeof(AnimEdit) == 0x6f0, "Data type is of wrong size");

#endif /* BW1_DECOMP_EDITOR_ANIM_INCLUDED_H */
