// The original name of this file is not known. The code lies behind CameraMan.cpp and has its own data in the exe.
#include "mcgame/moviedirector.h"

#include "core/output.h"
#include "data/random.h"
#include "mcai/railnetwork.h"
#include "mcgame/car.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "vector/mathutil.h"
#include "mcai/trafficcontrol.h"
#include "mcai/trafficlight.h"


// 0x00472DF0
bool mcMovieDirector::ValidateDollyParam(mcCameraDolly &dolly, const Vector3 &position)
{
	Vector3 start = dolly.Start;
	Vector3 end;
	end.AddScaled(dolly.Start, dolly.Direction, dolly.Length);
	Vector3 middle;
	middle.AddScaled(dolly.Start, dolly.Direction, dolly.Length * 0.5f);
	Vector3 probedStart;
	ProbeCamera(Car, probedStart, middle, start);
	Vector3 probedEnd;
	ProbeCamera(Car, probedEnd, middle, end);
	dolly.Set(probedStart, probedEnd);

	dolly.Update(position, 0.0f);
	float part = dolly.Position;
	if (part < 0.0f)
		part = 0.0f;
	else if (part > 1.0f)
		part = 1.0f;
	Vector3 point;
	point.AddScaled(dolly.Start, dolly.Direction, part * dolly.Length);
	float height = dolly.GetHeight(point.FlatDist(position));
	point.y += height;
	if (CanSeeCar(point))
		return true;
	Warningf("ValidateDollyParam . the camera cant see the target , so did not select it");
	return false;
}

// 0x00472F70
bool mcMovieDirector::FormSideDolly(Vector3 direction, mcCameraDolly &dolly)
{
	Vector3 center = Car->Matrix.d;
	center.y += 1.0f;
	Vector3 side;
	side.AddScaled(center, direction, Timer.SideDist);
	Vector3 start;
	ProbeLargeCamera(Car, start, center, side);

	Vector3 back = center;
	back.AddScaled(Car->Matrix.c, -Timer.BackDist);
	Vector3 backGoal;
	backGoal.AddScaled(back, direction, Timer.SideDist);
	Vector3 backSide;
	ProbeLargeCamera(Car, backSide, back, backGoal);

	Vector3 dollyStart = start;
	Vector3 dollyEnd;
	ProbeCamera(Car, dollyEnd, start, backSide);
	dolly.Set(dollyStart, dollyEnd);
	return true;
}

// 0x004730D0
bool mcMovieDirector::FormRoadDolly(int road, mcCameraDolly &dolly)
{
	int index = RAILNETWORK->GetRoad(road)->FindLongestRail();
	if (index != 0xffff) {
		aiRail *rail = RAILNETWORK->GetRail(index);
		aiRailNode *startNode = RAILNETWORK->GetNode(rail->StartNode);
		aiRailNode *endNode = RAILNETWORK->GetNode(rail->EndNode);
		Vector3 start = startNode->Position;
		Vector3 end = endNode->Position;
		start.y += CameraHeight;
		end.y += CameraHeight;
		dolly.Set(start, end);
		return true;
	}
	return false;
}

// 0x00473180
bool mcMovieDirector::FormProbedCameraPosition(Vector3 &position)
{
	Vector3 center = Car->Matrix.d;
	center.y += 1.0f;
	Vector3 goal;
	goal.Zero();
	goal.Scale(Car->Matrix.c, -Timer.SideDist);
	goal.y += 4.0f;
	goal.Add(center);
	Vector3 probed;
	ProbeLargeCamera(Car, probed, center, goal);
	position = probed;
	position.Print(" got a FormProbedCameraPosition", true);
	return true;
}


// 0x00473250
bool mcMovieDirector::FormRoadEllipsoidCamera(int road, mcCameraEllipsoid &ellipsoid)
{
	aiRoad *r = RAILNETWORK->GetRoad(road);
	int longest = r->FindLongestRail();
	if (longest == 0xffff)
		return false;
	aiRail *rail = RAILNETWORK->GetRail(longest);
	float height = (RAILNETWORK->Nodes[rail->EndNode].Position.y + RAILNETWORK->Nodes[rail->StartNode].Position.y) * 0.5f;
	Vector3 center(r->Center.x, height, r->Center.y);
	aiRouter *router = RAILNETWORK->Router;
	unsigned short closest = router->FindRail(center, FLT_MAX);
	if (closest == 0xffff) {
		Warningf("FormRoadEllipsoidCamera :: cnClosestRail could not be found");
		return false;
	}
	float radius = Min(RAILNETWORK->GetRail(closest)->Length * 0.1f, EllipsoidRadius);
	Vector3 position = center;
	position.y += CameraHeight;
	Vector3 goal = position;
	goal.y += ellipsoid.Height;
	Vector3 probed;
	ProbeLargeCamera(Car, probed, position, goal);
	if (probed.y < position.y)
		return false;
	ellipsoid.Radius = radius;
	ellipsoid.Height = probed.y - position.y;
	ellipsoid.Center = position;
	return true;
}

