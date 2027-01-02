// The file name is ambientvehicle.cpp. The names are ours. Only what other files use is declared.
#ifndef MCAI_AMBIENTVEHICLE_H
#define MCAI_AMBIENTVEHICLE_H

#include "atl/array.h"
#include "data/fileio.h"
#include "mcai/railmerge.h"
#include "mcai/railnetwork.h"
#include "mclevel/cullable.h"
#include "fx/track.h"
#include "ph/archetype.h"
#include "ph/collider.h"
#include "ph/inst.h"
#include "ph/material.h"
#include "ph/sleep.h"
#include "vector/matrix34.h"
#include "vector/vector4.h"
#include "vehicle/trailerjoint.h"

class aiAmbientVehicle;
class aiRaceVehicle;
class phImpact;
class phIntersection;
class phLevel;

class aiAmbientCollider;
class gfxModel;
class gfxTexture;
class mcImpactSound;
class phPolygon;

// The trailer of a truck, with the hitch.
class aiAmbientTrailer {
public:
	aiAmbientTrailer();                                  // 0x004F8C30
	~aiAmbientTrailer();                                 // 0x004F8B90

	void SetWholeArchetype(phArchetype *archetype);      // 0x004F8BF0

	dgTrailerJoint Joint;                                // +0x000
	aiAmbientCollider *Collider;                         // +0x0D0
	float MassShare;                                     // +0x0D4, of the whole truck
	phArchetypePhys TractorArchetype;                    // +0x0D8, once the two parts move by themselves
	phArchetypePhys Archetype;                           // +0x118
	phInst Inst;                                         // +0x158
	phArchetype *WholeArchetype;                         // +0x198, of both parts together
};

// A wheel of a vehicle that moves like an object.
class aiAmbientWheel {
public:
	aiAmbientWheel();                                    // 0x004F8730

	void Init(phInertialCS *inertialCS, aiAmbientVehicle *vehicle);	// 0x004F8750
	void Update(const phIntersection &hit, const Vector3 &start, bool steers, bool trailer);	// 0x004F8770, start is the top of the suspension

	phInertialCS *InertialCS;                            // +0x00
	aiAmbientVehicle *Vehicle;                           // +0x04
	float Compression;                                   // +0x08, of the suspension
	float Stretch;                                       // +0x0C, of the tire
	bool IsSkidding;                                     // +0x10
	bool IsUnused;                                       // +0x11, a guess
};

// What makes a vehicle move like an object. There are a few of them for all vehicles.
class aiAmbientCollider : public phCollider {
public:
	enum { NumColliders = 8, MaxWheels = 10 };

	aiAmbientCollider();                                 // 0x004EA7A0
	virtual ~aiAmbientCollider();                        // 0x004EA840
	virtual void MoveByPush();                           // 0x004E99C0

	static void ClearFree();                             // 0x004E98E0
	static void Create();                                // 0x004EA890
	static void Destroy();                               // 0x004E98F0
	static void ResetAll();                              // 0x004EA9D0
	static aiAmbientCollider *GetFree();                 // 0x004EA780, 0 if there is none

	void Attach(aiAmbientVehicle *vehicle);              // 0x004EAA00
	void Detach();                                       // 0x004EAB80
	// The two parts of a truck.
	void AttachTractor(aiAmbientVehicle *vehicle);       // 0x004EABB0
	void DetachTractor();                                // 0x004EAE40
	void AttachTrailer(aiAmbientVehicle *vehicle);       // 0x004EAE90
	void DetachTrailer();                                // 0x004EB190

	int GetNumUnusedWheels() const;                      // 0x004E9970
	bool IsTrailerWheel(int index) const;
	float GetCompression(int wheel) const { return Wheels[wheel].Compression; }
	bool IsSkidding(int numWheels) const
	{
		for (int i = 0; i < numWheels; i++) {
			if (Wheels[i].IsSkidding)
				return true;
		}
		return false;
	}

