#ifndef BW1_DECOMP_DATA_INCLUDED_H
#define BW1_DECOMP_DATA_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include "Base.h" /* For struct Base */

#define GDATA_FLOAT_RAND_RANGE 0xffff

// Forward Declares

class JustXZ;

class GData : public Base
{
public:
	unsigned long RandSeed;
	unsigned long LocalRandSeed;
	uint32_t      GameTurn;
	uint32_t      RealGameTurn;
#if defined(VERSION_BW1W130)
	uint32_t GlovePlayedTurns;
	uint32_t PlayedTurns;
#endif
	uint32_t NumCreatedObjects;
	uint32_t FrameCount;
	float    InteractDesire;
	uint32_t WorldPopulation;

	// Constructors

	// BW1W120 00510500 BW1M119 010c3f70
	GData();

	// Non-virtual methods

	// BW1W120 00510650 BW1M119 0102d930
	uint32_t Rand(uint32_t max, const char* src_file, uint32_t src_line);
	// BW1W120 005106b0 BW1M119 null
	float FloatRand(float scale, const char* src_file, uint32_t src_line);
	// BW1W120 00510750 BW1M119 010c3dd0
	void Reset();
	// BW1W120 inlined BW1M119 010564c0
	uint32_t GetGameTurn() const { return GameTurn; }
	// Inliner IL size: 45
	// BW1W120 inlined BW1M119 010083b0
	uint32_t LocalRand(long max);
	// BW1W120 0050f960 BW1M119 012b4010
	void InitialiseShapes();
	// BW1W120 00510340 BW1M119 012b29e0
	void LoadShape(const char* name, unsigned long shape);
	// BW1W120 00510400 BW1M119 012b2750
	JustXZ CalculatePointOnLine(JustXZ& from, JustXZ& to, int step, int num_steps);
};

#endif /* BW1_DECOMP_DATA_INCLUDED_H */
