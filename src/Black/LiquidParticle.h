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
	float field_0x0;
	float field_0x4;
	float field_0x8;
	float field_0xc;
	float field_0x10;
	float field_0x14;
	float field_0x18;
	float field_0x1c;
	float field_0x20;
	float field_0x24;
	float field_0x28;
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
	// BW1W120 005529e0 BW1M119 inlined
	void SetPoint(LHPoint new_point) { point = new_point; }
};
static_assert(sizeof(LiquidParticleGroup) == 0xb01c, "Data type is of wrong size");

// BW1W120 005cdfc0 BW1M119 01364360
void __stdcall sparklecbstub(struct LiquidParticleGroup* group, unsigned long data);

// Existing extracted free APIs.
void UpdateLiquidParticles(float time); // 00845d00
void DrawLiquidParticles();             // 00845c50

#define LIQUID_PARTICLE_TYPE_PUFF 4

// BW1W120 00845c20 BW1M119 01043c90 (LHCombined Release)
void AddLiquidParticle(LHPoint& pos, LHPoint& velocity, unsigned long colour, float size, long type);

#endif /* BW1_DECOMP_LIQUID_PARTICLE_INCLUDED_H */
