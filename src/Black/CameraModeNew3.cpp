#include <float.h>  /* For _isnan */
#include <math.h>   /* For fabs, sin, cos, sqrt */
#include <string.h> /* For memset */

#include "GameTimeConstants.h"
#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "CameraModeNew3.h"

#include <Lionhead/LH3DLib/development/LH3DAtmos.h>         /* For LH3DAtmos::mat0 */
#include <Lionhead/LH3DLib/development/LH3DCameraChecker.h> /* For LH3DCameraChecker::Create */
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h> /* For LH3DComplexObject */
#include <Lionhead/LH3DLib/development/LH3DHair.h>          /* For AMat */
#include <Lionhead/LH3DLib/development/LH3DIsland.h>        /* For LH3DIsland::GetAltitude */
#include <Lionhead/LH3DLib/development/LH3DLandscape.h>     /* For LHPoint::SetToLandAltitude */
#include <Lionhead/LH3DLib/development/LH3DLine.h>          /* For LH3DLine */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For atan360 */
#include <Lionhead/LH3DLib/development/LH3DRender.h>        /* For LH3DRender */
#include <Lionhead/LH3DLib/development/LH3DSprite.h>        /* For struct LH3DSprite */
#include <Lionhead/LH3DLib/development/LH3DTech.h>          /* For LH3DTech */
#include <Lionhead/LH3DLib/development/LH3DTexture.h>       /* For LH3DTexture::Create */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>                 /* For LHSys */
#include <Lionhead/LH3DLib/development/LH3DMapCoords.h>     /* For struct LH3DMapCoords */
#include <Lionhead/LHFile/ver3.0/LHFile.h>                  /* For class LHFile */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For operator new(size_t, const char*, uint32_t) */

#include "Arena.h"
#include "Camera.h"
#include "CameraExclusion.h"
#include "CameraModeFollow.h"
#include "ColourConstants.h" /* For White */
#include "camerahelp.h"
#include "Creature.h"
#include "CreatureMorph.h"
#include "CreaturePhysical.h"
#include "ControlMap.h"
#include "Game.h"
#include "GameOSFile.h"
#include "Global.h"
#include "Audio.h"
#include "HelpProfile.h"
#include "HelpText.h"
#include "InterfaceStatus.h"
#include "SoundGuidance.h" /* For GGuidance::HelpSpritesCreatureFight */
#include <Lionhead/LH3DLib/development/LightSheet.h>
#include "CameraModeScript.h"
#include "ControlHand.h"
#include "HelpSystem.h"
#include "Interface.h"
#include "Landscape.h"
#include "Object.h"
#include "SpecialVillager.h"
#include "Temple.h"
#include "alexmfc.h"              /* For struct SetupBox */
#include "CreatureStatsDisplay.h" /* For DrawCreatureFightStats */
#if defined(VERSION_BW1W130) || defined(VERSION_BW1WCI)
#include "Script.h"
#endif
#ifdef VERSION_BW1W130
#include <P5/P5dll.h>
#include <P5/P5Bend.h>
#include <P5/P5Motion.h>
#endif

#if defined(VERSION_BW1W100)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) - ((line) < 2000 ? 1 : 21))
#endif

// BW1W120 0054a770 BW1M119 0107d6c0
void SetTurnOffMouseMove(bool turn_off);

const float BigDistance = 3.4028235e+38f;

const float MaxPitch = PI_F * 7 / 16;
const float MouseTiltRate = 0.002f;
const float FightBlendStart = 2.0f;
const float FightBlendTime = 2.0f;

float CameraModeNew3::StrafeSpeedX;
float CameraModeNew3::StrafeSpeedZ;

// BW1W120 009ce608 BW1M119 01750934
static float StrafeStopSpeedSq = 0.01f;
// BW1W120 009ce60c BW1M119 01750938
static float FlyAccelerateTime = 1.5f;
// BW1W120 009ce610 BW1M119 0175093c
static float FlyTime = 1.5f;
// BW1W120 009ce614 BW1M119 01750940
static float FlyTimeMin = 0.3f;

// BW1W120 00c5e160 BW1M119 01a76a88
CameraExclusion* CameraExclusion::ExclusionList;
// BW1W120 009ce618 BW1M119 01750944
float CameraExclusion::Margin = 3.0f;

// BW1W120 009ce61c BW1M119 01750948
static float WheelZoomFactor = 0.5f;
// BW1W120 009ce620 BW1M119 0175094c
static float ZoomMouseFactor = 1.9f;
// BW1W120 009ce624 BW1M119 01750950
static float RotateMouseFactor = 1.7f;
// BW1W120 009ce628 BW1M119 01750954
static float TiltMouseFactor = 1.9f;
// BW1W120 009ce62c BW1M119 01750958
static float TiltMouseScale = 2.33333f;
// BW1W120 009ce630 BW1M119 0175095c
static float MapSize = 5120.0f;
// BW1W120 009ce634 BW1M119 01750960
static float HalfMapSize = 2560.0f;
// BW1W120 009ce638 BW1M119 01750964
static float TriconFadeSpeed = 5.0f;
// BW1W120 009ce63c BW1M119 01750968
static float GrabDragThreshold = 0.02f;
// BW1W120 009ce640 BW1M119 0175096c
static float FlySoundDistance = 100.0f;
// BW1W120 009ce644 BW1M119 01750970
static float FlyDistanceMedium = 60.0f;
// BW1W120 009ce648 BW1M119 01750974
static float FlyDistanceNear = 30.0f;
// BW1W120 009ce64c BW1M119 01750978
static float FlyDistanceClose = 15.0f;
// BW1W120 009ce650 BW1M119 null
static float Unused_009ce650 = 60.0f;
// BW1W120 009ce654 BW1M119 null
static float Unused_009ce654 = 0.2f;
// BW1W120 009ce658 BW1M119 0175097c
static float MaxMoveSpeed = 1.6f;
// BW1W120 009ce65c BW1M119 01750980
static float EdgeScrollMinSpeed = 60.0f;
// BW1W120 009ce660 BW1M119 01750984
static float EdgeScrollMaxSpeed = 2000.0f;
// BW1W120 009ce664 BW1M119 01750988
static float GrabZoomScale = 2.0f;
// BW1W120 009ce668 BW1M119 0175098c
static float GrabZoomPitch = QUARTER_PI_F;
// BW1W120 009ce66c BW1M119 01750990
static float GrabZoomMinDistance = 50.0f;
// BW1W120 009ce670 BW1M119 01750994
static float GrabZoomMaxDistance = 60.0f;
// BW1W120 009ce674 BW1M119 01750998
static float GrabRotateTime = 300.0f;
// BW1W120 009ce678 BW1M119 0175099c
static float GrabZoomTime = 80.0f;
// BW1W120 009ce67c BW1M119 null
static float Unused_009ce67c = 500.0f;
// BW1W120 009ce680 BW1M119 017509a0
static float ZoomTiltThreshold = 0.025f;
// BW1W120 009ce684 BW1M119 017509a4
static float EdgeScrollFactor = 0.14f;
// BW1W120 009ce688 BW1M119 017509a8
static float EdgeScrollTurnFactor = 1.0f;
// BW1W120 009ce68c BW1M119 017509ac
static float TriconTopThreshold = 0.43f;
// BW1W120 009ce690 BW1M119 017509b0
static float TriconSideThreshold = 0.45f;

float CameraModeNew3::CitadelDistance = 130.0f;
float CameraModeNew3::CitadelPitch = 0.785398f;

// BW1W120 009ce69c BW1M119 017509bc
static float CitadelZoomRange = 100.0f;
// BW1W120 009ce6a0 BW1M119 017509c0
static float CitadelZoomDistance = 50.0f;
// BW1W120 009ce6a4 BW1M119 017509c4
static float CitadelZoomPitch = 0.52359867f;

// BW1W120 009ce6a8 BW1M119 017509c8
static float MaxDistance = 500.0f;
// BW1W120 009ce6ac BW1M119 017509cc
static float MaxHeight = 500.0f;
// BW1W120 009ce6b0 BW1M119 017509d0
bool32_t CameraExclusion::UseExclusions = true;
// BW1W120 00c5e14c BW1M119 01a76ad4
static bool32_t UseMaxHeight;
// BW1W120 00c5e148 BW1M119 01a76ad8
static bool32_t UseMaxDistance;

float CameraModeNew3::RotateTriconAngle;
// BW1W120 00c5b0b0 BW1M119 01a76a58
static bool32_t ZoomHeld;
// BW1W120 00c5b0b4 BW1M119 01a76a5c
static bool32_t ActionHeld;
// BW1W120 00c5b0b8 BW1M119 01a76a64
static bool32_t WasRotateAroundMouseHeld;
// BW1W120 00c5b0bc BW1M119 01a76a68
static bool32_t WasActionHeld;
// BW1W120 00c5b0c0 BW1M119 01a76a6c
static bool32_t WasMoveHeld;
// BW1W120 00c5b0c4 BW1M119 01a76a70
static float TiltInput;
// BW1W120 00c5b0c8 BW1M119 01a76a74
static float RotateInput;
// BW1W120 00c5b0cc BW1M119 01a76a78
static float ZoomInput;
// BW1W120 00c5b0d0 BW1M119 01a76a7c
static float ForwardInput;
// BW1W120 00c5b0d4 BW1M119 01a76a80
static float StrafeInput;
// BW1W120 00c5b0d8 BW1M119 01a76a38
static float TriconAlphas[CAMERA_TRICON_INDEX_COUNT];
// BW1W120 00c5b0e8 BW1M119 01a76a50
static bool32_t InputActive;
// BW1W120 00c5b0ec BW1M119 01a76a54
static bool32_t RotateAroundMouseHeld;
// BW1W120 00c5b0f0 BW1M119 01a76a60
static bool32_t MoveHeld;
int             CameraModeNew3::ActiveTricons;
// BW1W120 00c5b100 BW1M119 01a76aa4
Zoomer CameraGrabZoomer;
// BW1W120 00c5e164 BW1M119 01a76a84
static HELP_TRICON_STATE HelpTriconState;
bool                     CameraModeNew3::Dragging;

float CameraExclusion::DistanceFromInclusionEdge = BigDistance;

LightSheet*   CameraModeNew3::ForceField;
bool32_t      CameraModeNew3::DrawForceField;
int           CameraModeNew3::ForceFieldPointCount;
LHPoint       CameraModeNew3::ForceFieldPoints[0x400];
LH3DMaterial* CameraModeNew3::ForceFieldMaterial;
int           CameraModeNew3::NoCross;
int           CameraModeNew3::EdgeScrollEnabled;
bool32_t      CameraModeNew3::TiltKeepsFocusHeight = true;
int           CameraModeNew3::InstanceCount;
LH3DSprite*   CameraModeNew3::TriconSprite;
LH3DTexture*  CameraModeNew3::ForceFieldTexture;

// BW1W120 00454900 BW1M119 inlined
static void SmoothStrafeSpeedX(float distance, float time)
{
	CameraModeNew3::StrafeSpeedX += (distance / time - CameraModeNew3::StrafeSpeedX) * 0.4f;
}

// BW1W120 00454930 BW1M119 inlined
static void SmoothStrafeSpeedZ(float distance, float time)
{
	CameraModeNew3::StrafeSpeedZ += (distance / time - CameraModeNew3::StrafeSpeedZ) * 0.4f;
}

CameraExclusion* CameraExclusion::CreateDome(unsigned long id, LHPoint pos, float radius, float height)
{
	if (height == 0.0f)
	{
		height = radius;
	}
	return NEW(207) CameraExclusion(id, pos, radius, height, EXCLUSIONTYPE_DOME);
}

CameraExclusion* CameraExclusion::CreateCylinder(unsigned long id, LHPoint pos, float radius)
{
	return NEW(213) CameraExclusion(id, pos, radius, 0.0f, EXCLUSIONTYPE_CYLINDER);
}

void CameraExclusion::Remove(CameraExclusion* exclusion)
{
	CameraExclusion* current = ExclusionList;
	while (current != NULL && current != exclusion)
	{
		current = current->next;
	}
	if (current != NULL)
	{
		delete current;
	}
}

void CameraExclusion::RemoveByID(unsigned long id)
{
	CameraExclusion* next;
	for (CameraExclusion* exclusion = ExclusionList; exclusion != NULL; exclusion = next)
	{
		next = exclusion->next;
		if (exclusion->id == id)
		{
			Remove(exclusion);
		}
	}
}

void CameraExclusion::RemoveAll()
{
	CameraExclusion* next;
	for (CameraExclusion* exclusion = ExclusionList; exclusion != NULL; exclusion = next)
	{
		next = exclusion->next;
		if (exclusion->Saved)
		{
			Remove(exclusion);
		}
	}
}

void CameraExclusion::Adjust(CameraExclusion* exclusion, LHPoint pos, float radius, float height)
{
	if (exclusion == NULL)
	{
		return;
	}
	exclusion->pos = pos;
	exclusion->Radius = CLAMPED(radius, 0.0f, 10000.0f);
	exclusion->Height = CLAMPED(height, 0.0f, 10000.0f);
}

// BW1W120 00454b40 BW1M119 null
void SetForceFieldPointCount(int count)
{
	CameraModeNew3::ForceFieldPointCount = count;
}

// BW1W120 00454b50 BW1M119 null
void SetForceFieldPoint(int index, LHPoint& point)
{
	CameraModeNew3::ForceFieldPoints[index] = point;
}

CameraExclusion::CameraExclusion(unsigned long id, LHPoint& pos, float radius, float height, EXCLUSIONTYPE type)
{
	this->id = id;
	next = ExclusionList;
	ExclusionList = this;
	Adjust(this, pos, radius, height);
	this->type = type;
	Saved = true;
}

CameraExclusion::CameraExclusion()
{
	Saved = true;
}

CameraExclusion::~CameraExclusion()
{
	CameraExclusion* previous = NULL;
	for (CameraExclusion* exclusion = ExclusionList; exclusion != NULL; exclusion = exclusion->next)
	{
		if (exclusion == this)
		{
			if (previous != NULL)
			{
				previous->next = exclusion->next;
			}
			else
			{
				ExclusionList = exclusion->next;
			}
			return;
		}
		previous = exclusion;
	}
}

void CameraExclusion::DebugDraw(CameraExclusion* selected, int selected_point)
{
	float   maxHeight = UseMaxHeight ? MaxHeight : 30000.0f;
	float   maxDistance = UseMaxDistance ? MaxDistance : 30000.0f;
	LHPoint centre = *LH3DTech::GetCameraPosition();
	centre.x = (int)(centre.x / 20.0f) * 20.0f;
	centre.y = 0.0f;
	centre.z = (int)(centre.z / 20.0f) * 20.0f;
	for (int i = -15; i < 15; i++)
	{
		for (int j = -15; j < 15; j++)
		{
			LHPoint corner;
			corner = centre + LHPoint(j * 20.0f, 0.0f, i * 20.0f);
			corner.y = LH3DIsland::GetAltitude(corner) + maxDistance;
			if (corner.y > maxHeight)
			{
				corner.y = maxHeight;
			}
			LHPoint next;
			next = centre + LHPoint(20.0f + j * 20.0f, 0.0f, i * 20.0f);
			next.y = LH3DIsland::GetAltitude(next) + maxDistance;
			if (next.y > maxHeight)
			{
				next.y = maxHeight;
			}
			LH3DLine::AddLine(corner, next, &LH3DColor(0xff, 0x40, 0x40), NULL);
			next = centre + LHPoint(j * 20.0f, 0.0f, 20.0f + i * 20.0f);
			next.y = LH3DIsland::GetAltitude(next) + maxDistance;
			if (next.y > maxHeight)
			{
				next.y = maxHeight;
			}
			LH3DLine::AddLine(corner, next, &LH3DColor(0xff, 0x40, 0x40), NULL);
		}
		LH3DLine::DrawAllPreStored();
	}

	for (int point = 0; point < CameraModeNew3::ForceFieldPointCount; point++)
	{
		LHPoint from;
		from = CameraModeNew3::ForceFieldPoints[point];
		LHPoint to;
		to = CameraModeNew3::ForceFieldPoints[(point + 1) % CameraModeNew3::ForceFieldPointCount];
		from.y = LH3DIsland::GetAltitude(from);
		to.y = LH3DIsland::GetAltitude(to);
		LHPoint fromTop;
		fromTop = from + LHPoint(0.0f, 25.0f, 0.0f);
		LHPoint toTop = to + LHPoint(0.0f, 25.0f, 0.0f);
		LH3DLine::AddLine(from, fromTop,
		                  point == selected_point ? &LH3DColor(0xff, 0x00, 0x00) : &LH3DColor(0x80, 0xc0, 0xff), NULL);
		if (point == selected_point)
		{
			DrawSphere(from, 0.5f, &LH3DColor(0xff, 0x00, 0x00));
			DrawSphere(fromTop, 0.5f, &LH3DColor(0xff, 0x00, 0x00));
		}
		for (int k = 0; k < 5; k++)
		{
			from.y += 5.0f;
			to.y += 5.0f;
			LH3DLine::AddLine(from, to,
			                  point == selected_point ? &LH3DColor(0xff, 0x00, 0x00) : &LH3DColor(0x80, 0xc0, 0xff),
			                  &LH3DColor(0x80, 0xc0, 0xff));
		}
		LH3DLine::DrawAllPreStored();
	}

	for (CameraExclusion* exclusion = ExclusionList; exclusion != NULL; exclusion = exclusion->next)
	{
		LH3DColor colour(0xff, 0x80, 0x40);
		bool32_t  blink = (GetTickCount() / 200) & 1;
		LH3DColor highlight(blink ? 0xff : 0x40, 0x80, blink ? 0x40 : 0xff);
		if (exclusion->type == EXCLUSIONTYPE_CYLINDER)
		{
			LHPoint ring[16];
			for (int k = 0; k < 16; k++)
			{
				float angle = k * EIGHTH_PI_F;
				ring[k] = exclusion->pos + LHPoint(sin(angle), 0.0f, cos(angle)) * exclusion->Radius;
				ring[k].y = LH3DIsland::GetAltitude(ring[k]);
				LH3DLine::AddLine(ring[k], ring[k] + LHPoint(0.0f, 1000.0f, 0.0f),
				                  exclusion == selected ? &highlight : &colour, NULL);
			}
			for (int k2 = 0; k2 < 16; k2++)
			{
				LH3DLine::AddLine(ring[k2], ring[(k2 + 1) & 0xf], exclusion == selected ? &highlight : &colour, NULL);
			}
		}
		if (exclusion->type == EXCLUSIONTYPE_DOME)
		{
			DrawSphere(exclusion->pos, exclusion->Radius, exclusion->Height,
			           exclusion == selected ? &highlight : &colour);
		}
	}
}

void CameraExclusion::ResetExclusionFile(unsigned long id)
{
	RemoveByID(id);
	UseExclusions = true;
	CameraModeNew3::DrawForceField = false;
	UseMaxHeight = false;
	UseMaxDistance = false;
	MaxHeight = 500.0f;
	MaxDistance = 500.0f;
	CameraModeNew3::ForceFieldPointCount = 0;
}

