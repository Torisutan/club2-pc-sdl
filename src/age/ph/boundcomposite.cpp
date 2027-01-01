// Names: see bound.h. #line gives an allocation its original line number, which the exe holds.
#include "ph/bound.h"
#include "core/new.h"
#include "data/resource.h"
#include "data/tokenizer.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/materialmgr.h"
#include "ph/mathinertia.h"
#include "vector/mathutil.h"
#include <float.h>
#include <string.h>


// 0x005A5C20
bool phBoundComposite::SaveASCII_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("numBounds: ");
	tokenizer.Put(NumBounds);
	tokenizer.PutDelimiter("\n");
	if (IsOffset) {
		tokenizer.PutDelimiter("centroid: ");
		tokenizer.Put(Offset);
		tokenizer.PutDelimiter("\n");
	}
	if (HasCentroid) {
		tokenizer.PutDelimiter("cg: ");
		tokenizer.Put(Centroid);
		tokenizer.PutDelimiter("\n");
	}
	tokenizer.PutDelimiter("\n");
	for (int i = 0; i < NumBounds; i++) {
		tokenizer.PutDelimiter("\n");
		tokenizer.PutDelimiter("\n");
		tokenizer.PutDelimiter("bound: ");
		tokenizer.Put(i);
		tokenizer.PutDelimiter("\n");
		phBound::SaveASCII(tokenizer, Bounds[i], 110);
		tokenizer.PutDelimiter("matrix: ");
		const Matrix34 &matrix = FirstMatrices[i];
		tokenizer.Put(matrix.a);
		tokenizer.PutDelimiter("\n");
		tokenizer.Put(matrix.b);
		tokenizer.PutDelimiter("\n");
		tokenizer.Put(matrix.c);
		tokenizer.PutDelimiter("\n");
		tokenizer.Put(matrix.d);
		tokenizer.PutDelimiter("\n");
	}
	return true;
}

// 0x005A5DF0
void phBoundComposite::SetBound(int index, phBound *bound)
{
	if (bound)
		bound->AddRef();
	if (Bounds[index])
		Bounds[index]->Release();
	Bounds[index] = bound;
}

// 0x005A5E40
void phBoundComposite::FUN_005a5e40()
{
	Min.Set(FLT_MAX, FLT_MAX, FLT_MAX);
	Max.Set(-FLT_MAX, -FLT_MAX, -FLT_MAX);
	for (int i = NumBounds - 1; i >= 0; i--) {
		if (Bounds[i]) {
			const Matrix34 &m = Matrices[i];
			const Vector3 &min = Bounds[i]->Min;
			const Vector3 &max = Bounds[i]->Max;
			Min.x = ::Min(Min.x, ::Min(m.a.x * min.x, m.a.x * max.x) + ::Min(m.b.x * min.y, m.b.x * max.y)
				+ ::Min(m.c.x * min.z, m.c.x * max.z) + m.d.x);
			Min.y = ::Min(Min.y, ::Min(m.a.y * min.x, m.a.y * max.x) + ::Min(m.b.y * min.y, m.b.y * max.y)
				+ ::Min(m.c.y * min.z, m.c.y * max.z) + m.d.y);
			Min.z = ::Min(Min.z, ::Min(m.a.z * min.x, m.a.z * max.x) + ::Min(m.b.z * min.y, m.b.z * max.y)
				+ ::Min(m.c.z * min.z, m.c.z * max.z) + m.d.z);
			Max.x = ::Max(Max.x, ::Max(m.a.x * min.x, m.a.x * max.x) + ::Max(m.b.x * min.y, m.b.x * max.y)
				+ ::Max(m.c.x * min.z, m.c.x * max.z) + m.d.x);
			Max.y = ::Max(Max.y, ::Max(m.a.y * min.x, m.a.y * max.x) + ::Max(m.b.y * min.y, m.b.y * max.y)
				+ ::Max(m.c.y * min.z, m.c.y * max.z) + m.d.y);
			Max.z = ::Max(Max.z, ::Max(m.a.z * min.x, m.a.z * max.x) + ::Max(m.b.z * min.y, m.b.z * max.y)
				+ ::Max(m.c.z * min.z, m.c.z * max.z) + m.d.z);
		}
	}
	Offset.Average(Min, Max);
	IsOffset = Offset.IsNonZero();
	Unknown3C = sqrtf(::Max(Max.Mag2(), Min.Mag2()));
	UpdateTolerance();
}

