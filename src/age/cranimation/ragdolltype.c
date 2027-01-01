#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "cranimation/ragdolltype.h"
#include "cranimation/skeldata.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "ph/archmgr.h"
#include "ph/phmath.h"
#include "vector/vector4.h"
#include "cranimation/skeleton.h"



// 0x0057EE00
void crRagdollType::FUN_0057ee00(const crSkeleton &skeleton)
{
	phBoundComposite *bound = GetBound();
	int count = bound->NumBounds;
	for (int i = 0; i < count; i++) {
		int link = Body.BoundLinks[i];
		if (link < 0)
			continue;
		crRagdollPart &part = Parts[link];
		for (int j = 0; j < part.Bones.Count; j++)
			part.Bones.Matrices[j].Set(skeleton.Bones[part.Bones.Bones[j]].Local);
		part.Matrix.Dot3x3Transpose(bound->FirstMatrices[i], skeleton.Globals[part.Bone]);
		part.Matrix.d.Zero();
		Matrix34 matrix;
		matrix.Dot(part.Matrix, skeleton.Globals[part.Bone]);
		bound->FirstMatrices[i].Set(matrix);

		phLink *link2 = Body.Links[link];
		if (link2->Parent) {
			Matrix34 parent;
			link2->Parent->GetMatrix(parent);
			Vector3 offset;
			parent.UnTransform(matrix.d, offset);
			link2->Offset.Set(offset);
		}
		else
			link2->Offset.Set(matrix.d);
	}
}

// LINK keeps one copy of this and the constructor of txtStringTable.
// 0x005E14F0
crRagdollBones::crRagdollBones()
{
	Matrices = 0;
	Bones = 0;
	Count = 0;
}

// 0x0057ECF0
crRagdollBones::~crRagdollBones()
{
	delete[] Matrices;
	delete[] Bones;
}

// 0x0057ED10
crRagdollType::crRagdollType()
{
	Archetype = 0;
	Skeleton = 0;
	Parts = 0;
	RootMatrix.Identity();
	Name[0] = 0;
	RefCount = 0;
	RootBone = -1;
}

// 0x0057ED70
void crRagdollType::SetName(const char *name)
{
	strncpy(Name, name, NAME_SIZE);
}

// 0x0057ED90
void crRagdollType::Release()
{
	RefCount--;
	if (RefCount == 0)
		SetName("");
}

// 0x0057EDB0
phBoundComposite *crRagdollType::GetBound() const
{
	return static_cast<phBoundComposite *>(Archetype->Bound);
}

// 0x0057EDC0
void crRagdollBones::Init(int count)
{
	Count = count;
#line 41
	Matrices = NEW Matrix34[count];
	Bones = NEW int[count];
}

