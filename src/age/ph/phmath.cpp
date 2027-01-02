// Mathematics for the physics library. The file name and all names here are ours.
#include "ph/phmath.h"
#include "vector/mathutil.h"


// 0x005CE800
Matrix34 MatrixFromRotation(const Vector3 &position, const Vector3 &rotation)
{
	Matrix34 matrix;
	matrix.Identity();
	float angle2 = rotation.Length2();
	if (angle2 > 0.0f) {
		float angle = sqrtf(angle2);
		Vector3 axis(rotation);
		float scale = 1.0f / angle;
		axis.x *= scale;
		axis.y *= scale;
		axis.z *= scale;
		matrix.RotateUnitAxis(axis, angle);
	}
	matrix.d.Set(position);
	return matrix;
}


// 0x005CE950
void FUN_005ce950(const Vector3 &start, const Vector3 &end, Matrix34 &matrix, Vector3 &direction, float *length)
{
	matrix.d.x = (start.x + end.x) * 0.5f;
	matrix.d.y = (start.y + end.y) * 0.5f;
	matrix.d.z = (start.z + end.z) * 0.5f;
	direction.Subtract(end, start);
	*length = direction.Length2();
	if (*length > 0.0f) {
		*length = sqrtf(*length);
		matrix.b.Scale(direction, 1.0f / *length);
		if (fabsf(matrix.b.x) < 0.9f) {
			matrix.a.Set(1.0f - matrix.b.x * matrix.b.x, -(matrix.b.y * matrix.b.x), -(matrix.b.z * matrix.b.x));
			matrix.a.Normalize();
			matrix.c.Cross(matrix.a, matrix.b);
		} else {
			matrix.a.Set(-(matrix.b.x * matrix.b.y), 1.0f - matrix.b.y * matrix.b.y, -(matrix.b.z * matrix.b.y));
			matrix.a.Normalize();
			matrix.c.Cross(matrix.a, matrix.b);
		}
	} else {
		matrix.Identity3x3();
	}
}


// 0x005CEAE0
bool FUN_005ceae0(const Vector3 *vertices)
{
	bool isAcute = true;
	Vector3 side;
	side.Subtract(vertices[1], vertices[0]);
	Vector3 other;
	other.Subtract(vertices[2], vertices[0]);
	if (side.Dot(other) < 0.0f) {
		isAcute = false;
	} else {
		Vector3 back;
		back.Negate(side);
		other.Subtract(vertices[2], vertices[1]);
		if (back.Dot(other) < 0.0f)
			isAcute = false;
	}
	return isAcute;
}

// 0x005CEB90
Unrounded FUN_005ceb90(float x)
{
	if (x > 0.0f)
		return pow(x, 1.0f / 3.0f);
	if (x < 0.0f)
		return -pow(-x, 1.0f / 3.0f);
	return 0.0f;
}

// 0x005CEBE0
Unrounded FUN_005cebe0(float y, float x)
{
	if (x > 0.0f)
		return atan(y / x);
	if (x < 0.0f)
		return (float)(3.14159265f - atan(-(y / x)));
	if (y > 0.0f)
		return 3.14159265f / 2;
	return -3.14159265f / 2;
}

// 0x005CEC40
int FUN_005cec40(float b, float c, float *first, float *second, float tolerance)
{
	tolerance *= c;
	float discriminant = b * b * 0.25f - c;
	if (discriminant > tolerance) {
		float root = sqrtf(discriminant);
		float middle = b * -0.5f;
		if (first)
			*first = middle - root;
		if (second)
			*second = middle + root;
		return 2;
	}
	if (discriminant >= -tolerance) {
		if (first)
			*first = b * -0.5f;
		return 1;
	}
	return 0;
}


