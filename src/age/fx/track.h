// Tire tracks on the ground. lvlTrackManager with its Init, Reset, Update, Draw and AddVertex is in the Midtown Madness 2 linker
// map (track.obj) and its members come from OpenMM2, code/midtown2/lvl/lvltrackmanager.h (GPL-3.0). The other names are ours.
#ifndef FX_TRACK_H
#define FX_TRACK_H

#include "vector/vector3.h"

class Matrix34;
class gfxTexture;

enum lvlTrackType { lvlTrackNone, lvlTrackTire, lvlTrackTypeCount };

void lvlLoadTrackTextures();
void lvlFreeTrackTextures();

struct lvlTrackVertex {
	Vector3 Left;                                        // +0x00
	Vector3 Right;                                       // +0x0C
	gfxTexture *Texture;                                 // +0x18
	float TexCoord;                                      // +0x1C, 0 at the start of a track
};

// The tracks of one wheel, in a ring of vertices.
class lvlTrackManager {
public:
	enum { MaxSegments = 512 };

	lvlTrackManager();
	~lvlTrackManager();

	void Init(const Matrix34 &matrix, float wheelWidth, int maxVertices);	// matrix is not used
	void SetWheelWidth(float width);                     // our name
	void Reset();
	void Update(const Vector3 &position, const Vector3 &normal, lvlTrackType type);
	void Draw();

private:
	void AddVertex(lvlTrackType type, float texCoord, const Vector3 &left, const Vector3 &right);
	float DrawStrip(int index, int count, float fade, float step);

	int Mask;                                            // +0x00, the number of vertices - 1
	int Head;                                            // +0x04
	int Tail;                                            // +0x08
	float HalfWheelWidth;                                // +0x0C
	float OneDivWheelWidth;                              // +0x10
	lvlTrackVertex *Vertices;                            // +0x14
	lvlTrackType Type;                                   // +0x18
	Vector3 LastPosition;                                // +0x1C
	Vector3 Direction;                                   // +0x28
	Vector3 StartLeft;                                   // +0x34
	Vector3 StartRight;                                  // +0x40
	int SegmentCount;                                    // +0x4C
	bool Starting;                                       // +0x50
	bool Continued;                                      // +0x51, the track goes on from StartLeft and StartRight
	int Unknown54;
	bool Unknown58;
};

class lvlTrackManagerList {
public:
	lvlTrackManagerList(int size);
	~lvlTrackManagerList();

	void Add(lvlTrackManager *track);                    // 0x00579050, merged by LINK with fxParticlesMgr::Add
	void Remove(lvlTrackManager *track);                 // 0x00577F90, merged by LINK with fxParticlesMgr::Remove
	void Draw();

	static lvlTrackManagerList *Instance;

private:
	lvlTrackManager **List;                              // +0x00
	unsigned short Size;                                 // +0x04
	unsigned short Count;                                // +0x06
};

#endif
