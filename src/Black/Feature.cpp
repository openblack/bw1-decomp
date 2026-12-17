#include "Feature.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For _stricmp, strlen */

#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/RPHolder.h>

#include "FeatureInfo.h" /* For GFeatureInfo */
#include "Flowers.h"
#include "Game.h"         /* For GGame */
#include "Game3DObject.h" /* For class Game3DObject */
#include "GameOSFile.h"   /* For class GameOSFile */
#include "PlannedFeature.h"
#include "Setup.h" /* For GSetup */

#ifdef VERSION_BW1WCI
#include "FlowersInfo.h"
#include "LandscapeConstants.h"

#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) < 37 ? 2 : (line) < 211 ? 7 : 8))
#endif

GFeatureInfo GFeatureInfo::Infos[FEATURE_INFO_LAST];

#ifndef VERSION_BW1WCI
#include "FlowersInfo.h"
#endif

static inline int GetFeatureTableOffsetInRecords(const GFeatureInfo* info)
{
	const intptr_t byteOffset = reinterpret_cast<intptr_t>(info) - reinterpret_cast<intptr_t>(GFeatureInfo::GetInfo());
	return byteOffset / static_cast<intptr_t>(sizeof(GFeatureInfo));
}

Feature* Feature::Create(const MapCoords& coords, const GFeatureInfo* info, float y_angle, float scale,
                         float percent_built, bool32_t under_construction)
{
	Feature* feature = NEW(19) Feature(coords, info, y_angle, scale, percent_built, under_construction);
	if (feature != NULL)
	{
		feature->CallVirtualFunctionsForCreation(coords);
	}
#ifdef VERSION_BW1WCI
	if (GetFeatureTableOffsetInRecords(info) == FEATURE_INFO_CRATER)
	{
		feature->SetIndestructable(true);
	}
#endif
	return feature;
}

GPlayer* Feature::GetPlayer()
{
	return GGame::g_game->GetNeutralPlayer();
}

PlannedMultiMapFixed* Feature::ConvertToPlanned()
{
	PlannedFeature* planned = NEW(37) PlannedFeature(Pos, GetInfo(), NULL, GetYAngle(), GetScale());
	if (planned != NULL)
	{
		ToBeDeleted(false);
	}
	return planned;
}

PlannedFeature::PlannedFeature(const MapCoords& coords, const GFeatureInfo* info, GameThing* owner, float y_angle,
                               float scale)
	: PlannedMultiMapFixed(coords, info, y_angle, scale)
{
	Owner = owner;
}

const GFeatureInfo* PlannedFeature::GetInfo()
{
	return static_cast<const GFeatureInfo*>(info.Get());
}

MultiMapFixed* PlannedFeature::CreatePlanned(float percent_built)
{
	const float placementAngle = GetAngle();
	if (GetInfo()->IsOkToCreateAtPos(Pos, placementAngle, GetScale()))
	{
		const float creationAngle = GetAngle();
		return Feature::Create(Pos, GetInfo(), creationAngle, GetScale(), percent_built, true);
	}
	return NULL;
}

bool32_t PlannedFeature::Save(GameOSFile& file)
{
	if (PlannedMultiMapFixed::Save(file))
	{
		file.WritePtr(Owner);
		return true;
	}
	return false;
}

bool32_t PlannedFeature::Load(GameOSFile& file)
{
	if (PlannedMultiMapFixed::Load(file))
	{
		file.ReadPtr(&Owner);
		return true;
	}
	return false;
}

static inline int EncodeScriptFloat(float value)
{
	return static_cast<int>(value * SCRIPT_SAVE_FLOAT_SCALE);
}

uint32_t Feature::SaveObject(LHOSFile& file, const MapCoords* origin)
{
	const bool32_t shouldSave = CheckAndSetSaved();
	if (shouldSave)
	{
		char commandText[200];
		char coordText[100];
		char infoText[100];

		MapCoords   relativePos = (origin != NULL) ? (Pos - *origin) : Pos;
		const float scale = GetScale();
		const float yAngle = GetYAngle();
		sprintf(commandText, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_NEW_FEATURE),
		        relativePos.ConvertToText(coordText), GetInfoText(infoText), EncodeScriptFloat(yAngle),
		        EncodeScriptFloat(scale), UnderConstruction);
		GSetup::WriteToFile(this, file, commandText, strlen(commandText));
	}
	return shouldSave;
}

