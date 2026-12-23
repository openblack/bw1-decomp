#include "PSysModifiers.h" /* For the rule base classes */
#include "PSysRules.h"     /* For class UR_GesturingRecognised */

#include <Lionhead/LHLib/ver5.0/LHWin.h>

#include "AnimatedGesture.h"

#if defined(VERSION_BW1W130)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 12)
#elif defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 7)
#endif

AnimatedGesture* AnimatedGestures::Gestures[GESTURE_TYPE_LAST];

LHRegionF UR_GesturingRecognised::TransformedRegion;

// BW1W120 00d4eb28 BW1M119 01b428b0
static GJDoubleLinkList<UR_GesturingRecognised::AtomData> GesturingRecognisedList;

void UR_GesturingRecognised::AtomData::DrawLightSheets()
{
	for (AtomData* data = GesturingRecognisedList.First; data != NULL; data = data->Next)
	{
		data->Draw();
	}
}

ZR_ChainGesture::ParentCollectionData::ParentCollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier), Active(false)
{
}

AnimatedGesture::AnimatedGesture()
{
	TotalDistance = 0.0f;
	AspectRatio = 1.0f;
	MaxZ = 1.0f;
	MaxX = 1.0f;
	MinZ = 0.0f;
	MinX = 0.0f;
}

float AnimatedGesture::GetTotalDistance() const
{
	return TotalDistance;
}

float AnimatedGestures::RelativeTotalDistance(GESTURE_TYPE type)
{
	return GetGesture(type)->GetTotalDistance() / GetGesture(GESTURE_TYPE_CIRCLE)->GetTotalDistance();
}

AnimatedGesture* AnimatedGestures::GetGesture(GESTURE_TYPE type)
{
	if (Gestures[type] == NULL)
	{
		Gestures[type] = NEW(2039) AnimatedGesture();
		Gestures[type]->LoadFromFile(type);
	}
	return Gestures[type];
}
