#include <math.h> /* For fabs and fmod */

#include <Lionhead/LH3DLib/development/LH3DComplexObject.h> /* For struct LH3DComplexObject */
#include <Lionhead/LH3DLib/development/LH3DIcon.h>          /* For struct LH3DIcon */
#include <Lionhead/LH3DLib/development/LH3DIsland.h>        /* For struct LH3DIsland */
#include <Lionhead/LH3DLib/development/LH3DMapCoords.h>     /* For struct LH3DMapCoords */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For HALF_PI_F and FloatToInt */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For struct LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DSprite.h>        /* For struct LH3DSprite */
#include <Lionhead/LH3DLib/development/LH3DTech.h>          /* For struct LH3DTech */
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>       /* For struct LH3DZSorter */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>   /* For struct LH_SamplePlayOptions */
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>                /* For LHFileLength and LHLoadData */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                 /* For LHSys */
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>                /* For LHSPrintf */

#include "ParticleConstants.h"   /* For ParticleZeroPoint */
#include "GameTimeConstants.h"   /* For the time constants */
#include "HalfLifeConstants.h"   /* For the half life constants */
#include "GestureConstants.h"    /* For the gesture constants */
#include "AnimatedGesture.h"     /* For class AnimatedGesture */
#include "Audio.h"               /* For class GAudio */
#include "Camera.h"              /* For Camera */
#include "CitadelHeart.h"        /* For class TempleLeash */
#include "ControlHand.h"         /* For the render hand */
#include "GJUtils.h"             /* For class GJUtils and class GlobalTextures */
#include "GJVnoise.h"            /* For class Noise */
#include "Game.h"                /* For class GGame */
#include "GestureSystem.h"       /* For class GestureSystem */
#include "GestureSystemResult.h" /* For class GestureSystemResult */
#include "Global.h"              /* For class GGlobal */
#include "HelpSystem.h"          /* For class HelpSystem */
#include "Interface.h"           /* For class GInterface */
#include "InterfaceStatus.h"     /* For class GInterfaceStatus */
#include "PSysAtomCore.h"        /* For class AtomCore and class AtomCollection */
#include "PSysGesture.h"         /* For class DisplayGestures */
#include "PSysGlobal.h"          /* For class PSysGlobal */
#include "PSysHandFX.h"          /* For class PSysHandFX */
#include "PSysManager.h"         /* For class PSysManager */
#include "PSysModifiers.h"       /* For the rule base classes */
#include "PSysRules.h"           /* For class UR_GesturingRecognised and class ZR_ChainGesture */
#include "ParticleCreator.h"     /* For class ParticleBaseChainCreator */
#include "Player.h"              /* For class GPlayer */
#include "SpellSeedGraphic.h"    /* For class SpellSeedGraphic */
#include "SpellSeedInfo.h"       /* For class GSpellSeedInfo */
#include "SpriteBank.h"          /* For class SpriteBank */
#include "Utils.h"               /* For class GUtils */

#if defined(VERSION_BW1W130)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 12)
#elif defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 7)
#endif

AnimatedGesture* AnimatedGestures::Gestures[GESTURE_TYPE_LAST];

LHRegionF UR_GesturingRecognised::TransformedRegion;

#define ZR_CHAIN_GESTURE_FADE_SECONDS 5.0f

#define ANIMATED_GESTURE_PATH_PREFIX  ".\\data\\symbols\\PathSymbol"
#define ANIMATED_GESTURE_PATH_SUFFIX  "%d.cam"
#define ANIMATED_GESTURE_PATH_CENTRE  100.0f
#define ANIMATED_GESTURE_PATH_SCALE   0.005f
#define ANIMATED_GESTURE_BOUNDS_LIMIT 10000000.0f
#define ANIMATED_GESTURE_MIN_HEIGHT   0.0001f

#define DISPLAY_GESTURE_TIME_SCALE 0.001f

#define DISPLAY_GESTURE_DOT_FRAME      0x28
#define DISPLAY_GESTURE_FRAMES_PER_ROW 4

#define DISPLAY_GESTURE_SPRITE_SHEET   ".\\data\\textures\\S_SpriteSheet2.raw"
#define DISPLAY_GESTURE_BIBBLE_MESH    ".\\data\\spells\\meshes\\O_Bibble_up.l3d"
#define DISPLAY_GESTURE_LEASH_UV_STEP  0.125f
#define DISPLAY_GESTURE_FIRST_LEASH_UV 0.375f
#define DISPLAY_GESTURE_SPIN_FALLOFF   0.05f
#define DISPLAY_GESTURE_SPIN_Z_FALLOFF 0.06f

#define GESTURING_SHEET_POINT_COUNT     50
#define GESTURING_SHEET_POINT_STEP      (1.0f / (GESTURING_SHEET_POINT_COUNT - 1))
#define GESTURING_SPARKLE_PATH_PERIOD   1.0
#define GESTURING_SPARKLE_FADE_SECONDS  2.0f
#define GESTURING_SPARKLE_ALPHA_SCALE   127.5f
#define GESTURING_SCALE_PER_DISTANCE    0.01f
#define GESTURING_WIGGLE_Z_PHASE_OFFSET 0.3f
#define GESTURING_WIGGLE_Y_PHASE_OFFSET 0.7f

#define FAKE_GESTURE_SAMPLES 0x50

#define GESTURE_FIT_MAX_ASPECT     2.0f
#define GESTURE_FIT_MIN_FACING     0.0001f
#define GESTURE_FAR_PLANE_DISTANCE 400.0f

// BW1W120 00689f20 BW1M119 inlined
void GetLandscapePointFromRegion(const LHRegionF* region, const LHPoint* point, LHPoint* landscape_point);
// BW1W120 0068b740 BW1M119 inlined
void __fastcall SetDisplayGestureCamera(float distance);
// BW1W120 0068b7d0 BW1M119 inlined
void RestoreDisplayGestureCamera();

// Scales every channel, alpha included, by scale/256.
#define LH3D_SCALE_COLOR_AND_ALPHA(color, scale)                                                                       \
	((((((((color) >> 8) & 0xff0000) * (scale) & 0xff00ffff) | (((color) >> 8) & 0xff00) * (scale)) & 0xffff00ff) |    \
	  (((color) >> 8) & 0xff) * (scale)) &                                                                             \
	     0xffffff00 |                                                                                                  \
	 (((color) & 0xff) * (scale)) >> 8)

class DistanceIndexedPointArray
{
public:
	struct PntAndDist
	{
		LHPoint Point;
		float   Distance;
	};

	DistanceIndexedPointArray() : LastIndex(0), Dirty(true) {}

	// BW1W120 00687be0 BW1M119 inlined
	void Clear();
	// BW1W120 00687c80 BW1M119 inlined
	float GetTotalDistance();
	// BW1W120 00687cb0 BW1M119 inlined
	void CalculateDistances();
	// BW1W120 00687d20 BW1M119 inlined
	void SetPoint(long index, const LHPoint& point);
	// BW1W120 00687d50 BW1M119 inlined
	void SetSize(long size);
	// BW1W120 00687e30 BW1M119 inlined
	void GetPointAtFraction(float fraction, LHPoint* point);
	// BW1W120 00687e60 BW1M119 01412cb0
	void GetPointAtDistance(float distance, LHPoint* point);

	long                 LastIndex;
	GJVector<PntAndDist> Points;
	bool                 Dirty;
};
static_assert(sizeof(DistanceIndexedPointArray) == 0x1c, "Data type is of wrong size");

struct UR_GesturingRecognised::GRQueueInf
{
	DistanceIndexedPointArray Points;
	DistanceIndexedPointArray Strokes;
	GInterfaceStatus*         Status;
	LHPoint                   Position;

	GRQueueInf(GInterfaceStatus* status, const LHPoint& position) : Status(status), Position(position) {}
};

struct DisplayGestureLeash
{
	LH3DObject* Object;
	LHMatrix    Spin;

	DisplayGestureLeash() : Object(NULL) { Spin.SetIdentity(); }
	~DisplayGestureLeash()
	{
		if (Object != NULL)
		{
			Object->Release();
			Object = NULL;
		}
	}
};

GJVector<DisplayGesture*> DisplayGestures::Gestures;

