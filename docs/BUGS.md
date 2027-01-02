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
| `FUN_00610aa0` (0x00610AA0, two edges that meet) | `t < 0 && t > 1` can never be true, meant is `\|\|` | the test that the edges meet within their length is missing | open |
| `aiCarInput` (`carinput.cpp`, riding on the rear wheel above 50 m/s) | `fabsf(Steering < 0.075f)`: the bracket stands in the wrong place | any steering to one side (negative) counts as straight ahead | open |
| `LoadBindings` (0x00468350) | asks whether the third device is a wheel, not the selected one | a wheel gets the preset controls of a joystick, without pedals | open: the pedals of the preset do not fit every wheel, and a brake on a missing axis would hold the car |
| `ioPad::Update` (0x00603BA0) | takes the ways of the hat for the buttons behind the last one of the joystick, which is right only with twelve | with ten buttons, right on the hat is start and up is R3 | repaired: they are always the directions |
| `mcInput` (`input.c`, forces of the wheel) | `1.0f - material->GetFriction() * 7000.0f`: brackets are missing, meant is probably `(1.0f - friction) * 7000.0f`; and nothing calls `StopSlipperyRoad` | on a slippery road the wheel gets heavier instead of lighter, and stays so without its spring until the car leaves the ground | open: needs a wheel to try |
| `mcCarDamage::Virtual28` (`cardamage.c`, the force of a collision) | asks for the selected joystick but plays on the first | a collision is not felt on a wheel that is not the first device | repaired |
| `ioJoystick::EnumDeviceProc` (0x00604990) | no limit for the devices | a fifth one is written behind the table of four | repaired |
| `mcRaceBase::ShowUnlockedCars` (0x004850A0) | room for two cars, no limit | a race that unlocks three writes past the array; not seen with the data of the game | open |
| `mcRaceBase::ShowUnlockedCars` (0x004850A0) | `1 << 31` is negative and so also stands for the bits above it | none, there are 32 cars | open |
| `gfxPipeline` (`dx9pipe.c`, start values of the texture stages) | a condition that can never be true | the device keeps its own values | goes with Direct3D 9 |
| `mcLayer::DisplayLoadingScreen` (0x00409500) | releases the picture inside a loop that runs twice, so the second pass uses and frees it again | none with the heap of the game; with another heap the program can crash while a race loads | repaired |
| `datAssetManager::IsRelative` (0x00613520) | looks at the second character of an empty path | none seen | repaired |
| `mcControl::IsGasOnBrakeAxis` (0x00467FD0), `ioForceDevices::IsConnected` (0x006025D0) | without a stick the index is -1; the second has room for two devices and is asked for up to four sticks | reads outside the array, none seen | repaired |
| `phSimulator::Virtual0C` (0x005871D0), `phContactMgr` (0x005930E0, 0x00593AF0, 0x00593DA0, 0x00594440) | the addresses of colliders and instances decide which of two is A and in which order contacts are added | the same race goes differently when the objects lie elsewhere in memory. With the level index in place of the address in 0x005871D0 five of six scenarios leave retail's lines | open; needs a fixed order before 64 bit |
| `aiBrain` (constructor, 0x004B4080) | `ReactsToPlayers` and `ReactsToOpponents` are only set for opponents with a personality, not in the games for the flag and the bomb | there the contents of the memory decide. Retail finds something other than zero, and its opponents act on it: cleared, the battle leaves retail's lines at frame 736 | open, changes how the game plays |
| `mcPedPath` (0x00546D90, 0x00546DA0) | starts at the second node, also for a pedestrian who has only one | position and direction of the next node come from behind the array (police scenario) | open, what was meant is not clear |
| `gfxGeometry::Create` (0x005F8F90) | models of cars ask for texture coordinates that some files do not have | the coordinates come from behind an empty array | repaired: they are 0 |
| `mcVolumeGroup::SetPaused` (0x0052BE70) | takes every group of the list for an `mcVolumeGroup`, the default group is a plain `sndVolumeGroup` | reads `Option` behind the object | repaired: the default group follows no option |
| `mcPowerUp::DrawBolt` (0x004E0E00) | draws four bolts from an array of three points | the fourth goes to whatever lies behind the array; gcc makes an endless loop of it | repaired: the fourth has no length. It stays because it takes a random number |
| `mcOptions::ReadCommandLine` (0x0053E810) | `-controlcfg2` sets the controls of a second profile, there is one | overwrites the option behind it; development argument only | open |
| `mcRaceEditor::mcRaceEditor` (0x004122B0) | clears eight cars of opponents, there are six | the two members behind them are cleared too, which the constructor does anyway | repaired |
| `CreateFont` (0x005F9DE0) | tells the device to release the font each time it is made, `ReleaseFont` (0x005F9DA0) does not ask if there is one | the program crashes at the very end if the font was made twice | repaired |
| `ListAdapters` (0x005F1170) | goes on without a graphics card that Direct3D can use | crash at the start, for example on a desktop that is not shown | gone with Direct3D 9: without OpenGL 3.3 the program says so and ends |
| `mcGlow`, the flare of a glow (0x00519FD0) | draws four triangles of a strip with four corners, which are two | reads two corners behind the array, none seen | repaired |
| `FeedRoadManager::HasRoads` (0x005014E0) | asks for a list of roads for each player, there is one list | with two players or more it takes the 12 behind the list for the length of a second one and always says yes, which costs a random number; the same answer, without reading there | repaired |
| `FeedRoadManager::FeedRoadManager` (0x005018A0) | does not set `OnFreeway` | a player who is not valid counts as on a freeway or not by chance, none seen | open |
| `gfxPipeline::EndFrame` (0x005F0F30) | with frame blending on, sets the render target again, which gives the current viewport the whole window | in a split screen the first player has all of it after the first frame; no menu of the PC version offers one | open, kept: it decides what is in view |
| `t_temple.sgt`, the ambience of the temple in Tokyo | the song does not say which file has its instruments, though `t_temple.dls` lies next to it | silent | open |
| `mcNetManagerDerived::HandleChat` (0x004081A0) | the host copies as many bytes as the packet says, up to 256, into 41 | a broken or forged chat packet overwrites the stack of the host | open |
| `netPeerManager::CheckUnreliable` (0x005E51D0) | an unreliable packet more than 10 ahead is refused, and the expected number stays where it is | after more than ten lost in a row nothing of that peer but reliable packets arrives again: its car stands still | open |
| `mcCarPickups::SwapAndTriggerPickup` (0x004CF3C0) | the answer goes out with player -1, which `SendSwapAndTrigger` (0x00536EF0) refuses | in a network game the powerup of the one who is hit never goes to the one who hit, which seems to be what was meant | open |
| packets of the network (`netPeerManager`, `mcNetManagerDerived`) | sizes are not compared with the struct, indices of players are used as they come | only broken or forged packets | open |
| `ShutdownHeap` (0x005774F0) | deletes the allocator before the heap that still ends it | on every normal exit two fields of freed memory are written, without a visible effect | repaired: the other order |
| pause menu, Exit to Windows (0x0047DD70) | the others in a network game are not told | they wait eight seconds for the connection to time out, and read "not responding" instead of "has left" | open |
| `mcPedPath::Init`, `Reset` (0x00546C40, 0x00546C80) | begin with the second node of a path that can have only one, as in scenario `police` | the curve, the time and the state are read behind the nodes; the lines equal retail all the same | repaired: the path stays at its only node |
| `uiString::Assign` (0x00566ED0), `mcOptions::SetPlayerName` (0x0053E010) | take the string as a format | a `%` in the name of the player or in a text of the menus prints or reads what is not there | repaired |
| `mcNetManagerDerived::HandleForeignPacket` (0x00406C10), `mcLobby::Print` (0x00538470) | take what came from the network as a format | anybody who can reach the port of a game can crash it with one packet, or worse, before GameSpy is ready | repaired |
| `formatf` (0x00614A10), `DefaultPrinter` (0x006184D0) | write without a limit, `formatf` in spite of its size | a text that is longer than its buffer writes past it; none known with the data of the game | open, before received data is checked |
| `hudDamage::Draw` (0x004A1840) | the opacity of the damage display is `abs(sin(damage) * time) + 0.2`, which grows with the time the program runs; `sin(damage * time)` must have been meant | it blinks only because the number wraps around in a byte, faster the longer the program runs | open: it is how the game looks |
| `phBoundPolygonal::FindImpacts` (0x005B8800) | reads what `FindSlideEdge` leaves unset when it finds nothing early | the value of the edge before, or what was on the stack: 16 times in eight runs of retail, never 0. It decides which corners still get a contact | written out: starts as true, same in all compilers |
| `mcPowerUp::DrawBolt` (0x004E0E00) | uses the position of a matrix of which only the rotation was set | the small bolts at the target end anywhere, also at infinity | repaired: the position is 0 |
| `DrawLightning` (0x0050A9A0) | divides by the length of a bolt that can be 0 | colors that are not a number | repaired: such a bolt is not visible |
| `src/age/swptx/system.cpp`, drawing (0x00559A10 and two more) | the key for the age of a particle can be the one behind the last | one frame with the size and the color of what follows the keys | repaired: the last key |
| `mcUiBigIcons::Draw`, `mcUiVehicle3D::Draw` | take the kind of display of icon -1 | the address is not used then | repaired |
| `mcUiCentralMenu::MakeShadow` (0x00450720) | leaves the arrows of the shadow unset but for their opacity | invisible, but with colors and places from the stack | repaired |
| `mcAudioMgr`, `mcRaceSpeech`, `mcMovieDirector`, constructors | `InReplay`, `FadeMusic`, `Speaking`, `HasFinish` are read before they are set; the filled memory makes them true | before the first race only | repaired: false |
| `mcLight`, `aiBrain`, `netPeerManager`, `mcFePerimeter`, constructors | `On`, `ReactsToPlayers`, `ReactsToOpponents`, `Unknown68`, `ButtonsSwitched` are read before they are set | true from the filled memory, and the game relies on it | written out: true |
| `mcFEHub`, screen for the saved games | takes animation 20 of 20 when the screen before was neither the title nor the main menu | places on the screen, in pixels, are read as its times in seconds | repaired: the animation from the main menu |