// 0x005A6270
float phBoundComposite::ComputeRadius(const Matrix34 *matrices) const
{
	float radius = 0.0f;
	for (int i = NumBounds - 1; i >= 0; i--) {
		if (Bounds[i]) {
			Vector3 offset;
			offset.Set(Bounds[i]->GetWorldOffset(matrices[i]));
			radius = ::Max(radius, offset.Length() + Bounds[i]->Radius);
		}
	}
	return radius;
}

// 0x005A6300
float phBoundComposite::GetVolume() const
{
	float volume = 0.0f;
	for (int i = 0; i < NumBounds; i++) {
		if (Bounds[i])
			volume += Bounds[i]->GetVolume();
	}
	return volume;
}

// 0x005A6340
Vector3 phBoundComposite::ComputeAngInertia(float mass) const
{
	Vector3 angInertia(0.0f, 0.0f, 0.0f);
	float totalMass = 0.0f;
	float density = mass / GetVolume();
	for (int i = 0; i < NumBounds; i++) {
		phBound *bound = Bounds[i];
		if (bound) {
			float partMass = bound->GetVolume() * density;
			Vector3 partInertia;
			partInertia = Bounds[i]->ComputeAngInertia(partMass);
			Matrix34 axes;
			AddInertia(partMass, partInertia, FirstMatrices[i], axes, totalMass, angInertia, 0);
		}
	}
	return angInertia;
}

// 0x005A6420
void phBoundComposite::CalculateOffset()
{
	Vector3 sum(ORIGIN);
	int count = 0;
	for (int i = 0; i < NumBounds; i++) {
		if (Bounds[i]) {
			Vector3 offset;
			if (Bounds[i]->IsOffset)
				FirstMatrices[i].Transform(Bounds[i]->Offset, offset);
			else
				offset.Set(FirstMatrices[i].d);
			sum.Add(offset);
			count++;
		}
	}
	sum.InvScale((float)count);
	SetOffset(sum);
}

// 0x005A6550
bool phBoundComposite::IsPolygonal(int part) const
{
	if (part >= 0 && Bounds[part])
		return Bounds[part]->IsPolygonal(-1);
	return false;
}

// 0x005A6580
bool phBoundComposite::TestPoint(const Vector3 &point, phIntersection *intersection) const
{
	if (WholeBound)
		return WholeBound->TestPoint(point, intersection);
	int best = -1;
	Vector3 normal(ORIGIN);
	float depth = FLT_MAX;
	int index = 0;
	int part = 0;
	for (int i = 0; i < NumBounds; i++) {
		if (Bounds[i]) {
			Vector3 local;
			Matrices[i].UnTransform(point, local);
			if (Bounds[i]->TestPoint(local, intersection) && intersection->Depth < depth) {
				depth = intersection->Depth;
				normal.Set(intersection->Normal);
				best = i;
				index = intersection->Index;
				part = i;
			}
		}
	}
	if (best >= 0) {
		normal.Dot3x3(Matrices[best]);
		intersection->Set(point, normal, 0.0f, depth, index, false, part);
		return true;
	}
	return false;
}


// 0x005A6770
bool phBoundComposite::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	int best = 0;
	bool hit = false;
	if (WholeBound)
		return WholeBound->TestSegment(segment, intersection, maxDistance);
	bool isAny = !intersection || segment->Flag == 2;
	intersection->Distance = maxDistance;
	phSegment local;
	local.Flag = segment->Flag;
	for (int i = 0; i < NumBounds; i++) {
		if (Bounds[i]) {
			{
				Vector3 relative;
				relative.Subtract(segment->StartPos, Matrices[i].d);
				local.StartPos.x = (relative.x * Matrices[i].a.x + relative.z * Matrices[i].a.z) + relative.y * Matrices[i].a.y;
				local.StartPos.y = (relative.y * Matrices[i].b.y + relative.z * Matrices[i].b.z) + relative.x * Matrices[i].b.x;
				local.StartPos.z = (relative.y * Matrices[i].c.y + relative.z * Matrices[i].c.z) + relative.x * Matrices[i].c.x;
			}
			Matrices[i].UnTransform(segment->EndPos, local.EndPos);
			if (Bounds[i]->TestSegment(&local, intersection, intersection->Distance)) {
				if (isAny)
					return true;
				intersection->Part = i;
				best = i;
				hit = true;
				ActiveBound = i;
			}
		}
	}
	if (hit)
		intersection->Transform(Matrices[best]);
	return hit;
}

