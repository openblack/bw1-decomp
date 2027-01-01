#include "SubOptionEntry.h"

#include <stdio.h>
#include <string.h>
#include <windows.h> /* For HINSTANCE in LHSystem.h */

#include <Lionhead/LH3DLib/development/SubMeshDrawData.h>
#include <Lionhead/LHLib/ver5.0/LHKey.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

#include "Game.h"
#include "Interface.h"
#include "TempleRoom.h"

SubOptionEntry::SubOptionEntry(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh,
                               bool32_t toggle, bool32_t enabled)
{
	SubMesh = sub_mesh;
	Toggle = toggle;
	Enabled = enabled;
	GetCallback = get_callback;
	SetCallback = set_callback;
}

SubOptionEntry::~SubOptionEntry() {}

void SubOptionEntry::GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted)
{
	if (highlighted)
	{
		uint8_t red = (uint8_t)((SUB_OPTION_ENTRY_HIGHLIGHT_RED_SCALE * TempleRoom::HighlightTime) /
		                        TEMPLE_ROOM_HIGHLIGHT_DURATION);
		uint8_t blue = (uint8_t)((SUB_OPTION_ENTRY_HIGHLIGHT_BLUE_SCALE * TempleRoom::HighlightTime) /
		                         TEMPLE_ROOM_HIGHLIGHT_DURATION);
		draw_data.Specular = LH3DColor(red, red, blue).GetColor();
	}
	else
	{
		draw_data.Specular = LH3DColor(0, 0, 0).GetColor();
	}
	draw_data.Material = NULL;
	draw_data.SubMeshIndex = SubMesh;
}

SubOptionEntryButton::SubOptionEntryButton(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, false, true)
{
	Pressed = false;
}

SubOptionEntryButton::~SubOptionEntryButton() {}

void SubOptionEntryButton::GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted)
{
	CallbackData data;
	data.Highlighted = highlighted;
	SubOptionEntry::GetSubMeshData(draw_data, selected, highlighted);
	draw_data.SubMeshIndex = SubMesh;
	draw_data.Color = LH3DColor(0xff, 0xff, 0xff).GetColor();
	if (Pressed)
	{
		draw_data.Matrix.Translation(LHPoint(0.0f, 0.0f, SUB_OPTION_ENTRY_PRESSED_DEPTH));
	}
	else
	{
		draw_data.Matrix.SetIdentity();
	}
	draw_data.field_0x54 = LH3DColor(0, 0, 0);
	draw_data.field_0x58 = 0;
	draw_data.field_0x5c = 0;
	draw_data.Material = NULL;
	GetCallback(data);
	draw_data.Type = (SUB_MESH_DRAW_TYPE)data.Visible;
}

void SubOptionEntryButton::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit)
{
	CallbackData data;
	switch (message)
	{
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
		if (!Pressed)
		{
			if (GGame::g_game->MyInterface() != NULL)
			{
				GGame::g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS);
			}
		}
		Pressed = true;
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		Pressed = false;
		if (hit)
		{
			SetCallback(data);
		}
		break;
	}
}

bool32_t SubOptionEntryButton::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return false;
}

SubOptionEntryCheckBoxUnChecked::SubOptionEntryCheckBoxUnChecked(OptionCallback set_callback,
                                                                 OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, true, true)
{
	Pressed = false;
}

SubOptionEntryCheckBoxUnChecked::~SubOptionEntryCheckBoxUnChecked() {}

void SubOptionEntryCheckBoxUnChecked::GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected,
                                                     bool32_t highlighted)
{
	CallbackData data;
	data.Highlighted = highlighted;
	SubOptionEntry::GetSubMeshData(draw_data, selected, highlighted);
	draw_data.SubMeshIndex = SubMesh;
	draw_data.Color = LH3DColor(0xff, 0xff, 0xff).GetColor();
	draw_data.Matrix.SetIdentity();
	draw_data.field_0x54 = LH3DColor(0, 0, 0);
	draw_data.field_0x58 = 0;
	draw_data.field_0x5c = 0;
	draw_data.Material = NULL;
	GetCallback(data);
	draw_data.Type = (SUB_MESH_DRAW_TYPE)data.Visible;
}

void SubOptionEntryCheckBoxUnChecked::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit)
{
	CallbackData data;
	switch (message)
	{
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
		if (!Pressed)
		{
			if (GGame::g_game->MyInterface() != NULL)
			{
				GGame::g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS);
			}
		}
		Pressed = true;
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		Pressed = false;
		if (hit)
		{
			SetCallback(data);
		}
		break;
	}
}

bool32_t SubOptionEntryCheckBoxUnChecked::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return false;
}

SubOptionEntryCheckBoxChecked::SubOptionEntryCheckBoxChecked(OptionCallback set_callback, OptionCallback get_callback,
                                                             uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, true, true)
{
	Pressed = false;
}

