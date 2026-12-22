#ifndef BW1_DECOMP_KP_SPLINE_INTERPOLATOR_INCLUDED_H
#define BW1_DECOMP_KP_SPLINE_INTERPOLATOR_INCLUDED_H

#include <assert.h> /* For static_assert */

#include "GJBaseUtils.h" /* For GJArray */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For LHPoint */

// A key point of a cubic spline: the parameter, the value and the second derivative computed
// by t_spline.
template <class ValueType> class KPSI_Element
{
public:
	float     T;                /* 0x0 */
	ValueType Value;            /* 0x4 */
	ValueType SecondDerivative; /* 0x8 for float */
};

// BW1W120 005b3760 BW1M119 01342c10
template <class T>
inline void t_spline(GJArray<KPSI_Element<T> >& elements, long count, float first_derivative, float last_derivative)
{
	GJArray<T> u;
	u.SetSize(count - 1);
	if (first_derivative > 0.99e30)
	{
		elements[0].SecondDerivative = 0.0f;
		u[0] = 0.0f;
	}
	else
	{
		elements[0].SecondDerivative = -0.5f;
		float h = elements.Entry(1).T - elements.Entry(0).T;
		T     slope = (elements.Entry(1).Value - elements.Entry(0).Value) * (1.0f / h);
		u.Entry(0) = (slope - first_derivative) * (3.0f / h);
	}
	for (long i = 1; i < count - 1; i++)
	{
		float sig =
			(elements.Entry(i).T - elements.Entry(i - 1).T) / (elements.Entry(i + 1).T - elements.Entry(i - 1).T);
		T p = elements.Entry(i - 1).SecondDerivative * sig + 2.0f;
		elements.Entry(i).SecondDerivative = p * (1.0f / (sig - 1.0f));
		elements[i].SecondDerivative = 1.0f / elements[i].SecondDerivative;
		float hNext = elements.Entry(i + 1).T - elements.Entry(i).T;
		T     slopeNext = (elements.Entry(i + 1).Value - elements.Entry(i).Value) * (1.0f / hNext);
		float hPrevious = elements.Entry(i).T - elements.Entry(i - 1).T;
		T     slopePrevious = (elements.Entry(i).Value - elements.Entry(i - 1).Value) * (1.0f / hPrevious);
		u.Entry(i) = slopeNext - slopePrevious;
		float span = elements.Entry(i + 1).T - elements.Entry(i - 1).T;
		u.Entry(i) = (u.Entry(i) * (6.0f / span) - u.Entry(i - 1) * sig);
		T divisor = p;
		u.Entry(i) *= 1.0f / divisor;
	}
	float qn;
	T     un;
	if (last_derivative > 0.99e30)
	{
		qn = 0.0f;
		un = 0.0f;
	}
	else
	{
		qn = 0.5f;
		float h = elements.Entry(count - 1).T - elements.Entry(count - 2).T;
		T     slope = (elements.Entry(count - 1).Value - elements.Entry(count - 2).Value) * (1.0f / h);
		un = last_derivative;
		un -= slope;
		un *= 3.0f / h;
	}
	elements.Entry(count - 1).SecondDerivative = (elements.Entry(count - 2).SecondDerivative * qn + 1.0f);
	elements[count - 1].SecondDerivative = 1.0f / elements[count - 1].SecondDerivative;
	elements.Entry(count - 1).SecondDerivative =
		elements.Entry(count - 1).SecondDerivative * (un - u.Entry(count - 2) * qn);
	for (long k = count - 2; k >= 0; k--)
	{
		elements.Entry(k).SecondDerivative =
			elements.Entry(k).SecondDerivative * elements.Entry(k + 1).SecondDerivative + u.Entry(k);
	}
}

// BW1W120 00677490 BW1M119 013f1de0
template <>
void t_spline<LHPoint>(GJArray<KPSI_Element<LHPoint> >& elements, long count, float first_derivative,
                       float last_derivative);

