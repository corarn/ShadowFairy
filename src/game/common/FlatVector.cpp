#include "FlatVector.h"

Vector3 ComputeFlatVector(Vector3 from, Vector3 to)
{
	Vector3 flatVector = to - from;  // 行き先 − 出発点
	flatVector.y = 0.0f;
	return flatVector;
}