// Reads the file with the links and the bones of each.
// 0x0057F080
bool crRagdollType::LoadParts()
{
	const char *name = Name;
	Stream *file = ASSETP->Open("tune/creature", name, "rag", true, true);
	if (file) {
		Matrix34 matrix;
		datAsciiTokenizer t;
		t.Init(name, file);
		t.MatchToken("flex:");
		float flex = t.GetFloat();
		t.MatchToken("damping:");
		float damping = t.GetFloat();
		t.MatchToken("mass:");
		float mass = t.GetFloat();
		Archetype->SetMass(mass);
		Vector3 angInertia(ORIGIN);
		if (t.CheckToken("angInertia:"))
			t.GetVector(angInertia);
		Archetype->SetAngInertia(angInertia);
		Vector3 offset(ORIGIN);
		// Never used: icsOffset takes its place.
		if (t.CheckToken("offset:"))
			t.GetVector(offset);

		char boneName[30];
		char type[30];
		if (t.CheckToken("icsBone:")) {
			t.GetToken(boneName, sizeof(boneName));
			RootBone = Skeleton->FindBone(boneName, 0, 0)->Index;
		}
		else
			RootBone = -1;
		offset.Zero();
		if (t.CheckToken("icsOffset:"))
			t.GetVector(offset);
		Vector3 orient(ORIGIN);
		if (t.CheckToken("icsOrient:"))
			t.GetVector(orient);
		RootMatrix.Set(FUN_005ce800(offset, orient));

		t.MatchToken("numLinks:");
		int numLinks = t.GetInt();
		if (t.CheckToken("numFixed:")) {
			int numFixed = t.GetInt();
			Bones.Init(numFixed);
			t.MatchToken("fixedBones:");
			for (int i = 0; i < numFixed; i++) {
				t.GetToken(boneName, sizeof(boneName));
				Bones.Bones[i] = Skeleton->FindBone(boneName, 0, 0)->Index;
			}
			if (RootBone < 0)
				RootBone = Bones.Bones[0];
		}
		else
			Bones.Count = 0;

		int numBones = 0;
		float inertia = 0.0f;
		float angleLimit = 0.0f;
		phBoundComposite *bound = GetBound();
		int numBounds = bound->NumBounds;
#line 373
		Parts = NEW crRagdollPart[numLinks];
		Body.Init(numLinks, numBounds);
		int bones[64][64];
		for (int i = 0; i < numBounds; i++) {
			t.MatchToken("bound:");
			int index = t.GetInt();
			bool hasBones = false;
			if (t.CheckToken("numBones:")) {
				numBones = t.GetInt();
				t.MatchToken("bones:");
				for (int j = 0; j < numBones; j++) {
					t.GetToken(boneName, sizeof(boneName));
					bones[i][j] = Skeleton->FindBone(boneName, 0, 0)->Index;
				}
				hasBones = true;
			}
			t.MatchToken("type:");
			t.GetToken(type, sizeof(type));
			if (strcmp(type, "none") == 0) {
				t.MatchToken("offset:");
				t.GetVector(offset);
				t.MatchToken("initOrient:");
				t.GetVector(orient);
				matrix.Set(FUN_005ce800(offset, orient));
				bound->FirstMatrices[index].Set(matrix);
				if (hasBones) {
					Bones.Init(numBones);
					for (int j = 0; j < numBones; j++)
						Bones.Bones[j] = bones[i][j];
					if (RootBone < 0)
						RootBone = Bones.Bones[0];
				}
			}
			else {
				t.MatchToken("link:");
				int link = t.GetInt();
				crRagdollPart &part = Parts[link];
				if (t.CheckToken("anchorBone:")) {
					t.GetToken(boneName, sizeof(boneName));
					part.Bone = Skeleton->FindBone(boneName, 0, 0)->Index;
				}
				if (t.CheckToken("numBones:")) {
					numBones = t.GetInt();
					if (part.Bone == -1) {
						t.GetToken(boneName, sizeof(boneName));
						part.Bone = Skeleton->FindBone(boneName, 0, 0)->Index;
						numBones--;
					}
					part.Bones.Init(numBones);
					t.MatchToken("bones:");
					for (int j = 0; j < numBones; j++) {
						t.GetToken(boneName, sizeof(boneName));
						Parts[link].Bones.Bones[j] = Skeleton->FindBone(boneName, 0, 0)->Index;
					}
				}
				else if (hasBones) {
					if (part.Bone == -1) {
						part.Bone = bones[i][0];
						numBones--;
						for (int j = 0; j < numBones; j++)
							bones[i][j] = bones[i][j + 1];
					}
					part.Bones.Init(numBones);
					for (int j = 0; j < numBones; j++)
						part.Bones.Bones[j] = bones[i][j];
				}
				t.MatchToken("parent:");
				int parent = t.GetInt();
				if (t.CheckToken("angleLimit:")) {
					angleLimit = t.GetFloat();
					t.MatchToken("inertia:");
					inertia = t.GetFloat();
				}

				phBoundHotdog *hotdog = static_cast<phBoundHotdog *>(bound->Bounds[index]);
				float length = hotdog->Length;
				hotdog->SetOffset(Vector3(0.0f, length * 0.5f, 0.0f));
				if (strcmp(type, "ball") == 0) {
					t.MatchToken("initOrient:");
					t.GetVector(orient);
					t.MatchToken("centOrient:");
					Vector3 centerOrient;
					t.GetVector(centerOrient);
					if (t.CheckToken("angleLimit:")) {
						angleLimit = t.GetFloat();
						t.MatchToken("inertia:");
						inertia = t.GetFloat();
					}
					Body.AddBallLink(link, index, angleLimit, centerOrient, orient, ORIGIN, length, inertia, flex, damping, parent);
				}
				else if (strcmp(type, "elbow") == 0) {
					t.MatchToken("initAngle:");
					float initAngle = t.GetFloat();
					t.MatchToken("centAngle:");
					float centerAngle = t.GetFloat();
					if (t.CheckToken("angleLimit:")) {
						angleLimit = t.GetFloat();
						t.MatchToken("inertia:");
						inertia = t.GetFloat();
					}
					Body.AddElbowLink(link, index, angleLimit, centerAngle, initAngle, ORIGIN, length, inertia, flex, damping, parent);
				}
				else {
					// The file stays open.
					Warningf("Can't read the ragdoll tuning file %s.rag", name);
					return false;
				}
				Body.Links[link]->GetMatrix(matrix);
				bound->FirstMatrices[index].Set(matrix);
			}
		}
		file->Close();
		return true;
	}
	Warningf("Can't find the ragdoll tuning file %s.rag", name);
	return false;
}

// 0x0057FC30
void crRagdollType::Unload()
{
	SetName("");
	delete[] Parts;
	Parts = 0;
	Body.Kill();
	Bones.Kill();
}

// 0x0057FCB0
crRagdollType::~crRagdollType()
{
	if (Archetype) {
		Archetype->Release();
		Archetype = 0;
	}
	delete[] Parts;
	Name[0] = 0;
	Body.Kill();
}

// 0x0057FD20
bool crRagdollType::Load(const crSkeletonData *skeleton, const char *name)
{
	char filename[64];
	formatf(filename, sizeof(filename), "%s_ragdoll", name);
	Archetype = phArchetypeMgr::GetInstance()->GetArchetype(filename, false, 0, phArchetype::ARCHETYPE_PHYS);
	if (Archetype) {
		Archetype->AddRef();
		Skeleton = skeleton;
		strncpy(Name, name, NAME_SIZE);
		return LoadParts() ? true : false;
	}
	return false;
}
