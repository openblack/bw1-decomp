#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#include "EditorAnim.h"

#include "ColourConstants.h" /* For White */

#ifndef VERSION_BW1W100
#include <windows.h> /* For LHSystem.h */

#include <Lionhead/LH3DLib/development/LH3DAnim.h>        /* For LH3DAnim::FinishTransform */
#include <Lionhead/LH3DLib/development/LH3DMenu.h>        /* For error_message */
#include <Lionhead/LH3DLib/development/LH3DMath.h>        /* For PI_F, HALF_PI_F */
#include <Lionhead/LH3DLib/development/LH3DTech.h>        /* For LH3DTech::TransformProjectFlagClipping */
#include <Lionhead/LH3DLib/development/LH3DVertex.h>      /* For struct Vertex3D */
#include <Lionhead/LH3DLib/development/LH3DVideo.h>       /* For lcyan, lyellow */
#include <Lionhead/LH3DLib/development/LHMatrix.h>        /* For struct LHMatrix */
#include <Lionhead/LH3DLib/development/LHMatrixHelpers.h> /* For SetRotationZ */
#include <Lionhead/LHFile/ver3.0/LHFile.h>                /* For LHFile */
#include <Lionhead/LHLib/ver5.0/LHKey.h>                  /* For LH_MOD_CTRL */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>               /* For LHSys */

#include "Camera.h"
#include "ControlHand.h"
#include "Creature3D.h"
#include "Game.h"
#include "GameInfo.h"
#include "Player.h"

AnimEdit* AnimEdit::Create(Prss* parent, Morphable* creature, long anim_index)
{
	AnimEdit* edit = NEW(110) AnimEdit(creature, anim_index);
	edit->Parent = parent;
	edit->Sub = NULL;
	edit->Active = true;
	setfocus(edit);
	return edit;
}

