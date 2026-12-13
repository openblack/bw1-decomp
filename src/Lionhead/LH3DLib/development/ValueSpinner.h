#ifndef BW1_DECOMP_VALUESPINNER_INCLUDED_H
#define BW1_DECOMP_VALUESPINNER_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For NULL */

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LHPoint.h>   /* For struct LHPoint */

#include <Black/DrawingObject.h> /* For struct DrawingObject */

#define VALUE_SPINNER_RISE_PER_SECOND 10.0f
#define VALUE_SPINNER_LIFETIME        5.0f
#define VALUE_SPINNER_TEXT_SIZE       15.0f
#define VALUE_SPINNER_SHADOW_DEPTH    0.1f
#define VALUE_SPINNER_CLIP_BOTTOM     4096.0f
#define VALUE_SPINNER_DECIMAL_BASE    10
#define VALUE_SPINNER_BELIEF_GAIN     0xff00a010
#define VALUE_SPINNER_BELIEF_LOSS     0xffff0000

struct GatheringText;

struct ValueSpinner : public DrawingObject
{
	enum TEXTTYPE_ENUM
	{
		TEXTTYPE_BELIEF,
		TEXTTYPE_ALIGNMENT,
	};

	ValueSpinner()
	{
		Font = NULL;
		TimeRemaining = 0.0f;
		next = first;
		first = this;
	}

	// BW1W120 00ed92e8 BW1M119 013241e8 (LHCombined Release)
	static ValueSpinner* first;

	// BW1W120 004382d0 BW1M119 010059a0
	virtual void UpdatePosition(float time) { point.y += time * VALUE_SPINNER_RISE_PER_SECOND; }
	// BW1W120 inlined BW1M119 010b4c10
	virtual ~ValueSpinner()
	{
		ValueSpinner* spinner = first;
		if (spinner == this)
		{
			first = next;
		}
		else
		{
			for (; spinner->next != NULL; spinner = spinner->next)
			{
				if (spinner->next == this)
				{
					spinner->next = next;
					break;
				}
			}
		}
	}
	// BW1W120 00833cb0 BW1M119 01001120 (LHCombined Release)
	ValueSpinner* Update(float time);
	// BW1W120 00833ae0 BW1M119 010c1ca0 (LHCombined Release)
	void Init(const LHPoint& point, float value, TEXTTYPE_ENUM type);
	// BW1W120 00833a50 BW1M119 010c1de0 (LHCombined Release)
	void Init(const LHPoint& point, int value, TEXTTYPE_ENUM type);
	// BW1W120 00833a00 BW1M119 010c1f00 (LHCombined Release)
	void Init(const LHPoint& point, wchar_t* text, const LH3DColor& color);
	// BW1W120 00833b90 BW1M119 0103e9e0 (LHCombined Release)
	void Draw();
	// BW1W120 inlined BW1M119 0100b320
	void AddDrawing();

	ValueSpinner*  next; /* 0x4 */
	LHPoint        point;
	GatheringText* Font;
	float          TimeRemaining;
	LH3DColor      color;
	wchar_t        text[0x40]; /* 0x20 */
};

#endif /* BW1_DECOMP_VALUESPINNER_INCLUDED_H */
