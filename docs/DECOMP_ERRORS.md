# Errors of the decompilation

Where the imported source does something else than the retail program. Found here, to be told to the decompilation.

| Function | Error | Found by | State |
|---|---|---|---|
| `carSSTurbo::Update` (0x004D4630) | read `mcRaceConfig::Players[].View` (+0x1C) five times where retail reads the field for the camera and the full screen effects (+0x20) | addresses of the operands, `tools/retail.py` | fixed |
| `vehWheel::CalcSuspensionForce` (0x0056D560) | multiplied `(stiffening * spring) * disp` where retail multiplies `(disp * spring) * stiffening`, twice: another last bit | `tools/swap.py` | fixed |
| `vehWheel::ComputeDwtdw` (0x0056EDE0) | called `GetLocalFilteredVelocity` (0x00595930) instead of `GetLocalFilteredVelocity2` (0x00595A90); multiplied the slope of the tire in another order | `tools/swap.py`, then the calls compared with retail's | fixed |
| `mcRaceBase::FUN_00489710` | ended with `mcRaceEditor::Destroy` instead of `Delete` (0x0040C130) | calls compared with retail's | fixed |
| `aiAmbientTraffic::ChangeSomeLanes` (0x004E7910) | compared `Mag` instead of `Mag2` (0x0046E460) | calls compared with retail's | fixed |
| `memMemoryAllocator::Free` (0x00576E90) | `Errorf` instead of `Quitf` for a damaged list, twice | calls compared with retail's | fixed |
| `mcRain::Update` (0x0050DC50) | `Errorf` instead of `Warningf` without a camera | calls compared with retail's | fixed |
| `FUN_004bbd10` (0x004BBD10, the curve the AI follows) | 2.71828 for e instead of 2.7182818; added the squares of a vector in another order | `tools/swap.py` | fixed |
| 22 drafts: 0x0040C590, 0x00410900, 0x004ABB50, 0x004B0A20, 0x004B2240, 0x004B71D0, 0x004B74E0, 0x004B99E0, 0x004BC270, 0x004C77F0, 0x004CAC30, 0x004D0630, 0x004D7550, 0x004DC1C0, 0x004DD7A0, 0x004E0230, 0x004F1250, 0x004F1FF0, 0x00511E20, 0x00521840, 0x00522D40, 0x00525AE0 | constants with too few digits, one or more bits off (57.29578 for 57.295776, 1.5705 for 90 * 0.01745) | constants compared with retail's | fixed |
| `netPeerManager::UpdateTraffic` (0x005E3C10) | `pow(0.5, ..)` instead of `pow(0.1f, ..)` | constants compared with retail's | fixed |