Prss* AnimEdit::ProcessTurn()
{
	if (!Active)
	{
		Creature->SetCycleAnim(AnimIndex);
		delete this;
		return NULL;
	}
	FrameTime += GGameInfo::Info.MillisecondsPerGameTurn;
	FrameCount++;
	if (FrameCount == ANIM_EDIT_FRAME_RATE_SAMPLES)
	{
		FrameRate = ANIM_EDIT_FRAME_RATE_SAMPLES * 1000.0f / FrameTime;
		FrameCount = 0;
		FrameTime = 0;
	}
	long time;
	if (Anim->Cyclic)
	{
		time = KeyIndex * Anim->Duration;
		time /= Anim->FrameCount;
	}
	else
	{
		time = KeyIndex * Anim->Duration;
		time /= Anim->FrameCount - 1;
	}
	Creature->CycleTime[0] = time;
	ProcessSubProcess();
	if (DragAxis != ANIM_EDIT_DRAG_AXIS_NONE)
	{
		uint8_t buttons = LHSystem::GetMouse().Buttons;
		if (buttons & LH_MOUSE_BUTTON_RIGHT_DOWN)
		{
			PopUndo();
			DragAxis = ANIM_EDIT_DRAG_AXIS_NONE;
		}
		else if (buttons & LH_MOUSE_BUTTON_LEFT_DOWN)
		{
			LHCoord mouse = LHSystem::GetMouse().Pos();
			int     moved = mouse.x - PrevMouse.x;
			if (moved != 0)
			{
				float delta = (float)moved;
				Creature->AnimSets[Creature->CurrentMesh].loaded[AnimIndex] = LH3D_ANIM_LOAD_STATE_LOADED;
				for (int i = 0; i < Creature->NumBoneMatrices; i++)
				{
					if (BoneSelected[i])
					{
						bool mirrored = false;
						if (Creature->BaseMatrices[i].GetPos().x > 0.0f)
							mirrored = true;
						if (Mode == ANIM_EDIT_MODE_ANGLE)
						{
							LHPoint* angles = &UndoStack[0]->frames[KeyIndex]->Angles[FindBone(i, Mode)];
							LHMatrix base;
							base.SetMatrixOnly(Creature->BaseMatrices[i]);
							LHMatrix rotation;
							rotation.SetYXZMatrixOnly(angles->y, angles->x, angles->z);
							base.PostMultiplyMatrixOnly(rotation);
							switch (DragAxis)
							{
							case ANIM_EDIT_DRAG_AXIS_X:
								if (mirrored)
									delta = -delta;
								rotation.SetRotationX(delta * ANIM_EDIT_DRAG_ANGLE_SCALE);
								if (mirrored)
									delta = -delta;
								break;
							case ANIM_EDIT_DRAG_AXIS_Y:
								if (mirrored)
									delta = -delta;
								rotation.SetRotationY(delta * ANIM_EDIT_DRAG_ANGLE_SCALE);
								if (mirrored)
									delta = -delta;
								break;
							case ANIM_EDIT_DRAG_AXIS_Z:
								SetRotationZ(rotation, delta * ANIM_EDIT_DRAG_ANGLE_SCALE);
								break;
							}
							rotation.PostMultiply(base);
							rotation.PreMultiply(Creature->InverseBaseMatrices[i]);
							angles = &Anim->frames[KeyIndex]->Angles[FindBone(i, Mode)];
							rotation.GetYXZ(&angles->y, &angles->x, &angles->z);
						}
						else
						{
							LHPoint* original = &UndoStack[0]->frames[KeyIndex]->Positions[FindBone(i, Mode)];
							float    distance = Creature->MeshSize;
							distance *= delta / ANIM_EDIT_DRAG_PIXELS;
							LHPoint offset;
							switch (DragAxis)
							{
							case ANIM_EDIT_DRAG_AXIS_X:
								offset.Set(distance, 0.0f, 0.0f);
								break;
							case ANIM_EDIT_DRAG_AXIS_Y:
								offset.Set(0.0f, distance, 0.0f);
								break;
							case ANIM_EDIT_DRAG_AXIS_Z:
								offset.Set(0.0f, 0.0f, mirrored ? -distance : distance);
								break;
							}
							LHPoint* position = &Anim->frames[KeyIndex]->Positions[FindBone(i, Mode)];
							position->Set(*original);
							*position += offset;
						}
					}
				}
			}
		}
		else
			DragAxis = ANIM_EDIT_DRAG_AXIS_NONE;
	}
	return this;
}

