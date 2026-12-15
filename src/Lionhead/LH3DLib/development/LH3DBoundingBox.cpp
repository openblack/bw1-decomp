#include "LH3DBoundingBox.h"

#include "LH3DObject.h" /* For LH3DObject */
#include "LH3DP3.h"     /* For LH3DP3 */
#include "LH3DTech.h"   /* For LH3DTech */
#include "LH3DTechHelpers.h"
#include "LH3DVertex.h"

bool32_t LH3DBoundingBox::CheckRegionOnScreen(LH3DObject* object)
{
#ifndef VERSION_BW1W100
	if (LH3DTech::g_b_P3)
	{
		return LH3DP3::CheckRegionOnScreenWrapper(this, object);
	}
#endif

	const float worldRadius = DiagonalLength * object->scale;
	LH3DObject::g_last_selected_box = false;
	LH3DObject::g_b_last_on_screen = false;

	LHPoint worldCentre;
	object->matrix.TransformPoint(worldCentre, centre);
	Vertex3D projectedCentre;
	TransformToClipping(&projectedCentre, &worldCentre, &LH3DTech::g_world_to_clipping);
	LH3DObject::g_last_distance = projectedCentre.rhw;
	if (!(projectedCentre.rhw + worldRadius < LH3DTech::g_info_transform.NearClip))
	{
		const LHPoint& position = object->matrix.GetPos();
		const float    offsetZ = position.z - LH3DTech::g_camera.pos.z;
		const float    offsetY = position.y - LH3DTech::g_camera.pos.y;
		const float    offsetX = position.x - LH3DTech::g_camera.pos.x;
		if (offsetX * offsetX + offsetY * offsetY + offsetZ * offsetZ < worldRadius * worldRadius)
		{
			object->SetNeedClipping(true);
			LH3DObject::g_b_last_on_screen = true;
			LH3DObject::g_last_selected_box = true;
			LH3DObject::g_last_radius = worldRadius;
			return true;
		}

		projectedCentre.rhw = 1.0f / projectedCentre.rhw;
		LH3DObject::g_last_radius = worldRadius;
		projectedCentre.x = (projectedCentre.x * projectedCentre.rhw + 1.0f) * LH3DTech::g_info_transform.HalfRes.x;
		projectedCentre.y = (1.0f - projectedCentre.y * projectedCentre.rhw) * LH3DTech::g_info_transform.HalfRes.y;
		float width = LH3DTech::g_info_transform.resolution.x;
		float screenRadius = worldRadius;
		screenRadius *= LH3DTech::g_info_transform.NearClip;
		screenRadius *= projectedCentre.rhw;
		screenRadius *= width * 0.5f;
		screenRadius /= LH3DTech::g_meter_width_screen_on_2;

		const float right = projectedCentre.x + screenRadius;
		if (!(right >= 0.0f))
		{
			goto offScreen;
		}

		const float left = projectedCentre.x - screenRadius;
		if (!(left <= width))
		{
			goto offScreen;
		}

		const float bottom = projectedCentre.y + screenRadius;
		if (!(bottom >= 0.0f))
		{
			goto offScreen;
		}

		const float top = projectedCentre.y - screenRadius;
		const float height = LH3DTech::g_info_transform.resolution.y;
		if (top <= height)
		{
			LH3DObject::g_b_last_on_screen = true;
			const float selectX = LH3DObject::g_selected_px - projectedCentre.x;
			const float selectY = LH3DObject::g_selected_py - projectedCentre.y;
			if (selectX * selectX + selectY * selectY < screenRadius * screenRadius)
			{
				LH3DObject::g_last_selected_box = true;
			}

			if (left > 0.0f && right < width && top > 0.0f && bottom < height)
			{
				object->SetNeedClipping(false);
			}
			else
			{
				object->SetNeedClipping(true);
			}
			return true;
		}
	}

offScreen:
	return false;
}
