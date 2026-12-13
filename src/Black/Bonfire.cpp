#include "Bonfire.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "MobileStaticInfo.h"
#include "ParticleContainer.h"
#include "Script.h" /* For SCRIPT_FEATURE_COMMANDS_CREATE_BONFIRE */
#include "Setup.h"  /* For class GSetup */
#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

Bonfire::Bonfire(const MapCoords& coords, float temperature, float y_angle, float scale)
	: Rock(coords, &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_BONFIRE], NULL, NULL, y_angle, scale)
{
	SetToZero();
	GParticleContainer::CreateSpotVisualWithSpecifiedDuration(coords, SPOT_VISUAL_BONFIRE, 1.0f, -1, this);
}

void Bonfire::SetToZero() {}

void Bonfire::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MobileStatic::CallVirtualFunctionsForCreation(coords);
}

Bonfire* Bonfire::Create(const MapCoords& coords, float temperature, float y_angle, float scale)
{
	Bonfire* bonfire = NEW(30) Bonfire(coords, temperature, y_angle, scale);
	if (bonfire)
	{
		bonfire->CallVirtualFunctionsForCreation(coords);
	}
	return bonfire;
}

uint32_t Bonfire::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	char text[200];
	char coordText[100];

	if (CheckAndSetSaved())
	{
		MapCoords relative = (coords != NULL) ? (Pos - *coords) : Pos;
		float     temperature = GetTemperature();
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_BONFIRE),
		        relative.ConvertToText(coordText), temperature, GetYAngle(), GetScale());
		GSetup::WriteToFile(this, file, text, strlen(text));
		return CheckAndSetSaved();
	}
	return false;
}

bool32_t Bonfire::Save(GameOSFile& file)
{
	if (Rock::Save(file))
	{
		file.WriteIt(UnusedSavedValue);
		return true;
	}
	return false;
}

bool32_t Bonfire::Load(GameOSFile& file)
{
	if (Rock::Load(file))
	{
		file.ReadIt(UnusedSavedValue);
		return true;
	}
	return false;
}

SCRIPT_OBJECT_TYPE Bonfire::GetScriptObjectType()
{
	return MobileStatic::GetScriptObjectType();
}

void Bonfire::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage) {}

void Bonfire::Draw()
{
	Rock::Draw();
}
