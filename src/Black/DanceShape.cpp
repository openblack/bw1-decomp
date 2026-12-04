#include "DanceShape.h"

#include <math.h>  /* For atan2, cos, sin, sqrt */
#include <stdio.h> /* For sprintf */

#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For TWO_PI */
#include <LHALL/Released/Headers/LHReleasedOSFile.h> /* For class LHReleasedOSFile */

#include "Data.h" /* For class GData */
#include "Game.h" /* For class GGame */
#include "Rand.h" /* For class GRand */

// BW1W120 0050faf0 BW1M119 null
void MakeShapeFlower(unsigned long shape);
// BW1W120 0050fc20 BW1M119 null
void MakeShapeDiamond(unsigned long shape);
// BW1W120 0050fe00 BW1M119 null
void MakeShapeDiagonalUp(unsigned long shape);
// BW1W120 0050fe30 BW1M119 null
void MakeShapeDiagonalDown(unsigned long shape);

const DanceShapeInfo DanceShapeInfos[DANCE_SHAPE_LAST] = {
	{"Circle", MakeShape::MakeShapeCircle, "NoFile"},
	{"Wavey Circle", MakeShape::MakeShapeWaveyCircle, "NoFile"},
	{"Spiral", MakeShape::MakeShapeSpiral, "NoFile"},
	{"Loop", MakeShape::MakeShapeLoop, "NoFile"},
	{"Square", MakeShape::MakeShapeSquare, "NoFile"},
	{"Line (V)", MakeShape::MakeShapeLineVertical, "NoFile"},
	{"Line (H)", MakeShape::MakeShapeLineHorizontal, "NoFile"},
	{"Point", MakeShape::MakeShapePoint, "NoFile"},
	{"Triangle", MakeShape::MakeShapeTriangle, "NoFile"},
	{"Heart", MakeShape::MakeShapeHeart, "NoFile"},
	{"Octagon", MakeShape::MakeShapeOctagon, "NoFile"},
	{"Non-centred Line", MakeShape::MakeShapeNonCentredHorizontalLine, "NoFile"},
	{"RandomScatter", MakeShape::MakeShapeRandomScatter, "NoFile"},
	{"Star", MakeShape::LoadShape, "Star"},
	{"Man", MakeShape::LoadShape, "Man"},
	{"Cock", MakeShape::LoadShape, "Cock"},
	{"Fish", MakeShape::LoadShape, "Fish"},
	{"Lightning", MakeShape::LoadShape, "Lightning"},
	{"Figure Eight", MakeShape::LoadShape, "FigureEight"},
	{"Arc", MakeShape::LoadShape, "Arc"},
	{"A (letter)", MakeShape::LoadShape, "LetterA"},
	{"B (letter)", MakeShape::LoadShape, "LetterB"},
	{"C (letter)", MakeShape::LoadShape, "LetterC"},
	{"D (letter)", MakeShape::LoadShape, "LetterD"},
	{"E (letter)", MakeShape::LoadShape, "LetterE"},
	{"F (letter)", MakeShape::LoadShape, "LetterF"},
	{"G (letter)", MakeShape::LoadShape, "LetterG"},
	{"H (letter)", MakeShape::LoadShape, "LetterH"},
	{"I (letter)", MakeShape::LoadShape, "LetterI"},
	{"J (letter)", MakeShape::LoadShape, "LetterJ"},
	{"K (letter)", MakeShape::LoadShape, "LetterK"},
	{"L (letter)", MakeShape::LoadShape, "LetterL"},
	{"M (letter)", MakeShape::LoadShape, "LetterM"},
	{"N (letter)", MakeShape::LoadShape, "LetterN"},
	{"O (letter)", MakeShape::LoadShape, "LetterO"},
	{"P (letter)", MakeShape::LoadShape, "LetterP"},
	{"Q (letter)", MakeShape::LoadShape, "LetterQ"},
	{"R (letter)", MakeShape::LoadShape, "LetterR"},
	{"S (letter)", MakeShape::LoadShape, "LetterS"},
	{"T (letter)", MakeShape::LoadShape, "LetterT"},
	{"U (letter)", MakeShape::LoadShape, "LetterU"},
	{"V (letter)", MakeShape::LoadShape, "LetterV"},
	{"W (letter)", MakeShape::LoadShape, "LetterW"},
	{"X (letter)", MakeShape::LoadShape, "LetterX"},
	{"Y (letter)", MakeShape::LoadShape, "LetterY"},
	{"Z (letter)", MakeShape::LoadShape, "LetterZ"},
};

