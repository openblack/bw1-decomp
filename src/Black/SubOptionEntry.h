#ifndef BW1_DECOMP_SUB_OPTION_ENTRY_INCLUDED_H
#define BW1_DECOMP_SUB_OPTION_ENTRY_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint8_t, uint16_t */

#include <chlasm/LHKeyBoard.h>                    /* For enum LH_KEY */
#include <Lionhead/LH3DLib/development/LHCoord.h> /* For struct LHCoord */
#include <re_common.h>                            /* For bool32_t */

#include "InterfaceMessage.h" /* For enum INTERFACE_MESSAGE_TYPES */

#define SUB_OPTION_ENTRY_HIGHLIGHT_RED_SCALE  12.0f
#define SUB_OPTION_ENTRY_HIGHLIGHT_BLUE_SCALE 20.0f
#define SUB_OPTION_ENTRY_PRESSED_DEPTH        -0.3f

struct CallbackData;
struct SubMeshDrawData;

typedef bool32_t (*OptionCallback)(CallbackData&);

class SubOptionEntry
{
public:
	uint8_t        SubMesh; /* 0x4 */
	bool32_t       Toggle;
	bool32_t       Enabled;
	OptionCallback SetCallback; /* 0x10 */
	OptionCallback GetCallback;

	// BW1W120 0078da80 BW1M119 01119060
	virtual void     GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted) = 0;
	virtual void     UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit) = 0;
	virtual bool32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers) = 0;

	// BW1W120 0078da40 BW1M119 inlined
	SubOptionEntry(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh, bool32_t toggle,
	               bool32_t enabled);
	// BW1W120 0078da70 BW1M119 01119170
	~SubOptionEntry();
};

class SubOptionEntryButton : public SubOptionEntry
{
public:
	bool32_t Pressed; /* 0x18 */

	// BW1W120 0078db20 BW1M119 01118fd0
	SubOptionEntryButton(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh);
	// BW1W120 0078db50 BW1M119 inlined
	~SubOptionEntryButton();

	// BW1W120 0078db60 BW1M119 01118e50
	virtual void GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted);
	// BW1W120 0078dc40 BW1M119 01118d30
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit);
	// BW1W120 0078dcd0 BW1M119 01118ce0
	virtual bool32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};

class SubOptionEntryCheckBoxChecked : public SubOptionEntry
{
public:
	bool32_t Pressed; /* 0x18 */

	// BW1W120 0078de70 BW1M119 011188e0
	SubOptionEntryCheckBoxChecked(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh);
	// BW1W120 0078dea0 BW1M119 inlined
	~SubOptionEntryCheckBoxChecked();

	// BW1W120 0078deb0 BW1M119 011187b0
	virtual void GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted);
	// BW1W120 0078df60 BW1M119 01118690
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit);
	// BW1W120 0078dff0 BW1M119 01118630
	virtual bool32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};

class SubOptionEntryCheckBoxUnChecked : public SubOptionEntry
{
public:
	bool32_t Pressed; /* 0x18 */

	// BW1W120 0078dce0 BW1M119 01118c40
	SubOptionEntryCheckBoxUnChecked(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh);
	// BW1W120 0078dd10 BW1M119 inlined
	~SubOptionEntryCheckBoxUnChecked();

	// BW1W120 0078dd20 BW1M119 01118b00
	virtual void GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted);
	// BW1W120 0078ddd0 BW1M119 011189e0
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit);
	// BW1W120 0078de60 BW1M119 01118980
	virtual bool32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};

class SubOptionEntryFrame : public SubOptionEntry
{
public:
	// BW1W120 0078e760 BW1M119 011175f0
	SubOptionEntryFrame(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh);
	// BW1W120 0078e790 BW1M119 inlined
	~SubOptionEntryFrame();

	// BW1W120 0078e7a0 BW1M119 011174b0
	virtual void GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted);
	// BW1W120 0078e850 BW1M119 01117450
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit);
	// BW1W120 0078e860 BW1M119 01117400
	virtual bool32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};

class SubOptionEntryListBox : public SubOptionEntry
{
public:
	bool32_t Dragging; /* 0x18 */
	int      DragDelta;
	int      LastMouseY;

	// BW1W120 0078e580 BW1M119 01117980
	SubOptionEntryListBox(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh);
	// BW1W120 0078e5c0 BW1M119 inlined
	~SubOptionEntryListBox();

	// BW1W120 0078e5d0 BW1M119 01117820
	virtual void GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted);
	// BW1W120 0078e6a0 BW1M119 011176d0
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit);
	// BW1W120 0078e750 BW1M119 01117680
	virtual bool32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};

class SubOptionEntryPicture : public SubOptionEntry
{
public:
	// BW1W120 0078e080 BW1M119 011183f0
	SubOptionEntryPicture(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh);
	// BW1W120 0078e0b0 BW1M119 inlined
	~SubOptionEntryPicture();

	// BW1W120 0078e0c0 BW1M119 01118290
	virtual void GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted);
	// BW1W120 0078e190 BW1M119 01118190
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit);
	// BW1W120 0078e1f0 BW1M119 01118140
	virtual bool32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};

class SubOptionEntryScroll : public SubOptionEntry
{
public:
	bool32_t Dragging; /* 0x18 */
	int      DragDelta;
	int      LastMouseY;

	// BW1W120 0078e200 BW1M119 011180b0
	SubOptionEntryScroll(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh);
	// BW1W120 0078e240 BW1M119 inlined
	~SubOptionEntryScroll();

	// BW1W120 0078e250 BW1M119 01117f50
	virtual void GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted);
	// BW1W120 0078e320 BW1M119 01117e00
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit);
	// BW1W120 0078e3c0 BW1M119 01117db0
	virtual bool32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};

class SubOptionEntrySlider : public SubOptionEntry
{
public:
	uint8_t ThumbSubMesh; /* 0x18 */

	// BW1W120 0078e000 BW1M119 011185a0
	SubOptionEntrySlider(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh,
	                     uint8_t thumb_sub_mesh);
	// BW1W120 0078e030 BW1M119 inlined
	~SubOptionEntrySlider();

	// BW1W120 0078e040 BW1M119 01118530
	virtual void GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted);
	// BW1W120 0078e060 BW1M119 011184d0
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit);
	// BW1W120 0078e070 BW1M119 01118480
	virtual bool32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};

class SubOptionEntryText : public SubOptionEntry
{
public:
	// BW1W120 0078e3d0 BW1M119 01117d20
	SubOptionEntryText(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh);
	// BW1W120 0078e400 BW1M119 inlined
	~SubOptionEntryText();

	// BW1W120 0078e410 BW1M119 01117bd0
	virtual void GetSubMeshData(SubMeshDrawData& draw_data, bool32_t selected, bool32_t highlighted);
	// BW1W120 0078e4e0 BW1M119 01117b70
	virtual void UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message, bool32_t hit);
	// BW1W120 0078e4f0 BW1M119 01117a20
	virtual bool32_t UpdateKeyboard(LH_KEY key, uint16_t modifiers);
};

#endif /* BW1_DECOMP_SUB_OPTION_ENTRY_INCLUDED_H */
