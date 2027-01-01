// The file name is cullable.cpp; the names are ours. Only what other files use is declared.
#ifndef MCLEVEL_CULLABLE_H
#define MCLEVEL_CULLABLE_H

#include "core/new.h"
#include "vector/vector3.h"

// The glow of bright things. Its settings depend on the city, the time of day and the weather.
class mcNeonGlow;
extern mcNeonGlow *NEONGLOW;                  // 0x006C261C

void CreateNeonGlow();
void LoadNeonGlow();
void FreeNeonGlow();
void DestroyNeonGlow();                             // 0x00516EA0

class gfxTexture;
class mcCullable;
class mcCullableManager;

// What all cullables with the same model have in common.
class mcCullableType {
public:
	mcCullableType();                                    // 0x005173D0
	virtual ~mcCullableType();                           // 0x00517810
	virtual void Load(const char *folder, const char *name, const char *extension);	// 0x00517480
	virtual void Draw(int pass);                         // 0x00517490, all that are shown
	virtual const Vector3 &GetCenter() { return Center; }	// 0x004E35F0
	virtual float GetRadius() { return 0.0f; }           // 0x004E3600

	void AddRef() { RefCount++; }
	int Release();                                       // 0x00517400
	void SetName(const char *name);                      // 0x00517420
	bool IsShown(const mcCullable *cullable) const;      // 0x00517450
	void Show(mcCullable *cullable);                     // 0x00517840
	void Hide(mcCullable *cullable);                     // 0x00517870
	void HideAll();                                      // 0x00517A00

	int RefCount;                                        // +0x04
	mcCullableType *PreviousActive;                      // +0x08, the list of the types that something is shown of
	mcCullableType *NextActive;                          // +0x0C
	mcCullable *First;                                   // +0x10, of what is shown
	char *Name;                                          // +0x14
	mcCullableType *Next;                                // +0x18
	mcCullableManager *Manager;                          // +0x1C
	Vector3 Center;                                      // +0x20

private:
	void Activate();                                     // 0x00517550
	void Deactivate();                                   // 0x00517590
};

// Has the list of everything of one kind that is shown. The managers are in a list too, by their priority.
class mcCullableManager {
public:
	mcCullableManager();                                 // 0x00516F30
	virtual mcCullableType *Get(const char *folder, const char *name, const char *extension) = 0;
	virtual ~mcCullableManager();                        // 0x00517600
	virtual void Begin(int pass) = 0;
	virtual void End(int pass) = 0;
	virtual void Draw(int pass);                         // 0x005170B0

	mcCullableType *Find(const char *name);              // 0x00516FD0, and adds a reference
	void Load(mcCullableType *type, const char *folder, const char *name, const char *extension);	// 0x00517A30, and adds it to the types

	// Some of the passes, a guess. The others are 2, 4, 0x20, 0x40 and 0x80.
	enum { PASS_REFLECTION = 1, PASS_ENVMAP = 8, PASS_SHADOW = 0x10, PASS_END = 0x200 };

	void AddType(mcCullableType *type);                  // 0x00517040
	void RemoveType(mcCullableType *type);               // 0x00517050

	static void Add(mcCullableManager *manager);         // 0x005170E0
	static void Remove(mcCullableManager *manager);      // 0x00517140
	static void SetDefaultState();                       // 0x00517180
	static void DrawAll();                               // 0x00517660

	mcCullableManager *Next;                             // +0x04
	mcCullableType *Types;                               // +0x08
	bool Enabled;                                        // +0x0C
	mcCullableType *FirstActive;                         // +0x10
	bool Unknown14;                                      // +0x14
	bool Unknown15;                                      // +0x15
	int Priority;                                        // +0x18, the lowest is drawn first
	int Passes;                                          // +0x1C, in which it draws something
	float LodDistance;                                   // +0x20, from here on the simple model is enough

private:
	static mcCullableManager *Managers;                  // 0x006C2610
	static int NumManagers;                              // 0x006C2614
	static gfxTexture *GlowTarget;                       // 0x006C2620, a guess
	static gfxTexture *BlurTarget;                       // 0x006C2628, a guess
};

// There is one of each class, as long as someone needs it.
template <class T> class mcCullableManagerOf : public mcCullableManager {
public:
	mcCullableManagerOf(int passes, int priority, float distance)
	{
		NumUsers = 1;
		Passes = passes;
		Priority = priority;
		LodDistance = distance;
	}

	static T *Acquire()
	{
		if (!Instance) {
#line 121 "..\\mclevel/cullable.h"
			Instance = NEW T;
			Add(Instance);
		} else {
			NumUsers++;
		}
		return Instance;
	}

	static T *GetInstance() { return Instance; }

	static void Free()
	{
		if (--NumUsers == 0) {
			delete Instance;
			Instance = 0;
		}
	}

private:
	static int NumUsers;
	static T *Instance;
};

template <class T> int mcCullableManagerOf<T>::NumUsers;
template <class T> T *mcCullableManagerOf<T>::Instance;

// A bit for each view. Our name.
struct mcViewBits {
	unsigned char Bits;

	bool IsSet(int view) const { return (Bits & 1 << view) != 0; }
	void Set(int view) { Bits |= 1 << view; }
	void Clear(int view) { Bits &= ~(1 << view); }
	void Reset() { Bits = 0; }
};

// Something that is drawn where it can be seen. The type has a list of all that are shown.
class mcCullable {
public:
	mcCullable();
	virtual ~mcCullable();
	virtual void Draw(int pass) = 0;                     // passes are single bits
	virtual const Vector3 &GetPosition();                // 0x00517200, a guess: the same code as GetCenter
	virtual const Vector3 &GetCenter();                  // 0x00517200, that of the type
	virtual float GetRadius();                           // 0x00517210, that of the type
	virtual void DrawSphere();                           // 0x005178F0, for debugging
	virtual void UpdateLod();                            // 0x00517220

	enum { VISIBLE = 1, NEAR_CAMERA = 2 };	// what GetVisibility returns

	bool IsInView();                                     // 0x005172C0
	int GetVisibility(float distance);                   // 0x00517340
	bool IsShown() const;                                // 0x005177F0
	void Unlink();                                       // 0x004BA580, the linker merged it with others. Our name.
	void Show();                                         // 0x005178D0
	void Hide();                                         // 0x005178E0
	void SetVisible(bool visible);                       // 0x00517A70

	mcViewBits InViews;                                  // +0x04, a bit for each view that mcPVS has it in
	char Lod;                                            // +0x05, 0 is the best one
	mcCullableType *Type;                                // +0x08
	mcCullable *Next;                                    // +0x0C, in the list of the type
	mcCullable *Previous;                                // +0x10
};

#endif