	aiAmbientVehicle *Vehicle;                           // +0x078
	aiAmbientWheel Wheels[MaxWheels];                    // +0x07C
	phJointedInertialCS OwnInertialCS;                   // +0x144
	phSleep OwnSleep;                                    // +0x2F4
	float Time;                                          // +0x340, how long it moves this vehicle
	unsigned char FramesToSend;                          // +0x344, counts up to the frame that sends the position
	lvlTrackManager Tracks[MaxWheels];                   // +0x348
	aiAmbientCollider *Next;                             // +0x6E0, in the list of the free ones
	aiAmbientCollider *Previous;                         // +0x6E4

private:
	void AddToFree();                                    // 0x004EA700
	void RemoveFromFree();                               // 0x004EA730

	static aiAmbientCollider *FirstFree;                 // 0x006994F8
	static aiAmbientCollider *Colliders;                 // 0x006994FC
};

// Vehicles of a kind that do not drive now.
class aiAmbientVehicleList {
public:
	void Add(aiAmbientVehicle *vehicle);                 // 0x004EFC10
	void Remove(aiAmbientVehicle *vehicle);              // 0x004EFBC0
	aiAmbientVehicle *Find(aiAmbientVehicle *vehicle);   // 0x004E64B0

	aiAmbientVehicle *GetLast() { return Vehicles.GetCount() > 0 ? Vehicles.Last() : 0; }

	atArray<aiAmbientVehicle *> Vehicles;
};

class aiAmbientVehicleLists {
public:
	enum { NumLists = 2 };

	aiAmbientVehicleList &operator[](int list) { return Lists[list]; }
	void Sort();                                         // 0x004F4150, by the address

	aiAmbientVehicleList Lists[NumLists];
};

// What all vehicles of a kind have in common. The tuning values have the names of the file.
class aiAmbientVehicleType : public parFileIO, public mcCullableType {
public:
	enum { LIST_TRAFFIC, LIST_RACE };
	enum { NumLods = 3, MaxWheels = 10, NumHornTimes = 10 };
	enum { KIND_CAR, KIND_BUS, KIND_TAXI, KIND_TRUCK, KIND_AMBULANCE, KIND_FIRETRUCK, KIND_18WHEELER };

	aiAmbientVehicleType();                              // 0x004F4F90
	virtual ~aiAmbientVehicleType();                     // 0x004F4F20

	virtual void FileIO(datParser &parser);              // 0x004F3840
	virtual const char *GetDirName() { return "tune/traffic"; }	// 0x004E8D40
	virtual const char *GetClassName() { return "vehicle"; }	// 0x004F3830

	void Load(short count);                              // 0x004F4390
	void Load(const char *name, short count);            // 0x004F4EC0
	void Unload();                                       // 0x004F4190
	bool IsLoaded() const { return Loaded; }
	void Release() { if (IsLoaded()) Unload(); }

	int AddInstance();                                   // 0x004F34B0, returns which archetype it uses
	void RemoveInstance(int index);                      // 0x004F34D0
	void FindKind();                                     // 0x004F3500, by the name
	void LoadModels();                                   // 0x004F35C0
	void ChangeTexture();                                // 0x004F36D0
	void RestoreTexture();                               // 0x004F3790
	void SetTexture(int index);                          // 0x004F4E60
	void InitPhysics();                                  // 0x004F3BD0
	void SortLists();                                    // 0x004F4E50

	const Matrix34 *GetLights0() const;	// 0x004EB260
	const Matrix34 *GetLights1() const;	// 0x004EB280
	const Matrix34 *GetLights2() const;	// 0x004EB2A0
	const Matrix34 *GetLights3() const;	// 0x004EB2C0

	// For the sounds.
	float GetSoundDriveVolume() const { return SoundDriveVolume; }
	float GetSoundDriveInnerRadius() const { return SoundDriveInnerRadius; }
	float GetSoundDriveOuterRadius() const { return SoundDriveOuterRadius; }
	float GetSoundHornVolume() const { return SoundHornVolume; }
	float GetSoundHornInnerRadius() const { return SoundHornInnerRadius; }
	float GetSoundHornOuterRadius() const { return SoundHornOuterRadius; }
	float GetSoundSpecialVolume() const { return SoundSpecialVolume; }
	float GetSoundSkidPitchScale() const { return SoundSkidPitchScale; }
	float GetSoundSkidVolumeScale() const { return SoundSkidVolumeScale; }