void AnimEdit::Display()
{
	LHMatrix*     matrices = Creature->GetMatrixBuffer();
	LH3DCreature* creature = dynamic_cast<LH3DCreature*>(Creature);
	int           selected = 0;
	DisplaySubProcess();
	if (Sub != NULL)
		return;
	LH3DTech::g_current_matrix = &LH3DTech::g_world_to_clipping;
	LHPoint pos = Creature->GetPos();
	if (creature == NULL)
		pos.y += CHand::GetStandardSize();
	Vertex3D      projected;
	unsigned long clip;
	LH3DTech::TransformProjectFlagClipping(&projected, &clip, &pos, 1);
	if (clip == 0)
		BMan_Pnt(this, (int)projected.x, (int)projected.y, 0, 0, false, &lcyan, ANIM_EDIT_BUTTON_LABEL);
	for (int bone = 0; bone < Creature->NumBoneMatrices; bone++)
	{
		selected += BoneSelected[bone];
		if (FindBone(bone, Mode) != -1)
		{
			if (BoneSelected[bone] && DrawAxes)
			{
				LHPoint origin;
				LHPoint axis;
				LHPoint end;
				origin.Set(matrices[bone].GetPos().x, matrices[bone].GetPos().y, matrices[bone].GetPos().z);
				axis.Set(matrices[bone].GetVectorX().x, matrices[bone].GetVectorX().y, matrices[bone].GetVectorX().z);
				axis.SetSize(ANIM_EDIT_AXIS_LENGTH);
				end = origin + axis;
				LH3DTech::TransformProjectFlagClipping(&projected, &clip, &end, 1);
				BMan_SetX((int)projected.x);
				BMan_SetY((int)projected.y);
				BMan_Btn(this, ANIM_EDIT_AXIS_LABEL_WIDTH, 0, false, &grey, "x", ANIM_EDIT_BUTTON_LABEL);
				axis.Set(matrices[bone].GetVectorY().x, matrices[bone].GetVectorY().y, matrices[bone].GetVectorY().z);
				axis.SetSize(ANIM_EDIT_AXIS_LENGTH);
				end = origin + axis;
				LH3DTech::TransformProjectFlagClipping(&projected, &clip, &end, 1);
				BMan_SetX((int)projected.x);
				BMan_SetY((int)projected.y);
				BMan_Btn(this, ANIM_EDIT_AXIS_LABEL_WIDTH, 0, false, &grey, "y", ANIM_EDIT_BUTTON_LABEL);
				axis.Set(matrices[bone].GetVectorZ().x, matrices[bone].GetVectorZ().y, matrices[bone].GetVectorZ().z);
				axis.SetSize(ANIM_EDIT_AXIS_LENGTH);
				end = origin + axis;
				LH3DTech::TransformProjectFlagClipping(&projected, &clip, &end, 1);
				BMan_SetX((int)projected.x);
				BMan_SetY((int)projected.y);
				BMan_Btn(this, ANIM_EDIT_AXIS_LABEL_WIDTH, 0, false, &grey, "z", ANIM_EDIT_BUTTON_LABEL);
			}
			LHPoint center(matrices[bone].GetPos().x, matrices[bone].GetPos().y, matrices[bone].GetPos().z);
			LH3DTech::TransformProjectFlagClipping(&projected, &clip, &center, 1);
			if (clip == 0)
				BMan_Pnt(this, (int)projected.x, (int)projected.y, bone, 0, BoneSelected[bone], &lyellow,
				         ANIM_EDIT_BUTTON_BONE);
		}
	}
	BMan_Home();
	BMan_Btn(this, ANIM_EDIT_BUTTON_WIDTH, 0, false, &lgreen, "anim editor", ANIM_EDIT_BUTTON_LABEL);
	BMan_Line();
	BMan_IntTxt10(this, ANIM_EDIT_BUTTON_WIDTH, 0, false, &grey, (int)(FrameRate * 10.0f), " fps",
	              ANIM_EDIT_BUTTON_LABEL);
	BMan_Line();
	BMan_Btn(this, ANIM_EDIT_BUTTON_WIDTH, ANIM_EDIT_COMMAND_DRAW_AXES, DrawAxes, &grey, "draw axes",
	         ANIM_EDIT_BUTTON_COMMAND);
	BMan_Line();
	if (creature != NULL)
	{
		BMan_Btn(this, ANIM_EDIT_BUTTON_WIDTH, ANIM_EDIT_COMMAND_DRAW_BOX,
		         creature->DrawMode == LH3D_CREATURE_DRAW_MODE_BOX, &grey, "boite", ANIM_EDIT_BUTTON_COMMAND);
		BMan_Line();
		BMan_Btn(this, ANIM_EDIT_BUTTON_WIDTH, ANIM_EDIT_COMMAND_DRAW_BONES,
		         creature->DrawMode == LH3D_CREATURE_DRAW_MODE_BONES, &grey, "bone model", ANIM_EDIT_BUTTON_COMMAND);
		BMan_Line();
		BMan_Btn(this, ANIM_EDIT_BUTTON_WIDTH, ANIM_EDIT_COMMAND_DRAW_NORMAL,
		         creature->DrawMode == LH3D_CREATURE_DRAW_MODE_NORMAL, &grey, "normal draw", ANIM_EDIT_BUTTON_COMMAND);
		BMan_Line();
	}
	BMan_Btn(this, ANIM_EDIT_BUTTON_WIDTH, ANIM_EDIT_COMMAND_FLIP, false, &grey, "flip anim", ANIM_EDIT_BUTTON_COMMAND);
	BMan_Line();
	BMan_Btn(this, ANIM_EDIT_BUTTON_WIDTH, ANIM_EDIT_COMMAND_ZERO_HEIGHT, false, &grey, "zero height",
	         ANIM_EDIT_BUTTON_COMMAND);
	BMan_Line();
	if (Creature->CurrentMesh != ANIM_EDIT_NO_GENERATE_MESH)
	{
		BMan_Btn(this, ANIM_EDIT_BUTTON_WIDTH, ANIM_EDIT_COMMAND_GENERATE, false, &grey, "generate",
		         ANIM_EDIT_BUTTON_COMMAND);
		BMan_Line();
	}
	BMan_Btn(this, ANIM_EDIT_MODE_BUTTON_WIDTH, ANIM_EDIT_COMMAND_MODE_ANGLE, Mode == ANIM_EDIT_MODE_ANGLE, &grey,
	         "ang", ANIM_EDIT_BUTTON_COMMAND);
	BMan_Btn(this, ANIM_EDIT_MODE_BUTTON_WIDTH, ANIM_EDIT_COMMAND_MODE_POSITION, Mode == ANIM_EDIT_MODE_POSITION, &grey,
	         "pos", ANIM_EDIT_BUTTON_COMMAND);
	if (ShowFrameFileButtons)
	{
		BMan_Line();
		BMan_Btn(this, ANIM_EDIT_MODE_BUTTON_WIDTH, ANIM_EDIT_COMMAND_SAVE_FRAME, false, &lred, "save frame",
		         ANIM_EDIT_BUTTON_COMMAND);
		BMan_Btn(this, ANIM_EDIT_MODE_BUTTON_WIDTH, ANIM_EDIT_COMMAND_LOAD_FRAME, false, &lred, "load frame",
		         ANIM_EDIT_BUTTON_COMMAND);
	}
	if (Anim->FrameCount > 1)
	{
		BMan_Line();
		BMan_Btn(this, ANIM_EDIT_BUTTON_WIDTH, ANIM_EDIT_COMMAND_DELETE_FRAME, false, &lred, "delete frame",
		         ANIM_EDIT_BUTTON_COMMAND);
	}
	BMan_Line();
	BMan_Btn(this, ANIM_EDIT_BUTTON_WIDTH, ANIM_EDIT_COMMAND_DUPLICATE_FRAME, false, &lred, "duplicate frame",
	         ANIM_EDIT_BUTTON_COMMAND);
	if (UndoStack[0] != NULL)
	{
		BMan_Line();
		BMan_Btn(this, ANIM_EDIT_BUTTON_WIDTH, 0, false, &lred, "undo", ANIM_EDIT_BUTTON_UNDO);
	}
	BMan_Line();
	BMan_Btn(this, ANIM_EDIT_BUTTON_WIDTH, ANIM_EDIT_COMMAND_CYCLIC, Anim->Cyclic, &lred, "cyclic",
	         ANIM_EDIT_BUTTON_COMMAND);
	BMan_Line();
	BMan_Btn(this, ANIM_EDIT_BUTTON_WIDTH, ANIM_EDIT_COMMAND_CYCLIC, false, &lred, "pull into line",
	         ANIM_EDIT_BUTTON_ALIGN);
	BMan_SetUp(1);
	for (int frame = 0; frame < Anim->FrameCount; frame++)
		BMan_Int(this, 0, ANIM_EDIT_FRAME_BUTTON_WIDTH, frame, frame == KeyIndex, &lblue, frame,
		         ANIM_EDIT_BUTTON_FRAME);
	if (selected)
	{
		LHPoint* angles = &Anim->frames[KeyIndex]->Angles[ComponentIndex];
		BMan_SetLeftUp(ANIM_EDIT_SLIDER_WIDTH, 1);
		BMan_Slider(this, ANIM_EDIT_SLIDER_WIDTH, ANIM_EDIT_DRAG_AXIS_Z, &grey,
		            (int)((angles->z + PI_F) * ANIM_EDIT_SLIDER_SCALE), ANIM_EDIT_SLIDER_RANGE, "Zangle",
		            ANIM_EDIT_BUTTON_SLIDER);
		BMan_SetLeftUp(ANIM_EDIT_SLIDER_WIDTH, 2);
		BMan_Slider(this, ANIM_EDIT_SLIDER_WIDTH, ANIM_EDIT_DRAG_AXIS_Y, &grey,
		            (int)((angles->y + PI_F) * ANIM_EDIT_SLIDER_SCALE), ANIM_EDIT_SLIDER_RANGE, "Yangle",
		            ANIM_EDIT_BUTTON_SLIDER);
		BMan_SetLeftUp(ANIM_EDIT_SLIDER_WIDTH, 3);
		BMan_Slider(this, ANIM_EDIT_SLIDER_WIDTH, ANIM_EDIT_DRAG_AXIS_X, &grey,
		            (int)((angles->x + PI_F) * ANIM_EDIT_SLIDER_SCALE), ANIM_EDIT_SLIDER_RANGE, "Xangle",
		            ANIM_EDIT_BUTTON_SLIDER);
	}
}