SubOptionEntryCheckBoxChecked::~SubOptionEntryCheckBoxChecked() {}

void SubOptionEntryCheckBoxChecked::GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted)
{
	CallbackData data;
	data.Highlighted = highlighted;
	SubOptionEntry::GetSubMeshData(draw_data, selected, highlighted);
	draw_data.SubMeshIndex = SubMesh;
	draw_data.Color = LH3DColor(0xff, 0xff, 0xff).GetColor();
	draw_data.field_0x54 = LH3DColor(0, 0, 0);
	draw_data.Matrix.SetIdentity();
	draw_data.field_0x58 = 0;
	draw_data.field_0x5c = 0;
	draw_data.Material = NULL;
	GetCallback(data);
	draw_data.Type = (SUB_MESH_DRAW_TYPE)data.Visible;
}

void SubOptionEntryCheckBoxChecked::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit)
{
	CallbackData data;
	switch (message)
	{
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
		if (!Pressed)
		{
			if (GGame::g_game->MyInterface() != NULL)
			{
				GGame::g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS);
			}
		}
		Pressed = true;
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		Pressed = false;
		if (hit)
		{
			SetCallback(data);
		}
		break;
	}
}

bool32_t SubOptionEntryCheckBoxChecked::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return false;
}

SubOptionEntrySlider::SubOptionEntrySlider(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh,
                                           uint8_t thumb_sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, true, true)
{
	ThumbSubMesh = thumb_sub_mesh;
}

SubOptionEntrySlider::~SubOptionEntrySlider() {}

void SubOptionEntrySlider::GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted)
{
	SubOptionEntry::GetSubMeshData(draw_data, selected, highlighted);
}

void SubOptionEntrySlider::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit) {}

bool32_t SubOptionEntrySlider::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return false;
}

SubOptionEntryPicture::SubOptionEntryPicture(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, true, true)
{
}

SubOptionEntryPicture::~SubOptionEntryPicture() {}

void SubOptionEntryPicture::GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted)
{
	CallbackData data;
	data.Highlighted = highlighted;
	SubOptionEntry::GetSubMeshData(draw_data, selected, highlighted);
	draw_data.SubMeshIndex = SubMesh;
	draw_data.Color = LH3DColor(0xff, 0xff, 0xff).GetColor();
	draw_data.Matrix.SetIdentity();
	draw_data.field_0x54 = LH3DColor(0, 0, 0);
	draw_data.field_0x58 = 0;
	draw_data.field_0x5c = 0;
	GetCallback(data);
	draw_data.Material = data.Material;
	draw_data.RemapMinU = data.U0;
	draw_data.RemapMinV = data.V0;
	draw_data.RemapMaxU = data.U1;
	draw_data.RemapMaxV = data.V1;
	draw_data.Type = (SUB_MESH_DRAW_TYPE)data.Visible;
}

void SubOptionEntryPicture::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit)
{
	CallbackData data;
	switch (message)
	{
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		if (hit)
		{
			if (GGame::g_game->MyInterface() != NULL)
			{
				GGame::g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS);
			}
			data.SubMesh = SubMesh;
			SetCallback(data);
		}
		break;
	}
}

bool32_t SubOptionEntryPicture::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return false;
}

SubOptionEntryScroll::SubOptionEntryScroll(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, false, true)
{
	DragDelta = 0;
	Dragging = false;
}

SubOptionEntryScroll::~SubOptionEntryScroll() {}

void SubOptionEntryScroll::GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted)
{
	CallbackData data;
	data.Highlighted = highlighted;
	SubOptionEntry::GetSubMeshData(draw_data, selected, highlighted);
	draw_data.SubMeshIndex = SubMesh;
	draw_data.Color = LH3DColor(0xff, 0xff, 0xff).GetColor();
	draw_data.Matrix.SetIdentity();
	draw_data.field_0x54 = LH3DColor(0, 0, 0);
	draw_data.field_0x58 = 0;
	draw_data.field_0x5c = 0;
	data.ScrollAmount = DragDelta;
	GetCallback(data);
	draw_data.Material = data.Material;
	draw_data.RemapMinU = data.U0;
	draw_data.RemapMinV = data.V0;
	draw_data.RemapMaxU = data.U1;
	draw_data.RemapMaxV = data.V1;
	draw_data.Type = (SUB_MESH_DRAW_TYPE)data.Visible;
}

void SubOptionEntryScroll::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit)
{
	CallbackData data;
	switch (message)
	{
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
		if (!Dragging)
		{
			if (GGame::g_game->MyInterface() != NULL)
			{
				GGame::g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS);
			}
		}
		Dragging = true;
		data.SubMesh = SubMesh;
		SetCallback(data);
		LastMouseY = coord.y;
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		Dragging = false;
		DragDelta = 0;
		break;
	}
	if (Dragging == true)
	{
		DragDelta = coord.y - LastMouseY;
		LastMouseY = coord.y;
	}
}