void CameraExclusion::LoadExclusionFile(LHFile* file, unsigned long id)
{
	ResetExclusionFile(id);
	if (file == NULL)
	{
		return;
	}
	file->OpenSegment("cameraexc");
	int size;
	file->GetSegmentData(&size, sizeof(size), -1); // version
	file->GetSegmentData(&UseExclusions, sizeof(UseExclusions), -1);
	file->GetSegmentData(&CameraModeNew3::DrawForceField, sizeof(CameraModeNew3::DrawForceField), -1);
	file->GetSegmentData(&UseMaxHeight, sizeof(UseMaxHeight), -1);
	file->GetSegmentData(&UseMaxDistance, sizeof(UseMaxDistance), -1);
	file->GetSegmentData(&MaxHeight, sizeof(MaxHeight), -1);
	file->GetSegmentData(&MaxDistance, sizeof(MaxDistance), -1);
	file->GetSegmentData(&CameraModeNew3::ForceFieldPointCount, sizeof(CameraModeNew3::ForceFieldPointCount), -1);
	for (int i = 0; i < CameraModeNew3::ForceFieldPointCount; i++)
	{
		file->GetSegmentData(&CameraModeNew3::ForceFieldPoints[i], sizeof(LHPoint), -1);
	}
	{
		int count = 0;
		file->GetSegmentData(&count, sizeof(count), -1);
		file->GetSegmentData(&size, sizeof(size), -1);
		if (size != sizeof(CameraExclusion) && count != 0)
		{
			char* buffer = NEW(435) char[size];
			for (int j = 0; j < count; j++)
			{
				file->GetSegmentData(buffer, size, -1);
			}
			delete buffer;
			file->CloseSegment();
			return;
		}
		for (int j = 0; j < count; j++)
		{
			CameraExclusion* exclusion = CreateDome(id, LHPoint(0.0f, 0.0f, 0.0f), 0.0f, 0.0f);
			CameraExclusion* next = exclusion->next;
			file->GetSegmentData(exclusion, sizeof(CameraExclusion), -1);
			exclusion->next = next;
			exclusion->id = id;
		}
	}
	file->CloseSegment();
}

void CameraExclusion::SaveExclusionFile(LHFile* file, unsigned long id)
{
	if (file != NULL)
	{
		file->OpenSegment("cameraexc");
		int version = 1;
		file->WriteSegmentData(&version, sizeof(version));
		file->WriteSegmentData(&UseExclusions, sizeof(UseExclusions));
		file->WriteSegmentData(&CameraModeNew3::DrawForceField, sizeof(CameraModeNew3::DrawForceField));
		file->WriteSegmentData(&UseMaxHeight, sizeof(UseMaxHeight));
		file->WriteSegmentData(&UseMaxDistance, sizeof(UseMaxDistance));
		file->WriteSegmentData(&MaxHeight, sizeof(MaxHeight));
		file->WriteSegmentData(&MaxDistance, sizeof(MaxDistance));
		file->WriteSegmentData(&CameraModeNew3::ForceFieldPointCount, sizeof(CameraModeNew3::ForceFieldPointCount));
		for (int i = 0; i < CameraModeNew3::ForceFieldPointCount; i++)
		{
			file->WriteSegmentData(&CameraModeNew3::ForceFieldPoints[i], sizeof(LHPoint));
		}
		{
			int              count = 0;
			CameraExclusion* exclusion;
			for (exclusion = ExclusionList; exclusion != NULL; exclusion = exclusion->next)
			{
				if (exclusion->id == id && exclusion->Saved)
				{
					count++;
				}
			}
			file->WriteSegmentData(&count, sizeof(count));
			version = sizeof(CameraExclusion);
			file->WriteSegmentData(&version, sizeof(version));
			for (exclusion = ExclusionList; exclusion != NULL; exclusion = exclusion->next)
			{
				if (exclusion->id == id && exclusion->Saved)
				{
					file->WriteSegmentData(exclusion, sizeof(CameraExclusion));
				}
			}
		}
		file->CloseSegment();
	}
}

void CameraExclusion::LoadExclusionFile(GameOSFile& file)
{
	ResetExclusionFile(CAMERA_EXCLUSION_ID_DEFAULT);
	RemoveAll();
	int size;
	file.ReadIt(size); // version
	file.ReadIt(UseExclusions);
	file.ReadIt(CameraModeNew3::DrawForceField);
	file.ReadIt(UseMaxHeight);
	file.ReadIt(UseMaxDistance);
	file.ReadIt(MaxHeight);
	file.ReadIt(MaxDistance);
	file.ReadIt(CameraModeNew3::ForceFieldPointCount);
	for (int i = 0; i < CameraModeNew3::ForceFieldPointCount; i++)
	{
		file.ReadIt(CameraModeNew3::ForceFieldPoints[i]);
	}
	{
		int count = 0;
		file.ReadIt(count);
		file.ReadIt(size);
		if (size != sizeof(CameraExclusion))
		{
			char* buffer = NEW(520) char[size];
			for (int j = 0; j < count; j++)
			{
				file.ReadArray(buffer);
			}
			delete buffer;
			return;
		}
		for (int j = 0; j < count; j++)
		{
			CameraExclusion* exclusion = CreateDome(0, LHPoint(0.0f, 0.0f, 0.0f), 0.0f, 0.0f);
			CameraExclusion* next = exclusion->next;
			file.ReadArray((char*)exclusion);
			exclusion->next = next;
		}
	}
}

void CameraExclusion::SaveExclusionFile(GameOSFile& file)
{
	int version = 1;
	file.WriteIt(version);
	file.WriteIt(UseExclusions);
	file.WriteIt(CameraModeNew3::DrawForceField);
	file.WriteIt(UseMaxHeight);
	file.WriteIt(UseMaxDistance);
	file.WriteIt(MaxHeight);
	file.WriteIt(MaxDistance);
	file.WriteIt(CameraModeNew3::ForceFieldPointCount);
	for (int i = 0; i < CameraModeNew3::ForceFieldPointCount; i++)
	{
		file.WriteIt(CameraModeNew3::ForceFieldPoints[i]);
	}
	{
		int              count = 0;
		CameraExclusion* exclusion;
		for (exclusion = ExclusionList; exclusion != NULL; exclusion = exclusion->next)
		{
			if (exclusion->Saved)
			{
				count++;
			}
		}
		file.WriteIt(count);
		version = sizeof(CameraExclusion);
		file.WriteIt(version);
		for (exclusion = ExclusionList; exclusion != NULL; exclusion = exclusion->next)
		{
			if (exclusion->Saved)
			{
				file.WriteArray((char*)exclusion, sizeof(CameraExclusion));
			}
		}
	}
}

bool CameraExclusion::InsideExclusion(LHPoint point)
{
	for (CameraExclusion* exclusion = ExclusionList; exclusion != NULL; exclusion = exclusion->next)
	{
		float dx = exclusion->pos.x - point.x;
		float dz = exclusion->pos.z - point.z;
		if (dz * dz + dx * dx < (Margin + exclusion->Radius) * (Margin + exclusion->Radius))
		{
			if (exclusion->type == EXCLUSIONTYPE_CYLINDER)
			{
				return true;
			}
			if (exclusion->type == EXCLUSIONTYPE_DOME)
			{
				LHPoint offset = point - exclusion->pos;
				float   radius = Margin + exclusion->Radius;
				LHPoint scaled(offset.x / radius, offset.y / (Margin + exclusion->Height), offset.z / radius);
				if (scaled.GetNorm() < 1.0f)
				{
					return true;
				}
			}
		}
	}
	return false;
}

bool CameraExclusion::InsideInclusion(LHPoint from, LHPoint direction, LHPoint* closest, LHPoint* normal)
{
	if (!CameraModeNew3::DrawForceField)
	{
		return true;
	}
	if (closest != NULL)
	{
		*closest = from;
	}
	if (CameraModeNew3::ForceFieldPointCount < 3)
	{
		return true;
	}
	LHPoint  forwardHit = from;
	LHPoint  backwardHit = from;
	int      crossings = 0;
	float    forwardDistance = 1.0e20f;
	bool     forwardFound = false;
	float    backwardDistance = 1.0e20f;
	bool     backwardFound = false;
	float    forwardNormalX = 0.0f;
	float    forwardNormalZ = 1.0f;
	float    backwardNormalX = 0.0f;
	float    backwardNormalZ = 1.0f;
	LHPoint* previous = &CameraModeNew3::ForceFieldPoints[CameraModeNew3::ForceFieldPointCount - 1];
	for (int i = 0; i < CameraModeNew3::ForceFieldPointCount; i++)
	{
		LHPoint* point = &CameraModeNew3::ForceFieldPoints[i];
		LHPoint  edge;
		edge.x = previous->x - point->x;
		edge.z = previous->z - point->z;
		float distanceSq = from.GetDistance2DSq(*point);
		float edgeLengthSq = edge.x * edge.x + edge.z * edge.z;
		if (distanceSq < 0.0001f * 0.0001f)
		{
			return true;
		}
		if (edgeLengthSq > 0.0001f * 0.0001f)
		{
			double normalX = edge.z;
			double normalZ = -edge.x;
			double denominator = direction.z * normalZ + direction.x * normalX;
			if (fabs(denominator) > 0.0001f)
			{
				double t =
					(point->x * normalX + point->z * normalZ - from.x * normalX - from.z * normalZ) / denominator;
				LHPoint hit;
				hit = from + direction * t;
				float s = ((hit.x - point->x) * edge.x + (hit.z - point->z) * edge.z) / edgeLengthSq;
				if (s >= 0.0 && s < 1.0)
				{
					if (fabs(t) < 0.0001f)
					{
						return true;
					}
					if (t > 0.0)
					{
						crossings++;
					}
					if (t > 0.0 && t < forwardDistance)
					{
						forwardDistance = t;
						forwardHit = hit;
						forwardNormalX = normalX;
						forwardNormalZ = normalZ;
						forwardFound = true;
					}
					else if (t < 0.0 && -t < backwardDistance)
					{
						backwardDistance = -t;
						backwardHit = hit;
						backwardNormalX = normalX;
						backwardNormalZ = normalZ;
						backwardFound = true;
					}
				}
			}
		}
		previous = point;
	}
	bool found = false;
	if (forwardFound)
	{
		if (closest != NULL)
		{
			*closest = forwardHit;
		}
		if (normal != NULL)
		{
			*normal = LHPoint(forwardNormalX, 0.0f, forwardNormalZ);
		}
		found = true;
	}
	else if (backwardFound)
	{
		if (closest != NULL)
		{
			*closest = backwardHit;
		}
		if (normal != NULL)
		{
			*normal = LHPoint(backwardNormalX, 0.0f, backwardNormalZ);
		}
		found = true;
	}
	if (closest != NULL)
	{
		float closestDistance = closest->GetDistance2DSq(from);
		for (int j = 0; j < CameraModeNew3::ForceFieldPointCount; j++)
		{
			float distance = CameraModeNew3::ForceFieldPoints[j].GetDistance2DSq(from);
			if (distance < closestDistance || !found)
			{
				closestDistance = distance;
				*closest = CameraModeNew3::ForceFieldPoints[j];
				found = true;
			}
		}
	}
	return (crossings & 1) ? true : false;
}

int CameraModeNew3::GetCameraFeatures()
{
	if (HasFight)
	{
		return CameraHelp::EnabledFeatures & ~CAMERA_FEATURE_DOUBLE_CLICK;
	}
	return CameraHelp::EnabledFeatures;
}

void CameraModeNew3::DrawFightText()
{
	if (!HasFight || arena == NULL)
	{
		return;
	}
	Creature* creature1 = arena->Creatures[0];
	Creature* creature2 = arena->Creatures[1];
	if (creature1 == NULL || creature2 == NULL)
	{
		return;
	}
	LH3DCreature* creature3d1 = creature1->physical->Creature3d;
	LH3DCreature* creature3d2 = creature2->physical->Creature3d;
	if (creature3d1 == NULL || creature3d2 == NULL)
	{
		return;
	}
	DrawCreatureFightStats(creature3d1->FightHealth, creature3d1->FightStamina, creature1->name,
	                       creature3d2->FightHealth, creature3d2->FightStamina, creature2->name, 0xff);
}

void __stdcall CameraModeNew3::tricondraw(void* param)
{
	GCamera* camera = GGame::g_game->GetCamera();
	if (camera == NULL)
	{
		return;
	}
	if (GGame::g_game->MyPlayer() == NULL)
	{
		return;
	}
	if (GGame::g_game->MyInterface() == NULL)
	{
		return;
	}
	if (GGame::g_game->Initialised == false)
	{
		return;
	}
	CameraModeNew3* new3 =
		dynamic_cast<CameraModeNew3*>(camera->ModeCurrentIndex < 0 ? NULL : camera->modes[camera->ModeCurrentIndex]);
	CameraModeScript* script =
		dynamic_cast<CameraModeScript*>(camera->ModeCurrentIndex < 0 ? NULL : camera->modes[camera->ModeCurrentIndex]);
	if (!GGame::g_game->MyInterface()->IsPlayBack(0))
	{
		script = NULL;
	}
	bool setupBoxActive =
		SetupBox::GetCurrentActiveBox() != NULL && SetupBox::GetCurrentActiveBox()->BackgroundStyle != 0;
	if (new3 == NULL && script == NULL)
	{
		return;
	}
	if (GGame::g_game->MyInterface()->GetRenderHand()->CursorOn)
	{
		return;
	}
	if (!GGame::g_game->MyInterface()->IsActive())
	{
		return;
	}
	if (GGame::g_game->ViewMode != GAME_VIEW_MODE_WORLD)
	{
		return;
	}
	if (setupBoxActive)
	{
		return;
	}

	float       dt = GGame::g_game->GetCameraTimeInc() * 0.001f;
	GInterface* playerInterface = GGame::g_game->MyInterface();
	CHand*      hand = playerInterface != NULL ? playerInterface->hand.Get() : NULL;
	HelpSystem* helpSystem = GGame::g_game->help_system;
	if ((helpSystem != NULL && helpSystem->TooltipLevel == TOOLTIP_LEVEL_NONE) ||
	    (hand != NULL && hand->HandStates.raw[hand->CurrentState] != NULL &&
	     !hand->HandStates.raw[hand->CurrentState]->AllowCameraTricons()))
	{
		ActiveTricons &= ~(CAMERA_TRICON_PITCH | CAMERA_TRICON_ROTATE | CAMERA_TRICON_ZOOM | CAMERA_TRICON_PITCH_DIM |
		                   CAMERA_TRICON_ROTATE_DIM | CAMERA_TRICON_ZOOM_DIM);
	}

	int i;
	int mask;
	for (i = 0, mask = CAMERA_TRICON_PITCH; i < CAMERA_TRICON_INDEX_COUNT; i++, mask <<= 1)
	{
		float speed = TriconFadeSpeed;
		if (ActiveTricons & mask)
		{
			float target;
			if (ActiveTricons & (CAMERA_TRICON_PITCH_DIM << i))
			{
				target = 0.6f;
			}
			else
			{
				bool dimmed = false;
				if ((MoveHeld || RotateAroundMouseHeld || InputActive) && new3 != NULL)
				{
					dimmed = true;
				}
				target = dimmed ? 0.9f : 1.0f;
			}
			if (i == CAMERA_TRICON_INDEX_HELP)
			{
				speed = 0.3f;
				target = 0.2f;
			}
			if (i == CAMERA_TRICON_INDEX_HELP && HelpTriconState != HELP_TRICON_STATE_NONE)
			{
				if (HelpTriconState == HELP_TRICON_STATE_OBJECT_UNDER_HAND)
				{
					target = 0.6f;
				}
				else
				{
					target = 1.0f;
					TriconAlphas[CAMERA_TRICON_INDEX_HELP] = target;
				}
				HelpTriconState = HELP_TRICON_STATE_NONE;
			}
			if (i == CAMERA_TRICON_INDEX_HELP &&
			    ((GGame::g_game->MyInterface() != NULL && GGame::g_game->MyInterface()->IsPlayBack(0)) || NoCross > 0))
			{
				target = 0.0f;
				TriconAlphas[CAMERA_TRICON_INDEX_HELP] = target;
			}
			if (TriconAlphas[i] > target)
			{
				TriconAlphas[i] -= speed * dt;
				if (TriconAlphas[i] < target)
				{
					TriconAlphas[i] = target;
				}
			}
			else
			{
				TriconAlphas[i] += TriconFadeSpeed * dt;
				if (TriconAlphas[i] > target)
				{
					TriconAlphas[i] = target;
				}
			}
		}
		else
		{
			TriconAlphas[i] -= speed * dt;
			if (TriconAlphas[i] < 0.0f)
			{
				TriconAlphas[i] = 0.0f;
			}
		}
	}
	TriconDraw();
}

CameraModeNew3::~CameraModeNew3() {}

void CameraModeNew3::Initialise()
{
	if (GGame::g_game->GetCamera() != NULL)
	{
		FallbackOrigin = GGame::g_game->GetCamera()->CameraOriginZoomer.GetCurrentValue();
		FallbackHeading = GGame::g_game->GetCamera()->CameraHeadingZoomer.GetCurrentValue();
	}
	else
	{
		FallbackHeading = LHPoint(0.0f, 0.0f, 0.0f);
		FallbackOrigin = FallbackHeading;
	}
	HasFight = false;
	arena = NULL;
	CameraView.Position = FallbackOrigin;
	CameraView.Focus = FallbackHeading;
	LHCoord mousePos = LHSys.mouse.DefaultPos;
	MousePosCurrent = mousePos;
	MousePos1 = mousePos;
	MousePosPrevious = mousePos;
	StrafeVelocity = LHPoint(0.0f, 0.0f, 0.0f);
	AverageHitDistance = 0.0f;
	if (InstanceCount++ == 0)
	{
		TriconSprite = LH3DSprite::Create(1, true);
		TriconSprite->SetMaterial(LH3DAtmos::mat0);
		TriconSprite->SetSize(2.0f);
		TriconSprite->colour = LH3DColor(0xffffffff);
		TriconSprite->SetOffset(CAMERA_TRICON_FIRST_FRAME);
		TriconSprite->FramesPerRow = CAMERA_TRICON_FRAMES_PER_ROW;
		LH3DRender::RegisterFinishFrameCallback(1000, true, tricondraw, NULL);
		ForceField = NEW(956) LightSheet();
		ForceField->Init(256);
		ForceField->Colour = 0x808080;
		ForceField->ResetPulses();
		ForceField->SetScaleFac(1.0f);
		ForceFieldTexture = LH3DTexture::Create("data\\textures\\forcefield.raw", 0x41, 0, NULL);
		ForceFieldMaterial = LH3DRender::CreateMaterial(
			LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ, ForceFieldTexture);
		ForceFieldMaterial->Flags |= LH3DMaterial::FLAG_NEED_TILLING;
		ForceFieldMaterial->Flags |= LH3DMaterial::FLAG_DOUBLE_SIDED;
	}
}

void CameraModeNew3::DrawHandTricon()
{
	if (TriconSprite == NULL)
	{
		return;
	}
	CHand* hand = GGame::g_game->MyInterface()->GetRenderHand();
	TriconSprite->pos = hand->DynamicShadow->matrix.GetPos();
	int   x;
	int   y;
	float depth;
	if (!LH3DTech::ProjectPoint(&TriconSprite->pos, &x, &y, &depth))
	{
		return;
	}
	depth = fabs(depth);
	if (depth < 1.0f)
	{
		depth = 1.0f;
	}
	int   handX = hand->ScreenPos.x;
	int   handY = hand->ScreenPos.y;
	int   dx = handX - x;
	int   dy = handY - y;
	float size = (sqrt(dy * dy + dx * dx) * 10.0 / LHSys.screen.width + 1.0) * (float)sqrt(depth);
	x = (handX + x) / 2;
	y = (handY + y) / 2;

	static Zoomer Fade;
	// BW1W120 009ce6b8
	static bool FirstCall = true;
	if (FirstCall)
	{
		FirstCall = false;
		Fade.SetPosition(0.0f);
	}
	GInterface* playerInterface = GGame::g_game->MyInterface();
	if ((CameraHelp::EnabledFeatures & CAMERA_FEATURE_HELP) && playerInterface != NULL &&
	    !playerInterface->IsPlayBack(0))
	{
		Fade.SetDestination(GGame::g_game->MyInterface()->IsInInfluence() ? 1.0f : 0.0f, 1.0f);
	}
	else
	{
		Fade.SetDestination(0.0f, 1.0f);
	}
	Fade.Update(GGame::g_game->GetCameraTimeInc() * 0.001f);

	{
		LHCoord screen;
		screen.x = x;
		screen.y = y;
		LH3DTech::Get3DPointFromScreen(screen, TriconSprite->pos, depth);
	}
	float     pulse = (sin(((GetTickCount() >> 3) & 0x1ff) * (PI_F / 256) + (PI_F * 4 / 3)) + 3.0) * 0.25;
	LH3DColor colour;
	colour = GGame::g_game->MyPlayer()->GetPlayer3DColor();
	colour.r = (uint8_t)(colour.r * pulse);
	colour.g = (uint8_t)(colour.g * pulse);
	colour.b = (uint8_t)(colour.b * pulse);
	colour.a = (uint8_t)(Fade.GetCurrentValue() * 127.0f);
	TriconSprite->colour = colour;
	int time = GetTickCount();
	TriconSprite->SetRotation(0.0f);
	TriconSprite->FramesPerRow = CAMERA_HAND_TRICON_FRAMES_PER_ROW;
	TriconSprite->SetMaterial(AMat);
	TriconSprite->SetSize(size * 0.75f);
	TriconSprite->SetOffset((time / 50) & CAMERA_HAND_TRICON_LAST_FRAME);
	TriconSprite->Draw();
	TriconSprite->SetSize(size * 0.5f);
	TriconSprite->SetOffset(CAMERA_HAND_TRICON_LAST_FRAME - ((time / 100) & CAMERA_HAND_TRICON_LAST_FRAME));
	TriconSprite->Draw();
	TriconSprite->FramesPerRow = CAMERA_TRICON_FRAMES_PER_ROW;
}