	int GetNumTractorWheels() const { return (NumWheels - 2) / 2 + 2; }	// the trailer has half of the others
	float GetSuspensionTravel() const { return SuspensionTravel; }
	float GetFrontLength() const { return FrontLength; }
	float GetHalfWidth() const { return HalfSize.x; }
	float GetHalfLength() const { return HalfSize.y; }
	float GetVehicleRadius() const { return Radius; }

	Vector3 BoundCenter;                                 // +0x038, a guess
	float BoundRadius;                                   // +0x044
	Vector3 BoundHalfSize;                               // +0x048
	aiAmbientVehicleLists Lists;                         // +0x054
	bool Loaded;                                         // +0x064
	int NumInstances;                                    // +0x068, only of the 18 wheeler, each has its own archetype
	char Name[24];                                       // +0x06C
	float CenterOfGravity;                               // +0x084
	float TireGrip;                                      // +0x088
	float SuspensionTension;                             // +0x08C
	float SuspensionDamping;                             // +0x090
	float SuspensionTravel;                              // +0x094
	float TireTension;                                   // +0x098
	float TireDamping;                                   // +0x09C
	float TireStretch;                                   // +0x0A0
	float SpeedCoeff;                                    // +0x0A4
	float ImpulseLimit;                                  // +0x0A8
	float CollideFriction;                               // +0x0AC
	float CollideElasticity;                             // +0x0B0
	char SoundDrive[32];                                 // +0x0B4
	float SoundDriveVolume;                              // +0x0D4
	float SoundDriveInnerRadius;                         // +0x0D8
	float SoundDriveOuterRadius;                         // +0x0DC
	float SoundDriveDriveIdle;                           // +0x0E0
	float SoundDriveDriveFast;                           // +0x0E4
	char SoundHorn[32];                                  // +0x0E8
	char SoundHornLoop[40];                              // +0x108
	float SoundHornVolume;                               // +0x130
	float SoundHornInnerRadius;                          // +0x134
	float SoundHornOuterRadius;                          // +0x138
	char SoundSpecial1[32];                              // +0x13C
	char SoundSpecial2[32];                              // +0x15C
	float SoundSpecialVolume;                            // +0x17C
	float HornTune1[NumHornTimes];                       // +0x180
	float SoundSkidPitchScale;                           // +0x1A8
	float SoundSkidPitchMin;                             // +0x1AC
	float SoundSkidPitchMax;                             // +0x1B0
	float SoundSkidVolumeScale;                          // +0x1B4
	float SoundSkidVolumeMin;                            // +0x1B8
	float SoundSkidVolumeMax;                            // +0x1BC
	float Unknown1C0;
	float FrontLength;                                   // +0x1C4, a guess
	Vector2 HalfSize;                                    // +0x1C8, a guess
	float Height;                                        // +0x1D0, a guess
	float Radius;                                        // +0x1D4, a guess
	float Unknown1D8;
	float WheelSpin;                                     // +0x1DC, steps of 1/512 turn for each meter
	float Weight;                                        // +0x1E0
	float SuspensionSpring;                              // +0x1E4, these four are computed from the values of the file
	float SuspensionDamper;                              // +0x1E8
	float TireSpring;                                    // +0x1EC
	float TireDamper;                                    // +0x1F0
	float BreakImpulse2;                                 // +0x1F4, squared
	int Kind;                                            // +0x1F8
	float AxleOffset;                                    // +0x1FC, from the center to the front axle, which follows the rail
	float CenterHeight;                                  // +0x200
	gfxModel *Models[NumLods];                           // +0x204
	gfxModel *TrailerModels[NumLods];                    // +0x210
	gfxModel *WheelModels[NumLods][MaxWheels];           // +0x21C
	gfxTexture **Textures;                               // +0x294, the colors of the car
	gfxTexture *FirstTexture;                            // +0x298, a guess
	gfxTexture *CurrentTexture;                          // +0x29C
	int NumTextures;                                     // +0x2A0
	int TextureIndex;                                    // +0x2A4
	Vector3 WheelPositions[MaxWheels];                   // +0x2A8
	float Unknown320;                                    // 1 / the distances of the first two wheels from the front axle together
	short NumWheels;                                     // +0x324
	Matrix34 LightMatrices[4][2];                        // +0x328, a guess: head, tail, left and right
	gfxTexture *Unknown4A8[4];
	unsigned char HasLights;                             // +0x4B8, a bit for each kind of LightMatrices
	gfxModel *Unknown4BC;
	Matrix34 SirenMatrices[4];                           // +0x4C0, they turn
	Vector4 SirenColors[4];                              // +0x580
	gfxModel *Unknown5C0[4];
	gfxModel *Unknown5D0[2];
	int NumSirens;                                       // +0x5D8
	int Unknown5DC;                                      // how many of Unknown5C0 and Unknown5D0 there are
	int Unknown5E0;
	gfxModel *Unknown5E4[4];
	int NumArchetypes;                                   // +0x5F4
	phArchetype **Archetypes;                            // +0x5F8
	lvlMaterial Material;                                // +0x5FC
	Vector3 BoundOffset;                                 // +0x650, a guess
	mcImpactSound *ImpactSound;                          // +0x65C
};

