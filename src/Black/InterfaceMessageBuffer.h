#ifndef BW1_DECOMP_INTERFACE_MESSAGE_BUFFER_INCLUDED_H
#define BW1_DECOMP_INTERFACE_MESSAGE_BUFFER_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <LHALL/Released/Headers/LHReleasedOSFile.h> /* For class LHReleasedOSFile */
#include <Lionhead/LH3DLib/development/LHCoord.h>

#include "Base.h"             /* For struct Base */
#include "InterfaceMessage.h" /* For enum INTERFACE_MESSAGE_TYPES */
#include "InterfaceCollide.h"
#include "InitialThrowInfo.h"   /* For struct InitialThrowInfo */
#include <chlasm/ScriptEnums.h> /* For enum SCRIPT_OBJECT_TYPE */

#define INTERFACE_RECORD_FILE_PATH            "InterfaceRecord.hnd"
#define INTERFACE_RECORD_NO_OBJECT_SUB_TYPE   9999
#define INTERFACE_PLAYBACK_NO_TRICONS_RECORDS 20
#define INTERFACE_PLAYBACK_OBJECT_RADIUS      3.0f

struct GInterfaceMessage
{
	INTERFACE_MESSAGE_TYPES Message;
	LHCoord                 Position;
	GInterfaceCollide       Collide;

	// Non-virtual methods

	// Inliner IL size: <= 40
	// BW1W120 inlined BW1M119 0109e180
	void SetMessage(INTERFACE_MESSAGE_TYPES message) { Message = message; }
	// Inliner IL size: <= 40
	// BW1W120 inlined BW1M119 01098700
	void SetCollide(GInterfaceCollide* collide) { Collide = *collide; }
	// BW1W120 inlined BW1M119 0109bf90
	GInterfaceCollide& GetCollide() { return Collide; }
};

static_assert(sizeof(GInterfaceMessage) == 0x3c, "GInterfaceMessage stride is incorrect");

struct GInterfaceMessageRecord
{
	INTERFACE_MESSAGE_TYPES Message;
	InitialThrowInfo        ThrowInfo;
	float                   ScreenPercentX;
	float                   ScreenPercentY;
	LHPoint                 CameraPos;
	LHPoint                 CameraFocus;
	int                     ActiveTricons;
	float                   RotateTriconAngle;
	uint32_t                KeyPressed;
	uint32_t                RenderTime;
	float                   ObjectDistance;
	MapCoords               ObjectPos;
	SCRIPT_OBJECT_TYPE      ObjectType;
	uint32_t                ObjectSubType;

	// Non-virtual methods

	// BW1W120 005db4b0 BW1M119 inlined
	bool32_t IsApplyMessage();
};

static_assert(sizeof(GInterfaceMessageRecord) == 0x7c, "GInterfaceMessageRecord is the wrong size");

class GInterfaceMessageBuffer : public Base
{
public:
	// BW1W120 00d185a8
	static LHReleasedOSFile RecordFile;

	GInterfaceMessage* Messages;
	unsigned short     Capacity;
	unsigned short     Count;
	bool32_t           Recording;

	// BW1W120 inlined BW1M119 inlined
	GInterfaceMessageBuffer() { SetToZero(); }

	// Override methods

	// BW1W120 005d9e20 BW1M119 01370590
	virtual ~GInterfaceMessageBuffer();

	// Non-virtual methods

	// BW1W120 005d9e80 BW1M119 01370430
	bool32_t Init(unsigned short size);
	// BW1W120 inlined BW1M119 0149d0f0
	void FreeMsgBuffer()
	{
		if (Messages != NULL)
		{
			delete[] Messages;
		}
		Messages = NULL;
	}
	// BW1W120 inlined BW1M119 01364160
	void SetToZero()
	{
		Messages = NULL;
		Count = 0;
		Recording = false;
		FreeMsgBuffer();
		Capacity = 0;
		Count = 0;
	}
	// BW1W120 005d9f10 BW1M119 0109e1e0
	bool32_t Add(INTERFACE_MESSAGE_TYPES message, GInterfaceCollide* collide, LHCoord* position);
	// BW1W120 005d9fb0 BW1M119 0109e0a0
	bool32_t Add(INTERFACE_MESSAGE_TYPES message, GInterfaceCollide* collide);
	// BW1W120 005db4d0 BW1M119 01013c00
	void RecordCheck(GInterfaceMessage* message);
	// BW1W120 005db460 BW1M119 null
	void StartRecording();
	// BW1W120 005db490 BW1M119 null
	void EndRecording();
};

#endif /* BW1_DECOMP_INTERFACE_MESSAGE_BUFFER_INCLUDED_H */
