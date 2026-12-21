#ifndef BW1_DECOMP_FUNC_T_INCLUDED_H
#define BW1_DECOMP_FUNC_T_INCLUDED_H

#include <assert.h> /* For static_assert */

class FuncT
{
public:
	// BW1W120 purecall BW1M119 purecall
	virtual void Eval(float value, float* x, float* y) const = 0;
};

#endif /* BW1_DECOMP_FUNC_T_INCLUDED_H */