// 0x005A6930
bool phBoundComposite::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	Vector3 bestPosition(0.0f, 0.0f, 0.0f);
	Vector3 bestNormal(0.0f, 1.0f, 0.0f);
	int best = 0;
	bool isHit = false;
	if (WholeBound)
		return WholeBound->TestSphere(center, radius, position, normal, depth);
	depth = -1.0f;
	for (int i = NumBounds - 1; i >= 0; i--) {
		if (Bounds[i]) {
			Vector3 localCenter, partPosition, partNormal;
			float partDepth;
			Matrices[i].UnTransform(center, localCenter);
			if (Bounds[i]->TestSphere(localCenter, radius, partPosition, partNormal, partDepth) && partDepth > depth) {
				best = i;
				bestPosition.Set(partPosition);
				bestNormal.Set(partNormal);
				depth = partDepth;
				isHit = true;
			}
		}
	}
	if (isHit) {
		Matrices[best].Transform(bestPosition, position);
		Matrices[best].Transform3x3(bestNormal, normal);
		ActiveBound = best;
	}
	return isHit;
}

// 0x005A6E90
phMaterial *phBoundComposite::GetMaterialByIndex(int index) const
{
	return GetMaterialByIndex(index, ActiveBound);
}

// 0x005A6EB0
phMaterial *phBoundComposite::GetMaterialByIndex(int index, int part) const
{
	if (Bounds[part])
		return Bounds[part]->GetMaterialByIndex(index);
	return 0;
}

// 0x005A6ED0
int phBoundComposite::GetNumMaterials() const
{
	if (Bounds[ActiveBound])
		return Bounds[ActiveBound]->GetNumMaterials();
	return 0;
}

// 0x005A6EF0
void phBoundComposite::SetMaterial(phMaterial *material)
{
	for (int i = 0; i < NumBounds; i++) {
		if (Bounds[i])
			Bounds[i]->SetMaterial(material);
	}
}

// 0x005A6F20
phMaterial *phBoundComposite::GetMaterial(int index, int part) const
{
	return Bounds[part]->GetMaterial(index, part);
}

// 0x005A6F40
int phBoundComposite::GetMaterialIndex(int index, int part) const
{
	return Bounds[part]->GetMaterialIndex(index, part);
}

// 0x005A6F60
phMaterial *phBoundComposite::GetPartMaterial(int part) const
{
	return Bounds[part]->GetPartMaterial(0);
}

// 0x005A6BA0
bool phBoundComposite::TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
	float &depth, bool isSweep) const
{
	if (WholeBound)
		return WholeBound->TestHotdog(center, axis, radius, length, position, normal, depth, isSweep);
	depth = -1.0f;
	Vector3 bestPosition(0.0f, 0.0f, 0.0f);
	Vector3 bestNormal(0.0f, 1.0f, 0.0f);
	int best = 0;
	bool isHit = false;
	for (int i = NumBounds - 1; i >= 0; i--) {
		if (Bounds[i]) {
			Vector3 localCenter, localAxis, partPosition, partNormal;
			float partDepth;
			Matrices[i].UnTransform(center, localCenter);
			Matrices[i].UnTransform3x3(axis, localAxis);
			if (Bounds[i]->TestHotdog(localCenter, localAxis, radius, length, partPosition, partNormal, partDepth, isSweep)
				&& partDepth > depth) {
				best = i;
				bestPosition.Set(partPosition);
				bestNormal.Set(partNormal);
				depth = partDepth;
				isHit = true;
			}
		}
	}
	if (isHit) {
		Matrices[best].Transform(bestPosition, position);
		Matrices[best].Transform3x3(bestNormal, normal);
		ActiveBound = best;
	}
	return isHit;
}