// 0x004733D0
bool mcMovieDirector::FormFreeEllipsoidCamera(int road, mcCameraEllipsoid &ellipsoid)
{
	Vector3 center = Car->Matrix.d;
	center.y += CameraHeight;
	Vector3 goal;
	goal.AddScaled(center, Car->Matrix.c, EllipsoidRadius * -2.0f);
	Vector3 probed;
	ProbeLargeCamera(Car, probed, center, goal);
	Vector3 middle = probed + center;
	middle.Scale(0.5f);
	float radius = middle.Dist(center);
	if (radius < EllipsoidRadius * 0.6f) {
		Warningf(" The Ellipsoid camera is too small - So rejected");
		return false;
	}
	Vector3 top = middle;
	top.y += ellipsoid.Height;
	Vector3 probedTop;
	ProbeLargeCamera(Car, probedTop, middle, top);
	if (probedTop.y < middle.y)
		return false;
	ellipsoid.Radius = radius;
	ellipsoid.Height = probedTop.y - middle.y;
	ellipsoid.Center = middle;
	return true;
}


// 0x00473570
bool mcMovieDirector::FormIntersectionDolly(int road, mcCameraDolly &dolly)
{
	short index = RAILNETWORK->RoadControls[(unsigned short)road];
	if (index != 0xff) {
		aiTrafficControl *group = RAILNETWORK->GetTrafficControl(index);
		short count = group->Count;
		if (count > 1) {
			int i = LocalRandom.irand() % count;
			short firstIndex = group->Indices[i];
			short secondIndex = group->Indices[(i + 1) % count];
			aiTrafficLight *first = RAILNETWORK->GetTrafficLight(firstIndex);
			aiTrafficLight *second = RAILNETWORK->GetTrafficLight(secondIndex);
			if (!(first->State & aiTrafficLight::FLAG_STOP_SIGN) && !(second->State & aiTrafficLight::FLAG_STOP_SIGN)) {
				Matrix34 from;
				first->GetGlowMatrix(from, FirstPart);
				Matrix34 to;
				second->GetGlowMatrix(to, FirstPart);
				Vector3 offset;
				offset.Subtract(to.d, from.d);
				float margin = LargeCameraRadius / to.d.Dist(from.d);
				Vector3 start;
				start.AddScaled(from.d, offset, margin);
				Vector3 end;
				end.AddScaled(from.d, offset, 1.0f - margin);
				dolly.Set(start, end);
				return true;
			}
		}
	}
	return FormRoadDolly(road, dolly);
}

// 0x00473750
bool mcMovieDirector::FormPointCamera(int road, Vector3 &position, const Vector3 &target)
{
	return FormProbedCameraPosition(position);
}

// 0x00473760
bool mcMovieDirector::FormEllipsoidCamera(int road, mcCameraEllipsoid &ellipsoid)
{
	ellipsoid.Probed = false;
	if (road != 0xffff && FormRoadEllipsoidCamera(road, ellipsoid))
		return true;
	return FormFreeEllipsoidCamera(road, ellipsoid);
}

// 0x004737A0
bool mcMovieDirector::FindLargestSphere(Vector3 &position, float &radius)
{
	position = Car->Matrix.d;
	position.y += 1.0f;
	bool found = false;
	for (int size = 12; size <= 50; size += 5) {
		float r = size;
		phIntersection intersection;
		if (PHLEVEL->TestSphere(position, r, &intersection, Car, 0x10009))
			break;
		radius = r;
		found = true;
	}
	if (found)
		Displayf("Found Largest Sphere %f", radius);
	return found;
}

// 0x00473860
bool mcMovieDirector::FormAnyRoadDolly(int road, mcCameraDolly &dolly)
{
	switch (RAILNETWORK->GetRoad(road)->Type) {
	case aiRoad::TYPE_INTERSECTION:
		return FormIntersectionDolly(road, dolly);
	case aiRoad::TYPE_FREEWAY:
		return FormRoadDolly(road, dolly);
	default:
		{
			aiRoad *r = RAILNETWORK->GetRoad(road);
			int count = r->NumPoints[0];
			if (!(count & 1)) {
				Vector3 end = r->Points[0][count / 2].Position;
				end.y += PointHeight;
				dolly.Set(Shot.Position, end);
				return true;
			}
			return FormRoadDolly(road, dolly);
		}
	}
}

// 0x00473930
bool mcMovieDirector::FormDollyCamera(int road, mcCameraDolly &dolly)
{
	if (road != 0xffff) {
		if (RAILNETWORK->GetRoad(road)->Type != aiRoad::TYPE_RAILROAD) {
			if (FormAnyRoadDolly(road, dolly) && ValidateDollyParam(dolly, Car->Matrix.d))
				return true;
		} else {
			Displayf(" Since its a rail road we skip tRoad Based Dolly");
		}
	}

	mcCameraDolly left;
	bool leftFormed = FormSideDolly(Car->Matrix.a, left);
	bool leftGood = ValidateDollyParam(left, Car->Matrix.d);
	leftGood &= leftFormed;
	mcCameraDolly right;
	Vector3 direction = -Car->Matrix.a;
	bool rightFormed = FormSideDolly(direction, right);
	bool rightGood = ValidateDollyParam(right, Car->Matrix.d);
	rightGood &= rightFormed;
	if (!leftGood && !rightGood)
		return false;
	bool useLeft = leftGood;
	if (leftGood && rightGood)
		useLeft = left.Length > right.Length;
	dolly = useLeft ? left : right;
	if (useLeft)
		Displayf(" CHOSE LEFT DOLLY ");
	else
		Displayf(" RIGH DOLLY CHOSEN");
	return true;
}
