// The file name is ours: the code is between the brain and the models in the exe. For the names see the header.
#include "mcped/pedpath.h"

#include "mcgame/racepeds.h"


// 0x00546C20
mcPedPath::mcPedPath()
{
	Controlled = 0;
	Node = 1;
	Position.Set(0.0f, 0.0f, 0.0f);
	Direction.Set(0.0f, 0.0f, 0.0f);
}

// 0x00546C40
void mcPedPath::Init(const mcControlledPed *controlled)
{
	Controlled = controlled;
	Reset();
	Position.Set(controlled->Nodes[0].Position);
	Direction.Set(controlled->Nodes[0].Direction);
}

// 0x00546C80
void mcPedPath::Reset()
{
	// The original took the second node of a path that has only one too.
	Node = Controlled->NumNodes > 1 ? 1 : 0;
}

// 0x00546C90
bool mcPedPath::Advance()
{
	bool found = true;
	Node++;
	if (Node > Controlled->NumNodes - 1) {
		if (Controlled->Loop) {
			Node = Controlled->NumNodes > 2 ? 1 : 0;
		} else {
			Node = Controlled->NumNodes;
			found = false;
		}
	}
	return found;
}

// 0x00546CD0
bool mcPedPath::IsRoute() const
{
	return Controlled->NumNodes > 2;
}

// 0x00546CE0
bool mcPedPath::IsAtEnd() const
{
	bool atEnd = false;
	if (Controlled->NumNodes > 2 && Node == Controlled->NumNodes)
		atEnd = true;
	return atEnd;
}

// 0x00546D00
bool mcPedPath::CanRecover() const
{
	return Controlled->Recover;
}

// 0x00546D10
void mcPedPath::SetPosition(const Vector3 &position)
{
	Position.Set(position);
}

// 0x005D3E30
int mcPedPath::GetNode() const
{
	return Node;
}

// 0x00546D30
const Vector3 &mcPedPath::GetPosition() const
{
	return Position;
}

// 0x00546D40
void mcPedPath::SetDirection(const Vector3 &direction)
{
	Direction.Set(direction);
}

// 0x00546D60
const Vector3 &mcPedPath::GetDirection() const
{
	return Direction;
}

// 0x00546D70
float mcPedPath::GetStartTime() const
{
	return Controlled->Nodes[0].IdleTime;
}

// 0x00546D80
int mcPedPath::GetStartState() const
{
	return Controlled->Nodes[0].IdleAnim;
}

// 0x00546D90
const Vector3 &mcPedPath::GetNodePosition() const
{
	return Controlled->Nodes[Node].Position;
}

// 0x00546DA0
const Vector3 &mcPedPath::GetNodeDirection() const
{
	return Controlled->Nodes[Node].Direction;
}

// 0x00546DB0
float mcPedPath::GetNodeTime() const
{
	return Controlled->Nodes[Node].IdleTime;
}

// 0x00546DC0
int mcPedPath::GetNodeState() const
{
	return Controlled->Nodes[Node].IdleAnim;
}