// BW1W120 00d4eb28 BW1M119 01b428b0
static GJDoubleLinkList<UR_GesturingRecognised::AtomData> GesturingRecognisedList;
// BW1W120 00d4eb60 BW1M119 016d4d80
static bool32_t UseFixedGestureScale;
// BW1W120 00d4eb10 BW1M119 01b42890
static GJVector<UR_GesturingRecognised::GRQueueInf*> RecognisedGestures;
// BW1W120 00d4e7c8 BW1M119 01b42540
static DisplayGestureLeash DisplayGestureLeashes[LEASH_TYPE_LAST + 1];
// BW1W120 00d4e898 BW1M119 01b4261c
static SpellSeedGraphic* DisplayGestureSeeds[MAGIC_TYPE_LAST];
// BW1W120 00c02648 BW1M119 016d4d88
static float GestureSparkleAgeScale = 2.0f;
// BW1W120 00c0264c BW1M119 016d4d78
static long GestureFitMaxPasses = 15;
// BW1W120 00c02650 BW1M119 016d4d70
static float GestureFitScaleStep = 0.75f;
// BW1W120 00c02654 BW1M119 016d4cdc
static float DisplayGestureSize = 0.035f;
// BW1W120 00c02658 BW1M119 016d4ce0
static float DisplayGestureGap = 0.005f;
// BW1W120 00c0265c BW1M119 016d4ce4
static float DisplayGestureMargin = 0.015f;
// BW1W120 00c02660 BW1M119 016d4ce8
static float DisplayGestureDurationScale = 2.0f;
// BW1W120 00c02664 BW1M119 016d4cec
static float DisplayGestureDotHalfSize = 0.05f;
// BW1W120 00c02668 BW1M119 016d4cf0
static uint8_t DisplayGestureAlpha = 0xff;
// BW1W120 00c02669 BW1M119 016d4cf1
static uint8_t DisplayGestureDotAlpha = 0x96;
// BW1W120 00c0266c BW1M119 016d4cf4
static float DisplayGestureDotPeak = 1.0f;
// BW1W120 00c02670 BW1M119 016d4cf8
static float DisplayGestureDotOverlap = 0.1f;
// BW1W120 00c02674 BW1M119 016d4cfc
static float DisplayGestureSpriteSize = 0.2f;
// BW1W120 00c02680 BW1M119 0198a12c
static Vertex3D DisplayGestureBackgroundVertices[4] = {
	{0.0f, 0.0f, 0.0f, 1.0f},
	{0.0f, 0.0f, 0.0f, 1.0f},
	{0.0f, 0.0f, 0.0f, 1.0f},
	{0.0f, 0.0f, 0.0f, 1.0f},
};
// BW1W120 00c02700 BW1M119 0198a1ac
static uint16_t DisplayGestureBackgroundIndices[6] = {0, 1, 3, 1, 2, 3};
// BW1W120 00c0270c BW1M119 016d4d5c
static float DisplayGestureBackgroundDepth = 0.999f;

float DisplayGestures::Fade = 1.0f;
float DisplayGestures::FadeInSpeed = 2.0f;
float DisplayGestures::FadeOutSpeed = 2.0f;
// BW1W120 00c0271c BW1M119 016d4d34
static float DisplayGestureCameraHeight = 0.2f;
// BW1W120 00c02720 BW1M119 016d4d31
static bool DisplayGestureBackgroundEnabled = true;
// BW1W120 00c02724 BW1M119 016d4d2c
static float DisplayGestureDepth = 10.0f;
// BW1W120 00c02728 BW1M119 016d4d24
static float DisplayGestureLeashScale = 0.15f;
// BW1W120 00c0272c BW1M119 016d4d1c
static float DisplayGestureSpinRate = 1.0f;
// BW1W120 00c02730 BW1M119 016d4d14
static float DisplayGestureSeedScale = 0.12f;
// BW1W120 00c02734 BW1M119 016d4d04
static float DisplayGestureBibbleScale = 0.1f;
// BW1W120 00c02884 BW1M119 016d4d48
static uint8_t DisplayGestureBandAlpha = 120;
// BW1W120 00c02888 BW1M119 016d4d4c
static float DisplayGestureBandScale = 0.5f;
// BW1W120 00936ac8 BW1M119 0164eeb4
static const float DisplayGestureSpinZRate = 0.79543f;
// BW1W120 00936acc BW1M119 0164eeb0
static const float DisplayGestureSpinXRate = 0.65823f;
// BW1W120 00936774 BW1M119 0164eef0
static const float GestureSheetSampleInterval = 0.03f;
// BW1W120 00d4eafc BW1M119 016d4d68
static float DisplayGestureDotSize = DisplayGestureDotHalfSize + DisplayGestureDotHalfSize;
// BW1W120 00d4eb64 BW1M119 016d4d64
static uint32_t DisplayGestureBackgroundColour;
// BW1W120 00d4eb68 BW1M119 016d4d54
static LH3DMaterial* DisplayGestureBackgroundMaterial;
// BW1W120 00d4eb6c BW1M119 01b4253c
static LH3DMaterial* DisplayGestureSpriteSheetMaterial;
// BW1W120 00d4eb70 BW1M119 01b42538
static LH3DMaterial* DisplayGesturePlainMaterial;
// BW1W120 00d4eb74 BW1M119 016d4d0c
static LH3DObject* DisplayGestureBibble;
// BW1W120 00d4eaf0 BW1M119 01b42874
static LHPoint DisplayGestureSavedPosition;
// BW1W120 00d4eae0 BW1M119 01b42868
static LHPoint DisplayGestureSavedFocus;

LookingForArray DisplayGestures::CurrentLookingFor;

void DistanceIndexedPointArray::Clear()
{
	Points.SetSize(0);
	LastIndex = 0;
	Dirty = false;
}

float DistanceIndexedPointArray::GetTotalDistance()
{
	if (Dirty)
	{
		CalculateDistances();
	}
	if (Points.GetSize() == 0)
	{
		return 0.0f;
	}
	return Points[Points.GetSize() - 1].Distance;
}

void DistanceIndexedPointArray::CalculateDistances()
{
	if (Points.GetSize() == 0)
	{
		return;
	}
	Points[0].Distance = 0.0f;
	for (long i = 1; i < Points.GetSize(); i++)
	{
		Points[i].Distance = (Points[i].Point - Points[i - 1].Point).GetNorme() + Points[i - 1].Distance;
	}
	LastIndex = 0;
	Dirty = false;
}

void DistanceIndexedPointArray::SetPoint(long index, const LHPoint& point)
{
	Points[index].Point = point;
	Dirty = true;
}

void DistanceIndexedPointArray::SetSize(long size)
{
	Points.SetSize(size);
	Dirty = true;
}

void DistanceIndexedPointArray::GetPointAtFraction(float fraction, LHPoint* point)
{
	GetPointAtDistance(fraction * Points[Points.GetSize() - 1].Distance, point);
}

void DistanceIndexedPointArray::GetPointAtDistance(float distance, LHPoint* point)
{
	if (Dirty)
	{
		CalculateDistances();
	}
	if (distance > Points[Points.GetSize() - 1].Distance)
	{
		*point = Points[Points.GetSize() - 1].Point;
		return;
	}
	if (Points[LastIndex].Distance > distance)
	{
		LastIndex = 0;
	}
	if (Points.GetSize() > 2)
	{
		while (distance > Points[LastIndex + 1].Distance)
		{
			LastIndex++;
		}
		if (Points[LastIndex + 1].Distance - Points[LastIndex].Distance != 0.0f)
		{
			float fraction =
				(distance - Points[LastIndex].Distance) / (Points[LastIndex + 1].Distance - Points[LastIndex].Distance);
			*point = (Points[LastIndex + 1].Point - Points[LastIndex].Point) * fraction + Points[LastIndex].Point;
		}
		else
		{
			*point = Points[LastIndex].Point;
		}
	}
	else
	{
		*point = Points[0].Point;
	}
}

void UR_GesturingRecognised::OnClearMap()
{
	for (long i = 0; i < RecognisedGestures.Size; i++)
	{
		if (RecognisedGestures[i] != NULL)
		{
			delete RecognisedGestures[i];
			RecognisedGestures[i] = NULL;
		}
	}
	RecognisedGestures.Clear();
}

