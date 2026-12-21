#include "ChallengeRoom.h"

#include "ColourConstants.h" /* For White */
#include "Game.h"            /* For class GGame */
#include "GameOSFile.h"      /* For class GameOSFile */

LHLinkedList<TempleChallenge*> ChallengeRoom::Challenges;

float TempleChallenge::GetSuccess() const
{
	return Success;
}

bool32_t TempleChallenge::IsCompleted() const
{
	return Success == 1.0;
}

bool32_t ChallengeRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	PictureRoomBase::UpdateMouse(coord, message);
	return true;
}

void ChallengeRoom::ChallengeFramesSet(CallbackData& data, unsigned long index) {}

void ChallengeRoom::ChallengeFramesGet(CallbackData& data, unsigned long index)
{
	data.Visible = Challenges.count <= index;
}

void ChallengeRoom::ChallengeFramesSilverSet(CallbackData& data, unsigned long index) {}

void ChallengeRoom::ChallengeFramesSilverGet(CallbackData& data, unsigned long index)
{
	if (Challenges.count > index)
	{
		data.Visible = Challenges.GetAtPosition(index)->Type == 0;
	}
	else
	{
		data.Visible = false;
	}
}

void ChallengeRoom::ChallengeFramesGoldSet(CallbackData& data, unsigned long index) {}

void ChallengeRoom::ChallengeFramesGoldGet(CallbackData& data, unsigned long index)
{
	if (Challenges.count > index)
	{
		data.Visible = Challenges.GetAtPosition(index)->Type != 0;
	}
	else
	{
		data.Visible = false;
	}
}

