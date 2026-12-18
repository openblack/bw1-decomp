#ifndef BW1_DECOMP_VIRTUAL_INFLUENCE_INCLUDED_H
#define BW1_DECOMP_VIRTUAL_INFLUENCE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <re_common.h> /* For bool32_t */

#include "Base.h"         /* For struct Base */
#include "InflCalcType.h" /* For enum INFL_CALC_TYPE */
#include "MapCoords.h"    /* For struct MapCoords */

#define VIRTUAL_INFLUENCE_MAX_RADIUS           10.0f
#define VIRTUAL_INFLUENCE_STRENGTH_INCREASE    0.1f
#define VIRTUAL_INFLUENCE_MIN_STRENGTH         0.1f
#define VIRTUAL_INFLUENCE_SOUND_PITCH_SCALE    100.0f
#define VIRTUAL_INFLUENCE_PLAYER_DIVISOR       5.0f
#define VIRTUAL_INFLUENCE_BISECTION_ITERATIONS 4

// Forward Declares

class GInterfaceStatus;

class GVirtualInfluence : public Base
{
public:
	MapCoords         LastPosInInfluence; /* 0x8 */
	MapCoords         InfluenceEdgePos;   /* 0x14 */
	MapCoords         HandPos;            /* 0x20 */
	uint32_t          LastTurnInInfluence;
	float             Strength; /* 0x30 */
	float             MaxRadius;
	GInterfaceStatus* InterfaceStatus;
	bool              SoundPlaying;
	float             SoundStartStrength; /* 0x40 */
	bool32_t          Disabled;
	MapCoords         field_0x48;
	uint32_t          field_0x54;
	float             ChantFactor;
	uint32_t          field_0x5c;

	// Override methods

	// BW1W120 0076cd10 BW1M119 01162840
	virtual ~GVirtualInfluence();

	// Constructors

	// BW1W120 0076cca0 BW1M119 011628d0
	GVirtualInfluence(GInterfaceStatus* status);

	// Non-virtual methods

	// BW1W120 inlined BW1M119 01162b40
	GInterfaceStatus* GetInterfaceStatus() { return InterfaceStatus; }
	// BW1W120 0076cd40 BW1M119 01052220
	void Process();
	// BW1W120 0076ced0 BW1M119 01162690
	void StartSound(float fraction);
	// BW1W120 0076cf60 BW1M119 inlined
	void StopSound();
	// BW1W120 0076cf90 BW1M119 01162590
	void SetSoundFraction(float fraction);
	// BW1W120 0076d000 BW1M119 010761e0
	void Draw();
#ifndef VERSION_BW1W100
	// BW1W120 0076d210 BW1M119 null
	bool32_t IsActive();
#endif
	// BW1W120 0076d230 BW1M119 inlined
	float GetChantScale();
	// BW1W120 0076d240 BW1M119 010698c0
	float GetMaximumDistance();
	// BW1W120 0076d260 BW1M119 010699f0
	float GetMaximumTime();
	// BW1W120 0076d2a0 BW1M119 01064750
	float TakeChants();
	// BW1W120 0076d310 BW1M119 inlined
	float GetClampedStrength();
	// BW1W120 0076d330 BW1M119 0104cf50
	float GetInterfaceStatusInfluence(const MapCoords& pos, INFL_CALC_TYPE type);
	// BW1W120 0076d420 BW1M119 01067490
	float GetRadius();
};
static_assert(sizeof(GVirtualInfluence) == 0x60, "Data type is of wrong size");

#endif /* BW1_DECOMP_VIRTUAL_INFLUENCE_INCLUDED_H */