// 0x005CECD0
int FUN_005cecd0(float b, float c, float d, float *first, float *second, float *third, float tolerance)
{
	float q = c * (1.0f / 3.0f) - b * b * (1.0f / 9.0f);
	float r = b * c * (1.0f / 6.0f) - d * 0.5f - b * b * b * 0.037037f;
	float r2 = r * r;
	float discriminant = q * q * q + r2;
	float limit = r2 * tolerance;
	if (discriminant > limit) {
		float root = sqrtf(discriminant);
		if (first)
			*first = (float)((float)(FUN_005ceb90(r + root) - b * (1.0f / 3.0f)) + FUN_005ceb90(r - root));
		return 1;
	}
	float shift = b * (-1.0f / 3.0f);
	if (discriminant >= -limit) {
		if (r == 0.0f) {
			if (first)
				*first = shift;
			return 1;
		}
		Unrounded root = FUN_005ceb90(r);
		if (first)
			*first = (float)(root + root) + shift;
		if (second)
			*second = (float)(shift - root);
		return 2;
	}
	if (r == 0.0f) {
		if (first)
			*first = shift;
		float root = Mul(FUN_005ceb90(sqrtf(-discriminant)), 1.7320508f);
		if (second)
			*second = shift - root;
		if (third)
			*third = root + shift;
		return 3;
	}
	float angle = Mul(FUN_005cebe0(sqrtf(-discriminant), r), 1.0f / 3.0f);
	Unrounded sine = sin(angle);
	Unrounded size = FUN_005ceb90(sqrtf(r * r - discriminant));
	float real = Mul(cos(angle), size);
	float imaginary = Mul(size, sine) * 1.7320508f;
	if (first)
		*first = real + real + shift;
	if (second)
		*second = shift - real - imaginary;
	if (third)
		*third = shift - real + imaginary;
	return 3;
}

// 0x005CEF20
void FUN_005cef20(const float *values, int *order, int count)
{
	for (int i = 0; i < count; i++)
		order[i] = -1;
	for (int n = 0; n < count; n++) {
		float max = -FLT_MAX;
		int best = -1;
		for (int i = 0; i < count; i++) {
			bool isUsed = false;
			for (int j = 0; j < n; j++) {
				if (order[j] == i) {
					isUsed = true;
					break;
				}
			}
			if (!isUsed && values[i] > max) {
				best = i;
				max = values[i];
			}
		}
		order[n] = best;
	}
}

// 0x005CEF90
bool FUN_005cef90(float a1, float b1, float c1, float a2, float b2, float c2, float *x, float *y)
{
	float determinant = a1 * b2 - b1 * a2;
	float epsilon = Max(1e-12f, Max(Max(a1, b1, c1), Max(a2, b2, c2)) * 1e-6f);
	if (fabsf(determinant) > epsilon) {
		float scale = 1.0f / determinant;
		*x = (b1 * c2 - c1 * b2) * scale;
		*y = (c1 * a2 - a1 * c2) * scale;
		return true;
	}
	if (fabsf(a1 * c2 - c1 * a2) < epsilon) {
		float sum = a1 + b1;
		if (fabsf(sum) > epsilon) {
			*x = -(c1 / sum);
			*y = *x;
			return true;
		}
		sum = a2 + b2;
		if (fabsf(sum) > epsilon) {
			*x = -(c2 / sum);
			*y = *x;
			return true;
		}
		if (fabsf(a1) > epsilon) {
			*y = -(c1 / a1);
			*x = *y * 2.0f;
			return true;
		}
		if (fabsf(a2) > epsilon) {
			*y = -(c2 / a2);
			*x = *y * 2.0f;
			return true;
		}
	}
	return false;
}