// Sets the state that the vehicles are drawn with.
class aiAmbientVehicleManager : public mcCullableManagerOf<aiAmbientVehicleManager> {
public:
	aiAmbientVehicleManager();                           // 0x004F4E80
	virtual mcCullableType *Get(const char *folder, const char *name, const char *extension);
	virtual void Begin(int pass);                        // 0x004F3E90
	virtual void End(int pass);                          // 0x004F4020
	virtual void Draw(int pass) { mcCullableManager::Draw(pass); }
};

// A car of the traffic.
class aiAmbientVehicle : public aiObstacle, public mcCullable, public phInstBreakable {
public:
	enum { OBSTACLE_TYPE = 2 };                          // what Virtual14 returns
	enum { LIGHT_BLINK = 1, LIGHT_LEFT = 2, LIGHT_RIGHT = 4, LIGHT_BRAKE = 8 };	// left and right are a guess
	enum { DAMAGE_STOP = 0x20, DAMAGE_SMOKE = 0x40, DAMAGE_BLACK_SMOKE = 0x80, DAMAGE_WRECK = 0xff };

	aiAmbientVehicle();                                  // 0x004EFC50
	virtual ~aiAmbientVehicle();                         // 0x004F1910

	virtual const Matrix34 &GetObstacleMatrix() { return ObstacleMatrix; }	// 0x004EFD60
	virtual const Vector3 &GetVelocity();                // 0x004ECB00
	virtual float GetSize(Vector2 &size);                // 0x004EFD70
	virtual phInst *Virtual10() { return this; }         // 0x004EFDA0
	virtual int Virtual14() { return OBSTACLE_TYPE; }

	virtual void Draw(int pass);                         // 0x004ECB80
	virtual const Vector3 &GetPosition() { return Matrix.d; }	// 0x004AFB00, and GetCenter is the same code
	virtual const Vector3 &GetCenter() { return Matrix.d; }
	virtual float GetRadius() { return Type->Radius; }   // 0x004EFD30

	virtual const Matrix34 &GetMatrix() const { return LastMatrix; }	// 0x004EFD40
	virtual void GetLocalVelocity(const Vector3 &position, Vector3 &velocity) const;	// 0x004EC4A0
	virtual bool OnImpact(phImpact *impact, phInst *other);	// 0x004EF6C0
	virtual float GetBreakImpulse2() const { return Type->BreakImpulse2; }	// 0x004EFD50
	virtual bool Break(phImpact *impact, phLevel *level, phBreakResult &result);	// 0x004F1B40
	virtual void PutBack(phLevel *level);                // 0x004EC420

	static void CreateEffects();                         // 0x004ED7B0
	static void ResetEffects();                          // 0x004EEA30
	static void DestroyEffects();                        // 0x004EEA50

	static void FUN_004ec410();                          // sets a distance back that the camera may have changed

	void Init(aiAmbientVehicleType *type, int list, int index); // 0x004EFDD0
	void Reset();                                        // 0x004EEB00
	void Update(float seconds);                          // 0x004F1DA0
	void UpdateStopped(float seconds);                   // 0x004F0740
	void UpdateCollider(float seconds);                  // 0x004F1250, while it moves like an object

