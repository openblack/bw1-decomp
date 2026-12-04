#include "LH3DWay.h"

#include "LH3DLine.h" /* For LH3DLine */
#include "LH3DMath.h" /* For LH3DMath, InverseSquareRoot */
#include "LH3DMem.h"  /* For LH3DMem */

// Default distance of a segment's control points from its ends, as a fraction of its length.
#define LH3D_WAY_DEFAULT_TENSION 0.26f
#define LH3D_WAY_DEFAULT_LENGTH  1.0f
#define LH3D_WAY_MIN_LENGTH      0.1f
#define LH3D_WAY_DEFAULT_SPEED   10.0f
// Times are kept in milliseconds.
#define LH3D_WAY_TIME_SCALE    1000.0f
#define LH3D_WAY_DRAW_STEPS    15
#define LH3D_WAY_DISTURB_STEPS 100
#define LH3D_WAY_DISTURB_SCALE 50.0f

struct BezierLine
{
	LHPoint P0;
	LHPoint P1;
	LHPoint P2;
	LHPoint P3;

	// BW1W120 00843750 BW1M119 inlined (LHCombined Release)
	BezierLine(LHPoint p0, LHPoint p1, LHPoint p2, LHPoint p3)
	{
		P0 = p0;
		P1 = p1;
		P2 = p2;
		P3 = p3;
	}

	// BW1W120 inlined BW1M119 010d37a0 (LHCombined Release)
	void GetPoint(LHPoint* point, float t)
	{
		float u2 = (1.0f - t) * (1.0f - t);
		float t2 = t * t;
		float b0 = (1.0f - t) * u2;
		float b1 = 3.0f * u2 * t;
		float b2 = 3.0f * (1.0f - t) * t2;
		float b3 = t2 * t;
		float x = P0.x * b0 + P1.x * b1 + P2.x * b2 + P3.x * b3;
		float y = P0.y * b0 + P1.y * b1 + P2.y * b2 + P3.y * b3;
		float z = P0.z * b0 + P1.z * b1 + P2.z * b2 + P3.z * b3;
		point->x = x;
		point->y = y;
		point->z = z;
	}
};

LH3DColor LH3DWay::g_color(LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_CHANNEL_MAX, LH3D_COLOR_CHANNEL_MAX);
LHPoint*  LH3DWay::g_normal;

LH3DWay* LH3DWay::Create(long num_points)
{
	long     pointsSize = num_points * sizeof(LHPoint);
	long     extraSize = num_points * 2 * sizeof(LHPoint);
	long     timesSize = num_points * sizeof(float);
	long     size = sizeof(LH3DWay) + pointsSize + extraSize + timesSize + num_points * sizeof(float);
	LH3DWay* way = (LH3DWay*)LH3DMem::AllocClear(size);
	way->Size = size;
	way->NumPoints = num_points;
	way->Tension = LH3D_WAY_DEFAULT_TENSION;
	way->Length = LH3D_WAY_DEFAULT_LENGTH;
	way->Points = (LHPoint*)((uint8_t*)way + sizeof(LH3DWay));
	way->ListExtra = (LHPoint*)((uint8_t*)way->Points + pointsSize);
	way->Times = (float*)((uint8_t*)way->ListExtra + extraSize);
	way->Speeds = (float*)((uint8_t*)way->Times + timesSize);
	for (long i = 0; i < num_points; i++)
	{
		way->Speeds[i] = LH3D_WAY_DEFAULT_SPEED;
	}
	return way;
}

void LH3DWay::Release()
{
	Points = NULL;
	ListExtra = NULL;
	Times = NULL;
	Speeds = NULL;
	LH3DMem::Free(this);
}

void LH3DWay::SetPointIndexed(long index, LHPoint* point)
{
	if (index < 0 || index >= NumPoints)
	{
		index = 0;
	}
	Points[index] = *point;
}

void LH3DWay::ComputeTangant(long index, LHPoint* tangent)
{
	if (index < 0 || index >= NumPoints)
	{
		index = 0;
	}
	tangent->Set(Points[index + 1]);
	*tangent -= Points[index];
	tangent->SetLength(GetLenghtSegment(index));
}