// 0x005A6F80
bool phBoundComposite::TestImpact(phImpact *impact)
{
	const phBound *boundB = impact->BoundB;
	const Matrix34 *matrixA = impact->MatrixA;
	Matrix34 lastMatrixA(impact->LastMatrixA);
	int numOldContacts = impact->NumOldContacts;
	bool isHit = false;
	for (int i = NumBounds - 1; i >= 0; i--) {
		phBound *bound = Bounds[i];
		if (bound) {
			Matrix34 matrix(Matrices[i]);
			matrix.Dot(*matrixA);
			Vector3 center(matrix.d);
			if (bound->IsOffset) {
				Vector3 offset;
				{
					offset.x = (bound->Offset.y * matrix.b.x + bound->Offset.z * matrix.c.x) + bound->Offset.x * matrix.a.x;
					offset.y = (bound->Offset.x * matrix.a.y + bound->Offset.y * matrix.b.y) + bound->Offset.z * matrix.c.y;
					offset.z = (bound->Offset.x * matrix.a.z + bound->Offset.y * matrix.b.z) + bound->Offset.z * matrix.c.z;
				}
				center.Add(offset);
			}
			center.Subtract(impact->MatrixB->d);
			if (boundB->IsOffset) {
				Vector3 offset;
				{
					offset.x = (boundB->Offset.y * impact->MatrixB->b.x + boundB->Offset.z * impact->MatrixB->c.x) + boundB->Offset.x * impact->MatrixB->a.x;
					offset.y = (boundB->Offset.x * impact->MatrixB->a.y + boundB->Offset.z * impact->MatrixB->c.y) + boundB->Offset.y * impact->MatrixB->b.y;
					offset.z = (boundB->Offset.x * impact->MatrixB->a.z + boundB->Offset.z * impact->MatrixB->c.z) + boundB->Offset.y * impact->MatrixB->b.z;
				}
				center.Subtract(offset);
			}
			float radius = bound->Radius + boundB->Radius;
			if (center.Mag2() < radius * radius) {
				impact->SetBoundA(bound);
				impact->MatrixA = &matrix;
				impact->LastMatrixA.Dot(LastMatrices[i], lastMatrixA);
				bool isFlipped = impact->SortBounds();
				int first = impact->NumOldContacts;
				if (impact->BoundA->TestImpact(impact)) {
					isHit = true;
					if (isFlipped)
						impact->Flip(first);
					for (int j = impact->NumContacts - 1; j >= first; j--)
						impact->Contacts[j].PartA = i;
					if (impact->IsFull())
						i = -1;
					impact->StartContacts();
				} else if (isFlipped) {
					impact->Flip(first);
				}
			}
		}
	}
	impact->SetBoundA(this);
	impact->MatrixA = matrixA;
	impact->LastMatrixA.Set(lastMatrixA);
	impact->NumOldContacts = numOldContacts;
	return isHit;
}

// 0x005A7340
void phBoundComposite::Create(int count)
{
	NumBounds = count;
	MaxBounds = count;
#line 47
	Bounds = NEW phBound *[count];
	memset(Bounds, 0, MaxBounds * sizeof(phBound *));
	FirstMatrices = NEW Matrix34[MaxBounds];
	Matrices = FirstMatrices;
	LastMatrices = FirstMatrices;
	for (int i = 0; i < MaxBounds; i++)
		FirstMatrices[i].Identity();
}

// 0x005A73F0
phBoundComposite::~phBoundComposite()
{
	for (int i = 0; i < MaxBounds; i++)
		SetBound(i, 0);
	delete [] Bounds;
	delete [] FirstMatrices;
}

// 0x005A7450
phBoundComposite::phBoundComposite(datResource &resource) : phBound(resource)
{
	resource.Place(WholeBound);
	resource.Place(Bounds);
	for (int i = 0; i < MaxBounds; i++) {
		if (Bounds[i])
			phBound::PlaceBound(resource, (int)Bounds[i]);
		resource.Place(Bounds[i]);
	}
	resource.Place(FirstMatrices);
	resource.Place(Matrices);
	resource.Place(LastMatrices);
}

