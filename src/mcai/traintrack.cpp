// All names are ours, and so is the name of the file.
#include "mcai/traincontroller.h"

#include "mcai/railnetwork.h"

#include <float.h>


// 0x004F97A0
mcTrackPosition::mcTrackPosition()
{
	Piece = 0;
	Part = 0.0f;
	InvLength = 1.0f;
}

// 0x004F97C0
void mcTrackPosition::Set(mcTrackPiece *piece, float part)
{
	Piece = piece;
	RAILNETWORK->GetCurve(Piece->Rail, CurveA, CurveB);
	InvLength = 1.0f / (Piece->Rail->Length * 0.1f);
	Part = part;
}

// 0x004F9810
void mcTrackPosition::GetPosition(float part, Vector3 &position) const
{
	const aiRailNode *node = RAILNETWORK->GetNode(Piece->Rail->StartNode);
	position.x = ((CurveA.x * part + CurveB.x) * part + node->Direction.x * Piece->Rail->Length * 0.1f) * part + node->Position.x;
	position.y = ((CurveA.y * part + CurveB.y) * part + node->Direction.y * Piece->Rail->Length * 0.1f) * part + node->Position.y;
	position.z = ((CurveA.z * part + CurveB.z) * part + node->Direction.z * Piece->Rail->Length * 0.1f) * part + node->Position.z;
}

// 0x004F98D0
int mcTrackPosition::Move(float distance)
{
	float part = distance * InvLength + Part;
	Part = part;
	if (part > 1.0f) {
		if (Piece->Next) {
			Piece = Piece->Next;
			float rest = (part - 1.0f) / InvLength;
			InvLength = 1.0f / (Piece->Rail->Length * 0.1f);
			Part = InvLength * rest;
			RAILNETWORK->GetCurve(Piece->Rail, CurveA, CurveB);
			return Piece->Next ? MOVE_NEXT : MOVE_LAST;
		}
		Part = 1.0f;
		return MOVE_END;
	}
	if (part < 0.0f) {
		if (Piece->Previous) {
			Piece = Piece->Previous;
			float rest = part / InvLength;
			InvLength = 1.0f / (Piece->Rail->Length * 0.1f);
			Part = InvLength * rest + 1.0f;
			RAILNETWORK->GetCurve(Piece->Rail, CurveA, CurveB);
			return Piece->Previous ? MOVE_NEXT : MOVE_LAST;
		}
		Part = 0.0f;
		return MOVE_END;
	}
	return MOVE_SAME;
}

// 0x004F9A00
void mcTrackPosition::GetPosition(Vector3 &position) const
{
	GetPosition(Part, position);
}

// 0x004F9A10
void mcTrackPiece::Set(aiRail *rail, mcTrackPiece *previous, mcTrackPiece *next)
{
	Rail = rail;
	Previous = previous;
	Next = next;
}

// 0x004F9A30
const Vector3 &mcTrackPiece::GetStart() const
{
	return RAILNETWORK->GetNode(Rail->StartNode)->Position;
}

// 0x004F9A50
const Vector3 &mcTrackPiece::GetEnd() const
{
	return RAILNETWORK->GetNode(Rail->EndNode)->Position;
}

// 0x004F9A70
aiRail *GetNextRail(const aiRail *rail)
{
	unsigned short count = 0;
	aiRail *rails = RAILNETWORK->GetRails(rail->EndNode, count);
	return count > 0 ? rails : 0;
}

// 0x004E5AD0, merged with others
void mcTrackPiece::Reset()
{
	Rail = 0;
	Previous = 0;
	Next = 0;
}

// 0x004F9AB0
mcTrackPiece::mcTrackPiece()
{
	Reset();
}

// 0x004F9AC0
mcTrackPiece *mcTrainTrack::GetPiece(int index)
{
	return &Pieces[index];
}

// 0x004F9AD0
aiRail *mcTrainTrack::GetRail(int index)
{
	return GetPiece(index)->Rail;
}

// 0x004F9AE0
int mcTrainTrack::FindNearest(const Vector3 &position)
{
	float nearest = FLT_MAX;
	int result = Pieces.GetCount() - 1;
	for (int i = 0; i < Pieces.GetCount(); i++) {
		aiRail *rail = GetRail(i);
		aiRailNode *start = RAILNETWORK->GetNode(rail->StartNode);
		aiRailNode *end = RAILNETWORK->GetNode(rail->EndNode);
		float distance = FindLineDistance(start->Position, end->Position, position, true, true);
		if (distance <= nearest) {
			nearest = distance;
			result = i;
		}
	}
	return result;
}

// 0x004F9C00
void mcTrainTrack::Init(aiRail *first)
{
	int count = 0;
	aiRail *rail = first;
	do {
		count++;
		rail = GetNextRail(rail);
	} while (rail && first != rail);
	Pieces.SetCount(count);

	mcTrackPiece *previous = 0;
	int i = 0;
	rail = first;
	do {
		mcTrackPiece *next = 0;
		if (i < count - 1)
			next = &Pieces[i + 1];
		Pieces[i].Set(rail, previous, next);
		previous = &Pieces[i];
		rail = GetNextRail(rail);
		i++;
	} while (rail && first != rail);
}
