# Names

Names that replaced a placeholder with an address. MM2: the linker map of Midtown Madness 2 has the function, with the same arguments. ours: inferred from what the code does.

| Before | Name | Where | Source |
|---|---|---|---|
| `FUN_0060db90` | `FindImpactPolygonToSphere` | geometry | MM2 |
| `FUN_0060e460` | `FindTValueLineToOrigin` | geometry | ours, after FindTValueSegToOrigin |
| `FUN_00610830` | `FindTValueLineToPoint` | geometry | ours, after FindTValueSegToPoint |
| `FUN_00610870` | `FindTValuesLineToLine` | geometry | MM2 |
| `FUN_006114c0` | `FindTValuesSegToSeg` | geometry | MM2 |
| `FUN_00610f40` | `FindTValuesLineToBoxFace` | geometry | MM2 |
| `FUN_0060e4c0` | `SegmentToTriangleIntersection` | geometry | ours |
| `FUN_0060e6e0` | `SegmentToPolygonIntersection` | geometry | ours |
| `FUN_0060f100` | `TestSphereToBox` | geometry | ours |
| `FUN_0060f2b0` | `ComputeRelativeMovement` | geometry | ours |
| `FUN_0060f380` | `TestPolygonToBox` | geometry | ours |
| `FUN_0060f620` | `TestSegmentToBox` | geometry | ours |
| `FUN_0060f800` | `FindTValuesSegToBox` | geometry | ours |
| `FUN_0060fab0` | `MaxIndex` | geometry | ours |
| `FUN_0060fad0` | `MaxIndex` | geometry | ours |
| `FUN_0060fb20` | `MaxIndex` | geometry | ours |
| `FUN_0060fba0` | `MinIndex` | geometry | ours |
| `FUN_0060fbc0` | `MinIndex` | geometry | ours |
| `FUN_0060fc10` | `MinIndex` | geometry | ours |
| `FUN_0060fc90` | `IsPointInTriangleXZ` | geometry | ours |
| `FUN_0060fd60` | `TestSegmentToBoxXZ` | geometry | ours |
| `FUN_00610040` | `SegmentToSegment2D` | geometry | ours |
| `FUN_00610240` | `TestBoxToBoxXZ` | geometry | ours |
| `FUN_00610790` | `Distance2SegToPoint` | geometry | ours |
| `FUN_00611450` | `Distance2LineToPoint` | geometry | ours |
| `FUN_00610aa0` | `FindImpactMovingEdgeToEdge` | geometry | ours |
| `FUN_006112b0` | `SegmentToAlignedBoxIntersections` | geometry | ours |
| `FUN_00611360` | `TestThickSegmentToBox` | geometry | ours |
| `FUN_00606470` | `Add3x3` | Matrix34 | MM2 |
| `FUN_00607050` | `RotateLocalY` | Matrix34 | ours |
| `FUN_00607280` | `MakeUpright` | Matrix34 | ours |
| `FUN_00609b80` | `AddMissing` | Vector3 | ours |
| `FUN_00609c20` | `TransformVector4` | matrix44 | ours |
| `FUN_0060d470` | `PackFraction16` | pack | ours |
| `FUN_0060d4a0` | `PackAngle11` | pack | ours |
| `FUN_0060d4d0` | `PackAngle10` | pack | ours |
| `FUN_0060d500` | `PackAngles` | pack | ours |
| `FUN_006149c0` | `NormalizePath` | data/string | ours |
| `FUN_006149f0` | `StringCopy` | data/string | ours |
| `FUN_00612470` | `DeleteData` | HashTable | ours |
| `FUN_00612770` | `DeleteAllData` | HashTable | ours |
| `FUN_006128e0` | `CreateTable` | HashTable | ours |
| `FUN_006166b0` | `SchedulePageIn` | data/pager | ours, after its message |
| `FUN_00574d20` | `ClearPivots` | model/getpivot | ours |
| `FUN_0057bca0` | `fxUpdateBillboardAxes` | fx/billboard | ours |
| `FUN_0057bf60` | `fxDrawBillboard` | fx/billboard | ours |
| `FUN_0057c200` | `fxSetBillboardColumns` | fx/billboard | ours |
| `FUN_005677e0` | `SetShiftDirection` | vehTransmission | ours |
| `FUN_0056d4a0` | `ComputeSlip` | vehWheel | ours |
| `FUN_0056d500` | `ComputeSuspensionDisp` | vehWheel | ours |
| `FUN_0056d870` | `PlaceProbe` | vehWheel | ours |
| `FUN_0056db00` | `MoveTire` | vehWheel | ours |
| `FUN_0056e720` | `BrakeWithFriction` | vehWheel | ours |
| `FUN_00570790` | `ApplyTorqueAt` | vehGyro | ours |
| `FUN_00570880` | `ApplyTorqueAt` | vehGyro | ours |
| `FUN_00570dd0` | `ApplyForceAt` | vehGyro | ours |
| `Unknown006C521C` | `RollDamping` | dgTrailerJoint | ours |
| `FUN_0057ee00` | `SetRestPose` | crRagdollType | ours |
| `FUN_005ce800` | `MatrixFromRotation` | ph/phmath | ours |
| `Unknown48` | `InertiaScale` | vehSim | ours |
| `Unknown1FC` | `PaddingBottom` | txtFontTex | ours |
| `Virtual28` | `Draw` | vehDriver | ours |
| `Virtual2C` | `Fall` | vehDriver | ours |
| `Virtual30` | `Impact` | vehDriver | ours, after vehInput::Impact |
| `Virtual28` | `Impact` | vehDamage | ours, after vehInput::Impact |
| `Virtual2C` | `ApplySettings` | vehInput | ours |
| `Virtual48` | `PlayForces` | vehPlayerInput | ours |
| `Unknown00` | `PaintIndex` | gfxTexture | ours |
| `Unknown200` to `Unknown20C` | `ShadowExtents` | txtFontTex | ours |