// BW1W120 009ce6bc
int CameraModeNew3::AutoEndFight = 1;
// BW1W120 009ce6c0
static float FightBlendScale = 0.8f;
// BW1W120 009ce6c4
static float FightStartDistance = 5.5f;
// BW1W120 009ce6c8
static float FightMaxDistance = 40.0f;

void CameraModeNew3::TriconDraw()
{
	if (TriconSprite == NULL)
	{
		return;
	}
	TriconSprite->pos = GGame::g_game->MyInterface()->GetRenderHand()->DynamicShadow->matrix.GetPos();
	int   x;
	int   y;
	float depth;
	if (!LH3DTech::ProjectPoint(&TriconSprite->pos, &x, &y, &depth))
	{
		return;
	}
	depth = fabs(depth);
	if (depth < 1.0f)
	{
		depth = 1.0f;
	}
	CHand*  hand = GGame::g_game->MyInterface()->GetRenderHand();
	LHCoord handPos = hand->DrawScreenPos;
	if (CameraGrabZoomer.GetCurrentValue() <= 0.01f)
	{
		x = (x * 3 + handPos.x) / 4;
		y = (y * 3 + handPos.y) / 4;
	}
	{
		float size = depth / 22.0f;
		int   visibleHeight = LHSys.screen.height;
		int   screenHeight = visibleHeight;
		if (GGame::g_game->help_system->WideScreen)
		{
			visibleHeight -= (int)(LH3DTech::g_info_transform.resolution.y -
			                       LH3DTech::g_info_transform.resolution.x * (9.0f / 16.0f));
		}
		x = CLAMPED(x, 16, LHSys.screen.width - 16);
		int top = (screenHeight - visibleHeight) / 2;
		y = CLAMPED(y, top + 16, top + visibleHeight - 16);
		LHCoord screen;
		screen.x = x;
		screen.y = y;
		LH3DTech::Get3DPointFromScreen(screen, TriconSprite->pos, depth);

		if (TriconSprite != NULL)
		{
			LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
			TriconSprite->SetMaterial(LH3DAtmos::mat0);
			for (int i = 0; i < CAMERA_TRICON_INDEX_COUNT; i++)
			{
				if (TriconAlphas[i] > 0.0f)
				{
					int alpha = (int)(TriconAlphas[i] * 255.0f);
					if (alpha != 0)
					{
						TriconSprite->colour = LH3DColor((alpha << 24) + LH3D_COLOR_RGB_MASK);
						TriconSprite->SetRotation(i == CAMERA_TRICON_INDEX_ROTATE ? RotateTriconAngle : 0.0f);
						TriconSprite->SetOffset(i + CAMERA_TRICON_FIRST_FRAME);
						TriconSprite->SetSize(size);
						TriconSprite->Draw();
					}
				}
			}
		}
	}

	GInterface* playerInterface = GGame::g_game->MyInterface();
	if (playerInterface->IsPlayBack(0))
	{
#ifdef VERSION_BW1W130
		bool32_t select = false;
#else
		bool32_t select = playerInterface->flags.IsSelect();
#endif
		bool32_t   apply = playerInterface->flags.IsApply();
		bool32_t   both = select & apply;
		static int TextOnLeft = 0;
		int        width = LHSys.screen.width;
		if (x > width * 2 / 3)
		{
			TextOnLeft = 1;
		}
		if (x < width / 3)
		{
			TextOnLeft = 0;
		}
		int         key = 0;
		int         mouseType = GGame::g_game->control_map->IsMouseButtonAssignedToAction(BINDABLE_ACTION_MOVE)
		                            ? HelpProfile::GetMouseType()
		                            : 3;
		CH_ANIMTYPE animType = CH_ANIMTYPE_NONE;
#ifdef VERSION_BW1W130
		if (LHSystem::GloveActive)
		{
			if (GGame::g_game->script->IsScriptRunning("TeachPitch"))
			{
				CHand::GloveHelpCue = CHAND_GLOVE_HELP_CUE_ROTATE;
			}
			else if (GGame::g_game->script->IsScriptRunning("Rotating"))
			{
				CHand::GloveHelpCue = CHAND_GLOVE_HELP_CUE_ROTATE;
			}
			else if (GGame::g_game->script->IsScriptRunning("Zoom") ||
			         GGame::g_game->script->IsScriptRunning("ZoomReminder"))
			{
				CHand::GloveHelpCue = CHAND_GLOVE_HELP_CUE_ZOOM;
			}
		}
#endif
		if (GGame::g_game->help_system != NULL && (select || apply || both))
		{
			BINDABLE_ACTIONS action = both     ? BINDABLE_ACTION_ZOOM_ON
			                          : select ? BINDABLE_ACTION_MOVE
			                          : apply  ? BINDABLE_ACTION_ACTION
			                                   : (BINDABLE_ACTIONS)-1;
			if (!HelpSystem::ConvertActionToKMIcon(action, &animType, &key, &mouseType))
			{
				key = 0;
				mouseType = HelpProfile::GetMouseType();
				animType = CH_ANIMTYPE_NONE;
			}
		}
		if (TextOnLeft)
		{
			LH3DColor white;
			white.b = 255;
			white.g = 255;
			white.r = 255;
			white.a = 255;
			LH3DColor red;
			red.b = 0;
			red.g = 0;
			red.r = 255;
			red.a = 255;
			CameraHelp::DrawKeyOrMouse(
				animType, key, mouseType, HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_HAND_DEMO_TOOLTIP),
				x - 32, y, 32, static_cast<KEYALIGN>(KEYALIGN_ANCHOR_RIGHT | KEYALIGN_TEXT_BEFORE_ICON), &red, &white,
				255);
		}
		else
		{
			LH3DColor white;
			white.b = 255;
			white.g = 255;
			white.r = 255;
			white.a = 255;
			LH3DColor red;
			red.b = 0;
			red.g = 0;
			red.r = 255;
			red.a = 255;
			CameraHelp::DrawKeyOrMouse(animType, key, mouseType,
			                           HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_HAND_DEMO_TOOLTIP),
			                           x + 32, y, 32, KEYALIGN_ANCHOR_LEFT, &red, &white, 255);
		}
	}
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
}

CameraModeNew3::CameraModeNew3(GCamera* camera) : CameraMode(camera)
{
	Initialise();
	if (this->camera->CantExitCurrentMode())
	{
		delete this;
		return;
	}
	Reinitialise(false);
	this->camera->SwitchToViewMode(this);
}

CameraModeNew3::CameraModeNew3(GCamera* camera, const CameraStore& view) : CameraMode(camera)
{
	Initialise();
	if (this->camera->CantExitCurrentMode())
	{
		delete this;
		return;
	}
	Reinitialise(false);
	this->camera->CameraOriginZoomer.SetDestinationWithTime(view.Position, FlyTime);
	this->camera->CameraHeadingZoomer.SetDestinationWithTime(view.Focus, FlyTime);
	this->camera->SwitchToViewMode(this);
}

CameraModeNew3::CameraModeNew3(GCamera* camera, const LHPoint& focus, float distance) : CameraMode(camera)
{
	Initialise();
	if (this->camera->CantExitCurrentMode())
	{
		delete this;
		return;
	}
	float   heading = this->camera->CalculateRotationAngleY();
	LHPoint origin;
	GCamera::SetPointFromPointDistanceHeadingAndPitch(&origin, focus, distance, heading, QUARTER_PI_F);
	Reinitialise(false);
	this->camera->CameraOriginZoomer.SetDestinationWithTime(origin, FlyTime);
	this->camera->CameraHeadingZoomer.SetDestinationWithTime(focus, FlyTime);
	this->camera->SwitchToViewMode(this);
}

void CameraModeNew3::SetupVia(LHPoint& pos, LHPoint& focus, LHPoint& via, float time)
{
	ViaPos = (pos + via) * 0.5f;
	ViaPos.y += via.GetDistance2D(pos) * time;
	float altitude = LH3DIsland::GetAltitude(ViaPos) + 10.0f;
	if (altitude > ViaPos.y)
	{
		ViaPos.y = altitude;
	}
	ViaPending = FlyPending = true;
	FlyPos = pos;
	FlyFocus = focus;
}

void CameraModeNew3::ZoomToCitadel(float x, float z, float distance, float pitch, int toggle)
{
	int     now = GetTickCount();
	LHPoint focus = camera->CameraHeadingZoomer.GetCurrentValue();
	LHPoint origin = camera->CameraOriginZoomer.GetCurrentValue();
	if (now - LastCitadelZoomTime > 500 && toggle)
	{
		if (!HasFight)
		{
			distance = CitadelZoomDistance;
			pitch = CitadelZoomPitch;
			UpdateClickParams(origin, focus, true);
			LHPoint direction = focus - origin;
			direction.Normalize();
			direction *= AverageHitDistance;
			direction += origin;
			float   heading = GCamera::GetHeadingFromPoints(origin, focus);
			LHPoint target = direction;
			target.y = LH3DIsland::GetAltitude(target) + CameraExclusion::Margin;
			LHPoint position;
			GCamera::SetPointFromPointDistanceHeadingAndPitch(&position, target, distance, heading, pitch);
			FlyToPosFoc(position, target, 0.0f);
		}
		LastCitadelZoomTime = now;
		return;
	}
	if (ZoomedToCitadel == true)
	{
		if ((x - focus.x) * (x - focus.x) + (z - focus.z) * (z - focus.z) > CitadelZoomRange * CitadelZoomRange)
		{
			ZoomedToCitadel = false;
		}
	}
	if (ZoomedToCitadel == true)
	{
		FlyToPosFoc(ViewBeforeZoom.Position, ViewBeforeZoom.Focus, 0.4f);
		ZoomedToCitadel = false;
		LastCitadelZoomTime = 0;
	}
	else
	{
		ViewBeforeZoom.Position = origin;
		ViewBeforeZoom.Focus = focus;
		float   heading = GCamera::GetHeadingFromPoints(origin, focus);
		LHPoint target(x, 0.0f, z);
		target.y = LH3DIsland::GetAltitude(target) + CameraExclusion::Margin;
		LHPoint position;
		GCamera::SetPointFromPointDistanceHeadingAndPitch(&position, target, distance, heading, pitch);
		FlyToPosFoc(position, target, 0.4f);
		ZoomedToCitadel = true;
		LastCitadelZoomTime = 0;
	}
	CameraHelp::CameraHelpCallback(CameraHelpReason_ZoomToCitadel, LHPoint(0.0f, 0.0f, 0.0f), 0);
}

void CameraModeNew3::SetHeadingAndPitch(float heading, float pitch) {}

bool CameraModeNew3::IsRotateKeyModifierActive()
{
	if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_ZOOM_ON))
	{
		return false;
	}
	if (HasFight && arena != NULL)
	{
		return true;
	}
	if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_ROTATE_ON))
	{
		return true;
	}
	return false;
}

void CameraModeNew3::SetFocus(const LHPoint& focus)
{
	camera->CameraHeadingZoomer.SetDestinationWithTime(focus, FlyTime);
	ElapsedTime = 0.0f;
}

void CameraModeNew3::ProcessKeyMovement(uint16_t key)
{
	float dt = GGame::g_game->GetCameraTimeInc() * 0.001f;
	StrafeInput = 0.0f;
	ForwardInput = 0.0f;
	ZoomInput = 0.0f;
	RotateInput = 0.0f;
	TiltInput = 0.0f;
	KeyTriconFlags = 0;
	if (!MoveHeld)
	{
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_ZOOM_ON))
		{
			KeyTriconFlags |= CAMERA_TRICON_INPUT_ROTATE | CAMERA_TRICON_INPUT_ZOOM;
		}
		else if (IsRotateKeyModifierActive())
		{
			KeyTriconFlags |= CAMERA_TRICON_INPUT_ROTATE | CAMERA_TRICON_INPUT_PITCH;
		}
	}
	if (GGlobal::Global.EditorMode == false)
	{
#ifdef VERSION_BW1W130
		if (LHSystem::GloveActive && GGame::g_game->MyInterface()->GetHandState() != HAND_STATE_LEASH_INTERACT)
		{
			if (GGame::g_game->script->IsScriptRunning("TeachRotate") ||
			    GGame::g_game->script->IsScriptRunning("TeachPitch") ||
			    GGame::g_game->LandNumber == GAME_LAND_NUMBER_PLAYGROUND)
			{
				if (bP5ClickLevel[P5_THUMB] && !bP5ClickLevel[P5_INDEX] && !bP5ClickLevel[P5_MIDDLE] &&
				    bP5ClickLevel[P5_RING] && bP5ClickLevel[P5_PINKY])
				{
					RotateInput -= fXMickey;
					TiltInput += fYMickey;
				}
			}
			if (bP5ClickLevel[P5_THUMB] && bP5ClickLevel[P5_INDEX] && !bP5ClickLevel[P5_MIDDLE] &&
			    !bP5ClickLevel[P5_RING] && !bP5ClickLevel[P5_PINKY])
			{
				RotateInput -= fXMickey;
				TiltInput += fYMickey;
			}
		}
#endif
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_ROTATE_RIGHT))
		{
			RotateInput -= dt * -400.0f;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_ROTATE_LEFT))
		{
			RotateInput -= dt * 400.0f;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_TILT_DOWN))
		{
			TiltInput -= dt * 400.0f;
		}
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_TILT_UP))
		{
			TiltInput += dt * 400.0f;
		}
	}
	if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_FORWARDS))
	{
		if (IsRotateKeyModifierActive())
		{
			TiltInput -= dt * 400.0f;
		}
		else if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_ZOOM_ON))
		{
			ZoomInput -= dt * 400.0f;
		}
		else
		{
			ForwardInput -= dt * 400.0f;
		}
	}
	if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_BACKWARDS))
	{
		if (IsRotateKeyModifierActive())
		{
			TiltInput += dt * 400.0f;
		}
		else if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_ZOOM_ON))
		{
			ZoomInput += dt * 400.0f;
		}
		else
		{
			ForwardInput += dt * 400.0f;
		}
	}
	if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_LEFT))
	{
		if (IsRotateKeyModifierActive())
		{
			RotateInput -= dt * -400.0f;
		}
		else if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_ZOOM_ON))
		{
			RotateInput -= dt * -400.0f;
		}
		else
		{
			StrafeInput -= dt * 400.0f;
		}
	}
	if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE_RIGHT))
	{
		if (IsRotateKeyModifierActive())
		{
			RotateInput -= dt * 400.0f;
		}
		else if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_ZOOM_ON))
		{
			RotateInput -= dt * 400.0f;
		}
		else
		{
			StrafeInput += dt * 400.0f;
		}
	}

	float originY = camera->CameraOriginZoomer.y.GetCurrentValue();
	float focusY = camera->CameraHeadingZoomer.y.GetCurrentValue();
	float speed;
	if (originY < focusY)
	{
		float height = (focusY - originY) * 3.0f;
		speed = CLAMPED(height, EdgeScrollMinSpeed, EdgeScrollMinSpeed * 4.0f);
	}
	else
	{
		float height = (originY - focusY) * 3.0f;
		speed = CLAMPED(height, EdgeScrollMinSpeed, EdgeScrollMaxSpeed);
	}
	speed = speed * 0.5;

	if (!IsEdgeScrollEnabled())
	{
		return;
	}
	if (MoveHeld &&
	    (HandStatus < CAMERA_MODE_HAND_STATUS_EDGE_LEFT || HandStatus > CAMERA_MODE_HAND_STATUS_EDGE_BOTTOM))
	{
		return;
	}
	if (LHSys.screen.windowed)
	{
		return;
	}
	int width = LHSys.screen.width - 1;
	int height = LHSys.screen.height - 1;
	int edge = width / 8;
	if ((float)sqrt((float)(MouseDelta.x * MouseDelta.x + MouseDelta.y * MouseDelta.y)) == 0.0f)
	{
		return;
	}
	if ((MousePos1.x <= -edge && MouseDelta.x < 0) || (MousePos1.x >= edge + width && MouseDelta.x > 0) ||
	    HandStatus == CAMERA_MODE_HAND_STATUS_EDGE_LEFT || HandStatus == CAMERA_MODE_HAND_STATUS_EDGE_RIGHT)
	{
		float t = (float)(MousePosCurrent.y - height / 2) / height;
		t = t * t * t;
		StrafeVelocity.x += MouseDelta.x * EdgeScrollFactor * speed * dt;
		if (MousePosCurrent.y < height / 2)
		{
			t = -t;
		}
		StrafeVelocity.z += MouseDelta.x * EdgeScrollTurnFactor * t * speed * dt;
		return;
	}
	speed *= 0.87f;
	if ((MousePos1.y <= -edge && MouseDelta.y < 0) || (MousePos1.y >= edge + height && MouseDelta.y > 0) ||
	    HandStatus == CAMERA_MODE_HAND_STATUS_EDGE_TOP || HandStatus == CAMERA_MODE_HAND_STATUS_EDGE_BOTTOM)
	{
		float t = (float)(MousePosCurrent.x - width / 2) / width;
		t = t * t * t;
		StrafeVelocity.y += MouseDelta.y * EdgeScrollFactor * speed * dt;
		if (MousePosCurrent.y < height / 2)
		{
			t = -t;
		}
		StrafeVelocity.z += MouseDelta.y * EdgeScrollTurnFactor * t * speed * dt;
	}
}

void CameraModeNew3::Restart()
{
	Reinitialise(true);
	FlyToPosFoc(CameraView.Position, CameraView.Focus, 0.1f);
}

