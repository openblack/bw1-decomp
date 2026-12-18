#ifndef BW1_DECOMP_LIQUID_PARTICLE_INCLUDED_H
#define BW1_DECOMP_LIQUID_PARTICLE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For NULL */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

// Forward Declares

class GInterface;

struct LiquidParticle
{
	LHPoint  Position; /* 0x0 */
	LHPoint  Velocity;
	uint32_t Type; /* 0x18 */
	uint32_t Variant;
	uint32_t Colour; /* 0x20 */
	float    Age;
	float    Size;

	// BW1W120 00845fa0 BW1M119 010431e0 (LHCombined Release)
	void Initialise(LHPoint& pos, LHPoint& velocity, unsigned long colour, float size, long type);
	// BW1W120 00846010 BW1M119 01042e70 (LHCombined Release)
	bool32_t Update(float time);
	// BW1W120 00846280 BW1M119 010429d0 (LHCombined Release)
	void Draw();
};
static_assert(sizeof(LiquidParticle) == 0x2c, "Data type is of wrong size");

struct LiquidParticleGroup
{
	struct LiquidParticle       ParticleBuffer[0x400]; /* 0x0 */
	uint32_t                    ParticleCount;         /* 0xb000 */
	struct LHPoint              point;
	struct LiquidParticleGroup* next; /* 0xb010 */
	GInterface*                 iface;
	void(__stdcall* sparkle_func)(struct LiquidParticleGroup* group, unsigned long data);

	// BW1W120 00ef7538 BW1M119 011ff11c (LHCombined Release)
	static LiquidParticleGroup* first;
	// BW1W120 00ef753c BW1M119 011ff118 (LHCombined Release)
	static LiquidParticleGroup* system;

	// BW1W120 inlined BW1M119 inlined
	LiquidParticleGroup()
	{
		sparkle_func = NULL;
		iface = NULL;
		next = first;
		first = this;
		point = LHPoint(0.0f, 0.0f, 0.0f);
		ParticleCount = 0;
	}
	// BW1W120 inlined BW1M119 inlined
	~LiquidParticleGroup()
	{
		if (this == first)
		{
			first = next;
		}
		else
		{
			for (LiquidParticleGroup* group = first; group != NULL; group = group->next)
			{
				if (group->next == this)
				{
					group->next = next;
					break;
				}
			}
		}
	}

	// BW1W120 00845d30 BW1M119 01043690 (LHCombined Release)
	void AddLiquidParticle(LHPoint& pos, LHPoint& velocity, unsigned long colour, float size, long type);
	// BW1W120 00845cd0 BW1M119 01017060 (LHCombined Release)
	void Draw();
	// BW1W120 00845ee0 BW1M119 01043350 (LHCombined Release)
	void DrawLiquidParticles_();
	// BW1W120 00845f20 BW1M119 01009810 (LHCombined Release)
	void UpdateLiquidParticles_(float time);
	// BW1W120 00845df0 BW1M119 01043400 (LHCombined Release)
	static void InitialiseLiquidParticles();
	// BW1W120 00845d80 BW1M119 010435c0 (LHCombined Release)
	static void UninitialiseLiquidParticles();
	// BW1W120 005529e0 BW1M119 inlined
	void SetPoint(LHPoint new_point) { point = new_point; }
};
static_assert(sizeof(LiquidParticleGroup) == 0xb01c, "Data type is of wrong size");

// BW1W120 005cdfc0 BW1M119 01364360
void __stdcall sparklecbstub(struct LiquidParticleGroup* group, unsigned long data);

// BW1W120 00845d00 BW1M119 01009770 (LHCombined Release)
void UpdateLiquidParticles(float time);
// BW1W120 00845c50 BW1M119 01017140 (LHCombined Release)
void DrawLiquidParticles();
// BW1W120 00845c00 BW1M119 01043d70 (LHCombined Release)
void InitialiseLiquidParticles();
// BW1W120 00845c10 BW1M119 01043d10 (LHCombined Release)
void UninitialiseLiquidParticles();

#define LIQUID_PARTICLE_TYPE_SPLATTER 0
#define LIQUID_PARTICLE_TYPE_PUFF     4
#define LIQUID_PARTICLE_VARIANT_COUNT 16

// BW1W120 00845c20 BW1M119 01043c90 (LHCombined Release)
void AddLiquidParticle(LHPoint& pos, LHPoint& velocity, unsigned long colour, float size, long type);

#endif /* BW1_DECOMP_LIQUID_PARTICLE_INCLUDED_H */
