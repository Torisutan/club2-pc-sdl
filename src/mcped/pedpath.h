// The file name and all names are ours.
#ifndef MCPED_PEDPATH_H
#define MCPED_PEDPATH_H

#include "vector/vector3.h"

struct mcControlledPed;

// The way that a race gives a person, from one node to the next.
class mcPedPath {
public:
	mcPedPath();

	void Init(const mcControlledPed *controlled);
	void Reset();
	bool Advance();                                      // false if the last node was reached
	bool IsRoute() const;                                // more than just the start and a place to look at
	bool IsAtEnd() const;
	bool CanRecover() const;                             // it gets up and goes on after it had to jump
	int GetNode() const;                                 // the index of the next one

	// Where it starts.
	void SetPosition(const Vector3 &position);
	const Vector3 &GetPosition() const;
	void SetDirection(const Vector3 &direction);
	const Vector3 &GetDirection() const;
	float GetStartTime() const;
	int GetStartState() const;

	// Of the next node.
	const Vector3 &GetNodePosition() const;
	const Vector3 &GetNodeDirection() const;
	float GetNodeTime() const;
	int GetNodeState() const;                            // a state of mcPedBrain

private:
	const mcControlledPed *Controlled;                   // +0x00
	int Node;                                            // +0x04
	Vector3 Position;                                    // +0x08
	Vector3 Direction;                                   // +0x14
};

#endif