void CameraModeNew3::FlyToPosFoc(LHPoint& pos, LHPoint& focus, float time)
{
	LHPoint direction = focus - pos;
	direction.Normalize();
	LHPoint closest;
	if (!CameraExclusion::InsideInclusion(pos, direction, &closest, NULL))
	{
		pos = closest;
	}
	ElapsedTime = 0.0f;
	if (time >= 0.0f)
	{
		LHPoint origin = camera->CameraOriginZoomer.GetCurrentValue();
		SetupVia(pos, focus, origin, time);
	}
	if (camera->CameraOriginZoomer.GetCurrentValue().GetRange(pos) > FlySoundDistance * 1.5f)
	{
		GGlobal::Global.audio->PlaySoundEffect(NULL, (GetTickCount() & 3) + 0x2e, 3, 0, 0, 0,
		                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
	}
}

void CameraModeNew3::Reinitialise(bool keep_fight)
{
	bool32_t hadFight = HasFight;
	FightHeadingZoomer.SetPosition(0.0f);
	FightCentreZoomer.SetPosition(LHPoint(0.0f, 0.0f, 0.0f));
	SnapFightZoomers = true;
	LastCitadelZoomTime = 0;
	if (keep_fight && hadFight)
	{
		if (arena == NULL || !arena->IsAvailable() || arena->Creatures[0] == NULL || arena->Creatures[1] == NULL)
		{
			hadFight = false;
			keep_fight = hadFight != 0;
		}
	}
	if (!keep_fight || !hadFight)
	{
		Yaw0 = HALF_PI_F;
		Pitch0 = 0.0f;
		FightDistance = 1.0f;
		FightTimeLeft = 0;
		TimeInArena = 0;
		FightStatus = FIGHT_STATUS_ENDED;
		arena = NULL;
		HasFight = false;
	}
	MousePosPrevious = MousePos1 = MousePosCurrent;
	CameraGrabZoomer.SetPosition(0.0f);
	RotateAroundPoint = false;
	ViaPending = false;
	FlyPending = false;
	ZoomedToCitadel = false;
	IdleTime = 0.0f;
	InputDisabled = false;
	WaitForInputRelease = false;
	RotatePoint = LHPoint(0.0f, 0.0f, 0.0f);
	ActiveTricons = 0;
	memset(TriconAlphas, 0, sizeof(TriconAlphas));
	RotateTriconAngle = 0.0f;
	ElapsedTime = 0.0f;
	HandStatus = CAMERA_MODE_HAND_STATUS_NORMAL;
	LHSys.mouse.MouseWheelAccum = 0;
	LHSys.mouse.AccumDelta.x = 0;
	LHSys.mouse.AccumDelta.y = 0;
	TiltInput = 0.0f;
	RotateInput = 0.0f;
	ZoomInput = 0.0f;
	ForwardInput = 0.0f;
	StrafeInput = 0.0f;
	FromScreenCentre.y = 0.0f;
	FromScreenCentre.x = 0.0f;
	MouseButtons = CAMERA_MODE_MOUSE_STATUS_NONE;
	MouseTriconFlags = 0;
	KeyTriconFlags = 0;
	ActionHeld = false;
	MoveHeld = false;
	ZoomHeld = false;
	RotateAroundMouseHeld = false;
	WasActionHeld = false;
	WasMoveHeld = false;
	WasRotateAroundMouseHeld = false;
	LHPoint focus = camera->CameraHeadingZoomer.GetCurrentValue();
	LHPoint position = camera->CameraOriginZoomer.GetCurrentValue();
	LHPoint direction = position - focus;
	HeadingDistance = sqrt(direction.z * direction.z + direction.x * direction.x + direction.y * direction.y);
	FallbackOrigin = camera->CameraOriginZoomer.GetCurrentValue();
	FallbackHeading = camera->CameraHeadingZoomer.GetCurrentValue();
	StrafeVelocity = LHPoint(0.0f, 0.0f, 0.0f);
	RotateAroundPoint = false;
	GCamera::GetHeadingAndPitchFromPoints(camera->CameraOriginZoomer.GetCurrentValue(),
	                                      camera->CameraHeadingZoomer.GetCurrentValue(), &Pitch1, &Yaw1);
	LHSys.mouse.AccumDelta.x = 0;
	LHSys.mouse.AccumDelta.y = 0;
	LHSys.mouse.MouseWheelAccum = 0;
	ControlMap::MouseWheelDelta = 0;
}

float CameraModeNew3::CalcPerpDistance(LHPoint& line_start, LHPoint& line_end, LHPoint& point)
{
	LHPoint line = line_end - line_start;
	LHPoint offset = point - line_start;
	return fabs(offset.DotProductInline(line) / line_end.GetRange(line_start));
}

void CameraModeNew3::SuggestBestCameraPos(LHPoint pos, LHPoint focus, LHPoint& new_pos, LHPoint& new_focus)
{
	new_focus = focus;
	float heading;
	float pitch;
	GCamera::GetHeadingAndPitchFromPoints(pos, new_focus, &heading, &pitch);
	float distance = new_focus.GetRange(pos);
	if (distance < 50.0f)
	{
		distance += (50.0f - distance) * 0.8f;
	}
	if (distance > 100.0f)
	{
		distance += (100.0f - distance) * 0.1f;
	}
	heading = FindBestAngle(heading, distance, new_focus, pitch, NULL);
	GCamera::SetPointFromPointDistanceHeadingAndPitch(&new_pos, new_focus, distance, heading, pitch);
}

float CameraModeNew3::FindBestAngle(float heading, float distance, LHPoint& focus, float& pitch, float* best_score)
{
	float scores[32];
	memset(scores, 0, sizeof(scores));
	float focusAltitude = focus.y;
	int   i;
	for (i = 0; i < 32; i++)
	{
		float angle = i * PI_F / 16 + heading;
		for (int j = 3; j < 8; j++)
		{
			LHPoint point;
			GCamera::SetPointFromPointDistanceHeadingAndPitch(&point, focus, j * distance * 0.125f, angle, 0.0f);
			point.SetToLandAltitude();
			scores[i] += focusAltitude - point.y;
		}
	}

	int   bestIndex = 0;
	float bestScore = -1.0e20f;
	float nearDistance = distance * 0.3f;
	for (i = 0; i < 32; i++)
	{
		float angle = i * PI_F / 16;
		scores[i] += cos(angle) * 50.0;
		LHPoint point;
		GCamera::SetPointFromPointDistanceHeadingAndPitch(&point, focus, nearDistance, angle + heading, 0.0f);
		point.SetToLandAltitude();
		if (scores[i] > bestScore)
		{
			bestScore = scores[i];
			bestIndex = i;
		}
	}

	LHPoint normal;
	LH3DIsland::GetNormal(focus, &normal);
	float normalHeading;
	float normalPitch;
	GCamera::GetHeadingAndPitchFromPoints(normal + focus, focus, &normalHeading, &normalPitch);
	normalPitch *= 0.5f;
	float oldPitch = pitch * 0.2f;
	pitch = oldPitch + normalPitch * 0.2 + 0.37699114390179034;
	pitch = CLAMPED(pitch, EIGHTH_PI_F, PI_F / 3);
	if (best_score != NULL)
	{
		*best_score = bestScore;
	}
	return bestIndex * PI_F / 16 + heading;
}

void CameraModeNew3::SetNoCross(int no_cross)
{
	if (NoCross < no_cross)
	{
		NoCross = no_cross;
	}
}

void CameraModeNew3::UpdateTricons()
{
	ActiveTricons = 0;
	GetTickCount();
	if (NoCross > 0)
	{
		NoCross -= LH3DTech::g_delta_time;
	}
	if (NoCross < 0)
	{
		NoCross = 0;
	}
#ifdef VERSION_BW1W130
	if (!LHSystem::GloveActive)
	{
#endif
		if (MouseButtons == CAMERA_MODE_MOUSE_STATUS_NONE)
		{
			MouseTriconFlags = CAMERA_TRICON_INPUT_HOVER;
			float bottom = LHSys.screen.windowed ? 0.45f : 0.49f;
			if (FromScreenCentreAbsX > TriconSideThreshold)
			{
				MouseTriconFlags |= CAMERA_TRICON_INPUT_ROTATE;
			}
			if (FromScreenCentre.y > TriconTopThreshold)
			{
				MouseTriconFlags |= CAMERA_TRICON_INPUT_ROTATE;
			}
			if (FromScreenCentre.y > bottom)
			{
				MouseTriconFlags |= CAMERA_TRICON_INPUT_PITCH;
			}
			if ((!HandHit && FromScreenCentre.y < -0.4f) || FromScreenCentre.y < -bottom)
			{
				MouseTriconFlags |=
					CAMERA_TRICON_INPUT_ROTATE | CAMERA_TRICON_INPUT_PITCH | CAMERA_TRICON_INPUT_TOP_EDGE;
			}
			if (MouseTriconFlags & CAMERA_TRICON_INPUT_ROTATE)
			{
				MouseTriconFlags |= CAMERA_TRICON_INPUT_TRACK_ANGLE;
			}
		}
		else if (MouseButtons == CAMERA_MODE_MOUSE_STATUS_LEFT)
		{
			MouseTriconFlags &= ~CAMERA_TRICON_INPUT_HOVER;
			if (MouseTriconFlags & CAMERA_TRICON_INPUT_ROTATE)
			{
				MouseTriconFlags |= CAMERA_TRICON_INPUT_TRACK_ANGLE;
			}
		}
#ifdef VERSION_BW1W130
	}
#endif
	if (TiltInput != 0.0f || HandStatus == CAMERA_MODE_HAND_STATUS_TILTING_TOP_EDGE ||
	    HandStatus == CAMERA_MODE_HAND_STATUS_TILTING)
	{
		KeyTriconFlags |= CAMERA_TRICON_INPUT_PITCH;
	}
	if (RotateInput != 0.0f || HandStatus == CAMERA_MODE_HAND_STATUS_PANNING)
	{
		KeyTriconFlags |= CAMERA_TRICON_INPUT_ROTATE;
	}
	if (HasFight)
	{
		MouseTriconFlags &= ~CAMERA_TRICON_INPUT_PITCH;
	}
	uint32_t flags = MouseTriconFlags;
	if (flags & CAMERA_TRICON_INPUT_PITCH)
	{
		ActiveTricons |=
			(MouseTriconFlags & CAMERA_TRICON_INPUT_HOVER ? CAMERA_TRICON_PITCH_DIM : 0) | CAMERA_TRICON_PITCH;
	}
	if (flags & CAMERA_TRICON_INPUT_ROTATE)
	{
		ActiveTricons |=
			(MouseTriconFlags & CAMERA_TRICON_INPUT_HOVER ? CAMERA_TRICON_ROTATE_DIM : 0) | CAMERA_TRICON_ROTATE;
	}
	if (flags & CAMERA_TRICON_INPUT_ZOOM)
	{
		ActiveTricons |=
			(MouseTriconFlags & CAMERA_TRICON_INPUT_HOVER ? CAMERA_TRICON_ZOOM_DIM : 0) | CAMERA_TRICON_ZOOM;
	}
	if (MouseButtons != CAMERA_MODE_MOUSE_STATUS_LEFT)
	{
		if (RotateAroundMouseHeld)
		{
			flags |= CAMERA_TRICON_INPUT_ROTATE | CAMERA_TRICON_INPUT_PITCH;
			flags &= ~CAMERA_TRICON_INPUT_TRACK_ANGLE;
			RotateTriconAngle = 0.0f;
		}
		if (!(ActiveTricons & CAMERA_TRICON_PITCH) && (KeyTriconFlags & CAMERA_TRICON_INPUT_PITCH))
		{
			ActiveTricons = (ActiveTricons & ~CAMERA_TRICON_PITCH_DIM) | CAMERA_TRICON_PITCH |
			                (TiltInput != 0.0f ? 0 : CAMERA_TRICON_PITCH_DIM);
		}
		if (!(ActiveTricons & CAMERA_TRICON_ROTATE) && (KeyTriconFlags & CAMERA_TRICON_INPUT_ROTATE))
		{
			ActiveTricons = (ActiveTricons & ~CAMERA_TRICON_ROTATE_DIM) | CAMERA_TRICON_ROTATE |
			                (RotateInput != 0.0f ? 0 : CAMERA_TRICON_ROTATE_DIM);
			flags &= ~CAMERA_TRICON_INPUT_TRACK_ANGLE;
			RotateTriconAngle = 0.0f;
		}
		if (!(ActiveTricons & CAMERA_TRICON_ZOOM) && (KeyTriconFlags & CAMERA_TRICON_INPUT_ZOOM))
		{
			ActiveTricons = (ActiveTricons & ~CAMERA_TRICON_ZOOM_DIM) |
			                ((ZoomInput != 0.0f ? 0 : CAMERA_TRICON_ZOOM_DIM) + CAMERA_TRICON_ZOOM);
		}
	}
	if (CameraGrabZoomer.GetCurrentValue() > 0.5f)
	{
		ActiveTricons = CAMERA_TRICON_ZOOM;
	}
	if (!(GetCameraFeatures() & CAMERA_FEATURE_PITCH))
	{
		ActiveTricons &= ~(CAMERA_TRICON_PITCH | CAMERA_TRICON_PITCH_DIM);
	}
	if (!(GetCameraFeatures() & CAMERA_FEATURE_ROTATE))
	{
		ActiveTricons &= ~(CAMERA_TRICON_ROTATE | CAMERA_TRICON_ROTATE_DIM);
	}
	if (!(GetCameraFeatures() & CAMERA_FEATURE_ZOOM))
	{
		ActiveTricons &= ~(CAMERA_TRICON_ZOOM | CAMERA_TRICON_ZOOM_DIM);
	}
	if ((GetCameraFeatures() & CAMERA_FEATURE_HELP) && !GGame::g_game->MyInterface()->IsInInfluence())
	{
		ActiveTricons |= CAMERA_TRICON_HELP;
	}
	if (flags & CAMERA_TRICON_INPUT_TRACK_ANGLE)
	{
		RotateTriconAngle = atan360(FromScreenCentre.x, FromScreenCentre.y) - HALF_PI_F;
	}
	if (MouseTriconFlags & CAMERA_TRICON_INPUT_TOO_FAR_AWAY)
	{
		if ((GetTickCount() / 200) & 1)
		{
			ActiveTricons = CAMERA_TRICON_HELP;
		}
		else
		{
			ActiveTricons &= ~CAMERA_TRICON_HELP;
		}
	}
	if (InputDisabled || WaitForInputRelease)
	{
		ActiveTricons = 0;
	}
	if (WaitForInputRelease && (GetCameraFeatures() & CAMERA_FEATURE_HELP))
	{
		ActiveTricons |= CAMERA_TRICON_HELP;
	}
}

void CameraModeNew3::UpdateClickParams(LHPoint& pos, LHPoint& focus, bool grab)
{
	ClickTime = GetTickCount();
	ClickFromScreenCentre = FromScreenCentre;
	ClickDrag.x = ClickDrag.y = 0.0f;
	MousePosPrevious = MousePosCurrent;
	MousePosAccumulated = MousePosCurrent;
	if (grab)
	{
		LastGrabMouseHitPoint = MouseHitPoint;
	}
	ClickHandHit = HandHit;
	if (grab)
	{
		ClickPerpDistance = CalcPerpDistance(pos, focus, MouseHitPoint);
		CurrentFocus = focus;
	}
	ClickOrigin = pos;

	LHPoint middle = (pos + focus) * 0.5f;
	HeightAboveLand = pos.y - LH3DIsland::GetAltitude(middle);

	ClickPlaneNormal = LHPoint(0.0f, 1.0f, 0.0f);
	GCamera::GetHeadingAndPitchFromPoints(pos, focus, &Pitch1, &Yaw1);

	LHPoint ground = pos;
	ground.y = LH3DIsland::GetAltitude(ground);
	if (ground.y > LastGrabMouseHitPoint.y)
	{
		ground.y = LastGrabMouseHitPoint.y;
	}
	LHPoint forward = LastGrabMouseHitPoint - ground;
	LHPoint up(0.0f, 1.0f, 0.0f);
	forward.Normalize();
	LHPoint side;
	side = up ^ forward;
	side.Normalize();
	up = forward ^ side;
	up.Normalize();
	ClickPlaneNormal = up;
	ClickPlaneNormal.Normalize();
	ClickPlaneDistance = ClickPlaneNormal.DotProductInline(MouseHitPoint);
	ClickCameraPos = pos;
	ClickCameraFocus = focus;
	LH3DTech::UpdateWorldToCamera(ClickWorldToCamera, pos, focus, false);
	FocusDistance = pos.GetRange(focus);

	AverageHitDistance = 1.0f / 50.0f;
	int count = 1;
	for (int i = 0; i < 16; i++)
	{
		LHCoord screenPos;
		screenPos.x = LHSys.screen.Width() / 2;
		screenPos.y = LHSys.screen.Height() * i / 16;
		LHPoint hit;
		if (LH3DIsland::RayCastFrom2DPoint(screenPos, &hit.x, &hit.z, true, 0.0f))
		{
			hit.SetToLandAltitude();
			count++;
			AverageHitDistance += 1.0f / hit.GetRange(pos);
		}
	}
	AverageHitDistance = 1.0f / (AverageHitDistance / count);

	float heading;
	float pitch;
	GCamera::GetHeadingAndPitchFromPoints(pos, focus, &heading, &pitch);
	float t = pitch / PI_F / 6.0f;
	t = CLAMPED(t, 0.0f, 1.0f);
	AverageHitDistance += (HeadingDistance - AverageHitDistance) * t;
}

float CameraModeNew3::GetAltitude(LHPoint& pos)
{
	float altitude = LH3DIsland::GetAltitude(pos);
	if (CameraExclusion::UseExclusions)
	{
		for (CameraExclusion* exclusion = NearbyExclusions; exclusion != NULL; exclusion = exclusion->NextNearby)
		{
			if (exclusion->type == EXCLUSIONTYPE_DOME)
			{
				float dx = exclusion->pos.x - pos.x;
				float dz = exclusion->pos.z - pos.z;
				float radiusSq = exclusion->Radius * exclusion->Radius;
				if (dz * dz + dx * dx < radiusSq)
				{
					float x = pos.x - exclusion->pos.x;
					float z = pos.z - exclusion->pos.z;
					float height = sqrt(1.0f - (z * z + x * x) / radiusSq) * exclusion->Height + exclusion->pos.y;
					altitude = max(altitude, height);
				}
			}
		}
	}
	return altitude;
}

void CameraModeNew3::SetAltitudeAndNormal(LHPoint& pos, LHPoint& normal)
{
	float altitude = LH3DIsland::GetAltitude(pos);
	LH3DIsland::GetNormal(pos, &normal);
	for (CameraExclusion* exclusion = NearbyExclusions; exclusion != NULL; exclusion = exclusion->NextNearby)
	{
		if (exclusion->type == EXCLUSIONTYPE_DOME)
		{
			float dx = exclusion->pos.x - pos.x;
			float dz = exclusion->pos.z - pos.z;
			float radiusSq = exclusion->Radius * exclusion->Radius;
			if (dz * dz + dx * dx < radiusSq)
			{
				LHPoint offset = pos - exclusion->pos;
				float height = sqrt(1.0f - (offset.x * offset.x + offset.z * offset.z) / radiusSq) * exclusion->Height +
				               exclusion->pos.y;
				if (height > altitude)
				{
					normal = offset;
					normal.Normalize();
					altitude = height;
				}
			}
		}
	}
	pos.y = altitude;
}

void CameraModeNew3::DragFocusOntoLand(LHPoint& pos, LHPoint& focus)
{
	float distance = HeadingDistance;
	if (ScreenCentreHit)
	{
		distance = (pos - ScreenCentreHitPoint).GetNorme();
	}
	distance -= 1.0f;
	if (distance < 0.1f)
	{
		distance = 0.1f;
	}
	focus -= pos;
	focus.Normalize();
	focus *= distance;
	focus += pos;
	CurrentFocus = focus;
}

bool32_t CameraModeNew3::IsEdgeScrollEnabled()
{
	if (EdgeScrollEnabled && (CameraHelp::EnabledFeatures & CAMERA_FEATURE_EDGE_SCROLL))
	{
		return true;
	}
	return false;
}

bool CameraModeNew3::UpdateStrafe(LHPoint& pos, LHPoint& focus, float& yaw, float& pitch, float time,
                                  unsigned long help_flags)
{
	if (!(GetCameraFeatures() & CAMERA_FEATURE_EDGE_SCROLL))
	{
		StrafeVelocity.SetNull();
		return false;
	}
	bool  wasStopped = StrafeVelocity.GetNormeSq() < StrafeStopSpeedSq;
	float dx = time * StrafeVelocity.x;
	float dy = time * StrafeVelocity.y;
	float dz = time * StrafeVelocity.z;
	if (GetCameraFeatures() & CAMERA_FEATURE_MOVE)
	{
		if (dx != 0.0f || dy != 0.0f)
		{
			CameraHelp::CameraHelpCallback(CameraHelpReason_Dragging, pos, help_flags);
		}
		double slope = tan(pitch);
		slope = CLAMPED(slope, 0.2f, 2.0);
		LHPoint  move(dx * -0.16f, 0.0f, dy * 0.16f / slope);
		LHMatrix rotation;
		rotation.SetRotationY(-yaw);
		rotation.TransformPoint(move);
		pos += move;
		focus += move;
		CurrentFocus += move;
	}
	if (dz != 0.0f && (GetCameraFeatures() & CAMERA_FEATURE_ROTATE))
	{
		float turn = dz * PI_F;
		yaw += turn / LHSys.screen.width;
		if (fabs(dz) > 0.01f)
		{
			CameraHelp::CameraHelpCallback(CameraHelpReason_Rotate, pos, help_flags);
			if (dz > 0.0f)
			{
				CameraHelp::CameraHelpCallback(CameraHelpReason_RotatePositive, pos, help_flags);
			}
			if (dz < 0.0f)
			{
				CameraHelp::CameraHelpCallback(CameraHelpReason_RotateNegative, pos, help_flags);
			}
			SmoothStrafeSpeedX(turn / LHSys.screen.width, time);
		}
	}
	bool isStopped = StrafeVelocity.GetNormeSq() < StrafeStopSpeedSq;
	if (wasStopped && !isStopped)
	{
		UpdateClickParams(pos, focus, true);
	}
	return dz != 0.0f;
}

#ifdef VERSION_BW1WCI
bool32_t CameraModeNew3::IsLockedForMovement()
{
	if (!CanQuitFight() && HasFight)
	{
		return true;
	}
	return IsScriptedMode();
}

bool32_t CameraModeNew3::CanQuitFight()
{
	return !GGame::g_game->script->StayInFightCamera;
}
#endif

bool CameraModeNew3::WantToQuitFight(LHPoint pos, LHPoint focus, float scale)
{
	if (HasFight && arena != NULL && ScreenCentreHit)
	{
#ifdef VERSION_BW1WCI
		if (GGame::g_game->script->StayInFightCamera || !CanQuitFight())
		{
			return false;
		}
#endif
		LHPoint arenaPos;
		GLandscape::ConvertMapCoordToLandscapePoint(arena->GetPos(), arenaPos);
		if (arenaPos.GetDistance2D(focus) > arena->GetRadius() * scale * 3.2f &&
		    arenaPos.GetDistance2D(pos) > arena->GetRadius() * scale * 4.2f)
		{
			return true;
		}
		if (arenaPos.GetDistance2D(pos) > arena->GetRadius() * scale * 6.0f)
		{
			return true;
		}
	}
	return false;
}

void CameraModeNew3::StartFight(GArena* new_arena)
{
	if (new_arena == NULL || new_arena->Creatures[0] == NULL || new_arena->Creatures[1] == NULL)
	{
		return;
	}
	HasFight = true;
	arena = new_arena;
	bool start = true;
	if (WantToQuitFight(LH3DTech::GetCameraPosition(), ScreenCentreHitPoint, 1.0f))
	{
		start = false;
	}
	if (new_arena->GetCreature(0)->GetPlayer() == GGame::g_game->MyPlayer() ||
	    new_arena->GetCreature(1)->GetPlayer() == GGame::g_game->MyPlayer())
	{
		if ((new_arena->GetCreature(0)->GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT) ||
		    (new_arena->GetCreature(1)->GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT))
		{
			start = true;
		}
	}
	if (start)
	{
		FightDistance = FightStartDistance;
		Yaw0 = HALF_PI_F;
		Pitch0 = PI_F * 0.13f;
		FightStatus = FIGHT_STATUS_FIGHTING;
		FightTimeLeft = 0;
		FightPitched = false;
		FightRotated = false;
		FightZoomed = false;
		SnapFightZoomers = true;
		FightHeadingZoomer.SetPosition(0.0f);
		FightCentreZoomer.SetPosition(LHPoint(0.0f, 0.0f, 0.0f));
		ElapsedTime = 0.0f;
		LHPoint arenaPos;
		GLandscape::ConvertMapCoordToLandscapePoint(arena->GetPos(), arenaPos);
		float   radius = new_arena->GetRadius();
		LHPoint focus;
		LHPoint newPos;
		LHPoint newFocus;
		focus = arenaPos + LHPoint(1.0f, 0.5f, 0.0f) * radius;
		SuggestBestCameraPos(arenaPos, focus, newPos, newFocus);
		FlyToPosFoc(newPos, newFocus, 0.0f);
	}
	else
	{
		HasFight = false;
		arena = NULL;
		GInterfaceStatus* status = GGame::g_game->MyInterfaceStatus();
		if (status != NULL)
		{
			if (new_arena->GetCreature(0)->GetPlayer() == GGame::g_game->MyPlayer())
			{
				status->guidance->HelpSpritesCreatureFight(*new_arena->Creatures[0]);
			}
			else if (new_arena->GetCreature(1)->GetPlayer() == GGame::g_game->MyPlayer())
			{
				status->guidance->HelpSpritesCreatureFight(*new_arena->Creatures[1]);
			}
		}
	}
}

void CameraModeNew3::EndFightSoon(int force)
{
#ifdef VERSION_BW1WCI
	if (CanQuitFight() || force)
#else
	if (AutoEndFight || force)
#endif
	{
		if (FightStatus == FIGHT_STATUS_FIGHTING)
		{
			if (FightTimeLeft <= 0)
			{
				FightTimeLeft = 3000;
			}
			FightStatus = FIGHT_STATUS_ENDING;
		}
	}
}

void CameraModeNew3::EndFightNow(int force)
{
#ifdef VERSION_BW1WCI
	if (CanQuitFight() || force)
#else
	if (AutoEndFight || force)
#endif
	{
		HasFight = false;
		arena = NULL;
		FightTimeLeft = 0;
		FightStatus = FIGHT_STATUS_ENDED;
	}
}

bool32_t CameraModeNew3::CanPlayerGestureWhenCameraMoving()
{
	if (HasFight && arena != NULL)
	{
		return true;
	}
	return false;
}

void CameraModeNew3::Validate()
{
	if (arena == NULL || !arena->IsAvailable() || arena->Creatures[0] == NULL || arena->Creatures[1] == NULL)
	{
		if (HasFight)
		{
			EndFightSoon(1);
		}
		arena = NULL;
	}
}

// BW1W120 0045a8c0 BW1M119 inlined
static float NormaliseAngle(float angle)
{
	if (angle >= -PI_F && angle <= PI_F)
	{
		return angle;
	}
	float turns = angle * (1 / TWO_PI);
	angle = (turns - (int)turns) * TWO_PI;
	if (angle > PI_F)
	{
		angle -= TWO_PI;
	}
	if (angle < -PI_F)
	{
		angle += TWO_PI;
	}
	if (angle > PI_F)
	{
		angle -= TWO_PI;
	}
	if (angle < -PI_F)
	{
		angle += TWO_PI;
	}
	return angle;
}

void CameraModeNew3::Update()
{
	bool viewChanged = false;
	if (HasFight)
	{
		TimeInArena = 0;
		if (FightStatus == FIGHT_STATUS_ENDING)
		{
			FightTimeLeft -= GGame::g_game->TimeInc;
			if (FightTimeLeft < 0)
			{
				FightStatus = FIGHT_STATUS_ENDED;
			}
		}
		if (FightStatus == FIGHT_STATUS_ENDED)
		{
			EndFightNow(1);
		}
		else if (arena == NULL || !arena->IsAvailable())
		{
			EndFightSoon(1);
			arena = NULL;
		}
	}

	static LHPoint MapCentre(HalfMapSize, 0.0f, HalfMapSize);

	float   dt = GGame::g_game->GetCameraTimeInc() * 0.001f;
	LHPoint originDest = camera->CameraOriginZoomer.GetDestination();
	LHPoint focusDest = camera->CameraHeadingZoomer.GetDestination();
	if (HasFight && arena != NULL &&
	    (MouseButtons == CAMERA_MODE_MOUSE_STATUS_NONE || MouseButtons == CAMERA_MODE_MOUSE_STATUS_MIDDLE))
	{
		CurrentFocus = focusDest;
		FightZoomed = false;
		FightRotated = false;
		FightPitched = false;
	}
	LHPoint pos = originDest;
	LHPoint origin = camera->CameraOriginZoomer.GetCurrentValue();
	LHPoint focus = camera->CameraHeadingZoomer.GetCurrentValue();
	if (RotateAroundPoint)
	{
		focusDest = CurrentFocus = RotatePoint;
	}

	WasMoveHeld = MoveHeld;
	WasActionHeld = ActionHeld;
	WasRotateAroundMouseHeld = RotateAroundMouseHeld;
	MouseDelta = LHCoord(0, 0);
	if (InputDisabled == false)
	{
		HAND_STATE handState = GGame::g_game->MyInterface()->HandState.GetState();
		MoveHeld = handState == HAND_STATE_GRIP_LANDSCAPE;
		ActionHeld = GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_ACTION);
		ZoomHeld = handState == HAND_STATE_ZOOM_LANDSCAPE;
		if (handState == HAND_STATE_FIGHT)
		{
			MoveHeld = GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE);
		}
		if (LHSys.screen.MsWindowHandle == GetFocus() && (LHSys.mouse.Buttons & 1) && (LHSys.mouse.Buttons & 2))
		{
			ZoomHeld = true;
			ActionHeld = false;
			MoveHeld = false;
		}
		HelpTriconState = HELP_TRICON_STATE_NONE;
		if (GGame::g_game->MyInterface()->GetCollide().GetObjectA() != NULL)
		{
			HelpTriconState = HELP_TRICON_STATE_OBJECT_UNDER_HAND;
		}
		if (ActionHeld)
		{
			HelpTriconState = HELP_TRICON_STATE_ACTION;
		}
		if (ZoomHeld)
		{
			MousePosPrevious = MousePosCurrent;
		}
#ifdef VERSION_BW1W130
		if (LHSystem::GloveActive)
		{
			MouseDelta.Set(fXMickey, fYMickey);
			LHCoord delta = ControlMap::DeltaPos();
			MouseDelta.Add(delta.X(), delta.Y());
			if (GGame::g_game->MyInterface()->GetHandState() != HAND_STATE_GRIP_LANDSCAPE &&
			    GGame::g_game->MyInterface()->GetHandState() != HAND_STATE_IN_THROW)
			{
				MousePosCurrent.Set(nXPos, nYPos);
			}
			else
			{
				float pitch = GGame::g_game->GetCamera()->CalculatePitch();
				MousePosCurrent.Set(nXPos, sin(pitch) * nYPos + cos(pitch) * nZPos);
			}
			if (bP5ClickLevel[P5_THUMB] && !bP5ClickLevel[P5_INDEX] && !bP5ClickLevel[P5_MIDDLE] &&
			    bP5ClickLevel[P5_RING] && bP5ClickLevel[P5_PINKY])
			{
				GGame::g_game->control_map->BindableActionStates[BINDABLE_ACTION_ROTATE_AROUND_MOUSE_ON] = true;
				RotateAroundMouseHeld = true;
			}
			else
			{
				RotateAroundMouseHeld = false;
			}
		}
		else
		{
			MouseDelta = ControlMap::DeltaPos();
			MousePosCurrent = LHSys.mouse.Pos();
		}
#endif
		RotateAroundMouseHeld = GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_ROTATE_AROUND_MOUSE_ON);