void UR_GesturingRecognised::AtomData::Draw()
{
	float       time = GGame::g_game->Paused ? 0.0f : LH3DTech::GetGameTimeInc() * DISPLAY_GESTURE_TIME_SCALE;
	LightSheet& sheet = Sheet;
	sheet.Update(time);
	sheet.Material = GlobalTextures::GetLightSheetMaterial();
	if (LH3DRender::g_started_frame)
	{
		LH3DRender::g_zsorter->NewZObject(&sheet, (LH3DZSorter::DrawCallback)&LightSheet::Draw,
		                                  LH3DTech::GetValueForZSorter(sheet.Centre), 0);
	}
}

void UR_GesturingRecognised::AtomData::DrawLightSheets()
{
	for (AtomData* data = GesturingRecognisedList.First; data != NULL; data = data->Next)
	{
		data->Draw();
	}
}

UR_GesturingRecognised::UR_GesturingRecognised(PersistentOwner* owner) : AtomCreateRule(owner)
{
	LightSheetHeightScale = 1.0f;
	WiggleFreq = 1.0f;
	WiggleMag = 0.1f;
	WiggleSpeed = 0.1f;
	WigglePhaseSpeed = 1.0f;
	WiggleMagY = 0.1f;
	HeightOffset = 0.0f;
	DoTransition = false;
	SpriteCreator = NULL;
	field_0x80 = 0;
	SparkleGroup = -1;
	TimeToIdeal = 8.0f;
	GoToIdeal = true;
	InterpGain = 0.5f;
	DieAge = 3.0f;
	LightSheetDieAge = 2.0f;
	NumAtoms = 20;
	MaxAlpha = 100.0f;
	DispersalTime = 3.0f;
	ExplodePause = 0.2f;
	ExplodeFactor = 10.0f;
	CollectionAlphaPulse = 255;
	CollectionAlphaInit = 50;
	ShrinkTimeAfterDispersal = 2.0f;
	HandPulseDuration = 0.5f;
	field_0x84 = 50;
	field_0x88 = 255;
}

ZR_ChainGesture::ZR_ChainGesture(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags &= ~PSYS_MODIFIER_FLAGS_CREATES_ATOMS;
	AdjustInitialScale = NULL;
	MinEmitDist = 0.0f;
	PredictNextPosition = true;
	DieAge = 1.0f;
	DrawOnFirstUpdate = true;
	InTestMode = false;
}

ZR_ChainGesture::ParentCollectionData::ParentCollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier), Active(false)
{
}

GInterfaceStatus* UR_GesturingRecognised::AtomData::GetLocalStatus() const
{
	if (Gesture == NULL)
	{
		return NULL;
	}
	GInterface*       localInterface = GGame::g_game->MyInterface();
	GInterfaceStatus* status = Gesture->Status;
	if (status != localInterface->status)
	{
		status = NULL;
	}
	return status;
}

UR_GesturingRecognised::AtomData::AtomData(const AtomCollectionModifier* modifier)
	: BaseAtomModifierData(modifier), Previous(NULL), Next(NULL)
{
	GesturingRecognisedList.InsertIntoList(this);
	Gesture = NULL;
	Initialised = false;
	SheetInitialised = false;
	Scale = 1.0f;
}

UR_GesturingRecognised::AtomData::~AtomData()
{
	GInterfaceStatus* status = GetLocalStatus();
	if (status != NULL)
	{
		LH3DComplexObject* shadow = status->GetInterface()->GetRenderHand()->DynamicShadow;
		if (shadow != NULL)
		{
			shadow->SetColorSpecular(shadow->color, 0);
		}
	}
	if (SheetInitialised)
	{
		Sheet.Close();
	}
	if (Gesture != NULL)
	{
		delete Gesture;
		Gesture = NULL;
	}
	GesturingRecognisedList.RemoveFromList(this);
}

void UR_GesturingRecognised::ModifySubCollection(AtomCollection* collection, AtomData* data) const
{
	long        i;
	GRQueueInf* gesture = data->Gesture;
	if (!data->Initialised)
	{
		data->StartAge = collection->GetAge();
		data->Initialised = true;
		gesture->Strokes.CalculateDistances();
		collection->Alpha = (uint8_t)CollectionAlphaInit;
		if (!UseFixedGestureScale)
		{
			data->Scale = gesture->Strokes.GetTotalDistance() * GESTURING_SCALE_PER_DISTANCE;
		}

		LHPoint cameraPos = LH3DTech::g_camera.pos;
		float   height = data->Scale;
		gesture->Strokes.Dirty = true;
		for (i = 0; i < gesture->Strokes.Points.GetSize(); i++)
		{
			LHPoint& point = gesture->Strokes.Points[i].Point;
			LHPoint  toCamera = cameraPos - point;
			float    distance = toCamera.Normalize();
			if (toCamera.y > 0.0f)
			{
				point += toCamera * min(height / toCamera.y, distance * 0.5f);
			}
		}
		gesture->Points.CalculateDistances();
		gesture->Strokes.CalculateDistances();

		ParticleBaseChainCreator* chainCreator = NULL;
		if (SpriteCreator->IsParticleBaseChainCreator())
		{
			chainCreator = (ParticleBaseChainCreator*)SpriteCreator;
			collection->ParticleChain = chainCreator->CreateChain(NumAtoms);
		}
		data->Colour = LH3DColor(gesture->Status->GetPlayer()->GetPlayerColour());
		for (i = 0; i < NumAtoms; i++)
		{
			AtomCore* atom = AtomCore::Create();
			collection->InitNewAtom(atom, -1);
			if (chainCreator != NULL)
			{
				atom->Particle = chainCreator->CreateChainParticle(atom, collection->ParticleChain, i);
			}
			else
			{
				atom->Particle = SpriteCreator->CreateParticle(atom);
			}
			atom->Colour = LH3DColor(data->Colour.r, data->Colour.g, data->Colour.b, atom->Colour.a);
			atom->BaseScale *= data->Scale;
		}
		if (collection->ParentAtom != NULL)
		{
			collection->ParentAtom->Scale *= data->Scale;
		}

		data->Min = data->Max = gesture->Strokes.Points[0].Point;
		for (i = 0; i < gesture->Strokes.Points.GetSize(); i++)
		{
			LHPoint point = gesture->Strokes.Points[i].Point;
			data->Min.x = min(data->Min.x, point.x);
			data->Max.x = max(data->Max.x, point.x);
			data->Min.y = min(data->Min.y, point.y);
			data->Max.y = max(data->Max.y, point.y);
			data->Min.z = min(data->Min.z, point.z);
			data->Max.z = max(data->Max.z, point.z);
		}

		data->Order.SetSize(NumAtoms);
		for (i = 0; i < NumAtoms; i++)
		{
			data->Order[i] = i;
		}
		for (i = 0; i < NumAtoms * 2; i++)
		{
			long a = PSysManager::PSysRand(NumAtoms);
			long b = PSysManager::PSysRand(NumAtoms);
			long swap = data->Order[a];
			data->Order[a] = data->Order[b];
			data->Order[b] = swap;
		}
	}

	float age = collection->GetAge() - data->StartAge;
	float progress = min(age, TimeToIdeal) / TimeToIdeal;
	float eased = (3.0f - (progress + progress)) * progress * progress;
	eased = (eased - progress) * InterpGain + progress;
	float extentX = data->Max.x - data->Min.x;
	float extentZ = data->Max.z - data->Min.z;
	float wiggleScale = ((float)cos(collection->GetAge() * WigglePhaseSpeed) + 1.0f) * 0.5f;
	float fade = progress * MaxAlpha;

	float sinceDispersal = collection->GetAge() - DispersalTime;
	if (sinceDispersal >= 0.0f)
	{
		float shrink = 1.0f - sinceDispersal / ShrinkTimeAfterDispersal;
		CLAMP(shrink, 0.0f, 1.0f);
		wiggleScale *= shrink;
	}

	float sincePulse = collection->GetAge() - PSysHandFX::GetPUPulseDuration();
	if (sincePulse > 0.0f)
	{
		float pulse = 1.0f - sincePulse / PSysHandFX::GetPUPulseDelay();
		CLAMP(pulse, 0.0f, 1.0f);
		collection->Alpha = (uint8_t)(CollectionAlphaPulse * pulse);
		GInterfaceStatus* status = data->GetLocalStatus();
		if (status != NULL)
		{
			LH3DComplexObject* hand = status->GetInterface()->GetRenderHand()->Get3DObject();
			if (hand != NULL)
			{
				LH3DColor colour = data->Colour;
				float     handPulse = 1.0f - sincePulse / HandPulseDuration;
				CLAMP(handPulse, 0.0f, 1.0f);
				uint8_t brightness = (uint8_t)(handPulse * 255.0f);
				colour.a = colour.a * brightness >> 8;
				colour.r = colour.r * brightness >> 8;
				colour.g = colour.g * brightness >> 8;
				colour.b = colour.b * brightness >> 8;
				hand->SetColorSpecular(hand->color, colour.GetColor());
			}
		}
	}

	float step = 1.0f / ((float)collection->Atoms.GetCount() - 1.0f);
	long  index = 0;
	for (AtomCore* atom = collection->Atoms.Head(); atom != NULL; atom = atom->Next)
	{
		float fraction = (float)index * step;

		float startAlpha = 0.0f;
		if (fraction < progress)
		{
			startAlpha = -fade * (fraction / progress) + fade;
		}
		float endAlpha = 0.0f;
		float remaining = 1.0f - fraction;
		if (remaining < progress)
		{
			endAlpha = -fade * (remaining / progress) + fade;
		}
		float alpha = endAlpha + startAlpha;
		CLAMP(alpha, 0.0f, 255.0f);
		atom->SetAlpha((uint8_t)alpha);

		LHPoint position;
		if (DoTransition)
		{
			LHPoint drawn;
			LHPoint ideal;
			data->Gesture->Points.GetPointAtFraction(fraction, &drawn);
			data->Gesture->Strokes.GetPointAtFraction(fraction, &ideal);
			position = drawn + (ideal - drawn) * eased;
		}
		else if (GoToIdeal)
		{
			data->Gesture->Strokes.GetPointAtFraction(fraction, &position);
		}
		else
		{
			data->Gesture->Points.GetPointAtFraction(fraction, &position);
		}

		float   phase = (float)data->Order[index] * step;
		LHPoint wiggle;
		wiggle.x = Noise::VSNoise1To1(phase * WiggleFreq + collection->GetAge() * WiggleSpeed) * extentX * WiggleMag;
		wiggle.z = Noise::VSNoise1To1((phase + GESTURING_WIGGLE_Z_PHASE_OFFSET) * WiggleFreq +
		                              collection->GetAge() * WiggleSpeed) *
		           extentZ * WiggleMag;
		wiggle.y = (Noise::VSNoise1To1((phase + GESTURING_WIGGLE_Y_PHASE_OFFSET) * WiggleFreq +
		                               collection->GetAge() * WiggleSpeed) +
		            1.0f) *
		           0.5f * WiggleMagY * extentZ;
		position += wiggle * wiggleScale;

		atom->Velocity = (position - atom->GetLocalPos()) * PSysManager::OneOverTimeStep;
		atom->SetLocalPos(position);
		index++;
	}
}