void GData::InitialiseShapes()
{
	for (uint32_t i = 0; i < DANCE_SHAPE_LAST; i++)
	{
		if (DanceShapeInfos[i].Make == MakeShape::LoadShape)
		{
			LoadShape(DanceShapeInfos[i].FileName, i);
		}
		else
		{
			DanceShapeInfos[i].Make(i);
		}
	}
}

void MakeShape::MakeShapeCircle(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		double angle = i * 2 * DANCE_SHAPE_PI / DANCE_SHAPE_NUM_POINTS;
		DanceShapePoints[shape][i].x = (int32_t)(cos(angle) * DANCE_SHAPE_EXTENT);
		DanceShapePoints[shape][i].z = (int32_t)(sin(angle) * DANCE_SHAPE_EXTENT);
	}
}

void MakeShape::MakeShapeWaveyCircle(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		double angle = i * 2 * DANCE_SHAPE_PI / DANCE_SHAPE_NUM_POINTS;
		double radius = DANCE_SHAPE_EXTENT + sin(angle * DANCE_SHAPE_WAVEY_FREQUENCY) * DANCE_SHAPE_WAVEY_AMPLITUDE;
		DanceShapePoints[shape][i].x = (int32_t)(cos(angle) * radius);
		DanceShapePoints[shape][i].z = (int32_t)(sin(angle) * radius);
	}
}

void MakeShape::MakeShapeSpiral(unsigned long shape)
{
	uint32_t i = 0;
	for (double angle = 0; angle < DANCE_SHAPE_SPIRAL_HALF_TURNS * DANCE_SHAPE_PI;
	     angle += DANCE_SHAPE_SPIRAL_HALF_TURNS * DANCE_SHAPE_PI / DANCE_SHAPE_NUM_POINTS)
	{
		DanceShapePoints[shape][i].x = (int32_t)(cos(angle) * angle * DANCE_SHAPE_SPIRAL_SPACING);
		DanceShapePoints[shape][i].z = (int32_t)(sin(angle) * angle * DANCE_SHAPE_SPIRAL_SPACING);
		i++;
		if (i >= DANCE_SHAPE_NUM_POINTS)
		{
			break;
		}
	}
}

void MakeShapeFlower(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		double angle = i * 2 * DANCE_SHAPE_PI / DANCE_SHAPE_NUM_POINTS;
		double radius = DANCE_SHAPE_EXTENT + sin(angle * DANCE_SHAPE_FLOWER_PETALS) * DANCE_SHAPE_FLOWER_AMPLITUDE;
		DanceShapePoints[shape][i].x = (int32_t)(cos(angle) * radius);
		DanceShapePoints[shape][i].z = (int32_t)(sin(angle) * radius);
	}
}

void MakeShape::MakeShapeSquare(unsigned long shape)
{
	uint32_t point = 0;
	uint32_t i;
	for (i = 0; i < DANCE_SHAPE_POINTS_PER_SIDE; i++)
	{
		DanceShapePoints[shape][point].x = -DANCE_SHAPE_EXTENT;
		DanceShapePoints[shape][point].z = (i - DANCE_SHAPE_POINTS_PER_SIDE / 2) * DANCE_SHAPE_SQUARE_STEP;
		point++;
	}
	for (i = 0; i < DANCE_SHAPE_POINTS_PER_SIDE; i++)
	{
		DanceShapePoints[shape][point].x = (i - DANCE_SHAPE_POINTS_PER_SIDE / 2) * DANCE_SHAPE_SQUARE_STEP;
		DanceShapePoints[shape][point].z = DANCE_SHAPE_EXTENT;
		point++;
	}
	for (i = DANCE_SHAPE_POINTS_PER_SIDE; i > 0; i--)
	{
		DanceShapePoints[shape][point].x = DANCE_SHAPE_EXTENT;
		DanceShapePoints[shape][point].z = (i - DANCE_SHAPE_POINTS_PER_SIDE / 2) * DANCE_SHAPE_SQUARE_STEP;
		point++;
	}
	for (i = DANCE_SHAPE_POINTS_PER_SIDE; i > 0; i--)
	{
		DanceShapePoints[shape][point].x = (i - DANCE_SHAPE_POINTS_PER_SIDE / 2) * DANCE_SHAPE_SQUARE_STEP;
		DanceShapePoints[shape][point].z = -DANCE_SHAPE_EXTENT;
		point++;
	}
}

