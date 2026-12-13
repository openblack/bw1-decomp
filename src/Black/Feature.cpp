#include "Feature.h"

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For _stricmp, strlen */

#include "FeatureInfo.h" /* For GFeatureInfo */
#include "Flowers.h"
#include "FlowersInfo.h"
#include "Game.h"         /* For GGame */
#include "Game3DObject.h" /* For class Game3DObject */
#include "GameOSFile.h"   /* For class GameOSFile */
#include "PlannedFeature.h"
#include "Setup.h" /* For GSetup */

GFeatureInfo GFeatureInfo::Infos[FEATURE_INFO_LAST];

Feature* Feature::Create(const MapCoords& coords, const GFeatureInfo* info, float y_angle, float scale,
                         float percent_built, bool32_t under_construction)
{
	Feature* feature = NEW(19) Feature(coords, info, y_angle, scale, percent_built, under_construction);
	if (feature != NULL)
	{
		feature->CallVirtualFunctionsForCreation(coords);
	}
	return feature;
}

GPlayer* Feature::GetPlayer()
{
	return &GGame::g_game->players[GGame::g_game->NeutralPlayerIndex];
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

#ifdef VERSION_BW1WCI
uint32_t PlannedFeature::GetSaveType()
{
	return GAME_THING_TYPE_PLANNED_FEATURE;
}

char* PlannedFeature::GetDebugText()
{
	return "PlannedFeature:";
}
#endif

const GFeatureInfo* PlannedFeature::GetInfo()
{
	return (const GFeatureInfo*)info.Get();
}

MultiMapFixed* PlannedFeature::CreatePlanned(float percent_built)
{
	float yAngle = YAngle;
	if (GetInfo()->IsOkToCreateAtPos(Pos, yAngle, GetScale()))
	{
		float angle = YAngle;
		return Feature::Create(Pos, GetInfo(), angle, GetScale(), percent_built, true);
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

uint32_t Feature::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	char text[200];
	char coordText[100];
	char infoText[100];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords relative = (coords != NULL) ? (Pos - *coords) : Pos;
		float     scale = GetScale();
		float     yAngle = GetYAngle();
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_NEW_FEATURE),
		        relative.ConvertToText(coordText), GetInfoText(infoText), (int)(yAngle * SCRIPT_SAVE_FLOAT_SCALE),
		        (int)(scale * SCRIPT_SAVE_FLOAT_SCALE), UnderConstruction);
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
	return saved;
}

SCRIPT_OBJECT_TYPE Feature::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_FEATURE;
}

bool32_t Feature::IsMushroom(Creature* creature)
{
	return GetInfo() - GFeatureInfo::Infos == FEATURE_INFO_MAGIC_MUSHROOM;
}

const char* GFeatureInfo::GetInfoText() const
{
	return DebugString;
}

char* Feature::GetInfoText(char* buffer)
{
	sprintf(buffer, "%s", ((const GFeatureInfo*)info)->GetInfoText());
	return buffer;
}

int Feature::GetInfoFromText(char* text)
{
	int index = 0;
	for (GFeatureInfo* info = GFeatureInfo::Infos; info < &GFeatureInfo::Infos[FEATURE_INFO_LAST]; info++)
	{
		if (_stricmp(text, info->GetInfoText()) == 0)
		{
			return index;
		}
		index++;
	}
	return FEATURE_INFO_LAST;
}

bool32_t Feature::IsDrawBuilding()
{
	if (GetInfo() - GFeatureInfo::Infos == FEATURE_INFO_ARK_DRY_DOCK)
	{
		return !IsBuilt();
	}
	return MultiMapFixed::IsDrawBuilding();
}

HELP_TEXT Feature::GetQueryFirstEnumText()
{
	if (GetInfo() - GFeatureInfo::Infos == FEATURE_INFO_ARK_DRY_DOCK && GetPercentBuilt() >= 1.0f)
	{
		return (HELP_TEXT)HELP_TEXT_QUESTION_FEATURE_INFO_ARK_DRY_DOCK_01;
	}
	return Object::GetQueryFirstEnumText();
}

HELP_TEXT Feature::GetQueryLastEnumText()
{
	if (GetInfo() - GFeatureInfo::Infos == FEATURE_INFO_ARK_DRY_DOCK && GetPercentBuilt() >= 1.0f)
	{
		return (HELP_TEXT)HELP_TEXT_QUESTION_FEATURE_INFO_ARK_DRY_DOCK_01;
	}
	return Object::GetQueryLastEnumText();
}

#ifdef VERSION_BW1WCI
bool32_t Feature::IsEggTree()
{
	int type = GetInfo() - GFeatureInfo::Infos;
	if (type == FEATURE_INFO_EGG_TREE)
	{
		return true;
	}
	if (type == FEATURE_INFO_EGG_TREE_2)
	{
		return true;
	}
	if (type == FEATURE_INFO_EGG_TREE_3)
	{
		return true;
	}
	return type == FEATURE_INFO_EGG_TREE_4;
}
#endif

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
	MultiMapFixed::CallVirtualFunctionsForCreation(coords);
	if (Game3dObject != NULL)
	{
		Game3dObject->UpdateMelting();
		Game3dObject->SetDynamicLighting(false);
		Game3dObject->SetCastDynamicShadow(false);
		Game3dObject->SetShadowOnTexture(false);
	}
}

uint32_t Flowers::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	char text[200];
	char coordText[100];
	char infoText[100];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords relative = (coords != NULL) ? (Pos - *coords) : Pos;
		float     scale = GetScale();
		float     yAngle = GetYAngle();
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_FLOWERS),
		        relative.ConvertToText(coordText), GetInfoText(infoText), (int)(yAngle * SCRIPT_SAVE_FLOAT_SCALE),
		        (int)(scale * SCRIPT_SAVE_FLOAT_SCALE));
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
	return saved;
}