void UR_GesturingRecognised::FakeGestureOnLandscape(GESTURE_TYPE gesture, const LHPoint& pos, float scale,
                                                    GInterfaceStatus* status)
{
	if (gesture == GESTURE_TYPE_NONE)
	{
		return;
	}
	AnimatedGesture* animated = AnimatedGestures::GetGesture(gesture);
	long             count = animated->GetNumPoints();
	GJArray<LHPoint> landscape;
	landscape.SetSize(count);
	for (long p = 0; p < count; p++)
	{
		LHPoint point = animated->Points.Data[p];
		point.x = point.x * scale + pos.x;
		point.y = point.y * scale + pos.y;
		point.z = point.z * scale + pos.z;
		point.y = LH3DIsland::GetAltitude(LH3DMapCoords(point.x, point.z));
		landscape.Data[p] = point;
	}
	GRQueueInf* recognised =
		NEW(624) GRQueueInf(status != NULL ? status : GGame::g_game->MyInterface()->GetStatus(), pos);
	recognised->Points.Dirty = true;
	recognised->Strokes.Dirty = true;
	recognised->Strokes.Points.SetSize(FAKE_GESTURE_SAMPLES);
	recognised->Points.Points.SetSize(FAKE_GESTURE_SAMPLES);
	float step = 1.0f / (float)(recognised->Strokes.Points.GetSize() - 1);
	for (long i = 0; i < recognised->Strokes.Points.GetSize(); i++)
	{
		LHPoint& stroke = recognised->Strokes.Points[i].Point;
		float    fraction = (float)i * step;
		if (fraction == 1.0f)
		{
			stroke = landscape.Data[count - 1];
		}
		else
		{
			float position = fraction * (float)(count - 1);
			long  index = (long)position;
			float along = position - (float)index;
			stroke = landscape.Data[index] + (landscape.Data[index + 1] - landscape.Data[index]) * along;
		}
		recognised->Points.Points[i].Point = stroke;
	}
	RecognisedGestures.PushBack(recognised);
}

void GetLandscapePointFromRegion(const LHRegionF* region, const LHPoint* point, LHPoint* landscape_point)
{
	LHCoord screen;
	screen.x = (long)((region->end.x - region->start.x + 1.0f) * point->x + region->start.x);
	screen.y = (long)((region->end.y - region->start.y + 1.0f) * point->z + region->start.y);
	if (LH3DIsland::RayCastFrom2DPoint(screen, &landscape_point->x, &landscape_point->z, false, 0.0f))
	{
		landscape_point->y = LH3DIsland::GetAltitude(LH3DMapCoords(landscape_point->x, landscape_point->z));
	}
	else
	{
		GUtils::SetPointFromScreenPointAndDistance(&screen, GESTURE_FAR_PLANE_DISTANCE, landscape_point);
	}
}

