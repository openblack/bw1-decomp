#include "PrayerSite.h"
#include "PrayerSiteInfo.h"
#include "PrayerIconInfo.h"
#include "GameTimeConstants.h"
#include "WorshipSpellIcon.h"

inline MESH_LIST GPrayerSiteInfo::GetMesh() const
{
	return Mesh;
}

inline GBaseInfo* GPrayerSiteInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = ARRAY_SIZE(Infos);
	return Infos;
}

GPrayerSiteInfo GPrayerSiteInfo::Infos[PRAYER_SITE_INFO_LAST];

inline GBaseInfo* GPrayerIconInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = ARRAY_SIZE(Infos);
	return Infos;
}

GPrayerIconInfo GPrayerIconInfo::Infos[PRAYER_ICON_INFO_LAST];

PrayerSite::PrayerSite(const MapCoords& coords, const GPrayerSiteInfo* info, float y_angle, float scale)
	: MultiMapFixed(coords, info, 0.0f, PRAYER_SITE_SCALE, 1.0f, 0), FirstIcon(NULL), SecondIcon(NULL), next(),
	  field_0x88(0)
{
}

void PrayerSite::ToBeDeleted(bool32_t delete_now) {}

int PrayerSite::fn_00670840()
{
	return 0;
}

void PrayerSite::fn_00670850() {}

bool32_t PrayerSite::fn_00670860()
{
	return true;
}

PrayerIcon* PrayerSite::GetIcon(int index)
{
	return (&FirstIcon)[index];
}

MapCoords PrayerSite::fn_00670880(int)
{
	MapCoords pos = Pos;
	return pos;
}

uint32_t PrayerSite::Process()
{
	return 3;
}

GPlayer* PrayerSite::GetPlayer()
{
	return NULL;
}

int PrayerSite::fn_006708D0()
{
	return 0;
}

Town* PrayerSite::GetTown()
{
	return NULL;
}

int PrayerSite::fn_006708F0()
{
	return 0;
}

PrayerIcon::PrayerIcon(const MapCoords& coords, const GPrayerIconInfo* info, PrayerSite* site, float y_angle,
                       float scale)
	: SingleMapFixed(coords, info, y_angle, scale), field_0x5c(0)
{
}

void PrayerIcon::ToBeDeleted(bool32_t delete_now) {}

int PrayerIcon::fn_00670990()
{
	return 0;
}

GPlayer* PrayerIcon::GetPlayer()
{
	return NULL;
}

Town* PrayerIcon::GetTown()
{
	return NULL;
}

int PrayerIcon::fn_006709C0()
{
	return 0;
}

uint32_t PrayerIcon::Process()
{
	return 3;
}

Citadel* PrayerIcon::GetCitadel()
{
	return NULL;
}

void PrayerIcon::Draw() {}

int PrayerIcon::fn_00670A00()
{
	return 0;
}

bool32_t PrayerSite::CreatureMustAvoid(Creature* creature)
{
	return false;
}