	bool Activate(unsigned short rail, float position, int variant);	// 0x004F0FE0
	void Deactivate();                                   // 0x004F1170
	bool AcquireCollider();                              // 0x004F1770, false if there is none left
	void ReleaseCollider();                              // 0x004F0B80
	void SetRail(int rail, float position);              // 0x004EFAA0, for a change of lanes
	bool SetRail(aiRail *rail);                          // 0x004EFA10
	void ForgetPlayer(aiObstacle *player);                 // 0x004ED790
	int GetIndex();                                      // 0x004EEAF0

	// For a vehicle that belongs to a race.
	bool Place(const Vector3 &position, const Vector3 &direction);	// 0x004F0E30
	void GetPointAhead(Vector3 &point);                  // 0x004EF020, where it wants to be soon
	void StartPath();                                    // 0x004EF2D0
	void LeaveTraffic();                                 // 0x004F18A0, a guess
	void SetRaceVehicle(aiRaceVehicle *vehicle)
	{
		RaceVehicle = vehicle;
		List = aiAmbientVehicleType::LIST_RACE;
		Unknown078 = false;
	}
	bool JoinTraffic(unsigned short rail);               // 0x004EFF00, from now on it drives like the others
	void DeactivateRaceVehicle();                        // 0x004F0D70, a guess
	void ReturnToRail();                                 // 0x004F0920, the nearest one

	void SetTrailerMatrix(const Matrix34 &matrix);	// 0x004EB2E0
	void ClearMerge();	// 0x004EB490
	float GetSpeedCoeff();                               // 0x004EB4B0
	aiRailNode *GetEndNode();                            // 0x004EB4D0
	void UpdateDistance();                               // 0x004EB4F0
	void UpdateObstacleMatrix();                         // 0x004EB520
	float GetWheelWeight(bool trailer);                  // 0x004EB5E0, what each wheel of the part carries
	bool ChooseNextRail();                               // 0x004EB6B0
	void SetCurve();                                     // 0x004EB7D0, along Rail
	void SetReturnCurve(const Vector3 &from, const Vector3 &fromDirection, const Vector3 &to, const Vector3 &toDirection);	// 0x004EC500
	bool IsInTheWay(const Vector3 &direction, float width, aiObstacle *obstacle, float &distance2);	// 0x004EB960
	bool FindObstacle(const Vector3 &direction, float width, aiObstacle **lists, float &distance2, float maxDist2);	// 0x004EBAC0
	void UpdatePathSpeed(bool &braking, float seconds);  // 0x004EBB60
	void UpdateRailSpeed(bool &braking, float seconds);  // 0x004EBC40
	void FlattenDirection();                             // 0x004EBE00, to the ground
	void UpdateLights(bool braking);                     // 0x004EBE90
	void BlinkHazardLights();                            // 0x004EBF80
	bool FindNextRail();                                 // 0x004EBFC0
	void UpdateWaiting();                                // 0x004EBFE0
	void BendBound();                                    // 0x004EC000, to where the trailer is
	void StraightenBound();                              // 0x004EC0D0
	void UpdateSmoke(float seconds);                     // 0x004EC1A0
	void SetDamage(int damage, const Vector3 &position); // 0x004EC390
	void SetBrakeLight(bool on);                         // 0x004EC3C0
	void SetSpeed(float speed);                          // 0x004EC3F0
	void ForgetGround();                                 // 0x004EC400
	void Stop();                                         // 0x004EC720
	void Wreck();                                        // 0x004EC740
	void GetCurvePosition(float part, Vector3 &position) const;	// 0x004EC760
	void GetFlatCurvePosition(float part, Vector3 &position) const;	// 0x004EC7F0
	float GetRailHeight(float part) const;               // 0x004EC850
	void GetRailDirection(Vector3 &direction) const;     // 0x004EC880
	void GetCurve(float part, Vector3 &position, Vector3 &direction) const;	// 0x004EC8E0
	void GetFlatCurve(float part, Vector3 &position, Vector3 &direction) const;	// 0x004EC9D0
	const Vector3 &GetDrivingVelocity();                 // 0x004ECA90
	void GetWheelDirection(Vector3 &direction) const;    // 0x004EEAC0
	void LeaveRail(aiRail *rail, aiAmbientVehicleType *type);	// 0x004EED90
	void EnterRail(aiRail *rail, aiAmbientVehicleType *type);	// 0x004EEE30
	void PlaceMatrix();                                  // 0x004EEEA0

