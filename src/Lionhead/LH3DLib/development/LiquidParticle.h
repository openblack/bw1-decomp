#ifndef BW1_DECOMP_LIQUID_PARTICLE_INCLUDED_H
#define BW1_DECOMP_LIQUID_PARTICLE_INCLUDED_H

#include <assert.h> /* For static_assert */

#include <Lionhead/LH3DLib/development/LH3DRender.h>  /* For LH3DRender::g_started_frame, LH3DRender::g_zsorter */
#include <Lionhead/LH3DLib/development/LH3DTech.h>    /* For LH3DTech::GetValueForZSorter */
#include <Lionhead/LH3DLib/development/LH3DZSorter.h> /* For LH3DZSorter::NewZObject */
#include <Lionhead/LH3DLib/development/LHPoint.h>     /* For struct LHPoint, bool32_t */

#define LIQUID_PARTICLE_GROUP_MAX_PARTICLES 0x400

enum LIQUID_PARTICLE_TYPE
{
	LIQUID_PARTICLE_TYPE_DROP = 0,
	LIQUID_PARTICLE_TYPE_SPARK = 1,
	LIQUID_PARTICLE_TYPE_SPARK_REVERSED = 2,
	LIQUID_PARTICLE_TYPE_SMOKE = 3,
	LIQUID_PARTICLE_TYPE_PUFF = 4,
};

enum LIQUID_PARTICLE_STATE
{
	LIQUID_PARTICLE_STATE_FALLING = 0,
	LIQUID_PARTICLE_STATE_SPLASHED = 1,
};

struct LiquidParticle
{
	LHPoint       Position; /* 0x0 */
	LHPoint       Velocity; /* 0xc */
	long          Type;     /* 0x18 */
	long          Frame;    /* 0x1c */
	unsigned long Colour;   /* 0x20 */
	float         Age;      /* 0x24 */
	float         Size;     /* 0x28 */

	// Constructors

	// BW1W120 inlined BW1M119 01043590 (LHCombined Release)
	LiquidParticle() {}

	// Non-virtual methods

	// BW1W120 00845fa0 BW1M119 010431e0 (LHCombined Release)
	void Initialise(LHPoint& position, LHPoint& velocity, unsigned long colour, float size, long type);
	// BW1W120 00846010 BW1M119 01042e70 (LHCombined Release)
	bool32_t Update(float time);
	// BW1W120 00846280 BW1M119 010429d0 (LHCombined Release)
	void Draw();
};
static_assert(sizeof(LiquidParticle) == 0x2c, "Data type is of wrong size");

struct LiquidParticleGroup
{
	LiquidParticle       Particles[LIQUID_PARTICLE_GROUP_MAX_PARTICLES]; /* 0x0 */
	long                 NumParticles;                                   /* 0xb000 */
	LHPoint              Position;
	LiquidParticleGroup* Next; /* 0xb010 */
	unsigned long        SparkleData;
	void(__stdcall* SparkleCallback)(LiquidParticleGroup* group, unsigned long data);

	// Static data

	// BW1W120 00ef753c BW1M119 011ff118 (LHCombined Release)
	static LiquidParticleGroup* system;
	// BW1W120 00ef7538 BW1M119 011ff11c (LHCombined Release)
	static LiquidParticleGroup* first;

	// Constructors

	// BW1W120 inlined BW1M119 inlined
	LiquidParticleGroup()
	{
		SparkleCallback = NULL;
		SparkleData = 0;
		Next = first;
		first = this;
		NumParticles = 0;
		Position = LHPoint(0.0f, 0.0f, 0.0f);
	}

	// Destructor

	// BW1W120 inlined BW1M119 inlined
	~LiquidParticleGroup()
	{
		if (this == first)
		{
			first = Next;
		}
		else
		{
			for (LiquidParticleGroup* group = first; group != NULL; group = group->Next)
			{
				if (group->Next == this)
				{
					group->Next = Next;
					break;
				}
			}
		}
	}

	// Static methods

	// BW1W120 00845df0 BW1M119 01043400 (LHCombined Release)
	static void InitialiseLiquidParticles();
	// BW1W120 00845d80 BW1M119 010435c0 (LHCombined Release)
	static void UninitialiseLiquidParticles();

	// Non-virtual methods

	// BW1W120 00845d30 BW1M119 01043690 (LHCombined Release)
	void AddLiquidParticle(LHPoint& position, LHPoint& velocity, unsigned long colour, float size, long type);
	// BW1W120 00845ee0 BW1M119 01043350 (LHCombined Release)
	void DrawLiquidParticles_();
	// BW1W120 00845f20 BW1M119 01009810 (LHCombined Release)
	void UpdateLiquidParticles_(float time);
	// BW1W120 00845cd0 BW1M119 01017060 (LHCombined Release)
	void Draw();
	// BW1W120 inlined BW1M119 010171d0 (LHCombined Release)
	void AddDrawing()
	{
		if (LH3DRender::g_started_frame)
		{
			LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&LiquidParticleGroup::Draw,
			                                  LH3DTech::GetValueForZSorter(Position), 0);
		}
	}
	// BW1W120 005529e0 BW1M119 inlined
	void SetPoint(LHPoint position) { Position = position; }
};
static_assert(sizeof(LiquidParticleGroup) == 0xb01c, "Data type is of wrong size");

// BW1W120 005cdfc0 BW1M119 01364360
void __stdcall sparklecbstub(LiquidParticleGroup* group, unsigned long data);

// BW1W120 00845c00 BW1M119 01043d70 (LHCombined Release)
void InitialiseLiquidParticles();
// BW1W120 00845c10 BW1M119 01043d10 (LHCombined Release)
void UninitialiseLiquidParticles();
// BW1W120 00845c20 BW1M119 01043c90 (LHCombined Release)
void AddLiquidParticle(LHPoint& position, LHPoint& velocity, unsigned long colour, float size, long type);
// BW1W120 00845c50 BW1M119 01017140 (LHCombined Release)
void DrawLiquidParticles();
// BW1W120 00845d00 BW1M119 01009770 (LHCombined Release)
void UpdateLiquidParticles(float time);
// BW1W120 008465a0 BW1M119 01042860 (LHCombined Release)
void DrawASparkle(unsigned long colour, LHPoint& position, float size, long frame);

#endif /* BW1_DECOMP_LIQUID_PARTICLE_INCLUDED_H */