void MakeShapeDiamond(unsigned long shape)
{
	uint32_t point = 0;
	uint32_t i;
	for (i = 0; i < DANCE_SHAPE_POINTS_PER_SIDE; i++)
	{
		DanceShapePoints[shape][point].x = -(int32_t)(i * DANCE_SHAPE_DIAGONAL_STEP);
		DanceShapePoints[shape][point].z = i * DANCE_SHAPE_DIAGONAL_STEP - DANCE_SHAPE_EXTENT;
		point++;
	}
	for (i = 0; i < DANCE_SHAPE_POINTS_PER_SIDE; i++)
	{
		DanceShapePoints[shape][point].x = i * DANCE_SHAPE_DIAGONAL_STEP - DANCE_SHAPE_EXTENT;
		DanceShapePoints[shape][point].z = i * DANCE_SHAPE_DIAGONAL_STEP;
		point++;
	}
	for (i = 0; i < DANCE_SHAPE_POINTS_PER_SIDE; i++)
	{
		DanceShapePoints[shape][point].x = i * DANCE_SHAPE_DIAGONAL_STEP;
		DanceShapePoints[shape][point].z = DANCE_SHAPE_EXTENT - i * DANCE_SHAPE_DIAGONAL_STEP;
		point++;
	}
	for (i = DANCE_SHAPE_POINTS_PER_SIDE - 1; i >= 0; i--)
	{
		DanceShapePoints[shape][point].x = i * DANCE_SHAPE_DIAGONAL_STEP;
		DanceShapePoints[shape][point].z = i * DANCE_SHAPE_DIAGONAL_STEP - DANCE_SHAPE_EXTENT;
		point++;
	}
}

void MakeShape::MakeShapeLineVertical(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		DanceShapePoints[shape][i].x = 0;
		DanceShapePoints[shape][i].z = i * (2 * DANCE_SHAPE_RADIUS) / DANCE_SHAPE_NUM_POINTS - DANCE_SHAPE_RADIUS;
	}
}

void MakeShape::MakeShapeLineHorizontal(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		DanceShapePoints[shape][i].x = i * (2 * DANCE_SHAPE_RADIUS) / DANCE_SHAPE_NUM_POINTS - DANCE_SHAPE_RADIUS;
		DanceShapePoints[shape][i].z = 0;
	}
}

void MakeShape::MakeShapeNonCentredHorizontalLine(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		DanceShapePoints[shape][i].x = i * DANCE_SHAPE_LINE_LENGTH / DANCE_SHAPE_NUM_POINTS + DANCE_SHAPE_LINE_START;
		DanceShapePoints[shape][i].z = 0;
	}
}

void MakeShape::MakeShapeRandomScatter(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		float distance = (GAME_FLOAT_RAND(280, DANCE_SHAPE_RADIUS));
		float angle = (GAME_FLOAT_RAND(281, TWO_PI));
		DanceShapePoints[shape][i].x = (int32_t)(cos(angle) * distance);
		DanceShapePoints[shape][i].z = (int32_t)(sin(angle) * distance);
	}
}

void MakeShapeDiagonalUp(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		DanceShapePoints[shape][i].x = (i - DANCE_SHAPE_NUM_POINTS / 2) * DANCE_SHAPE_DIAGONAL_STEP;
		DanceShapePoints[shape][i].z = (i - DANCE_SHAPE_NUM_POINTS / 2) * DANCE_SHAPE_DIAGONAL_STEP;
	}
}

void MakeShapeDiagonalDown(unsigned long shape)
{
	uint32_t j = DANCE_SHAPE_NUM_POINTS;
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		DanceShapePoints[shape][i].x = (j - DANCE_SHAPE_NUM_POINTS / 2) * DANCE_SHAPE_DIAGONAL_STEP;
		DanceShapePoints[shape][i].z = (i - DANCE_SHAPE_NUM_POINTS / 2) * DANCE_SHAPE_DIAGONAL_STEP;
		j--;
	}
}

