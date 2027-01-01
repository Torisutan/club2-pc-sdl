# Bugs of the original

What the retail program does wrong by itself. Repaired only where the code or the data shows what was meant, each in a commit of its own.

| Function | Bug | Effect | State |
|---|---|---|---|
| `netIO::Open` (0x005E6F50) | means to try ten ports, but the limit moves along with the port | with every port taken it would not stop after ten | open |
| `mcConfig::InitRace` (0x0053A1E0) | `-noai` clears the switch of `-nopeds` instead of its own | development argument only | open |
