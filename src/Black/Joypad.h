#ifndef BW1_DECOMP_JOYPAD_INCLUDED_H
#define BW1_DECOMP_JOYPAD_INCLUDED_H

#ifdef VERSION_BW1WCI

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h>                          /* For enum MAGIC_TYPE */
#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>   /* For class LHLinkedList */
#include <re_common.h>                            /* For bool32_t */

// Forward Declares

class Game3DObject;
class Object;
class Villager;
struct LHJoypad;
struct MapCoords;

#define JOYPAD_CHANTS_PER_VILLAGER 4.5f

class JoypadSpells
{
public:
	bool  Available[MAGIC_TYPE_LAST];
	float Chants[MAGIC_TYPE_LAST];
	float SpareChants;

	// Constructors

	// BW1WCI 005f8820 BW1MCI119 null
	JoypadSpells();

	// Non-virtual methods

	// BW1WCI 005f8830 BW1MCI119 null
	void Clear();
	// BW1WCI 005f8860 BW1MCI119 null
	float GetChants(MAGIC_TYPE type);
	// BW1WCI 005f8880 BW1MCI119 null
	void Update();
	// BW1WCI 005f8a10 BW1MCI119 null
	bool CastOnObject(MAGIC_TYPE type, Object* object);
	// BW1WCI 005f8aa0 BW1MCI119 null
	bool CastAtPos(MAGIC_TYPE type, const MapCoords& coords);
	// BW1WCI 005f8b30 BW1MCI119 null
	void Draw();
};
static_assert(sizeof(JoypadSpells) == 0xe0, "Data type is of wrong size");

class Joypad
{
public:
	float                   field_0x0;
	float                   field_0x4;
	float                   field_0x8;
	float                   field_0xc;
	LHJoypad*               Pad;
	Game3DObject*           DestinationMarker;
	LHPoint                 LookPoint;
	bool                    Moving;
	float                   MoveHeading;
	bool                    Looking;
	float                   LookHeading;
	float                   CameraHeading;
	float                   SearchStep;
	float                   SearchLineAlpha;
	float                   SearchRadius;
	LHLinkedList<Object*>   ObjectsInFront;
	LHLinkedList<Villager*> Followers;
	JoypadSpells            Spells;

	// BW1WCI 00c63f20 BW1MCI119 null
	static float Scale;

	// Constructors

	// BW1WCI 005f7840 BW1MCI119 null
	Joypad();
	// BW1WCI 005f78b0 BW1MCI119 null
	~Joypad();

	// Non-virtual methods

	// BW1WCI 005f78c0 BW1MCI119 null
	void Process();
	// BW1WCI 005f7900 BW1MCI119 null
	void Setup();
	// BW1WCI 005f7aa0 BW1MCI119 null
	void ReadInput();
	// BW1WCI 005f7b30 BW1MCI119 null
	void ControlCreature();
	// BW1WCI 005f8190 BW1MCI119 null
	bool IsLeftStickMoved();
	// BW1WCI 005f81d0 BW1MCI119 null
	bool IsRightStickMoved();
	// BW1WCI 005f8210 BW1MCI119 null
	bool IsButtonPressed(int button);
	// BW1WCI 005f8240 BW1MCI119 null
	void Draw();
	// BW1WCI 005f8540 BW1MCI119 null
	void ForEachPointInArc(LHPoint centre, float start_angle, float end_angle, float radius,
	                       void (Joypad::*callback)(LHPoint* point), float step);
	// BW1WCI 005f8660 BW1MCI119 null
	void FindObjectsAtPoint(LHPoint* point);
	// BW1WCI 005f87c0 BW1MCI119 null
	void AddFollower(Villager* villager);
	// BW1WCI inlined BW1MCI119 null
	long GetIndexInFront(Object* object)
	{
		long index = 0;
		for (LHLinkedNode<Object*>* node = ObjectsInFront.GetStart(); node != NULL; node = node->next.Get())
		{
			if (node->payload == object)
			{
				return index;
			}
			++index;
		}
		return -1;
	}
};
static_assert(sizeof(Joypad) == 0x134, "Data type is of wrong size");

// BW1WCI 00d984f0 BW1MCI119 null
extern Joypad g_joypad;

#endif /* VERSION_BW1WCI */

#endif /* BW1_DECOMP_JOYPAD_INCLUDED_H */
