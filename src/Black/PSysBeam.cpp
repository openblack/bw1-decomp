#include "KPSplineInterpolator.h"

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For LHPoint */

inline void SetScalar(LHPoint& point, float scalar)
{
	point.Set(scalar, scalar, scalar);
}

inline void SetReciprocal(LHPoint& result, const LHPoint& value)
{
	result.Set(1.0f / value.x, 1.0f / value.y, 1.0f / value.z);
}

inline LHPoint MultiplyComponents(LHPoint first, LHPoint second)
{
	return LHPoint(first.x * second.x, first.y * second.y, first.z * second.z);
}

template <>
inline void t_spline<LHPoint>(GJArray<KPSI_Element<LHPoint> >& elements, long count, float first_derivative,
                              float last_derivative)
{
	GJArray<LHPoint> u;
	u.SetSize(count - 1);
	if (first_derivative > 0.99e30)
	{
		SetScalar(elements[0].SecondDerivative, 0.0f);
		SetScalar(u[0], 0.0f);
	}
	else
	{
		SetScalar(elements[0].SecondDerivative, -0.5f);
		LHPoint firstDerivative;
		SetScalar(firstDerivative, first_derivative);
		LHPoint difference = elements.Entry(1).Value - elements.Entry(0).Value;
		LHPoint slope = difference * (1.0f / (elements.Entry(1).T - elements.Entry(0).T));
		u.Entry(0) = (slope - firstDerivative) * (3.0f / (elements.Entry(1).T - elements.Entry(0).T));
	}
	for (long i = 1; i < count - 1; i++)
	{
		float sig =
			(elements.Entry(i).T - elements.Entry(i - 1).T) / (elements.Entry(i + 1).T - elements.Entry(i - 1).T);
		LHPoint p;
		SetScalar(p, 2.0f);
		p += elements.Entry(i - 1).SecondDerivative * sig;
		elements.Entry(i).SecondDerivative = p * (1.0f / (sig - 1.0f));
		SetReciprocal(elements[i].SecondDerivative, elements[i].SecondDerivative);
		LHPoint slopePrevious = (elements.Entry(i).Value - elements.Entry(i - 1).Value) *
		                        (1.0f / (elements.Entry(i).T - elements.Entry(i - 1).T));
		LHPoint slopeNext = (elements.Entry(i + 1).Value - elements.Entry(i).Value) *
		                    (1.0f / (elements.Entry(i + 1).T - elements.Entry(i).T));
		u.Entry(i) = slopeNext - slopePrevious;
		LHPoint divisor = p;
		SetReciprocal(divisor, divisor);
		u.Entry(i) = u.Entry(i) * (6.0f / (elements.Entry(i + 1).T - elements.Entry(i - 1).T)) - u.Entry(i - 1) * sig;
		u.Entry(i) = MultiplyComponents(u.Entry(i), divisor);
	}
	float   qn;
	LHPoint un;
	if (last_derivative > 0.99e30)
	{
		qn = 0.0f;
		SetScalar(un, 0.0f);
	}
	else
	{
		qn = 0.5f;
		LHPoint slope;
		slope = (elements.Entry(count - 1).Value - elements.Entry(count - 2).Value) *
		        (1.0f / (elements.Entry(count - 1).T - elements.Entry(count - 2).T));
		LHPoint lastDerivative;
		SetScalar(lastDerivative, last_derivative);
		LHPoint difference;
		difference = lastDerivative - slope;
		un = difference * (3.0f / (elements.Entry(count - 1).T - elements.Entry(count - 2).T));
	}
	elements.Entry(count - 1).SecondDerivative =
		elements.Entry(count - 2).SecondDerivative * qn + LHPoint(1.0f, 1.0f, 1.0f);
	SetReciprocal(elements[count - 1].SecondDerivative, elements[count - 1].SecondDerivative);
	elements.Entry(count - 1).SecondDerivative =
		MultiplyComponents(elements.Entry(count - 1).SecondDerivative, un - u.Entry(count - 2) * qn);
	for (long k = count - 2; k >= 0; k--)
	{
		elements.Entry(k).SecondDerivative =
			MultiplyComponents(elements.Entry(k).SecondDerivative, elements.Entry(k + 1).SecondDerivative) + u.Entry(k);
	}
}

template void t_spline<LHPoint>(GJArray<KPSI_Element<LHPoint> >& elements, long count, float first_derivative,
                                float last_derivative);
