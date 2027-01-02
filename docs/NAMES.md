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
| `FUN_005ce950` | `MatrixFromSegment` | ph/phmath | ours |
| `FUN_005ceae0` | `IsBaseAcute` | ph/phmath | ours |
| `FUN_005ceb90` | `CubeRoot` | ph/phmath | ours |
| `FUN_005cebe0` | `ArcTangent` | ph/phmath | ours |
| `FUN_005cec40` | `SolveQuadratic` | ph/phmath | ours |
| `FUN_005cecd0` | `SolveCubic` | ph/phmath | ours |
| `FUN_005cef20` | `SortIndices` | ph/phmath | ours |
| `FUN_005cef90` | `SolveTwoEquations` | ph/phmath | ours |
| `FUN_005cf1a0` | `FindBalancedFactors` | ph/phmath | ours |
| `FUN_005cf8c0` | `DistributeForces` | ph/phmath | ours |
| `FUN_005bd9d0` | `SegSegDistNorm` | ph/boundpolytools | MM2 (phBoundCollision) |
| `FUN_005bdd50` | `GetDisp` | ph/boundpolytools | MM2 (phBoundCollision) |
| `FUN_005b3fc0` | `IsEdgeOutsideBox` | ph/boundpolyhedron | ours |
| `FUN_005b4080` | `IsSegmentPastCorner` | ph/boundpolyhedron | ours |
| `FUN_005d0240` | `PrincipalAxis` | ph/mathinertia | MM2 (phInertialCS) |
| `FUN_005d05b0` | `MakeBaseAcute` | ph/mathinertia | ours |
| `FUN_005d0640` | `TriangleAngInertia` | ph/mathinertia | ours, after phInertialCS::TetrahedronAngInertia in MM2 |
| `FUN_005d0920` | `FindPrincipalAxes` | ph/mathinertia | MM2 (phInertialCS) |
| `FUN_005a5e40` | `ComputeExtents` | phBoundComposite | ours |
| `FUN_0059ff70` | `GetAveragePosition` | phImpact | ours |
| `FUN_00591890` | `UpdateOversample` | phCollider | ours, after phInertialCS::UpdateOversample |
| `FUN_00591cc0` | `UpdateICS` | phCollider | ours |
| `FUN_00591b20` | `GetLocalFilteredDisp` | phCollider | ours, after the function of phInertialCS that it calls |
| `FUN_00589eb0` | `RemoveFromCull` | phLevelSimple | ours |
| `FUN_00589f80` | `GetNextInCullRoom` | phLevelSimple | ours |
| `FUN_005880f0` | `IsInSphere` | phLevelSimple | ours |
| `FUN_00588180` | `IsInCircle` | phLevelSimple | ours |
| `FUN_00580d40` | `SolveOneContact` | phSimulator | ours |
| `FUN_00585120` | `SolveTwoContacts` | phSimulator | ours |
| `FUN_00585970` | `SolveManyContacts` | phSimulator | ours |
| `FUN_00586300` | `SolveContacts` | phSimulator | ours |
| `FUN_005847a0` | `LimitImpulses` | phSimulator | ours |
| `FUN_00583ab0` | `DistributeImpulse` | phSimulator | ours |
| `FUN_005818a0` | `SolveSliding` | phSimulator | ours |
| `FUN_00581790` | `FindSlideDirections` | phSimulator | ours |
| `FUN_00586a10` | `SolveStaticContacts` | phSimulator | ours |
| `FUN_00586c00` | `HandleStaticImpact` | phSimulator | ours |
| `FUN_00586eb0` | `TestStaticCollisions` | phSimulator | ours |
| `FUN_00586370` | `HandleBreak` | phSimulator | ours |
| `FUN_005811c0` | `PushPieces` | phSimulator | ours |
| `FUN_005816c0` | `MakeActive` | phSimulator | ours |
| `Virtual20` | `GetBreakImpulse2` | phInstBreakable | ours |
| `Unknown3C` | `Overhang` | phBound | ours |
| `Unknown58` | `UsesLists` | phBoundPolygonal | ours |
| `Unknown84` | `EdgeMaterial` | phBoundGeometry | ours |
| `Unknown76` | `IsOversampled` | phCollider | ours |
| `Unknown54` | `IsFromHeld` | phContact | ours |
| `Unknown58` | `Penetration` | phContact | ours |
| `Unknown5C` | `SlideOffset` | phContact | ours |
| `Unknown68` | `LastShare` | phContact | ours |
| `Unknown6C` | `LastSlideShare` | phContact | ours |
| `Unknown70` | `LastStiffness` | phContact | ours |
| `Unknown74` | `LastVelocityA` | phContact | ours |
| `Unknown80` | `LastVelocityB` | phContact | ours |
| `Unknown8C` | `LastSameChange` | phContact | ours |
| `Unknown6C9028` | `NumStepSamples` | phContact | ours |
| `SetUnknown08` | `SetUseLastMatrices` | phImpact | ours |
| `Unknown08` | `UseLastMatrices` | phImpact | ours |
| `unknown08` | `useLast` | a local | ours |
| `Unknown68` | `Time` | phEdgeIntersection | ours |
| `Unknown6C` | `OtherIndex` | phEdgeIntersection | ours |
| `Unknown70` | `OtherDistance` | phEdgeIntersection | ours |
| `Unknown74` | `OtherPosition` | phEdgeIntersection | ours |
| `Unknown80` | `OtherNormal` | phEdgeIntersection | ours |
| `Unknown8C` | `OtherDepth` | phEdgeIntersection | ours |
| `Unknown90_2` | `IsOtherOutside` | phEdgeIntersection | ours |
| `Unknown90_3` | `IsEndTested` | phEdgeIntersection | ours |
| `Unknown90_5` | `IsPaired` | phEdgeIntersection | ours |
| `Unknown90_6` | `IsSoon` | phEdgeIntersection | ours |
| `Unknown90_7` | `IsCovered` | phEdgeIntersection | ours |
| `Unknown91_0` | `HasContact` | phEdgeIntersection | ours |
| `Unknown0C` | `BreakTime` | phInst | ours |
| `Unknown0E` | `PartCount` | phInst | ours |
| `Unknown0F` | `BreakFlags` | phInst | ours |
| `Unknown42` | `StartHeight` | phInstBreakable | ours |
| `Unknown44` | `StartX` | phInstBreakable | ours |
| `Unknown48` | `StartZ` | phInstBreakable | ours |
| `Unknown4C` | `StartAngles` | phInstBreakable | ours |
| `Unknown07` | `IsToDeactivate` | phLevelCollider | ours |
| `Unknown1EC` | `HasLinks` | phLinkedICS | ours |
| `GetUnknown10` | `IsTestedAsleep` | phSleep | ours |
| `SetUnknown10` | `SetTestedAsleep` | phSleep | ours |
| `Unknown10` | `TestedAsleep` | phSleep | ours |
| `Virtual14` | `BeforeImpact` | phInst | ours |
| `Virtual18` | `OnImpact` | phInst | ours |
| `Virtual04` | `Update` | phCollider | ours |
| `Virtual08` | `MoveByPush` | phCollider | ours |
| `Virtual04` | `AfterImpact` | phSimulator | ours |
| `Virtual08` | `MoveActive` | phSimulator | ours |
| `Virtual0C` | `TestCollisions` | phSimulator | ours |
| `Virtual10` | `PushActive` | phSimulator | ours |
| `Virtual14` | `HandleImpact` | phSimulator | ours |
| `Virtual18` | `BeforeImpact` | phSimulator | ours |