// 0x005CF1A0
bool FUN_005cf1a0(const float *values, float sum, int count, float *factors, const Vector3 *vectors, Vector3 *total)
{
	int order[64];
	FUN_005cef20(values, order, count);
	bool isEven = count % 2 == 0;
	int skipLow = 0;
	int skipHigh = 0;
	bool isZero = sum == 0.0f;
	for (;;) {
		int high, low;
		int index;
		float factor, rest, scale;
		if (!isZero) {
			bool isPositive = sum > 0.0f;
			if (isPositive == isEven) {
				high = order[skipHigh];
				low = order[count - skipLow - 1];
			} else {
				low = order[skipLow];
				high = order[count - skipHigh - 1];
			}
			float first, second;
			if (isPositive) {
				first = 1.0f;
				second = -1.0f;
			} else {
				first = -1.0f;
				second = 1.0f;
			}
			for (int i = 0, j = count - 1; i <= j; i++, j--) {
				index = order[i];
				while ((index == low || index == high) && i <= j)
					index = order[++i];
				if (i <= j)
					factors[index] = first;
				index = order[j];
				while ((index == low || index == high) && i < j)
					index = order[--j];
				if (i < j || (i == j && !isPositive))
					factors[index] = second;
			}
			float product;
			if (isEven) {
				factor = 1.0f;
				product = 0.0f;
				rest = 0.0f;
			} else {
				factor = -1.0f;
				product = -values[low];
				rest = 1.0f;
			}
			product += (values[high] - values[low]) * factor;
			for (int k = 0; k < count; k++) {
				if (k != low && k != high)
					product += factors[k] * values[k];
			}
			scale = sum / product;
		} else {
			high = order[skipHigh];
			if (isEven) {
				int step = 1;
				int i = skipHigh + 1;
				low = order[i];
				float difference = fabsf(values[low] - values[high]);
				while ((difference < 1e-6f || difference < fabsf(values[high]) * 0.01f) && i < count) {
					step++;
					i++;
					if (i < count) {
						low = order[skipHigh + step];
						difference = fabsf(values[low] - values[high]);
					}
				}
				if (skipHigh + step >= count)
					return false;
				for (i = 0; i < count;) {
					index = order[i];
					while ((index == low || index == high) && i < count)
						index = order[++i];
					if (i < count) {
						factors[index] = 1.0f;
						index = order[++i];
					}
					while ((index == low || index == high) && i < count)
						index = order[++i];
					if (i < count) {
						factors[index] = -1.0f;
						i++;
					}
				}
				factor = 0.0f;
				rest = 0.0f;
			} else {
				if (count - skipLow - 1 <= skipHigh)
					return false;
				low = order[count - skipLow - 1];
				for (int i = 0, j = count - 1; i <= j; i++, j--) {
					index = order[i];
					while ((index == low || index == high) && i <= j)
						index = order[++i];
					if (i <= j)
						factors[index] = 1.0f;
					index = order[j];
					while ((index == low || index == high) && i < j)
						index = order[--j];
					if (i < j)
						factors[index] = -1.0f;
				}
				factor = values[low];
				rest = 1.0f;
			}
			float size = 0.0f;
			for (int k = 0; k < count; k++) {
				size += fabsf(values[k]);
				if (k != low && k != high)
					factor -= factors[k] * values[k];
			}
			factor /= values[high] - values[low];
			scale = size * 0.1f / count;
		}
		factors[high] = factor;
		factors[low] = -factor - rest;
		int i;
		for (i = 0; i < count; i++)
			factors[i] *= scale;
		if (!vectors)
			return true;
		total->Zero();
		for (i = 0; i < count; i++)
			total->AddScaled(vectors[i], factors[i]);
		float tolerance = 0.001f;
		if (fabsf(scale) > 1.0f)
			tolerance = fabsf(scale) * 0.001f;
		if (fabsf(total->x) > tolerance || fabsf(total->y) > tolerance || fabsf(total->z) > tolerance)
			return true;
		if (!isZero && isEven) {
			skipHigh++;
			if (skipHigh > count - 1)
				return false;
		} else {
			if (skipLow == skipHigh) {
				skipLow++;
				skipHigh = 0;
			} else if (skipLow == skipHigh + 1) {
				skipLow = 0;
				skipHigh++;
			} else if (skipLow < skipHigh) {
				skipLow++;
			} else {
				skipHigh++;
			}
			if (skipHigh + skipLow >= count)
				return false;
		}
	}
}