void UR_GesturingRecognised::CopyRecSystemDataToPSys()
{
	GestureSystem* system = GGame::g_game->gesture_system;
	if (system->PointCount < 2)
	{
		return;
	}
	long i;
	long start;
	long end;
	system->CalculateGestureOffsets(GGame::g_game->gesture_system_result, &start, &end);
	GESTURE_TYPE type = (GESTURE_TYPE)GGame::g_game->gesture_system_result->Gesture;
	if (type == GESTURE_TYPE_NONE)
	{
		return;
	}

	GJVector<LHPoint> drawn;
	drawn.Grow(GESTURE_SYSTEM_MAX_SAMPLES);
	drawn.SetSize(0);
	GJVector<LHPoint> landscape;
	landscape.Grow(GESTURE_SYSTEM_MAX_SAMPLES);
	landscape.SetSize(0);

	system->CalculateTransformedRegion(&TransformedRegion, start, end);
	for (i = 0; i < system->PointCount; i++)
	{
		LHPoint* point = system->GetWorldPoint(i);
		if (point != NULL && (fabs(point->x) > GESTURE_POSITION_EPSILON || fabs(point->y) > GESTURE_POSITION_EPSILON ||
		                      fabs(point->z) > GESTURE_POSITION_EPSILON))
		{
			drawn.PushBack(*point);
		}
	}
	if (drawn.Size < 2)
	{
		return;
	}

	AnimatedGesture* animated = AnimatedGestures::GetGesture(type);
	animated->GetUnitSquareRegion(&TransformedRegion);

	LHPoint focus;
	GGame::g_game->GetCamera()->GetFocusVector(focus);
	focus.y = 0.0f;
	if (focus.x * focus.x + focus.z * focus.z < GESTURE_FIT_MIN_FACING)
	{
		focus = LHPoint(1.0f, 0.0f, 0.0f);
	}
	float   inverseLength = InverseSquareRoot(focus.x * focus.x + focus.y * focus.y + focus.z * focus.z);
	LHPoint forward(focus.x * inverseLength, focus.y * inverseLength, focus.z * inverseLength);
	LHPoint right(forward.z, 0.0f, -forward.x);

	float scale = 1.0f;
	long  pass = 0;
	float aspect;
	for (;;)
	{
		pass++;
		landscape.SetSize(0);
		aspect = 1.0f;
		long count = animated->GetNumPoints();
		for (i = 0; i < count; i++)
		{
			LHPoint point = animated->Points.Data[i];
			point.z = (point.z - 0.5f) * scale + 0.5f;
			LHPoint onLandscape;
			GetLandscapePointFromRegion(&TransformedRegion, &point, &onLandscape);
			landscape.PushBack(onLandscape);
		}

		float minRight = ANIMATED_GESTURE_BOUNDS_LIMIT;
		float maxRight = -ANIMATED_GESTURE_BOUNDS_LIMIT;
		float minForward = ANIMATED_GESTURE_BOUNDS_LIMIT;
		float maxForward = -ANIMATED_GESTURE_BOUNDS_LIMIT;
		for (i = 0; i < landscape.Size; i++)
		{
			const LHPoint& point = landscape.Data[i];
			float          across = right.x * point.x + right.z * point.z;
			float          along = forward.z * point.z + forward.x * point.x + forward.y * point.y;
			minRight = min(across, minRight);
			maxRight = max(across, maxRight);
			minForward = min(along, minForward);
			maxForward = max(along, maxForward);
		}
		float width = (float)fabs(maxRight - minRight);
		if (width > 0.0f)
		{
			aspect = (float)fabs(maxForward - minForward) / width;
		}
		scale *= GestureFitScaleStep;
		if (pass >= GestureFitMaxPasses || !(aspect > GESTURE_FIT_MAX_ASPECT))
		{
			break;
		}
	}

	GRQueueInf* recognised = NEW(802)
		GRQueueInf(GGame::g_game->MyInterface()->status, GGame::g_game->MyInterface()->status->ReportedHandPos);
	recognised->Points.Dirty = true;
	recognised->Strokes.Dirty = true;
	recognised->Points.SetSize(drawn.Size);
	for (i = 0; i < drawn.Size; i++)
	{
		recognised->Points.Points[i].Point = drawn.Data[i];
	}
	recognised->Strokes.SetSize(recognised->Points.Points.GetSize());
	float step = 1.0f / ((float)recognised->Strokes.Points.GetSize() - 1.0f);
	for (i = 0; i < recognised->Strokes.Points.GetSize(); i++)
	{
		LHPoint& stroke = recognised->Strokes.Points[i].Point;
		float    fraction = (float)i * step;
		if (fraction == 1.0f)
		{
			stroke = landscape.Data[landscape.Size - 1];
		}
		else
		{
			float position = fraction * ((float)landscape.Size - 1.0f);
			long  index = (long)position;
			float remainder = position - (float)index;
			stroke = landscape.Data[index] + (landscape.Data[index + 1] - landscape.Data[index]) * remainder;
		}
	}
	RecognisedGestures.PushBack(recognised);
}

bool UR_GesturingRecognised::ModifyAtomCollection(AtomCollection* collection) const
{
	if (RecognisedGestures.Size > 0)
	{
		if (PCreator == NULL)
		{
			return false;
		}
		AtomCore* created = AtomCore::Create();
		collection->InitNewAtom(created, NextGroups);
		AtomData* data;
		created->GetModifierData(this, data);
		RecognisedGestures.Pop(&data->Gesture);
		created->Particle = PCreator->CreateParticle(created);
		if (data->GetLocalStatus() != NULL)
		{
			GAudio* audio = GGlobal::Global.audio;
			audio->PlaySoundEffect(NULL, LH_SAMPLE_G_SPELLGESTURERECOGNISE, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false,
			                       false, AUDIO_SFX_BANK_TYPE_IN_GAME);
		}
		else
		{
			GAudio*              audio = GGlobal::Global.audio;
			LH_SamplePlayOptions options;
			options.Bank = audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
			options.Positional = true;
			options.Follow = false;
			options.AttachedObject = data;
			options.SampleNumber = LH_SAMPLE_G_SPELLGESTURERECOGNISE;
			options.XPos = data->Gesture->Position.x;
			options.YPos = data->Gesture->Position.y;
			options.ZPos = data->Gesture->Position.z;
			audio->PlaySoundEffect(&options);
		}
	}

	AtomCore* next;
	AtomCore* old;
	for (old = collection->Atoms.First; old != NULL; old = next)
	{
		next = old->Next;
		if (!(old->GetAtomAge() <= DieAge))
		{
			collection->DeleteFromAtomList(old);
		}
	}

	AtomCore* atom;
	for (atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
	{
		AtomData* data;
		atom->GetModifierData(this, data);
		for (AtomCollection* sub = atom->SubCollections.First; sub != NULL; sub = sub->Next)
		{
			if (sub->Group == SparkleGroup && data->Initialised)
			{
				float age = atom->GetAtomAge() / GestureSparkleAgeScale;
				float along = (float)fmod(age, GESTURING_SPARKLE_PATH_PERIOD);
				data->Gesture->Strokes.GetPointAtFraction(along, &atom->LocalPos);
				float remaining = DieAge - atom->GetAtomAge();
				if (remaining < GESTURING_SPARKLE_FADE_SECONDS)
				{
					float scaled = remaining * GESTURING_SPARKLE_ALPHA_SCALE;
					CLAMP(scaled, 0.0f, 255.0f);
					uint8_t alpha = (uint8_t)(long)scaled;
					atom->SetAlpha(alpha);
					sub->Alpha = alpha;
				}
			}
			else
			{
				ModifySubCollection(sub, data);
			}
		}

		if (!data->SheetInitialised)
		{
			data->SheetInitialised = true;
			data->Sheet.Init(GESTURING_SHEET_POINT_COUNT);
			for (long p = 0; p < GESTURING_SHEET_POINT_COUNT; p++)
			{
				LHPoint point;
				data->Gesture->Strokes.GetPointAtFraction((float)p * GESTURING_SHEET_POINT_STEP, &point);
				data->Sheet.Points[p] = point;
			}
			data->Sheet.Colour = data->Colour.GetColor() & LH3D_COLOR_RGB_MASK;
			data->Sheet.WaveHeight = data->Scale * LightSheetHeightScale;
			data->Sheet.SampleInterval = GestureSheetSampleInterval;
		}
		float dying = atom->GetAtomAge() / LightSheetDieAge;
		CLAMP(dying, 0.0f, 1.0f);
		float swing = dying + dying - 1.0f;
		data->Sheet.PulseLevel = 1.0f - swing * swing;
	}
	return true;
}

ZR_ChainGesture::AtomData::AtomData(const AtomCollectionModifier* modifier) : BaseAtomModifierData(modifier)
{
	LinksEmitted = 0.0f;
	Progress = 0.0f;
	FirstUpdate = true;
	Emitting = true;
}

bool ZR_ChainGesture::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	ParentCollectionData* parent;
	collection->GetModifierData(this, parent);
	bool          wasActive = parent->Active;
	unsigned long enabled = PSYS_MANAGER_STATE_ENABLED;
	parent->Active = InTestMode || collection->Manager->IsInState(enabled);
	if (wasActive != parent->Active && !wasActive)
	{
		while (collection->Atoms.First != NULL)
		{
			collection->DeleteFromAtomList(collection->Atoms.First);
		}
		AtomCore* atom = AtomCore::Create();
		atom->Particle = PCreator->CreateParticle(atom);
		collection->InitNewAtom(atom, NextGroups);
	}
	AtomCore* next;
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = next)
	{
		next = atom->Next;
		AtomData* data;
		atom->GetModifierData(this, data);
		if (!data->Emitting)
		{
			if (atom->GetAtomAge() - data->InactiveSince > ZR_CHAIN_GESTURE_FADE_SECONDS)
			{
				collection->DeleteFromAtomList(atom);
				continue;
			}
		}
		else
		{
			if (!parent->Active)
			{
				data->Emitting = false;
				data->InactiveSince = atom->GetAtomAge();
			}
			if (data->Emitting)
			{
				if (atom->SubCollections.First == NULL)
				{
					return false;
				}
				ModifySubCollection(data, atom->SubCollections.First, atom->LocalPos);
			}
		}
	}
	return true;
}