void AnimEdit::PrssKey(LH_KEY key, uint16_t modifier)
{
	float   heading = PI_F - Creature->GetHeading();
	LHPoint focus = Creature->GetPos();
	focus.y += Creature->GetSize() * ANIM_EDIT_FOCUS_HEIGHT;
	switch (key)
	{
	case KB_QUOTE:
		if (modifier & LH_MOD_CTRL)
		{
			GGame::g_game->MyPlayer()->GetRenderHand()->Show(true);
			GGame::g_game->MyPlayer()->GetRenderHand()->SetEditorControl(true);
			return;
		}
		if (Mode == ANIM_EDIT_MODE_ANGLE)
		{
			for (int bone = 0; bone < Creature->NumBoneMatrices; bone++)
			{
				if (BoneSelected[bone])
				{
					for (int frame = 0; frame < Anim->FrameCount; frame++)
					{
						LHPoint* source = Anim->frames[frame]->Angles;
						LHPoint* target = source;
						for (int angle = 0; angle < Anim->AngleCount; source++, angle++)
						{
							if (Anim->AngleBones[angle] != bone)
								*target++ = *source;
						}
					}
					long* source = Anim->AngleBones;
					long* target = source;
					int   removed = 0;
					for (int angle = 0; angle < Anim->AngleCount; source++, angle++)
					{
						if (*source == bone)
							removed++;
						else
							*target++ = *source;
					}
					Anim->AngleCount -= removed;
				}
			}
		}
		else
		{
			for (int bone = 0; bone < Creature->NumBoneMatrices; bone++)
			{
				if (BoneSelected[bone])
				{
					for (int frame = 0; frame < Anim->FrameCount; frame++)
					{
						LHPoint* source = Anim->frames[frame]->Positions;
						LHPoint* target = source;
						for (int position = 0; position < Anim->PositionCount; source++, position++)
						{
							if (Anim->PositionBones[position] != bone)
								*target++ = *source;
						}
					}
					long* source = Anim->PositionBones;
					long* target = source;
					int   removed = 0;
					for (int position = 0; position < Anim->PositionCount; source++, position++)
					{
						if (*source == bone)
							removed++;
						else
							*target++ = *source;
					}
					Anim->PositionCount -= removed;
				}
			}
		}
		break;
	case KB_DOT:
		KeyIndex++;
		if (KeyIndex >= Anim->FrameCount)
			KeyIndex = 0;
		break;
	case KB_E: {
		PushUndo();
		CFrame* stand = Creature->GetAnim(0, 0)->frames[0];
		CAnim*  reset = NEW(603) CAnim(stand, Anim);
		Creature->AnimSets[Creature->CurrentMesh].anims[AnimIndex] = reset;
		delete Anim;
		ShowFrameFileButtons = true;
		Anim = Creature->GetAnim(AnimIndex, 0);
		break;
	}
	case KB_COMMA:
		KeyIndex--;
		if (KeyIndex < 0)
			KeyIndex = Anim->FrameCount - 1;
		break;
	case KB_F:
		GGame::g_game->GetCamera()->SetFocus(focus, 0.0f);
		GGame::g_game->GetCamera()->SetHeadingAndPitch(heading, 0.0f);
		break;
	case KB_B:
		GGame::g_game->GetCamera()->SetFocus(focus, 0.0f);
		GGame::g_game->GetCamera()->SetHeadingAndPitch(heading + PI_F, 0.0f);
		break;
	case KB_R:
		GGame::g_game->GetCamera()->SetFocus(focus, 0.0f);
		GGame::g_game->GetCamera()->SetHeadingAndPitch(heading + HALF_PI_F, 0.0f);
		break;
	case KB_L:
		GGame::g_game->GetCamera()->SetFocus(focus, 0.0f);
		GGame::g_game->GetCamera()->SetHeadingAndPitch(heading - HALF_PI_F, 0.0f);
		break;
	case KB_T:
		GGame::g_game->GetCamera()->SetFocus(focus, 0.0f);
		GGame::g_game->GetCamera()->SetHeadingAndPitch(heading, ANIM_EDIT_CAMERA_TOP_PITCH);
		break;
	case KB_Q:
		Terminate();
		break;
	default:
		GGame::g_game->ProcessKey(key, modifier);
		break;
	}
}

