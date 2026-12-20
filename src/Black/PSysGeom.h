#ifndef BW1_DECOMP_P_SYS_GEOM_INCLUDED_H
#define BW1_DECOMP_P_SYS_GEOM_INCLUDED_H

#include <assert.h> /* For static_assert */

#include "FuncT.h" /* For struct FuncT */

// Forward Declares

template <class T> class GJVector;
struct UVCoord;

// BW1W120 00685f00 BW1M119 inlined
void ScaleUVs(GJVector<UVCoord>* uvs, float scale_u, float scale_v);

class TestDisk : public FuncT
{
public:
	// Override methods

	// BW1W120 00685860 BW1M119 0140d050
	virtual void Eval(float value, float* x, float* y) const;
};

class TestFunnel : public FuncT
{
public:
	// Override methods

	// BW1W120 006868e0 BW1M119 0140d1c0
	virtual void Eval(float value, float* x, float* y) const;
};

class TestFunnelParab : public FuncT
{
public:
	// Override methods

	// BW1W120 00686910 BW1M119 0140d090
	virtual void Eval(float value, float* x, float* y) const;
};

class TestFunnelSpout : public FuncT
{
public:
	// Override methods

	// BW1W120 00686940 BW1M119 0140d0f0
	virtual void Eval(float value, float* x, float* y) const;
};

#endif /* BW1_DECOMP_P_SYS_GEOM_INCLUDED_H */