bool32_t SubOptionEntryScroll::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return false;
}

SubOptionEntryText::SubOptionEntryText(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, false, true)
{
}

SubOptionEntryText::~SubOptionEntryText() {}

void SubOptionEntryText::GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted)
{
	CallbackData data;
	data.Highlighted = highlighted;
	SubOptionEntry::GetSubMeshData(draw_data, selected, highlighted);
	draw_data.SubMeshIndex = SubMesh;
	draw_data.Color = LH3DColor(0xff, 0xff, 0xff).GetColor();
	draw_data.Matrix.SetIdentity();
	draw_data.field_0x54 = LH3DColor(0, 0, 0);
	draw_data.field_0x58 = 0;
	draw_data.field_0x5c = 0;
	GetCallback(data);
	draw_data.Material = data.Material;
	draw_data.RemapMinU = data.U0;
	draw_data.RemapMinV = data.V0;
	draw_data.RemapMaxU = data.U1;
	draw_data.RemapMaxV = data.V1;
	draw_data.Type = (SUB_MESH_DRAW_TYPE)data.Visible;
}

void SubOptionEntryText::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit) {}

bool32_t SubOptionEntryText::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	CallbackData data;
	GetCallback(data);
	if (key == KB_BACKSPACE)
	{
		size_t length = strlen(data.Text);
		if (length != 0)
		{
			data.Text[length - 1] = '\0';
		}
	}
	else if (key != KB_RETURN)
	{
		char character;
		if (modifiers & LH_MOD_SHIFT)
		{
			character = LHSystem::GetKeyboard().LHKeyToAscii(key, true);
		}
		else
		{
			character = LHSystem::GetKeyboard().LHKeyToAscii(key, false);
		}
		sprintf(data.Text, "%s%c", data.Text, character);
	}
	SetCallback(data);
	return false;
}

SubOptionEntryListBox::SubOptionEntryListBox(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, false, true)
{
	Dragging = false;
	DragDelta = 0;
}

SubOptionEntryListBox::~SubOptionEntryListBox() {}

void SubOptionEntryListBox::GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted)
{
	CallbackData data;
	data.Highlighted = highlighted;
	SubOptionEntry::GetSubMeshData(draw_data, selected, highlighted);
	draw_data.SubMeshIndex = SubMesh;
	draw_data.Color = LH3DColor(0xff, 0xff, 0xff).GetColor();
	draw_data.Matrix.SetIdentity();
	draw_data.field_0x54 = LH3DColor(0, 0, 0);
	draw_data.field_0x58 = 0;
	draw_data.field_0x5c = 0;
	data.ScrollAmount = DragDelta;
	GetCallback(data);
	draw_data.Material = data.Material;
	draw_data.RemapMinU = data.U0;
	draw_data.RemapMinV = data.V0;
	draw_data.RemapMaxU = data.U1;
	draw_data.RemapMaxV = data.V1;
	draw_data.Type = (SUB_MESH_DRAW_TYPE)data.Visible;
}

void SubOptionEntryListBox::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit)
{
	CallbackData data;
	switch (message)
	{
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
		if (!Dragging)
		{
			if (GGame::g_game->MyInterface() != NULL)
			{
				GGame::g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS);
			}
		}
		Dragging = true;
		LastMouseY = coord.y;
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		Dragging = false;
		if (hit)
		{
			SetCallback(data);
		}
		DragDelta = 0;
		break;
	}
	if (Dragging == true)
	{
		DragDelta = coord.y - LastMouseY;
		LastMouseY = coord.y;
	}
}

bool32_t SubOptionEntryListBox::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return false;
}

SubOptionEntryFrame::SubOptionEntryFrame(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, false, true)
{
}

SubOptionEntryFrame::~SubOptionEntryFrame() {}

void SubOptionEntryFrame::GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted)
{
	CallbackData data;
	data.Highlighted = highlighted;
	SubOptionEntry::GetSubMeshData(draw_data, selected, highlighted);
	draw_data.SubMeshIndex = SubMesh;
	draw_data.Color = LH3DColor(0xff, 0xff, 0xff).GetColor();
	draw_data.Matrix.SetIdentity();
	draw_data.field_0x54 = LH3DColor(0, 0, 0);
	draw_data.field_0x58 = 0;
	draw_data.field_0x5c = 0;
	GetCallback(data);
	draw_data.Material = NULL;
	draw_data.Type = (SUB_MESH_DRAW_TYPE)data.Visible;
}

void SubOptionEntryFrame::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit) {}

bool32_t SubOptionEntryFrame::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	return false;
}
