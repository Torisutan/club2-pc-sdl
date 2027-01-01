// The class name is from OpenMM2 (code/midtown2/phys/phboundbox.h) and messages of the exe.
#ifndef PH_BOUNDBOX_H
#define PH_BOUNDBOX_H

#include "ph/bound.h"
#include "ph/polygon.h"

class phBoundBox : public phBoundPolygonal {
public:
	phBoundBox();
	phBoundBox(datResource &resource);
	virtual ~phBoundBox();

	virtual void SetOffset(const Vector3 &offset);
	virtual void ShiftOffset(const Vector3 &offset);
	virtual phMaterial *GetMaterialByIndex(int index) const;
	virtual void SetMaterial(phMaterial *material);
	virtual phMaterial *GetMaterial(int index, int part) const;
	virtual phMaterial *GetPartMaterial(int part) const { return Material; }
	virtual float GetVolume() const;
	virtual Vector3 ComputeAngInertia(float mass) const;
	virtual bool TestPoint(const Vector3 &point, phIntersection *intersection) const;	// 0x005ABCB0
	virtual bool TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const;
	virtual int FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const;	// 0x005ABAD0
	virtual bool TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const;	// 0x005ABE10
	virtual bool TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
		float &depth, bool isSweep) const;                   // 0x005AC320
	virtual bool TestImpactSphere(phImpact *impact);	// 0x005A90D0
	virtual bool TestImpactBox(phImpact *impact);	// 0x005ADA70
	virtual float GetExtent(const Vector3 &direction) const;
	virtual bool LoadBinary_v110(datBaseTokenizer &tokenizer);
	virtual bool LoadASCII_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveBinary_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveASCII_v110(datBaseTokenizer &tokenizer);
	virtual void CalculateExtents();
	virtual float GetEdgeCosine(int edge) const;
	virtual const Vector3 &GetEdgeNormal(int edge, Vector3 &normal) const;

	void SetSize(const Vector3 &size);

	// The name is from the linker map of MM2 (TestProbeSlave), where the last argument was there too. Side is the face that was hit.
	bool TestSegmentSlave(const phSegment *segment, phIntersection *intersection, int *side, float maxDistance) const;

	Vector3 Size;                        // +0x80
	phMaterial *Material;                // +0x8C
	Vector3 BoxVertices[8];              // +0x90
	phPolygon BoxPolygons[6];            // +0xF0

private:
	// Tests the vertices of the other box with the faces of this one. lastOffset is where the other box was, offset the center of this
	// one. 0x005A9F70, our name.
	static void FindBoxVertexImpacts(const Vector3 &halfSize, const Vector3 &lastOffset, const Vector3 &offset, phImpact *impact, bool isFirst,
		const Matrix34 &a, const Matrix34 &lastA, const Matrix34 &b, const Matrix34 &lastB, float tolerance);

	static Vector3 UnitVertices[8];      // our names, as are the others here
	static Vector3 FaceNormals[6];
	static Vector3 EdgeNormals[12];
	static Vector3 VertexNormals[8];     // not of unit length
	static phPolyPair EdgeVertices[12];
};

#endif