SCRIPT_OBJECT_TYPE Feature::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_FEATURE;
}

bool32_t Feature::IsMushroom(Creature* creature)
{
	return GetFeatureTableOffsetInRecords(GetInfo()) == FEATURE_INFO_MAGIC_MUSHROOM;
}

const char* GFeatureInfo::GetInfoText() const
{
	return DebugString;
}

char* Feature::GetInfoText(char* buffer)
{
	sprintf(buffer, "%s", GetInfo()->GetInfoText());
	return buffer;
}

int Feature::GetInfoFromText(char* text)
{
	int featureIndex = 0;
	for (const GFeatureInfo* info = GFeatureInfo::Infos; info < &GFeatureInfo::Infos[FEATURE_INFO_LAST];
	     ++info, ++featureIndex)
	{
		if (_stricmp(text, info->GetInfoText()) == 0)
		{
			return featureIndex;
		}
	}
	return FEATURE_INFO_LAST;
}

static inline bool32_t IsArkDryDock(Feature* feature)
{
	return GetFeatureTableOffsetInRecords(feature->GetInfo()) == FEATURE_INFO_ARK_DRY_DOCK;
}

bool32_t Feature::IsDrawBuilding()
{
	if (IsArkDryDock(this))
	{
		return !IsBuilt();
	}
	return MultiMapFixed::IsDrawBuilding();
}

static inline bool32_t ShowDryDockHelp(Feature* feature)
{
	return IsArkDryDock(feature) && feature->GetPercentBuilt() >= 1.0f;
}

HELP_TEXT Feature::GetQueryFirstEnumText()
{
	if (ShowDryDockHelp(this))
	{
		return (HELP_TEXT)HELP_TEXT_QUESTION_FEATURE_INFO_ARK_DRY_DOCK_01;
	}
	return Object::GetQueryFirstEnumText();
}

HELP_TEXT Feature::GetQueryLastEnumText()
{
	if (ShowDryDockHelp(this))
	{
		return (HELP_TEXT)HELP_TEXT_QUESTION_FEATURE_INFO_ARK_DRY_DOCK_01;
	}
	return Object::GetQueryLastEnumText();
}

GFlowersInfo GFlowersInfo::Infos[FLOWERS_INFO_LAST];

Flowers::Flowers(const MapCoords& coords, const GFlowersInfo* info, float y_angle, float scale)
	: Feature(coords, info, y_angle, scale, 1.0f, false)
{
}

Flowers* Flowers::Create(const MapCoords& coords, const GFlowersInfo* info, float y_angle, float scale)
{
	Flowers* flowers = NEW(211) Flowers(coords, info, y_angle, scale);
	if (flowers != NULL)
	{
		flowers->CallVirtualFunctionsForCreation(coords);
	}
	return flowers;
}

void Flowers::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Feature::CallVirtualFunctionsForCreation(coords);
	if (Game3dObject != NULL)
	{
		Game3dObject->UpdateMelting();
		Game3dObject->SetDynamicLighting(false);
		Game3dObject->SetCastDynamicShadow(false);
		Game3dObject->SetShadowOnTexture(false);
	}
}

uint32_t Flowers::SaveObject(LHOSFile& file, const MapCoords* origin)
{
	const bool32_t shouldSave = CheckAndSetSaved();
	if (shouldSave)
	{
		char commandText[200];
		char coordText[100];
		char infoText[100];

		MapCoords   relativePos = (origin != NULL) ? (Pos - *origin) : Pos;
		const float scale = GetScale();
		const float yAngle = GetYAngle();
		sprintf(commandText, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_FLOWERS),
		        relativePos.ConvertToText(coordText), GetInfoText(infoText), EncodeScriptFloat(yAngle),
		        EncodeScriptFloat(scale));
		GSetup::WriteToFile(this, file, commandText, strlen(commandText));
	}
	return shouldSave;
}

#ifdef VERSION_BW1WCI
void Feature::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MultiMapFixed::CallVirtualFunctionsForCreation(coords);
	if (Game3dObject->GetMesh() == LH3DMesh::GetPackedMesh(MSH_O_EGGTREE))
	{
		Game3dObject->SetShadowOnTextureChroma(true);
	}
	if (Game3dObject->GetMesh() == LH3DMesh::GetPackedMesh(MSH_B_CREATURE_RACE_PILLER))
	{
		Game3dObject->SetDisappear(false);
	}
}

