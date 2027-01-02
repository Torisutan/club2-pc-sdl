// The file name is in the style of the others. Names: see bound.h.
#include "ph/bound.h"
#include "core/output.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/tolerance.h"
#include "vector/mathutil.h"
#include "vector/matrix34.h"
#include "ph/collisionprim.h"
#include "vector/sumorder.h"


// 0x005A3B10
phBoundBase::~phBoundBase()
{
}

// 0x005A3B40
phBound::~phBound()
{
}

// 0x005A3B50
int phBound::Release(bool deleteThis)
{
	if (!phConfig::IsRefCountingEnabled())
		return 1;
	RefCount--;
	if (RefCount == 0) {
		if (deleteThis)
			delete this;
		return 0;
	}
	return RefCount;
}

// 0x005A3BB0
void phBound::CalculateSpheres()
{
	Offset.Average(Min, Max);
	IsOffset = Offset.IsNonZero();
	Radius = Offset.Dist(Max);
	Vector3 corner;
	corner.x = ::Max(fabsf(Max.x), fabsf(Min.x));
	corner.y = ::Max(fabsf(Max.y), fabsf(Min.y));
	corner.z = ::Max(fabsf(Max.z), fabsf(Min.z));
	Unknown3C = corner.Mag();
}

// 0x005A3CC0
void phBound::SetOffset(const Vector3 &offset)
{
	Offset.Set(offset);
	IsOffset = Offset.IsNonZero();
}

// 0x005A3D20
void phBound::ShiftOffset(const Vector3 &offset)
{
	Warningf("phBound::ShiftOffset not defined for this bound type");
}

// 0x005A3D30
void phBound::SetCentroid(const Vector3 &centroid)
{
	Centroid.Set(centroid);
	HasCentroid = true;
}

// 0x005A3D50
void phBound::GetWorldOffset(const Matrix34 &matrix, Vector3 &offset) const
{
	if (!IsOffset)
		offset.Set(matrix.d);
	else
		TransformInOrder<231, 123, 123>(offset, Offset, matrix);
}

// 0x005A3D90
Vector3 phBound::GetWorldOffset(const Matrix34 &matrix) const
{
	if (!IsOffset)
		return matrix.d;
	Vector3 offset;
	TransformInOrder<231, 123, 123>(offset, Offset, matrix);
	return offset;
}

// 0x005A3DF0
void phBound::GetWorldCentroid(const Matrix34 &matrix, Vector3 &centroid) const
{
	if (!HasCentroid)
		centroid.Set(matrix.d);
	else
		TransformInOrder<231, 123, 123>(centroid, Centroid, matrix);
}

// 0x005A3E40
void phBound::UpdateTolerance()
{
	float size = ::Max(::Min(Max.x - Min.x, Max.y - Min.y, Max.z - Min.z), 0.01f);
	Tolerance = BoundTolerance * size;
	ContactTolerance = ::ContactTolerance * size;
}

// 0x005A3EC0
void phBound::CalculateExtents()
{
	Errorf("phBound:CalculateExtents - not defined for this bound type, %d", Type);
}

// 0x005A3EE0
bool phBound::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	Warningf("TestSphere is not defined for this bound type %i", Type);
	return false;
}

// 0x005A3F00
bool phBound::TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
	float &depth, bool isSweep) const
{
	Warningf("TestHotdog is not defined for this bound type %i", Type);
	return false;
}

// 0x005A3F20
bool phBound::TestImpact(phImpact *impact)
{
	switch (impact->BoundB->Type) {
	case UNKNOWN4:
		return TestImpactUnknown4(impact);
	case GEOMETRY:
		return TestImpactGeometry(impact);
	case BOX:
		return TestImpactBox(impact);
	case HOTDOG:
		return TestImpactHotdog(impact);
	case SPHERE:
		return TestImpactSphere(impact);
	}
	return false;
}

// 0x005A3F80
phBound *phBound::Clone() const
{
	phBound *bound = Create(Type);
	bound->Copy(this);
	return bound;
}

