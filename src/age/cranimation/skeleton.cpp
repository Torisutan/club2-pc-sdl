// The file name is in the exe, next to its allocations.
#include "cranimation/skeleton.h"
#include "cranimation/skeldata.h"
#include "core/new.h"
#include "vector/convert.h"


// #line gives an allocation its original line number, which the exe holds.

// 0x005DE2D0
crSkeleton::~crSkeleton()
{
	delete[] Parents;
	delete[] Offsets;
	delete[] Globals;
	delete[] PreviousGlobals;
	delete[] Bones;
}

// 0x005DE310
void crSkeleton::SwapBuffers()
{
	if (Globals > PreviousGlobals && PreviousGlobals) {
		Matrix34 *previous = PreviousGlobals;
		PreviousGlobals = Globals;
		Globals = previous;
	}
}

// 0x005DE330
void crSkeleton::Init(const crSkeletonData &data, const Matrix34 *root)
{
	Data = &data;
	Root = 0;
	for (int i = 0; i < Data->BoneCount; i++) {
		Bones[i].Local.Identity3x3();
		Bones[i].Local.d = Data->Bones[i].Offset;
		Bones[i].Offset = Data->Bones[i].Offset;
		if (Offsets)
			Offsets[i] = Bones[i].Offset;
		Bones[i].Dofs = Data->Bones[i].Dofs;
		unsigned char parent = i ? data.Bones[i].Parent->Index : 0;
		Parents[i] = parent;
	}
	Update();
	Root = root;
	for (int j = 0; j < Data->BoneCount; j++)
		Data->Bones[j].Position.Set(Bones[j].Global->d);
}

// 0x005DE490
void crSkeleton::Update()
{
	if (Root)
		Globals[0].Dot(Bones[0].Local, *Root);
	else
		Globals[0].Set(Bones[0].Local);
	int count = Data->BoneCount;
	for (int i = 1; i < count; i++)
		Globals[i].Dot(Bones[i].Local, Globals[Parents[i]]);
}

// 0x005DE550
void crSkeleton::Attach(Matrix34 *matrices) const
{
	for (int i = Data->BoneCount - 1; i >= 0; i--)
		matrices[i].Set(Globals[i]);
}

// 0x005DE5D0
void crSkeleton::Attach(Matrix44 *matrices) const
{
	for (int i = Data->BoneCount - 1; i >= 0; i--)
		Convert(matrices[i], Globals[i]);
}

// 0x005DE670
crSkeleton::crSkeleton(int count, bool keepPrevious)
{
	Data = 0;
	Root = 0;
#line 28
	Bones = NEW crBone[count];
	Globals = NEW Matrix34[count];
	PreviousGlobals = keepPrevious ? NEW Matrix34[count] : 0;
	Offsets = keepPrevious ? NEW Vector3[count] : 0;
	Parents = NEW unsigned char[count];
	for (int i = 0; i < count; i++)
		Bones[i].Global = &Globals[i];
}

// 0x005DE7B0
void crSkeleton::Reset()
{
	SwapBuffers();
	Globals->Identity();
	PreviousGlobals->Identity();
}