// 0x005A7500
bool phBoundComposite::LoadASCII_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.MatchToken("numBounds:");
	Create(tokenizer.GetInt());
	Vector3 v;
	if (tokenizer.CheckToken("centroid:")) {
		tokenizer.GetVector(v);
		SetOffset(v);
	}
	if (tokenizer.CheckToken("cg:")) {
		tokenizer.GetVector(v);
		SetCentroid(v);
	} else if (IsOffset) {
		SetCentroid(Offset);
	}
	phMaterial *material = 0;
	if (tokenizer.CheckToken("materials:")) {
		if (tokenizer.GetInt() == 1)
			material = phMaterialMgr::GetInstance()->Load(tokenizer);
	}
	for (int i = 0; i < NumBounds; i++) {
		tokenizer.MatchToken("bound:");
		int index = tokenizer.GetInt();
		SetBound(index, phBound::LoadASCII(tokenizer));
		if (tokenizer.CheckToken("matrix:")) {
			Matrix34 matrix;
			tokenizer.GetVector(matrix.a);
			tokenizer.GetVector(matrix.b);
			tokenizer.GetVector(matrix.c);
			tokenizer.GetVector(matrix.d);
			FirstMatrices[index].Set(matrix);
		} else if (tokenizer.CheckToken("position:")) {
			Matrix34 matrix;
			matrix.Identity3x3();
			tokenizer.GetVector(matrix.d);
			FirstMatrices[index].Set(matrix);
		}
	}
	if (material) {
		for (int i = 0; i < NumBounds; i++) {
			if (Bounds[i])
				Bounds[i]->SetMaterial(material);
		}
	}
	CalculateExtents();
	return true;
}

// 0x005A77D0
void phBoundComposite::Update()
{
	FUN_005a5e40();
	Radius = ComputeRadius(Matrices);
}


// 0x005A77F0
int phBoundComposite::FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const
{
	float inDistance = 2.0f;
	float outDistance = -1.0f;
	if (WholeBound)
		return WholeBound->FindIntersections(segment, in, out);
	bool isAny = !in || segment->Flag == 3;
	int numIn = 0;
	int numOut = 0;
	int bestIn = 0;
	int bestOut = 0;
	for (int i = 0; i < NumBounds; i++) {
		if (Bounds[i]) {
			phSegment local;
			phIntersection hits[2];
			segment->UnTransform(Matrices[i], local);
			int count = Bounds[i]->FindIntersections(&local, &hits[0], &hits[1]);
			if (count && isAny)
				return 1;
			for (int j = 0; j < count; j++) {
				if (hits[j].Distance <= inDistance && (hits[j].IsFront || hits[j].Distance < inDistance)) {
					*in = hits[j];
					in->Part = i;
					inDistance = hits[j].Distance;
					numIn = 1;
					ActiveBound = i;
					bestIn = i;
				}
				// The original sets inDistance here too, so that the last one counts as the way out.
				if (out && hits[j].Distance >= outDistance && (!hits[j].IsFront || hits[j].Distance > outDistance)) {
					*out = hits[j];
					out->Part = i;
					inDistance = hits[j].Distance;
					numOut = 1;
					ActiveBound = i;
					bestOut = i;
				}
			}
		}
	}
	if (numIn)
		in->Transform(Matrices[bestIn]);
	if (numOut)
		out->Transform(Matrices[bestOut]);
	return numIn + numOut;
}

// 0x005A7E00
phBoundComposite::phBoundComposite(int count)
{
	Type = COMPOSITE;
	WholeBound = 0;
	Bounds = 0;
	FirstMatrices = 0;
	Matrices = 0;
	LastMatrices = 0;
	if (count > 0)
		Create(count);
	ActiveBound = 0;
	Offset.Zero();
}

// 0x005A7E70
void phBoundComposite::CalculateExtents()
{
	Update();
}

// 0x005A7E80
void phBoundComposite::Copy(const phBound *bound)
{
	const phBoundComposite *composite = (const phBoundComposite *)bound;
	phBound **bounds = Bounds;
	Matrix34 *firstMatrices = FirstMatrices;
	Matrix34 *lastMatrices = LastMatrices;
	Matrix34 *matrices = Matrices;
	int maxBounds = MaxBounds;
	*this = *composite;
	if (phConfig::IsRefCountingEnabled())
		RefCount = 0;
	Bounds = bounds;
	FirstMatrices = firstMatrices;
	LastMatrices = lastMatrices;
	Matrices = matrices;
	MaxBounds = maxBounds;
	for (int i = 0; i < NumBounds; i++) {
		if (phConfig::IsRefCountingEnabled() && Bounds[i])
			Bounds[i]->Release(false);
		Bounds[i] = 0;
		SetBound(i, composite->Bounds[i]);
		FirstMatrices[i].Set(composite->FirstMatrices[i]);
	}
}