	const Matrix34 &UpdateMatrix();                      // 0x004EF340, from Position and Direction
	void UpdateTrailer();                                // 0x004EF4B0
	bool FindGround();                                   // 0x004EF800
	// The lists are of the obstacles there.
	void GetWayAhead(float &distance, float &width, Vector3 &point, Vector3 &direction, aiObstacle **lists);	// 0x004EFF50
	bool DriveOnRail(bool &braking, float seconds);      // 0x004F0080
	void DriveOnPath(float seconds);                     // 0x004F04E0
	void SetStartSpeed();                                // 0x004F0990
	bool Collide(aiObstacle *obstacle);                  // 0x004F1A10, with another vehicle, whether it does
	void UpdateBrakes(aiObstacle *obstacle, float distance2, bool &braking, float seconds);	// 0x004F1BB0

	float GetRailPart() const { return RailPart; }

	void RemoveRaceVehicle()
	{
		DeactivateRaceVehicle();
		if (Rail) {
			LeaveRail(Rail, Type);
			Rail = 0;
			NextRail = 0;
		}
	}

	aiRaceVehicle *RaceVehicle;                          // +0x074
	bool Unknown078;                                     // it drives along its path
	bool Unknown079;
	bool Unknown07A;                                     // it has come nearer
	char Side;                                           // +0x07B, 1 or -1 to make way for a player, a guess
	aiObstacle *Obstacle;                                // +0x07C, what it has to brake for
	aiMergeNode *Merge;                                  // +0x080, where its rail ends, or 0
	unsigned char MergeRail;                             // +0x084, which of the two it is on
	float Skill;                                         // +0x088, 0 to 1 by chance, a guess
	Matrix34 ObstacleMatrix;                             // +0x08C, at the center of the vehicle
	int List;                                            // +0x0BC, of the type
	int ArchetypeIndex;                                  // +0x0C0, -1 without one
	Matrix34 LastMatrix;                                 // +0x0C4
	Vector3 Position;                                    // +0x0F4
	Vector3 Direction;                                   // +0x100, a guess
	float Speed;                                         // +0x10C
	float WaitTime;                                      // +0x110, a guess
	const phPolygon *GroundPolygon;                      // +0x114
	const Vector3 *GroundVertices;                       // +0x118
	aiAmbientTrailer *Trailer;                           // +0x11C
	float RailPart;                                      // +0x120, how far it is on the rail, 0 to 1
	float InvRailLength;                                 // +0x124
	float LaneChangePart;                                // +0x128, where the new lane starts, a guess
	aiRail *Rail;                                        // +0x12C
	aiRail *NextRail;                                    // +0x130
	unsigned char DrawLod;                               // +0x134, 3 more if it is not seen
	unsigned char Distance;                              // +0x135, 3 is far
	float OffsetX;                                       // +0x138, from the middle of the lane
	float OffsetZ;                                       // +0x13C
	Vector3 CurveStart;                                  // +0x140, the way along the rail is a cubic curve
	Vector3 CurveDirection;                              // +0x14C, at the start
	float CurveLength;                                   // +0x158
	Vector3 CurveCubic;                                  // +0x15C
	Vector3 CurveQuadratic;                              // +0x168
	aiAmbientVehicleType *Type;                          // +0x174
	aiAmbientCollider *Collider;                         // +0x178
	unsigned short FrontWheelTurn;                       // +0x17C, 512 is a full turn
	unsigned short RearWheelTurn;                        // +0x17E
	unsigned short SteerAngle;                           // +0x180
	unsigned char Lights;                                // +0x182
	unsigned char LightAlpha;                            // +0x183
	unsigned char BrakeFrames;                           // +0x184, up to 8
	unsigned char SmokeTimer;                            // +0x185, in milliseconds
	unsigned char Damage;                                // +0x186
	char LaneChange;                                     // +0x187, 2 while it changes lanes
	bool IsBlocked;                                      // +0x188
	int TextureIndex;                                    // +0x18C, its color
	// Nothing uses these. Their types are from the copy operator.
	bool Unknown190;
	bool Unknown191;
	Vector3 Unknown194;
	Vector3 Unknown1A0;
	int Unknown1AC;
	int Unknown1B0;
};

#endif