SCRIPT_OBJECT_TYPE Flowers::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_FLOWERS;
}

float Feature::GetRoutePlanRadius(Creature* creature)
{
	if (IsEggTree())
	{
		return 1.0f;
	}
	return Object::GetRoutePlanRadius(creature);
}

bool32_t Feature::IsEggTree()
{
	const int offset = GetFeatureTableOffsetInRecords(GetInfo());
	if (offset == FEATURE_INFO_EGG_TREE)
	{
		return true;
	}
	if (offset == FEATURE_INFO_EGG_TREE_2)
	{
		return true;
	}
	if (offset == FEATURE_INFO_EGG_TREE_3)
	{
		return true;
	}
	return offset == FEATURE_INFO_EGG_TREE_4;
}

void Feature::AddToRoutePlan(RPHolder* holder, Creature* creature, bool32_t update,
                             void(__cdecl* add_function)(intptr_t object_id, Point2D position, float radius,
                                                         bool32_t update))
{
	if (GetMesh() == MSH_BOWLINGTHING)
	{
		static int   BowlingRoutePointsPerEdge = 7;
		static float BowlingRouteRadius = 7.0f;

		const intptr_t objectId = reinterpret_cast<intptr_t>(this);
		float          scaledRadius = Game3dObject->scale;
		scaledRadius *= BowlingRouteRadius;

		LHMatrix matrix;
		GetWorldMatrix(&matrix);

		int         sample;
		const float frontStepX = BOWLING_ROUTE_WIDTH / BowlingRoutePointsPerEdge;
		LHPoint     edgeStep(frontStepX, 0.0f, 0.0f);
		for (sample = 0; sample < BowlingRoutePointsPerEdge; sample++)
		{
			LHPoint frontEdgePoint(-BOWLING_ROUTE_HALF_WIDTH, 0.0f, BOWLING_ROUTE_FRONT);
			frontEdgePoint += edgeStep * sample;
			matrix.TransformPoint(frontEdgePoint);
			if (add_function != NULL)
			{
				add_function(objectId, Point2D(frontEdgePoint.x, frontEdgePoint.z), scaledRadius, update);
			}
			else
			{
				holder->AddObject(objectId, Point2D(frontEdgePoint.x, frontEdgePoint.z), scaledRadius, update);
			}
		}

		const float sideStepZ = -(BOWLING_ROUTE_LENGTH / BowlingRoutePointsPerEdge);
		edgeStep.Set(0.0f, 0.0f, sideStepZ);
		for (sample = 0; sample < BowlingRoutePointsPerEdge; sample++)
		{
			LHPoint leftEdgePoint(-BOWLING_ROUTE_HALF_WIDTH, 0.0f, BOWLING_ROUTE_FRONT);
			leftEdgePoint += edgeStep * sample;
			matrix.TransformPoint(leftEdgePoint);
			if (add_function != NULL)
			{
				add_function(objectId, Point2D(leftEdgePoint.x, leftEdgePoint.z), scaledRadius, update);
			}
			else
			{
				holder->AddObject(objectId, Point2D(leftEdgePoint.x, leftEdgePoint.z), scaledRadius, update);
			}
		}

		for (sample = 0; sample < BowlingRoutePointsPerEdge; sample++)
		{
			LHPoint rightEdgePoint(BOWLING_ROUTE_HALF_WIDTH, 0.0f, BOWLING_ROUTE_FRONT);
			rightEdgePoint += edgeStep * sample;
			matrix.TransformPoint(rightEdgePoint);
			if (add_function != NULL)
			{
				add_function(objectId, Point2D(rightEdgePoint.x, rightEdgePoint.z), scaledRadius, update);
			}
			else
			{
				holder->AddObject(objectId, Point2D(rightEdgePoint.x, rightEdgePoint.z), scaledRadius, update);
			}
		}
	}
	else if (IsEggTree())
	{
		SimpleAddToRoutePlan(holder, creature, update, add_function);
	}
	else
	{
		Object::AddToRoutePlan(holder, creature, update, add_function);
	}
}
#endif
