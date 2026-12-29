#include "CreatureRoom.h" /* For class CreatureRoom */

bool32_t (*CreatureRoom::ControlSetCallbacks[CREATURE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreatureRoom::CreatureScrollCreatureSet, //
	CreatureRoom::CreatureScrollFightSet,    //
	CreatureRoom::CreatureScrollLikesSet,    //
	CreatureRoom::CreatureScrollMagicSet,    //
};

bool32_t (*CreatureRoom::ControlGetCallbacks[CREATURE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CreatureRoom::CreatureScrollCreatureGet, //
	CreatureRoom::CreatureScrollFightGet,    //
	CreatureRoom::CreatureScrollLikesGet,    //
	CreatureRoom::CreatureScrollMagicGet,    //
};

ControlDescriptionData CreatureRoom::Controls[CREATURE_ROOM_CONTROL_COUNT] = {
	{"LH_SCROLL_CREATURE"}, //
	{"LH_SCROLL_FIGHT"},    //
	{"LH_SCROLL_LIKES"},    //
	{"LH_SCROLL_MAGIC"},    //
};