void ZR_ChainGesture::ModifySubCollection(AtomData* data, AtomCollection* collection, const LHPoint& pos) const
{
	if (collection->Atoms.Count == 0)
	{
		return;
	}
	if (data->FirstUpdate)
	{
		data->LinkPosition = pos;
		data->LastPosition = pos;
		for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
		{
			atom->LocalPos = pos;
			atom->Scale = 0.0f;
		}
	}
	float initialScale = AdjustInitialScale != NULL ? AdjustInitialScale->GetValue() : 1.0f;

	float previousProgress = data->Progress;
	float maxMoved = (float)collection->Atoms.Count / DieAge * PSysManager::TimeStep;
	float moved;
	if (data->LinksEmitted == 0.0f)
	{
		moved = 1.0f;
	}
	else
	{
		moved = (data->LinkPosition - pos).GetNorme() / MinEmitDist;
	}
	moved = min(maxMoved, moved);
	if (!data->Emitting)
	{
		moved = 0.0f;
	}
	data->Progress = moved + data->Progress;
	float progress = data->Progress;

	while (progress - 1.0f > data->LinksEmitted)
	{
		data->LinksEmitted += 1.0f;

		LHPoint previousPos;
		float   previousAge;
		float   previousScale;
		long    index = 0;
		for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
		{
			LHPoint atomPos = atom->LocalPos;
			float   atomAge = atom->GetAtomAge();
			float   atomScale = atom->BaseScale;
			if (index != 0)
			{
				atom->LocalPos = previousPos;
				atom->SetAtomAge(previousAge);
				atom->BaseScale = previousScale;
			}
			previousPos = atomPos;
			previousAge = atomAge;
			previousScale = atomScale;
			index++;
		}

		AtomCore* first = collection->Atoms.First;
		if (first == NULL)
		{
			return;
		}
		LHPoint newPos;
		if (progress == previousProgress)
		{
			newPos = pos;
		}
		else
		{
			float fraction = (data->LinksEmitted - previousProgress) / (progress - previousProgress);
			newPos = data->LastPosition + (pos - data->LastPosition) * fraction;
			first->SetAtomAge(PSysManager::TimeStep * fraction);
		}
		first->LocalPos = newPos;
		data->LinkPosition = newPos;
		first->BaseScale = initialScale;
		first->Scale = 1.0f;
	}
	data->FirstUpdate = false;
	data->LastPosition = pos;
}

void DisplayGesture::DrawBackground()
{
	DisplayGestureBackgroundVertices[0].x = TopLeft.x;
	DisplayGestureBackgroundVertices[0].y = TopLeft.y;
	DisplayGestureBackgroundVertices[1].x = BottomRight.x;
	DisplayGestureBackgroundVertices[1].y = TopLeft.y;
	DisplayGestureBackgroundVertices[2].x = BottomRight.x;
	DisplayGestureBackgroundVertices[2].y = TopLeft.y * 2.0f - BottomRight.y;
	DisplayGestureBackgroundVertices[3].x = TopLeft.x;
	DisplayGestureBackgroundVertices[3].y = TopLeft.y * 2.0f - BottomRight.y;
	DisplayGestureBackgroundVertices[0].z = DisplayGestureBackgroundDepth;
	DisplayGestureBackgroundVertices[0].rhw = 1.0f - DisplayGestureBackgroundDepth;
	DisplayGestureBackgroundVertices[0].color = DisplayGestureBackgroundColour;
	DisplayGestureBackgroundVertices[1].z = DisplayGestureBackgroundDepth;
	DisplayGestureBackgroundVertices[1].rhw = 1.0f - DisplayGestureBackgroundDepth;
	DisplayGestureBackgroundVertices[1].color = DisplayGestureBackgroundColour;
	DisplayGestureBackgroundVertices[2].z = DisplayGestureBackgroundDepth;
	DisplayGestureBackgroundVertices[2].rhw = 1.0f - DisplayGestureBackgroundDepth;
	DisplayGestureBackgroundVertices[2].color = DisplayGestureBackgroundColour;
	DisplayGestureBackgroundVertices[3].z = DisplayGestureBackgroundDepth;
	DisplayGestureBackgroundVertices[3].rhw = 1.0f - DisplayGestureBackgroundDepth;
	DisplayGestureBackgroundVertices[3].color = DisplayGestureBackgroundColour;
	if (DisplayGestureBackgroundMaterial == NULL)
	{
		DisplayGestureBackgroundMaterial =
			LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_CHROMA_JUST_Z, NULL);
		DisplayGestureBackgroundMaterial->Flags |= LH3DMaterial::FLAG_DOUBLE_SIDED;
	}
	LH3DRender::SetMaterial(DisplayGestureBackgroundMaterial, 0);
	unsigned long zFunc;
	LH3DRender::GetRenderState(D3DRENDERSTATE_ZFUNC, zFunc);
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
	DrawAndClip2D(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, DisplayGestureBackgroundVertices,
	              ARRAY_SIZE(DisplayGestureBackgroundVertices), (unsigned short*)DisplayGestureBackgroundIndices,
	              ARRAY_SIZE(DisplayGestureBackgroundIndices));
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, zFunc);
}

void DisplayGestures::OnClearMap()
{
	ClearGestures();
	for (long i = 0; i < LEASH_TYPE_LAST + 1; i++)
	{
		if (DisplayGestureLeashes[i].Object != NULL)
		{
			DisplayGestureLeashes[i].Object->Release();
			DisplayGestureLeashes[i].Object = NULL;
		}
	}
	for (i = 0; i < MAGIC_TYPE_LAST; i++)
	{
		if (DisplayGestureSeeds[i] != NULL)
		{
			DisplayGestureSeeds[i]->ToBeDeleted(false);
			DisplayGestureSeeds[i] = NULL;
		}
	}
}

void DisplayGestures::AddDrawingAll()
{
	if (GGame::g_game->help_system != NULL)
	{
		if (Fade > 0.0f && GGame::g_game->help_system->IsHelpTextBeingDrawn())
		{
			Fade -= LH3DTech::GetGameTimeInc() * FadeOutSpeed * DISPLAY_GESTURE_TIME_SCALE;
			Fade = max(Fade, 0.0f);
		}
		else if (Fade < 1.0f && !GGame::g_game->help_system->IsHelpTextBeingDrawn())
		{
			Fade += LH3DTech::GetGameTimeInc() * FadeInSpeed * DISPLAY_GESTURE_TIME_SCALE;
			Fade = min(Fade, 1.0f);
		}
	}
	if (Fade == 0.0f)
	{
		return;
	}
	for (long i = 0; i < Gestures.Size; i++)
	{
		LH3DRender::g_zsorter->NewZObject(Gestures.Data[i], (LH3DZSorter::DrawCallback)&DisplayGesture::Draw, 0.0f, 0);
	}
}

// BW1W120 inlined BW1M119 01414280
static inline void AddGestureAt(GJVector<DisplayGesture*>& gestures, long index, DisplayGesture* const& gesture)
{
	gestures.Grow(gestures.Size + 1);
	if (gestures.Size == index)
	{
		gestures.MemoryAllocator.Construct(&gestures.Data[gestures.Size], gesture);
	}
	else
	{
		gestures.MemoryAllocator.Construct(&gestures.Data[gestures.Size], gestures.Data[gestures.Size - 1]);
		for (DisplayGesture** entry = &gestures.Data[gestures.Size - 2]; entry >= &gestures.Data[index]; entry--)
		{
			entry[1] = *entry;
		}
		gestures.Data[index] = gesture;
	}
	gestures.Size++;
}

void DisplayGestures::SetLookingFor(const LookingForArray& looking_for)
{
	if (!(CurrentLookingFor != looking_for))
	{
		return;
	}
	ClearGestures();
	for (long i = 0; i < GESTURE_TYPE_LAST; i++)
	{
		CurrentLookingFor.Gestures[i] = looking_for.Gestures[i];
	}
	for (long type = 0; type < GESTURE_TYPE_LAST; type++)
	{
		const LookingFor& lookingFor = looking_for.Gestures[type];
		if (lookingFor.Order != GESTURE_DISPLAY_ORDER_NONE)
		{
			long position;
			for (position = 0; position < Gestures.GetSize(); position++)
			{
				if (Gestures[position]->Order <= lookingFor.Order)
				{
					break;
				}
			}
			DisplayGesture* gesture = NEW(1296) DisplayGesture();
			gesture->Init(position, (GESTURE_TYPE)type, lookingFor.Order, lookingFor.SpellSeedType,
			              lookingFor.PowerUpType, lookingFor.LeashType);
			AddGestureAt(Gestures, position, gesture);
		}
	}
	UpdateIndices();
}