void AnimEdit::ClickFunction(int id, int button, int data)
{
	switch (id)
	{
	case ANIM_EDIT_BUTTON_COMMAND:
		ExecuteCommand(button, data);
		break;
	case ANIM_EDIT_BUTTON_SLIDER:
		if (button == LH_MOUSE_BUTTON_LEFT_DOWN)
		{
			DragAxis = data;
			PushUndo();
			PrevMouse = LHSystem::GetMouse().Pos();
		}
		break;
	case ANIM_EDIT_BUTTON_BONE:
		BoneSelected[data] ^= 1;
		if (BoneSelected[data])
			ComponentIndex = FindBone(data, Mode);
		break;
	case ANIM_EDIT_BUTTON_UNDO:
		PopUndo();
		break;
	case ANIM_EDIT_BUTTON_FRAME:
		KeyIndex = data;
		break;
	case ANIM_EDIT_BUTTON_ALIGN:
		AlignToStand();
		break;
	}
}

void AnimEdit::PushUndo()
{
	if (UndoStack[ANIM_EDIT_UNDO_DEPTH - 1] != NULL)
		delete UndoStack[ANIM_EDIT_UNDO_DEPTH - 1];
	for (int i = ANIM_EDIT_UNDO_DEPTH - 1; i > 0; i--)
		UndoStack[i] = UndoStack[i - 1];
	UndoStack[0] = NEW(445) CAnim(Anim);
}

