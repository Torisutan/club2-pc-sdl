// The file names Train.cpp and TrainSegment.cpp are in the exe, and so are mcTrainController and mcTrainBuilder; the other names are ours.
#ifndef MCAI_TRAIN_H
#define MCAI_TRAIN_H

#include "atl/array.h"
#include "mcai/railnetwork.h"
#include "mcai/traintype.h"
#include "mclevel/cullable.h"
#include "ph/inst.h"
#include "vector/matrix34.h"

class mcTrainController;
class mcTrainTrack;
class snd3DControl;

// A carriage as the physics sees it.
class mcTrainInst : public phInstBreakable {
public:
	mcTrainInst();                                       // 0x004F75A0

	virtual int GetType() const;                         // 0x004F75F0
	virtual const Matrix34 &GetMatrix() const;           // 0x004F7640, that of the last frame
	virtual void GetLocalVelocity(const Vector3 &position, Vector3 &velocity) const;	// 0x004F7610
	virtual float Virtual20() const;                     // 0x004F7600
	virtual bool Break(phImpact *, phLevel *, phBreakResult &) { return false; }

	Matrix34 LastMatrix;                                 // +0x50
	Vector3 Velocity;                                    // +0x80
};

// A carriage.
class mcTrainSegment : public mcCullable, public aiObstacle {
public:
	mcTrainSegment();                                    // 0x004F6FB0
	virtual ~mcTrainSegment();                           // 0x004F7670

	virtual void Draw(int pass);                         // 0x004F7210
	virtual const Vector3 &GetPosition();                // 0x004F6FF0
	virtual const Vector3 &GetCenter();                  // 0x004F7000
	virtual float GetRadius();                           // 0x004F7010

	virtual const Matrix34 &GetObstacleMatrix() { return Matrix; }
	virtual const Vector3 &GetVelocity();                // 0x004F7550
	virtual float GetSize(Vector2 &size);                // 0x004F7560
	virtual int Virtual14();                             // 0x004F7020

	void Init(mcTrainType *type);                        // 0x004F76A0
	void Shutdown();                                     // 0x004F7140
	void Reset();                                        // 0x004F77B0
	void Update();                                       // 0x004F71A0
	void SetSound(const char *name);                     // 0x004F74A0
	void SetSoundSpeed(float speed);                     // 0x004F7500
	void SetVelocity(const Vector3 &velocity);           // 0x004F7530
	float GetSpace();                                    // 0x004F7180, what it needs on the track
	void DrawDebug();                                    // empty, one of many at 0x005C3560

	mcTrainInst *Inst;                                   // +0x24
	mcTrainType *TrainType;                              // +0x28
	snd3DControl *Sound;                                 // +0x2C
	float HalfLength;                                    // +0x30
	Matrix34 Matrix;                                     // +0x34, of the middle; Inst has that of the front
	bool ReverseDraw;                                    // +0x64

private:
	void AddToLevel();                                   // 0x004F70B0
	void RemoveFromLevel();                              // 0x004F7100
	void UpdateMatrix();                                 // 0x004F7030
};

class mcTrain {
public:
	mcTrain();                                           // 0x004F78D0
	virtual ~mcTrain();                                  // 0x004F7A80

	void Init(int numSegments, mcTrainTrack *track);     // 0x004F7AB0
	void Shutdown();                                     // 0x004F7A20
	void Reset();                                        // 0x004F7900
	void Update();                                       // 0x004F7940
	void DrawDebug();                                    // 0x004F7860
	void Show();                                         // 0x004F7830
	void UpdateSegments();                               // 0x004F78A0

	void SetPosition(const Vector3 &position);           // 0x004F77C0
	void SetSpeed(float speed);                          // 0x004F77F0
	void Set(const Vector3 &position, float speed);      // 0x004F7810

	mcTrainSegment *GetSegment(int index);               // 0x004F5A70, merged with aiAmbientTable::GetEntry
	int GetNumSegments() const { return Segments.GetCount(); }

	atArray<mcTrainSegment> Segments;                    // +0x04
	mcTrainController *Controller;                       // +0x0C
	Vector3 Position;                                    // +0x10, where it starts
	float Speed;                                         // +0x1C
};

#endif