#ifndef VERSION_BW1W130
		MouseDelta = ControlMap::DeltaPos();
#endif
		LHSys.mouse.ClearDeltaPos();
		ControlMap::MouseDelta = LHCoord(0, 0);
#ifndef VERSION_BW1W130
		MousePosCurrent = LHSys.mouse.Pos();
#endif
		if (ZoomHeld || (MoveHeld && ActionHeld))
		{
			ZoomHeld = true;
			ActionHeld = false;
			MoveHeld = false;
		}
		if (WaitForInputRelease)
		{
			if (!MoveHeld && !ActionHeld && !RotateAroundMouseHeld && !ZoomHeld && StrafeInput == 0.0f &&
			    ZoomInput == 0.0f && ForwardInput == 0.0f && TiltInput == 0.0f && RotateInput == 0.0f)
			{
				WaitForInputRelease = false;
			}
			else
			{
				ZoomHeld = false;
				RotateAroundMouseHeld = false;
				ActionHeld = false;
				MoveHeld = false;
				RotateInput = 0.0f;
				TiltInput = 0.0f;
				ZoomInput = 0.0f;
				ForwardInput = 0.0f;
				StrafeInput = 0.0f;
			}
		}
		if (!(GetCameraFeatures() & CAMERA_FEATURE_ZOOM_LANDSCAPE))
		{
			RotateAroundMouseHeld = false;
			ZoomHeld = false;
		}
	}
	else
	{
		MouseDelta.x = 0;
		MouseDelta.y = 0;
		LHSys.mouse.AccumDelta.Set(0, 0);
		RotateAroundMouseHeld = false;
		ZoomHeld = false;
		ActionHeld = false;
		MoveHeld = false;
		CHand* hand = GGame::g_game->MyInterface()->GetRenderHand();
		MousePosCurrent = hand->ScreenPos;
		KeyTriconFlags = 0;
		InputActive = false;
		RotateInput = 0.0f;
		TiltInput = 0.0f;
		ZoomInput = 0.0f;
		ForwardInput = 0.0f;
		StrafeInput = 0.0f;
	}
	SetTurnOffMouseMove(RotateAroundMouseHeld || ZoomHeld);

	int mouseInsideX = 1;
	int mouseInsideY = 1;
	if ((MousePosCurrent.x > 0 && MousePosCurrent.x < LHSys.screen.width - 1) || LHSys.screen.windowed)
	{
		MousePos1.x = MousePosCurrent.x;
	}
	else
	{
		MousePos1.x += MouseDelta.x;
		mouseInsideX = 0;
	}
	if ((MousePosCurrent.y > 0 && MousePosCurrent.y < LHSys.screen.height - 1) || LHSys.screen.windowed)
	{
		MousePos1.y = MousePosCurrent.y;
	}
	else
	{
		MousePos1.y += MouseDelta.y;
		mouseInsideY = 0;
	}
	MousePosAccumulated.y += MouseDelta.Y();
	MousePosAccumulated.x += MouseDelta.X();
	if (RotateAroundMouseHeld)
	{
		ActionHeld = false;
		MoveHeld = false;
		RotateInput += MouseDelta.x * TiltMouseFactor;
		TiltInput -= MouseDelta.y * RotateMouseFactor;
		if (!WasRotateAroundMouseHeld)
		{
			RotateAroundMousePos = MousePosCurrent;
		}
		else
		{
			MousePosCurrent = RotateAroundMousePos;
		}
	}

	static LHCoord GrabMousePos;
	if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_ZOOM_ON) &&
	    GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_ROTATE_ON))
	{
		static Object* GrabObject = NULL;
		// BW1W120 009ce6cc
		static float   GrabDistance = 50.0f;
		static LHPoint GrabCentre;
		static LHPoint GrabSide;
		static LHPoint GrabUp;
		static LHPoint GrabForward;
		static float   GrabRadius;
		static float   GrabHeading;
		static float   GrabPitch;
		if (CameraGrabZoomer.GetCurrentValue() < 0.01f)
		{
			GrabMousePos = MousePosCurrent;
			GrabStartOrigin = originDest;
			GrabStartFocus = focusDest;
			GrabCentre = GGame::g_game->MyInterface()->GetRenderHand()->Get3DObject()->matrix.GetPos();
			GrabObject = GGame::g_game->MyInterface()->GetHandRenderCollide().GetObjectA();
			if (GrabObject != NULL)
			{
				GLandscape::ConvertMapCoordToLandscapePoint(GrabObject->Pos, GrabCentre);
			}
			GrabCentre.y = LH3DIsland::GetAltitude(GrabCentre);
			GCamera::GetHeadingAndPitchFromPoints(originDest, focusDest, &GrabHeading, &GrabPitch);
			float distance = originDest.GetRange(focusDest);
			if (distance > 300.0f)
			{
				GrabRadius = 50.0f;
			}
			else if (distance < 50.0f)
			{
				GrabRadius = 10.0f;
			}
			else
			{
				GrabRadius = 15.0f;
			}
			GrabPitch = (GrabPitch + (PI_F * 3 / 4)) * 0.25f;
			GrabDistance = GrabRadius;
			LHPoint point;
			GCamera::SetPointFromPointDistanceHeadingAndPitch(&point, focusDest, GrabRadius, GrabHeading, GrabPitch);
			GrabForward = point - focusDest;
			GrabForward.Normalize();
			GrabUp = LHPoint(0.0f, 1.0f, 0.0f);
			GrabSide = GrabUp ^ GrabForward;
			GrabSide.Normalize();
			GrabUp = GrabForward ^ GrabSide;
			GrabUp.Normalize();
			MousePosPrevious = MousePosCurrent;
		}
		if (GrabObject != NULL)
		{
			if (GrabObject->IsAvailable())
			{
				GLandscape::ConvertMapCoordToLandscapePoint(GrabObject->Pos, GrabCentre);
				GGame::g_game->MyInterface()->GetRenderHand()->SetPos(GrabCentre);
			}
			else
			{
				GrabObject = NULL;
			}
		}
		GrabCentre.y = LH3DIsland::GetAltitude(GrabCentre);
		GrabFocus = GrabCentre;
		GCamera::SetPointFromPointDistanceHeadingAndPitch(&GrabOrigin, GrabFocus, GrabRadius, GrabHeading, GrabPitch);
		CameraGrabZoomer.SetDestination(1.0f, 0.5f);
	}
	else
	{
		CameraGrabZoomer.SetDestination(0.0f, 0.5f);
	}
	CameraGrabZoomer.Update(dt);

	int wheel = 0;
	if (InputDisabled == false && CameraGrabZoomer.GetCurrentValue() < 0.01f)
	{
		if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_ZOOM_OUT))
		{
			wheel = ControlMap::MouseWheelDelta != 0 ? ControlMap::MouseWheelDelta : -120;
		}
		else if (GGame::g_game->control_map->IsActionPerformed(BINDABLE_ACTION_ZOOM_IN))
		{
			wheel = ControlMap::MouseWheelDelta != 0 ? ControlMap::MouseWheelDelta : 120;
		}
		ControlMap::MouseWheelDelta = 0;
	}
	ZoomInput -= wheel * WheelZoomFactor;
	static int ZoomTilting = 0;
	static int ZoomStartX = 0;
	if (ZoomHeld)
	{
		ZoomInput += MouseDelta.y * ZoomMouseFactor;
		float threshold = LHSys.screen.width * ZoomTiltThreshold;
		if (abs(MouseDelta.x) > threshold || abs(MousePosCurrent.x - ZoomStartX) > threshold)
		{
			ZoomTilting = 1;
		}
		if (ZoomTilting)
		{
			RotateInput += MouseDelta.x * ZoomMouseFactor;
		}
	}
	else
	{
		ZoomTilting = 0;
		ZoomStartX = MousePosCurrent.x;
	}
	InputActive = ZoomInput != 0.0f || StrafeInput != 0.0f || ForwardInput != 0.0f || RotateInput != 0.0f ||
	              TiltInput != 0.0f || RotateAroundMouseHeld;
	bool keyMoving = ZoomInput != 0.0f || RotateInput != 0.0f || TiltInput != 0.0f || RotateAroundMouseHeld;

	FromScreenCentre.x = (float)MousePosCurrent.x / LHSys.screen.width - 0.5f;
	bool keyMoved = false;
	bool keepFocus = true;
	bool keepOrigin = false;
	int  screenHeight = LHSys.screen.Height();
	int  visibleHeight = screenHeight;
	if (GGame::g_game->help_system->WideScreen)
	{
		visibleHeight = screenHeight - (int)(LH3DTech::g_info_transform.resolution.y -
		                                     LH3DTech::g_info_transform.resolution.x * (9.0f / 16.0f));
	}
