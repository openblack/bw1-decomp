#include "KPSplineInterpolator.h"

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For LHPoint */

inline float Reciprocal(float value)
{
	return 1.0f / value;
}

inline void SetScalar(LHPoint& point, float scalar)
{
	point.Set(scalar, scalar, scalar);
}

inline void Invert(LHPoint& point)
{
	point.Set(Reciprocal(point.x), Reciprocal(point.y), Reciprocal(point.z));
}

inline LHPoint MultiplyComponents(LHPoint first, LHPoint second)
{
	return LHPoint(first.x * second.x, first.y * second.y, first.z * second.z);
}

template <>
inline void t_spline<LHPoint>(GJArray<KPSI_Element<LHPoint> >& elements, long count, float first_derivative,
                              float last_derivative)
{
	long             i;
	long             k;
	LHPoint          p;
	float            qn;
	float            sig;
	LHPoint          un;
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
		u.Entry(0) = ((elements.Entry(1).Value - elements.Entry(0).Value) *
		                  (1.0f / (elements.Entry(1).T - elements.Entry(0).T)) -
		              firstDerivative) *
		             (3.0f / (elements.Entry(1).T - elements.Entry(0).T));
	}
	for (i = 1; i < count - 1; i++)
	{
		sig = (elements.Entry(i).T - elements.Entry(i - 1).T) / (elements.Entry(i + 1).T - elements.Entry(i - 1).T);
		SetScalar(p, 2.0f);
		p += elements.Entry(i - 1).SecondDerivative * sig;
		elements.Entry(i).SecondDerivative = p * (1.0f / (sig - 1.0f));
		Invert(elements[i].SecondDerivative);
		u.Entry(i) = (elements.Entry(i + 1).Value - elements.Entry(i).Value) *
		                 (1.0f / (elements.Entry(i + 1).T - elements.Entry(i).T)) -
		             (elements.Entry(i).Value - elements.Entry(i - 1).Value) *
		                 (1.0f / (elements.Entry(i).T - elements.Entry(i - 1).T));
		LHPoint divisor = p;
		Invert(divisor);
		u.Entry(i) = u.Entry(i) * (6.0f / (elements.Entry(i + 1).T - elements.Entry(i - 1).T)) - u.Entry(i - 1) * sig;
		u.Entry(i) = MultiplyComponents(u.Entry(i), divisor);
	}
	if (last_derivative > 0.99e30)
	{
		qn = 0.0f;
		SetScalar(un, 0.0f);
	}
	else
	{
		qn = 0.5f;
		LHPoint lastDerivative;
		SetScalar(lastDerivative, last_derivative);
		un = (lastDerivative - (elements.Entry(count - 1).Value - elements.Entry(count - 2).Value) *
		                           Reciprocal(elements.Entry(count - 1).T - elements.Entry(count - 2).T)) *
		     (3.0f / (elements.Entry(count - 1).T - elements.Entry(count - 2).T));
	}
	LHPoint one;
	SetScalar(one, 1.0f);
	elements.Entry(count - 1).SecondDerivative = elements.Entry(count - 2).SecondDerivative * qn + one;
	Invert(elements[count - 1].SecondDerivative);
	elements.Entry(count - 1).SecondDerivative =
		MultiplyComponents(elements.Entry(count - 1).SecondDerivative, un - u.Entry(count - 2) * qn);
	for (k = count - 2; k >= 0; k--)
	{
		elements.Entry(k).SecondDerivative =
			MultiplyComponents(elements.Entry(k).SecondDerivative, elements.Entry(k + 1).SecondDerivative) + u.Entry(k);
	}
}

template void t_spline<LHPoint>(GJArray<KPSI_Element<LHPoint> >& elements, long count, float first_derivative,
                                float last_derivative);