void DisplayGestures::UpdateIndices()
{
	for (long i = 0; i < Gestures.GetSize(); i++)
	{
		Gestures[i]->SetIndex(i);
	}
}

void DisplayGestures::ClearGestures()
{
	for (long i = 0; i < Gestures.Size; i++)
	{
		delete Gestures.Data[i];
	}
	Gestures.SetSize(0);
	CurrentLookingFor.SetToZero();
}

void DisplayGesture::GetRectangle(long index, LHPoint* top_left, LHPoint* bottom_right)
{
	top_left->x =
		(1.0f - ((DisplayGestureSize + DisplayGestureGap) * index + DisplayGestureSize + DisplayGestureMargin)) *
		LHSys::TheSystem.screen.width;
	bottom_right->x = (1.0f - ((DisplayGestureSize + DisplayGestureGap) * index + DisplayGestureMargin)) *
	                  LHSys::TheSystem.screen.width;
	top_left->y = LHSys::TheSystem.screen.height - LHSys::TheSystem.screen.width * DisplayGestureSize;
	bottom_right->y = LHSys::TheSystem.screen.height;
	top_left->z = 0.0f;
	bottom_right->z = 0.0f;
}

DisplayGesture::DisplayGesture()
{
	field_0x0 = 0;
	field_0x4 = 0;
	Leash = LEASH_TYPE_NONE;
	DotSprite = SpriteBank::CreateSprite(false);
	if (DisplayGestureSpriteSheetMaterial == NULL)
	{
		DisplayGestureSpriteSheetMaterial =
			LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ,
		                               GJUtils::CreateSharedTexture(DISPLAY_GESTURE_SPRITE_SHEET));
		DisplayGesturePlainMaterial =
			LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_SMOOTH_ALPHA, NULL);
	}
	DotSprite->Frame = DISPLAY_GESTURE_DOT_FRAME;
	Colour = GGame::g_game->MyPlayer()->GetPlayerColour() & LH3D_COLOR_RGB_MASK;
	Colour |= DisplayGestureAlpha << 24;
	DotColour = (DisplayGestureDotAlpha << 24) | LH3D_COLOR_RGB_MASK;
	Order = GESTURE_DISPLAY_ORDER_NONE;
}

DisplayGesture::~DisplayGesture()
{
	if (DotSprite != NULL)
	{
		SpriteBank::ReleaseSprite(DotSprite);
		DotSprite = NULL;
	}
	if (GestureSprite != NULL)
	{
		SpriteBank::ReleaseSprite(GestureSprite);
		GestureSprite = NULL;
	}
}

void DisplayGesture::SetIndex(long index)
{
	Index = index;
	GetRectangle(index, &TopLeft, &BottomRight);
}

void DisplayGesture::Init(long index, GESTURE_TYPE type, GESTURE_DISPLAY_ORDER order, SPELL_SEED_TYPE spell_seed,
                          POWER_UP_TYPE power_up, LEASH_TYPE leash)
{
	SpellSeed = spell_seed;
	Leash = leash;
	Type = type;
	PowerUp = power_up;
	Order = order;
	SetIndex(index);
	Gesture = AnimatedGestures::GetGesture(type);
	GestureSprite = SpriteBank::CreateSprite(false);
	long offset;
	GestureMaterial = GlobalTextures::GetGestureMaterialAndOffset(type, &offset);
	GestureSprite->SetOffset(offset);
	GestureSprite->FramesPerRow = DISPLAY_GESTURE_FRAMES_PER_ROW;
	Duration = AnimatedGestures::RelativeTotalDistance(type) * DisplayGestureDurationScale;
	Phase = 0.0f;
	Time = 0.0f;
}

void DisplayGesture::GetScreenPoint(const LHPoint& fraction, LHPoint* point)
{
	point->x = (BottomRight.x - TopLeft.x) * fraction.x + TopLeft.x;
	point->y = (BottomRight.y - TopLeft.y) * fraction.z + TopLeft.y;
	LH3DTech::Get3DPointFromScreen(LHCoord((long)point->x, (long)point->y), *point, 10.0f);
}

void DisplayGesture::Draw()
{
	if (Gesture->GetNumPoints() == 0)
	{
		return;
	}
	DrawSpellSeedOrLeash(SpellSeed, Leash);
	LHPoint centre(0.5f, 0.5f, 0.5f);
	GetScreenPoint(centre, &GestureSprite->pos);
	GestureSprite->Size = DisplayGestureSpriteSize;
	uint8_t alpha = (uint8_t)(long)(DisplayGestures::Fade * 255.0f);
	GestureSprite->colour = LH3DColor(LH3D_SCALE_COLOR_AND_ALPHA(Colour, alpha));
	LH3DRender::SetMaterial(GestureMaterial, 0);
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, false);
	GestureSprite->Draw();
	LH3DRender::SetMaterial(DisplayGestureSpriteSheetMaterial, 0);
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, false);

	float seconds = LH3DTech::GetGameTimeInc() * DISPLAY_GESTURE_TIME_SCALE;
	Time += seconds;
	Phase += seconds / Duration;
	if (Phase > 1.0f)
	{
		Phase -= 1.0f - DisplayGestureDotOverlap;
	}
	Phase = fmodf(Phase, 1.0f);
	DrawDot(Phase);
	if (1.0f - DisplayGestureDotOverlap < Phase)
	{
		DrawDot(Phase - (1.0f - DisplayGestureDotOverlap));
	}
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
}

void __fastcall SetDisplayGestureCamera(float distance)
{
	LHPoint position(0.0f, DisplayGestureCameraHeight * distance, 0.0f);
	DisplayGestureSavedPosition = LH3DTech::g_camera.pos;
	DisplayGestureSavedFocus = LH3DTech::g_camera.foc;
	LH3DTech::UpdateCamera(position, LHPoint(0.0f, 0.0f, distance));
}

void RestoreDisplayGestureCamera()
{
	LH3DTech::UpdateCamera(DisplayGestureSavedPosition, DisplayGestureSavedFocus);
}

