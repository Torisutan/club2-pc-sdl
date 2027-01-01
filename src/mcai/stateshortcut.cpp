// "Shortcut Drive" is what GetName returns. The file name and the other names are ours.
#include "mcai/state.h"
#include "mcai/brain.h"
#include "mcai/shortcut.h"


// 0x004C11C0
void aiStateShortcut::Restart()
{
	Point = 0;
	AtEnd = false;
}

// 0x004C11D0
void aiStateShortcut::Enter()
{
	aiState::Enter();
	Point = 0;
}

// 0x004C11F0
void aiStateShortcut::FUN_004c11f0()
{
	if (Shortcut)
		Point = Shortcut->NumPoints;
	AtEnd = true;
}

// 0x004C1210
void aiStateShortcut::Advance()
{
	if (Shortcut && Point < Shortcut->NumPoints) {
		const aiShortcutPoint &point = Shortcut->Points[Point];
		Vector3 center;
		center.x = point.Position.x;
		center.z = point.Position.y;
		if (Brain->GetPosition().FlatDist2(center) < point.Radius * point.Radius)
			Point++;
	}
}

// 0x004C1280
aiStateShortcut::aiStateShortcut(aiBrain *brain, aiShortcut *shortcut) : aiState(brain)
{
	Shortcut = shortcut;
	Restart();
}

// 0x004C12B0
const char *aiStateShortcut::GetName()
{
	return "Shortcut Drive";
}

// 0x004C12C0
bool aiStateShortcut::GetGoal(Vector3 &position, Vector3 &direction, float &speed)
{
	return false;
}

// 0x004C12D0
bool aiStateShortcut::GetSpheres(aiSteerSpheres &spheres, float &speed)
{
	Advance();
	if (Shortcut && Point < Shortcut->NumPoints) {
		const aiShortcutPoint &point = Shortcut->Points[Point];
		spheres.Next[0].Set(point.Position, point.Radius, point.Speed, false, 2);
		spheres.NumNext = 1;
		if (Point > 0) {
			const aiShortcutPoint &last = Shortcut->Points[Point - 1];
			spheres.HasLast = true;
			spheres.Last.Set(last.Position, last.Radius, last.Speed, false, 2);
		}
		if (Point < Shortcut->NumPoints - 1) {
			const aiShortcutPoint &next = Shortcut->Points[Point + 1];
			spheres.Next[1].Set(next.Position, next.Radius, next.Speed, false, 2);
			spheres.NumNext = 2;
		}
		speed = point.Speed;
		return true;
	}
	AtEnd = true;
	return false;
}