#ifdef VERSION_BW1W130
	if (LHSystem::GloveActive)
	{
		FromScreenCentre.y = (float)(nYPos - LHSys.screen.Height() / 2) / visibleHeight;
	}
	else
#endif
	{
		FromScreenCentre.y = (float)(MousePosCurrent.y - LHSys.screen.Height() / 2) / visibleHeight;
	}
	ClickDrag.x += (float)MouseDelta.x / visibleHeight;
	ClickDrag.y += (float)MouseDelta.y / LHSys.screen.width;
	FromScreenCentreAbsX = fabs(FromScreenCentre.x);
	FromScreenCentreAbsY = fabs(FromScreenCentre.y);
	HandHit = LH3DIsland::RayCastFrom2DPoint(MousePosCurrent, &MouseHitPoint.x, &MouseHitPoint.z, true, 0.0f);
	LHScreen& screen = LHSystem::GetScreen();
	LHCoord   screenCentre(screen.Width() / 2, screen.Height() / 2);
	ScreenCentreHit =
		LH3DIsland::RayCastFrom2DPoint(screenCentre, &ScreenCentreHitPoint.x, &ScreenCentreHitPoint.z, true, 0.0f);
	MouseHitPoint.y = LH3DIsland::GetAltitude(MouseHitPoint);
	ScreenCentreHitPoint.y = LH3DIsland::GetAltitude(ScreenCentreHitPoint);

	if (ElapsedTime > FlyAccelerateTime * 3.0f)
	{
		if (WantToQuitFight(originDest, ScreenCentreHitPoint, 0.75f) && (MouseButtons & CAMERA_MODE_MOUSE_STATUS_LEFT))
		{
			EndFightNow(0);
			UpdateClickParams(originDest, focusDest, true);
		}
	}
	if (ScreenCentreHit && !HasFight)
	{
		GArena* found = GGame::g_game->GameLists.arenas.head;
		for (; found != NULL; found = GGame::g_game->GameLists.arenas.GetNext(found))
		{
			LHPoint arenaPos;
			GLandscape::ConvertMapCoordToLandscapePoint(found->GetPos(), arenaPos);
			if (arenaPos.GetDistance2DSq(originDest) < found->GetRadius() * found->GetRadius() &&
			    arenaPos.GetDistance2DSq(focusDest) < found->GetRadius() * found->GetRadius() &&
			    found->Creatures[0] != NULL && found->Creatures[1] != NULL)
			{
				break;
			}
		}
#ifdef VERSION_BW1WCI
		if (GGame::g_game->script->StayInFightCamera)
		{
			found = GGame::g_game->GameLists.arenas.head;
			for (; found != NULL; found = GGame::g_game->GameLists.arenas.GetNext(found))
			{
				if (found->Creatures[0] == GGame::g_game->MyPlayer()->GetCreature() ||
				    found->Creatures[1] == GGame::g_game->MyPlayer()->GetCreature())
				{
					StartFight(found);
					break;
				}
			}
			found = NULL;
		}
#endif
		if (found != NULL)
		{
			TimeInArena += LH3DTech::g_delta_time;
			if (TimeInArena > 1000)
			{
				StartFight(found);
			}
		}
	}

	NearbyExclusions = NULL;
	for (CameraExclusion* exclusion = CameraExclusion::ExclusionList; exclusion != NULL; exclusion = exclusion->next)
	{
		float dx = exclusion->pos.x - originDest.x;
		float dz = exclusion->pos.z - originDest.z;
		float margin = CameraExclusion::Margin * 2.0f;
		float radius = margin + exclusion->Radius;
		if (dz * dz + dx * dx < radius * radius)
		{
			if (exclusion->type != EXCLUSIONTYPE_DOME || originDest.y - exclusion->pos.y < margin + exclusion->Height)
			{
				exclusion->NextNearby = NearbyExclusions;
				NearbyExclusions = exclusion;
			}
		}
	}
	if (ScreenCentreHit)
	{
		HeadingDistance = ScreenCentreHitPoint.GetRange(originDest);
	}
	else
	{
		HeadingDistance = AverageHitDistance;
	}
	if (HeadingDistance < 10.0f)
	{
		HeadingDistance = 10.0f;
	}
	if (HandHit)
	{
		CalcPerpDistance(originDest, focusDest, MouseHitPoint);
	}

	float maxPitch = MaxPitch;
	int   buttons = CAMERA_MODE_MOUSE_STATUS_NONE;
	if (abs(MouseDelta.x) > 2 || abs(MouseDelta.y) > 2)
	{
		IdleTime = 0.0f;
	}
	if (!MoveHeld && WasMoveHeld)
	{
		buttons = CAMERA_MODE_MOUSE_STATUS_NONE;
	}
	if (MoveHeld)
	{
		buttons |= CAMERA_MODE_MOUSE_STATUS_LEFT;
	}
	if (InputActive)
	{
		buttons |= CAMERA_MODE_MOUSE_STATUS_MIDDLE;
		if (!keyMoving && buttons == CAMERA_MODE_MOUSE_STATUS_BOTH)
		{
			buttons = CAMERA_MODE_MOUSE_STATUS_LEFT;
			InputActive = false;
			ForwardInput = 0.0f;
			StrafeInput = 0.0f;
		}
	}
	if (!MoveHeld && !ZoomHeld && !RotateAroundMouseHeld && !InputActive)
	{
		IdleTime += dt;
	}
	else
	{
		IdleTime = 0.0f;
	}
	if (InputActive || buttons || MoveHeld || RotateAroundMouseHeld || ZoomHeld)
	{
		FlyPending = false;
	}
	bool dragging = true;
	if (!InputActive)
	{
		if (!((MoveHeld || RotateAroundMouseHeld || ZoomHeld) && (abs(MouseDelta.x) > 2 || abs(MouseDelta.y) > 2)))
		{
			dragging = false;
		}
	}
	Dragging = dragging;

	bool autoPitched = false;
	if ((GetCameraFeatures() & CAMERA_FEATURE_AUTO_PITCH) &&
	    (buttons == CAMERA_MODE_MOUSE_STATUS_NONE || buttons == CAMERA_MODE_MOUSE_STATUS_MIDDLE))
	{
		float heading;
		float pitch;
		GCamera::GetHeadingAndPitchFromPoints(originDest, CurrentFocus, &heading, &pitch);
		TiltInput = (CameraHelp::AutoPitch - pitch) * 0.2f;
		if (fabs(TiltInput) > 0.01f)
		{
			TiltInput = (TiltInput > -dt ? min(TiltInput, dt) : -dt) * -150.0f;
			autoPitched = true;
			keepOrigin = true;
			buttons = CAMERA_MODE_MOUSE_STATUS_MIDDLE;
		}
		else
		{
			TiltInput = 0.0f;
		}
	}
	if (buttons != MouseButtons || WasRotateAroundMouseHeld != RotateAroundMouseHeld)
	{
		HandStatus = CAMERA_MODE_HAND_STATUS_NORMAL;
		if (buttons && !HandHit)
		{
			MouseHitPoint = focusDest;
		}
		UpdateClickParams(originDest, focusDest, true);
		MouseButtons = (CAMERA_MODE_MOUSE_STATUS)buttons;
	}
	if (autoPitched)
	{
		MouseButtons = CAMERA_MODE_MOUSE_STATUS_NONE;
		UpdateTricons();
		MouseButtons = (CAMERA_MODE_MOUSE_STATUS)buttons;
	}
	else
	{
		UpdateTricons();
	}
	if (Dragging && (MouseTriconFlags & CAMERA_TRICON_INPUT_TOO_FAR_AWAY))
	{
		CameraHelp::CameraHelpCallback(CameraHelpReason_HandTooFarAway, originDest, 0);
	}

	unsigned long helpFlags = wheel ? 8 : 0;
	if (RotateAroundMouseHeld)
	{
		helpFlags += 0x10;
	}
	if (InputActive && !RotateAroundMouseHeld)
	{
		helpFlags++;
	}
	if (MouseButtons & CAMERA_MODE_MOUSE_STATUS_LEFT)
	{
		helpFlags += 2;
	}
	if (ZoomHeld)
	{
		helpFlags += 4;
	}
	float zoom = ZoomInput * 0.0015f;
	if (!(GetCameraFeatures() & CAMERA_FEATURE_ZOOM))
	{
		zoom = 0.0f;
		ZoomInput = 0.0f;
	}
	float speed;
	if (originDest.y < focusDest.y)
	{
		float height = (focusDest.y - originDest.y) * 3.0f;
		speed = height > EdgeScrollMinSpeed ? (height < EdgeScrollMinSpeed * 4.0f ? height : EdgeScrollMinSpeed * 4.0f)
		                                    : EdgeScrollMinSpeed;
	}
	else
	{
		float height = (originDest.y - focusDest.y) * 3.0f;
		speed = CLAMPED(height, EdgeScrollMinSpeed, EdgeScrollMaxSpeed);
	}
	zoom = speed * zoom;
	FocusDistance = max(CameraExclusion::Margin + 0.1f, zoom + FocusDistance);
	if (FocusDistance == CameraExclusion::Margin + 0.1f && zoom != 0.0f && Dragging)
	{
		CameraHelp::CameraHelpCallback(CameraHelpReason_CollideWithGround, originDest, 0);
	}
	float groundAltitude = LH3DIsland::GetAltitude(originDest) + 3.0f;
	float maxHeight = UseMaxHeight ? MaxHeight : 30000.0f;
	float maxDistance = UseMaxDistance ? MaxDistance : 30000.0f;
	float maxAltitude = min(maxHeight, LH3DIsland::GetAltitude(originDest) + maxDistance);
	if (zoom != 0.0f)
	{
		CameraHelp::CameraHelpCallback(CameraHelpReason_Zooming, originDest, helpFlags);
		FightZoomed = true;
	}
	VerticalDistance = min(fabs(originDest.y - groundAltitude), fabs(originDest.y - maxAltitude));
	if (originDest.y < focusDest.y)
	{
		VerticalDistance = 0.0f;
	}
	int   dragX = MousePosCurrent.x - MousePosPrevious.x;
	int   dragY = MousePosCurrent.y - MousePosPrevious.y;
	float dragScale = sqrt((double)(dragX * dragX + dragY * dragY)) * FocusDistance * 0.011f;
	if (dragScale < 50.0f)
	{
		dragScale = 50.0f;
	}
	float yaw;
	float pitch;
	int   updateMode = 0;
	GCamera::GetHeadingAndPitchFromPoints(originDest, CurrentFocus, &yaw, &pitch);
	float distance = FocusDistance;
	int   strafed = 0;
	int   tilted = 0;
	if (IsEdgeScrollEnabled() && MouseButtons == CAMERA_MODE_MOUSE_STATUS_NONE && !MoveHeld)
	{
		if (UpdateStrafe(originDest, focusDest, yaw, pitch, dt, helpFlags))
		{
			strafed = 1;
			updateMode = 1;
			if (AverageHitDistance < 0.0f || AverageHitDistance > 5000.0f)
			{
				UpdateClickParams(originDest, focusDest, true);
			}
		}
	}
	if (IsEdgeScrollEnabled())
	{
		if (HandStatus < CAMERA_MODE_HAND_STATUS_EDGE_LEFT)
		{
			float decayXY = (mouseInsideX && mouseInsideY) ? -7.0f : -0.2f;
			float decayZ = (mouseInsideX && mouseInsideY) ? -7.0f : -2.2f;
			StrafeVelocity.x *= (float)exp(decayXY * dt);
			StrafeVelocity.y *= (float)exp(decayXY * dt);
			StrafeVelocity.z *= (float)exp(decayZ * dt);
		}
		else
		{
			StrafeVelocity.x *= (float)exp(-1.0f * dt);
			StrafeVelocity.y *= (float)exp(-1.0f * dt);
			StrafeVelocity.z *= (float)exp(dt * -2.0f);
		}
		if (StrafeVelocity.GetNorm() < StrafeStopSpeedSq)
		{
			StrafeVelocity.SetNull();
		}
	}
	else
	{
		StrafeVelocity.SetNull();
	}
	if (MouseButtons == CAMERA_MODE_MOUSE_STATUS_MIDDLE || MouseButtons == CAMERA_MODE_MOUSE_STATUS_BOTH)
	{
		keepFocus = true;
		if (RotateInput != 0.0f && (GetCameraFeatures() & CAMERA_FEATURE_ROTATE))
		{
			float turn = RotateInput * PI_F;
			yaw += turn / LHSys.screen.width;
			Yaw0 += turn / LHSys.screen.width;
			if (fabs(RotateInput) > 0.01f)
			{
				CameraHelp::CameraHelpCallback(CameraHelpReason_Rotate, originDest, helpFlags);
				if (RotateInput > 0.0f)
				{
					CameraHelp::CameraHelpCallback(CameraHelpReason_RotatePositive, originDest, helpFlags);
				}
				if (RotateInput < 0.0f)
				{
					CameraHelp::CameraHelpCallback(CameraHelpReason_RotateNegative, originDest, helpFlags);
				}
				SmoothStrafeSpeedX(RotateInput * PI_F / screen.Width(), dt);
				FightRotated = true;
				strafed = 1;
			}
		}
		if (TiltInput != 0.0f && ((GetCameraFeatures() & CAMERA_FEATURE_PITCH) || autoPitched))
		{
			if (!autoPitched)
			{
				CameraHelp::CameraHelpCallback(CameraHelpReason_Pitching, originDest, helpFlags);
				FightPitched = true;
			}
			float tilt = MouseTiltRate * TiltInput;
			float newPitch = pitch - tilt;
			pitch = CLAMPED(newPitch, -(PI_F / 6), maxPitch);
			Pitch0 -= tilt;
			SmoothStrafeSpeedZ(tilt, dt);
			tilted = 1;
			if (TiltKeepsFocusHeight && !RotateAroundMouseHeld)
			{
				keepFocus = false;
				keepOrigin = true;
			}
			else
			{
				float margin = CameraExclusion::Margin * 2.0f;
				if (margin > VerticalDistance)
				{
					float lift = (margin - VerticalDistance) * tilt * HeadingDistance * 0.051f;
					CurrentFocus.y += lift;
					focusDest.y += lift;
					if (originDest.y < focusDest.y)
					{
						keepOrigin = true;
					}
				}
			}
		}
		if (GetCameraFeatures() & CAMERA_FEATURE_MOVE)
		{
			if (StrafeInput != 0.0f || ForwardInput != 0.0f)
			{
				CameraHelp::CameraHelpCallback(CameraHelpReason_Dragging, originDest, helpFlags);
			}
			if (MouseButtons == CAMERA_MODE_MOUSE_STATUS_MIDDLE)
			{
				double slope = tan(pitch);
				slope = CLAMPED(slope, 0.2f, 2.0);
				float    scale = speed * 0.001f;
				LHPoint  move(-(scale * StrafeInput), 0.0f, scale * ForwardInput / slope);
				LHMatrix rotation;
				rotation.SetRotationY(-yaw);
				rotation.TransformPoint(move);
				originDest += move;
				focusDest += move;
				CurrentFocus += move;
				if (StrafeInput != 0.0f || ForwardInput != 0.0f)
				{
					keyMoved = true;
				}
			}
		}
		if (GetCameraFeatures() & CAMERA_FEATURE_ZOOM)
		{
			ClickPerpDistance = max(CameraExclusion::Margin + 0.1f, zoom + ClickPerpDistance);
			AverageHitDistance = max(CameraExclusion::Margin + 0.1f, zoom + AverageHitDistance);
			if (zoom != 0.0f && Dragging)
			{
				if (ClickPerpDistance == CameraExclusion::Margin + 0.1f ||
				    AverageHitDistance == CameraExclusion::Margin + 0.1f)
				{
					CameraHelp::CameraHelpCallback(CameraHelpReason_CollideWithGround, originDest, 0);
				}
			}
		}
		if ((MouseButtons == CAMERA_MODE_MOUSE_STATUS_MIDDLE && !RotateAroundMouseHeld) ||
		    HandStatus == CAMERA_MODE_HAND_STATUS_ZOOMING)
		{
			HandStatus = CAMERA_MODE_HAND_STATUS_ZOOMING;
			updateMode = 1;
		}
		else
		{
			HandStatus = CAMERA_MODE_HAND_STATUS_TILT_ON;
			updateMode = 2;
		}
		ForwardInput = 0.0f;
		TiltInput = 0.0f;
		StrafeInput = 0.0f;
		RotateInput = 0.0f;
		ZoomInput = 0.0f;
	}

	if (MouseButtons == CAMERA_MODE_MOUSE_STATUS_LEFT)
	{
		if (!(MouseTriconFlags & (CAMERA_TRICON_INPUT_ROTATE | CAMERA_TRICON_INPUT_PITCH)))
		{
			HandStatus = CAMERA_MODE_HAND_STATUS_GRABBING_LAND;
		}
		else if (HandStatus == CAMERA_MODE_HAND_STATUS_NORMAL)
		{
			Point2D drag = ClickDrag;
			if (drag.x * drag.x + drag.y * drag.y > GrabDragThreshold * GrabDragThreshold)
			{
				int     heldTime = GetTickCount() - ClickTime;
				Point2D along(-ClickFromScreenCentre.x, -ClickFromScreenCentre.y);
				float   length = sqrt(along.y * along.y + along.x * along.x);
				if (length > 0.1f)
				{
					along.x /= length;
					along.y /= length;
				}
				Point2D across(ClickFromScreenCentre.y, -ClickFromScreenCentre.x);
				length = sqrt(across.x * across.x + across.y * across.y);
				if (length > 0.1f)
				{
					across.x /= length;
					across.y /= length;
				}
				HandStatus = CAMERA_MODE_HAND_STATUS_GRABBING_LAND;
				float alongDrag = drag.x * along.x + drag.y * along.y;
				float acrossDrag = drag.x * across.x + drag.y * across.y;
				if ((MouseTriconFlags & (CAMERA_TRICON_INPUT_ROTATE | CAMERA_TRICON_INPUT_PITCH)) ==
				    (CAMERA_TRICON_INPUT_ROTATE | CAMERA_TRICON_INPUT_PITCH))
				{
					if ((GetCameraFeatures() & (CAMERA_FEATURE_PITCH | CAMERA_FEATURE_ROTATE)) !=
					    (CAMERA_FEATURE_PITCH | CAMERA_FEATURE_ROTATE))
					{
						if (GetCameraFeatures() & CAMERA_FEATURE_ROTATE)
						{
							HandStatus = CAMERA_MODE_HAND_STATUS_PANNING;
						}
						else
						{
							HandStatus = (MouseTriconFlags & CAMERA_TRICON_INPUT_TOP_EDGE)
							                 ? CAMERA_MODE_HAND_STATUS_TILTING_TOP_EDGE
							                 : CAMERA_MODE_HAND_STATUS_TILTING;
						}
					}
					else if (fabs(drag.y) < fabs(drag.x))
					{
						HandStatus = CAMERA_MODE_HAND_STATUS_PANNING;
					}
					else
					{
						HandStatus = (MouseTriconFlags & CAMERA_TRICON_INPUT_TOP_EDGE)
						                 ? CAMERA_MODE_HAND_STATUS_TILTING_TOP_EDGE
						                 : CAMERA_MODE_HAND_STATUS_TILTING;
					}
				}
				else if ((MouseTriconFlags & CAMERA_TRICON_INPUT_ROTATE) == CAMERA_TRICON_INPUT_ROTATE)
				{
					if ((GetCameraFeatures() & (CAMERA_FEATURE_ROTATE | CAMERA_FEATURE_MOVE)) !=
					    (CAMERA_FEATURE_ROTATE | CAMERA_FEATURE_MOVE))
					{
						HandStatus = (GetCameraFeatures() & CAMERA_FEATURE_ROTATE)
						                 ? CAMERA_MODE_HAND_STATUS_PANNING
						                 : CAMERA_MODE_HAND_STATUS_GRABBING_LAND;
					}
					else if (fabs(acrossDrag) > fabs(alongDrag) || alongDrag < 0.0f || heldTime > GrabRotateTime)
					{
						HandStatus = CAMERA_MODE_HAND_STATUS_PANNING;
					}
					else
					{
						HandStatus = CAMERA_MODE_HAND_STATUS_GRABBING_LAND;
					}
				}
				else if ((MouseTriconFlags & CAMERA_TRICON_INPUT_PITCH) == CAMERA_TRICON_INPUT_PITCH)
				{
					HandStatus = (MouseTriconFlags & CAMERA_TRICON_INPUT_TOP_EDGE)
					                 ? CAMERA_MODE_HAND_STATUS_TILTING_TOP_EDGE
					                 : CAMERA_MODE_HAND_STATUS_TILTING;
				}
				if (HandStatus == CAMERA_MODE_HAND_STATUS_TILTING_TOP_EDGE ||
				    HandStatus == CAMERA_MODE_HAND_STATUS_TILTING)
				{
					if (drag.y > 0.0f && heldTime < GrabZoomTime && HandHit)
					{
						HandStatus = CAMERA_MODE_HAND_STATUS_GRABBING_LAND;
					}
				}
			}
		}
		float grabHeading;
		float grabPitch;
		GCamera::GetHeadingAndPitchFromPoints(ClickOrigin, CurrentFocus, &grabHeading, &grabPitch);
		if (HandStatus >= CAMERA_MODE_HAND_STATUS_EDGE_LEFT && HandStatus <= CAMERA_MODE_HAND_STATUS_EDGE_BOTTOM)
		{
			if (IsEdgeScrollEnabled())
			{
				if (FromScreenCentreAbsX > FromScreenCentreAbsY)
				{
					HandStatus = FromScreenCentre.x < 0.0f ? CAMERA_MODE_HAND_STATUS_EDGE_LEFT
					                                       : CAMERA_MODE_HAND_STATUS_EDGE_RIGHT;
				}
				else
				{
					HandStatus = FromScreenCentre.y < 0.0f ? CAMERA_MODE_HAND_STATUS_EDGE_TOP
					                                       : CAMERA_MODE_HAND_STATUS_EDGE_BOTTOM;
				}
				if (UpdateStrafe(originDest, focusDest, yaw, pitch, dt, helpFlags))
				{
					updateMode = 1;
					if (AverageHitDistance < 0.0f || AverageHitDistance > 5000.0f)
					{
						UpdateClickParams(originDest, focusDest, true);
					}
				}
			}
		}
		else if (HandStatus == CAMERA_MODE_HAND_STATUS_PANNING)
		{
			if (GetCameraFeatures() & CAMERA_FEATURE_ROTATE)
			{
				int width = LHSys.screen.width;
				int height = LHSys.screen.height;
				int visibleHeight = height;
				if (GGame::g_game->help_system->WideScreen)
				{
					visibleHeight = height - (int)(LH3DTech::g_info_transform.resolution.y -
					                               LH3DTech::g_info_transform.resolution.x * (9.0f / 16.0f));
				}
				float x = (MousePosCurrent.x - width * 0.5f) / (width * 0.5f);
				float fHeight = height;
				float fVisibleHeight = visibleHeight;
				float y = (MousePosCurrent.y - fHeight * 0.5f) / (fVisibleHeight * 0.5f);
				float radius = y * y + x * x;
				if (radius < 0.89f || radius > 0.91f)
				{
					if (radius != 0.0f)
					{
						radius = 0.9f / sqrt(radius);
					}
					y *= radius;
					x *= radius;
					MousePosCurrent.x = (int)(((x + 1.0f) * width + 1.0f) * 0.5f);
					MousePosCurrent.y = (int)((y * fVisibleHeight + fHeight + 1.0f) * 0.5f);
				}
				float previousAngle =
					atan2((float)(MousePosPrevious.x - width / 2), (float)(MousePosPrevious.y - height / 2));
				float angle = atan2((float)(MousePosCurrent.x - width / 2), (float)(MousePosCurrent.y - height / 2)) -
				              previousAngle;
				if (angle > PI_F)
				{
					angle -= TWO_PI;
				}
				if (angle < -PI_F)
				{
					angle += TWO_PI;
				}
				MousePosPrevious = MousePosCurrent;
				CHand* hand = GGame::g_game->MyInterface()->GetRenderHand();
				hand->DrawScreenPos.x = MousePosCurrent.x;
				hand->DrawScreenPos.y = MousePosCurrent.y;
				hand->UseDrawScreenPos = true;
				if (!GGame::g_game->MyInterface()->IsPlayBack(0))
				{
					LHSys.mouse.SetPosition(&MousePosCurrent);
#ifdef VERSION_BW1W130
					if (LHSystem::GloveActive)
					{
						LHCoord glovePos(nXPos, nYPos);
						LHSys.mouse.SetPosition(&glovePos);
					}
#endif
				}
				yaw += angle;
				updateMode = 1;
				Yaw0 += angle;
				MouseTriconFlags = CAMERA_TRICON_INPUT_ROTATE;
				FightRotated = true;
				SmoothStrafeSpeedX(angle, dt);
				strafed = 1;
				if (Dragging)
				{
					CameraHelp::CameraHelpCallback(CameraHelpReason_Rotate, originDest, helpFlags);
				}
				if (angle > 0.01f)
				{
					CameraHelp::CameraHelpCallback(CameraHelpReason_RotatePositive, originDest, helpFlags);
				}
				if (angle < 0.01f)
				{
					CameraHelp::CameraHelpCallback(CameraHelpReason_RotateNegative, originDest, helpFlags);
				}
			}
		}
		else if (HandStatus == CAMERA_MODE_HAND_STATUS_TILTING ||
		         HandStatus == CAMERA_MODE_HAND_STATUS_TILTING_TOP_EDGE)
		{
			if (GetCameraFeatures() & CAMERA_FEATURE_PITCH)
			{
				if (Dragging)
				{
					CameraHelp::CameraHelpCallback(CameraHelpReason_Pitching, originDest, helpFlags);
					FightPitched = true;
				}
				float tilt = (float)MouseDelta.y / LHSys.screen.height * TiltMouseScale * LH3DTech::g_camera.fov;
				pitch -= tilt;
				Pitch0 += tilt;
				SmoothStrafeSpeedZ(tilt, dt);
				tilted = 1;
				if (TiltKeepsFocusHeight && !RotateAroundMouseHeld)
				{
					keepOrigin = true;
					keepFocus = false;
				}
				else
				{
					float margin = CameraExclusion::Margin * 2.0f;
					if (margin > VerticalDistance)
					{
						float lift = (margin - VerticalDistance) * tilt * HeadingDistance * 0.051f;
						CurrentFocus.y += lift;
						focusDest.y += lift;
						if (originDest.y < focusDest.y)
						{
							keepOrigin = true;
						}
					}
				}
				updateMode = 1;
				MouseTriconFlags = CAMERA_TRICON_INPUT_PITCH;
			}
		}
		else if (HandStatus == CAMERA_MODE_HAND_STATUS_GRABBING_LAND)
		{
			if (ClickPerpDistance > 3000.0f)
			{
				MouseTriconFlags = CAMERA_TRICON_INPUT_TOO_FAR_AWAY;
				viewChanged = true;
				WaitForInputRelease = true;
			}
			else if (GetCameraFeatures() & CAMERA_FEATURE_MOVE)
			{
				updateMode = 0;
				MouseTriconFlags = 0;
				LHPoint previous;
				LHPoint current;
				if (HandHit && ClickHandHit)
				{
					LHMatrix savedMatrix = LH3DTech::g_world_to_camera;
					LHPoint  savedPos = LH3DTech::g_camera.pos;
					LH3DTech::g_world_to_camera = ClickWorldToCamera;
					LH3DTech::g_camera.pos = ClickCameraPos;
					LH3DTech::Get3DPointFromScreen(MousePosPrevious, previous, 0.0f);
					LH3DTech::Get3DPointFromScreen(MousePosCurrent, current, 0.0f);
					LH3DTech::g_world_to_camera = savedMatrix;
					LH3DTech::g_camera.pos = savedPos;
					current -= ClickCameraPos;
					previous -= ClickCameraPos;
					double currentDot = ClickPlaneNormal.y * current.y + ClickPlaneNormal.z * current.z +
					                    ClickPlaneNormal.x * current.x;
					double previousDot = ClickPlaneNormal.z * previous.z + ClickPlaneNormal.y * previous.y +
					                     ClickPlaneNormal.x * previous.x;
					if ((currentDot < -0.001f && previousDot < -0.001f) ||
					    (currentDot > 0.001f && previousDot > 0.001f))
					{
						double planeDistance = ClickPlaneDistance - ClickPlaneNormal.DotProductInline(ClickCameraPos);
						double currentT = planeDistance / currentDot;
						double previousT = planeDistance / previousDot;
						if (currentT > 0.0001 && previousT > 0.0001)
						{
							current = current * (float)currentT + ClickCameraPos;
							previous = previous * (float)previousT + ClickCameraPos;
							updateMode = 1;
						}
					}
					else
					{
						MouseTriconFlags = CAMERA_TRICON_INPUT_TOO_FAR_AWAY;
					}
				}
				if (updateMode)
				{
					if (Dragging)
					{
						CameraHelp::CameraHelpCallback(CameraHelpReason_Dragging, originDest, helpFlags);
					}
					current.x -= previous.x;
					current.y -= previous.y;
					current.z -= previous.z;
					if (current.x * current.x + current.y * current.y + current.z * current.z > dragScale * dragScale)
					{
						current.FastNormalizeInline();
						current *= dragScale;
					}
					if (fabs(pitch) > GrabZoomPitch)
					{
						if ((FocusDistance > GrabZoomMinDistance && MouseDelta.y > 0) ||
						    (FocusDistance < GrabZoomMaxDistance && MouseDelta.y < 0))
						{
							double steepness = GrabZoomPitch - fabs(pitch);
							steepness = CLAMPED(steepness, 0.0, GrabZoomPitch);
							float factor = exp((float)-MouseDelta.y / LHSys.screen.height * GrabZoomScale * steepness);
							factor = CLAMPED(factor, (1 / 1.03f), 1.13f);
							float change = dt * 200.0f;
							float minDistance = FocusDistance - change;
							float maxDistance2 = change + FocusDistance;
							FocusDistance *= factor;
							FocusDistance = FocusDistance > minDistance
							                    ? (FocusDistance < maxDistance2 ? FocusDistance : maxDistance2)
							                    : minDistance;
						}
					}
					originDest = ClickCameraPos - current;
					focusDest = ClickCameraFocus - current;
					originDest.x -= focusDest.x;
					originDest.y -= focusDest.y;
					originDest.z -= focusDest.z;
					originDest.Normalize();
					originDest *= FocusDistance;
					originDest += focusDest;
					LHPoint hitPoint;
					if (LH3DIsland::RayCast(ClickCameraPos, originDest, &hitPoint.x, &hitPoint.z))
					{
						hitPoint -= ClickCameraPos;
						LHPoint path = originDest - ClickCameraPos;
						float   flatDistanceSq = path.x * path.x + path.z * path.z;
						if (flatDistanceSq > CameraExclusion::Margin * CameraExclusion::Margin)
						{
							float margin = CameraExclusion::Margin / sqrt(flatDistanceSq);
							float t = 1.0f;
							if (fabs(path.x) > fabs(path.z))
							{
								if (fabs(path.x) > 0.0001f)
								{
									t = hitPoint.x / path.x - margin;
								}
							}
							else if (fabs(path.z) > 0.0001f)
							{
								t = hitPoint.z / path.z - margin;
							}
							if (t > 0.0f && t < 1.0f)
							{
								float back = 1.0f - t;
								originDest = originDest - path * back;
								focusDest = focusDest - path * back;
								if (Dragging)
								{
									CameraHelp::CameraHelpCallback(CameraHelpReason_CollideWithGround, originDest, 0);
								}
							}
						}
					}
				}
				updateMode = 4;
			}
		}
	}

	if ((GGame::g_game->MyInterface()->flags.IsDoubleClicked() && !InputActive) || viewChanged)
	{
		if (GetCameraFeatures() & CAMERA_FEATURE_DOUBLE_CLICK)
		{
			if (LHSys.mouse.ButtonPressed & 0x10)
			{
				LHSys.mouse.ButtonPressed &= ~0x10;
			}
			Object* object = GGame::g_game->MyInterface()->GetHandRenderCollide().GetObjectA();
			GGame::g_game->MyInterface()->flags.ClearDoubleClicked();
			bool    follow = false;
			LHPoint target;
			int     found;
			if (object != NULL)
			{
				GLandscape::ConvertMapCoordToLandscapePoint(object->Pos, target);
				CameraHelp::CameraHelpCallback(CameraHelpReason_DoubleClickOnObject, originDest, 0);
				found = 1;
				if (object->IsCreature())
				{
#ifdef VERSION_BW1WCI
					if (!object->IsInvisible() || object->GetPlayer() == GGame::g_game->MyPlayer())
#endif
					{
						follow = true;
					}
				}
			}
			else
			{
				found = LH3DIsland::RayCastFrom2DPoint(MousePosCurrent, &target.x, &target.z, true, 0.0f);
				if (found)
				{
					CameraHelp::CameraHelpCallback(CameraHelpReason_DoubleClickOnPos, originDest, 0);
				}
			}
			if (found)
			{
				target.y = LH3DIsland::GetAltitude(target);
				LHPoint closest;
				LHPoint direction(1.0f, 0.0f, 0.0f);
				if (!CameraExclusion::InsideInclusion(target, direction, &closest, NULL))
				{
					CameraHelp::CameraHelpCallback(CameraHelpReason_DoubleClickInIncludedArea, target, 0);
					target = closest;
				}
				if (CameraExclusion::InsideExclusion(target) == true)
				{
					CameraHelp::CameraHelpCallback(CameraHelpReason_DoubleClickInExcludedArea, target, 0);
				}
				if (target.GetDistance2DSq(MapCentre) < MapSize * MapSize)
				{
					if (!viewChanged && !HasFight)
					{
						GArena* found2 = GGame::g_game->GameLists.arenas.head;
						for (; found2 != NULL; found2 = GGame::g_game->GameLists.arenas.GetNext(found2))
						{
							LHPoint arenaPos;
							GLandscape::ConvertMapCoordToLandscapePoint(found2->GetPos(), arenaPos);
							if (arenaPos.GetDistance2D(target) < found2->GetRadius())
							{
								break;
							}
						}
						if (found2 != NULL)
						{
							follow = false;
							StartFight(found2);
						}
					}
					float focusDistance = found ? target.GetRange(ScreenCentreHitPoint) : target.GetRange(focusDest);
					bool  findBestAngle = true;
					bool  playSound = false;
					float originDistance = target.GetRange(originDest);
					float flyDistance = originDistance;
					if (originDistance > FlySoundDistance * 1.5f && focusDistance > 10.0f)
					{
						ElapsedTime = 0.0f;
						flyDistance = FlySoundDistance;
						playSound = true;
					}
					else if (originDistance > FlyDistanceMedium * 1.5f)
					{
						ElapsedTime = FlyAccelerateTime * 0.5f;
						flyDistance = FlyDistanceMedium;
					}
					else
					{
						ElapsedTime = FlyAccelerateTime * 0.5f;
						flyDistance = originDistance > FlyDistanceNear * 1.5f ? FlyDistanceNear : FlyDistanceClose;
					}
					if (viewChanged)
					{
						ElapsedTime = 0.01f;
						flyDistance = 1000.0f;
						findBestAngle = false;
						playSound = true;
					}
					float flyHeading;
					float flyPitch;
					GCamera::GetHeadingAndPitchFromPoints(originDest, focusDest, &flyHeading, &flyPitch);
					if (findBestAngle)
					{
						flyHeading = FindBestAngle(flyHeading, flyDistance, target, flyPitch, NULL);
					}
					focusDest = target;
					flyPitch = CLAMPED(flyPitch, EIGHTH_PI_F, PI_F / 2.1f);
					GCamera::SetPointFromPointDistanceHeadingAndPitch(&originDest, focusDest, flyDistance, flyHeading,
					                                                  flyPitch);
					updateMode = 3;
					if (ElapsedTime == 0.0f)
					{
						SetupVia(originDest, focusDest, origin, 0.1f);
					}
					if (playSound)
					{
						GGlobal::Global.audio->PlaySoundEffect(NULL, (GetTickCount() & 3) + 0x2e, 3, 0, 0, 0,
						                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
					}
					if (follow)
					{
						NEW(3955)
						CameraModeFollow(GGame::g_game->GetCamera(), object, 1.0f, 0, 0);
					}
				}
			}
		}
	}

	float fightBlend = 0.0f;
	if (MouseButtons != CAMERA_MODE_MOUSE_STATUS_LEFT &&
	    !(MouseButtons == CAMERA_MODE_MOUSE_STATUS_MIDDLE && keyMoved) && HasFight && arena != NULL &&
	    arena->Creatures[0] != NULL && arena->Creatures[1] != NULL)
	{
		LH3DCreature* creature1 = arena->Creatures[0]->physical->Creature3d;
		LH3DCreature* creature2 = arena->Creatures[1]->physical->Creature3d;
		fightBlend = camera->time > FightBlendTime
		                 ? FightBlendScale
		                 : camera->time / FightBlendTime * (FightBlendScale - FightBlendStart) + FightBlendStart;
		fightBlend *= 2.5f;
		LHPoint centre = (creature1->position + creature2->position) * 0.5f;
		centre.y += (creature2->GetHeadHeight() + creature1->GetHeadHeight()) * 0.25f;
		if (zoom != 0.0f)
		{
			FightDistance = (creature1->position.GetDistance2D(creature2->position) + creature1->BodyRadius +
			                 FightDistance * creature2->BodyRadius + zoom * 0.3f -
			                 creature1->position.GetDistance2D(creature2->position) - creature1->BodyRadius) /
			                creature2->BodyRadius;
		}
		if (FightDistance > FightMaxDistance)
		{
			EndFightNow(0);
		}
		FightDistance =
			FightDistance > 0.0f ? (FightDistance < FightMaxDistance ? FightDistance : FightMaxDistance) : 0.0f;
		Pitch0 = Pitch0 > (PI_F / 13) ? (Pitch0 < (HALF_PI_F - PI_F / 13) ? Pitch0 : HALF_PI_F - PI_F / 13) : PI_F / 13;
		float   fightDistance = creature1->position.GetDistance2D(creature2->position) + creature1->BodyRadius +
		                        FightDistance * creature2->BodyRadius;
		float   fightYaw = Yaw0;
		LHPoint direction = creature2->position - creature1->position;
		float   heading = FightHeadingZoomer.GetCurrentValue();
		if (fabs(direction.x) > 0.01 || fabs(direction.z) > 0.01f)
		{
			heading = heading_from_direction_vector(direction);
		}
		if (SnapFightZoomers)
		{
			FightCentreZoomer.SetPosition(centre);
			FightHeadingZoomer.SetPosition(heading);
			SnapFightZoomers = false;
		}
		else
		{
			float current = FightHeadingZoomer.GetCurrentValue();
			FightHeadingZoomer.SetDestination(
				NormaliseAngle(NormaliseAngle(heading) - NormaliseAngle(current)) + current, 5.0f);
			FightCentreZoomer.SetDestinationWithTime(centre, 5.0f);
		}
		FightHeadingZoomer.Update(dt);
		FightCentreZoomer.Update(dt);
		fightYaw -= FightHeadingZoomer.GetCurrentValue();
		focusDest = FightCentreZoomer.GetCurrentValue();
		GCamera::SetPointFromPointDistanceHeadingAndPitch(&originDest, focusDest, fightDistance, fightYaw, Pitch0);
		CurrentFocus = focusDest;
		keepOrigin = false;
		keepFocus = true;
		updateMode = 3;
		RotateAroundPoint = false;
	}

	switch (updateMode)
	{
	case 0:
		if (MouseButtons == CAMERA_MODE_MOUSE_STATUS_NONE)
		{
			DragFocusOntoLand(originDest, focusDest);
		}
		break;
	case 1: {
		pitch = CLAMPED(pitch, -(PI_F / 6), maxPitch);
		LHPoint direction = focusDest - originDest;
		direction.FastNormalizeInline();
		direction *= AverageHitDistance;
		direction += originDest;
		GCamera::SetPointFromPointDistanceHeadingAndPitch(&originDest, CurrentFocus, distance, yaw,
		                                                  CLAMPED(pitch, -(PI_F / 6), maxPitch));
		focusDest = CurrentFocus;
		if (zoom == 0.0f)
		{
			LHPoint newTarget = focusDest - originDest;
			newTarget.FastNormalizeInline();
			newTarget *= AverageHitDistance;
			newTarget += originDest;
			direction -= newTarget;
			CurrentFocus += direction;
			originDest += direction;
			focusDest = CurrentFocus;
		}
		break;
	}
	case 2: {
		if (ClickPerpDistance > 3000.0f)
		{
			MouseTriconFlags = CAMERA_TRICON_INPUT_TOO_FAR_AWAY;
			break;
		}
		float tanHalfFov = tan(LH3DTech::g_camera.fov * 0.5f);
		float aspect = LHSys.screen.height * tanHalfFov / LHSys.screen.width;
		GCamera::SetPointFromPointDistanceHeadingAndPitch(&originDest, CurrentFocus, distance, yaw,
		                                                  CLAMPED(pitch, -(PI_F / 6), maxPitch));
		LHPoint forward = originDest - CurrentFocus;
		forward.FastNormalizeInline();
		LHPoint up(0.0f, 1.0f, 0.0f);
		LHPoint side = up ^ forward;
		side.FastNormalizeInline();
		up = forward ^ side;
		up.FastNormalizeInline();
		focusDest = CurrentFocus = LastGrabMouseHitPoint +
		                           side * ClickPerpDistance * tanHalfFov * FromScreenCentre.x * 2.0f +
		                           up * ClickPerpDistance * aspect * FromScreenCentre.y * 2.0f;
		originDest = focusDest + forward * ClickPerpDistance;
		break;
	}
	}

	if ((originDest.y < focusDest.y || pitch < 0.0f) && RotateAroundMouseHeld)
	{
		keepOrigin = true;
	}
	if (GetCameraFeatures() & CAMERA_FEATURE_AUTO_PITCH)
	{
		keepFocus = false;
		if (MouseButtons == CAMERA_MODE_MOUSE_STATUS_NONE || autoPitched)
		{
			pos.y = LH3DIsland::GetAltitude(pos) + CameraHelp::AutoPitchHeight;
			keepOrigin = true;
		}
	}
	if (keepOrigin)
	{
		LHPoint offset = focusDest - originDest;
		originDest = pos;
		focusDest = originDest + offset;
		CurrentFocus = focusDest;
	}
	if (CameraGrabZoomer.GetCurrentValue() > 0.01f)
	{
		originDest = (GrabOrigin - GrabStartOrigin) * CameraGrabZoomer.GetCurrentValue() + GrabStartOrigin;
		focusDest = (GrabFocus - GrabStartFocus) * CameraGrabZoomer.GetCurrentValue() + GrabStartFocus;
	}

	LHPoint savedOrigin = originDest;
	LHPoint savedFocus = focusDest;
	bool    pushed = false;
	viewChanged = false;
	LHPoint forward = originDest - focusDest;
	forward.FastNormalizeInline();
	LHPoint up(0.0f, 1.0f, 0.0f);
	LHPoint side = up ^ forward;
	side.FastNormalizeInline();
	up = forward ^ side;
	up.FastNormalizeInline();
	LHMatrix matrix;
	matrix.GetPos().x = originDest.x;
	matrix.GetPos().y = originDest.y;
	matrix.GetPos().z = originDest.z;
	float margin = CameraExclusion::Margin;
	matrix.GetVectorX().x = margin * side.x;
	matrix.GetVectorX().y = margin * side.y;
	matrix.GetVectorX().z = margin * side.z;
	matrix.GetVectorY().x = margin * up.x;
	matrix.GetVectorY().y = margin * up.y;
	matrix.GetVectorY().z = margin * up.z;
	matrix.GetVectorZ().x = margin * forward.x;
	matrix.GetVectorZ().y = margin * forward.y;
	matrix.GetVectorZ().z = margin * forward.z;
	if (CameraExclusion::UseExclusions)
	{
		for (CameraExclusion* exclusion = NearbyExclusions; exclusion != NULL; exclusion = exclusion->NextNearby)
		{
			float dx = exclusion->pos.x - originDest.x;
			float dz = exclusion->pos.z - originDest.z;
			float radius = CameraExclusion::Margin + exclusion->Radius;
			if (dz * dz + dx * dx < radius * radius)
			{
				LHPoint offset = originDest - exclusion->pos;
				if (exclusion->type == EXCLUSIONTYPE_CYLINDER)
				{
					float flatDistance = max(sqrt(offset.z * offset.z + offset.x * offset.x), 0.01f);
					float scale = (CameraExclusion::Margin + exclusion->Radius) / flatDistance;
					offset.x *= scale;
					offset.z *= scale;
					LHPoint moved = exclusion->pos + offset;
					originDest.x = moved.x;
					originDest.z = moved.z;
					pushed = true;
					if (Dragging)
					{
						CameraHelp::CameraHelpCallback(CameraHelpReason_CollideWithExcludedArea, originDest, 0);
					}
				}
			}
		}
	}
	const char* ringPointCounts = "\x01\x04\x06\x04\x01";
	for (int ring = -2; ring <= 2; ring++)
	{
		float ringAngle = ring * QUARTER_PI_F;
		float ringCos = cos(ringAngle);
		float ringSin = sin(ringAngle);
		int   count = ringPointCounts[ring + 2];
		float fCount = count;
		for (int j = 0; j < count; j++)
		{
			float   angle = j * TWO_PI / fCount;
			LHPoint local(sin(angle) * ringCos, ringSin, cos(angle) * ringCos);
			LHPoint world;
			matrix.SetTranslateOnly(originDest);
			matrix.TransformPoint(world, local);
			if (GetAltitude(world) > world.y)
			{
				if (Dragging)
				{
					CameraHelp::CameraHelpCallback(CameraHelpReason_CollideWithGround, originDest, 0);
				}
				LHPoint normal;
				LHPoint ground(world);
				SetAltitudeAndNormal(ground, normal);
				float depth = normal.DotProduct(ground - world);
				float maxDepth = CameraExclusion::Margin * 0.5f;
				if (depth > maxDepth)
				{
					depth = maxDepth;
				}
				LHPoint push = normal * depth;
				originDest += push;
				pushed = true;
				float along = push.DotProduct(forward);
				if (along > 0.0f)
				{
					focusDest += push * along;
					viewChanged = true;
				}
			}
		}
	}

	if (CameraModeNew3::DrawForceField)
	{
		LHPoint direction;
		LHPoint closest;
		if (pos.GetDistance2DSq(originDest) < 0.0001f)
		{
			direction = focusDest - originDest;
		}
		else
		{
			direction = pos - originDest;
		}
		LHPoint normal;
		if (!CameraExclusion::InsideInclusion(originDest, direction, &closest, &normal))
		{
			LHPoint toClosest = closest - originDest;
			normal.y = 0.0f;
			toClosest.y = 0.0f;
			toClosest.Normalize();
			normal.Normalize();
			float radius = HandStatus == CAMERA_MODE_HAND_STATUS_PANNING ? 50.0f : 20.0f;
			for (int step = 0; step < 32; step++)
			{
				for (int sign = -1; sign <= 1; sign += 2)
				{
					float   angle = (sign * step) * (PI_F / 32);
					float   s = sin(angle) * radius;
					float   c = cos(angle) * radius;
					LHPoint candidate =
						closest + LHPoint(s * -toClosest.z + c * toClosest.x, 0.0f, s * toClosest.x + c * toClosest.z);
					if (CameraExclusion::InsideInclusion(candidate, direction, NULL, NULL) == true)
					{
						closest = candidate;
						goto found;
					}
				}
			}
		found:
			focusDest -= originDest;
			CurrentFocus -= originDest;
			originDest.x = closest.x;
			originDest.z = closest.z;
			pushed = true;
			CurrentFocus += originDest;
			focusDest += originDest;
			viewChanged = true;
			CameraExclusion::DistanceFromInclusionEdge = 0.0f;
			if (Dragging)
			{
				CameraHelp::CameraHelpCallback(CameraHelpReason_CollideWithEdgeOfAllowedArea, originDest, 0);
			}
			if (GGame::g_game->MyInterface() != NULL)
			{
				GGame::g_game->MyInterface()->StartImmersion((IMMERSION_EFFECT_TYPE)0x2a, 0x80000000);
			}
			GGlobal::Global.audio->PlaySoundEffect(NULL, *LH3DTech::GetCameraPosition(), 0x2b, 2, 0, 0, 1,
			                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
			LH3DCameraChecker::Create(100.0f, originDest, 1.0f, 400, false);
			if (HandStatus != CAMERA_MODE_HAND_STATUS_PANNING)
			{
				WaitForInputRelease = true;
			}
			if (ForceField != NULL)
			{
				ForceField->PulseForceField(originDest, 200.0f);
			}
		}
		else
		{
			CameraExclusion::DistanceFromInclusionEdge = closest.GetDistance2D(originDest);
		}
	}
	else
	{
		CameraExclusion::DistanceFromInclusionEdge = 1.0e10f;
	}

	if (updateMode == 3 && pushed)
	{
		focusDest = savedFocus + (originDest - savedOrigin);
		keepOrigin = false;
		keepFocus = false;
		viewChanged = true;
		pushed = true;
	}
	if (!GGame::g_game->GetCamera()->IgnoreLandHeight && originDest.y < groundAltitude)
	{
		originDest.y = groundAltitude;
		pushed = true;
	}
	if (CameraExclusion::UseExclusions && originDest.y > maxAltitude)
	{
		float   over = originDest.y - maxAltitude;
		LHPoint direction = focusDest - originDest;
		if (fabs(direction.y) > 0.01f)
		{
			direction *= -over / direction.y;
			originDest += direction;
			focusDest += direction;
			CurrentFocus += direction;
		}
		pushed = true;
		viewChanged = true;
		if (Dragging)
		{
			CameraHelp::CameraHelpCallback(CameraHelpReason_CollideWithCeiling, originDest, 0);
		}
	}
	if (!keepFocus)
	{
		focusDest = focusDest - originDest;
		focusDest.Normalize();
		focusDest *= HeadingDistance;
		focusDest += originDest;
	}
	if (!GGlobal::Global.EditorMode)
	{
		originDest -= MapCentre;
		focusDest -= MapCentre;
		float distanceSq = originDest.z * originDest.z + originDest.x * originDest.x;
		if (distanceSq > MapSize * MapSize)
		{
			float scale = MapSize / sqrt(distanceSq);
			originDest.x *= scale;
			originDest.z *= scale;
			viewChanged = true;
			if (Dragging)
			{
				CameraHelp::CameraHelpCallback(CameraHelpReason_CollideWithEdgeOfAllowedArea, originDest, 0);
			}
		}
		originDest += MapCentre;
		focusDest += MapCentre;
	}
	LHPoint move = originDest - pos;
	float   moveSq = move.GetNormeSq();
	float   maxMove = MaxMoveSpeed * HeadingDistance * dt;
	maxMove = max(300.0f, maxMove);
	if (moveSq > maxMove * maxMove && updateMode != 3 && zoom == 0.0f)
	{
		move.Normalize();
		originDest = pos + move * maxMove;
		pushed = true;
	}
	else if (!pushed && !viewChanged)
	{
		goto skipClick;
	}
	if (updateMode != 2 && updateMode != 4)
	{
		if (viewChanged)
		{
			CurrentFocus = focusDest;
		}
		FocusDistance = focusDest.GetRange(originDest);
		if (ClickHandHit)
		{
			ClickPerpDistance = CalcPerpDistance(originDest, focusDest, LastGrabMouseHitPoint);
		}
		ClickPerpDistance = max(CameraExclusion::Margin + 0.1f, ClickPerpDistance);
		FocusDistance = max(CameraExclusion::Margin + 0.1f, FocusDistance);
		UpdateClickParams(originDest, focusDest, true);
	}
skipClick:
	if (RotateAroundPoint)
	{
		focusDest = CurrentFocus = RotatePoint;
		GCamera::SetPointFromPointDistanceHeadingAndPitch(&originDest, focusDest, focusDest.GetRange(originDest), yaw,
		                                                  pitch);
	}
	ElapsedTime += dt;
	float flyTime = FlyTimeMin;
	if (viewChanged)
	{
		flyTime *= 2.0f;
	}
	if (pushed)
	{
		flyTime *= 2.0f;
	}
	if (ElapsedTime <= FlyAccelerateTime)
	{
		flyTime = (flyTime - FlyTime) * (ElapsedTime / FlyAccelerateTime) + FlyTime;
	}
	float originTime = flyTime;
	float focusTime = flyTime;
	if ((GetCameraFeatures() & CAMERA_FEATURE_AUTO_PITCH) && keepOrigin)
	{
		originTime = 1.0f;
		focusTime = 1.0f;
	}
	if (fightBlend != 0.0f)
	{
		originTime = fightBlend;
		focusTime = fightBlend;
	}
	if (_isnan(originDest.x) || _isnan(originDest.y) || _isnan(originDest.z) || _isnan(focusDest.x) ||
	    _isnan(focusDest.y) || _isnan(focusDest.z))
	{
		originDest = FallbackOrigin;
		focusDest = FallbackHeading;
	}
	else
	{
		if (!(originDest == FallbackOrigin))
		{
			FallbackOrigin = originDest;
		}
		if (!(focusDest == FallbackHeading))
		{
			FallbackHeading = focusDest;
		}
	}
	if (originDest.GetDistanceSq(focusDest) < 0.1f)
	{
		originDest.x += 1.0f;
	}
	if (FlyPending)
	{
		if (FlyTime * 0.5f < camera->CameraOriginZoomer.x.CurrentTime)
		{
			camera->CameraOriginZoomer.SetDestinationWithTime(FlyPos, FlyTime);
			camera->CameraHeadingZoomer.SetDestinationWithTime(FlyFocus, FlyTime);
			ElapsedTime = 0.0f;
			FlyPending = false;
		}
		else if (ViaPending)
		{
			LHPoint via = (ViaPos - origin) * 2.0f;
			if (via.y > 0.0f)
			{
				via.y = 0.0f;
			}
			camera->CameraOriginZoomer.SetDestinationWithTime(ViaPos, FlyTime * 0.9f);
			camera->CameraHeadingZoomer.SetDestinationWithTime(FlyFocus, FlyTime * 0.9f);
			ViaPending = false;
		}
	}
	else
	{
		camera->CameraOriginZoomer.SetDestinationWithTime(originDest, originTime);
		camera->CameraHeadingZoomer.SetDestinationWithTime(focusDest, focusTime);
	}
	CameraView.Position = camera->CameraOriginZoomer.GetCurrentValue();
	CameraView.Focus = camera->CameraHeadingZoomer.GetCurrentValue();
	if (!strafed)
	{
		SmoothStrafeSpeedX(0.0f, dt);
	}
	if (!tilted)
	{
		SmoothStrafeSpeedZ(0.0f, dt);
	}
	if (!GGame::g_game->MyInterface()->IsPlayBack(0))
	{
		static bool WasWindowed;
		if (turn_off_mouse_move_flag)
		{
			MousePosCurrent = MousePosPrevious;
			LHSys.mouse.SetPosition(&MousePosCurrent);
		}
		else if (WasWindowed)
		{
			LHSys.mouse.SetPosition(&MousePosCurrent);
		}
		WasWindowed = turn_off_mouse_move_flag;
	}
}

void CameraExclusion::DrawCircleXZ(LHPoint& centre, float radius_x, float radius_z, float offset, LH3DColor* color)
{
	LHPoint previous = LHPoint(0.0f, offset, radius_z) + centre;
	for (int i = 1; i <= 16; i++)
	{
		float   angle = i * EIGHTH_PI_F;
		LHPoint next = LHPoint(sin(angle) * radius_x, offset, cos(angle) * radius_z) + centre;
		LH3DLine::AddLine(previous, next, color, NULL);
		previous = next;
	}
}

void CameraExclusion::DrawCircleXY(LHPoint& centre, float radius_x, float radius_y, float offset, LH3DColor* color)
{
	LHPoint previous = LHPoint(0.0f, radius_y, offset) + centre;
	for (int i = 1; i <= 16; i++)
	{
		float   angle = i * EIGHTH_PI_F;
		LHPoint next = LHPoint(sin(angle) * radius_x, cos(angle) * radius_y, offset) + centre;
		LH3DLine::AddLine(previous, next, color, NULL);
		previous = next;
	}
}

void CameraExclusion::DrawCircleYZ(LHPoint& centre, float radius_y, float radius_z, float offset, LH3DColor* color)
{
	LHPoint previous = LHPoint(offset, 0.0f, radius_z) + centre;
	for (int i = 1; i <= 16; i++)
	{
		float   angle = i * EIGHTH_PI_F;
		LHPoint next = LHPoint(offset, sin(angle) * radius_y, cos(angle) * radius_z) + centre;
		LH3DLine::AddLine(previous, next, color, NULL);
		previous = next;
	}
}

void CameraExclusion::DrawSphere(LHPoint& centre, float radius, LH3DColor* color)
{
	DrawCircleXZ(centre, radius, radius, 0.0f, color);
	DrawCircleXY(centre, radius, radius, 0.0f, color);
	DrawCircleYZ(centre, radius, radius, 0.0f, color);
}

void CameraExclusion::DrawSphere(LHPoint& centre, float radius, float height, LH3DColor* color)
{
	DrawCircleXZ(centre, radius, radius, 0.0f, color);
	DrawCircleXY(centre, radius, height, 0.0f, color);
	DrawCircleYZ(centre, height, radius, 0.0f, color);
}

void ResetCameraModeNew3()
{
	CameraExclusion::RemoveAll();
	CameraExclusion::ResetExclusionFile(CAMERA_EXCLUSION_ID_DEFAULT);
	CameraModeNew3::NoCross = 0;
	TiltInput = 0.0f;
	CameraExclusion::DistanceFromInclusionEdge = BigDistance;
	RotateInput = 0.0f;
	ZoomInput = 0.0f;
	ForwardInput = 0.0f;
	StrafeInput = 0.0f;
	CameraModeNew3::Dragging = false;
	WasRotateAroundMouseHeld = false;
	WasActionHeld = false;
	WasMoveHeld = false;
	InputActive = false;
	RotateAroundMouseHeld = false;
	ZoomHeld = false;
	ActionHeld = false;
	MoveHeld = false;
	CameraGrabZoomer.SetPosition(0.0f);
	CameraModeNew3::ActiveTricons = 0;
	memset(TriconAlphas, 0, sizeof(TriconAlphas));
	CameraModeNew3::RotateTriconAngle = 0.0f;
	SpecialVillager::Speaker = NULL;
	Temple::UseExitCamera = false;
	LH3DCreature::SparklingCreature = NULL;
}