// 0x005CF8C0
bool FUN_005cf8c0(const float *xs, float totalX, const float *ys, float totalY, int count, float *forces, float tolerance,
	const float *limits)
{
	if (count == 3) {
		Matrix34 matrix;
		matrix.a.Set(xs[0], ys[0], 1.0f);
		matrix.b.Set(xs[1], ys[1], 1.0f);
		matrix.c.Set(xs[2], ys[2], 1.0f);
		Vector3 total(totalX, totalY, 0.0f);
		Vector3 solution = matrix.SolveSVD(total);
		forces[0] = solution.x;
		forces[1] = solution.y;
		forces[2] = solution.z;
		for (int i = 0; i < 3; i++) {
			if ((forces[i] + tolerance) * limits[i] <= 0.0f)
				return false;
		}
		return true;
	}
	float negativeForce = 0.0f;
	float otherForce = 0.0f;
	float groupForce = 0.0f;
	float negativeX = 0.0f;
	float negativeY = 0.0f;
	int numNegative = 0;
	int i;
	for (i = 0; i < count; i++) {
		if (limits[i] < 0.0f) {
			numNegative++;
			negativeX += xs[i];
			negativeY += ys[i];
		}
	}
	int group[3];
	int numOthers = -1;
	int maxGroup = count - numNegative > 3 ? 3 : count - numNegative;
	bool isFound = false;
	for (int size = 1; size <= maxGroup && !isFound; size++) {
		int j;
		int point = 0;
		for (j = 0; j < size; j++) {
			while (limits[point] < 0.0f)
				point++;
			group[j] = point++;
		}
		bool hasNext = true;
		float invSize = 1.0f / size;
		float negativeShare = numNegative * invSize;
		do {
			float groupX = 0.0f;
			float groupY = 0.0f;
			float otherX = 0.0f;
			float otherY = 0.0f;
			numOthers = 0;
			for (i = 0; i < count; i++) {
				if (limits[i] < 0.0f)
					continue;
				bool isInGroup = false;
				for (j = 0; j < size; j++) {
					if (group[j] == i) {
						isInGroup = true;
						break;
					}
				}
				if (!isInGroup) {
					numOthers++;
					otherX += xs[i];
					otherY += ys[i];
				} else {
					groupX += xs[i];
					groupY += ys[i];
				}
			}
			float otherShare = numOthers * invSize;
			float d = otherY - otherShare * groupY;
			float a = negativeX - negativeShare * groupX;
			float b = otherX - otherShare * groupX;
			negativeForce = a * d - (negativeY - negativeShare * groupY) * b;
			if (fabsf(negativeForce) > 1e-6f) {
				negativeForce = (d * totalX - b * totalY) / negativeForce;
				if (negativeForce < -tolerance) {
					otherForce = b;
					if (fabsf(otherForce) > 1e-6f) {
						otherForce = (totalX - a * negativeForce) / otherForce;
						if (otherForce > -tolerance) {
							groupForce = -(negativeShare * negativeForce) - otherShare * otherForce;
							if (groupForce > -tolerance) {
								isFound = true;
								break;
							}
						}
					}
				}
			}
			for (int k = size - 1; k >= 0; k--) {
				int last = count - size + k;
				if (group[k] < last) {
					int next = group[k] + 1;
					while (limits[next] < 0.0f && next < last)
						next++;
					if (next < last || (next == last && !(limits[next] < 0.0f))) {
						group[k] = next;
						for (j = k + 1; j < size; j++) {
							group[j] = group[j - 1] + 1;
							if (group[j] >= count)
								hasNext = false;
							while (hasNext && limits[group[j]] < 0.0f) {
								if (++group[j] >= count)
									hasNext = false;
							}
						}
						break;
					}
				}
				if (k > 0) {
					group[k] = group[k - 1] + 1;
					while (limits[group[k]] < 0.0f)
						group[k]++;
					for (j = k + 1; j < size; j++) {
						group[j] = group[j - 1] + 1;
						while (limits[group[j]] < 0.0f) {
							group[j]++;
							if (group[j] >= count)
								hasNext = false;
						}
					}
				} else {
					hasNext = false;
				}
			}
		} while (hasNext);
	}
	if (isFound) {
		int groupSize = count - numOthers - numNegative;
		for (i = 0; i < count; i++) {
			if (limits[i] < 0.0f) {
				forces[i] = negativeForce;
			} else {
				bool isInGroup = false;
				for (int j = 0; j < groupSize; j++) {
					if (i == group[j])
						isInGroup = true;
				}
				if (!isInGroup)
					forces[i] = otherForce;
				else
					forces[i] = groupForce;
			}
		}
		return true;
	}
	return false;
}