void MakeShape::MakeShapeLoop(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS / 2; i++)
	{
		double angle = i * 2 * DANCE_SHAPE_PI / (DANCE_SHAPE_NUM_POINTS / 2);
		DanceShapePoints[shape][i].x = (int32_t)(sin(angle) * DANCE_SHAPE_EXTENT);
		DanceShapePoints[shape][i].z = ((int32_t)(i * DANCE_SHAPE_LOOP_STEP) - DANCE_SHAPE_LOOP_OFFSET) / 2;
	}
	for (uint32_t j = DANCE_SHAPE_NUM_POINTS / 2; j < DANCE_SHAPE_NUM_POINTS; j++)
	{
		double angle = (j - DANCE_SHAPE_NUM_POINTS / 2) * 2 * DANCE_SHAPE_PI / (DANCE_SHAPE_NUM_POINTS / 2);
		DanceShapePoints[shape][j].x = (int32_t)(sin(angle) * -DANCE_SHAPE_EXTENT);
		DanceShapePoints[shape][j].z =
			((int32_t)((j - DANCE_SHAPE_NUM_POINTS / 2) * DANCE_SHAPE_LOOP_STEP) - DANCE_SHAPE_LOOP_OFFSET) / 2;
	}
}

void MakeShape::MakeShapePoint(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS; i++)
	{
		DanceShapePoints[shape][i].x = 0;
		DanceShapePoints[shape][i].z = 0;
	}
}

void MakeShape::MakeShapeTriangle(unsigned long shape)
{
	double cosine = cos(DANCE_SHAPE_PI / 6);
	JustXZ a;
	a.x = -DANCE_SHAPE_EXTENT;
	a.z = 0;
	JustXZ c;
	c.x = (int32_t)(sin(DANCE_SHAPE_PI / 6) * DANCE_SHAPE_EXTENT);
	c.z = (int32_t)(cosine * -DANCE_SHAPE_EXTENT);
	JustXZ b;
	b.x = c.x;
	b.z = (int32_t)(cosine * DANCE_SHAPE_EXTENT);
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS / 3; i++)
	{
		JustXZ point = GGame::g_game->data.CalculatePointOnLine(a, b, i, DANCE_SHAPE_NUM_POINTS / 3);
		DanceShapePoints[shape][i].x = point.x;
		DanceShapePoints[shape][i].z = point.z;
	}
	for (uint32_t j = DANCE_SHAPE_NUM_POINTS / 3; j < DANCE_SHAPE_NUM_POINTS * 2 / 3; j++)
	{
		JustXZ point =
			GGame::g_game->data.CalculatePointOnLine(b, c, j - DANCE_SHAPE_NUM_POINTS / 3, DANCE_SHAPE_NUM_POINTS / 3);
		DanceShapePoints[shape][j].x = point.x;
		DanceShapePoints[shape][j].z = point.z;
	}
	for (uint32_t k = DANCE_SHAPE_NUM_POINTS * 2 / 3; k < DANCE_SHAPE_NUM_POINTS; k++)
	{
		JustXZ point = GGame::g_game->data.CalculatePointOnLine(c, a, k - DANCE_SHAPE_NUM_POINTS * 2 / 3,
		                                                        DANCE_SHAPE_NUM_POINTS / 3);
		DanceShapePoints[shape][k].x = point.x;
		DanceShapePoints[shape][k].z = point.z;
	}
}

void MakeShape::MakeShapeHeart(unsigned long shape)
{
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_POINTS / 6; i++)
	{
		double angle = i * 2 * DANCE_SHAPE_PI / (DANCE_SHAPE_NUM_POINTS / 3) - DANCE_SHAPE_PI / 2;
		DanceShapePoints[shape][i].x = (int32_t)(cos(angle) * -DANCE_SHAPE_HEART_RADIUS);
		DanceShapePoints[shape][i].z = (int32_t)(sin(angle) * DANCE_SHAPE_HEART_RADIUS - DANCE_SHAPE_HEART_RADIUS);
	}
	uint32_t j;
	for (j = DANCE_SHAPE_NUM_POINTS / 6; j < DANCE_SHAPE_NUM_POINTS / 3; j++)
	{
		double angle =
			(j - DANCE_SHAPE_NUM_POINTS / 6) * 2 * DANCE_SHAPE_PI / (DANCE_SHAPE_NUM_POINTS / 3) - DANCE_SHAPE_PI / 2;
		DanceShapePoints[shape][j].x = (int32_t)(cos(angle) * -DANCE_SHAPE_HEART_RADIUS);
		DanceShapePoints[shape][j].z = (int32_t)((sin(angle) + 1) * DANCE_SHAPE_HEART_RADIUS);
	}
	JustXZ a;
	a.x = 0;
	a.z = -2 * DANCE_SHAPE_HEART_RADIUS;
	JustXZ b;
	b.x = 0;
	b.z = 2 * DANCE_SHAPE_HEART_RADIUS;
	JustXZ c;
	c.x = 4 * DANCE_SHAPE_HEART_RADIUS;
	c.z = 0;
	for (j = DANCE_SHAPE_NUM_POINTS / 3; j < DANCE_SHAPE_NUM_POINTS * 2 / 3; j++)
	{
		JustXZ point =
			GGame::g_game->data.CalculatePointOnLine(b, c, j - DANCE_SHAPE_NUM_POINTS / 3, DANCE_SHAPE_NUM_POINTS / 3);
		DanceShapePoints[shape][j].x = point.x;
		DanceShapePoints[shape][j].z = point.z;
	}
	for (j = DANCE_SHAPE_NUM_POINTS * 2 / 3; j < DANCE_SHAPE_NUM_POINTS; j++)
	{
		JustXZ point = GGame::g_game->data.CalculatePointOnLine(c, a, j - DANCE_SHAPE_NUM_POINTS * 2 / 3,
		                                                        DANCE_SHAPE_NUM_POINTS / 3);
		DanceShapePoints[shape][j].x = point.x;
		DanceShapePoints[shape][j].z = point.z;
	}
}