void LH3DWay::FinishSetup()
{
	CreateNormal();

	LHPoint tangent;
	ComputeTangant(0, &tangent);
	tangent *= InverseSquareRoot(tangent.GetNormeSq());
	LHPoint next;
	ComputeTangant(NumPoints - 2, &next);
	next *= InverseSquareRoot(next.GetNormeSq());
	SetNormal(0, &tangent);
	SetNormal(NumPoints - 1, &next);

	for (long i = 0; i < NumPoints - 2; i++)
	{
		ComputeTangant(i, &tangent);
		ComputeTangant(i + 1, &next);
		tangent += next;
		tangent *= InverseSquareRoot(tangent.GetNormeSq());
		SetNormal(i + 1, &tangent);
	}

	for (long j = 0; j < NumPoints - 1; j++)
	{
		LHPoint* extra = &ListExtra[j * 2];
		float    length = GetLenghtSegment(j);
		LHPoint  normal = g_normal[j];
		extra[0] = Points[j];
		normal *= length * Tension;
		extra[0] += normal;
		normal.Set(g_normal[j + 1]);
		extra[1].Set(Points[j + 1]);
		normal *= length * Tension;
		extra[1] -= normal;
	}

	Times[0] = 0.0f;
	Length = 0.0f;
	for (long k = 0; k < NumPoints - 1; k++)
	{
		Times[k + 1] = Times[k] + GetLenghtSegment(k) * 2.0f * LH3D_WAY_TIME_SCALE / (Speeds[k] + Speeds[k + 1]);
		Length += GetLenghtSegment(k);
	}
	NumFrames = (long)Times[NumPoints - 1];

	RealseNormal();
}

float LH3DWay::GetMassSegment(long segment)
{
	LHPoint* end = &Points[segment + 1];
	LHPoint* start = &Points[segment];
	return LH3DMath::GetDistance(end, start);
}

float LH3DWay::GetLenghtSegment(long segment)
{
	LHPoint* end = &Points[segment + 1];
	LHPoint* start = &Points[segment];
	return LH3DMath::GetDistance(end, start);
}

void LH3DWay::SetNormal(long index, LHPoint* normal)
{
	g_normal[index].Set(normal);
}

void LH3DWay::CreateNormal()
{
	if (g_normal != NULL)
	{
		LH3DMem::Free(g_normal);
	}
	g_normal = (LHPoint*)LH3DMem::AllocClear(NumPoints * sizeof(LHPoint));
}

void LH3DWay::RealseNormal()
{
	if (g_normal != NULL)
	{
		LH3DMem::Free(g_normal);
		g_normal = NULL;
	}
}

void LH3DWay::Draw()
{
	for (long i = 0; i < NumPoints - 1; i++)
	{
		BezierLine line(Points[i], GetListExtra(i)[0], GetListExtra(i)[1], Points[i + 1]);
		LH3DColor  color = g_color;
		long       steps = LH3D_WAY_DRAW_STEPS;
		for (long j = 0; j < LH3D_WAY_DRAW_STEPS; j++)
		{
			float   t = j * (1.0f / LH3D_WAY_DRAW_STEPS);
			LHPoint from;
			LHPoint to;
			line.GetPoint(&from, t);
			line.GetPoint(&to, t + 1.0f / steps);
			LH3DLine::AddLine(from, to, &color, NULL);
		}
	}
}

void LH3DWay::GetPosAtTime(long time, LHPoint* point)
{
	if (time >= NumFrames)
	{
		*point = Points[NumPoints - 1];
		return;
	}
	if (time <= 0)
	{
		*point = Points[0];
		return;
	}

	long segment = 0;
	while (Times[segment + 1] < time)
	{
		segment++;
	}

	float length = GetLenghtSegment(segment);
	float speed = Speeds[segment];
	float duration = (Times[segment + 1] - Times[segment]) / LH3D_WAY_TIME_SCALE;
	float elapsed = (time - Times[segment]) / LH3D_WAY_TIME_SCALE;
	float acceleration = (2.0f * (length - speed * duration)) / (duration * duration);
	float t = (0.5f * acceleration * elapsed * elapsed + speed * elapsed) / length;

	BezierLine line(Points[segment], GetListExtra(segment)[0], GetListExtra(segment)[1], Points[segment + 1]);
	line.GetPoint(point, t);
}

void LH3DWay::GetPosAtSegment(long segment, float t, LHPoint* point)
{
	BezierLine line(Points[segment], GetListExtra(segment)[0], GetListExtra(segment)[1], Points[segment + 1]);
	line.GetPoint(point, t);
}

void LH3DWay::DrawDisturb(long segment)
{
	float      total = 0.0f;
	BezierLine line(Points[segment], GetListExtra(segment)[0], GetListExtra(segment)[1], Points[segment + 1]);
	LHPoint    previous = Points[segment];
	LHPoint    point;
	for (long i = 0; i < LH3D_WAY_DISTURB_STEPS; i++)
	{
		line.GetPoint(&point, i / (float)LH3D_WAY_DISTURB_STEPS);
		total += LH3DMath::GetDistance(&point, &previous);
		previous = point;
	}

	previous = Points[segment];
	float   distance = 0.0f;
	LHPoint last(0.0f, 0.0f, 0.0f);
	for (long j = 0; j < LH3D_WAY_DISTURB_STEPS; j++)
	{
		float t = j / (float)LH3D_WAY_DISTURB_STEPS;
		line.GetPoint(&point, t);
		distance += LH3DMath::GetDistance(&point, &previous);
		previous = point;
		LHPoint graph(t * LH3D_WAY_DISTURB_SCALE, (distance / total) * LH3D_WAY_DISTURB_SCALE, 0.0f);
		LH3DLine::AddLine(last, graph, NULL, NULL);
		last = graph;
	}
}

