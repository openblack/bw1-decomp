#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string> /* For the std::ctype<unsigned short>::id guard */
#endif
#include "TotemStatue.h"

#include <math.h> /* For fabs */

#include "Audio.h"        /* For GAudio */
#include "Game3DObject.h" /* For Game3DObject */
#include "Global.h"       /* For GGlobal */
#include "SoundTag.h"     /* For SoundTag */
#include "TotemStatueInfo.h"
#include "Town.h"
#include "TownCentre.h"

#include "ColourConstants.h" /* For White */

GTotemStatueInfo GTotemStatueInfo::Infos[TRIBE_TYPE_LAST];

TotemStatue::~TotemStatue()
{
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
}

void TotemStatue::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	MultiMapFixed::ToBeDeleted(delete_now);
}

void TotemStatue::DeleteDependancys()
{
	if (town_centre.Get())
	{
		town_centre->totem_statue.Clear();
	}
}

bool TotemStatue::InteractsWithPhysicsObjects()
{
	return false;
}

SCRIPT_OBJECT_TYPE TotemStatue::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_TOTEM_STATUE;
}

void TotemStatue::ReactToPhysicsImpact(PhysicsObject* param_1, bool param_2) {}

float TotemStatue::GetWorshipSpeed()
{
	return WorshipSpeed;
}

void TotemStatue::SetWorshipPercentage(float percentage)
{
	float moveTime = (float)fabs(WorshipSpeed - percentage) * TOTEM_STATUE_ZOOM_TIME_PER_PERCENTAGE;
	WorshipSpeed = percentage;
	zoomer.SetDestination(percentage, moveTime);
	Moving = true;
	GGlobal::Global.audio->ReleaseLoopOnSoundEffect(this, LH_SAMPLE_G_VILLAGEBELL, AUDIO_SFX_BANK_TYPE_IN_GAME);
	SoundTag::Create(this, LH_SAMPLE_G_TOTUMMOVE, false, LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, true,
	                 AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
}

Town* TotemStatue::GetTown()
{
	if (town_centre.Get() != NULL)
	{
		return town_centre.Get()->GetTown();
	}
	return NULL;
}

WorshipSite* TotemStatue::GetWorshipSite()
{
	if (GetTown())
	{
		return GetTown()->GetWorshipSite();
	}
	return NULL;
}

bool32_t TotemStatue::NetworkFriendlyEndLockedSelect(GInterfaceStatus* param_1)
{
	return true;
}

void TotemStatue::ResolveLoad()
{
	Object::ResolveLoad();
	SetPlayersCreature();
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
}

MESH_LIST GTotemStatueInfo::GetMesh() const
{
	return Mesh;
}

GBaseInfo* GTotemStatueInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = TRIBE_TYPE_LAST;
	return Infos;
}