// 0x005A3FA0
bool phBound::LoadASCIIData(datBaseTokenizer &tokenizer, int version)
{
	if (version != 110) {
		Warningf("phBound::Load ASCII - unsupported file version");
		return false;
	}
	LoadASCII_v110(tokenizer);
	return true;
}

// 0x005A3FD0
bool phBound::LoadBinaryData(datBaseTokenizer &tokenizer, int version)
{
	if (version != 110) {
		Warningf("phBound::Load binary - unsupported file version");
		return false;
	}
	LoadBinary_v110(tokenizer);
	return true;
}

// 0x005A4000
bool phBound::SaveASCIIData(datBaseTokenizer &tokenizer, int version)
{
	if (version != 110) {
		Warningf("phBound::Save ASCII - unsupported file version");
		return false;
	}
	SaveASCII_v110(tokenizer);
	return true;
}

// The two that load are the same function in the exe, and the two that save.
// 0x005A4030
bool phBound::LoadBinary_v110(datBaseTokenizer &tokenizer)
{
	Warningf("phBound::Load_v110 - not defined for this bound type (%d)", Type);
	return false;
}

bool phBound::LoadASCII_v110(datBaseTokenizer &tokenizer)
{
	Warningf("phBound::Load_v110 - not defined for this bound type (%d)", Type);
	return false;
}

// 0x005A4050
bool phBound::SaveBinary_v110(datBaseTokenizer &tokenizer)
{
	Warningf("phBound::Save_v110 - not defined for this bound type (%d)", Type);
	return false;
}

bool phBound::SaveASCII_v110(datBaseTokenizer &tokenizer)
{
	Warningf("phBound::Save_v110 - not defined for this bound type (%d)", Type);
	return false;
}

// 0x005A4070
phBound::phBound()
{
	Type = NONE;
	RefCount = 0;
	NumMaterials = 0;
	IsOffset = false;
	Offset.Zero();
	HasCentroid = false;
	Centroid.Zero();
	Radius = 0.0f;
	Unknown3C = 0.0f;
	Tolerance = BoundTolerance;
	ContactTolerance = ::ContactTolerance;
}


// 0x005A40C0
bool phBound::TestSegments(phSegmentGroup &group) const
{
	group.NumHits = 0;
	for (int i = 0; i < group.Count; i++) {
		float radius = Radius;
		if (phCollisionPrim::SegmentSphereTest(group.BoundCenter, radius, *group.Segments[i])) {
			phSegment segment;
			const phSegment &world = *group.Segments[i];
			segment.Flag = world.Flag;
			{
				Vector3 relative;
				relative.Subtract(world.StartPos, group.BoundMatrix->d);
				segment.StartPos.x = (relative.x * group.BoundMatrix->a.x + relative.y * group.BoundMatrix->a.y) + relative.z * group.BoundMatrix->a.z;
				segment.StartPos.y = (relative.y * group.BoundMatrix->b.y + relative.z * group.BoundMatrix->b.z) + relative.x * group.BoundMatrix->b.x;
				segment.StartPos.z = (relative.y * group.BoundMatrix->c.y + relative.z * group.BoundMatrix->c.z) + relative.x * group.BoundMatrix->c.x;
			}
			{
				Vector3 relative;
				relative.Subtract(world.EndPos, group.BoundMatrix->d);
				segment.EndPos.x = (relative.x * group.BoundMatrix->a.x + relative.y * group.BoundMatrix->a.y) + relative.z * group.BoundMatrix->a.z;
				segment.EndPos.y = (relative.y * group.BoundMatrix->b.y + relative.z * group.BoundMatrix->b.z) + relative.x * group.BoundMatrix->b.x;
				segment.EndPos.z = (relative.y * group.BoundMatrix->c.y + relative.z * group.BoundMatrix->c.z) + relative.x * group.BoundMatrix->c.x;
			}
			if (TestSegment(&segment, group.Intersections[i], group.Intersections[i]->Distance)) {
				group.Hits[group.NumHits] = (unsigned short)i;
				group.NumHits++;
			}
		}
	}
	return group.NumHits > 0;
}

// 0x005A4200
void phBound::Copy(const phBound *bound)
{
	*this = *bound;
	RefCount = 0;
}
