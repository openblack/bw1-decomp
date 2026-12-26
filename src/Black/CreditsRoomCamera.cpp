#include "CreditsRoom.h"

bool32_t (*CreditsRoom::ControlSetCallbacks[CREDITS_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreditsRoom::CreditsScrollCreditsSet,    CreditsRoom::CreditsScrollNavigationSet,
	CreditsRoom::CreditsScrollCreatureSet,   CreditsRoom::CreditsScrollVillageLifeSet,
	CreditsRoom::CreditsScrollMiraclesSet,   CreditsRoom::CreditsScrollMiscalaneusSet,
	CreditsRoom::CreditsScrollTextHistorySet};

bool32_t (*CreditsRoom::ControlGetCallbacks[CREDITS_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreditsRoom::CreditsScrollCreditsGet,    CreditsRoom::CreditsScrollNavigationGet,
	CreditsRoom::CreditsScrollCreatureGet,   CreditsRoom::CreditsScrollVillageLifeGet,
	CreditsRoom::CreditsScrollMiraclesGet,   CreditsRoom::CreditsScrollMiscalaneusGet,
	CreditsRoom::CreditsScrollTextHistoryGet};

ControlDescriptionData CreditsRoom::Controls[CREDITS_ROOM_CONTROL_COUNT] = {
	{"LH_SCROLL_LIB01"}, {"LH_SCROLL_LIB02"}, {"LH_SCROLL_LIB03"}, {"LH_SCROLL_LIB04"},
	{"LH_SCROLL_LIB05"}, {"LH_SCROLL_LIB06"}, {"LH_SCROLL_LIB07"},
};
