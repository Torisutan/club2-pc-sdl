# Bugs of the original

What the retail program does wrong by itself. Repaired only where the code or the data shows what was meant, each in a commit of its own.

| Function | Bug | Effect | State |
|---|---|---|---|
| `netIO::Open` (0x005E6F50) | means to try ten ports, but the limit moves along with the port | with every port taken it would not stop after ten | open |
| `mcConfig::InitRace` (0x0053A1E0) | `-noai` clears the switch of `-nopeds` instead of its own | development argument only | open |
| `mcFeCheatCodes::SetCheat` (0x00441F10) | races, cities, customization, vehicles, abilities and blur are set to true whatever `on` says | what such a cheat opened stays open when the career switches the cheats off | open |
| `mcFeCheatCodes::EnterCode` (0x00442670) | toggles the bit of the cheat but always sets its value | entering a code twice clears the bit and keeps the effect | open |
| `mcRaceSpeech::Update` (0x00533270) | `LINE_TRAFFIC_LIGHT + heavy ? 1 : 0` is always 1; `(irand() & 4) == 1` is never true | opponents never talk about the traffic, the weather or the time of day | open |
| `aiRaceLine::UpdateUnknown3C` (0x004B6F30) | the last line overwrites the result with false | the test in `statesteer.cpp` that reads it never holds | open |
| `phBallLink::Push` (0x0059B4F0) | `axis.x` for the z of the limit; the root of a length instead of the length | limbs of ragdolls are pushed the wrong way at their limit | open |
| `aiSteerSource::AddFreewaySpheres` (0x004AC410) | counts to two, then tests for more than two | the message for too many neighbors never comes | open |
| `phBoundPolygonal::AddVertexContact` (0x005B52E0) | takes the distance of the start from itself | its last test is always false | open |
| `mcFeGameCredits::Load` (0x00442E90) | a buffer of 16 is filled with a limit of 64 | none with the data of the game | open |
| `aiRailNetwork::GetDistance` (0x004FA0F0) | before the start of a rail it returns the square of the distance, elsewhere the distance | rails that begin ahead of a car count as far away | open |
