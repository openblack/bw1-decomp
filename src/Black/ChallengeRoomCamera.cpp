#include "ChallengeRoomCamera.h"

#include <Lionhead/LH3DLib/development/LH3DCamera.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>

#include "ChallengeRoom.h"   /* For class ChallengeRoom */
#include "ColourConstants.h" /* For White */

bool32_t (*ChallengeRoom::ControlSetCallbacks[CHALLENGE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	ChallengeRoom::ChallengePicture1Set,        //
	ChallengeRoom::ChallengePicture2Set,        //
	ChallengeRoom::ChallengePicture3Set,        //
	ChallengeRoom::ChallengePicture4Set,        //
	ChallengeRoom::ChallengePicture5Set,        //
	ChallengeRoom::ChallengePicture6Set,        //
	ChallengeRoom::ChallengePicture7Set,        //
	ChallengeRoom::ChallengePicture8Set,        //
	ChallengeRoom::ChallengePicture9Set,        //
	ChallengeRoom::ChallengePicture10Set,       //
	ChallengeRoom::ChallengePicture11Set,       //
	ChallengeRoom::ChallengePicture12Set,       //
	ChallengeRoom::ChallengePicture13Set,       //
	ChallengeRoom::ChallengePicture14Set,       //
	ChallengeRoom::ChallengePicture15Set,       //
	ChallengeRoom::ChallengePicture16Set,       //
	ChallengeRoom::ChallengePicture17Set,       //
	ChallengeRoom::ChallengePicture18Set,       //
	ChallengeRoom::ChallengePicture19Set,       //
	ChallengeRoom::ChallengePicture20Set,       //
	ChallengeRoom::ChallengePicture21Set,       //
	ChallengeRoom::ChallengeFrame1Set,          //
	ChallengeRoom::ChallengeFrame2Set,          //
	ChallengeRoom::ChallengeFrame3Set,          //
	ChallengeRoom::ChallengeFrame4Set,          //
	ChallengeRoom::ChallengeFrame5Set,          //
	ChallengeRoom::ChallengeFrame6Set,          //
	ChallengeRoom::ChallengeFrame7Set,          //
	ChallengeRoom::ChallengeFrame8Set,          //
	ChallengeRoom::ChallengeFrame9Set,          //
	ChallengeRoom::ChallengeFrame10Set,         //
	ChallengeRoom::ChallengeFrame11Set,         //
	ChallengeRoom::ChallengeFrame12Set,         //
	ChallengeRoom::ChallengeFrame13Set,         //
	ChallengeRoom::ChallengeFrame14Set,         //
	ChallengeRoom::ChallengeFrame15Set,         //
	ChallengeRoom::ChallengeFrame16Set,         //
	ChallengeRoom::ChallengeFrame17Set,         //
	ChallengeRoom::ChallengeFrame18Set,         //
	ChallengeRoom::ChallengeFrame19Set,         //
	ChallengeRoom::ChallengeFrame20Set,         //
	ChallengeRoom::ChallengeFrame21Set,         //
	ChallengeRoom::ChallengeFrameSilver1Set,    //
	ChallengeRoom::ChallengeFrameSilver2Set,    //
	ChallengeRoom::ChallengeFrameSilver3Set,    //
	ChallengeRoom::ChallengeFrameSilver4Set,    //
	ChallengeRoom::ChallengeFrameSilver5Set,    //
	ChallengeRoom::ChallengeFrameSilver6Set,    //
	ChallengeRoom::ChallengeFrameSilver7Set,    //
	ChallengeRoom::ChallengeFrameSilver8Set,    //
	ChallengeRoom::ChallengeFrameSilver9Set,    //
	ChallengeRoom::ChallengeFrameSilver10Set,   //
	ChallengeRoom::ChallengeFrameSilver11Set,   //
	ChallengeRoom::ChallengeFrameSilver12Set,   //
	ChallengeRoom::ChallengeFrameSilver13Set,   //
	ChallengeRoom::ChallengeFrameSilver14Set,   //
	ChallengeRoom::ChallengeFrameSilver15Set,   //
	ChallengeRoom::ChallengeFrameSilver16Set,   //
	ChallengeRoom::ChallengeFrameSilver17Set,   //
	ChallengeRoom::ChallengeFrameSilver18Set,   //
	ChallengeRoom::ChallengeFrameSilver19Set,   //
	ChallengeRoom::ChallengeFrameSilver20Set,   //
	ChallengeRoom::ChallengeFrameSilver21Set,   //
	ChallengeRoom::ChallengeFrameGold1Set,      //
	ChallengeRoom::ChallengeFrameGold2Set,      //
	ChallengeRoom::ChallengeFrameGold3Set,      //
	ChallengeRoom::ChallengeFrameGold4Set,      //
	ChallengeRoom::ChallengeFrameGold5Set,      //
	ChallengeRoom::ChallengeFrameGold6Set,      //
	ChallengeRoom::ChallengeFrameGold7Set,      //
	ChallengeRoom::ChallengeFrameGold8Set,      //
	ChallengeRoom::ChallengeFrameGold9Set,      //
	ChallengeRoom::ChallengeFrameGold10Set,     //
	ChallengeRoom::ChallengeFrameGold11Set,     //
	ChallengeRoom::ChallengeFrameGold12Set,     //
	ChallengeRoom::ChallengeFrameGold13Set,     //
	ChallengeRoom::ChallengeFrameGold14Set,     //
	ChallengeRoom::ChallengeFrameGold15Set,     //
	ChallengeRoom::ChallengeFrameGold16Set,     //
	ChallengeRoom::ChallengeFrameGold17Set,     //
	ChallengeRoom::ChallengeFrameGold18Set,     //
	ChallengeRoom::ChallengeFrameGold19Set,     //
	ChallengeRoom::ChallengeFrameGold20Set,     //
	ChallengeRoom::ChallengeFrameGold21Set,     //
	ChallengeRoom::ChallengePictureButton1Set,  //
	ChallengeRoom::ChallengePictureButton2Set,  //
	ChallengeRoom::ChallengePictureButton3Set,  //
	ChallengeRoom::ChallengePictureButton4Set,  //
	ChallengeRoom::ChallengePictureButton5Set,  //
	ChallengeRoom::ChallengePictureButton6Set,  //
	ChallengeRoom::ChallengePictureButton7Set,  //
	ChallengeRoom::ChallengePictureButton8Set,  //
	ChallengeRoom::ChallengePictureButton9Set,  //
	ChallengeRoom::ChallengePictureButton10Set, //
	ChallengeRoom::ChallengePictureButton11Set, //
	ChallengeRoom::ChallengePictureButton12Set, //
	ChallengeRoom::ChallengePictureButton13Set, //
	ChallengeRoom::ChallengePictureButton14Set, //
	ChallengeRoom::ChallengePictureButton15Set, //
	ChallengeRoom::ChallengePictureButton16Set, //
	ChallengeRoom::ChallengePictureButton17Set, //
	ChallengeRoom::ChallengePictureButton18Set, //
	ChallengeRoom::ChallengePictureButton19Set, //
	ChallengeRoom::ChallengePictureButton20Set, //
	ChallengeRoom::ChallengePictureButton21Set, //
	ChallengeRoom::ChallengeScrollSet,          //
};

bool32_t (*ChallengeRoom::ControlGetCallbacks[CHALLENGE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	ChallengeRoom::ChallengePicture1Get,        //
	ChallengeRoom::ChallengePicture2Get,        //
	ChallengeRoom::ChallengePicture3Get,        //
	ChallengeRoom::ChallengePicture4Get,        //
	ChallengeRoom::ChallengePicture5Get,        //
	ChallengeRoom::ChallengePicture6Get,        //
	ChallengeRoom::ChallengePicture7Get,        //
	ChallengeRoom::ChallengePicture8Get,        //
	ChallengeRoom::ChallengePicture9Get,        //
	ChallengeRoom::ChallengePicture10Get,       //
	ChallengeRoom::ChallengePicture11Get,       //
	ChallengeRoom::ChallengePicture12Get,       //
	ChallengeRoom::ChallengePicture13Get,       //
	ChallengeRoom::ChallengePicture14Get,       //
	ChallengeRoom::ChallengePicture15Get,       //
	ChallengeRoom::ChallengePicture16Get,       //
	ChallengeRoom::ChallengePicture17Get,       //
	ChallengeRoom::ChallengePicture18Get,       //
	ChallengeRoom::ChallengePicture19Get,       //
	ChallengeRoom::ChallengePicture20Get,       //
	ChallengeRoom::ChallengePicture21Get,       //
	ChallengeRoom::ChallengeFrame1Get,          //
	ChallengeRoom::ChallengeFrame2Get,          //
	ChallengeRoom::ChallengeFrame3Get,          //
	ChallengeRoom::ChallengeFrame4Get,          //
	ChallengeRoom::ChallengeFrame5Get,          //
	ChallengeRoom::ChallengeFrame6Get,          //
	ChallengeRoom::ChallengeFrame7Get,          //
	ChallengeRoom::ChallengeFrame8Get,          //
	ChallengeRoom::ChallengeFrame9Get,          //
	ChallengeRoom::ChallengeFrame10Get,         //
	ChallengeRoom::ChallengeFrame11Get,         //
	ChallengeRoom::ChallengeFrame12Get,         //
	ChallengeRoom::ChallengeFrame13Get,         //
	ChallengeRoom::ChallengeFrame14Get,         //
	ChallengeRoom::ChallengeFrame15Get,         //
	ChallengeRoom::ChallengeFrame16Get,         //
	ChallengeRoom::ChallengeFrame17Get,         //
	ChallengeRoom::ChallengeFrame18Get,         //
	ChallengeRoom::ChallengeFrame19Get,         //
	ChallengeRoom::ChallengeFrame20Get,         //
	ChallengeRoom::ChallengeFrame21Get,         //
	ChallengeRoom::ChallengeFrameSilver1Get,    //
	ChallengeRoom::ChallengeFrameSilver2Get,    //
	ChallengeRoom::ChallengeFrameSilver3Get,    //
	ChallengeRoom::ChallengeFrameSilver4Get,    //
	ChallengeRoom::ChallengeFrameSilver5Get,    //
	ChallengeRoom::ChallengeFrameSilver6Get,    //
	ChallengeRoom::ChallengeFrameSilver7Get,    //
	ChallengeRoom::ChallengeFrameSilver8Get,    //
	ChallengeRoom::ChallengeFrameSilver9Get,    //
	ChallengeRoom::ChallengeFrameSilver10Get,   //
	ChallengeRoom::ChallengeFrameSilver11Get,   //
	ChallengeRoom::ChallengeFrameSilver12Get,   //
	ChallengeRoom::ChallengeFrameSilver13Get,   //
	ChallengeRoom::ChallengeFrameSilver14Get,   //
	ChallengeRoom::ChallengeFrameSilver15Get,   //
	ChallengeRoom::ChallengeFrameSilver16Get,   //
	ChallengeRoom::ChallengeFrameSilver17Get,   //
	ChallengeRoom::ChallengeFrameSilver18Get,   //
	ChallengeRoom::ChallengeFrameSilver19Get,   //
	ChallengeRoom::ChallengeFrameSilver20Get,   //
	ChallengeRoom::ChallengeFrameSilver21Get,   //
	ChallengeRoom::ChallengeFrameGold1Get,      //
	ChallengeRoom::ChallengeFrameGold2Get,      //
	ChallengeRoom::ChallengeFrameGold3Get,      //
	ChallengeRoom::ChallengeFrameGold4Get,      //
	ChallengeRoom::ChallengeFrameGold5Get,      //
	ChallengeRoom::ChallengeFrameGold6Get,      //
	ChallengeRoom::ChallengeFrameGold7Get,      //
	ChallengeRoom::ChallengeFrameGold8Get,      //
	ChallengeRoom::ChallengeFrameGold9Get,      //
	ChallengeRoom::ChallengeFrameGold10Get,     //
	ChallengeRoom::ChallengeFrameGold11Get,     //
	ChallengeRoom::ChallengeFrameGold12Get,     //
	ChallengeRoom::ChallengeFrameGold13Get,     //
	ChallengeRoom::ChallengeFrameGold14Get,     //
	ChallengeRoom::ChallengeFrameGold15Get,     //
	ChallengeRoom::ChallengeFrameGold16Get,     //
	ChallengeRoom::ChallengeFrameGold17Get,     //
	ChallengeRoom::ChallengeFrameGold18Get,     //
	ChallengeRoom::ChallengeFrameGold19Get,     //
	ChallengeRoom::ChallengeFrameGold20Get,     //
	ChallengeRoom::ChallengeFrameGold21Get,     //
	ChallengeRoom::ChallengePictureButton1Get,  //
	ChallengeRoom::ChallengePictureButton2Get,  //
	ChallengeRoom::ChallengePictureButton3Get,  //
	ChallengeRoom::ChallengePictureButton4Get,  //
	ChallengeRoom::ChallengePictureButton5Get,  //
	ChallengeRoom::ChallengePictureButton6Get,  //
	ChallengeRoom::ChallengePictureButton7Get,  //
	ChallengeRoom::ChallengePictureButton8Get,  //
	ChallengeRoom::ChallengePictureButton9Get,  //
	ChallengeRoom::ChallengePictureButton10Get, //
	ChallengeRoom::ChallengePictureButton11Get, //
	ChallengeRoom::ChallengePictureButton12Get, //
	ChallengeRoom::ChallengePictureButton13Get, //
	ChallengeRoom::ChallengePictureButton14Get, //
	ChallengeRoom::ChallengePictureButton15Get, //
	ChallengeRoom::ChallengePictureButton16Get, //
	ChallengeRoom::ChallengePictureButton17Get, //
	ChallengeRoom::ChallengePictureButton18Get, //
	ChallengeRoom::ChallengePictureButton19Get, //
	ChallengeRoom::ChallengePictureButton20Get, //
	ChallengeRoom::ChallengePictureButton21Get, //
	ChallengeRoom::ChallengeScrollGet,          //
};

ControlDescriptionData ChallengeRoom::Controls[CHALLENGE_ROOM_CONTROL_COUNT] = {
	{"LH_Picture_Challenge_01"},      //
	{"LH_Picture_Challenge_02"},      //
	{"LH_Picture_Challenge_03"},      //
	{"LH_Picture_Challenge_04"},      //
	{"LH_Picture_Challenge_05"},      //
	{"LH_Picture_Challenge_06"},      //
	{"LH_Picture_Challenge_07"},      //
	{"LH_Picture_Challenge_08"},      //
	{"LH_Picture_Challenge_09"},      //
	{"LH_Picture_Challenge_10"},      //
	{"LH_Picture_Challenge_11"},      //
	{"LH_Picture_Challenge_12"},      //
	{"LH_Picture_Challenge_13"},      //
	{"LH_Picture_Challenge_14"},      //
	{"LH_Picture_Challenge_15"},      //
	{"LH_Picture_Challenge_16"},      //
	{"LH_Picture_Challenge_17"},      //
	{"LH_Picture_Challenge_18"},      //
	{"LH_Picture_Challenge_19"},      //
	{"LH_Picture_Challenge_20"},      //
	{"LH_Picture_Challenge_21"},      //
	{"LH_FRAME_CHALLENGE_01"},        //
	{"LH_FRAME_CHALLENGE_02"},        //
	{"LH_FRAME_CHALLENGE_03"},        //
	{"LH_FRAME_CHALLENGE_04"},        //
	{"LH_FRAME_CHALLENGE_05"},        //
	{"LH_FRAME_CHALLENGE_06"},        //
	{"LH_FRAME_CHALLENGE_07"},        //
	{"LH_FRAME_CHALLENGE_08"},        //
	{"LH_FRAME_CHALLENGE_09"},        //
	{"LH_FRAME_CHALLENGE_10"},        //
	{"LH_FRAME_CHALLENGE_11"},        //
	{"LH_FRAME_CHALLENGE_12"},        //
	{"LH_FRAME_CHALLENGE_13"},        //
	{"LH_FRAME_CHALLENGE_14"},        //
	{"LH_FRAME_CHALLENGE_15"},        //
	{"LH_FRAME_CHALLENGE_16"},        //
	{"LH_FRAME_CHALLENGE_17"},        //
	{"LH_FRAME_CHALLENGE_18"},        //
	{"LH_FRAME_CHALLENGE_19"},        //
	{"LH_FRAME_CHALLENGE_20"},        //
	{"LH_FRAME_CHALLENGE_21"},        //
	{"LH_FRAME_CHALLENGE_SILVER_01"}, //
	{"LH_FRAME_CHALLENGE_SILVER_02"}, //
	{"LH_FRAME_CHALLENGE_SILVER_03"}, //
	{"LH_FRAME_CHALLENGE_SILVER_04"}, //
	{"LH_FRAME_CHALLENGE_SILVER_05"}, //
	{"LH_FRAME_CHALLENGE_SILVER_06"}, //
	{"LH_FRAME_CHALLENGE_SILVER_07"}, //
	{"LH_FRAME_CHALLENGE_SILVER_08"}, //
	{"LH_FRAME_CHALLENGE_SILVER_09"}, //
	{"LH_FRAME_CHALLENGE_SILVER_10"}, //
	{"LH_FRAME_CHALLENGE_SILVER_11"}, //
	{"LH_FRAME_CHALLENGE_SILVER_12"}, //
	{"LH_FRAME_CHALLENGE_SILVER_13"}, //
	{"LH_FRAME_CHALLENGE_SILVER_14"}, //
	{"LH_FRAME_CHALLENGE_SILVER_15"}, //
	{"LH_FRAME_CHALLENGE_SILVER_16"}, //
	{"LH_FRAME_CHALLENGE_SILVER_17"}, //
	{"LH_FRAME_CHALLENGE_SILVER_18"}, //
	{"LH_FRAME_CHALLENGE_SILVER_19"}, //
	{"LH_FRAME_CHALLENGE_SILVER_20"}, //
	{"LH_FRAME_CHALLENGE_SILVER_21"}, //
	{"LH_FRAME_CHALLENGE_GOLD_01"},   //
	{"LH_FRAME_CHALLENGE_GOLD_02"},   //
	{"LH_FRAME_CHALLENGE_GOLD_03"},   //
	{"LH_FRAME_CHALLENGE_GOLD_04"},   //
	{"LH_FRAME_CHALLENGE_GOLD_05"},   //
	{"LH_FRAME_CHALLENGE_GOLD_06"},   //
	{"LH_FRAME_CHALLENGE_GOLD_07"},   //
	{"LH_FRAME_CHALLENGE_GOLD_08"},   //
	{"LH_FRAME_CHALLENGE_GOLD_09"},   //
	{"LH_FRAME_CHALLENGE_GOLD_10"},   //
	{"LH_FRAME_CHALLENGE_GOLD_11"},   //
	{"LH_FRAME_CHALLENGE_GOLD_12"},   //
	{"LH_FRAME_CHALLENGE_GOLD_13"},   //
	{"LH_FRAME_CHALLENGE_GOLD_14"},   //
	{"LH_FRAME_CHALLENGE_GOLD_15"},   //
	{"LH_FRAME_CHALLENGE_GOLD_16"},   //
	{"LH_FRAME_CHALLENGE_GOLD_17"},   //
	{"LH_FRAME_CHALLENGE_GOLD_18"},   //
	{"LH_FRAME_CHALLENGE_GOLD_19"},   //
	{"LH_FRAME_CHALLENGE_GOLD_20"},   //
	{"LH_FRAME_CHALLENGE_GOLD_21"},   //
	{"LH_Button_Challenge_01"},       //
	{"LH_Button_Challenge_02"},       //
	{"LH_Button_Challenge_03"},       //
	{"LH_Button_Challenge_04"},       //
	{"LH_Button_Challenge_05"},       //
	{"LH_Button_Challenge_06"},       //
	{"LH_Button_Challenge_07"},       //
	{"LH_Button_Challenge_08"},       //
	{"LH_Button_Challenge_09"},       //
	{"LH_Button_Challenge_10"},       //
	{"LH_Button_Challenge_11"},       //
	{"LH_Button_Challenge_12"},       //
	{"LH_Button_Challenge_13"},       //
	{"LH_Button_Challenge_14"},       //
	{"LH_Button_Challenge_15"},       //
	{"LH_Button_Challenge_16"},       //
	{"LH_Button_Challenge_17"},       //
	{"LH_Button_Challenge_18"},       //
	{"LH_Button_Challenge_19"},       //
	{"LH_Button_Challenge_20"},       //
	{"LH_Button_Challenge_21"},       //
	{"LH_Scroll_Challenge"},          //
};

void ChallengeRoomCamera::Reinit()
{
	if (lh3dcamera == NULL)
	{
		ReloadCamera(filename);
	}
	LHPoint position;
	LHPoint focus;
	lh3dcamera->GetCamera(NULL, lh3dcamera->Duration, &position, &focus);
	EndPosition = position;
	LHPoint offset = focus - position;
	Heading = atan360(offset.X(), offset.Z()) + HALF_PI_F;
	Pitch = CHALLENGE_ROOM_CAMERA_DEFAULT_PITCH;
	Distance = CHALLENGE_ROOM_CAMERA_DEFAULT_DISTANCE;
	FocusExited = false;
}

void ChallengeRoomCamera::Init(char* file_name)
{
	FocusExited = false;
	InnerCamera::Init(file_name);
	ClickedDoor = -1;
	ZoomProgress = 0.0f;
	LHPoint position;
	LHPoint focus;
	lh3dcamera->GetCamera(NULL, lh3dcamera->Duration, &position, &focus);
	EndPosition = position;
	LHPoint offset = focus - position;
	Heading = atan360(offset.X(), offset.Z()) + HALF_PI_F;
	Pitch = CHALLENGE_ROOM_CAMERA_DEFAULT_PITCH;
	Distance = CHALLENGE_ROOM_CAMERA_DEFAULT_DISTANCE;
	ZoomMin = CHALLENGE_ROOM_CAMERA_DEFAULT_ZOOM_MIN;
	ZoomMax = CHALLENGE_ROOM_CAMERA_DEFAULT_ZOOM_MAX;
	DoorHit = INNER_CAMERA_HIT_NONE;
	HeadingZoomer.SetPosition(Heading);
	PitchZoomer.SetPosition(Pitch);
	DistanceZoomer.SetPosition(Distance);
}

void ChallengeRoomCamera::Close()
{
	InnerCamera::Close();
}

void ChallengeRoomCamera::Update(InnerRoom* room, float delta_time, int click, int scroll, const LHCoord& coord,
                                 bool dragging)
{
	InnerCamera::Update(room, delta_time, click, scroll, coord, dragging);
}

void ChallengeRoomCamera::UpdateState(InnerRoom* room, float delta_time, int click, int scroll, const LHCoord& coord,
                                      bool dragging)
{
	if (NextState != State)
	{
		switch (NextState)
		{
		case INNER_CAMERA_STATE_FREE:
			IntroTime = 0.0f;
			ClickedDoor = -1;
			if (State == INNER_CAMERA_STATE_FOCUSED)
			{
				Distance = CHALLENGE_ROOM_CAMERA_DEFAULT_DISTANCE;
			}
			State = INNER_CAMERA_STATE_FREE;
			break;
		case INNER_CAMERA_STATE_FOCUSED:
			State = INNER_CAMERA_STATE_FOCUSED;
			break;
		}
	}
	InnerCamera::UpdateState(room, delta_time, click, scroll, coord, dragging);
}