void DisplayGesture::DrawSpellSeedOrLeash(SPELL_SEED_TYPE spell_seed, LEASH_TYPE leash)
{
	if (Order == GESTURE_DISPLAY_ORDER_SECOND_SPELL_SELECTION)
	{
		spell_seed = SPELL_SEED_TYPE_CREATURE_SPELL_HUNGRY;
	}
	if (DisplayGestureBackgroundEnabled)
	{
		DrawBackground();
	}
	LHPoint sun = LH3DTech::g_sun_light;
	LH3DTech::SetSun(sun);
	LH3DIcon::g_offset_x = (BottomRight.x + TopLeft.x) * 0.5f - (float)(LH3DTech::g_info_transform.resolution.x / 2);
	LH3DIcon::g_b_activated = true;
	LH3DIcon::g_offset_y =
		(TopLeft.y - BottomRight.y) * 0.5f + TopLeft.y - (float)(LH3DTech::g_info_transform.resolution.y / 2);

	SetDisplayGestureCamera(DisplayGestureDepth);

	LHMatrix matrix;
	matrix.SetIdentity();
	matrix.GetPos() = LHPoint(0.0f, 0.0f, DisplayGestureDepth);
	uint32_t alpha = (uint8_t)(long)(DisplayGestures::Fade * 255.0f);
	if (leash != LEASH_TYPE_NONE)
	{
		DisplayGestureLeash& slot = DisplayGestureLeashes[leash];
		if (slot.Object == NULL)
		{
			slot.Object = LH3DObject::Create(LH3DObject::STATIC);
			slot.Object->SetMesh(TempleLeash::GetCollarMesh(leash), NULL, NULL);
			slot.Object->SetAnimatedUV(0.0f, leash == LEASH_TYPE_EVIL
			                                     ? DISPLAY_GESTURE_FIRST_LEASH_UV
			                                     : (leash - LEASH_TYPE_EVIL) * DISPLAY_GESTURE_LEASH_UV_STEP);
			slot.Spin.SetIdentity();
		}
		float spin = leash * DISPLAY_GESTURE_SPIN_FALLOFF;
		float seconds = LH3DTech::GetGameTimeInc() * DISPLAY_GESTURE_TIME_SCALE;
		float rate = (spin + 1.0f) * DisplayGestureSpinRate;
		slot.Spin.RotateX((1.0f - spin) * DisplayGestureSpinRate * DisplayGestureSpinXRate * seconds);
		slot.Spin.RotateY(seconds * rate);
		slot.Spin.RotateZ((1.0f - leash * DISPLAY_GESTURE_SPIN_Z_FALLOFF) * rate * DisplayGestureSpinZRate * seconds);
		matrix.ScaleMatrixOnly(DisplayGestureLeashScale);
		slot.Object->matrix = matrix;
		slot.Object->scale = DisplayGestureLeashScale;
		slot.Object->matrix.PreMultiply(slot.Spin);
		slot.Object->color = (alpha << 24) | LH3D_COLOR_RGB_MASK;
		slot.Object->Draw();
	}
	else if (spell_seed != SPELL_SEED_TYPE_NONE)
	{
		MAGIC_TYPE magic = GSpellSeedInfo::Infos[spell_seed].GetMagicTypeFromPULevel(PowerUp);
		if (DisplayGestureSeeds[magic] == NULL)
		{
			MapCoords coords(LHPoint(0.0f, 0.0f, 0.0f));
			DisplayGestureSeeds[magic] =
				SpellSeedGraphic::Create(coords, spell_seed, GGame::g_game->MyPlayer(), 1.0f, PowerUp);
			DisplayGestureSeeds[magic]->SetAutoUpdate(false);
			DisplayGestureSeeds[magic]->BandScale = DisplayGestureBandScale;
			DisplayGestureSeeds[magic]->BandAlpha = DisplayGestureBandAlpha;
		}
		SpellSeedGraphic* graphic = DisplayGestureSeeds[magic];
		matrix.ScaleMatrixOnly(DisplayGestureSeedScale);
		graphic->DrawUpdateAtPos(matrix, DisplayGestureSeedScale);
		graphic->DrawSpellGraphic(NULL, true, false, alpha);
	}
	else if (Order == GESTURE_DISPLAY_ORDER_FIRST_SPELL_SELECTION)
	{
		if (DisplayGestureBibble == NULL)
		{
			DisplayGestureBibble = LH3DObject::Create(LH3DObject::STATIC);
			MaterialProperties properties = {true, true, false, true, true};
			DisplayGestureBibble->SetMesh(GJUtils::GetSharedMesh(DISPLAY_GESTURE_BIBBLE_MESH, properties), NULL, NULL);
			DisplayGestureBibble->SetNeedSorting(true);
			DisplayGestureBibble->SetCastDynamicShadow(false);
			DisplayGestureBibble->SetShadowOnTexture(false);
		}
		matrix.ScaleMatrixOnly(DisplayGestureBibbleScale);
		matrix.RotateX(HALF_PI_F);
		DisplayGestureBibble->scale = DisplayGestureBibbleScale;
		DisplayGestureBibble->matrix = matrix;
		DisplayGestureBibble->color = (alpha << 24) | LH3D_COLOR_RGB_MASK;
		DisplayGestureBibble->DrawWithClipping();
	}
	LH3DIcon::g_b_activated = false;
	LH3DTech::SetSun(sun);
	RestoreDisplayGestureCamera();
}

void DisplayGesture::DrawDot(float phase)
{
	float centred = phase + phase - 1.0f;
	float visibility = DisplayGestureDotPeak - centred * centred;
	visibility = min(1.0f, visibility);
	float alpha = visibility * DisplayGestures::Fade * 255.0f;
	DotSprite->colour = LH3DColor(LH3D_SCALE_COLOR(DotColour, FloatToInt(alpha)));
	LHPoint point;
	Gesture->GetPointAtFrac(phase, &point);
	LHPoint screenPoint;
	GetScreenPoint(point, &screenPoint);
	DotSprite->Size = DisplayGestureDotSize;
	DotSprite->pos = screenPoint;
	DotSprite->Draw();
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

long AnimatedGesture::GetNumPoints() const
{
	return Points.GetSize();
}

void AnimatedGesture::GetUnitSquareRegion(LHRegionF* region)
{
	LHCoordF centre;
	LHCoordF half;
	centre.x = (region->start.x + region->end.x) * 0.5f;
	half.x = (region->end.x - region->start.x) * 0.5f;
	centre.y = (region->start.y + region->end.y) * 0.5f;
	half.y = (region->end.y - region->start.y) * 0.5f;
	half.y /= MaxZ - MinZ;
	half.x /= MaxX - MinX;
	region->start.Set(centre.x - half.x, centre.y - half.y);
	region->end.Set(centre.x + half.x, centre.y + half.y);
}

void AnimatedGesture::GetPointAtFrac(float frac, LHPoint* point)
{
	if (frac < 0.0f || frac > 1.0f)
	{
		frac = CLAMPED(frac, 0.0f, 1.0f);
	}
	if (frac == 1.0f)
	{
		*point = Points[Points.GetSize() - 1];
		return;
	}
	float          position = ((float)Points.GetSize() - 1.0f) * frac;
	long           index = (long)position;
	float          along = position - (float)index;
	const LHPoint& from = Points[index];
	const LHPoint& to = Points[index + 1];
	*point = (to - from) * along + from;
}

void AnimatedGesture::LoadFromFile(GESTURE_TYPE type)
{
	if (type == GESTURE_TYPE_NONE)
	{
		return;
	}
	char     path[200];
	uint32_t length = 0;
	for (;;)
	{
		strcpy(path, ANIMATED_GESTURE_PATH_PREFIX);
		strcat(path, LHSPrintf(ANIMATED_GESTURE_PATH_SUFFIX, (int)type));
		LHFileLength(path, &length);
		if (length != 0)
		{
			break;
		}
		if (type == GESTURE_TYPE_CIRCLE)
		{
			return;
		}
		type = GESTURE_TYPE_CIRCLE;
	}

	void* data = LH3DMem::Alloc(length);
	LHLoadData(path, data, length, NULL);
	LH3DCamera* camera = LH3DCamera::Create(data);
	LH3DMem::Free(data);

	MaxX = -ANIMATED_GESTURE_BOUNDS_LIMIT;
	MinX = ANIMATED_GESTURE_BOUNDS_LIMIT;
	MaxZ = -ANIMATED_GESTURE_BOUNDS_LIMIT;
	MinZ = ANIMATED_GESTURE_BOUNDS_LIMIT;
	DistanceIndexedPointArray pointsByDistance;
	pointsByDistance.Clear();
	pointsByDistance.SetSize(camera->NumKeys);
	for (unsigned long i = 0; i < camera->NumKeys; i++)
	{
		const LHPoint& position = camera->Keys[i].Position;
		LHPoint        point((position.x + ANIMATED_GESTURE_PATH_CENTRE) * ANIMATED_GESTURE_PATH_SCALE, position.y,
		                     (ANIMATED_GESTURE_PATH_CENTRE - position.z) * ANIMATED_GESTURE_PATH_SCALE);
		pointsByDistance.SetPoint(i, point);
		MaxX = max(point.x, MaxX);
		MinX = min(point.x, MinX);
		MaxZ = max(point.z, MaxZ);
		MinZ = min(point.z, MinZ);
	}
	AspectRatio = 1.0f;
	if (MaxZ - MinZ > ANIMATED_GESTURE_MIN_HEIGHT)
	{
		AspectRatio = (MaxX - MinX) / (MaxZ - MinZ);
	}

	pointsByDistance.CalculateDistances();
	float step = 1.0f / (float)(long)camera->NumKeys;
	Points.SetSize(camera->NumKeys);
	for (i = 0; i < camera->NumKeys; i++)
	{
		pointsByDistance.GetPointAtFraction((float)(long)i * step, &Points[i]);
	}
	TotalDistance = pointsByDistance.GetTotalDistance();
	if (camera != NULL)
	{
		camera->Release();
	}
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