void MakeShape::MakeShapeOctagon(unsigned long shape)
{
	JustXZ vertices[DANCE_SHAPE_NUM_OCTAGON_SIDES];
	for (uint32_t i = 0; i < DANCE_SHAPE_NUM_OCTAGON_SIDES; i++)
	{
		double angle = i * DANCE_SHAPE_DEGREES_PER_STEP * DANCE_SHAPE_PI / DANCE_SHAPE_DEGREES_IN_CIRCLE;
		vertices[i].x = (int32_t)(cos(angle) * DANCE_SHAPE_EXTENT);
		vertices[i].z = (int32_t)(sin(angle) * DANCE_SHAPE_EXTENT);
	}
	for (uint32_t j = 0; j < DANCE_SHAPE_NUM_OCTAGON_SIDES; j++)
	{
		JustXZ from = vertices[j];
		JustXZ to;
		if (j < DANCE_SHAPE_NUM_OCTAGON_SIDES - 1)
		{
			to = vertices[j + 1];
		}
		else
		{
			to = vertices[0];
		}
		for (uint32_t k = j * DANCE_SHAPE_NUM_POINTS / DANCE_SHAPE_NUM_OCTAGON_SIDES;
		     k < (j + 1) * DANCE_SHAPE_NUM_POINTS / DANCE_SHAPE_NUM_OCTAGON_SIDES; k++)
		{
			JustXZ point = GGame::g_game->data.CalculatePointOnLine(
				from, to, k - j * DANCE_SHAPE_NUM_POINTS / DANCE_SHAPE_NUM_OCTAGON_SIDES,
				DANCE_SHAPE_NUM_POINTS / DANCE_SHAPE_NUM_OCTAGON_SIDES);
			DanceShapePoints[shape][k].x = point.x;
			DanceShapePoints[shape][k].z = point.z;
		}
	}
}

void MakeShape::LoadShape(unsigned long shape) {}

void GData::LoadShape(const char* name, unsigned long shape)
{
	char path[DANCE_SHAPE_PATH_LENGTH];
	sprintf(path, ".\\data\\%s.dan", name);
	LHReleasedOSFile file;
	file.Open(path, LH_FILE_READ_ONLY);
	uint32_t numPoints;
	file.Read(&numPoints, sizeof(numPoints), NULL);
	for (uint32_t i = 0; i < numPoints; i++)
	{
		file.Read(&DanceShapePoints[shape][i].x, sizeof(DanceShapePoints[shape][i].x), NULL);
		file.Read(&DanceShapePoints[shape][i].z, sizeof(DanceShapePoints[shape][i].z), NULL);
	}
	file.Close();
}

JustXZ GData::CalculatePointOnLine(JustXZ& from, JustXZ& to, int step, int num_steps)
{
	double directionX = to.x - from.x;
	double directionZ = to.z - from.z;
	float  angle = atan2(directionX, directionZ);
	double dx = from.x - to.x;
	double dz = from.z - to.z;
	double distance = sqrt(dz * dz + dx * dx);
	JustXZ point;
	point.x = (int32_t)(sin(angle) * distance * step / num_steps + from.x);
	point.z = (int32_t)(cos(angle) * distance * step / num_steps + from.z);
	return point;
}
