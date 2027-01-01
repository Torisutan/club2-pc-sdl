# Errors of the decompilation

Where the imported source does something else than the retail program. Found here, to be told to the decompilation.

| Function | Error | Found by | State |
|---|---|---|---|
| `carSSTurbo::Update` (0x004D4630) | read `mcRaceConfig::Players[].View` (+0x1C) five times where retail reads the field for the camera and the full screen effects (+0x20) | addresses of the operands, `tools/retail.py` | fixed |
| `vehWheel::CalcSuspensionForce` (0x0056D560) | multiplied `(stiffening * spring) * disp` where retail multiplies `(disp * spring) * stiffening`, twice: another last bit | `tools/swap.py` | fixed |