// Evaluates the cubic spline through the key points at t. The float instantiation is BW1W120 006a7eb0
// (BW1M119 01343220).
template <class E, class T> inline void t_splint(const GJArray<E>& elements, long count, float t, T* value)
{
	long low = 0;
	long high = count - 1;
	while (high - low > 1)
	{
		long middle = (high + low) / 2;
		if (elements.Entry(middle).T > t)
		{
			high = middle;
		}
		else
		{
			low = middle;
		}
	}
	float h = elements.Entry(high).T - elements.Entry(low).T;
	if (h == 0.0)
	{
		return;
	}
	float a = (elements.Entry(high).T - t) / h;
	float b = (t - elements.Entry(low).T) / h;
	*value = elements.Entry(low).Value * a + elements.Entry(high).Value * b +
	         (elements.Entry(low).SecondDerivative * (a * a * a - a) +
	          elements.Entry(high).SecondDerivative * (b * b * b - b)) *
	             ((h * h) * (1.0f / 6.0f));
}

template <class T> class KPSplineInterpolator
{
public:
	enum BC_TYPE
	{
		BC_TYPE_NATURAL,
		BC_TYPE_CLAMPED,
	};

	// BW1W120 inlined BW1M119 0130d580
	KPSplineInterpolator() : BCType(BC_TYPE_CLAMPED) {}

	// BW1W120 inlined BW1M119 013c1c50
	void SetSize(long size);
	// BW1W120 inlined BW1M119 013c1dc0
	void SetSP(long index, float t, T value);
	// BW1W120 inlined BW1M119 013c1cb0
	void Comp();
	// BW1W120 inlined BW1M119 01342ad0
	void CompV2();

	// BW1W120 inlined BW1M119 013428f0
	void EvalAtT(float t, T* value) const;

	// BW1W120 inlined BW1M119 01342960
	void SetFromArray(const GJArray<float>& array);

	// BW1W120 inlined BW1M119 01442af0
	void CopyToArray(GJArray<float>* array) const;

	GJArray<KPSI_Element<T> > Elements; /* 0x0 */
	BC_TYPE                   BCType;   /* 0x8 */
};

template <class T> inline void KPSplineInterpolator<T>::SetSize(long size)
{
	Elements.SetSize(size);
}

template <class T> inline void KPSplineInterpolator<T>::SetSP(long index, float t, T value)
{
	Elements.Entry(index).T = t;
	Elements.Entry(index).Value = value;
}

template <class T> inline void KPSplineInterpolator<T>::Comp()
{
	CompV2();
}

template <class T> inline void KPSplineInterpolator<T>::CompV2()
{
	float derivative = BCType == BC_TYPE_NATURAL ? 1e30f : 0.0f;
	t_spline(Elements, Elements.Size, derivative, derivative);
}

template <class T> inline void KPSplineInterpolator<T>::EvalAtT(float t, T* value) const
{
	t_splint(Elements, Elements.Size, t, value);
}

template <class T> inline void KPSplineInterpolator<T>::SetFromArray(const GJArray<float>& array)
{
	long size = array.Size / 2 * 2;
	SetSize(size / 2);
	for (long i = 0; i < Elements.Size; i++)
	{
		Elements.Data[i].T = array.Data[i * 2];
		Elements.Data[i].Value = array.Data[i * 2 + 1];
	}
	CompV2();
}

template <class T> inline void KPSplineInterpolator<T>::CopyToArray(GJArray<float>* array) const
{
	array->SetSize(Elements.GetSize() * 2);
	for (long i = 0; i < Elements.GetSize(); i++)
	{
		(*array)[i * 2] = Elements.Entry(i).T;
		(*array)[i * 2 + 1] = Elements.Entry(i).Value;
	}
}

static_assert(sizeof(KPSplineInterpolator<float>) == 0xc, "Data type is of wrong size");

#endif /* BW1_DECOMP_KP_SPLINE_INTERPOLATOR_INCLUDED_H */