void AnimEdit::PopUndo()
{
	if (UndoStack[0] != NULL)
	{
		delete Anim;
		Anim = NEW(453) CAnim(UndoStack[0]);
		Creature->AnimSets[Creature->CurrentMesh].anims[AnimIndex] = Anim;
		for (int i = 0; i < ANIM_EDIT_UNDO_DEPTH - 1; i++)
			UndoStack[i] = UndoStack[i + 1];
		UndoStack[ANIM_EDIT_UNDO_DEPTH - 1] = NULL;
	}
	else
		error_message(this, "Undo buffer is empty");
}

void AnimEdit::ClearUndo()
{
	for (int i = 0; i < ANIM_EDIT_UNDO_DEPTH; i++)
	{
		delete UndoStack[i];
		UndoStack[i] = NULL;
	}
}

int AnimEdit::FindBone(int bone, int mode)
{
	int found = -1;
	if (mode == ANIM_EDIT_MODE_ANGLE)
	{
		for (int i = 0; i < Anim->AngleCount; i++)
		{
			if (Anim->AngleBones[i] == bone)
				found = i;
		}
	}
	else
	{
		for (int i = 0; i < Anim->PositionCount; i++)
		{
			if (Anim->PositionBones[i] == bone)
				found = i;
		}
	}
	return found;
}