LH3DWay::Running::Running(LH3DWay* way)
{
	Segment = 0;
	Fraction = 0.0f;
	this->way = way;
	ComputeTransform();
}

void LH3DWay::Running::ComputeTransform()
{
	BezierLine line(way->Points[Segment], way->GetListExtra(Segment)[0], way->GetListExtra(Segment)[1],
	                way->Points[Segment + 1]);

	float   total = 0.0f;
	LHPoint previous = way->Points[Segment];
	LHPoint point;
	for (long i = 0; i < LH3D_WAY_TRANSFORM_SIZE; i++)
	{
		line.GetPoint(&point, i * (1.0f / (LH3D_WAY_TRANSFORM_SIZE - 1)));
		total += LH3DMath::GetDistance(&point, &previous);
		previous = point;
	}

	Transform[0] = 0.0f;
	Transform[LH3D_WAY_TRANSFORM_SIZE - 1] = 1.0f;
	previous = way->Points[Segment];
	float distance = 0.0f;
	for (long j = 0; j < LH3D_WAY_TRANSFORM_SIZE - 1; j++)
	{
		line.GetPoint(&point, j * (1.0f / (LH3D_WAY_TRANSFORM_SIZE - 1)));
		distance += LH3DMath::GetDistance(&point, &previous);
		previous = point;
		if (j != 0)
		{
			Transform[j] = ((LH3D_WAY_TRANSFORM_SIZE - 1) * distance) / total;
		}
	}
}

LHPoint* LH3DWay::GetListExtra(long segment)
{
	return &ListExtra[segment * 2];
}

void LH3DWay::Running::GetPosAtTime(long time, LHPoint* point)
{
	long segment = 0;
	while (way->Times[segment + 1] < time)
	{
		segment++;
	}
	if (segment != Segment)
	{
		Segment = segment;
		ComputeTransform();
	}

	if (time >= way->NumFrames)
	{
		*point = way->Points[way->NumPoints - 1];
		return;
	}
	if (time <= 0)
	{
		*point = way->Points[0];
		Fraction = 0.0f;
		return;
	}

	float length = way->GetLenghtSegment(Segment);
	float speed = way->Speeds[Segment];
	float duration = (way->Times[Segment + 1] - way->Times[Segment]) / LH3D_WAY_TIME_SCALE;
	float elapsed = (time - way->Times[Segment]) / LH3D_WAY_TIME_SCALE;
	float acceleration = (2.0f * (length - speed * duration)) / (duration * duration);
	float t = (0.5f * acceleration * elapsed * elapsed + speed * elapsed) / length;

	long  index = (long)(t * (LH3D_WAY_TRANSFORM_SIZE - 1));
	float fraction = Transform[index];
	float next = Transform[index + 1];
	if (t < Transform[index])
	{
		while (t < Transform[index - 1])
		{
			index--;
		}
	}
	else if (t > Transform[index])
	{
		while (t > Transform[index + 1])
		{
			index++;
		}
	}
	else
	{
		goto found;
	}
	{
		float weight = (next - t) / (next - fraction);
		fraction = fraction * weight + next * (1.0f - weight);
	}
found:

	BezierLine line(way->Points[Segment], way->GetListExtra(Segment)[0], way->GetListExtra(Segment)[1],
	                way->Points[Segment + 1]);
	line.GetPoint(point, fraction);
	Fraction = fraction;
}

void LH3DWay::AdjustPtr()
{
	Points = (LHPoint*)(this + 1);
	ListExtra = Points + NumPoints;
	Times = (float*)(ListExtra + NumPoints * 2);
	Speeds = Times + NumPoints;

	Length = 0.0f;
	for (long i = 0; i < NumPoints - 1; i++)
	{
		if (Times[i] != Times[i + 1])
		{
			float speed = Speeds[i];
			float start = Times[i] / LH3D_WAY_TIME_SCALE;
			float end = Times[i + 1] / LH3D_WAY_TIME_SCALE;
			float duration = end - start;
			float acceleration = (Speeds[i + 1] - speed) / duration;
			float initial = speed - acceleration * start;
			Length += 0.5f * acceleration * duration + initial * duration;
		}
	}
	if (Length == 0.0f)
	{
		Length = LH3D_WAY_MIN_LENGTH;
	}
}
