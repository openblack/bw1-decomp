#include "WorldRoomCamera.h"

#include "ColourConstants.h" /* For White */

void WorldRoomCamera::Close()
{
	InnerCamera::Close();
}

void WorldRoomCamera::Update(InnerRoom* room, float delta_time, int button_state, int right_button,
                             const LHCoord& coord, bool pressed_outside_control)
{
	InnerCamera::Update(room, delta_time, button_state, right_button, coord, pressed_outside_control);
}