void AnimEdit::Generate()
{
	ClearUndo();
	Creature->AnimSets[Creature->CurrentMesh].loaded[AnimIndex] = LH3D_ANIM_LOAD_STATE_NONE;
	Creature->ResetAnimSets();
	Anim = Creature->GetAnim(AnimIndex, 0);
}

void AnimEdit::AlignToStand()
{
	if (AnimIndex == 0)
		return;
	int    mesh = Creature->CurrentMesh;
	CAnim* stand = Creature->GetSetAnim(0, mesh, 0);
	if (stand == NULL)
		return;
	LHPoint standPos = stand->frames[0]->Positions[0];
	LHPoint animPos = Anim->frames[0]->Positions[0];
	LHPoint delta = standPos - animPos;
	for (int i = 0; i < Anim->FrameCount; i++)
		Anim->frames[i]->Positions[0] += delta;
}

void AnimEdit::MirrorAnim()
{
	LH3DCreature* creature = dynamic_cast<LH3DCreature*>(Creature);
	if (creature == NULL)
		return;
	PushUndo();
	CAnim**   anims = Creature->AnimSets[creature->CurrentMesh].anims;
	RemapInfo remap;
	remap.NumOldBones = remap.NumBones = creature->NumBoneMatrices;
	remap.Remap = (long*)LH3DMem::Alloc(remap.NumBones * sizeof(long));
	for (int i = 0; i < creature->NumBoneMatrices; i++)
		remap.Remap[i] = creature->GetMirrorBone(i);
	CAnim* mirrored = NEW(917) CAnim(Anim, &remap, anims[0]->frames[0], NULL, 1.0f);
	delete Anim;
	anims[AnimIndex] = mirrored;
	Anim = mirrored;
	LH3DMem::Free(remap.Remap);
}

void AnimEdit::GroundAdjust()
{
	bool32_t  found = false;
	float     lowest;
	LHMatrix* buffer = (LHMatrix*)LH3DMem::Alloc(Creature->NumBoneMatrices * sizeof(LHMatrix));
	LHMatrix  matrix;
	matrix.SetIdentity();
	Anim->FillBuffer(buffer, Creature->GetMesh(), Creature->BaseMatrices, Creature->InverseBaseMatrices,
	                 Creature->CycleTime[0], Creature->frame, NULL, true);
	LH3DAnim::FinishTransform(buffer, Creature->GetMesh(), matrix);
	for (int i = 2; i < Creature->NumBoneMatrices; i++)
	{
		float height = buffer[i].GetPos().y;
		if (found)
		{
			if (lowest >= height)
				lowest = height;
		}
		else
		{
			lowest = height;
			found = true;
		}
	}
	int position = FindBone(0, ANIM_EDIT_MODE_POSITION);
	if (position != -1)
		Anim->frames[KeyIndex]->Positions[position].y -= lowest;
	LH3DMem::Free(buffer);
	Creature->AnimSets[Creature->CurrentMesh].loaded[AnimIndex] = LH3D_ANIM_LOAD_STATE_LOADED;
}

