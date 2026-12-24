#ifndef BW1_DECOMP_PSYS_GESTURE_INCLUDED_H
#define BW1_DECOMP_PSYS_GESTURE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <chlasm/Enum.h> /* For enum GESTURE_TYPE, enum SPELL_SEED_TYPE, enum LEASH_TYPE, enum POWER_UP_TYPE */

#include <Lionhead/LH3DLib/development/LHPoint.h>   /* For LHPoint */
#include <Lionhead/LH3DLib/development/LHRegionF.h> /* For LHRegionF */

#include "PSysBaseModifiers.h" /* For the rule base classes */

enum GESTURE_DISPLAY_ORDER
{
	GESTURE_DISPLAY_ORDER_NONE = 0,
	GESTURE_DISPLAY_ORDER_CREATURE_SPECIAL_MOVE = 1,
	GESTURE_DISPLAY_ORDER_LEASH = 2,
	GESTURE_DISPLAY_ORDER_LEASH_TYPE = 3,
	GESTURE_DISPLAY_ORDER_FIRST_SPELL_SELECTION = 8,
	GESTURE_DISPLAY_ORDER_SECOND_SPELL_SELECTION = 9,
	GESTURE_DISPLAY_ORDER_REPEAT_SPELL = 10,
	GESTURE_DISPLAY_ORDER_SPELL = 11,
	GESTURE_DISPLAY_ORDER_CAST_SPELL = 12,
	GESTURE_DISPLAY_ORDER_CANCEL_POWER_UP = 13,
	GESTURE_DISPLAY_ORDER_POWER_UP = 14,
};

struct LookingFor
{
	GESTURE_DISPLAY_ORDER Order;
	SPELL_SEED_TYPE       SpellSeedType;
	LEASH_TYPE            LeashType;
	POWER_UP_TYPE         PowerUpType;
};

class AtomCollection;
class GInterfaceStatus;

class LookingForArray
{
public:
	LookingFor Gestures[GESTURE_TYPE_LAST];

	// BW1W120 inlined BW1M119 inlined
	LookingForArray() { SetToZero(); }

	// BW1W120 inlined BW1M119 01088680
	void SetToZero()
	{
		for (LookingFor* lookingFor = Gestures; lookingFor < Gestures + GESTURE_TYPE_LAST; lookingFor++)
		{
			lookingFor->Order = GESTURE_DISPLAY_ORDER_NONE;
			lookingFor->SpellSeedType = SPELL_SEED_TYPE_NONE;
			lookingFor->LeashType = LEASH_TYPE_NONE;
			lookingFor->PowerUpType = POWER_UP_TYPE_NONE;
		}
	}
};

class DisplayGestures
{
public:
	// BW1W120 0068aba0 BW1M119 010887e0
	static void SetLookingFor(const LookingForArray& looking_for);
	// BW1W120 0068aa60 BW1M119 01017f70
	static void AddDrawingAll();
};

class UR_GesturingRecognised : public AtomCreateRule
{
public:
	class AtomData : public BaseAtomModifierData
	{
	public:
		AtomData* Previous;
		AtomData* Next;

		// BW1W120 00688140 BW1M119 inlined
		AtomData(const AtomCollectionModifier* modifier);

		// BW1W120 006883c0 BW1M119 01017730
		static void DrawLightSheets();
		// BW1W120 00688320 BW1M119 inlined
		void Draw();

		// BW1W120 00688200 BW1M119 014129f0
		virtual ~AtomData();
	};

	// BW1W120 006883e0 BW1M119 014127e0
	UR_GesturingRecognised(PersistentOwner* owner);

	// BW1W120 006880b0 BW1M119 01412bb0
	static void OnClearMap();

	// BW1W120 006884b0 BW1M119 01413180
	~UR_GesturingRecognised();
	// BW1W120 006b0560 BW1M119 01469720
	virtual void DefineProperties(PropertyList* list);
	// BW1W120 006884f0 BW1M119 0107ef00
	virtual bool ModifyAtomCollection(AtomCollection* collection) const;

	// BW1W120 00688910 BW1M119 014116b0
	void ModifySubCollection(AtomCollection* collection, AtomData* data) const;
	// BW1W120 00689440 BW1M119 014112f0
	void FakeGestureOnLandscape(GESTURE_TYPE gesture, const LHPoint& pos, float scale, GInterfaceStatus* status);
	// BW1W120 00689790 BW1M119 01410ad0
	static void CopyRecSystemDataToPSys();

	float            LightSheetHeightScale;
	float            TimeToIdeal;
	float            HeightOffset;
	float            InterpGain;
	float            DieAge;
	float            LightSheetDieAge;
	float            MaxAlpha;
	long             NumAtoms;
	ParticleCreator* SpriteCreator;
	float            WiggleFreq;
	float            WiggleMag;
	float            WiggleMagY;
	float            WiggleSpeed;
	float            WigglePhaseSpeed;
	float            DispersalTime;
	float            ExplodeFactor;
	float            ExplodePause;
	long             CollectionAlphaPulse;
	long             CollectionAlphaInit;
	float            ShrinkTimeAfterDispersal;
	float            HandPulseDuration;
	uint32_t         field_0x80;
	uint32_t         field_0x84;
	uint32_t         field_0x88;
	long             SparkleGroup;
	bool             GoToIdeal;
	bool             DoTransition;
	uint8_t          field_0x92;
	uint8_t          field_0x93;

	// Static data

	// BW1W120 00d4eb00 BW1M119 01b42880
	static LHRegionF TransformedRegion;
};
static_assert(sizeof(UR_GesturingRecognised) == 0x94, "Data type is of wrong size");

#endif /* BW1_DECOMP_PSYS_GESTURE_INCLUDED_H */