bool32_t ChallengeRoom::ChallengePicture1Set(CallbackData& data)
{
	ChallengePicturesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture2Set(CallbackData& data)
{
	ChallengePicturesSet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture3Set(CallbackData& data)
{
	ChallengePicturesSet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture4Set(CallbackData& data)
{
	ChallengePicturesSet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture5Set(CallbackData& data)
{
	ChallengePicturesSet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture6Set(CallbackData& data)
{
	ChallengePicturesSet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture7Set(CallbackData& data)
{
	ChallengePicturesSet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture8Set(CallbackData& data)
{
	ChallengePicturesSet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture9Set(CallbackData& data)
{
	ChallengePicturesSet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture10Set(CallbackData& data)
{
	ChallengePicturesSet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture11Set(CallbackData& data)
{
	ChallengePicturesSet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture12Set(CallbackData& data)
{
	ChallengePicturesSet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture13Set(CallbackData& data)
{
	ChallengePicturesSet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture14Set(CallbackData& data)
{
	ChallengePicturesSet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture15Set(CallbackData& data)
{
	ChallengePicturesSet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture16Set(CallbackData& data)
{
	ChallengePicturesSet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture17Set(CallbackData& data)
{
	ChallengePicturesSet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture18Set(CallbackData& data)
{
	ChallengePicturesSet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture19Set(CallbackData& data)
{
	ChallengePicturesSet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture20Set(CallbackData& data)
{
	ChallengePicturesSet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture21Set(CallbackData& data)
{
	ChallengePicturesSet(data, 20);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture1Get(CallbackData& data)
{
	ChallengePicturesGet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture2Get(CallbackData& data)
{
	ChallengePicturesGet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture3Get(CallbackData& data)
{
	ChallengePicturesGet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture4Get(CallbackData& data)
{
	ChallengePicturesGet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture5Get(CallbackData& data)
{
	ChallengePicturesGet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture6Get(CallbackData& data)
{
	ChallengePicturesGet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture7Get(CallbackData& data)
{
	ChallengePicturesGet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture8Get(CallbackData& data)
{
	ChallengePicturesGet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture9Get(CallbackData& data)
{
	ChallengePicturesGet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture10Get(CallbackData& data)
{
	ChallengePicturesGet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture11Get(CallbackData& data)
{
	ChallengePicturesGet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture12Get(CallbackData& data)
{
	ChallengePicturesGet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture13Get(CallbackData& data)
{
	ChallengePicturesGet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture14Get(CallbackData& data)
{
	ChallengePicturesGet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture15Get(CallbackData& data)
{
	ChallengePicturesGet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture16Get(CallbackData& data)
{
	ChallengePicturesGet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture17Get(CallbackData& data)
{
	ChallengePicturesGet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture18Get(CallbackData& data)
{
	ChallengePicturesGet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture19Get(CallbackData& data)
{
	ChallengePicturesGet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture20Get(CallbackData& data)
{
	ChallengePicturesGet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengePicture21Get(CallbackData& data)
{
	ChallengePicturesGet(data, 20);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame1Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame2Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame3Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame4Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame5Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame6Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame7Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame8Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame9Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame10Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame11Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame12Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame13Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame14Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame15Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame16Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame17Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame18Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame19Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame20Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame21Set(CallbackData& data)
{
	ChallengeFramesSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame1Get(CallbackData& data)
{
	ChallengeFramesGet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame2Get(CallbackData& data)
{
	ChallengeFramesGet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame3Get(CallbackData& data)
{
	ChallengeFramesGet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame4Get(CallbackData& data)
{
	ChallengeFramesGet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame5Get(CallbackData& data)
{
	ChallengeFramesGet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame6Get(CallbackData& data)
{
	ChallengeFramesGet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame7Get(CallbackData& data)
{
	ChallengeFramesGet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame8Get(CallbackData& data)
{
	ChallengeFramesGet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame9Get(CallbackData& data)
{
	ChallengeFramesGet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame10Get(CallbackData& data)
{
	ChallengeFramesGet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame11Get(CallbackData& data)
{
	ChallengeFramesGet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame12Get(CallbackData& data)
{
	ChallengeFramesGet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame13Get(CallbackData& data)
{
	ChallengeFramesGet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame14Get(CallbackData& data)
{
	ChallengeFramesGet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame15Get(CallbackData& data)
{
	ChallengeFramesGet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame16Get(CallbackData& data)
{
	ChallengeFramesGet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame17Get(CallbackData& data)
{
	ChallengeFramesGet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame18Get(CallbackData& data)
{
	ChallengeFramesGet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame19Get(CallbackData& data)
{
	ChallengeFramesGet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame20Get(CallbackData& data)
{
	ChallengeFramesGet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrame21Get(CallbackData& data)
{
	ChallengeFramesGet(data, 20);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver1Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver2Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver3Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver4Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver5Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver6Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver7Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver8Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver9Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver10Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver11Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver12Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver13Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver14Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver15Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver16Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver17Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver18Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver19Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver20Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver21Set(CallbackData& data)
{
	ChallengeFramesSilverSet(data, 20);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver1Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver2Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver3Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver4Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver5Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver6Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver7Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver8Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver9Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver10Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver11Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver12Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver13Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver14Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver15Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver16Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver17Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver18Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver19Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver20Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameSilver21Get(CallbackData& data)
{
	ChallengeFramesSilverGet(data, 20);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold1Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold2Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold3Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold4Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold5Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold6Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold7Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold8Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold9Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold10Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold11Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold12Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold13Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold14Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold15Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold16Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold17Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold18Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold19Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold20Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold21Set(CallbackData& data)
{
	ChallengeFramesGoldSet(data, 20);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold1Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold2Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold3Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold4Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold5Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold6Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold7Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold8Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold9Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold10Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold11Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold12Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold13Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold14Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold15Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold16Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold17Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold18Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold19Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold20Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengeFrameGold21Get(CallbackData& data)
{
	ChallengeFramesGoldGet(data, 20);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton1Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton2Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton3Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton4Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton5Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton6Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton7Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton8Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton9Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton10Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton11Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton12Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton13Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton14Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton15Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton16Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton17Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton18Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton19Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton20Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton21Set(CallbackData& data)
{
	ChallengeButtonsSet(data, 20);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton1Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 0);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton2Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 1);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton3Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 2);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton4Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 3);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton5Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 4);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton6Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 5);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton7Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 6);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton8Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 7);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton9Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 8);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton10Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 9);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton11Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 10);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton12Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 11);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton13Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 12);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton14Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 13);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton15Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 14);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton16Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 15);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton17Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 16);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton18Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 17);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton19Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 18);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton20Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 19);
	return true;
}

bool32_t ChallengeRoom::ChallengePictureButton21Get(CallbackData& data)
{
	ChallengeButtonsGet(data, 20);
	return true;
}

unsigned long ChallengeRoom::GetNumberOfChallenges()
{
	return Challenges.count;
}

unsigned long ChallengeRoom::GetNumberOfCompletedChallenges()
{
	unsigned long completed = 0;
	for (LHLinkedNode<TempleChallenge*>* node = Challenges.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->IsCompleted())
		{
			completed++;
		}
	}
	return completed;
}

bool32_t ChallengeRoom::CreateChallengeFiles(char* path)
{
	if (!GGame::g_game->path_creator.CheckSaveGamePaths())
	{
		GGame::g_game->path_creator.CheckAndRecreateSaveGamePaths();
	}
	return true;
}

void ChallengeRoom::ChallengeSave(GameOSFile& file)
{
	file.WriteIt(Challenges.count);
	for (uint32_t i = 0; i < Challenges.count; i++)
	{
		Challenges.GetAtPosition(i)->SaveChallenge(file);
	}
}

unsigned long ChallengeRoom::GetNumOfChallenges()
{
	return Challenges.count;
}

TempleChallenge* ChallengeRoom::GetChallengeAtPosition(unsigned long position)
{
	return Challenges.GetAtPosition(position);
}