void AnimEdit::ExecuteCommand(int button, int command)
{
	LH3DCreature* creature = dynamic_cast<LH3DCreature*>(Creature);
	switch (command)
	{
	case ANIM_EDIT_COMMAND_DRAW_AXES:
		DrawAxes ^= 1;
		break;
	case ANIM_EDIT_COMMAND_DELETE_FRAME: {
		for (int set = 0; set < MORPHABLE_ANIM_SET_COUNT; set++)
		{
			CAnim* old = Creature->AnimSets[set].anims[AnimIndex];
			if (old != NULL)
			{
				Creature->AnimSets[set].anims[AnimIndex] = NEW(734) CAnim(old, KeyIndex, false);
				delete old;
			}
		}
		Anim = Creature->GetAnim(AnimIndex, 0);
		KeyIndex = min(Anim->FrameCount - 1, KeyIndex);
		break;
	}
	case ANIM_EDIT_COMMAND_DRAW_BOX:
		creature->DrawMode = LH3D_CREATURE_DRAW_MODE_BOX;
		break;
	case ANIM_EDIT_COMMAND_DRAW_NORMAL:
		creature->DrawMode = LH3D_CREATURE_DRAW_MODE_NORMAL;
		break;
	case ANIM_EDIT_COMMAND_MODE_ANGLE:
		Mode = ANIM_EDIT_MODE_ANGLE;
		break;
	case ANIM_EDIT_COMMAND_MODE_POSITION:
		Mode = ANIM_EDIT_MODE_POSITION;
		break;
	case ANIM_EDIT_COMMAND_DUPLICATE_FRAME: {
		for (int set = 0; set < MORPHABLE_ANIM_SET_COUNT; set++)
		{
			CAnim* old = Creature->AnimSets[set].anims[AnimIndex];
			if (old != NULL)
			{
				Creature->AnimSets[set].anims[AnimIndex] = NEW(762) CAnim(old, KeyIndex, true);
				delete old;
			}
		}
		Anim = Creature->GetAnim(AnimIndex, 0);
		KeyIndex++;
		break;
	}
	case ANIM_EDIT_COMMAND_ZERO_HEIGHT:
		GroundAdjust();
		break;
	case ANIM_EDIT_COMMAND_DRAW_BONES:
		creature->DrawMode = LH3D_CREATURE_DRAW_MODE_BONES;
		break;
	case ANIM_EDIT_COMMAND_GENERATE:
		Generate();
		break;
	case ANIM_EDIT_COMMAND_FLIP:
		MirrorAnim();
		break;
	case ANIM_EDIT_COMMAND_CYCLIC:
		Anim->Cyclic ^= 1;
		break;
	case ANIM_EDIT_COMMAND_SAVE_FRAME: {
		LHFile file;
		file.SetName(ANIM_EDIT_FRAME_FILE_PATH);
		if (file.Open(LH_FILE_NEW))
		{
			error_message(this, "Can't open frame.frm");
			return;
		}
		if (file.OpenSegment("Frame"))
		{
			error_message(this, "Can't open segment 'Frame'");
		}
		else
		{
			long numBones = creature->NumBoneMatrices;
			file.WriteLong(numBones);
			Anim->frames[KeyIndex]->WriteBinary(&file, numBones, numBones);
			file.CloseSegment();
		}
		file.Close();
		break;
	}
	case ANIM_EDIT_COMMAND_LOAD_FRAME: {
		PushUndo();
		LHFile file;
		file.SetName(ANIM_EDIT_FRAME_FILE_PATH);
		if (file.Open(LH_FILE_READ_ONLY))
		{
			error_message(this, "Can't open frame.frm");
			return;
		}
		if (file.OpenSegment("Frame"))
		{
			error_message(this, "Can't open segment 'Frame'");
			file.Close();
			return;
		}
		long numBones = creature->NumBoneMatrices;
		if (file.ReadLong() != numBones)
		{
			error_message(this, "file number of bones differs from creature's number of bones");
			file.CloseSegment();
			file.Close();
			return;
		}
		Anim->frames[KeyIndex]->ReadBinary(&file, numBones, numBones);
		file.CloseSegment();
		file.Close();
		Creature->AnimSets[Creature->CurrentMesh].loaded[AnimIndex] = LH3D_ANIM_LOAD_STATE_LOADED;
		break;
	}
	}
}
#endif
