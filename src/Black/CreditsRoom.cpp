#include "CreditsRoom.h"

#include "ColourConstants.h" /* For White */
#include "Game.h"
#include "GameTimeConstants.h"
#include "Temple.h"

CREDITS_ROOM_SCROLL CreditsRoom::SelectedScroll;

bool32_t CreditsRoom::CreditsScrollCreditsSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_CREDITS;
	return true;
}

bool32_t CreditsRoom::CreditsScrollNavigationSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_NAVIGATION;
	return true;
}

bool32_t CreditsRoom::CreditsScrollCreatureSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_CREATURE;
	return true;
}

bool32_t CreditsRoom::CreditsScrollVillageLifeSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_VILLAGE_LIFE;
	return true;
}

bool32_t CreditsRoom::CreditsScrollMiraclesSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_MIRACLES;
	return true;
}

bool32_t CreditsRoom::CreditsScrollMiscalaneusSet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_MISC;
	return true;
}

bool32_t CreditsRoom::CreditsScrollTextHistorySet(CallbackData& data)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREDITS_ROOM_SCROLL_PITCH, 0.0f, 0.0f);
	SelectedScroll = CREDITS_ROOM_SCROLL_TEXT_HISTORY;
	return true;
}
