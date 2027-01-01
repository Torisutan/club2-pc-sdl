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
