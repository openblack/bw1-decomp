#ifndef BW1_DECOMP_SIMPLE_SPLINE_INCLUDED_H
#define BW1_DECOMP_SIMPLE_SPLINE_INCLUDED_H

template <class T> class SimpleSpline
{
public:
	// BW1W120 inlined BW1M119 0130d3a0
	SimpleSpline() {}

	// BW1W120 00693c80 BW1M119 013f11a0
	void InitParams(const T& start, const T& end, const T& start_tangent, const T& end_tangent);
	// BW1W120 inlined BW1M119 013f15e0
	T EvalAtT(float t);

	T Coefficients[4];
};

template <class T>
void SimpleSpline<T>::InitParams(const T& start, const T& end, const T& start_tangent, const T& end_tangent)
{
	const float basis[4][4] = {
		{2.0f, -2.0f, 1.0f, 1.0f},   //
		{-3.0f, 3.0f, -2.0f, -1.0f}, //
		{0.0f, 0.0f, 1.0f, 0.0f},    //
		{1.0f, 0.0f, 0.0f, 0.0f},    //
	};
	Coefficients[0] = start * basis[0][0] + end * basis[0][1] + start_tangent * basis[0][2] + end_tangent * basis[0][3];
	Coefficients[1] = start * basis[1][0] + end * basis[1][1] + start_tangent * basis[1][2] + end_tangent * basis[1][3];
	Coefficients[2] = start * basis[2][0] + end * basis[2][1] + start_tangent * basis[2][2] + end_tangent * basis[2][3];
	Coefficients[3] = start * basis[3][0] + end * basis[3][1] + start_tangent * basis[3][2] + end_tangent * basis[3][3];
}

template <class T> inline T SimpleSpline<T>::EvalAtT(float t)
{
	float t2 = t * t;
	return Coefficients[0] * (t2 * t) + Coefficients[1] * t2 + Coefficients[2] * t + Coefficients[3];
}

#endif /* BW1_DECOMP_SIMPLE_SPLINE_INCLUDED_H */
